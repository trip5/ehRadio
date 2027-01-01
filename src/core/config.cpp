#include "options.h"
#include <esp32-hal-cpu.h>   // getCpuFrequencyMhz / getXtalFrequencyMhz / getApbFrequency, for the boot probe below
#include <esp_system.h>
#include <ctype.h>
#include <cstddef>
#include <esp_log.h>
#include <ESPFileUpdater.h>
#include <nvs_flash.h>
#include <nvs.h>
#include <driver/rtc_io.h>
#include "config.h"
#include "backlightcontrols.h"
#include "battery.h"
#include "controls.h"
#include "display.h"
#include "logging.h"
#include "netserver.h"
#include "network.h"
#include "player.h"
#include "rtcsupport.h"
#include "startup.h"
#include "telnet.h"
#include "utility.h"
#include "../displays/dspcore.h"
#include "../displays/themes.h"
#include "../displays/themeregistry.h"
#include "../displays/layoutregistry.h"
#ifdef USE_SD
  #include "sdmanager.h"
#endif


const char* const Config::wwwFiles[] = {"options.js", "script.js", "script2.js", "style.css", "themes.css", "timezones.json",
                                        "curated.html", "editor.html", "irrecord.html", "options.html", "sdmanager.html", "search.html",
                                        "player.html"}; // keep main page at end (deleted when upgraded, last to be downloaded, so user sees emptyfs_html with wait message)
const size_t Config::wwwFilesCount = sizeof(Config::wwwFiles) / sizeof(Config::wwwFiles[0]);

const char* const Config::dataFiles[] = {PLAYLIST_FILE, SSIDS_FILE, VERSION_FILE, THEME_SLOT_FILES, LAYOUT_SLOT_FILES,
                                         "rb_srvrs.json"};
// The theme and layout slots are optional files rather than required ones, so they are here purely to keep pruneLittleFS() from deleting them;
// rb_srvrs.json is rebuilt by the services task under /data, so it must survive the prune too
const size_t Config::dataFilesCount = sizeof(Config::dataFiles) / sizeof(Config::dataFiles[0]);

#if defined(SPI_BUS_SECONDARY)
  SPIClass SPIB(SPI_BUS_SECONDARY);
#endif

Config config;
uint32_t vuPsramBytes = 0; // to be used for what the VU visualiser has taken from PSRAM (the spectrum's FFT scratch)
uint8_t _activeLocale = 0; // default is whatever is first (likely be_BY), updated at boot from config.store.locale_display

bool wasUpdated(ESPFileUpdater::UpdateStatus status) { return status == ESPFileUpdater::UPDATED; }

void u8fix(char *src) {
  if (strlen(src) == 0) return;
  char last = src[strlen(src)-1]; 
  if ((uint8_t)last >= 0xC2) src[strlen(src)-1]='\0';
}

void Config::init() {
  CONFIGTIMELOGRESET();
  loadPreferences();
  CONFIGTIMELOG("loadPreferences");
  if (!config.store.bootStableMarker) delay(1000);  // Allow serial monitor to connect before logging in Safe mode
  CONFIGTIMELOG("Safe mode delay 1000ms");
  bootInfo();
  CONFIGTIMELOG("bootInfo");
  #if RTCSUPPORTED
    if (rtc.init()) {
      BOOTLOG("RTC.init\tdone");
      _rtcFound = true;
    } else {
      ERRORLOG("RTC.init\tfailed");
    }
  #endif
  #if defined(SPIA_SCK) && (SPIA_SCK != 255)
    BOOTLOG("SPI A begin(SCK %d, MISO %d, MOSI %d): %s", SPIA_SCK, SPIA_MISO, SPIA_MOSI, (int)SPI.begin(SPIA_SCK, SPIA_MISO, SPIA_MOSI)?"ok":"error");
  #endif
  #if defined(SPIB_SCK) && (SPIB_SCK != 255)
    BOOTLOG("SPI B begin(SCK %d, MISO %d, MOSI %d): %s", SPIB_SCK, SPIB_MISO, SPIB_MOSI, (int)SPIB.begin(SPIB_SCK, SPIB_MISO, SPIB_MOSI)?"ok":"error");
  #endif
  // Bus A is restarted after bus B is started: starting the second host is what leaves the first one unable to transfer.
  #if defined(SPIA_SCK) && (SPIA_SCK != 255) && defined(SPIB_SCK) && (SPIB_SCK != 255)
    SPI.end();
    BOOTLOG("SPI A restarted after bus B: %s", (int)SPI.begin(SPIA_SCK, SPIA_MISO, SPIA_MOSI)?"ok":"error");
  #endif
  store.play_mode = store.play_mode & 0b11;
  if (store.play_mode>1) store.play_mode = PM_WEB;
  _sdOfflineSession = store.SDoffline;  // the one-shot reboot flag, read before setup() clears it
  CONFIGTIMELOG("RTC & SPI.begin & play_mode");
  _initHW();
  CONFIGTIMELOG("_initHW");
  #ifdef USE_SD
    _SDplaylistFS = getMode()==PM_SDCARD?&sdman:(true?&LittleFS:_SDplaylistFS);
  #else
    _SDplaylistFS = &LittleFS;
  #endif
}

void Config::loadPreferences() {
  CONFIGTIMELOGRESET();
  prefs.begin("ehradio", false);
  // Check config_set_magic first
  uint16_t configSetValue = 0;
  size_t configSetRead = prefs.getBytes("cfgset", &configSetValue, sizeof(configSetValue));
  if (configSetRead != sizeof(configSetValue) || configSetValue != 1867) {
    if (!netserver.isBootReady()) delay(1000); // this should only happen on FIRST boot but this delay helps catch it in serial
    if (configSetRead != sizeof(configSetValue)) {
      FUNCTIONLOG("Prefs", "NVS Sentinel absent (NVS uninitialized or corrupt), resetting to defaults...");
    } else {
      FUNCTIONLOG("Prefs", "Invalid config_set_magic (%u), resetting config...", configSetValue);
    }
    prefs.end();
    setDefaults();
    return;
  }
  CONFIGTIMELOG("prefs.begin & sentinel");
  // Load all fields in keyMap
  size_t keyCount = 0;
  for (size_t i = 0; keyMap[i].key != nullptr; ++i) {
    uint8_t* field = (uint8_t*)&store + keyMap[i].fieldOffset;
    size_t sz = keyMap[i].size;
    prefs.getBytes(keyMap[i].key, field, sz);
    keyCount++;
  }
  {
    char nm[40];
    snprintf(nm, sizeof(nm), "keyMap reads (%u keys)", (unsigned)keyCount);
    CONFIGTIMELOG(nm);
  }
  deleteOldKeys();
  CONFIGTIMELOG("deleteOldKeys");
  prefs.end();
  CONFIGTIMELOG("prefs.end");
}

void Config::saveLastStationUrl(const char* url, uint16_t waitMs) {
  if (url != nullptr && url[0] != '\0') {
    strlcpy(store.lastStationUrl, url, STATION_FIELD_LENGTH);
  }
  _lastStationUrlDueMs = millis() + waitMs;
}

void Config::changeMode(int newmode) {
  #ifdef USE_SD
    const bool active = player.isRunning() || player.isPaused();
    if (SD_CS==255) return;
    if (network.status==SDOFFLINE) return;  // no mode switching in offline SD mode
    if (network.status==SOFT_AP || display.mode()==LOST) {
      FUNCTIONLOG("REBOOT", "Marking NVS Pref keys for intentional reboot to SD Offline mode. Rebooting.");
      saveValue(&store.bootStableMarker, true);
      saveValue(&store.SDoffline, true);
      display.putRequest(NEWMODE, CLEAR);
      delay(100);
      ESP.restart();
    }
    if (!sdman.ready && newmode!=PM_WEB) {
      #if SD_CARD_DETECT_PIN!=255
        if (digitalRead(SD_CARD_DETECT_PIN)==HIGH) {
          WARNINGLOG("SD card not inserted");
          netserver.requestOnChange(GETPLAYERMODE, 0);
          sdman.stop();
          return;
        }
      #endif
      uint32_t _t_sdstart = millis();
      if (!sdman.start()) {
        WARNINGLOG("SD card not found");
        netserver.requestOnChange(GETPLAYERMODE, 0);
        sdman.stop();
        return;
      }
      FUNCTIONLOG("SD", "sdman.start: %lums", millis() - _t_sdstart);
    }
    if (newmode<0||newmode>MAX_PLAY_MODE) {
      store.play_mode++;
      if (getMode() > MAX_PLAY_MODE) store.play_mode=0;
    } else {
      store.play_mode=(playMode_e)newmode;
    }
    saveValue(&store.play_mode, store.play_mode);
    player.resetQueue();  // clear stale ticks commands before mode transition
    _SDplaylistFS = getMode()==PM_SDCARD?&sdman:(true?&LittleFS:_SDplaylistFS);
    player.clearMute();   // a mode change always cancels mute
    netserver.requestOnChange(GETPLAYERMODE, 0);
    if (getMode()==PM_SDCARD) {
      if (active) player.sendCommand({PR_STOP, 0});
      display.putRequest(NEWMODE, SDCHANGE);
      unsigned long _modeWaitStart = millis();
      while(display.mode()!=SDCHANGE && millis()-_modeWaitStart<2000)
        delay(10);
      delay(50);
    }
    if (getMode()==PM_WEB) {
      if (network.status==SDOFFLINE) {
        FUNCTIONLOG("REBOOT", "Marking NVS Pref key for intentional reboot. Rebooting.");
        saveValue(&store.bootStableMarker, true);
        display.putRequest(NEWMODE, CLEAR);
        delay(100);
        ESP.restart();
      }
      if (active) {
        player.stopSync();  // synchronous stop — closes SD audio file before unmount
        #if MUTE_PIN!=255
          digitalWrite(MUTE_PIN, MUTE_VAL);  // mute output immediately (DMA buffer still drains)
        #endif
      }
      uint32_t _t_sdstop = millis();
      sdman.stop();
      FUNCTIONLOG("SD", "sdman.stop: %lums", millis() - _t_sdstop);
    }
    if (!_bootDone) return;
    uint32_t _t_plinit = millis();
    initPlaylistMode();
    FUNCTIONLOG("SD", "initPlaylistMode: %lums", millis() - _t_plinit);
    if (active) player.sendCommand({PR_PLAY, getMode()==PM_WEB?store.lastStation:store.lastSdStation});
    netserver.resetQueue();
    netserver.requestOnChange(GETINDEX, 0);   // GETINDEX ends with PLAYLISTREADY, so the mode reaches the page first
    display.resetQueue();
    player.setReady();
    display.putRequest(NEWMODE, PLAYER);
    display.putRequest(NEWSTATION);
    display.putRequest(NEWTITLE);
    // The footer IP line carries the mode in its icon (the card pair in SD playback mode), and only a real page
    // change re-derives it: WEB -> SD passes through the SDCHANGE count screen, but SD -> WEB leaves the player
    // screen already up, so _switchMode() returns at its "same mode" guard and nothing rewrites the line.  Ask.
    display.putRequest(NEWIP, 0);
  #endif //#ifdef USE_SD
}

