#include "options.h"
#include "coredump.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPFileUpdater.h>
#include <ESPmDNS.h>
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <esp_task_wdt.h>
#include <freertos/FreeRTOS.h>
#include <LittleFS.h>
#include <Update.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include "battery.h"
#include "commandhandler.h"
#include "config.h"
#include "controls.h"
#include "display.h"
#include "logging.h"
#include "mqtt.h"
#include "netserver.h"
#include "network.h"
#include "player.h"
#include "playlistvalidator.h"
#include "startup.h"
#include "telnet.h"
#include "utility.h"
#include "../locale/wwwlocale.h"
#include "../locale/locale_js.h"
#include "webimages.h"
#include "../locale/dsplocale.h"
#include "../displays/dspcore.h"
#include "../displays/dspfont.h"
#include "../displays/widgets/widgetsconfig.h" //BitrateFormat
#include "../displays/themeregistry.h"         // the theme editor's API below
#include "../displays/layoutregistry.h"        // the layout editor's API below
#if USE_OTA
  #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    #include <NetworkUdp.h>
  #else
    #include <WiFiUdp.h>
  #endif
  #include <ArduinoOTA.h>
#endif

// KB; the READ size for chunked HTTP transfers (radio-browser.info).  It is not a chunk-size limit: the download loop
// takes min(remaining, buffer) until the chunk is done, so a 1 MB chunk becomes 128 reads at 8 KB.  It was 32 KB to
// avoid tripping over ESPFileUpdater's short-read bug - a read that returned early was treated as end-of-body, and the
// search aborted at exactly 36,858 of 103,587 bytes every time.  That is fixed with a read deadline, so the buffer now
// only costs heap: 32 KB took the internal heap ~24 KB lower during every search, curated fetch and playlist import.
static constexpr uint32_t SEARCHRESULTS_BUFFER        = 8;    // KB
static constexpr uint32_t SEARCHRESULTS_YIELDINTERVAL  = 0;    // 0 yields after every read
// #define MAX_PL_READ_BYTES 1024*64                             // optional chunked transfers for playlist.csv/wifi.csv
static constexpr size_t   WEBSOCKET_BUFFER             = 512;  // websocket / JSON payload buffer
static constexpr uint32_t NETSERVER_TASK_DELAY         = 1;    // ms; yield between netserver.loop() iterations
static constexpr uint32_t NSQ_SEND_DELAY               = 300;  // ms; xQueueSend timeout for nsQueue (requestOnChange)
static constexpr uint32_t NS_QUEUE_DELAY               = 0;    // xQueueReceive timeout for nsQueue (processQueue)
static constexpr uint8_t  NS_QUEUE_DRAIN_MAX           = 16;   // requests served per processQueue() pass
static constexpr uint32_t NSQ_DROP_LOG_INTERVAL        = 5000; // ms; at most one dropped-telemetry line this often

/* JSON-escape a string into dst.  The title is the only payload built from arbitrary stream text, and it used to go
   in with a raw %s: one quote, backslash or control byte coming off a stream made the whole frame invalid JSON and the
   WebUI dropped it silently, while the display (no JSON) and MQTT (escapes properly) both looked fine.  That is the
   "title shows on the radio and in MQTT but not in the browser" asymmetry measured on 2026.11.14.  Bytes of a UTF-8
   sequence are passed through unchanged, which is valid JSON as long as the frame is UTF-8. */
static void jsonEscape(char* dst, size_t room, const char* src){
  if(!dst || !room) return;
  size_t o = 0;
  for(const unsigned char* p = (const unsigned char*)(src ? src : ""); *p && o + 7 < room; p++){
    const unsigned char c = *p;
    if(c == '"' || c == '\\'){ dst[o++] = '\\'; dst[o++] = (char)c; }
    else if(c < 0x20){ o += (size_t)snprintf(dst + o, room - o, "\\u%04x", c); }
    else dst[o++] = (char)c;
  }
  dst[o] = '\0';
}
#ifdef USE_SD
  #include "sdmanager.h"
  #include "filemanager.h"   // the /sdman page and the mode that gates the player
#endif

// Global list for Radio-Browser servers to persist across searches
char rb_servers[20][64];
// For the search task
volatile TaskHandle_t g_searchTaskHandle = NULL;
// For the curated playlists task
volatile TaskHandle_t g_curatedTaskHandle = NULL;
TaskHandle_t nsTaskHandle = NULL;
portMUX_TYPE taskSpawnMux = portMUX_INITIALIZER_UNLOCKED;

// PSRAM-backed static file cache implementation
// Determine MIME type from filename extension
static const char* mimeTypeForFile(const char* filename) {
    const char* ext = strrchr(filename, '.');
    if (!ext) return "application/octet-stream";
    if (strcasecmp(ext, ".html") == 0) return "text/html";
    if (strcasecmp(ext, ".js") == 0)   return "application/javascript";
    if (strcasecmp(ext, ".css") == 0)  return "text/css";
    if (strcasecmp(ext, ".json") == 0) return "application/json";
    if (strcasecmp(ext, ".svg") == 0)  return "image/svg+xml";
    if (strcasecmp(ext, ".png") == 0)  return "image/png";
    return "application/octet-stream";
}

void StaticFileCache::loadOne(const char* filename, int idx) {
    if (idx < 0 || idx >= MAX_ENTRIES) return;
    CachedFile& e = entries[idx];
    memset(&e, 0, sizeof(CachedFile));
    snprintf(e.path, sizeof(e.path), "/%s", filename);
    e.contentType = mimeTypeForFile(filename);

    // open() is the existence test here: a separate exists() call would add a second metadata
    // lookup per file for no benefit, and those lookups are what dominate this loop (LittleFS
    // measured ~9-25 ms per operation on the SH1106/VS1053 build). The two exists() probes that
    // used to sit here cost more than the reads they guarded.
    // The size test doubles as the "is it really there" check: startup.cpp's health check warns
    // that open() can return a truthy File for a missing path on some cores, and a zero-length
    // result would otherwise be cached and then served as an empty file.
    char fullPath[64];

    // Try .gz variant first ??production builds use gzipped files on LittleFS
    snprintf(fullPath, sizeof(fullPath), "/www/%s.gz", filename);
    File gz = LittleFS.open(fullPath, "r");
    if (gz) {
        size_t sz = gz.size();
        char* buf = (sz > 0) ? (char*)ps_malloc(sz) : nullptr;
        if (buf) {
            gz.read((uint8_t*)buf, sz);
            e.gzData = buf;
            e.gzSize = sz;
        }
        gz.close();
    }

    // Fall back to the plain file when there is no .gz twin (or the .gz read failed)
    if (!e.gzData) {
        snprintf(fullPath, sizeof(fullPath), "/www/%s", filename);
        File plain = LittleFS.open(fullPath, "r");
        if (plain) {
            size_t sz = plain.size();
            char* buf = (sz > 0) ? (char*)ps_malloc(sz + 1) : nullptr;
            if (buf) {
                plain.read((uint8_t*)buf, sz);
                buf[sz] = '\0';
                e.data = buf;
                e.size = sz;
            }
            plain.close();
        }
    }
}

void StaticFileCache::loadAll() {
    freeAll();  // Free any previous allocations
    count = 0;
    for (size_t i = 0; i < Config::wwwFilesCount && count < MAX_ENTRIES; i++) {
        loadOne(Config::wwwFiles[i], count);
        if (entries[count].data || entries[count].gzData) count++;
    }
    _primed = true;
    FUNCTIONLOG("Netserver", "Loaded %d files into PSRAM cache", count);
}

/* Once only, and never before LittleFS is mounted: marking an unmounted filesystem primed would leave the cache
   empty for the session. */
void StaticFileCache::prime() {
    if (_primed) return;
    if (!LittleFS.totalBytes()) return;
    loadAll();
}

size_t StaticFileCache::totalBytes() const {
    size_t total = 0;
    for (int i = 0; i < count; i++) {
        total += entries[i].size;     // plain data
        total += entries[i].gzSize;   // gzipped data (if loaded separately)
    }
    return total;
}

const CachedFile* StaticFileCache::find(const char* urlPath) const {
    for (int i = 0; i < count; i++) {
        if (strcmp(entries[i].path, urlPath) == 0) {
            return &entries[i];
        }
    }
    return NULL;
}

bool StaticFileCache::invalidate(const char* urlPath) {
    for (int i = 0; i < count; i++) {
        if (strcmp(entries[i].path, urlPath) == 0) {
            if (entries[i].data)  free((void*)entries[i].data);
            if (entries[i].gzData) free((void*)entries[i].gzData);
            entries[i].data = NULL;
            entries[i].gzData = NULL;
            entries[i].size = 0;
            entries[i].gzSize = 0;
            loadOne(urlPath + 1, i);  // skip leading '/'
            FUNCTIONLOG("FileCache", "Invalidated and reloaded: %s", urlPath);
            return true;
        }
    }
    return false;
}

void StaticFileCache::freeAll() {
    for (int i = 0; i < count; i++) {
        if (entries[i].data)  free((void*)entries[i].data);
        if (entries[i].gzData) free((void*)entries[i].gzData);
        entries[i].data = NULL;
        entries[i].gzData = NULL;
        entries[i].size = 0;
        entries[i].gzSize = 0;
    }
    count = 0;
}

NetServer netserver;

AsyncWebServer webserver(80);
AsyncWebSocket websocket("/ws");

bool  shouldReboot  = false;

char* updateError() {
  static char ret[140] = {0};
  snprintf(ret, sizeof(ret), "Update failed with error (%d)<br /> %s", (int)Update.getError(), Update.errorString());
  return ret;
}

// A one-app partition scheme (builds/partitions/ehradio_4MB.csv) has no slot for OTA.
// The running partition is refused too: a single-slot table can wrap around to it.
static bool hasOtaSlot() {
  const esp_partition_t* next = esp_ota_get_next_update_partition(NULL);
  return next != NULL && next != esp_ota_get_running_partition();
}
static const char* const NO_OTA_SLOT_MSG = "No second app partition: flash over USB instead";
static bool updateRefused = false;

void handleDynamicLocale(AsyncWebServerRequest *request) {
  // Serve locale.json (gzip-compressed) from PROGMEM
  // Uses ?l=XX query param if present, otherwise config.store.locale_webui
  // English is served like every other locale.  The HTML carries English text as its own fallback, so en_US used to
  // be refused with a 404 to save the request - which only made the page log a failed load in devtools, while the
  // file stayed the master the other locales are diffed against.  One path, nothing to get out of step.
  const char* localeCode = request->hasArg("l") ? request->arg("l").c_str() : config.store.locale_webui;
  for (uint8_t i = 0; i < WWW_LOCALE_COUNT; i++) {
    if (strcmp_P(localeCode, ((const char*)pgm_read_ptr(&www_locales[i].code))) == 0) {
      uint16_t size = pgm_read_word(&www_locales[i].size);
      AsyncWebServerResponse *response = request->beginResponse(200, "application/json",
        (const uint8_t*)pgm_read_ptr(&www_locales[i].data), size);
      response->addHeader("Content-Encoding", "gzip");
      request->send(response);
      return;
    }
  }
  request->send(404);
}

void handleWWWLocaleIndex(AsyncWebServerRequest *request) {
  request->send(200, "application/json", wwwlocale_index);
}

void handleSearch(AsyncWebServerRequest *request) {
  // handle search request
  if (request->hasParam("search")) {
    if (g_searchTaskHandle != NULL) {
      request->send(429, "text/plain", "Search task is already running.");
      return;
    }
    if (ESP.getFreeHeap() <= MIN_MALLOC) {
      request->send(503, "text/plain", "Insufficient heap for search task.");
      return;
    }
    String searchQuery = request->getParam("search")->value();
    char* search_str = new (std::nothrow) char[searchQuery.length() + 1];
    if (!search_str) {
      request->send(500, "text/plain", "Failed to allocate memory for search task.");
      return;
    }
    strcpy(search_str, searchQuery.c_str());
    taskENTER_CRITICAL(&taskSpawnMux);
    if (g_searchTaskHandle == NULL) {
      if (xTaskCreatePinnedToCore(vTaskSearchRadioBrowser, "searchRadioBrowser", 8192, (void*)search_str, LOW_TASK_PRIORITY, (TaskHandle_t*)&g_searchTaskHandle, NETWORK_CORE) != pdPASS) {
        delete[] search_str;
      }
    } else {
      delete[] search_str;
    }
    taskEXIT_CRITICAL(&taskSpawnMux);
    request->send(200, "application/json", "{\"status\":\"searching\"}");
  }
}

void handleReady(AsyncWebServerRequest *request) {
  #if defined(HTTP_USER) && defined(HTTP_PASS)
    if (network.status == CONNECTED) {
      if (!request->authenticate(HTTP_USER, HTTP_PASS)) {
        return request->requestAuthentication();
      }
    }
  #endif

  const bool networkReady =
    (network.status == CONNECTED && WiFi.status() == WL_CONNECTED) ||
    (network.status == SDOFFLINE);
  const bool ready = netserver.isBootReady() && config.wwwFilesExist && networkReady;
  AsyncWebServerResponse *response = request->beginResponse(
    200,
    "application/json",
    ready ? "{\"ready\":true}" : "{\"ready\":false}"
  );
  response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  response->addHeader("Pragma", "no-cache");
  response->addHeader("Expires", "0");
  request->send(response);
}

void handleSearchPost(AsyncWebServerRequest *request) {
  // handle preview or add to playlist
  bool addtoplaylist = false;
  if (request->hasParam("addtoplaylist", true)) {
    if (request->getParam("addtoplaylist", true)->value() == "true") addtoplaylist = true;
  }
  if (!request->hasParam("url", true) || !request->hasParam("name", true)) {
    request->send(400, "text/plain", "Missing url or name");
    return;
  }
  String sUrl = request->getParam("url", true)->value();
  String sName = request->getParam("name", true)->value();
  sName.trim();
  sUrl.trim();
  if (sName.length() >= sizeof(config.station.name)) sName = sName.substring(0, sizeof(config.station.name) - 1);
  if (sUrl.length() > MQTT_URL_SIZE) sUrl = sUrl.substring(0, MQTT_URL_SIZE);
  player.sendCommand({PR_STOP, 0}); // Stop current playback
  
  // Check for duplicate URL in playlist (for both preview and add)
  uint16_t cs = utility.playlistLength();
  uint16_t foundIdx = utility.findStationByUrl(sUrl.c_str());
  bool found = foundIdx > 0;
  
  if (!addtoplaylist) { // This is a preview
    if (found) { // URL exists in playlist, play that station
      player.sendCommand({PR_PLAY, (uint16_t)foundIdx});
      request->send(200, "text/plain", "EXISTING");
    } else { // URL not in playlist, preview in slot 0
      config.setStation(sName.c_str());
      display.putRequest(NEWSTATION);
      netserver.requestOnChange(STATIONNAME, 0);
      if (!sUrl.startsWith("http://") && !sUrl.startsWith("https://")) {
        request->send(400, "text/plain", "Invalid url");
        return;
      }
      // The same launcher the playlist and the radio-browser clicks use, so an https preview's TLS handshake does not
      // run on the main loop task - there it blocked loop() for up to 3.4 s, and a stop queued meanwhile landed behind
      // the play.  queueResolvedUrl() would queue a PR_BURL for loop() and reintroduce exactly that.
      launchPlaybackTask(sUrl, sName);
      request->send(200, "text/plain", "PREVIEW");
    }
  } else { // This is add to playlist
    int sdBcut = 0;
    if (found) { // play the slot if it already exists
      player.sendCommand({PR_PLAY, (uint16_t)foundIdx});
      request->send(200, "text/plain", "DUPLICATE");
    } else { // add it and play it
      if (cs >= MAX_PLAYLIST_ENTRIES) {
        WARNINGLOG("playlist is full (%u stations): not adding \"%s\"", (unsigned)MAX_PLAYLIST_ENTRIES, sName.c_str());
        request->send(400, "text/plain", "PLAYLIST FULL");
        return;
      }
      File playlistfile = LittleFS.open(PLAYLIST_PATH, "a");
      if (playlistfile) {
        // can't use printf ??Arduino's Print::printf has a 64-byte stack buffer that overflows on long URLs
        playlistfile.print(sName);
        playlistfile.print('\t');
        playlistfile.print(sUrl);
        playlistfile.print('\t');
        playlistfile.print(sdBcut);
        playlistfile.write((const uint8_t*)"\r\n", 2);
        playlistfile.close();
        esp_task_wdt_reset(); // Reset watchdog before heavy operations
        uint16_t newIdx = cs + 1;
        utility.indexPlaylist();
        esp_task_wdt_reset(); // Reset watchdog between operations
        utility.initPlaylist();
        player.sendCommand({PR_PLAY, newIdx});
        netserver.requestOnChange(PLAYLISTSAVED, 0);
        request->send(200, "text/plain", "ADDED");
      } else {
        request->send(500, "text/plain", "Failed to open playlist file");
      }
    }
  }
}