void Config::syncSDFS() {
  #ifdef USE_SD
    _SDplaylistFS = (getMode()==PM_SDCARD) ? (FS*)&sdman : (FS*)&LittleFS;
  #endif
}

void Config::beginOfflineSdSession() {
  _sdOfflineSession = true;
  syncSDFS();  // SDPLFS() has to answer &sdman from here on
}

// The "there is nothing to play" state, in one place.  The placeholder name is what the meta line shows
// (_station() renders config.station.name), and clearing the title is what blanks the two title lines (_title()
// renders config.station.title, split on " - ") - without it a web stream's title survives a card swap or a switch
// back to an empty card.  Neither line repaints on its own, so the caller must send NEWSTATION/NEWTITLE afterwards.
static void setNoStationState() {
  memset(config.station.url, 0, STATION_FIELD_LENGTH);
  memset(config.station.name, 0, STATION_FIELD_LENGTH);
  strncpy(config.station.name, "ehRadio", STATION_FIELD_LENGTH);
  config.station.dBcut = 0;
  config.setTitle("");
}

void Config::initSDPlaylist(bool force) {
  #ifdef USE_SD
    bool doIndex = force || !sdman.exists(INDEX_SD_PATH);
    if (!doIndex) {
      File index = sdman.open(INDEX_SD_PATH, "r");  // use sdman directly — SDPLFS() may be LittleFS after safe mode
      // Footer: [magic:4][count:4] = 8 bytes
      const size_t idxSize = index ? index.size() : 0;
      if (index && idxSize >= 12) {  // min: 1 entry (4) + footer (8)
        uint32_t magic, storedCount;
        index.seek(idxSize - 8);
        index.readBytes((char*)&magic, 4);
        index.readBytes((char*)&storedCount, 4);
        uint32_t currentCount = sdman.countAudioFiles();
        FUNCTIONLOG("SD", "Index found:\tcount: %u magic: %04X\tcurrent count: %u",
                    (unsigned)storedCount, (unsigned)magic, (unsigned)currentCount);
        // The walk above already paid for this figure: keep it as the total the SDCHANGE counter's zero-fill
        // width is taken from, until the re-index below replaces it with the count the new index holds.
        store.countStation = (uint16_t)currentCount;
        if (magic != 0x1867) {
          FUNCTIONLOG("SD", "Magic mismatch (should be 1867). Re-indexing.");
          doIndex = true;
        } else if (idxSize != (size_t)storedCount * 4 + 8) {
          FUNCTIONLOG("SD", "Index is %u bytes for %u tracks (expected %u). Re-indexing.",
                      (unsigned)idxSize, (unsigned)storedCount, (unsigned)((size_t)storedCount * 4 + 8));
          doIndex = true;
        } else if (storedCount != currentCount) {
          FUNCTIONLOG("SD", "File count mismatch. Re-indexing.");
          doIndex = true;
        } else if (currentCount > 0) {
          File csv = sdman.open(PLAYLIST_SD_PATH, "r");
          const size_t csvSize = csv ? csv.size() : 0;
          if (csv) csv.close();
          if (csvSize < (size_t)currentCount * 16) {
            FUNCTIONLOG("SD", "Playlist file holds %u bytes for %u tracks. Re-indexing.",
                        (unsigned)csvSize, (unsigned)currentCount);
            doIndex = true;
          }
        }
      } else {
        FUNCTIONLOG("SD", "Index open failed or too small. Re-indexing.");
        doIndex = true;
      }
      if (index) index.close();
    }
    if (doIndex) {
      FUNCTIONLOG("SD", "Waiting for SD card indexing.");
      sdman.indexSDPlaylist();
      store.countStation = utility.playlistLength();
      if (store.countStation > 0) {
        lastStation(_randomStation());   // a re-index picks a station, the way entering SD mode always has
      } else {
        // An empty card has no station to point at: _randomStation() would answer 1 for a list of nothing, and
        // the previous stream's title would stay on screen.  This is also the path a "delete everything, then
        // Done" takes, which never goes through initPlaylistMode().
        FUNCTIONLOG("SD", "no playable station after the re-index");
        lastStation(0);
        setNoStationState();
      }
    } else {
      store.countStation = utility.playlistLength();
    }
  #endif //#ifdef USE_SD
}

void Config::initPlaylistMode() {
  CONFIGTIMELOGRESET();
  uint16_t _lastStation = 0;
  uint16_t cs = utility.playlistLength();
  CONFIGTIMELOG("PlaylistLength #1");
  #ifdef USE_SD
    if (getMode()==PM_SDCARD) {
      #if SD_CARD_DETECT_PIN!=255
        if (digitalRead(SD_CARD_DETECT_PIN)==HIGH) {
          if (network.status == SDOFFLINE) {
            FUNCTIONLOG("SD", "No SD card. Staying in offline mode.");
            strncpy(config.station.name, "ehRadio", STATION_FIELD_LENGTH);
            return;  // no SD — nothing more to init
          } else {
            store.play_mode = PM_WEB;
            WARNINGLOG("SD card not inserted.");
            changeMode(PM_WEB);
            _lastStation = store.lastStation;
          }
        } else
      #endif
      if (!sdman.ready && !sdman.start()) {
        if (network.status == SDOFFLINE) {
          FUNCTIONLOG("SD", "SD mount failed so staying in offline mode");
          strncpy(config.station.name, "ehRadio", STATION_FIELD_LENGTH);
          return;  // no SD — nothing more to init
        } else {
          store.play_mode = PM_WEB;
          ERRORLOG("SD mount failed");
          changeMode(PM_WEB);
          _lastStation = store.lastStation;
        }
      } else {
        FUNCTIONLOG("SD", "SD card mounted");
        initSDPlaylist();
        cs = utility.playlistLength();  // refresh after potential re-index
        FUNCTIONLOG("SD", "SD card ready");
        _lastStation = store.lastSdStation;
        if (_lastStation > cs || _lastStation == 0) {
          _lastStation = (cs > 0) ? 1 : 0;
        }
      }
    } else {
      FUNCTIONLOG("SD", "done");
      _lastStation = store.lastStation;
    }
  #else
    store.play_mode = PM_WEB;
    _lastStation = store.lastStation;
  #endif //ifdef USE_SD
  CONFIGTIMELOG("SD/WEB mode branch");
  const bool wwwOk = (getMode()==PM_WEB) && config.wwwFilesExist;
  CONFIGTIMELOG("wwwFilesExist (cached)");
  if (wwwOk) {
    utility.initPlaylist();
    CONFIGTIMELOG("initPlaylist");
    cs = utility.playlistLength();
    CONFIGTIMELOG("PlaylistLength #2");
  }
  // The cached total the big number zero-fills to and _randomStation() picks from, and it has to describe the
  // playlist THIS mode browses.  One line here covers boot and every mode change in both directions, whatever
  // wwwOk decided - which is what kept an SD card's count on a web playlist.
  setCountStation(cs);
  log_i("%d" ,_lastStation);
  // Validate station number is within range
  if (cs == 0) {
    _lastStation = 0;  // No playlist, no valid station
  } else if (_lastStation > cs) {
    _lastStation = 1;  // Station out of range, reset to first
  } else if (_lastStation == 0) {
    if (getMode() == PM_WEB) {
      uint16_t found = utility.findStationByUrl(store.lastStationUrl);
      if (found > 0) {
        _lastStation = found;  // Resolved from persisted URL
      }
      // else: stays 0 — will fall through to "ehRadio" below
    } else {
      _lastStation = _randomStation();  // SD mode: pick a random track
    }
  }
  CONFIGTIMELOG("Station validation & findStationByUrl");
  lastStation(_lastStation);
  // SD Offline Mode is a session, so the stored mode is left alone.
  if (!_sdOfflineSession) saveValue(&store.play_mode, store.play_mode);
  CONFIGTIMELOG("lastStation & saveValue");
  _bootDone = true;
  // Ask the only question that matters: is there a station we can actually load?  A count cannot answer it -
  // playlistLength() derives the SD count from the index file's size, and an index holding no entries is still
  // large enough to report one - so an empty card used to resolve to a station that does not exist and keep
  // whatever name was already there.  A failed read leaves the table untouched (by design), so the placeholder
  // has to be applied on top of it.
  const bool haveStation = (_lastStation > 0) && utility.loadStation(_lastStation);
  if (!haveStation) {
    FUNCTIONLOG("SD", "no playable station (playlist length %u) - showing the ehRadio placeholder", (unsigned)cs);
    setNoStationState();
  }
  // Paint the two derived text lines from what the table now holds.  _station() renders the meta line from
  // config.station.name and _title() renders both title lines from config.station.title, and neither repaints on
  // its own - this is the only place the boot path passes through, which is why a meta line nothing had drawn
  // stayed blank until some other path happened to request it.  While a screen we own is up both requests are
  // dropped, and changeMode() sends them again after its own page switch.
  display.putRequest(NEWSTATION);
  display.putRequest(NEWTITLE);
}

void Config::_initHW() {
  loadTheme();
  loadLayout();
  #if IR_PIN!=255
    loadIR();
  #endif
  #if BRIGHTNESS_PIN!=255
    pinMode(BRIGHTNESS_PIN, OUTPUT);
    setBrightness(false);
  #endif
  #if SD_CARD_DETECT_PIN!=255
    pinMode(SD_CARD_DETECT_PIN, INPUT_PULLUP);
  #endif
}

// theme_t is filled by memcpy from a ThemeData, field for field, so the two shapes are one contract: the
// element table is asserted against ThemeData in themes.h, and this closes the other end of it.
static_assert(sizeof(theme_t) == sizeof(ThemeData),
              "theme_t and ThemeData have drifted: a field was added to one and not the other.");

void Config::loadTheme() {
  // Through the registry rather than straight off the table: the id may name a user slot, and it may
  // name a slot whose file has since been deleted.  themeValidId() answers both - it hands back the
  // id when a theme is really there and 0 otherwise, so the persisted id cannot dangle.  The id is
  // resolved on every class: it is the editor/WebUI's bookkeeping, not the panel's ink.
  config.store.themeId = themeValidId(config.store.themeId);
  // The colours are copied only on a colour panel.  On a mono or greyscale one, config.theme is NOT a
  // theme: it is the driver's fixed palette, applied in DspCore::initDisplay() by tools/oledcolorfix.h
  #ifdef DSP_TFT
    if (!themeCopy(config.store.themeId, &theme)) themeCopy(0, &theme);
  #endif
}

void Config::loadLayout() {
  // Through the registry for the same reason loadTheme() is: the id may name a user slot, and it may name
  // one whose file has since been deleted, so layoutValidId() resolves it to something real or to 0.  The
  // values themselves are read by the display task, which copies from this same id into activeLayout.
  // A build with no display has no registry and no layouts at all, so the stored id is left exactly as it was.
  #ifndef DUMMYDISPLAY
    config.store.layoutId = layoutValidId(config.store.layoutId);
  #endif
}

// Flashed defaults for the go-to slots; an empty string means "no default here", so a Reset leaves that slot alone.
static const char* const gotoDefault[GOTO_COUNT] = {
  BTN_GOTO1_URL, BTN_GOTO2_URL, BTN_GOTO3_URL, BTN_GOTO4_URL,
  BTN_GOTO5_URL, BTN_GOTO6_URL, BTN_GOTO7_URL, BTN_GOTO8_URL,
};

// The check is off: its cached result, the OTA retry budget and the WebUI notice go too
void Config::clearUpdateCheck() {
  if (LittleFS.exists(NEWVER_PATH)) LittleFS.remove(NEWVER_PATH);
  if (LittleFS.exists(NEWVER_META_PATH)) LittleFS.remove(NEWVER_META_PATH);
  netserver.newVersion = String(RADIOVERSION);
  netserver.newVersionAvailable = false;
  saveValue(&store.newVerAttempts, static_cast<uint8_t>(0));
  saveValue(store.newVerUpdate, "");
  char msg[96];
  snprintf(msg, sizeof(msg), "{\"onlineupdateavailable\":false,\"remoteVersion\":\"%s\"}", RADIOVERSION);
  websocket.textAll(msg);
}

void Config::defaultSettings(const char *val, uint8_t clientId) {
  if (strcmp(val, "controls") == 0) {
    saveValue(&store.smartstart, (bool)SMART_START);
    saveValue(&store.oneclickswitch, (bool)ONE_CLICK_SWITCH);
    saveValue(&store.fliptouch, (bool)TOUCH_FLIP);
    controls.flipTS();
    saveValue(&store.dbgtouch, (bool)TOUCH_DEBUG);
    controls.setEncAcceleration(ROTARY_ACCEL);
    controls.setIRTolerance(IR_TOLERANCE);
    // Every slot resets like any other setting: the macro value is restored, and no macro means empty, not "keep".
    for (uint8_t i = 0; i < GOTO_COUNT; i++) {
      char* field = gotoField((uint8_t)(i + 1));
      if (field == nullptr) continue;
      const bool changed = strcmp(field, gotoDefault[i]) != 0;
      if (!setGotoUrl((uint8_t)(i + 1), gotoDefault[i])) {
        WARNINGLOG("goto%u default is not an HTTP(S) URL", (unsigned)(i + 1));
        continue;
      }
      if (changed) netserver.requestOnChange(GETGOTO, clientId, (uint8_t)(i + 1));
    }
    netserver.requestOnChange(GETCONTROLS, clientId);
    return;
  }
  if (strcmp(val, "screen") == 0) {
    saveValue(&store.flipscreen, (bool)SCREEN_FLIP);
    display.flip();                 // a setRotation: the repaint the single request below queues shows it
    saveValue(&store.invertdisplay, (bool)SCREEN_INVERT);
    saveValue(&store.inverttitle, INVERT_TITLE);
    saveValue(&store.themeId, (uint8_t)0);
    saveValue(&store.layoutId, (uint8_t)0);
    saveValue(&store.systemFontId, (uint8_t)DISPLAYFONT);
    saveValue(&store.clockFontId, (uint8_t)CLOCKFONT);
    saveValue(&store.pretextALLCAPS, (bool)PRETEXT_ALLCAPS);
    saveValue(&store.numplaylist, (bool)NUMBERED_PLAYLIST);
    saveValue(&store.playlistPages, (bool)PLAYLIST_MODE_PAGED);
    saveValue(&store.clock12, (bool)CLOCK_TWELVE);
    saveValue(&store.clockglow, (bool)CLOCKGLOW);
    saveValue(&store.digitsglow, (bool)DIGITSGLOW);
    saveValue(&store.volumepage, (bool)VOLUME_PAGE);
    saveValue(&store.bufferbar, (bool)SHOW_BUFFERBAR);
    saveValue(&store.vumeter, (bool)SHOW_VU_METER);
    saveValue(&store.vupeak, (bool)SHOW_VU_PEAK);
    saveValue(&store.vustyle, (uint8_t)VU_STYLE_DEFAULT);
    saveValue(&store.dimmingEnabled, (bool)DIMMING_ENABLED);
    saveValue(&store.dimmingTimeout, (uint16_t)DIMMING_TIMEOUT);
    saveValue(&store.dimmingBrightness, (uint8_t)DIMMING_BRIGHTNESS);
    store.dspon = true;  // runtime state only: the display is always on at boot/reset, never restored from NVS
    store.brightness = (uint8_t)SCREEN_BRIGHTNESS; setBrightness(false);
    backlightControls.restart();
    // One screen update
    display.applyFonts((uint8_t)DISPLAYFONT, (uint8_t)CLOCKFONT);
    netserver.requestOnChange(GETACTIVE, 0);
    netserver.requestOnChange(GETSCREEN, clientId);
    return;
  }
  if (strcmp(val, "screensaver") == 0) {
    saveValue(&store.screensaverEnabled, (bool)SS_NOTPLAYING);
    saveValue(&store.screensaverBlank, (bool)SS_NOTPLAYING_BLANK);
    saveValue(&store.screensaverTimeout, (uint16_t)SS_NOTPLAYING_TIME);
    saveValue(&store.screensaverPlayingEnabled, (bool)SS_PLAYING);
    saveValue(&store.screensaverPlayingBlank, (bool)SS_PLAYING_BLANK);
    saveValue(&store.screensaverPlayingTimeout, (uint16_t)SS_PLAYING_TIME);
    saveValue(&store.screensaverFullDateTime, (bool)SS_FULL_DATETIME);
    saveValue(&store.screensaverText, (bool)SS_INFO_TEXT);
    saveValue(&store.screensaverClockSmaller, (bool)SS_SMALLER_CLOCK);
    saveValue(&store.screensaverVU, (bool)SS_VU);
    saveValue(&store.screensaverVUStyle, (uint8_t)SS_VU_STYLE);
    saveValue(&store.screensaverVUpeak, (bool)SS_VUPEAK);
    saveValue(&store.sleeptimer, (bool)SS_SLEEPTIMER);
    saveValue(&store.sleepSsTimeout, (uint16_t)SS_SLEEPTIME);
    sleepTicks = 0;
    if (isScreensaver) {
      const bool blank = player.isRunning() ? store.screensaverPlayingBlank : store.screensaverBlank;
      display.putRequest(SSREBUILD, blank ? SCREENBLANK : SCREENSAVER);
    }
    netserver.requestOnChange(GETACTIVE, 0);
    netserver.requestOnChange(GETSCREENSAVER, clientId);
    return;
  }
  if (strcmp(val, "locale") == 0) {
    saveValue(store.locale_webui, WEBUI_LOCALE);
    saveValue(store.locale_display, DSP_LOCALE);
    _activeLocale = l10n_findLocale(config.store.locale_display);
    network.buildWeatherString();
    display.putRequest(CLOCK, true);
    saveValue(store.tz_name, TIMEZONE_NAME);
    saveValue(store.tzposix, TIMEZONE_POSIX);
    saveValue(store.sntp1, SNTP_1);
    saveValue(store.sntp2, SNTP_2);
    saveValue(&store.timesyncinterval, (uint8_t)TIME_SYNC_INTERVAL);
    network.forceTimeSync = true;
    network.requestTimeSync(true);
    network.forceTimeSync = true;
    netserver.requestOnChange(GETLOCALE, clientId);
    return;
  }
  if (strcmp(val, "weather") == 0) {
    saveValue(&store.showweather, false);
    saveValue(&store.weathersyncinterval, (uint8_t)WEATHER_SYNC_INTERVAL);
    saveValue(&store.weathertempimp, (bool)WEATHER_TEMPERATURE_F);
    saveValue(&store.weatherpressimp, (bool)WEATHER_PRESSURE_MMHG);
    saveValue(store.weatherwindspeed, WEATHER_WIND_SPEED_UNITS);
    saveValue(&store.weatherfeels, false);
    saveValue(&store.weatherhumidity, false);
    saveValue(&store.weatherpressure, false);
    saveValue(&store.weatherwind, false);
    saveValue(store.weatherlang, WEATHER_LANG_OWM);
    saveValue(store.weatherlat, WEATHER_LAT);
    saveValue(store.weatherlon, WEATHER_LON);
    saveValue(store.weatherapi, WEATHER_API);
    saveValue(&store.weatherelevation, (int16_t)0);
    //saveValue(store.weatherkey, ""); // don't reset API key
    display.putRequest(SHOWWEATHER);
    netserver.requestOnChange(GETWEATHER, clientId);
    return;
  }
  if (strcmp(val, "system") == 0) {
    saveValue(&store.dbcutauto, (bool)DBCUT_AUTO);
    saveValue(&store.dbcutautoalways, (bool)DBCUT_AUTO_OVERWRITE);
    saveValue(&store.dbcutenable, (bool)DBCUT_ENABLE);
    saveValue(&store.wifiscanbest, (bool)WIFI_SCAN_BEST_RSSI);
    saveValue(&store.checkForUpdates, (bool)CHECK_FOR_UPDATES);
    saveValue(&store.autoupdate, false);
    // The OTA retry budget belongs to these two switches; a reset that leaves the check off drops the cache too
    if (store.checkForUpdates) {
      saveValue(&store.newVerAttempts, static_cast<uint8_t>(0));
      saveValue(store.newVerUpdate, "");
    } else {
      clearUpdateCheck();
    }
    saveValue(&store.ehdp, (bool)EHDP);
    saveValue(store.ehdpname, "");
    char tmp[MDNS_LENGTH]; snprintf(tmp, MDNS_LENGTH, "ehradio-%x", (unsigned)getChipId()); saveValue(store.mdnsname, tmp);
    netserver.requestOnChange(GETACTIVE, clientId);   // the Auto Update row follows the reset switch
    netserver.requestOnChange(GETSYSTEM, clientId);
    return;
  }
  if (strcmp(val, "mqtt") == 0) {
    saveValue(&store.mqttenable, MQTT_ENABLE);
    saveValue(store.mqtthost, MQTT_HOST);
    saveValue(&store.mqttport, (uint16_t)MQTT_PORT);
    saveValue(store.mqttuser, MQTT_USER);
    saveValue(store.mqttpass, MQTT_PASS);
    saveValue(store.mqtttopic, MQTT_TOPIC);
    netserver.requestOnChange(GETMQTT, clientId);
    return;
  }
  if (strcmp(val, "battery") == 0) {
    saveValue(&store.battery_adc_ref_mv, (uint16_t)BATTERY_ADC_REF_MV);
    battery.recalcNow();
    netserver.requestOnChange(GETBATTERY, clientId);
    return;
  }
  if (strcmp(val, "1") == 0 || strcmp(val, "") == 0) {
    setDefaults();
    defaultSettings("controls", clientId);
    defaultSettings("locale", clientId);
    defaultSettings("weather", clientId);
    defaultSettings("system", clientId);
    defaultSettings("mqtt", clientId);
    defaultSettings("battery", clientId);
    defaultSettings("screensaver", clientId);
    defaultSettings("screen", clientId); // at the end to make sure screen doesn't break...
    return;
  }
}