static void netserverLoopTask(void* pvParameters) {
  for(;;) {
    if (network.status != SDOFFLINE) {
      netserver.loop();
    }
    vTaskDelay(pdMS_TO_TICKS(NETSERVER_TASK_DELAY));
  }
}

// Nothing drains nsQueue without this task, so a failed create is logged with the heap figures that explain it
// and remembered: Startup::loop() asks again from the main loop rather than leaving the WebUI dead.
bool NetServer::startLoopTask() {
  if (nsTaskHandle != NULL) { nsLoopTaskPending = false; return true; }
  const size_t stackBytes = NETSERVER_TASK_STACK_SIZE * 1024;
  if (xTaskCreatePinnedToCore(netserverLoopTask, "netserverLoop", stackBytes, NULL, NETSERVER_TASK_PRIORITY,
                              &nsTaskHandle, NETWORK_CORE) == pdPASS) {
    nsLoopTaskPending = false;
    return true;
  }
  nsTaskHandle = NULL;
  nsLoopTaskPending = true;
  ERRORLOG("NETSERVER: netserverLoop task create failed (%u bytes, free heap %u, largest internal block %u) - Startup::loop() will retry",
           (unsigned)stackBytes, (unsigned)ESP.getFreeHeap(),
           (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  return false;
}

void NetServer::restartMdns() {
  if (strlen(config.store.mdnsname) == 0) return;
  MDNS.end();
  MDNS.begin(config.store.mdnsname);
  #if USE_OTA
    ArduinoOTA.setHostname(config.store.mdnsname);
  #endif
}

bool NetServer::begin(bool quiet) {
  if (network.status==SDOFFLINE) return true;
  // One complete line at the end, with how long it took
  const uint32_t beganMs = millis();
  #ifdef NETSERVER_DEBUG
    auto phase = [beganMs](const char* what) {
      FUNCTIONLOG("Netserver", "  begin phase: %s at %lu ms", what, (unsigned long)(millis() - beganMs));
    };
  #else
    auto phase = [](const char*) {};
  #endif
  nsQueue = xQueueCreate(64, sizeof(nsRequestParams_t));
  if (nsQueue==NULL) { ERRORLOG("NETSERVER: nsQueue alloc failed? Rebooting."); delay(10); ESP.restart(); }
  phase("queue");

  webserver.on("/", HTTP_ANY, handleIndex);
  webserver.on("/ready", HTTP_GET, handleReady);
  webserver.on("/locale.json", HTTP_GET, handleDynamicLocale);
  webserver.on("/wwwlocale.json", HTTP_GET, handleWWWLocaleIndex);
  webserver.on("/dsplocale.json", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "application/json", dsplocale_index);
  });
  webserver.on("/locale.js", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(200, "application/javascript", locale_js_gz, LOCALE_JS_GZ_SIZE);
    response->addHeader("Content-Encoding", "gzip");
    request->send(response);
  });
  webserver.on("/search", HTTP_GET, handleSearch);
  webserver.on("/search", HTTP_POST, handleSearchPost);
  #ifdef USE_SD
    // SD card file manager.  GET /sdman opens the mode and the API lives under the same prefix; the page itself is served by handleIndex, which hands the root over while the mode is up
    filemanager.registerRoutes(webserver);
  #endif

  // Captive portal detection ??redirect probes from iOS, Android, Windows to the web UI
  auto captiveRedirect = [](AsyncWebServerRequest *request) { request->redirect("/"); };
  webserver.on("/hotspot-detect.html", HTTP_GET, captiveRedirect);          // iOS / macOS
  webserver.on("/library/test/success.html", HTTP_GET, captiveRedirect);    // iOS / macOS (older)
  webserver.on("/generate_204", HTTP_GET, captiveRedirect);                 // Android
  webserver.on("/gen_204", HTTP_GET, captiveRedirect);                      // Android (older)
  webserver.on("/ncsi.txt", HTTP_GET, captiveRedirect);                     // Windows
  webserver.on("/connecttest.txt", HTTP_GET, captiveRedirect);              // Windows
  webserver.on("/redirect", HTTP_GET, captiveRedirect);                     // Windows portal tab

  phase("routes");
  // prime(), not loadAll(): setup() has normally loaded the cache before the ring, and a reload would only take it back.
  if (psramFound()) fileCache.prime();
  phase("psram cache");
  webserver.onNotFound(handleNotFound);
  webserver.onFileUpload(handleUpload);
  #ifdef CORS_DEBUG
    DefaultHeaders::Instance().addHeader(F("Access-Control-Allow-Origin"), F("*"));
    DefaultHeaders::Instance().addHeader(F("Access-Control-Allow-Headers"), F("content-type"));
  #endif
  webserver.begin();
  phase("webserver.begin");
  if (strlen(config.store.mdnsname)>0)
    MDNS.begin(config.store.mdnsname);
  phase("mdns");

  websocket.onEvent(onWsEvent);
  webserver.addHandler(&websocket);
  // Ensure any connected web clients receive the current battery status immediately
  requestOnChange(GETBATTERY, 0);
  #if USE_OTA
    if (strlen(config.store.mdnsname)>0) ArduinoOTA.setHostname(config.store.mdnsname);
    #ifdef OTA_PASS
      ArduinoOTA.setPassword(OTA_PASS);
    #endif
    ArduinoOTA
      .onStart([]() {
        display.putRequest(NEWMODE, UPDATING);
        FUNCTIONLOG("OTA", "Start OTA updating %s", ArduinoOTA.getCommand() == U_FLASH ? "firmware" : "filesystem");
      })
      .onEnd([]() {
        FUNCTIONLOG("OTA", "End OTA update, rebooting...");
      })
      .onProgress([](unsigned int progress, unsigned int total) {
        unsigned int percent = (total > 0) ? ((progress * 100U) / total) : 0;
        FUNCTIONLOG("OTA.update", "Progress OTA: %u%%", percent);
      })
      .onError([](ota_error_t error) {
        const char* reason = "Unknown";
        if (error == OTA_AUTH_ERROR) {
          reason = "Auth Failed";
        } else if (error == OTA_BEGIN_ERROR) {
          reason = "Begin Failed";
        } else if (error == OTA_CONNECT_ERROR) {
          reason = "Connect Failed";
        } else if (error == OTA_RECEIVE_ERROR) {
          reason = "Receive Failed";
        } else if (error == OTA_END_ERROR) {
          reason = "End Failed";
        }
        FUNCTIONLOG("OTA", "Error[%u]: %s", static_cast<unsigned>(error), reason);
      });
    ArduinoOTA.begin();
  #endif //#if USE_OTA

  listening = true;
  phase("ota + websocket");
  if (!quiet) BOOTLOG("netserver.begin %lu ms", (unsigned long)(millis() - beganMs));
  return true;
}

void NetServer::chunkedHtmlPage(const String& contentType, AsyncWebServerRequest *request, const char * path) {
  // Per-response path and mount: the old shared member let a second chunked request (wifi.csv, index.dat,
  // an SD pair) overwrite the path of one already in flight.
  const String filePath(path);
  const bool sdpl = strcmp(path, PLAYLIST_SD_PATH) == 0;
  FS* fs = sdpl ? config.SDPLFS() : (FS*)&LittleFS;
  // Probe before the headers go out: a missing file used to become a 200 with an empty body, which the
  // WebUI read as an empty playlist rather than an error.
  File probe = fs->open(filePath.c_str(), "r");
  if (!probe) {
    FUNCTIONLOG("Netserver", "chunked file unavailable: %s (%s)", filePath.c_str(), sdpl ? "SD" : "LittleFS");
    request->send(404, "text/plain", "File not found");
    return;
  }
  probe.close();
  AsyncWebServerResponse *response = request->beginChunkedResponse(contentType,
    [filePath, fs, sdpl](uint8_t* buffer, size_t maxLen, size_t index) -> size_t {
      #ifdef USE_SD
        if (sdpl) sdFeedWatchdog();   // a card read runs in AsyncTCP's task, which is subscribed: feed and yield per chunk
      #endif
      File requiredfile = fs->open(filePath.c_str(), "r");
      if (!requiredfile) return 0;
      const size_t filesize = requiredfile.size();
      if (index >= filesize) { requiredfile.close(); return 0; }
      size_t needread = filesize - index;
      #ifdef MAX_PL_READ_BYTES
        if (maxLen>MAX_PL_READ_BYTES) maxLen=MAX_PL_READ_BYTES;
      #endif
      size_t canread = (needread > maxLen) ? maxLen : needread;
      #ifdef NETSERVER_DEBUG
        FUNCTIONLOG ("Netserver.debug", "chunked %s seek %u read %u maxLen %u", filePath.c_str(), (unsigned)index, (unsigned)canread, (unsigned)maxLen);
      #endif
      requiredfile.seek(index, SeekSet);
      size_t got = requiredfile.read(buffer, canread);
      requiredfile.close();
      return got;   // the real count: a short read ends the response instead of repeating stale bytes
    });
  request->send(response);
}

const char *getFormat(BitrateFormat _format) {
  switch (_format) {
    case BF_MP3:  return "MP3";
    case BF_AAC:  return "AAC";
    case BF_FLAC: return "FLAC";
    case BF_WAV:  return "WAV";
    case BF_VOR:  return "OGG";
    case BF_OPU:  return "OPUS";
    default:      return "";   // no codec info
  }
}

#ifdef USE_SD
// changeMode() mounts/unmounts and may walk the card to build an index; on the queue task that silences
// the WebSocket for the whole walk, so it runs in a one-shot task the way playback does.
// One at a time: two switches inside one card walk would both mount, both index and both write play_mode.
static void launchModeChangeTask(int newmode) {
  static portMUX_TYPE modeSpawnMux = portMUX_INITIALIZER_UNLOCKED;
  static volatile bool modeChangeActive = false;
  portENTER_CRITICAL(&modeSpawnMux);
  const bool busy = modeChangeActive;
  if (!busy) modeChangeActive = true;
  portEXIT_CRITICAL(&modeSpawnMux);
  if (busy) {
    FUNCTIONLOG("Netserver", "mode switch already in flight - ignored (changeMode() ends by broadcasting the real mode)");
    return;
  }
  if (xTaskCreatePinnedToCore(
        [](void* pv) { config.changeMode((int)(intptr_t)pv); modeChangeActive = false; vTaskDelete(NULL); },
        "modeChange", 8192, (void*)(intptr_t)newmode, LOW_TASK_PRIORITY, NULL, NETWORK_CORE) != pdPASS) {
    modeChangeActive = false;
    FUNCTIONLOG("Netserver", "[Error] xTaskCreate failed for modeChange.");
  }
}
#endif

// A request that reads a file ends the pass, so a drain never becomes 16 card reads in one netserver.loop().
static bool isFileRequest(requestType_e type) {
  return type == PLAYLIST || type == PLAYLISTSAVED || type == GETINDEX || type == ARTWORK;
}

// One request per pass could not keep up: the loop task yields 1 ms, so a page load plus the periodic
// telemetry filled the 64-entry queue faster than it drained and every producer then waited 300 ms per send.
void NetServer::processQueue() {
  if (nsQueue==NULL) return;
  nsRequestParams_t request;
  for (uint8_t n = 0; n < NS_QUEUE_DRAIN_MAX; n++) {
    if (!xQueueReceive(nsQueue, &request, pdMS_TO_TICKS(NS_QUEUE_DELAY))) return;
    const bool fileRequest = isFileRequest(request.type);
    processRequest(request);
    if (fileRequest) return;
  }
}