void Config::setDefaults() {
  FUNCTIONLOG("setDefaults", "Resetting all settings to user defaults!");
  nvs_flash_erase();
  nvs_flash_init();
  // defaults set by struct, except one
  snprintf(store.mdnsname, MDNS_LENGTH, "ehradio-%x", (unsigned)getChipId());
  // Write the sentinel immediately after erase so the next boot finds a valid cfgset
  // and does not loop back into reset() again
  prefs.begin("ehradio", false);
  prefs.putBytes("cfgset", &store.config_set_magic, sizeof(store.config_set_magic));
  prefs.end();
}

#if IR_PIN!=255
/* ===== IR code storage =====
   One NVS key per remote button in the dedicated "ehradioir" namespace, each holding that button's
   3 codes. The behaviour id and the compile-time default travel in the same row as the field offset
   and NVS key, so the table cannot fall out of sync and row order is irrelevant. */
struct irKeyMapEntry {
  size_t      fieldOffset;
  const char* key;
  size_t      size;
  uint8_t     action;
  uint64_t    def;  // IR_BUTTON_* value for slot 0, written into a reset store only; 0 = no default
};

#define IR_KEY_ENTRY(field, keyname, act, def) { offsetof(irstore_t, field), keyname, sizeof(((irstore_t*)0)->field), act, def }

static const irKeyMapEntry irKeyMap[] = {
  IR_KEY_ENTRY(power,  "power",  IRACT_POWER,  IR_BUTTON_POWER),
  IR_KEY_ENTRY(mute,   "mute",   IRACT_MUTE,   IR_BUTTON_MUTE),
  IR_KEY_ENTRY(up,     "up",     IRACT_UP,     IR_BUTTON_UP),
  IR_KEY_ENTRY(down,   "down",   IRACT_DOWN,   IR_BUTTON_DOWN),
  IR_KEY_ENTRY(prev,   "prev",   IRACT_PREV,   IR_BUTTON_PREV),
  IR_KEY_ENTRY(next,   "next",   IRACT_NEXT,   IR_BUTTON_NEXT),
  IR_KEY_ENTRY(play,   "play",   IRACT_PLAY,   IR_BUTTON_PLAY),
  IR_KEY_ENTRY(mode,   "mode",   IRACT_MODE,   IR_BUTTON_MODE),
  IR_KEY_ENTRY(hash,   "hash",   IRACT_HASH,   IR_BUTTON_HASH),
  IR_KEY_ENTRY(n0,     "n0",     IRACT_DIGIT,  IR_BUTTON_N0),
  IR_KEY_ENTRY(n1,     "n1",     IRACT_DIGIT,  IR_BUTTON_N1),
  IR_KEY_ENTRY(n2,     "n2",     IRACT_DIGIT,  IR_BUTTON_N2),
  IR_KEY_ENTRY(n3,     "n3",     IRACT_DIGIT,  IR_BUTTON_N3),
  IR_KEY_ENTRY(n4,     "n4",     IRACT_DIGIT,  IR_BUTTON_N4),
  IR_KEY_ENTRY(n5,     "n5",     IRACT_DIGIT,  IR_BUTTON_N5),
  IR_KEY_ENTRY(n6,     "n6",     IRACT_DIGIT,  IR_BUTTON_N6),
  IR_KEY_ENTRY(n7,     "n7",     IRACT_DIGIT,  IR_BUTTON_N7),
  IR_KEY_ENTRY(n8,     "n8",     IRACT_DIGIT,  IR_BUTTON_N8),
  IR_KEY_ENTRY(n9,     "n9",     IRACT_DIGIT,  IR_BUTTON_N9),
  {0, nullptr, 0, 0, 0} // Yup, 5 fields - don't delete the last line!
};
static const size_t irKeyMapCount = sizeof(irKeyMap) / sizeof(irKeyMap[0]) - 1;

static const char* const IR_NVS_NAMESPACE = "ehradioir";
static const char* const IR_MAGIC_KEY = "irset";
static const uint16_t IR_MAGIC = 1812;

void Config::loadIR() {
  memset(&irstore, 0, sizeof(irstore));  // getBytes() leaves the destination untouched for missing keys
  prefs.begin(IR_NVS_NAMESPACE, false);
  uint16_t magic = 0;
  size_t read = prefs.getBytes(IR_MAGIC_KEY, &magic, sizeof(magic));
  if (read != sizeof(magic) || magic != IR_MAGIC) {
    FUNCTIONLOG("loadIR", "IR codes not initialized or corrupt, resetting...");
    prefs.clear();
    uint16_t m = IR_MAGIC;
    prefs.putBytes(IR_MAGIC_KEY, &m, sizeof(m));
    // Defaults land here and nowhere else: a store carrying the magic is the user's own set.  They are
    // written through immediately, because the next boot finds the magic valid, reads no key for them
    // and leaves the memset value standing.
    uint8_t seeded = 0;
    for (size_t i = 0; i < irKeyMapCount; ++i) {
      if (irKeyMap[i].def == 0) continue;
      uint8_t* field = (uint8_t*)&irstore + irKeyMap[i].fieldOffset;
      ((uint64_t*)field)[0] = irKeyMap[i].def;
      if (prefs.putBytes(irKeyMap[i].key, field, irKeyMap[i].size) == irKeyMap[i].size) ++seeded;
    }
    if (seeded) FUNCTIONLOG("loadIR", "Seeded %u default IR code(s)", (unsigned)seeded);
  } else {
    for (size_t i = 0; i < irKeyMapCount; ++i) {
      uint8_t* field = (uint8_t*)&irstore + irKeyMap[i].fieldOffset;
      prefs.getBytes(irKeyMap[i].key, field, irKeyMap[i].size);
    }
  }
  prefs.end();
}

void Config::saveIR() {
  prefs.begin(IR_NVS_NAMESPACE, false);
  uint16_t m = IR_MAGIC;
  prefs.putBytes(IR_MAGIC_KEY, &m, sizeof(m));
  for (size_t i = 0; i < irKeyMapCount; ++i) {
    uint8_t* field = (uint8_t*)&irstore + irKeyMap[i].fieldOffset;
    if (prefs.putBytes(irKeyMap[i].key, field, irKeyMap[i].size) != irKeyMap[i].size) {
      FUNCTIONLOG("saveIR", "Failed to write IR key '%s' (NVS full?)", irKeyMap[i].key);
    }
  }
  prefs.end();
}

void Config::saveIR(uint8_t button) {
  if (button >= irKeyMapCount) return;
  prefs.begin(IR_NVS_NAMESPACE, false);
  uint16_t m = IR_MAGIC;
  prefs.putBytes(IR_MAGIC_KEY, &m, sizeof(m));
  uint8_t* field = (uint8_t*)&irstore + irKeyMap[button].fieldOffset;
  if (prefs.putBytes(irKeyMap[button].key, field, irKeyMap[button].size) != irKeyMap[button].size) {
    FUNCTIONLOG("saveIR", "Failed to write IR key '%s' (NVS full?)", irKeyMap[button].key);
  }
  prefs.end();
}

uint64_t* Config::irCodes(uint8_t button) {
  if (button >= irKeyMapCount) return nullptr;
  return (uint64_t*)((uint8_t*)&irstore + irKeyMap[button].fieldOffset);
}

void Config::clearIR(uint8_t button, uint8_t slot) {
  if (button >= irKeyMapCount || slot > 2) return;
  irCodes(button)[slot] = 0;
}

// After learning a code, drop that same code from every other slot so only the newest copy is kept.
uint8_t Config::clearDuplicateIR(uint8_t button, uint8_t slot) {
  if (button >= irKeyMapCount || slot > 2) return 0;
  const uint64_t* keep = irCodes(button);
  if (keep == nullptr) return 0;
  const uint64_t code = keep[slot];
  if (code == 0) return 0;  // never match empty slots - a 0 would wipe everything
  uint8_t cleared = 0;
  for (uint8_t b = 0; b < irKeyMapCount; ++b) {
    uint64_t* codes = irCodes(b);
    if (codes == nullptr) continue;
    for (uint8_t s = 0; s < 3; ++s) {
      if (b == button && s == slot) continue;  // keep the newest copy
      if (codes[s] == code) { codes[s] = 0; ++cleared; }
    }
  }
  return cleared;
}

int Config::irButtonByName(const char* name) {
  if (name == nullptr || name[0] == '\0') return -1;
  for (size_t i = 0; i < irKeyMapCount; ++i) {
    if (strcmp(irKeyMap[i].key, name) == 0) return (int)i;
  }
  return -1;
}

uint8_t Config::irButtonCount() { return (uint8_t)irKeyMapCount; }

const char* Config::irButtonKey(uint8_t button) {
  return (button < irKeyMapCount) ? irKeyMap[button].key : "";
}

uint8_t Config::irAction(uint8_t button) {
  return (button < irKeyMapCount) ? irKeyMap[button].action : 0xFF;  // 0xFF = unknown button
}
#endif // IR_PIN!=255

// The screensaver and sleep countdowns always restart together
void Config::resetScreensaverTimers(uint16_t value) {
  screensaverTicks = value;
  screensaverPlayingTicks = value;
  sleepTicks = value;
}

void Config::processDeferredSaves() {
  for (uint8_t i = 0; i < DEFERRED_SAVE_SLOTS; ++i) {
    if (_deferredSaves[i].entry != nullptr && (int32_t)(millis() - _deferredSaves[i].dueMs) >= 0) {
      const configKeyMap* e = _deferredSaves[i].entry;
      saveRawValue(e, _deferredSaves[i].data, e->size);
      _deferredSaves[i].entry = nullptr;
    }
  }

  if (_lastStationUrlDueMs != 0 && (int32_t)(millis() - _lastStationUrlDueMs) >= 0) {
    _lastStationUrlDueMs = 0;
    saveValue(store.lastStationUrl, store.lastStationUrl);
  }
}

uint8_t Config::setVolume(uint8_t val) {
  store.volume = val;
  display.putRequest(DRAWVOL);
  netserver.requestOnChange(VOLUME, 0);
  return store.volume;
}

void Config::setTone(int8_t bass, int8_t middle, int8_t treble) {
  saveValueButWait(&store.bass, bass, 5000);
  saveValueButWait(&store.middle, middle, 5000);
  saveValueButWait(&store.treble, treble, 5000);
  player.setTone(store.bass, store.middle, store.treble);
  netserver.requestOnChange(EQUALIZER, 0);
}

uint8_t Config::setLastStation(uint16_t val) {
  lastStation(val);
  return store.lastStation;
}

uint8_t Config::setCountStation(uint16_t val) {
  saveValue(&store.countStation, val);
  return store.countStation;
}

uint8_t Config::setLastSSID(uint8_t val) {
  saveValue(&store.lastSSID, val);
  return store.lastSSID;
}

void Config::setTitle(const char* title) {
  vuThreshold = 0;
  // Keep native UTF-8 title (single source of truth for WebUI/CLI)
  memset(config.station.title, 0, STATION_FIELD_LENGTH);
  strlcpy(config.station.title, title, STATION_FIELD_LENGTH);
  u8fix(config.station.title);
  utility.stripWhitespace(config.station.title);
  netserver.requestOnChange(TITLE, 0);
  display.putRequest(NEWTITLE);
}

void Config::setStation(const char* station) {
  memset(config.station.name, 0, STATION_FIELD_LENGTH);
  strlcpy(config.station.name, station, STATION_FIELD_LENGTH);
  u8fix(config.station.name);
  utility.stripWhitespace(config.station.name);
}

// Slots are 1-based everywhere (button number, WebUI field, command): the eight names are mapped once, here.
char* Config::gotoField(uint8_t slot) {
  switch (slot) {
    case 1: return store.goto1;
    case 2: return store.goto2;
    case 3: return store.goto3;
    case 4: return store.goto4;
    case 5: return store.goto5;
    case 6: return store.goto6;
    case 7: return store.goto7;
    case 8: return store.goto8;
    default: return nullptr;
  }
}

const char* Config::gotoUrl(uint8_t slot) {
  const char* url = gotoField(slot);
  return (url == nullptr || url[0] == '\0') ? nullptr : url;
}

// An empty value clears the slot; anything else has to be a stream URL the player can open.
bool Config::setGotoUrl(uint8_t slot, const char* url) {
  if (url == nullptr) url = "";
  char* field = gotoField(slot);
  if (field == nullptr) return false;
  if (url[0] != '\0' && (strlen(url) >= STATION_FIELD_LENGTH || !utility.isHttpUrl(url))) return false;
  saveValue(field, url);
  return true;
}

void Config::setBrightness(bool dosave) {
  #if BRIGHTNESS_PIN!=255
    if (!store.dspon && dosave) {
      display.wakeup();
    }
    analogWrite(BRIGHTNESS_PIN, map(store.brightness, 0, 100, 0, 255));
    if (!store.dspon) store.dspon = true;
    if (dosave) {
      saveValueButWait(&store.brightness, store.brightness, 4000);
    }
  #endif
}

void Config::setDspOn(bool dspon, bool updateState) {
  if (updateState) {
    // Runtime state only: intentionally NOT persisted, so a standby/blank 'false' is never restored on boot.
    store.dspon = dspon;
  }
  if (!dspon) {
    #if BRIGHTNESS_PIN!=255
      analogWrite(BRIGHTNESS_PIN, 0);
    #endif
    display.deepsleep();
  } else {
    display.wakeup();
    #if BRIGHTNESS_PIN!=255
      analogWrite(BRIGHTNESS_PIN, map(store.brightness, 0, 100, 0, 255));
    #endif
  }
}

/* Work done per millisecond, measured rather than reported.  Volatile accumulators so the compiler cannot delete the
   loop; the integer case is pure ALU and the float case exercises the FPU.  The source is identical on both
   platforms, so the two figures compare directly even when both claim 240 MHz and 32-byte cache lines. */