void NetServer::processRequest(nsRequestParams_t request) {
  {
    char wsbuf[WEBSOCKET_BUFFER] = {0};
    uint8_t clientId = request.clientId;
    switch (request.type) {
      case PLAYLIST:        getPlaylist(clientId); break;
      case PLAYLISTSAVED:   {
        #ifdef USE_SD
          if (config.getMode()==PM_SDCARD) {
            config.initSDPlaylist();
          }
        #endif
        if (config.getMode()==PM_WEB) {
          utility.indexPlaylist(); 
          utility.initPlaylist(); 
        }
        getPlaylist(clientId); break;
      }
      case GETACTIVE: {
          String act = F("\"group_wifi\",");
          if (network.status == CONNECTED) {
                                                                act += F("\"group_system\",");
                                                                act += F("\"group_locale\",");
            if (config.store.dbcutauto)                       { act += F("\"hide_group_dbcutenable\",");
                                                                act += F("\"group_dbcutauto\","); }
                                                         else { act += F("\"hide_group_dbcutauto\",");
                                                                act += F("\"group_dbcutenable\","); }
            if (battery.isInitialized())                        act += F("\"group_battery\",");
            if (DSP_MODEL != DSP_DUMMY)                         act += F("\"group_display\",");
            #if defined(DSP_TFT)
                                                                act += F("\"group_tft\",");
            #endif
            #if (I2S_BCLK!=255 || (VS1053_CS != 255 && VS_PATCH_ENABLE == true))
                                                                act += F("\"group_vu_ss\",");
              if (presentOf(*vuConf_ptr))                       act += F("\"group_vu\",");
                                                           else act += F("\"hide_group_vu\",");
              if (config.store.screensaverVU)                   act += F("\"group_vu_ss_style\",");
                                                           else act += F("\"hide_group_vu_ss_style\",");
            #endif
            if (presentOf(*bufferbarConf_ptr))                  act += F("\"group_buffer\",");
                                                           else act += F("\"hide_group_buffer\",");
            if (BRIGHTNESS_PIN != 255)                          act += F("\"group_brightness\",");
            if (DSP_DIMMING_ENABLED)                            act += F("\"group_dimming\",");
            if (config.theme.clockbg != config.theme.background && activeLayout.clockConf.textsize != 0)
                                                                act += F("\"group_clockglow\",");
                                                           else act += F("\"hide_group_clockglow\",");
            if (config.theme.digitbg != config.theme.background && activeLayout.numConf.textsize != 0)
                                                                act += F("\"group_digitsglow\",");
                                                           else act += F("\"hide_group_digitsglow\",");
            if (activeLayout.clockConf.textsize != 0)            act += F("\"group_smaller\",");
                                                           else act += F("\"hide_group_smaller\",");
            if (display.getLayoutCount() > 1)                   act += F("\"group_layout\",");
            #if defined(DSP_TFT)
              if (display.getThemeCount() > 1)                  act += F("\"group_theme\",\"group_display_theme\",");
            #else
                                                                act += F("\"group_theme\",\"group_webui_theme\",");
            #endif
            if ((activeLayout.fullClock || activeLayout.seconds) && activeLayout.clockConf.textsize != 0)
                                                                act += F("\"group_full_time\",");
                                                           else act += F("\"hide_group_full_time\",");
            #if !defined(DEEP_SLEEP_DISABLE)
                                                                act += F("\"group_deepsleep\",");
            #endif
            if (TS_MODEL != TS_MODEL_UNDEFINED)                 act += F("\"group_touch\",");
            if (presentOf(*weatherConf_ptr))                    act += F("\"group_weather\",");
                                                           else act += F("\"hide_group_weather\",");
            act += F("\"group_controls\",");
            if (DSP_MODEL != DSP_DUMMY && (BTN_NEXT != 255 || BTN_PREV != 255))
                                                                act += F("\"group_stnbuttons\",");
            if (ENC_DT != 255 || ENC2_DT != 255)                act += F("\"group_encoder\",");
            if (IR_PIN != 255)                                  act += F("\"group_ir\",");
            if (BTN_GOTO1!=255 || BTN_GOTO2!=255 || BTN_GOTO3!=255 || BTN_GOTO4!=255 || BTN_GOTO5!=255 || BTN_GOTO6!=255 || BTN_GOTO7!=255 || BTN_GOTO8!=255)
                                                                act += F("\"group_gotos\",");
            if (BTN_GOTO1!=255)                                 act += F("\"group_goto1\",");
            if (BTN_GOTO2!=255)                                 act += F("\"group_goto2\",");
            if (BTN_GOTO3!=255)                                 act += F("\"group_goto3\",");
            if (BTN_GOTO4!=255)                                 act += F("\"group_goto4\",");
            if (BTN_GOTO5!=255)                                 act += F("\"group_goto5\",");
            if (BTN_GOTO6!=255)                                 act += F("\"group_goto6\",");
            if (BTN_GOTO7!=255)                                 act += F("\"group_goto7\",");
            if (BTN_GOTO8!=255)                                 act += F("\"group_goto8\",");
            #if defined(UPDATEURL)
              if (hasOtaSlot() && config.store.checkForUpdates) act += F("\"group_update\",");
              else                                              act += F("\"hide_group_update\",");
            #endif
            if (hasOtaSlot())                                   act += F("\"group_ota\",");
            else                                                act += F("\"hide_group_ota\",");
          }
                                                                act = act.substring(0, act.length() - 1);
          snprintf(wsbuf, sizeof(wsbuf), "{\"act\":[%s]}", act.c_str());
          break;
        }
      case GETINDEX:      {
          requestOnChange(STATION, clientId);
          requestOnChange(TITLE, clientId);
          requestOnChange(VOLUME, clientId);
          requestOnChange(EQUALIZER, clientId);
          requestOnChange(BALANCE, clientId); 
          requestOnChange(BITRATE, clientId); 
          requestOnChange(MODE, clientId); 
          requestOnChange(SDINIT, clientId);
          requestOnChange(GETPLAYERMODE, clientId);
          requestOnChange(PLAYLISTREADY, clientId);
          requestOnChange(GETBATTERY, clientId); 
          if (config.getMode()==PM_SDCARD) { requestOnChange(SDPOS, clientId); requestOnChange(SDLEN, clientId); requestOnChange(SDSHUFFLE, clientId); } 
          return; 
          break;
        }
      case GETCONTROLS:   snprintf(wsbuf, sizeof(wsbuf), "{\"sst\":%d,\"oneclick\":%d,\"tsf\":%d,\"tsd\":%d,\"enca\":%d,\"irtl\":%d,\"maxVol\":%d}",
                                  config.store.smartstart,
                                  config.store.oneclickswitch,
                                  config.store.fliptouch,
                                  config.store.dbgtouch,
                                  config.store.encacc,
                                  config.store.irtlp,
                                  VOLUME_SCALE);
                                  break;
      // One frame per slot: eight 170-byte URLs do not fit the 512-byte wsbuf, and the tail send is blanked.
      case GETGOTOS: {
          char escaped[STATION_FIELD_LENGTH * 2];
          for (uint8_t slot = 1; slot <= GOTO_COUNT; ++slot) {
            const char* url = config.gotoUrl(slot);
            utility.escapeQuotes(url == nullptr ? "" : url, escaped, sizeof(escaped));
            snprintf(wsbuf, sizeof(wsbuf), "{\"goto%u\":\"%s\"}", (unsigned)slot, escaped);
            if (clientId == 0) { websocket.textAll(wsbuf); } else { websocket.text(clientId, wsbuf); }
          }
          wsbuf[0] = '\0';
          break;
        }
      // One slot only: another field on the options page may hold an edited value a full sweep would overwrite.
      case GETGOTO: {
          char escaped[STATION_FIELD_LENGTH * 2];
          const char* url = config.gotoUrl(request.slot);
          utility.escapeQuotes(url == nullptr ? "" : url, escaped, sizeof(escaped));
          snprintf(wsbuf, sizeof(wsbuf), "{\"goto%u\":\"%s\"}", (unsigned)request.slot, escaped);
          break;   // the tail send below delivers it
        }
      case GETSCREEN:     snprintf(wsbuf, sizeof(wsbuf), "{\"flip\":%d,\"inv\":%d,\"nump\":%d,\"dspon\":%d,\"br\":%d,\"bufbar\":%d,\"vu\":%d,\"vupeak\":%d,\"vustyle\":%d,\"dim\":%d,\"dimto\":%d,\"dimbr\":%d,\"volpg\":%d,\"clock12\":%d,\"invtitle\":%d,\"layoutId\":%d,\"themeId\":%d,\"systemFontId\":%d,\"clockFontId\":%d,\"clockglow\":%d,\"digitsglow\":%d,\"plpaged\":%d,\"allcaps\":%d}",
                                  config.store.flipscreen,
                                  config.store.invertdisplay,
                                  config.store.numplaylist,
                                  config.store.dspon,
                                  config.store.brightness,
                                  config.store.bufferbar,
                                  config.store.vumeter,
                                  config.store.vupeak,
                                  config.store.vustyle,
                                  config.store.dimmingEnabled,
                                  config.store.dimmingTimeout,
                                  config.store.dimmingBrightness,
                                  config.store.volumepage,
                                  config.store.clock12,
                                  config.store.inverttitle,
                                  config.store.layoutId,
                                  config.store.themeId,
                                  config.store.systemFontId,
                                  config.store.clockFontId,
                                  config.store.clockglow,
                                  config.store.digitsglow,
                                  config.store.playlistPages,
                                  config.store.pretextALLCAPS);
                                  break;
      case GETSCREENSAVER: snprintf(wsbuf, sizeof(wsbuf), "{\"scre\":%d,\"scrb\":%d,\"scrt\":%d,\"scrpe\":%d,\"scrpb\":%d,\"scrpt\":%d,\"scrfull\":%d,\"scrtext\":%d,\"scrsmall\":%d,\"scrvu\":%d,\"scrstyle\":%d,\"scrpeak\":%d,\"scrtimer\":%d,\"scrtimeout\":%d}",
                                  config.store.screensaverEnabled,
                                  config.store.screensaverBlank,
                                  config.store.screensaverTimeout,
                                  config.store.screensaverPlayingEnabled,
                                  config.store.screensaverPlayingBlank,
                                  config.store.screensaverPlayingTimeout,
                                  config.store.screensaverFullDateTime,
                                  config.store.screensaverText,
                                  config.store.screensaverClockSmaller,
                                  config.store.screensaverVU,
                                  config.store.screensaverVUStyle,
                                  config.store.screensaverVUpeak,
                                  config.store.sleeptimer,
                                  config.store.sleepSsTimeout);
                                  break;
      case GETLOCALE:     snprintf(wsbuf, sizeof(wsbuf), "{\"locale_webui\":\"%s\",\"locale_disp\":\"%s\",\"tz_name\":\"%s\",\"tzposix\":\"%s\",\"sntp1\":\"%s\",\"sntp2\":\"%s\",\"timeinterval\":%d}",
                                  config.store.locale_webui,
                                  config.store.locale_display,
                                  config.store.tz_name,
                                  config.store.tzposix,
                                  config.store.sntp1,
                                  config.store.sntp2,
                                  config.store.timesyncinterval);
                                  break;
      case GETWEATHER:    snprintf(wsbuf, sizeof(wsbuf), "{\"wen\":%d,\"wlat\":\"%s\",\"wlon\":\"%s\",\"wtempunit\":%d,\"wpressunit\":%d,\"wspeedunit\":\"%s\",\"wen_feelslike\":%d,\"wen_humidity\":%d,\"wen_pressure\":%d,\"wen_wind\":%d,\"wapi\":\"%s\",\"welev\":\"%d\",\"wlang\":\"%s\",\"wkey\":\"%s\",\"winterval\":%d}",
                                  config.store.showweather,
                                  config.store.weatherlat,
                                  config.store.weatherlon,
                                  config.store.weathertempimp,
                                  config.store.weatherpressimp,
                                  config.store.weatherwindspeed,
                                  config.store.weatherfeels,
                                  config.store.weatherhumidity,
                                  config.store.weatherpressure,
                                  config.store.weatherwind,
                                  config.store.weatherapi,
                                  config.store.weatherelevation,
                                  config.store.weatherlang,
                                  config.store.weatherkey,
                                  config.store.weathersyncinterval);
                                  break;
      case GETSYSTEM:     snprintf(wsbuf, sizeof(wsbuf), "{\"wifiscan\":%d,\"ehdp\":%d,\"ehdpname\":\"%s\",\"mdns\":\"%s\",\"checkforupdates\":%d,\"autoupdate\":%d,\"dbcutauto\":%d,\"dbcutautoalways\":%d,\"dbcutenable\":%d}",
                                  config.store.wifiscanbest,
                                  config.store.ehdp,
                                  config.store.ehdpname,
                                  config.store.mdnsname,
                                  config.store.checkForUpdates,
                                  config.store.autoupdate,
                                  config.store.dbcutauto,
                                  config.store.dbcutautoalways,
                                  config.store.dbcutenable);
                                  break;
      case GETMQTT:       snprintf(wsbuf, sizeof(wsbuf), "{\"mqttenable\":%d,\"mqtthost\":\"%s\",\"mqttport\":\"%d\",\"mqttuser\":\"%s\",\"mqttpass\":\"%s\",\"mqtttopic\":\"%s\"}",
                                  config.store.mqttenable,
                                  config.store.mqtthost,
                                  config.store.mqttport,
                                  config.store.mqttuser,
                                  config.store.mqttpass,
                                  config.store.mqtttopic);
                                  break;
      case DSPON:         snprintf(wsbuf, sizeof(wsbuf), "{\"dspontrue\":%d}", 1); break;
      case STATION:       requestOnChange(STATIONNAME, clientId); requestOnChange(ITEM, clientId); break;
      case STATIONNAME:   snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"nameset\", \"value\": \"%s\"}]}", config.station.name); break;
      case ITEM:          snprintf(wsbuf, sizeof(wsbuf), "{\"current\": %d}", config.lastStation()); break;
      case TITLE: {
          char titleEsc[430];   // wsbuf is 512 and the frame around the value costs 41: 41 + 430 stays inside
          jsonEscape(titleEsc, sizeof(titleEsc), config.station.title);
          snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"meta\", \"value\": \"%s\"}]}", titleEsc);
          break;
      }
      case VOLUME:        snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"volume\", \"value\": %d, \"max\": %d}]}", config.store.volume, VOLUME_SCALE); break;
      case NRSSI:         snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"rssi\", \"value\": %d}, {\"id\":\"rssibars\", \"value\": %d}]}", rssi, rssiLevel(rssi)); break;
      case SDPOS:         snprintf(wsbuf, sizeof(wsbuf), "{\"sdpos\": %u,\"sdend\": %u,\"sdtpos\": %u,\"sdtend\": %u}",
                                  (unsigned)player.getFilePos(),
                                  (unsigned)player.getFileSize(),
                                  (unsigned)player.getAudioCurrentTime(),
                                  (unsigned)player.getAudioFileDuration());
                                  break;
      case SDLEN:         snprintf(wsbuf, sizeof(wsbuf), "{\"sdmin\": %u,\"sdmax\": %u}", (unsigned)player.sd_min, (unsigned)player.sd_max); break;
      case SDSHUFFLE:     snprintf(wsbuf, sizeof(wsbuf), "{\"shuffle\": %d}", config.store.sdshuffle); break;
      case BITRATE:       snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"bitrate\", \"value\": %d}, {\"id\":\"fmt\", \"value\": \"%s\"}]}", config.station.bitrate, getFormat(config.configFmt)); break;
      case GETBATTERY: {
        uint32_t battref = config.store.battery_adc_ref_mv ? config.store.battery_adc_ref_mv : (uint32_t)BATTERY_ADC_REF_MV;
        if (widgetsEditorForceOff) {
          // The editor's force-off hides the battery on the panel, so the WebUI row agrees and reports none.
          snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"battery\", \"value\": \"\"}, {\"id\":\"battref\", \"value\": %u}]}", (unsigned)battref);
        } else if (widgetsEditorForceOn) {
          // The same fake the on-screen widget shows, so the WebUI battery row can be laid out with no battery fitted
          uint32_t mvmin = (uint32_t)BATTERY_PRESENT_MIN_MV;
          uint32_t mvmax = (uint32_t)BATTERY_PRESENT_MAX_MV;
          if (mvmin < 2500) mvmin = 2500;
          if (mvmax > 5000) mvmax = 5000;
          if (mvmin >= mvmax) { mvmin = 3000; mvmax = 4200; }
          char valbuf[64];
          snprintf(valbuf, sizeof(valbuf), "volt: %umV, percentage: %d%%", (unsigned)(mvmin + 50u * (mvmax - mvmin) / 100), 50);
          snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"battery\", \"value\": \"%s\"}, {\"id\":\"battref\", \"value\": %u}]}", valbuf, (unsigned)battref);
        } else {
          BatteryStatus bat = battery.getStatus();
          if (!bat.present && !battery.isInitialized()) {
            snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"battery\", \"value\": \"\"}, {\"id\":\"battref\", \"value\": %u}]}", (unsigned)battref);
          } else {
            char valbuf[64];
            snprintf(valbuf, sizeof(valbuf), "volt: %umV, percentage: %d%%", (unsigned)bat.voltage_mv, bat.percentage);
            snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"battery\", \"value\": \"%s\"}, {\"id\":\"battref\", \"value\": %u}]}", valbuf, (unsigned)battref);
          }
        }
        break;
      }
      case MODE:          snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"playerwrap\", \"value\": \"%s\"}]}", player.status() == PLAYING ? "playing" : "stopped"); break;
      case MUTESTATE:     snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"mutebutton\", \"value\": %d}]}", player.isMuted() ? 1 : 0); break;
      case EQUALIZER:     snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\":\"bass\", \"value\": %d}, {\"id\": \"middle\", \"value\": %d}, {\"id\": \"treble\", \"value\": %d}]}", config.store.bass, config.store.middle, config.store.treble); break;
      case BALANCE:       snprintf(wsbuf, sizeof(wsbuf), "{\"payload\":[{\"id\": \"balance\", \"value\": %d}]}", config.store.balance); break;
      case SDINIT:        snprintf(wsbuf, sizeof(wsbuf), "{\"sdinit\": %d}", SD_CS!=255); break;
      case GETPLAYERMODE: snprintf(wsbuf, sizeof(wsbuf), "{\"playermode\": \"%s\"}", config.getMode()==PM_SDCARD?"modesd":"modeweb"); break;
      case SEARCH_DONE:   snprintf(wsbuf, sizeof(wsbuf), "{\"search_done\":true}"); break;
      case SEARCH_FAILED: snprintf(wsbuf, sizeof(wsbuf), "{\"search_failed\":true}"); break;
      // One message, two meanings, so a page never has to guess: "false" is the card being walked (blank the
      // list, spin, and refuse to load) and "true" is that walk being over (unlock and fetch).  The flag lives in
      // the file manager, so a client that connects mid-walk is answered from the same source.
      case PLAYLISTREADY:
        #ifdef USE_SD
          snprintf(wsbuf, sizeof(wsbuf), "{\"playlistready\":%s}", filemanager.rebuilding() ? "false" : "true");
        #else
          snprintf(wsbuf, sizeof(wsbuf), "{\"playlistready\":true}");
        #endif
        break;
      // The manager page follows the device on this instead of polling it, which is why the state is the MANAGER's
      // and not the play mode: the page is only valid while the manager is up, whatever the radio is playing.
      // Broadcast on enter and leave, and sent to a client the moment it connects, so a page opened later still
      // learns the state.  No manager in the build, no reason for a page to stay: 0.
      case SDMANACTIVE:
        #ifdef USE_SD
          snprintf(wsbuf, sizeof(wsbuf), "{\"sdmanactive\":%d}", filemanager.active() ? 1 : 0);
        #else
          snprintf(wsbuf, sizeof(wsbuf), "{\"sdmanactive\":0}");
        #endif
        break;
      case CURATED_INDEX_DONE: snprintf(wsbuf, sizeof(wsbuf), "{\"curated_index_done\":true}"); break;
      case CURATED_PLAYLIST_DONE: snprintf(wsbuf, sizeof(wsbuf), "{\"curated_playlist_done\":true}"); break;
      case CURATED_FAILED: snprintf(wsbuf, sizeof(wsbuf), "{\"curated_failed\":true}"); break;
      case ARTWORK:       break;
      // Playlist validator progress: start, one result per station, then done.  The fields are read live from
      // the validator, which stages the newest message before queueing the event.
      case PLVALIDATE: {
        switch (playlistValidator.message()) {
          case PLV_MSG_START: snprintf(wsbuf, sizeof(wsbuf), "{\"plvalidate\":{\"start\":1,\"count\":%u}}", (unsigned)playlistValidator.total()); break;
          case PLV_MSG_ITEM:  snprintf(wsbuf, sizeof(wsbuf), "{\"plvalidate\":{\"i\":%u,\"r\":\"%s\"}}", (unsigned)playlistValidator.reportIndex(), playlistValidator.reportResult() == PLV_RESULT_PASS ? "pass" : "fail"); break;
          case PLV_MSG_DONE:  snprintf(wsbuf, sizeof(wsbuf), "{\"plvalidate\":{\"done\":1}}"); break;
          default: break;
        }
        break;
      }
      #ifdef USE_SD
        case CHANGEMODE:    launchModeChangeTask(config.newConfigMode); return;
      #endif
      default:          break;
    }
    if (strlen(wsbuf) > 0) {
      if (clientId == 0) { websocket.textAll(wsbuf); } else { websocket.text(clientId, wsbuf); }
    }
  }
}

void NetServer::loop() {
  if (network.status==SDOFFLINE) return;
  if (shouldReboot) {
    FUNCTIONLOG("Netserver", "Rebooting...");
    delay(100);
    ESP.restart();
  }
  websocket.cleanupClients();
  switch (importRequest) {
    case IMWIFI:     utility.importWifi(); importRequest = IMDONE; break;
    case IMPLAYLIST: if (utility.importPlaylist()) requestOnChange(PLAYLISTSAVED, 0); importRequest = IMDONE; break;
    default:         break;
    }
    // One place sees every writer of Player::_muted: the toggle, a volume change, a manual station change, a mode
    // change and an error stop.  A broadcast at each of them would be eight copies to keep in step.
    const bool muted = player.isMuted();
    if (muted != _muteSeen) { _muteSeen = muted; requestOnChange(MUTESTATE, 0); }
    processQueue();
  mqtt.loop(); // single owner of the MQTT client: applies requests, runs queued commands, publishes
  #ifdef RADIO_BROWSER_SEND_CLICKS
    processRadioBrowserClick();
  #endif
  #if USE_OTA
    ArduinoOTA.handle();
  #endif
}

void NetServer::irToWs(const char* protocol, uint64_t irvalue) {
  #if IR_PIN!=255
    char buf[80] = { 0 };
    snprintf(buf, sizeof(buf), "{\"ircode\": %llu, \"protocol\": \"%s\"}", irvalue, protocol);
    websocket.textAll(buf);
  #endif
}
void NetServer::irValsToWs() {
  #if IR_PIN!=255
    if (!irRecordEnable) return;
    const uint64_t* irVals = config.irCodes(static_cast<uint8_t>(config.irindex));
    if (irVals == nullptr) return;
    char buf[80] = { 0 };
    snprintf(buf, sizeof(buf), "{\"irvals\": [%llu, %llu, %llu]}", irVals[0], irVals[1], irVals[2]);
    websocket.textAll(buf);
  #endif
}

void NetServer::onWsMessage(void *arg, uint8_t *data, size_t len, uint8_t clientId) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    /*
     * Do NOT write to data[len] ??AsyncWebServer does not guarantee an extra
     * NUL byte in the provided buffer. Copy into a local, NUL-terminated
     * stack buffer and parse that instead to avoid heap corruption.
     */
    char payload[WEBSOCKET_BUFFER];
    size_t payloadLen = (len < sizeof(payload) - 1) ? len : (sizeof(payload) - 1);
    memcpy(payload, data, payloadLen);
    payload[payloadLen] = '\0';

    char command[65], val[65];
    if (utility.parseWsCommand(payload, command, val, 65)) {
      if (cmd.exec(command, val, clientId, CommandSource::WebSocket)) {
        return;
      }
    }
  }
}

void NetServer::getPlaylist(uint8_t clientId) {
  char buf[WEBSOCKET_BUFFER] = {0};  // buffer for playlist URL JSON (IPv6-safe)
  snprintf(buf, sizeof(buf), "{\"file\": \"http://%s%s\"}", WiFi.localIP().toString().c_str(), PLAYLIST_PATH);
  if (clientId == 0) { websocket.textAll(buf); } else { websocket.text(clientId, buf); }
}

int NetServer::_readPlaylistLine(File &file, char * line, size_t size) {
  int bytesRead = file.readBytesUntil('\n', line, size);
  if (bytesRead>0) {
    line[bytesRead] = 0;
    if (line[bytesRead-1]=='\r') line[bytesRead-1]=0;
  }
  return bytesRead;
}

void NetServer::requestOnChange(requestType_e request, uint8_t clientId, uint8_t slot) {
  if (nsQueue==NULL) return;
  nsRequestParams_t nsrequest;
  nsrequest.type = request;
  nsrequest.clientId = clientId;
  nsrequest.slot = slot;
  if (xQueueSend(nsQueue, &nsrequest, pdMS_TO_TICKS(NSQ_SEND_DELAY)) != pdTRUE) {
    FUNCTIONLOG("Queue", "nsQueue overflow, dropped req=%d", request);
  }
}

// Periodic telemetry never waits: a stale RSSI or SD position is worthless, and the 300 ms wait above
// would stall its caller every second while the queue is full.
void NetServer::requestOnChangeDrop(requestType_e request, uint8_t clientId, uint8_t slot) {
  if (nsQueue==NULL) return;
  nsRequestParams_t nsrequest;
  nsrequest.type = request;
  nsrequest.clientId = clientId;
  nsrequest.slot = slot;
  if (xQueueSend(nsQueue, &nsrequest, 0) == pdTRUE) return;
  static uint32_t lastLogged = 0;
  if (millis() - lastLogged >= NSQ_DROP_LOG_INTERVAL) {
    lastLogged = millis();
    FUNCTIONLOG("Queue", "nsQueue full, dropped telemetry req=%d", request);
  }
}

void NetServer::resetQueue() {
  if (nsQueue!=NULL) xQueueReset(nsQueue);
}

int freeSpace;
void handleUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
  #ifdef CORE_MONITOR
    if (final) {
      // Read on the final chunk, not on a page load: the high-water mark is cumulative, so by now it includes
      // every chunk written, and this path (/upload, /update, /uploader) is the heaviest thing the AsyncTCP task
      // does.  This is the figure CONFIG_ASYNC_TCP_STACK_SIZE should be set against - a websocket connect is the
      // lightest.
      FUNCTIONLOG("Core.HWM", "[%s] stack HWM after upload: %u bytes", pcTaskGetName(NULL), uxTaskGetStackHighWaterMark(NULL));
    }
  #endif
  if (request->url()=="/upload") {
    if (!index) {
      freeSpace = (float)LittleFS.totalBytes()/100*68-LittleFS.usedBytes();
      request->_tempFile = LittleFS.open(TMP_PATH , "w");
    }
    if (len) {
      if (freeSpace>index+len) {
        request->_tempFile.write(data, len);
      }
    }
    if (final) {
      request->_tempFile.close();
    }
  } else if (request->url()=="/update") {
    if (!index) {
      // getParam returns nullptr when the parameter is absent, so it is tested before being
      // dereferenced. An absent or unrecognised target means firmware, which is what the
      // firmware-only emergency form relies on.
      const AsyncWebParameter* targetParam = request->getParam("updatetarget", true);
      int target = (targetParam && targetParam->value() == "littlefs") ? U_SPIFFS : U_FLASH;
      FUNCTIONLOG("Netserver", "Update Start: %s", filename.c_str());
      updateRefused = (target == U_FLASH && !hasOtaSlot());
      if (!updateRefused) {
        player.sendCommand({PR_STOP, 0});
        display.putRequest(NEWMODE, UPDATING);
        if (!Update.begin(UPDATE_SIZE_UNKNOWN, target)) {
          Update.printError(Serial);
          request->send(200, "text/html", updateError());
        }
      }
    }
    if (!updateRefused && !Update.hasError()) {
      if (Update.write(data, len) != len) {
        Update.printError(Serial);
        request->send(200, "text/html", updateError());
      }
    }
    if (final) {
      if (updateRefused) {
        request->send(200, "text/plain", NO_OTA_SLOT_MSG);
      } else if (Update.end(true)) {
        FUNCTIONLOG("Netserver", "Update Success: %uB", index + len);
      } else {
        Update.printError(Serial);
        request->send(200, "text/html", updateError());
      }
    }
  } else { // "/uploader": WebUI files only, always into /www
    #ifdef NETSERVER_DEBUG
      FUNCTIONLOG ("Netserver.debug", "File: %s, size:%u bytes, index: %u, final: %s\n", filename.c_str(), len, index, final?"true":"false");
    #endif
    if (!index) {
      request->_tempFile = LittleFS.open("/www/" + filename , "w");
    }
    if (len) {
      request->_tempFile.write(data, len);
    }
    if (final) {
      request->_tempFile.close();
      // Invalidate the PSRAM cache by the bare name: it is keyed from wwwFiles[], so never with the .gz suffix
      String cacheName = filename;
      if (cacheName.endsWith(".gz")) cacheName.remove(cacheName.length() - 3);
      char cachePath[32];
      snprintf(cachePath, sizeof(cachePath), "/%s", cacheName.c_str());
      netserver.invalidateCache(cachePath);
    }
  }
}

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
        FUNCTIONLOG("Websocket", "client #%u connected from %s", (unsigned)client->id(), client->remoteIP().toString().c_str());
        #ifdef CORE_MONITOR
          // This callback runs on the AsyncTCP event task, so this is THAT task's headroom - the number the
          // CONFIG_ASYNC_TCP_STACK_SIZE decision needs (its default is 8192 * 2 = 16 KB, the largest single
          // allocation the WebUI bring-up makes).  It lives here rather than in handleIndex() because that line
          // never appeared in a boot where the page demonstrably loaded; a websocket connect is a path the log
          // proves is reached.  The reading that matters most is still the one taken during an SD upload.
          FUNCTIONLOG("Core.HWM", "[%s] stack HWM: %u bytes", pcTaskGetName(NULL), uxTaskGetStackHighWaterMark(NULL));
        #endif
        // Send current battery status to the newly connected client immediately
        netserver.requestOnChange(GETBATTERY, client->id());
        // Mute state for a page that is already open; one still loading asks with getmute once the markup exists.
        netserver.requestOnChange(MUTESTATE, client->id());
        // And the file manager's state: a page that opened while the manager was already up is told so instead of
        // waiting for a broadcast it missed.
        netserver.requestOnChange(SDMANACTIVE, client->id());
        break;
    case WS_EVT_DISCONNECT: FUNCTIONLOG("Websocket", "client #%u disconnected", (unsigned)client->id()); break;
    case WS_EVT_DATA: netserver.onWsMessage(arg, data, len, client->id()); break;
    case WS_EVT_PING:
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

// Helper to select and randomize radio-browser servers
void selectRadioBrowserServer() {
  size_t arr_size = sizeof(rb_servers) / sizeof(rb_servers[0]);
  for (size_t i = 0; i < arr_size; ++i) rb_servers[i][0] = '\0';
  File serversFile = LittleFS.open("/data/rb_srvrs.json", "r");
  if (!serversFile) {
    FUNCTIONLOG("Search", "[Error] Failed to open /data/rb_srvrs.json.");
    goto useHostname;
  } else {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, serversFile);
    serversFile.close();
    if (error) {
      FUNCTIONLOG("Search", "[Error] deserializeJson() failed: %s", error.c_str());
      goto useHostname; // get out of the else
    }
    JsonArray servers = doc.as<JsonArray>();
    if (servers.isNull() || servers.size() == 0) {
      FUNCTIONLOG("Search", "[Error] JSON is not a valid or is an empty array.");
      goto useHostname; //get out of the else
    }
    // Collect unique IPv4 server names
    size_t count = 0;
    for (JsonObject server_obj : servers) {
      const char* srvr_name = server_obj["name"];
      bool duplicate = false;
      for (size_t j = 0; j < count; ++j) {
        if (strcmp(rb_servers[j], srvr_name) == 0) {
          duplicate = true;
          break;
        }
      }
      if (!duplicate && count < arr_size) {
        strlcpy(rb_servers[count++], srvr_name, sizeof(rb_servers[0]));
      }
    }
    // Shuffle (Fisher-Yates)
    if (count > 1) {
      for (size_t i = count - 1; i > 0; --i) {
        size_t j = random(i + 1);
        char temp[64];
        strlcpy(temp, rb_servers[i], sizeof(temp));
        strlcpy(rb_servers[i], rb_servers[j], sizeof(rb_servers[0]));
        strlcpy(rb_servers[j], temp, sizeof(rb_servers[0]));
      }
    }

    // Add fallback as last entry after the shuffled servers
    if (count < arr_size) strlcpy(rb_servers[count], RADIO_BROWSER_SERVER, sizeof(rb_servers[0]));
  }
  return;
useHostname:
  // Use hostname instead of IP to ensure proper Host header and HTTPS support
  FUNCTIONLOG("Search", "Using fallback: %s.", RADIO_BROWSER_SERVER);
  strlcpy(rb_servers[0], RADIO_BROWSER_SERVER, sizeof(rb_servers[0]));
}

void vTaskSearchRadioBrowser(void *pvParameters) {
  char* search_str = (char*)pvParameters;
  FUNCTIONLOG("Search", "Starting Radio Browser search. Search: %s", search_str);
  LittleFS.remove("/www/searchresults.json");
  // Check LittleFS free space
  size_t freeSpace = LittleFS.totalBytes() - LittleFS.usedBytes();
  if (freeSpace < (FS_REQUIRED_FREE_SPACE * 1024)) {
    FUNCTIONLOG("Search", "[Error] Not enough free LittleFS space: %u bytes. Aborting.", freeSpace);
    netserver.requestOnChange(SEARCH_FAILED, 0);
    delete[] search_str;
    g_searchTaskHandle = NULL;
    vTaskDelete(NULL);
    return;
  }
  // Count non-empty servers from our global persistent list
  size_t arr_size = sizeof(rb_servers) / sizeof(rb_servers[0]);
  int server_count = 0;
  for (size_t i = 0; i < arr_size; ++i) {
    if (rb_servers[i][0] != '\0') server_count++;
  }
  // If the list is empty, it's the first run or all servers failed previously. Let's (re)populate it.
  if (server_count == 0) {
    FUNCTIONLOG("Search", "Server list is empty, repopulating from file.");
    selectRadioBrowserServer();
    // Recount after filling
    server_count = 0;
    for (size_t i = 0; i < arr_size; ++i) {
      if (rb_servers[i][0] != '\0') server_count++;
    }
  }
  // If still no servers, then the API source is likely down or unreachable.
  if (server_count == 0) {
    FUNCTIONLOG("Search", "[Error] No servers available after attempting to select.");
    netserver.requestOnChange(SEARCH_FAILED, 0);
    delete[] search_str;
    g_searchTaskHandle = NULL;
    vTaskDelete(NULL);
    return;
  }
  ESPFileUpdater searchResultsFetch(LittleFS);
  searchResultsFetch.setUserAgent(ESPFILEUPDATER_USERAGENT);
  searchResultsFetch.setBuffer(SEARCHRESULTS_BUFFER * 1024);
  searchResultsFetch.setYieldInterval(SEARCHRESULTS_YIELDINTERVAL);
  const char* localPath = "/www/searchresults.json";
  bool success = false;
  bool server_retried = false;
  bool json_valid = false;
  for (size_t i = 0; i < arr_size; ++i) {
    if (rb_servers[i][0] == '\0') continue;
    const char* server = rb_servers[i];
    // Compose the URL using the full search string
    String url = String("https://") + server + "/json/stations/search?" + search_str;
    FUNCTIONLOG("Search", "Attempting to download from: %s", url.c_str());
    auto status = searchResultsFetch.checkAndUpdate(localPath, url, ESPFILEUPDATER_VERBOSE);
    if (status == ESPFileUpdater::UPDATED) {
      FUNCTIONLOG("Search", "Successfully downloaded from %s", server);
      // Check if the downloaded file ends with ']' (an incomplete .json will not)
      File jsonFile = LittleFS.open(localPath, "r");
      if (jsonFile) {
        int fileSize = jsonFile.size();
        char lastChar = 0;
        if (fileSize > 0) {
          for (int pos = fileSize - 1; pos >= 0; --pos) {
            jsonFile.seek(pos, SeekSet);
            char c = jsonFile.read();
            if (!isspace((unsigned char)c)) {
              lastChar = c;
              break;
            }
          }
        }
        jsonFile.close();
        if (lastChar != ']') {
          if (server_retried == true) {
            WARNINGLOG("Search: JSON validation failed. Not retrying.");
            server_retried = false;
            LittleFS.remove(localPath); // Clean up bad file
          } else {
            WARNINGLOG("Search: JSON validation failed. Retrying same server.");
            server_retried = true;
            --i;
            LittleFS.remove(localPath); // Clean up bad file
          }
          continue;
        } else {
          json_valid = true;
        }
      } else {
        if (server_retried == true) {
          FUNCTIONLOG("Search", "[Error] Could not open searchresults.json for validation. Not retrying.");
          server_retried = false;
        } else {
          FUNCTIONLOG("Search", "[Error] Could not open searchresults.json for validation. Retrying same server.");
          server_retried = true;
          --i;
        }
        continue;
      }
      if (json_valid) {
        // Write /www/search.txt with the actual search string (single line)
        File file = LittleFS.open("/www/search.txt", "w");
        if (file) {
          file.printf("%s\n", search_str);
          file.close();
        } else {
          FUNCTIONLOG("Search", "[Error] Failed to open search.txt for writing.");
        }
        success = true;
        break;
      } else {
        FUNCTIONLOG("Search", "[Error] Invalid JSON from %s. Removing from list.", server);
        rb_servers[i][0] = '\0';
        server_retried = false;
      }
    } else {
      // The status names the side that refused, which the message alone could not: OUT_OF_MEMORY (6) means our own heap
      // gate said no, CONNECTION_FAILED (5) the TLS/socket, SERVER_ERROR (3) the host, NOT_MODIFIED (2) the cache.
      // Enum order is ESPFileUpdater.h's.
      FUNCTIONLOG("Search", "[Error] Failed to download from %s (status %d). Removing from persistent list.",
                  server, (int)status);
      rb_servers[i][0] = '\0';
      server_retried = false;
    }
  }
  if (success) {
    netserver.requestOnChange(SEARCH_DONE, 0);
  } else {
    FUNCTIONLOG("Search", "[Error] Failed to download from all available servers.");
    LittleFS.remove(localPath); // Clean up any incomplete file
    netserver.requestOnChange(SEARCH_FAILED, 0);
  }
  delete[] search_str;
  search_str = nullptr;
  g_searchTaskHandle = NULL;
  #ifdef CORE_MONITOR
    FUNCTIONLOG("Core.HWM", "[%s] stack HWM: %u bytes", pcTaskGetName(NULL), uxTaskGetStackHighWaterMark(NULL)*4);
  #endif
  vTaskDelete(NULL);
}