#define PERF_PROBE_MS 20
static uint32_t perfKiloOps(uint32_t budgetMs, bool floating) {
  volatile uint32_t iacc = 1;
  volatile float    facc = 1.0f;
  uint32_t start  = millis();
  uint32_t rounds = 0;
  while ((uint32_t)(millis() - start) < budgetMs) {
    if (floating) { for (uint32_t i = 0; i < 1000; i++) facc = facc * 1.0000001f + 0.0000001f; }
    else          { for (uint32_t i = 0; i < 1000; i++) iacc = (iacc * 3u + 7u) ^ (iacc >> 5); }
    rounds++;
  }
  return (rounds * 1000U) / budgetMs / 1000U;   // kilo-ops per ms
}

void Config::bootInfo() {
  SERIALLOGLF();
  SERIALLOGLF();
  BOOTLOG("************************************************");
  BOOTLOG("*               ehRadio %s             *", RADIOVERSION);
  BOOTLOG("************************************************");
  BOOTLOG("Arduino API:\t%d.%d.%d", ARDUINO / 10000, (ARDUINO / 100) % 100, ARDUINO % 100);
  BOOTLOG("Arduino Core:\t%d.%d.%d", ESP_ARDUINO_VERSION_MAJOR, ESP_ARDUINO_VERSION_MINOR, ESP_ARDUINO_VERSION_PATCH);
  BOOTLOG("GCC Toolchain:\t%s", __VERSION__);
  const uint64_t mac = ESP.getEfuseMac();
  BOOTLOG("%s:\trev: %d, Cores: %d, PSRAM: %uMB, ID: %u", ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores(),
          (unsigned)((ESP.getPsramSize() + 524288) / 1048576),
          (unsigned)((((mac >> 40) & 0xFF) << 16) | (((mac >> 32) & 0xFF) << 8) | ((mac >> 24) & 0xFF)));
  { const esp_reset_reason_t rr = esp_reset_reason();
    BOOTLOG("Reset Reason:\t%d (%s)", (int)rr,
            rr == ESP_RST_POWERON    ? "power-on" :
            rr == ESP_RST_EXT        ? "external pin" :
            rr == ESP_RST_SW         ? "software restart" :
            rr == ESP_RST_PANIC      ? "panic/exception" :
            rr == ESP_RST_INT_WDT    ? "interrupt watchdog" :
            rr == ESP_RST_TASK_WDT   ? "task watchdog" :
            rr == ESP_RST_WDT        ? "other watchdog" :
            rr == ESP_RST_DEEPSLEEP  ? "deep sleep wake" :
            rr == ESP_RST_BROWNOUT   ? "brownout" :
            rr == ESP_RST_SDIO       ? "SDIO" :
                                       "unknown");
  }
  #if defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_CDC_ON_BOOT
    BOOTLOG("Serial:\t\tUSB CDC (ARDUINO_USB_CDC_ON_BOOT=%d), TX timeout %u ms", ARDUINO_USB_CDC_ON_BOOT, BOOTLOG_TX_TIMEOUT_MS);
  #else
    BOOTLOG("Serial:\t\tUART0 at 115200 (ARDUINO_USB_CDC_ON_BOOT is not defined)");
  #endif
  /* Platform probe.  Both clocks are only *reported*: ESP.getCpuFreqMHz() is what Arduino was told and
     getCpuFrequencyMhz() is what the HAL holds, and both can be right while the silicon does less work per second.
     The two probe figures are measured, so they are the evidence; 7.1.3 and 8.0.0 built from this same source make
     the pair directly comparable.  A soft-float build shows up as an enormous int-to-float gap; a clock, flash-fetch
     or cache problem scales both together. */
  BOOTLOG("Clock:\t\tCPU %u MHz, HAL %u MHz, XTAL %u MHz, APB %u MHz",
          (unsigned)ESP.getCpuFreqMHz(), (unsigned)getCpuFrequencyMhz(),
          (unsigned)getXtalFrequencyMhz(), (unsigned)getApbFrequency() / 1000000U);
  BOOTLOG("Perf probe:\tint %u, float %u kilo-ops per ms (%u ms each)",
          (unsigned)perfKiloOps(PERF_PROBE_MS, false), (unsigned)perfKiloOps(PERF_PROBE_MS, true),
          (unsigned)PERF_PROBE_MS);
  BOOTLOG("Process: Core:\tMain: 1, Audio: %d, Display: %d, Network: %d, AsyncTCP: %d", AUDIO_CORE, DSP_TASK_CORE_ID, NETWORK_CORE, CONFIG_ASYNC_TCP_RUNNING_CORE);
  BOOTLOG("Stack Sizes:\tLoop: %dKB, Display: %dKB, Netserver: %dKB, Network: %dKB", LOOP_TASK_STACK_SIZE, DSP_TASK_STACK_SIZE, NETSERVER_TASK_STACK_SIZE, NETWORK_TASK_STACK_SIZE);
  BOOTLOG("Task Priority:\tDisplay: %d, Playback: %d, Netserver: %d, Network: %d, AsyncTCP: %d, Low: %d", DSP_TASK_PRIORITY, PLAYBACK_TASK_PRIORITY, NETSERVER_TASK_PRIORITY, NET_TASK_PRIORITY, CONFIG_ASYNC_TCP_PRIORITY, LOW_TASK_PRIORITY);
  #ifdef SPIA_SCK
    if (SPIA_SCK!=255) BOOTLOG("SPIA:\t\tSCK: %d, MISO: %d, MOSI: %d", SPIA_SCK, SPIA_MISO, SPIA_MOSI);
  #endif
  #ifdef SPIB_SCK
    if (SPIB_SCK!=255) BOOTLOG("SPIB:\t\tSCK: %d, MISO: %d, MOSI: %d", SPIB_SCK, SPIB_MISO, SPIB_MOSI);
  #endif
  BOOTLOG("Display %d:\t%s (width: %d, height: %d)", DSP_MODEL, DISPLAY_MODEL_NAME, DSP_WIDTH, DSP_HEIGHT);
  #if I2C_SDA!=255
    BOOTLOG("\t\tI2C SDA: %d, SCL: %d, RST: %d", I2C_SDA, I2C_SCL, I2C_RST);
  #endif
  #if TFT_DC!=255
    BOOTLOG("\t\tTFT SPIA, CS: %d, RST: %d, DC: %d", TFT_CS, TFT_RST, TFT_DC);
  #endif
  #if DSP_MODEL!=DSP_DUMMY
    BOOTLOG("\t\tInvert Quirk: %s, Brightness Pin: %d, Dimming Enabled: %s", DSP_INVERT_QUIRK?"true":"false", BRIGHTNESS_PIN, DIMMING_ENABLED?"true":"false");
  #endif
  #ifdef AUTOBACKLIGHT
    if (LIGHT_SENSOR!=255) BOOTLOG("Autobacklight Enabled: Light Sensor Pin: %d Max: %d Min: %d", LIGHT_SENSOR, AUTOBACKLIGHT_MAX, AUTOBACKLIGHT_MIN);
  #endif
  #if VS1053_CS!=255
    BOOTLOG("Audio (VS1053):\tSPI%c, CS: %d, DCS: %d, DREQ: %d, RST: %d, Patch: %s", VS1053_SPI_BUS, VS1053_CS, VS1053_DCS, VS1053_DREQ, VS1053_RST, VS_PATCH_ENABLE?"enabled":"disabled");
  #endif
  #if I2S_DOUT!=255
    BOOTLOG("Audio (I2S):\tDOUT: %d, BCLK: %d, LRC: %d, DIN: %d, MCLK: %d", I2S_DOUT, I2S_BCLK, I2S_LRC, I2S_DIN, I2S_MCLK);
  #endif
  #ifdef USE_ES8311
    BOOTLOGX("Audio (ES8311)\tMAX_I2S: %d", ES8311_MAX_I2S);
    #ifdef ES8311_I2C_SCL
      SERIALLOG(" I2C SCL: %d SDA: %d", ES8311_I2C_SCL, ES8311_I2C_SDA);
    #else
      SERIALLOGLF();
    #endif
  #endif
  BOOTLOGX("\t\tVolume Scale: %d, Force Mono: %s", VOLUME_SCALE, PLAYER_FORCE_MONO?"true":"false");
  #if MUTE_PIN!=255
    SERIALLOG(", Mute Pin: %d, Mute Val: %d, Mute Lock: %s", MUTE_PIN, MUTE_VAL, MUTE_LOCK?"true":"false");
  #else
    SERIALLOGLF();
  #endif
  #if BTN_DOWN!=255
    BOOTLOG("Button Down:\tPin: %d, Pullup: %s%s", BTN_DOWN, BTN_DOWN_PULLUP?"true":"false", _WBTN_DOWN ? " [Wake]" : "");
  #endif
  #if BTN_PLAY!=255
    BOOTLOG("Button Play:\tPin: %d, Pullup: %s%s", BTN_PLAY, BTN_PLAY_PULLUP?"true":"false", _WBTN_PLAY ? " [Wake]" : "");
  #endif
  #if BTN_UP!=255
    BOOTLOG("Button Up:\tPin: %d, Pullup: %s%s", BTN_UP, BTN_UP_PULLUP?"true":"false", _WBTN_UP ? " [Wake]" : "");
  #endif
  #if BTN_PREV!=255
    BOOTLOG("Button Prev:\tPin: %d, Pullup: %s%s", BTN_PREV, BTN_PREV_PULLUP?"true":"false", _WBTN_PREV ? " [Wake]" : "");
  #endif
  #if BTN_NEXT!=255
    BOOTLOG("Button Next:\tPin: %d, Pullup: %s%s", BTN_NEXT, BTN_NEXT_PULLUP?"true":"false", _WBTN_NEXT ? " [Wake]" : "");
  #endif
  #if BTN_MODE!=255
    BOOTLOG("Button Mode:\tPin: %d, Pullup: %s%s", BTN_MODE, BTN_MODE_PULLUP?"true":"false", _WBTN_MODE ? " [Wake]" : "");
  #endif
  #if BTN_GOTO1!=255
    BOOTLOG("Button Go-To 1:\tPin: %d, Pullup: %s%s", BTN_GOTO1, BTN_GOTO1_PULLUP?"true":"false", _WBTN_GOTO1 ? " [Wake]" : "");
  #endif
  #if BTN_GOTO2!=255
    BOOTLOG("Button Go-To 2:\tPin: %d, Pullup: %s%s", BTN_GOTO2, BTN_GOTO2_PULLUP?"true":"false", _WBTN_GOTO2 ? " [Wake]" : "");
  #endif
  #if BTN_GOTO3!=255
    BOOTLOG("Button Go-To 3:\tPin: %d, Pullup: %s%s", BTN_GOTO3, BTN_GOTO3_PULLUP?"true":"false", _WBTN_GOTO3 ? " [Wake]" : "");
  #endif
  #if BTN_GOTO4!=255
    BOOTLOG("Button Go-To 4:\tPin: %d, Pullup: %s%s", BTN_GOTO4, BTN_GOTO4_PULLUP?"true":"false", _WBTN_GOTO4 ? " [Wake]" : "");
  #endif
  #if BTN_GOTO5!=255
    BOOTLOG("Button Go-To 5:\tPin: %d, Pullup: %s%s", BTN_GOTO5, BTN_GOTO5_PULLUP?"true":"false", _WBTN_GOTO5 ? " [Wake]" : "");
  #endif
  #if BTN_GOTO6!=255
    BOOTLOG("Button Go-To 6:\tPin: %d, Pullup: %s%s", BTN_GOTO6, BTN_GOTO6_PULLUP?"true":"false", _WBTN_GOTO6 ? " [Wake]" : "");
  #endif
  #if BTN_GOTO7!=255
    BOOTLOG("Button Go-To 7:\tPin: %d, Pullup: %s%s", BTN_GOTO7, BTN_GOTO7_PULLUP?"true":"false", _WBTN_GOTO7 ? " [Wake]" : "");
  #endif
  #if BTN_GOTO8!=255
    BOOTLOG("Button Go-To 8:\tPin: %d, Pullup: %s%s", BTN_GOTO8, BTN_GOTO8_PULLUP?"true":"false", _WBTN_GOTO8 ? " [Wake]" : "");
  #endif
  #if ENC_DT!=255
    BOOTLOG("Encoder 1:\tDT: %d%s, CLK: %d%s, Pullup: %s, STEPS: %d; SW: %d%s, Pullup: %s",
      ENC_DT, _WENC_DT ? " [Wake]" : "",
      ENC_CLK, _WENC_CLK ? " [Wake]" : "",
      ENC_PULLUP?"true":"false",
      ENC_STEPS,
      ENC_SW, _WENC_SW ? " [Wake]" : "",
      ENC_SW_PULLUP?"true":"false");
  #endif
  #if ENC2_DT!=255
    BOOTLOG("Encoder 2:\tDT: %d%s, CLK: %d%s, Pullup: %s, STEPS: %d; SW: %d%s, Pullup: %s",
      ENC2_DT, _WENC2_DT ? " [Wake]" : "",
      ENC2_CLK, _WENC2_CLK ? " [Wake]" : "",
      ENC2_PULLUP?"true":"false",
      ENC2_STEPS,
      ENC2_SW, _WENC2_SW ? " [Wake]" : "",
      ENC2_SW_PULLUP?"true":"false");
  #endif
  #if TS_INT!=255
    BOOTLOG("Touch INT:\tPin: %d%s", TS_INT, _WTS_INT ? " [Wake]" : "");
  #endif
  #ifndef DEEP_SLEEP_DISABLE
    BOOTLOG("Wake GPIOs:\t%llu (mask)", WAKE_GPIO_MASK);
  #else
    BOOTLOG("Wake GPIOs:\tnone (deep sleep disabled)");
  #endif
  #if IR_PIN!=255
    BOOTLOG("IR:\t\tPin: %d", IR_PIN);
  #endif
  #if SD_CS!=255
    #if defined(SD_USE_MMC)
      #if SDMMC_D1==255 || SDMMC_D2==255 || SDMMC_D3==255
        BOOTLOG("SD:\t\tSDMMC 1-bit CLK: %d CMD: %d D0: %d", SDMMC_CLK, SDMMC_CMD, SDMMC_D0);
      #else
        BOOTLOG("SD:\t\tSDMMC 4-bit CLK: %d CMD: %d D0: %d D1: %d D2: %d D3: %d", SDMMC_CLK, SDMMC_CMD, SDMMC_D0, SDMMC_D1, SDMMC_D2, SDMMC_D3);
      #endif
    #else
      BOOTLOG("SD:\t\tSPI%c Pin: %d", SD_SPI, SD_CS);
    #endif
    #if SD_CARD_DETECT_PIN!=255
      BOOTLOG("SD Detect:\tPin: %d Autoplay: %s", SD_CARD_DETECT_PIN, SD_AUTOPLAY?"true":"false");
    #endif
  #endif
  #if (TS_MODEL!=TS_MODEL_UNDEFINED)
    #if (TS_CS!=255)
      BOOTLOG("Touchscreen:\t Model: %d, SPI%c CS: %d", TS_MODEL, TS_SPI, TS_CS);
    #else
      BOOTLOG("Touchscreen:\t Model: %d, SDA: %d, SCL: : %d, INT: %d, RST: %d", TS_MODEL, TS_SDA, TS_SCL, TS_INT, TS_RST);
    #endif
  #endif
  #if (RTC_MODULE!=RTC_MODULE_UNDEFINED)
    BOOTLOG("RTC:\t\tSDA: %d, SCL: %d", RTC_SDA, RTC_SCL);
  #endif
  #ifdef FIRMWARE
    BOOTLOG("Firmware:\t%s", FIRMWARE);
  #endif
  #ifdef FILESURL
    BOOTLOG("Files URL:\t%s", FILESURL);
  #endif
  #ifdef CHECKUPDATEURL
    BOOTLOG("Check URL:\t%s", CHECKUPDATEURL);
    BOOTLOG("Check for Updates:\t%s", store.checkForUpdates?"true":"false");
  #endif
  #ifdef UPDATEURL
    BOOTLOG("Update URL:\t%s", UPDATEURL);
    BOOTLOG("Auto Update:\t%s", store.autoupdate?"true":"false");
  #endif
  BOOTLOGX("AP SSID:\t%s", AP_SSID);
  #ifdef AP_PASSWORD
    SERIALLOG(", Password: %s", AP_PASSWORD);
  #else
    SERIALLOG(" (no password)");
  #endif
  #if defined(WARNINGS_LOG)
    BOOTLOG("WARNINGS_LOG enabled");
  #endif
  #if defined(CORE_MONITOR)
    BOOTLOG("CORE_MONITOR\tenabled");
  #endif
  #if defined(BOOTLOG_TIME)
    BOOTLOG("BOOTLOG_TIME\tenabled");
  #endif
  #if defined(CONFIG_KEY_DEBUG)
    BOOTLOG("CONFIG_KEY_DEBUG\tenabled");
  #endif
  #if (ESPFILEUPDATER_VERBOSE)
    BOOTLOG("ESPFILEUPDATER_VERBOSE\tenabled");
  #endif
  BOOTLOG("Display Locale:\t%s", store.locale_display);
  BOOTLOG("WebUI Locale:\t%s", store.locale_webui);
  BOOTLOG("Smartstart:\t%s", store.smartstart?"true":"false");
  BOOTLOG("Wifi Scan Best:\t%s", store.wifiscanbest?"true":"false");
  BOOTLOG("dBcut:\t\tAuto: %s, Always: %s, Enabled: %s", store.dbcutauto?"true":"false",
          store.dbcutautoalways?"true":"false", store.dbcutenable?"true":"false");
  BOOTLOG("ehDP Enabled:\t%s", store.ehdp?"true":"false");
  BOOTLOG("mDNS Name:\t%s", store.mdnsname);
  BOOTLOG("MQTT Enabled:\t%s", store.mqttenable?"true":"false");
  // Headroom in KB, because that is the question being asked: 32 bytes is what NVS allocates per entry.
  nvs_stats_t nvsSt;
  if (nvs_get_stats(nullptr, &nvsSt) == ESP_OK) {
    const uint16_t kb10free  = (uint16_t)((uint32_t)nvsSt.free_entries  * 5u / 16u);
    const uint16_t kb10total = (uint16_t)((uint32_t)nvsSt.total_entries * 5u / 16u);
    BOOTLOG("NVS free:\t%u.%u KB of %u.%u KB (%u of %u entries)",
            kb10free / 10, kb10free % 10, kb10total / 10, kb10total % 10,
            (unsigned)nvsSt.free_entries, (unsigned)nvsSt.total_entries);
  }
  BOOTLOG("------------------------------------------------");
}