void vTaskFetchCuratedIndex(void *pvParameters) {
  FUNCTIONLOG("Curated", "Starting curated index fetch");
  LittleFS.remove("/www/curated.json");
  
  // Check LittleFS free space
  size_t freeSpace = LittleFS.totalBytes() - LittleFS.usedBytes();
  if (freeSpace < (FS_REQUIRED_FREE_SPACE * 1024)) {
    FUNCTIONLOG("Curated", "[Error] Not enough free LittleFS space: %u bytes. Aborting.", freeSpace);
    netserver.requestOnChange(CURATED_FAILED, 0);
    g_curatedTaskHandle = NULL;
    vTaskDelete(NULL);
    return;
  }
  
  ESPFileUpdater curatedFetch(LittleFS);
  curatedFetch.setUserAgent(ESPFILEUPDATER_USERAGENT);
  curatedFetch.setBuffer(SEARCHRESULTS_BUFFER * 1024);
  curatedFetch.setYieldInterval(SEARCHRESULTS_YIELDINTERVAL);
  const char* localPath = "/www/curated.json";
  
  #ifdef CURATED_LISTS_URL
    String url = String(CURATED_LISTS_URL) + String(CURATED_LISTS_INDEX);
    FUNCTIONLOG("Curated", "Attempting to download index from: %s", url.c_str());
    
    auto status = curatedFetch.checkAndUpdate(localPath, url, ESPFILEUPDATER_VERBOSE);
    if (status == ESPFileUpdater::UPDATED) {
      FUNCTIONLOG("Curated", "Successfully downloaded curated index");
      netserver.requestOnChange(CURATED_INDEX_DONE, 0);
    } else {
      FUNCTIONLOG("Curated", "[Error] Failed to download curated index");
      LittleFS.remove(localPath);
      netserver.requestOnChange(CURATED_FAILED, 0);
    }
  #else
    FUNCTIONLOG("Curated", "[Error] CURATED_LISTS_URL not defined");
    netserver.requestOnChange(CURATED_FAILED, 0);
  #endif
  
  g_curatedTaskHandle = NULL;
  #ifdef CORE_MONITOR
    FUNCTIONLOG("Core.HWM", "[%s] stack HWM: %u bytes", pcTaskGetName(NULL), uxTaskGetStackHighWaterMark(NULL)*4);
  #endif
  vTaskDelete(NULL);
}

void vTaskFetchCuratedPlaylist(void *pvParameters) {
  char* filename = (char*)pvParameters;
  FUNCTIONLOG("Curated", "Starting playlist fetch: %s", filename);
  LittleFS.remove("/www/pl_import.json");
  
  // Check LittleFS free space
  size_t freeSpace = LittleFS.totalBytes() - LittleFS.usedBytes();
  if (freeSpace < (FS_REQUIRED_FREE_SPACE * 1024)) {
    FUNCTIONLOG("Curated", "[Error] Not enough free LittleFS space: %u bytes. Aborting.", freeSpace);
    netserver.requestOnChange(CURATED_FAILED, 0);
    delete[] filename;
    g_curatedTaskHandle = NULL;
    vTaskDelete(NULL);
    return;
  }
  
  ESPFileUpdater playlistFetch(LittleFS);
  playlistFetch.setUserAgent(ESPFILEUPDATER_USERAGENT);
  playlistFetch.setBuffer(SEARCHRESULTS_BUFFER * 1024);
  playlistFetch.setYieldInterval(SEARCHRESULTS_YIELDINTERVAL);
  const char* localPath = "/www/pl_import.json";
  
  #ifdef CURATED_LISTS_URL
    String url = String(CURATED_LISTS_URL) + String(filename);
    FUNCTIONLOG("Curated", "Attempting to download playlist from: %s", url.c_str());
    
    auto status = playlistFetch.checkAndUpdate(localPath, url, ESPFILEUPDATER_VERBOSE);
    if (status == ESPFileUpdater::UPDATED) {
      FUNCTIONLOG("Curated", "Successfully downloaded playlist: %s", filename);
      netserver.requestOnChange(CURATED_PLAYLIST_DONE, 0);
    } else {
      FUNCTIONLOG("Curated", "[Error] Failed to download playlist: %s", filename);
      LittleFS.remove(localPath);
      netserver.requestOnChange(CURATED_FAILED, 0);
    }
  #else
    FUNCTIONLOG("Curated", "[Error] CURATED_LISTS_URL not defined");
    netserver.requestOnChange(CURATED_FAILED, 0);
  #endif
  
  delete[] filename;
  g_curatedTaskHandle = NULL;
  #ifdef CORE_MONITOR
    FUNCTIONLOG("Core.HWM", "[%s] stack HWM: %u bytes", pcTaskGetName(NULL), uxTaskGetStackHighWaterMark(NULL)*4);
  #endif
  vTaskDelete(NULL);
}

void launchPlaybackTask(const String& url, const String& name) {
  if (name.length() > 0 && name.length() < sizeof(config.station.name)) {
    strlcpy(config.station.name, name.c_str(), sizeof(config.station.name));
  } else {
    strlcpy(config.station.name, "Playing", sizeof(config.station.name));
  }
  player.sendCommand({PR_STOP, 0}); // Stop any current playback first
  display.putRequest(NEWSTATION, 0);
  FUNCTIONLOG("Netserver", "Creating a dedicated task for playback.");
  if (ESP.getFreeHeap() <= MIN_MALLOC) {
    FUNCTIONLOG("Heap", "low heap (%u), refusing playback task spawn", (unsigned)ESP.getFreeHeap());
    return;
  }
  // Use a lambda to capture the URL and pass it to the task
  String* url_copy = new String(url);
  if (url_copy) {
    // Use a larger stack for HTTPS, as it requires more memory for SSL/TLS.
    UBaseType_t stackSize = url.startsWith("https://") ? 8192 : 4096;
    if (xTaskCreatePinnedToCore(
        [](void* pvParameters) {
          String* urlToPlay = (String*)pvParameters;
          vTaskDelay(pdMS_TO_TICKS(100)); // A small delay can help the network stack release resources
          FUNCTIONLOG("PlaybackTask", "Starting playback for URL: %s. Free heap: %u", urlToPlay->c_str(), (unsigned)ESP.getFreeHeap());
          player.playUrl(urlToPlay->c_str());
          delete urlToPlay; // Free the string
          #ifdef CORE_MONITOR
            FUNCTIONLOG("Core.HWM", "[%s] stack HWM: %u bytes", pcTaskGetName(NULL), uxTaskGetStackHighWaterMark(NULL)*4);
          #endif
          vTaskDelete(NULL);
        },
        "playbackTask",
        stackSize,
        (void*)url_copy,
        PLAYBACK_TASK_PRIORITY,
        NULL,
        NETWORK_CORE
    ) != pdPASS) {
      delete url_copy;
      FUNCTIONLOG("Netserver", "[Error] xTaskCreate failed for playbackTask.");
    }
  } else {
    FUNCTIONLOG("Netserver", "[Error] Failed to allocate memory for playback task URL.");
  }
}

#ifdef RADIO_BROWSER_SEND_CLICKS
  // Global state for click tracking
  static unsigned long clickDelayStart = 0;
  static bool clickDelayActive = false;
  static char pendingClickUrl[256] = {0};
  // Longest a click may be held for the startup services, counted from the end of the click delay.  The cap is there
  // in case they never finish, so a stuck state cannot wedge the feature - the same rule Mqtt::servicesWaitLimitMs has.
  static constexpr uint32_t rbClickServicesWaitMs = 60000;
  static bool rbClickHoldLogged = false;
  // What a TLS lookup needs: two 16 KB record buffers plus the context, so this is the size handed to the allocator
  // probe in heapCanAffordTls() rather than a block size compared against one pool.  mbedTLS in this build allocates
  // from PSRAM, so which pool the handshake takes it from is not ours to know.
  // This is the whole gate: there is no time window, because a wall-clock wait neither knew when a page load was coming
  // nor let a device nobody visits report its click promptly.  Nothing here waits for a browser.
  static constexpr uint32_t rbClickTlsMinBlock = 40960;
  // Helper: Make HTTPS request and extract a specific JSON key's value
  // Returns extracted value or empty string on failure
  String streamJsonExtract(const String& url, const char* key) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.begin(client, url);
    http.setTimeout(10000);  // 10 second timeout for server response
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.addHeader("User-Agent", ESPFILEUPDATER_USERAGENT);
    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
      FUNCTIONLOG("RB Click", "HTTP error %d", httpCode);
      http.end();
      return "";
    }
    WiFiClient* stream = http.getStreamPtr();
    String keyPattern = String("\"") + key + "\"";
    String buffer;
    String value;
    bool inValue = false;
    bool foundKey = false;
    bool isStringValue = false;
    unsigned long loopStart = millis();
    const unsigned long loopTimeout = 15000; // 15 second max loop time
    while (stream->connected() || stream->available()) {
      // Check for loop timeout
      if (millis() - loopStart > loopTimeout) {
        FUNCTIONLOG("RB Click", "Stream parsing timeout");
        http.end();
        return "";
      }
      if (!stream->available()) {
        delay(1);
        continue;
      }
      char c = stream->read();
      buffer += c;
      if (buffer.length() > 512) buffer = buffer.substring(buffer.length() - 256); // Keep buffer manageable
      if (!foundKey && c == ']') {
        http.end();
        return ""; // End of array without finding the key (empty array or key not present)
      }
      // Look for our key
      if (!foundKey && buffer.indexOf(keyPattern) >= 0) {
        foundKey = true;
        buffer.clear();
        continue;
      }
      // Once key is found, extract the value
      if (foundKey && !inValue) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == ':') {
          continue;
        }
        inValue = true;
        if (c == '"') {
          // String value (quoted)
          isStringValue = true;
          value.clear();
        } else {
          // Unquoted value (boolean, number, etc.)
          isStringValue = false;
          value = c;
        }
      } else if (foundKey && inValue) {
        if (isStringValue) {
          // Handle quoted string
          if (c == '"') {
            // Found closing quote - we're done
            http.end();
            return value;
          } else if (c == '\\') {
            // Handle escaped characters - read next char
            if (stream->available()) {
              value += (char)stream->read();
            }
          } else {
            value += c;
          }
        } else {
          // Handle unquoted value - stop at comma, closing brace, or whitespace
          if (c == ',' || c == '}' || c == ']' || c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            http.end();
            return value;
          } else {
            value += c;
          }
        }
      }
    }
    http.end();
    return value; // Return what we have, even if incomplete
  }
#endif //#ifdef RADIO_BROWSER_SEND_CLICKS

void radioBrowserSendClick(const char* stationUrl) {
  #ifdef RADIO_BROWSER_SEND_CLICKS
    // If a new request comes in, cancel the pending one and start fresh
    if (clickDelayActive) FUNCTIONLOG("RB Click", "New station - canceling pending click");
    rbClickHoldLogged = false;  // the held message belongs to one queued click
    // Store the URL and start the delay timer
    strlcpy(pendingClickUrl, stationUrl, sizeof(pendingClickUrl));
    clickDelayStart = millis();
    clickDelayActive = true;
    FUNCTIONLOG("RB Click", "Starting %ds delay for: %s", RADIO_BROWSER_SEND_CLICK_DELAY, stationUrl);
  #endif
}

void radioBrowserCancelClick() {
  #ifdef RADIO_BROWSER_SEND_CLICKS
    if (clickDelayActive) FUNCTIONLOG("RB Click", "Canceled - the station never played");
    clickDelayActive = false;
  #endif
}

#ifdef RADIO_BROWSER_SEND_CLICKS
  // Background task to register the click without blocking
  void vTaskRadioBrowserClick(void* pvParameters) {
    char* stationUrl = (char*)pvParameters;
    // Step 1: Get station UUID from URL
    String lookupUrl = String("https://") + RADIO_BROWSER_SERVER + "/json/stations/byurl?url=" + String(stationUrl);
    FUNCTIONLOG("RB Click", "Looking up UUID: %s", lookupUrl.c_str());
    String stationUuid = streamJsonExtract(lookupUrl, "stationuuid");
    if (stationUuid.length() == 0) {
      FUNCTIONLOG("RB Click", "Station not found in Radio-Browser database (empty response or lookup failed)");
      delete[] stationUrl;
      vTaskDelete(NULL);
      return;
    }
    // Step 2: Send the click
    String clickUrl = String("https://") + RADIO_BROWSER_SERVER + "/json/url/" + stationUuid;
    String okStatus = streamJsonExtract(clickUrl, "ok");
    if (okStatus == "true") {
      FUNCTIONLOG("RB Click", "Click registered successfully");
    } else {
      FUNCTIONLOG("RB Click", "Click not confirmed");
    }
    delete[] stationUrl;
    #ifdef CORE_MONITOR
      FUNCTIONLOG("Core.HWM", "[%s] stack HWM: %u bytes", pcTaskGetName(NULL), uxTaskGetStackHighWaterMark(NULL)*4);
    #endif
    vTaskDelete(NULL);
  }
#endif
  