// Preferences Look-up Table (store_variable, "key_max_15_char")
// Macro expands to 3 fields (offset_of_config_t_store_variable, "key_max_15_char", size_of_store_variable)
const configKeyMap Config::keyMap[] = {
  // Internal / player state
  CONFIG_KEY_ENTRY(config_set_magic, "cfgset"),
  CONFIG_KEY_ENTRY(lastStationUrl, "lasturl"),
  CONFIG_KEY_ENTRY(countStation, "countsta"),
  CONFIG_KEY_ENTRY(lastSSID, "lastssid"),
  CONFIG_KEY_ENTRY(lastSdStation, "lastsdsta"),
  CONFIG_KEY_ENTRY(play_mode, "playmode"),
  CONFIG_KEY_ENTRY(volume, "vol"),
  CONFIG_KEY_ENTRY(balance, "bal"),
  CONFIG_KEY_ENTRY(treble, "treb"),
  CONFIG_KEY_ENTRY(middle, "mid"),
  CONFIG_KEY_ENTRY(bass, "bass"),
  CONFIG_KEY_ENTRY(sdshuffle, "sdshuffle"),
  // Controls
  CONFIG_KEY_ENTRY(smartstart, "smartstart"),
  CONFIG_KEY_ENTRY(oneclickswitch, "oneclicksw"),
  CONFIG_KEY_ENTRY(fliptouch, "fliptouch"),
  CONFIG_KEY_ENTRY(dbgtouch, "dbgtouch"),
  CONFIG_KEY_ENTRY(encacc, "encaccel"),
  CONFIG_KEY_ENTRY(irtlp, "irtlp"),
  // Go-tos
  CONFIG_KEY_ENTRY(goto1, "goto1"),
  CONFIG_KEY_ENTRY(goto2, "goto2"),
  CONFIG_KEY_ENTRY(goto3, "goto3"),
  CONFIG_KEY_ENTRY(goto4, "goto4"),
  CONFIG_KEY_ENTRY(goto5, "goto5"),
  CONFIG_KEY_ENTRY(goto6, "goto6"),
  CONFIG_KEY_ENTRY(goto7, "goto7"),
  CONFIG_KEY_ENTRY(goto8, "goto8"),
  // Screen
  CONFIG_KEY_ENTRY(flipscreen, "flipscr"),
  CONFIG_KEY_ENTRY(invertdisplay, "invdisp"),
  CONFIG_KEY_ENTRY(inverttitle, "inverttitle"),
  CONFIG_KEY_ENTRY(layoutId, "layoutid"),
  CONFIG_KEY_ENTRY(themeId, "themeid"),
  CONFIG_KEY_ENTRY(numplaylist, "numplaylist"),
  CONFIG_KEY_ENTRY(clock12, "clock12"),
  CONFIG_KEY_ENTRY(volumepage, "volpage"),
  CONFIG_KEY_ENTRY(bufferbar, "audioinfo"),
  CONFIG_KEY_ENTRY(vumeter, "vumeter"),
  CONFIG_KEY_ENTRY(vupeak, "vupeak"),
  CONFIG_KEY_ENTRY(vustyle, "vustyle"),
  CONFIG_KEY_ENTRY(systemFontId, "sysfont"),
  CONFIG_KEY_ENTRY(clockFontId, "clockfont"),
  CONFIG_KEY_ENTRY(clockglow, "clockglow"),
  CONFIG_KEY_ENTRY(digitsglow, "digitsglow"),
  CONFIG_KEY_ENTRY(playlistPages, "plpaged"),
  CONFIG_KEY_ENTRY(pretextALLCAPS, "allcaps"),
  CONFIG_KEY_ENTRY(brightness, "bright"),
  CONFIG_KEY_ENTRY(dimmingEnabled, "dimmingen"),
  CONFIG_KEY_ENTRY(dimmingTimeout, "dimmingto"),
  CONFIG_KEY_ENTRY(dimmingBrightness, "dimmingbr"),
  // Screensaver
  CONFIG_KEY_ENTRY(screensaverEnabled, "scrnsvren"),
  CONFIG_KEY_ENTRY(screensaverBlank, "scrnsvrbl"),
  CONFIG_KEY_ENTRY(screensaverTimeout, "scrnsvrto"),
  CONFIG_KEY_ENTRY(screensaverPlayingEnabled, "scrnsvrplen"),
  CONFIG_KEY_ENTRY(screensaverPlayingBlank, "scrnsvrplbl"),
  CONFIG_KEY_ENTRY(screensaverPlayingTimeout, "scrnsvrplto"),
  CONFIG_KEY_ENTRY(screensaverFullDateTime, "scrnsvrfull"),
  CONFIG_KEY_ENTRY(screensaverText, "scrnsvrtext"),
  CONFIG_KEY_ENTRY(screensaverClockSmaller, "sssmaller"),
  CONFIG_KEY_ENTRY(screensaverVU, "scrnsvrvu"),
  CONFIG_KEY_ENTRY(screensaverVUStyle, "scrnsvrvustyle"),
  CONFIG_KEY_ENTRY(screensaverVUpeak, "scrnsvrvupeak"),
  CONFIG_KEY_ENTRY(sleeptimer, "sleeptimer"),
  CONFIG_KEY_ENTRY(sleepSsTimeout, "sleepsstimeout"),
  // Locale
  CONFIG_KEY_ENTRY(locale_webui, "localewebui"),
  CONFIG_KEY_ENTRY(locale_display, "localedsp"),
  CONFIG_KEY_ENTRY(tz_name, "tzname"),
  CONFIG_KEY_ENTRY(tzposix, "tzposix"),
  CONFIG_KEY_ENTRY(sntp1, "sntp1"),
  CONFIG_KEY_ENTRY(sntp2, "sntp2"),
  CONFIG_KEY_ENTRY(timesyncinterval, "timesync"),
  // Weather
  CONFIG_KEY_ENTRY(showweather, "showweather"),
  CONFIG_KEY_ENTRY(weathersyncinterval, "weathersync"),
  CONFIG_KEY_ENTRY(weatherapi, "weatherapi"),
  CONFIG_KEY_ENTRY(weatherlang, "weatherlang"),
  CONFIG_KEY_ENTRY(weatherlat, "weatherlat"),
  CONFIG_KEY_ENTRY(weatherlon, "weatherlon"),
  CONFIG_KEY_ENTRY(weatherkey, "weatherkey"),
  CONFIG_KEY_ENTRY(weatherelevation, "weatherelev"),
  CONFIG_KEY_ENTRY(weathertempimp, "weathertempi"),
  CONFIG_KEY_ENTRY(weatherpressimp, "weatherpressi"),
  CONFIG_KEY_ENTRY(weatherwindspeed, "weatherwindsp"),
  CONFIG_KEY_ENTRY(weatherfeels, "weatherfeels"),
  CONFIG_KEY_ENTRY(weatherhumidity, "weatherhumid"),
  CONFIG_KEY_ENTRY(weatherpressure, "weatherpress"),
  CONFIG_KEY_ENTRY(weatherwind, "weatherwind"),
  // System
  CONFIG_KEY_ENTRY(dbcutauto, "dbcutauto"),
  CONFIG_KEY_ENTRY(dbcutautoalways, "dbcutautoalways"),
  CONFIG_KEY_ENTRY(dbcutenable, "dbcutenable"),
  CONFIG_KEY_ENTRY(ehdp, "ehdp"),
  CONFIG_KEY_ENTRY(ehdpname, "ehdpname"),
  CONFIG_KEY_ENTRY(mdnsname, "mdnsname"),
  CONFIG_KEY_ENTRY(wifiscanbest, "wifiscan"),
  CONFIG_KEY_ENTRY(checkForUpdates, "chkupdates"),
  CONFIG_KEY_ENTRY(autoupdate, "autoupdate"),
  CONFIG_KEY_ENTRY(newVerAttempts, "newverattempt"),
  CONFIG_KEY_ENTRY(newVerUpdate, "newverupdate"),
  // MQTT
  CONFIG_KEY_ENTRY(mqttenable, "mqttenable"),
  CONFIG_KEY_ENTRY(mqtthost, "mqtthost"),
  CONFIG_KEY_ENTRY(mqttport, "mqttport"),
  CONFIG_KEY_ENTRY(mqttuser, "mqttuser"),
  CONFIG_KEY_ENTRY(mqttpass, "mqttpass"),
  CONFIG_KEY_ENTRY(mqtttopic, "mqtttopic"),
  // Battery
  CONFIG_KEY_ENTRY(battery_adc_ref_mv, "battref"),
  CONFIG_KEY_ENTRY(bootStableMarker, "bootstablemark"),
  CONFIG_KEY_ENTRY(SDoffline, "sdoffline"),
  {0, nullptr, 0} // Yup, 3 fields - don't delete the last line!
};

void Config::deleteOldKeys() {
  // List any old/legacy keys to remove here (they will be deleted from prefs if found)
  prefs.remove("lastbootgood"); // previous name made logs confusing (now bootstablemark)
  prefs.remove("smartstartx"); // why the x...?
  prefs.remove("skipplupdn"); // replaced by oneclickswitch
  prefs.remove("showwthr"); // replaced by showweather
  prefs.remove("ircodes"); // replaced by the named per-button keys in the "ehradioir" namespace
  prefs.remove("softapdelay"); // SoftAP reboot delay removed: options.h SOFTAP_REBOOT_DELAY is the only control now
  prefs.remove("dspon"); // should never have been / it's a runtime-only state
  // none yet
}