void processRadioBrowserClick() {
  #ifdef RADIO_BROWSER_SEND_CLICKS
    if (!clickDelayActive) return;
    // Check if delay has elapsed
    if (millis() - clickDelayStart < (RADIO_BROWSER_SEND_CLICK_DELAY*1000)) {
      return; // Still waiting
    }
    // Abandon the click while the card is off limits - HTTPS would drain DRAM and starve SD SPI reads + MP3 decoding,
    // and the SD File Manager is rewriting the card underneath itself.  Both are the user's own doing, so it is dropped.
    bool cardOffLimits = (config.getMode() == PM_SDCARD);
    #ifdef USE_SD
      cardOffLimits = cardOffLimits || filemanager.active();
    #endif
    if (cardOffLimits) {
      clickDelayActive = false;
      FUNCTIONLOG("RB Click", "Abandoning click");
      return;
    }
    // Hold the click while the services run, and let the delay timer run, so the click survives the wait
    if (startup.servicesPending() &&
        (millis() - clickDelayStart) < (RADIO_BROWSER_SEND_CLICK_DELAY*1000 + rbClickServicesWaitMs)) {
      if (!rbClickHoldLogged) {
        rbClickHoldLogged = true;
        FUNCTIONLOG("RB Click", "Holding click while the startup services run");
      }
      return; // still held
    }
    clickDelayActive = false;
    // A click is owed only to a station that actually played. Checked here rather than at scheduling time because a
    // stream can connect, look healthy and then refuse (§16.2).
    if (!player.isRunning() || !player.codecDecided() || player.inBufferFilled() == 0) {
      FUNCTIONLOG("RB Click", "Canceled - the station never played");
      return;
    }
    if (!heapCanAffordTls(rbClickTlsMinBlock)) {
      // Dropped, not held: a statistic is not worth waiting on a fragmented heap.  Both largest blocks are printed
      // because the probe decides from the allocator mbedTLS actually uses, and knowing which one was short is the
      // difference between "genuinely full" and "measuring the wrong pool" - the mistake this used to make.
      FUNCTIONLOG("RB Click", "dropping click - a TLS handshake would not fit %u bytes (free %u, internal largest %u, psram largest %u)",
                  (unsigned)rbClickTlsMinBlock, (unsigned)ESP.getFreeHeap(),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
      return;
    }
    // Copy URL to pass to task (task will delete it)
    char* urlCopy = new char[strlen(pendingClickUrl) + 1];
    if (urlCopy == nullptr) {
      FUNCTIONLOG("RB Click", "Failed to allocate memory for task");
      return;
    }
    strcpy(urlCopy, pendingClickUrl);
    // Spawn the background task (allow multiple concurrent tasks for different stations)
    if (xTaskCreatePinnedToCore(
      vTaskRadioBrowserClick,
      "rbClickTask",
      8192,  // Stack size - HTTPS needs more memory
      (void*)urlCopy,
      LOW_TASK_PRIORITY,     // Priority
      NULL,  // No handle tracking - task cleans up itself
      NETWORK_CORE
    ) != pdPASS) {
      delete[] urlCopy;
      FUNCTIONLOG("RB Click", "[Error] xTaskCreate failed for rbClickTask.");
    }
  #endif // RADIO_BROWSER_SEND_CLICKS
}

void checkForOnlineUpdate() {
  #ifdef CHECKUPDATEURL
    if (!config.store.checkForUpdates && !config.store.autoupdate) {
      websocket.textAll("{\"onlineupdateerror\": \"Checking for updates is off\"}");
      return;
    }
    const char* versionUrl = CHECKUPDATEURL;
    WiFiClientSecure client;
    client.setInsecure(); // skip server cert validation
    HTTPClient http;
    http.begin(client, versionUrl);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.addHeader("User-Agent", ESPFILEUPDATER_USERAGENT);
    int httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) {
      WiFiClient* stream = http.getStreamPtr();
      String line;
      String remoteVer;
      while (stream->connected() || stream->available()) {
        if (stream->available()) {
          char c = stream->read();
          if (c == '\n') {
            if (line.startsWith(VERSIONSTRING)) {
              remoteVer = line.substring(strlen(VERSIONSTRING));
              remoteVer.trim();
              break;
            }
            line.clear();
          } else {
            line += c;
          }
        }
      }
      http.end();
      if (remoteVer.length() == 0) {
        websocket.textAll("{\"onlineupdateerror\": \"Remote RADIOVERSION not found\"}");
        return;
      }
      netserver.newVersion = remoteVer;
      netserver.newVersionAvailable = remoteVer != String(RADIOVERSION);
      char msgBuf[WEBSOCKET_BUFFER];
      if (netserver.newVersionAvailable) {
        snprintf(msgBuf, sizeof(msgBuf), "{\"onlineupdateavailable\":true,\"remoteVersion\":\"%s\"}", remoteVer.c_str());
      } else {
        snprintf(msgBuf, sizeof(msgBuf), "{\"onlineupdateavailable\":false,\"remoteVersion\":\"%s\"}", remoteVer.c_str());
      }
      websocket.textAll(msgBuf);
    } else {
      char msgBuf[96];
      snprintf(msgBuf, sizeof(msgBuf), "{\"onlineupdateerror\": \"HTTP code %d\"}", httpCode);
      websocket.textAll(msgBuf);
      http.end();
    }
  #endif //#ifdef CHECKUPDATEURL
}

void startOnlineUpdate() {
  #ifdef UPDATEURL
    if (!hasOtaSlot()) {
      FUNCTIONLOG("Online Update", "Refused: no second app partition");
      websocket.textAll("{\"onlineupdateerror\": \"no second app partition\"}");
      return;
    }
    String updateUrl = String(UPDATEURL) + String(FIRMWARE);
    FUNCTIONLOG("Online Update", "Online Update download URL: %s", updateUrl.c_str());
    WiFiClientSecure client;
    client.setInsecure(); // skip server cert validation
    HTTPClient http;
    http.begin(client, updateUrl);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.addHeader("User-Agent", ESPFILEUPDATER_USERAGENT);
    int httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) {
      int contentLength = http.getSize();
      FUNCTIONLOG("Online Update", "Content-Length: %d", contentLength);
      if (contentLength > 0) {
        bool canBegin = Update.begin(contentLength);
        if (canBegin) {
          player.sendCommand({PR_STOP, 0});
          display.putRequest(NEWMODE, UPDATING);
          WiFiClient* stream = http.getStreamPtr();
          size_t written = 0;
          const size_t bufSize = 512;
          uint8_t buf[bufSize];
          unsigned long lastProgressTime = millis();
          while (written < contentLength) {
            int len = stream->read(buf, bufSize);
            if (len <= 0) {
              if (!stream->connected()) break;
              vTaskDelay(pdMS_TO_TICKS(10));
              continue;
            }
            size_t w = Update.write(buf, len);
            written += w;
            int percent = (written * 100) / contentLength;
            unsigned long now = millis();
            if (percent == 100 || now - lastProgressTime >= 1000) {
              lastProgressTime = now;
              char progMsg[64];
              snprintf(progMsg, sizeof(progMsg), "{\"onlineupdateprogress\":%d}", percent);
              websocket.textAll(progMsg);
              display.updateProgress(l10n(L10N_MSG_UPD_FIRMWARE), (float)written / (float)contentLength);
            }
          }
          if (Update.end(true)) { // end(true) will finish and commit the update
            FUNCTIONLOG("Online Update", "Update successful! Rebooting.");
            utility.deleteMainwwwFile();
            if (LittleFS.exists(NEWVER_PATH)) LittleFS.remove(NEWVER_PATH);
            if (LittleFS.exists(NEWVER_META_PATH)) LittleFS.remove(NEWVER_META_PATH);
            config.saveValue(&config.store.bootStableMarker, true);
            websocket.textAll("{\"onlineupdatestatus\": \"Update successful, rebooting...\"}");
            delay(1000);
            ESP.restart();
          } else {
            char msgBuf[96];
            snprintf(msgBuf, sizeof(msgBuf), "{\"onlineupdateerror\": \"Update failed on end(): %s\"}", Update.errorString());
            FUNCTIONLOG("Online Update", "Update failed on end(): %s\"}", msgBuf);
            websocket.textAll(msgBuf);
          }
        } else {
          FUNCTIONLOG("Online Update", "Cannot begin update. Reboot then try again.");
          websocket.textAll("{\"onlineupdateerror\": \"Cannot begin update (reboot then try again)\"}");
        }
      } else {
        FUNCTIONLOG("Online Update", "Update failed. Invalid firmware size.");
        websocket.textAll("{\"onlineupdateerror\": \"Invalid firmware size\"}");
      }
    } else {
      FUNCTIONLOG("Online Update", "Failed to download firmware.");
      websocket.textAll("{\"onlineupdateerror\": \"Failed to download firmware\"}");
    }
    http.end();
  #endif //#ifdef UPDATEURL
}

// The panel this build drives, as a file-name suffix: _TFT480x320 or _OLED128x64
static String dspSuffix() {
  #if CONF_HAS_CONF_MACROS
    char buf[24];
    #ifdef DSP_TFT
      snprintf(buf, sizeof(buf), "_TFT%ux%u", (unsigned)CONF_DSP_WIDTH, (unsigned)CONF_DSP_HEIGHT);
    #else
      snprintf(buf, sizeof(buf), "_OLED%ux%u", (unsigned)CONF_DSP_WIDTH, (unsigned)CONF_DSP_HEIGHT);
    #endif
    return String(buf);
  #else
    return String();
  #endif
}

// A suggested file name, so the browser's save dialog arrives pre-filled.  Anything a path cannot carry
// becomes an underscore, but UTF-8 bytes are kept, because the RFC 5987 form carries them properly for the
// browsers that read it alongside the plain one; a name with nothing usable left keeps the fallback.  The
// filename* value must NOT be quoted - a closing quote there is part of the value, and browsers turn the
// illegal character into an underscore, which is how a download once arrived as ".json_".
static String attachmentName(const char* prefix, const char* name, const char* fallback) {
  String stem;
  for (const char* p = name; p != nullptr && *p != '\0'; p++) {
    const char c = *p;
    // A space is deliberately NOT plain here, so it becomes an underscore: an exported name can then be typed,
    // quoted or pasted into a tool without escaping.  The layout's own stored name keeps its spaces.
    const bool plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                       c == '-' || c == '_' || c == '.';
    stem += (plain || (uint8_t)c >= 0x80) ? c : '_';
  }
  stem.trim();

  String out;
  if (stem.length() == 0) {
    String fb = fallback;                            // the panel suffix belongs on this one too
    if (fb.endsWith(".json")) fb = fb.substring(0, fb.length() - 5);
    out = "attachment; filename=\"";
    out += fb;
    out += dspSuffix();
    out += ".json\"";
    return out;
  }
  stem += dspSuffix();
  out = "attachment; filename=\"";
  out += prefix;
  out += stem;
  out += ".json\"; filename*=UTF-8''";
  out += prefix;
  for (size_t i = 0; i < stem.length(); i++) {
    const uint8_t b = (uint8_t)stem[i];
    const bool plain = (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z') || (b >= '0' && b <= '9') ||
                       b == '-' || b == '_' || b == '.';
    if (plain) {
      out += (char)b;
    } else {
      char esc[5];
      snprintf(esc, sizeof(esc), "%%%02X", b);
      out += esc;
    }
  }
  out += ".json";
  return out;
}

// The server pages are stored as head + the shared webPageStyle + tail, so the CSS lives in
// PROGMEM once; chunked also keeps the page out of a String, which the send() overloads copy.
struct PagePart { const char* data; size_t len; };
template <size_t N>
static PagePart pagePart(const char (&text)[N]) { return {text, N - 1}; }
static void sendServerPage(AsyncWebServerRequest* request, PagePart head, PagePart tail) {
  const PagePart style = pagePart(webPageStyle);
  AsyncWebServerResponse* response = request->beginChunkedResponse("text/html",
    [head, tail, style](uint8_t* buffer, size_t maxLen, size_t index) -> size_t {
      const PagePart parts[3] = {head, style, tail};
      size_t written = 0, pos = 0;
      for (uint8_t i = 0; i < 3 && written < maxLen; i++) {
        const size_t len = parts[i].len;
        const size_t from = index + written;
        if (from < pos + len) {                       // this part still has bytes at the cursor
          const size_t skip = from > pos ? from - pos : 0;
          size_t take = len - skip;
          if (take > maxLen - written) take = maxLen - written;
          memcpy(buffer + written, parts[i].data + skip, take);
          written += take;
        }
        pos += len;
      }
      return written;
    });
  response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
  request->send(response);
}

void handleNotFound(AsyncWebServerRequest * request) {
  #if defined(HTTP_USER) && defined(HTTP_PASS)
    if (network.status == CONNECTED)
      if (request->url() == "/logout") {
        request->send(401);
        return;
      }
      if (!request->authenticate(HTTP_USER, HTTP_PASS)) {
        return request->requestAuthentication();
      }
  #endif
  if (request->method() == HTTP_GET && request->url() == "/coredump") {
    String text;
    if (coredump::buildAllText(text)) request->send(200, "text/plain", text);
    else                            request->send(404, "text/plain", "no crash logs");
    return;
  }
  // Both images are PROGMEM constants, so they answer with no WebUI files and no network
  if (request->method() == HTTP_GET && (request->url() == "/logo.svg" || request->url() == "/icon.png")) {
    const bool svg = request->url() == "/logo.svg";
    AsyncWebServerResponse *response = request->beginResponse(200,
      svg ? "image/svg+xml" : "image/png",
      svg ? (const uint8_t*)logo_svg_gz : icon_png,
      svg ? logo_svg_gz_len : icon_png_len);
    if (svg) response->addHeader("Content-Encoding", "gzip");
    response->addHeader("Cache-Control", "max-age=86400");
    request->send(response);
    return;
  }
  // PSRAM cache check: serve static WebUI files from PSRAM (no LittleFS reads)
  if (request->method() == HTTP_GET) {
    String url = request->url();
    const CachedFile* cf = netserver.getFileCache().find(url.c_str());
    if (cf) {
      if (cf->gzData) {
        AsyncWebServerResponse *response = request->beginResponse(200, cf->contentType, (const uint8_t*)cf->gzData, cf->gzSize);
        response->addHeader("Content-Encoding", "gzip");
        response->addHeader("Cache-Control", "max-age=60");
        request->send(response);
      } else {
        AsyncWebServerResponse *response = request->beginResponse(200, cf->contentType, (const uint8_t*)cf->data, cf->size);
        response->addHeader("Cache-Control", "max-age=60");
        request->send(response);
      }
      return;
    }
  }

  if (request->url()=="/emergency") { sendServerPage(request, pagePart(emergency_head), pagePart(emergency_tail)); return; }
  if (request->method() == HTTP_POST && request->url()=="/uploader" && !config.wwwFilesExist) {
    // A finished upload is the same event as a finished download: accept the files as this version's
    if (utility.verifyLittleFS()) { config.wwwFilesExist = true; startup.writeVersionMarker(); }
    request->redirect("/");
    ESP.restart();
    return;
  }
  if (request->method() == HTTP_GET && request->url() == "/search") { handleSearch(request); return; }
  if (request->method() == HTTP_POST && request->url() == "/search") { handleSearchPost(request); return; }

  #ifdef CHECKUPDATEURL
    if (request->method() == HTTP_GET && request->url() == "/onlineupdatecheck") {
      xTaskCreatePinnedToCore([](void*) {
        checkForOnlineUpdate();
        #ifdef CORE_MONITOR
          FUNCTIONLOG("Core.HWM", "[%s] stack HWM: %u bytes", pcTaskGetName(NULL), uxTaskGetStackHighWaterMark(NULL)*4);
        #endif
        vTaskDelete(NULL);
      }, "checkForOnlineUpdateTask", 8192, nullptr, LOW_TASK_PRIORITY, nullptr, NETWORK_CORE);
      request->send(200, "text/plain", "Update check started"); return;
    }
  #endif
  #ifdef UPDATEURL
    if (request->method() == HTTP_GET && request->url() == "/onlineupdatestart") {
      xTaskCreatePinnedToCore([](void*) { startOnlineUpdate(); vTaskDelete(NULL); }, "startOnlineUpdateTask", 16384, nullptr, NET_TASK_PRIORITY, nullptr, NETWORK_CORE);
      request->send(200, "text/plain", "Update started"); return;
    }
  #endif

  if (request->method() == HTTP_GET) {
    if (strcmp(request->url().c_str(), PLAYLIST_PATH) == 0 ||
        strcmp(request->url().c_str(), SSIDS_PATH) == 0 || 
        strcmp(request->url().c_str(), INDEX_PATH) == 0 || 
        strcmp(request->url().c_str(), TMP_PATH) == 0 || 
        strcmp(request->url().c_str(), PLAYLIST_SD_PATH) == 0 || 
        strcmp(request->url().c_str(), INDEX_SD_PATH) == 0) {
      if (strcmp(request->url().c_str(), PLAYLIST_PATH) == 0 && config.getMode()==PM_SDCARD) {
        netserver.chunkedHtmlPage("application/octet-stream", request, PLAYLIST_SD_PATH);
      } else {
        netserver.chunkedHtmlPage("application/octet-stream", request, request->url().c_str());
      }
      return;
    }// if (strcmp(request->url().c_str(), PLAYLIST_PATH) == 0 || 
  }// if (request->method() == HTTP_GET)
  
  if (request->method() == HTTP_POST) {
    if (request->url()=="/uploader") { request->redirect("/"); return; } // <--post files from /data/www
    if (request->url()=="/upload") { // <--upload playlist.csv or wifi.csv
      if (request->hasParam("wifile", true, true)) {
        netserver.importRequest = IMWIFI;
        request->send(200);
      } else if (request->hasParam("plfile", true, true)) {
        netserver.importRequest = IMPLAYLIST;
        request->send(200);
      } else {
        request->send(404);
      }
      return;
    }
    if (request->url()=="/update") { // <--upload firmware
      shouldReboot = !Update.hasError() && !updateRefused;
      AsyncWebServerResponse *response = request->beginResponse(200, "text/plain",
        shouldReboot ? "OK" : (updateRefused ? NO_OTA_SLOT_MSG : updateError()));
      response->addHeader("Connection", "close");
      request->send(response);
      return;
    }
  }// if (request->method() == HTTP_POST)
  
  if (request->url() == "/favicon.ico") {
    request->send(200, "image/x-icon", "data:,");
    return;
  }
  if (request->url() == "/variables.js") {
    char varjsbuf[640];
    char escapedRadioVersion[32];
    utility.escapeQuotes(RADIOVERSION, escapedRadioVersion, sizeof(escapedRadioVersion));
    char escapedGithubUrl[128];
    utility.escapeQuotes(GITHUBURL, escapedGithubUrl, sizeof(escapedGithubUrl));
    char escapedNewVersion[32];
    utility.escapeQuotes(netserver.newVersion.c_str(), escapedNewVersion, sizeof(escapedNewVersion));
    snprintf(varjsbuf, sizeof(varjsbuf),
      "var radioVersion='%s';\n"
      "var formAction='%s';\n"
      "var playMode='%s';\n"
      "var onlineUpdCapable=%s;\n"
      "var newVerAvailable=%s;\n"
      "var newVerVersion='%s';\n"
      "var updateUrl='%s';\n"
      "var currentLocale='%s';\n"
      "var webuiThemeId=%u;\n"
      "document.documentElement.setAttribute('data-theme',webuiThemeId);\n",
      escapedRadioVersion,
      (network.status == CONNECTED && config.wwwFilesExist) ? "uploader" : "",
      (network.status == CONNECTED) ? "player" : "ap",
      #ifdef UPDATEURL
        hasOtaSlot() ? "true" : "false",
      #else
        "false",
      #endif
      (netserver.newVersionAvailable) ? "true" : "false",
      escapedNewVersion,
      escapedGithubUrl,
      config.store.locale_webui,
      (unsigned)config.store.themeId
   );
    AsyncWebServerResponse *response = request->beginResponse(200, "application/javascript", varjsbuf);
    response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Expires", "0");
    request->send(response);
    return;
  }
  if (request->url() == "/generatorurl.js") {
    // Compile-time literal: no buffer, so the link may be any length.
    static const char genurljs[] = "var generatorUrl=\"" GENERATOR_URL "\";\n";
    AsyncWebServerResponse *response = request->beginResponse(200, "application/javascript", genurljs);
    response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Expires", "0");
    request->send(response);
    return;
  }
  if (request->url() == "/visuals.json") {
    // Which visualisers this build can actually draw, as an id -> label map for the WebUI select.
    // The ids are vuStyle_e, the same numbers that travel in vustyle=<n> and come back in GETSCREEN,
    // so the select is generated from the device rather than hard-coded in the page.  A style that needs
    // PCM is omitted by a backend that has none - a VS1053 never sees samples - so needsPcm is the only
    // capability test here.  The labels are the same on every backend: the spectrum a VS1053 synthesises
    // is deliberately not called out any more.
    static const struct { uint8_t id; const char *label; bool needsPcm; } vuStyleNames[] = {
      { VU_STYLE_BARS,             "Bars",             false },
      { VU_STYLE_DIGITAL_LED,      "Digital LED",      false },
      { VU_STYLE_HISTORY,          "History",          false },
      { VU_STYLE_SPECTRUM_REFLECT, "Spectrum Reflect", false },
      { VU_STYLE_SPECTRUM_MIRROR,  "Spectrum Mirror",  false },
      { VU_STYLE_WAVE,             "Waveform",         true  },
      { VU_STYLE_LISSAJOUS,        "Lissajous",        true  },
    };
    char visualsbuf[320];
    int n = snprintf(visualsbuf, sizeof(visualsbuf), "{");
    for (uint8_t i = 0; i < sizeof(vuStyleNames) / sizeof(vuStyleNames[0]); i++) {
      #if !defined(USE_AUDIO_I2S)
        if (vuStyleNames[i].needsPcm) continue;
      #endif
      n += snprintf(visualsbuf + n, sizeof(visualsbuf) - n, "%s\"%u\":\"%s\"", (n > 1) ? "," : "", vuStyleNames[i].id, vuStyleNames[i].label);
    }
    snprintf(visualsbuf + n, sizeof(visualsbuf) - n, "}");
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", visualsbuf);
    response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Expires", "0");
    request->send(response);
    return;
  }
  if (request->url() == "/curated_variables.js") {
    char varjsbuf[384];
    #ifdef CURATED_LISTS
      char escapedName[128];
      utility.escapeQuotes(CURATED_LISTS, escapedName, sizeof(escapedName));
      char escapedLink[128];
      utility.escapeQuotes(CURATED_LISTS_LINK, escapedLink, sizeof(escapedLink));
      snprintf(varjsbuf, sizeof(varjsbuf),
        "var curatedLists=true;\n"
        "var curatedName=\"%s\";\n"
        "var curatedLink=\"%s\";\n",
        escapedName,
        escapedLink
      );
    #else
      snprintf(varjsbuf, sizeof(varjsbuf),
        "var curatedLists=false;\n"
        "var curatedName=\"\";\n"
        "var curatedLink=\"\";\n"
      );
    #endif
    AsyncWebServerResponse *response = request->beginResponse(200, "application/javascript", varjsbuf);
    response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    response->addHeader("Pragma", "no-cache");
    response->addHeader("Expires", "0");
    request->send(response);
    return;
  }

  if (request->url() == "/conf.js") {
    // The editor's build constants and feature flags, in the shape /variables.js already uses.  The page
    // labels a number with the conf file's own macro from these and validates against the panel size, so
    // nothing symbolic ever has to be stored in a layout file.  editorThemes follows the theme routes'
    // guard exactly; editorLayouts is false in a build with no display, where there is no registry.
    char confjsbuf[320];
    snprintf(confjsbuf, sizeof(confjsbuf),
      "var editorThemes=%s;\n"
      "var editorLayouts=%s;\n"
      "var dspFamily='%s';\n"
      "var confDsp={width:%d,height:%d,framewdt:%d,maxWidth:%d,scrollPx:%d,bootLogoTap:%d,hasConfMacros:%d,vuMaxWidth:%d,vuMaxHeight:%d};\n",
      #if defined(DSP_TFT)
        "true",
      #else
        "false",
      #endif
      #ifndef DUMMYDISPLAY
        "true",
      #else
        "false",
      #endif
      // The panel family, for the page's "Display type" line and for the exported file names.  An empty string in a
      // build with no display, which is also the build where the layout half is hidden.
      #ifdef DSP_TFT
        "TFT",
      #elif defined(DSP_OLED)
        "OLED",
      #else
        "",
      #endif
      CONF_DSP_WIDTH, CONF_DSP_HEIGHT, CONF_FRAMEWDT, CONF_MAX_WIDTH,
      CONF_SCROLLPX, CONF_BOOTLOGOTOP, CONF_HAS_CONF_MACROS,
      CONF_VU_MAX_WIDTH, CONF_VU_MAX_HEIGHT);
    AsyncWebServerResponse *response = request->beginResponse(200, "application/javascript", confjsbuf);
    response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    request->send(response);
    return;
  }
  // ---------------------------------------------------------------------------
  // The theme editor.  Nothing but /editor.html uses these, and the page is not linked from anywhere,
  // so they are deliberately outside the WebUI's own conventions: the theme travels as one JSON field
  // and the shape is the same one the slot files use, which is what lets one parser serve the boot
  // loader, Save and Apply alike.  TFT-only (the same test the theme group in the WebUI uses), because
  // on a monochrome build a theme never reaches the panel at all.
  // ---------------------------------------------------------------------------
  #if defined(DSP_TFT)
  if (request->url() == "/theme-elements.json") {
    // One object per element, in table order which is also the field order: the key the page sends back
    // with a value, and the label it shows in the grid instead.  Both come from the one table in
    // themes.h, so the page cannot mispair them and nothing here has to explain what a key means.
    // Neither string needs escaping - they are our own literals of dots, brackets, letters and dashes.
    String json = "[";
    for (size_t i = 0; i < themeElementCount(); i++) {
      if (i > 0) json += ',';
      json += "{\"key\":\"";
      json += themeElementKey(i);
      json += "\",\"label\":\"";
      json += themeElementLabel(i);
      json += "\"}";
    }
    json += ']';
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/themeall.json") {
    // Every id, filled or not: the editor's first dropdown lists all of them so an empty slot is still
    // somewhere the user can save into, and the label says which ones hold nothing.
    String json = "{";
    for (uint8_t i = 0; i < themeCount(); i++) {
      if (i > 0) json += ',';
      json += '"' + String(i) + "\":\"";
      // An empty slot is an EMPTY STRING rather than a fabricated label: the editor decorates names
      // itself (its two dropdowns label the same slot differently) and it reads "empty" from exactly
      // this, so there is no marker string for the two sides to disagree about.
      if (themeFilled(i)) json += themeName(i);
      json += '"';
    }
    json += '}';
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/themeactive.json") {
    // One number: which theme the device is using.  The editor opens on this instead of on the first
    // built-in, so a fresh page starts from what is on the panel and its Save cannot quietly commit
    // something the user never chose.
    String json = "{\"id\":";
    json += config.store.themeId;
    json += '}';
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/themedata.json") {
    // One theme in the same shape the slot files use, so the page fills its grid with the identical
    // code path whether the theme came from flash or from a file.
    const int id = request->hasArg("id") ? request->arg("id").toInt() : -1;
    if (id < 0 || id >= (int)themeCount() || !themeFilled((uint8_t)id)) {
      request->send(404, "text/plain", "No such theme");
      return;
    }
    String json;
    themeJsonFor(themeAt((uint8_t)id), themeName((uint8_t)id), json);
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/xtheme.json") {
    // Export one slot as a download.  It comes straight off the device, so the file is byte for byte what
    // a save would have written, and it can go back the same way - Save IS the import, because it parses
    // whatever this produced.  The reason it exists: the slot files are the only copy of a custom theme,
    // so a filesystem reflash loses them unless they were taken out first.
    const int slot = request->hasArg("slot") ? request->arg("slot").toInt() : -1;
    if (slot < 0 || slot >= THEME_CUSTOM_MAX) {
      request->send(400, "text/plain", "Bad slot");
      return;
    }
    const uint8_t id = (uint8_t)(THEME_BUILTIN_COUNT + slot);
    if (!themeFilled(id)) {
      request->send(404, "text/plain", "That slot is empty");
      return;
    }
    String json;
    themeJsonFor(themeAt(id), themeName(id), json);
    // A suggested file name, so the browser's save dialog arrives pre-filled.  The theme's own name, made
    // safe for a file system: anything a path cannot carry becomes an underscore, but UTF-8 bytes are kept
    // because the RFC 5987 form of the header carries them properly for the browsers that read it alongside
    // the plain one.  A name with nothing usable left in it keeps the slot's own file name instead, which is
    // what the device stores the theme as anyway.
    String stem;
    for (const char* p = themeName(id); *p != '\0'; p++) {
      const char c = *p;
      const bool plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                         c == ' ' || c == '-' || c == '_' || c == '.';
      stem += (plain || (uint8_t)c >= 0x80) ? c : '_';
    }
    stem.trim();
    String disposition;
    if (stem.length() == 0) {
      disposition = "attachment; filename=\"";
      disposition += themeSlotFileName((uint8_t)slot);
      disposition += '"';
    } else {
      // Two names in one header: the plain, quoted form for anything that does not read RFC 5987, and the
      // quoted-string-free UTF-8 form for everything that does.  The filename* value must NOT be quoted -
      // a closing quote there is not a delimiter, it is part of the value, and browsers turn the illegal
      // character into an underscore when they pre-fill the save dialog (which is where ".json_" came from).
      disposition = "attachment; filename=\"ehRadioTheme-";
      disposition += stem;
      disposition += ".json\"; filename*=UTF-8''ehRadioTheme-";
      for (size_t i = 0; i < stem.length(); i++) {
        const uint8_t b = (uint8_t)stem[i];
        const bool plain = (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z') || (b >= '0' && b <= '9') ||
                           b == '-' || b == '_' || b == '.';
        if (plain) {
          disposition += (char)b;
        } else {
          char esc[5];
          snprintf(esc, sizeof(esc), "%%%02X", b);
          disposition += esc;
        }
      }
      disposition += ".json";
    }
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Content-Disposition", disposition);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/xthemeall.json") {
    // Every filled slot in one download.  The shape follows the page's rule: one theme is that theme's own
    // document, so a single-theme device gets the identical file from either Export button, and more than
    // one is an array in slot order with null where a slot holds nothing.
    String json;
    themeJsonForAllSlots(json);
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Content-Disposition", String("attachment; filename=\"ehRadioThemes-Backup") + dspSuffix() + ".json\"");
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->method() == HTTP_POST && request->url() == "/xtheme") {
    const AsyncWebParameter *actionArg = request->getParam("action", true);
    const AsyncWebParameter *slotArg = request->getParam("slot", true);
    if (actionArg == nullptr || slotArg == nullptr) {
      request->send(400, "text/plain", "action and slot are required");
      return;
    }
    const int slot = slotArg->value().toInt();
    if (slot < 0 || slot >= THEME_CUSTOM_MAX) {
      request->send(400, "text/plain", "Bad slot");
      return;
    }
    const uint8_t id = (uint8_t)(THEME_BUILTIN_COUNT + slot);

    if (actionArg->value() == "delete") {
      themeDeleteSlot((uint8_t)slot);
      if (config.store.themeId == id) {
        // The theme the device is using has just stopped existing, so the choice falls back to the
        // factory theme and is persisted.  This is the one place the editor writes NVS, and it is
        // because a stored id with nothing behind it cannot be left behind.  applyTheme() repaints the
        // panel through the ordinary theme path - a delete is a real change, not a preview.
        config.store.themeId = 0;
        config.saveValue(&config.store.themeId, (uint8_t)0);
        display.applyTheme(0);
      }
      request->send(200, "text/plain", "OK");
      return;
    }
    if (actionArg->value() == "save") {
      const AsyncWebParameter *dataArg = request->getParam("data", true);
      if (dataArg == nullptr) {
        request->send(400, "text/plain", "data is required");
        return;
      }
      ThemeData parsed;
      char name[33];
      name[0] = '\0';
      if (!themeParseTheme(dataArg->value().c_str(), &parsed, name, sizeof(name))) {
        request->send(400, "text/plain", "Bad theme JSON");
        return;
      }
      if (!themeSaveSlot((uint8_t)slot, name, &parsed)) {
        request->send(500, "text/plain", "Write failed");
        return;
      }
      // Save is the editor's one committing action, so it does both halves: the slot is written AND it
      // becomes the device's theme.  That is what makes the panel show it and options.html agree about
      // which theme is in use.  It is a real theme change rather than a preview, so it goes through the
      // ordinary theme path — the same one the WebUI dropdown uses — which also means it resets the
      // pre-sleep countdown exactly as any other theme change does.
      //
      // `use=0` is for the bulk import, which installs themes without the device leaving whatever it was
      // already using: ten sequential saves would otherwise leave it sitting on the last one imported.
      const bool useIt = request->hasParam("use", true)
                           ? request->getParam("use", true)->value().toInt() != 0
                           : true;
      if (useIt) {
        config.saveValue(&config.store.themeId, id);
        display.applyTheme(id);
      }
      request->send(200, "text/plain", "OK");
      return;
    }
    request->send(400, "text/plain", "Bad action");
    return;
  }
  if (request->method() == HTTP_POST && request->url() == "/themeapply") {
    const AsyncWebParameter *dataArg = request->getParam("data", true);
    if (dataArg == nullptr) {
      request->send(400, "text/plain", "data is required");
      return;
    }
    // The body lands in the staging theme and the display task takes it from there; this task never
    // touches the live theme, and nothing at all is written to a file or to NVS.  A key the body leaves
    // out comes back black, the same rule the files follow - and the page always sends all 42 keys, so
    // that only ever shows up for a hand-made request.
    if (!themeParseTheme(dataArg->value().c_str(), themeStaging(), nullptr, 0)) {
      request->send(400, "text/plain", "Bad theme JSON");
      return;
    }
    display.putRequest(THEMEPREVIEW);
    request->send(200, "text/plain", "OK");
    return;
  }
  #endif

  // ---------------------------------------------------------------------------
  // The layout editor.  The same shape as the theme editor above and the same rules - one JSON field
  // carries the document, the handler stages it and the display task applies it, and nothing here writes
  // a file - but unlike the theme half it is offered on every panel that has a registry, because a layout
  // is a set of pixel positions rather than a palette, so an OLED uses it too.
  // ---------------------------------------------------------------------------
  #ifndef DUMMYDISPLAY
  if (request->url() == "/layout-elements.json") {
    // The groups and the field table, straight off conf_index.h: each field's type, its flags and its own
    // cells, so the page draws one card per field and cannot mispair a cell with its key.
    String json = "{\"groups\":[";
    for (uint8_t g = 0; g < CONF_GROUP_COUNT; g++) {
      if (g > 0) json += ',';
      json += '"';
      json += _confGroups[g];
      json += '"';
    }
    json += "],\"fields\":[";
    for (uint8_t f = 0; f < CONF_FIELD_COUNT; f++) {
      if (f > 0) json += ',';
      json += "{\"key\":\"";
      json += _confFields[f].key;
      json += "\",\"label\":\"";
      json += _confFields[f].label;
      json += "\",\"type\":";
      json += _confFields[f].type;
      json += ",\"group\":";
      json += _confFields[f].group;
      json += ",\"flags\":";
      json += _confFields[f].flags;
      // A bit per cell index: the page labels those cells "unused" and greys them.  The conf still writes
      // them, because the struct has them - see CONF_CELL_BIT in conf_index.h.
      json += ",\"unused\":";
      json += _confFields[f].unused;
      json += ",\"cells\":[";
      const uint8_t cells = _confCellCounts[_confFields[f].type];
      for (uint8_t c = 0; c < cells; c++) {
        if (c > 0) json += ',';
        json += "{\"key\":\"";
        json += _confCells[_confFields[f].type][c].key;
        json += "\",\"label\":\"";
        json += _confCells[_confFields[f].type][c].label;
        json += "\",\"kind\":";
        json += _confCells[_confFields[f].type][c].kind;
        json += '}';
      }
      json += "]}";
    }
    json += "]}";
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/layoutall.json") {
    // Every id, filled or not: the source list shows what each slot holds and the target list shows what a
    // save would overwrite, so an empty slot is an empty string and the page decorates it.
    String json = "{";
    for (uint8_t i = 0; i < layoutCount(); i++) {
      if (i > 0) json += ',';
      json += '"' + String(i) + "\":\"";
      if (layoutFilled(i)) json += layoutName(i);
      json += '"';
    }
    json += '}';
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/layoutactive.json") {
    // The layout the device is using, so the page opens on it rather than on the first built-in, plus the
    // editor's two switches, which are runtime-only and have to come back with the layout or the boxes would lie.
    String json = "{\"id\":";
    json += config.store.layoutId;
    json += ",\"widgetsOn\":";
    json += widgetsEditorForceOn ? 1 : 0;
    json += ",\"widgetsOff\":";
    json += widgetsEditorForceOff ? 1 : 0;
    json += '}';
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/layoutdata.json") {
    const int id = request->hasArg("id") ? request->arg("id").toInt() : -1;
    if (id < 0 || id >= (int)layoutCount() || !layoutFilled((uint8_t)id)) {
      request->send(404, "text/plain", "No such layout");
      return;
    }
    String json;
    layoutDocFor(layoutSource((uint8_t)id), layoutName((uint8_t)id), json);
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->method() == HTTP_POST && request->url() == "/layoutapply") {
    const AsyncWebParameter *dataArg = request->getParam("data", true);
    if (dataArg == nullptr) {
      request->send(400, "text/plain", "data is required");
      return;
    }
    // The body lands in the staging layout and the display task takes it from there; this task never touches
    // the live layout, and nothing is written to a file or to NVS.  A layout for a different panel and one
    // that has lost its station or playlist line are refused here as well as on the page: the first would
    // draw nonsense and the second is the one way this feature could break the device's own screens.
    bool screenOk = false;
    if (!layoutParseDoc(dataArg->value().c_str(), layoutStaging(), nullptr, 0, &screenOk)) {
      request->send(400, "text/plain", "Bad layout JSON");
      return;
    }
    if (!screenOk) {
      request->send(400, "text/plain", "That layout is for another screen");
      return;
    }
    if (!layoutRequiredOk(layoutStaging())) {
      request->send(400, "text/plain", "A layout must keep its station and playlist lines");
      return;
    }
    display.putRequest(LAYOUTPREVIEW);
    request->send(200, "text/plain", "OK");
    return;
  }
  if (request->method() == HTTP_POST && request->url() == "/editorwidgets") {
    // The two switches that let the editor lay out widgets whose hardware is absent, whose style is off, or which
    // the user's own options would otherwise show.  They live in RAM on purpose - a reboot has to hand the device
    // back as the user left it - and the display task has to re-init for a gate it cannot see to move, hence
    // APPLYSTATE.  `mode` is on, off, or neither (both cleared), so the pair can never be set together here.
    const String mode = request->hasArg("mode") ? request->arg("mode") : String();
    widgetsEditorForceOn  = (mode == "on");
    widgetsEditorForceOff = (mode == "off");
    // The weather is the one thing force-on has to ASK for rather than merely reveal: a layout can only be
    // positioned against a real line, so turning it on fetches now instead of waiting for the next sync
    // interval, and turning it off rebuilds the string without the four fields the editor pretended were on.
    if (widgetsEditorForceOn) network.forceWeather = true;
    network.buildWeatherString();
    display.putRequest(APPLYSTATE);
    request->send(200, "text/plain", mode == "on" ? "on" : (mode == "off" ? "off" : "none"));
    return;
  }
  if (request->url() == "/xlayout.json") {
    // Export one slot as a download, taken from the device, so the file is exactly what a save would write and
    // can go back the same way: Save IS the import, because it parses whatever this produced.  The slot files
    // are the only copy of a custom layout, so a filesystem reflash loses them unless they came out first.
    const int slot = request->hasArg("slot") ? request->arg("slot").toInt() : -1;
    if (slot < 0 || slot >= LAYOUT_SLOT_COUNT) {
      request->send(400, "text/plain", "Bad slot");
      return;
    }
    const uint8_t id = (uint8_t)(layoutCount() - LAYOUT_SLOT_COUNT + slot);
    if (!layoutFilled(id)) {
      request->send(404, "text/plain", "That slot is empty");
      return;
    }
    String json;
    layoutDocFor(layoutSource(id), layoutName(id), json);
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Content-Disposition", attachmentName("ehRadioLayout-", layoutName(id), layoutSlotFileName((uint8_t)slot)));
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/xlayoutall.json") {
    // Every filled slot in one download: one layout is that layout's own document, so a single-layout device
    // gets the identical file from either export button, and more than one is an array in slot order.
    String json;
    layoutDocForAllSlots(json);
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Content-Disposition", String("attachment; filename=\"ehRadioLayouts-Backup") + dspSuffix() + ".json\"");
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->method() == HTTP_POST && request->url() == "/xlayout") {
    const AsyncWebParameter *actionArg = request->getParam("action", true);
    const AsyncWebParameter *slotArg = request->getParam("slot", true);
    if (actionArg == nullptr || slotArg == nullptr) {
      request->send(400, "text/plain", "action and slot are required");
      return;
    }
    const int slot = slotArg->value().toInt();
    if (slot < 0 || slot >= LAYOUT_SLOT_COUNT) {
      request->send(400, "text/plain", "Bad slot");
      return;
    }
    const uint8_t id = (uint8_t)(layoutCount() - LAYOUT_SLOT_COUNT + slot);

    if (actionArg->value() == "delete") {
      layoutDeleteSlot((uint8_t)slot);
      if (config.store.layoutId == id) {
        // The layout the device is using has just stopped existing, so the choice falls back to the factory
        // layout and is persisted: a stored id with nothing behind it cannot be left behind.  This is the one
        // place the layout editor writes NVS, and applyLayout() repaints through the ordinary layout path
        // because a delete is a real change rather than a preview.
        config.store.layoutId = 0;
        config.saveValue(&config.store.layoutId, (uint8_t)0);
        display.applyLayout(0);
      }
      request->send(200, "text/plain", "OK");
      return;
    }
    if (actionArg->value() == "save") {
      const AsyncWebParameter *dataArg = request->getParam("data", true);
      if (dataArg == nullptr) {
        request->send(400, "text/plain", "data is required");
        return;
      }
      LayoutData parsed;
      char name[33];
      name[0] = '\0';
      bool screenOk = false;
      if (!layoutParseDoc(dataArg->value().c_str(), &parsed, name, sizeof(name), &screenOk)) {
        request->send(400, "text/plain", "Bad layout JSON");
        return;
      }
      // The same two refusals as the preview, and for the same reasons: one is a file made for another panel,
      // and the other is the one way this feature could break the device's own screens.  A widget merely off
      // the panel edge is NOT refused - only the page can judge whether that was deliberate, and it warns.
      if (!screenOk) {
        request->send(400, "text/plain", "That layout is for another screen");
        return;
      }
      if (!layoutRequiredOk(&parsed)) {
        request->send(400, "text/plain", "A layout must keep its station and playlist lines");
        return;
      }
      if (!layoutSaveSlot((uint8_t)slot, name, &parsed)) {
        request->send(500, "text/plain", "Write failed");
        return;
      }
      // Save writes the slot AND makes it the layout in use, which is what makes the panel show it and
      // options.html agree.  `use=0` is for a bulk restore, which installs layouts without the device leaving
      // whatever it was already showing.
      const bool useIt = request->hasParam("use", true)
                           ? request->getParam("use", true)->value().toInt() != 0
                           : true;
      if (useIt) {
        config.saveValue(&config.store.layoutId, id);
        display.applyLayout(id);
      }
      request->send(200, "text/plain", "OK");
      return;
    }
    request->send(400, "text/plain", "Bad action");
    return;
  }
  #endif

  if (request->url() == "/themes.json") {
    String json = display.getThemeListJson();
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/layouts.json") {
    String json = display.getLayoutListJson();
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/fonts.json") {
    String json = display.getSystemFontListJson();
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (request->url() == "/clockfonts.json") {
    String json = display.getClockFontListJson();
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", json);
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (strcmp(request->url().c_str(), "/settings.html") == 0 || strcmp(request->url().c_str(), "/ir.html") == 0) {
    request->send(200, "text/html", index_html);
    return;
  }
  if (request->method() == HTTP_GET && request->url() == "/uploader") {
    sendServerPage(request, pagePart(emptyfs_head), pagePart(emptyfs_tail));
    return;
  }
  // Fallback: try LittleFS for files not in PSRAM cache ??check .gz variant first
  if (request->method() == HTTP_GET) {
    char fsPath[64];
    snprintf(fsPath, sizeof(fsPath), "/www%s", request->url().c_str());
    char gzPath[sizeof(fsPath) + 4];
    snprintf(gzPath, sizeof(gzPath), "%s.gz", fsPath);
    if (LittleFS.exists(gzPath)) {
      AsyncWebServerResponse *response = request->beginResponse(LittleFS, gzPath, mimeTypeForFile(request->url().c_str()));
      response->addHeader("Content-Encoding", "gzip");
      request->send(response);
      return;
    }
    if (LittleFS.exists(fsPath)) {
      request->send(LittleFS, fsPath);
      return;
    }
  }
  FUNCTIONLOG("Netserver", "Not Found (404 error): %s", request->url().c_str());
  request->send(404, "text/plain", "Not found");
}

void handleIndex(AsyncWebServerRequest * request) {
  if (!config.wwwFilesExist) {
    if (request->url()=="/" && request->method() == HTTP_GET) {
      if (request->hasArg("l")) {
        cmd.exec("locale_webui", request->arg("l").c_str(), 0, CommandSource::HttpUrl);
        sendServerPage(request, pagePart(emptyfs_head), pagePart(emptyfs_tail));
        return;
      }
      sendServerPage(request, pagePart(emptyfs_head), pagePart(emptyfs_tail)); return;
    }
    if (request->url()=="/" && request->method() == HTTP_POST) {
      if (request->arg("ssid")!="" && request->arg("pass")!="") {
        char buf[80];
        memset(buf, 0, sizeof(buf));
        snprintf(buf, sizeof(buf), "%s\t%s", request->arg("ssid").c_str(), request->arg("pass").c_str());
        request->redirect("/");
        utility.saveWifi(buf);
        return;
      }
      request->redirect("/"); 
      ESP.restart();
      return;
    }
    FUNCTIONLOG("Netserver", "Not Found (404 error): %s", request->url().c_str());
    request->send(404, "text/plain", "Not found");
    return;
  } // end if (!config.wwwFilesExist)
  #if defined(HTTP_USER) && defined(HTTP_PASS)
    if (network.status == CONNECTED) {
      if (!request->authenticate(HTTP_USER, HTTP_PASS)) {
        return request->requestAuthentication();
      }
    }
  #endif
  #ifdef USE_SD
    // While the SD File Manager is open the root belongs to it: a second tab, a bookmark, a captive-portal
    // redirect or a Home Assistant link must not land on a player UI whose buttons are all refused.  A
    // redirect, not the page body: the manager then keeps ONE address for the whole session, so its own
    // reloads never depend on the device's state at that instant, and this response is a constant.
    if (filemanager.active() && strcmp(request->url().c_str(), "/") == 0) {
      request->redirect("/sdmanager.html");
      return;
    }
  #endif
  if (strcmp(request->url().c_str(), "/") == 0 && request->params() == 0) {
    if (network.status == CONNECTED) {
      // The root is the one response whose body depends on the mode (player, or the redirect above), and the
      // String overload of send() adds no cache headers at all - unlike the file responses, which the library
      // marks no-cache itself.  Marked explicitly, like every other dynamic response here.
      AsyncWebServerResponse *response = request->beginResponse(200, "text/html", index_html);
      response->addHeader("Cache-Control", "no-cache, no-store, must-revalidate");
      request->send(response);
    } else {
      request->redirect("/settings.html");
    }
    return;
  }
  if (network.status == CONNECTED) {
    int paramsNr = request->params();

    bool handledAny = false;
    bool shouldRedirect = false;
    bool shouldRestart = false;

    bool hasSleep = request->hasArg("sleep");
    bool hasAfter = request->hasArg("after");
    String sleepValue;
    if (hasSleep) {
      sleepValue = request->getParam("sleep")->value();
    }
    if (hasAfter) {
      if (sleepValue.length() == 0) sleepValue = "0";
      sleepValue += ",";
      sleepValue += request->getParam("after")->value();
    }

    bool dispatchedAfterSleep = false;
    for (int i = 0; i < paramsNr; ++i) {
      const AsyncWebParameter* p = request->getParam(i);
      String command = p->name();
      if (command == "after") {
        if (!hasSleep && !dispatchedAfterSleep) {
          dispatchedAfterSleep = true;
          if (cmd.exec("sleep", sleepValue.c_str(), 0, CommandSource::HttpUrl)) handledAny = true;
        }
        continue;
      }

      String value = (command == "sleep" && sleepValue.length() > 0) ? sleepValue : p->value();
      if (cmd.exec(command.c_str(), value.c_str(), 0, CommandSource::HttpUrl)) {
        handledAny = true;
        if (command == "reset" || command == "clearfs") shouldRedirect = true;
        if (command == "clearfs") shouldRestart = true;
      }
    }

    if (handledAny) {
      if (shouldRedirect) {
        request->redirect("/");
        if (shouldRestart) { FUNCTIONLOG("REBOOT", "Reboot."); delay(100); ESP.restart(); }
        return;
      }
      request->send(200, "text/plain", "");
      return;
    }

    request->send(404, "text/plain", "Not found");
    
  } else {
    request->send(404, "text/plain", "Not found");
  }
}
