#ifndef config_h
#define config_h
#pragma once
#include <Arduino.h>
#include <Ticker.h>
#include <SPI.h>
#if defined(SPI_BUS_SECONDARY)
  extern SPIClass SPIB;
#endif
#include <LittleFS.h>
#include <Preferences.h>
#include "options.h"
#include "logging.h"
#include "../locale/dsplocale.h"
#include "../displays/widgets/widgetsconfig.h"

extern uint32_t vuPsramBytes;

#define PLAYLIST_FILE        "playlist.csv"
#define SSIDS_FILE           "wifi.csv"
#define VERSION_FILE         "ehradio.ver"
#define TMP_FILE             "tmpfile.txt"
#define INDEX_FILE           "index.dat"
#define PLAYLIST_SD_FILE     "playlistsd.csv"
#define INDEX_SD_FILE        "indexsd.dat"
#define NEWVER_FILE          "new_ver.txt"

#define FS_DATA_DIR          "/data"
#define PLAYLIST_PATH        FS_DATA_DIR "/" PLAYLIST_FILE
#define SSIDS_PATH           FS_DATA_DIR "/" SSIDS_FILE
#define VERSION_PATH         FS_DATA_DIR "/" VERSION_FILE
#define TMP_PATH             FS_DATA_DIR "/" TMP_FILE
#define INDEX_PATH           FS_DATA_DIR "/" INDEX_FILE
#define NEWVER_PATH          FS_DATA_DIR "/" NEWVER_FILE
#define NEWVER_META_PATH     NEWVER_PATH "!"

#define SD_DATA_DIR          "/ehradio.data"
#define PLAYLIST_SD_PATH     SD_DATA_DIR "/" PLAYLIST_SD_FILE
#define INDEX_SD_PATH        SD_DATA_DIR "/" INDEX_SD_FILE
#define PLAYLIST_SD_TMP_PATH SD_DATA_DIR "/" PLAYLIST_SD_FILE ".tmp"
#define INDEX_SD_TMP_PATH    SD_DATA_DIR "/" INDEX_SD_FILE ".tmp"

// --- LittleFS partition / mount configuration --------------------------------
// FS_PARTITION_LABEL must match the Name column of the filesystem partition in
// builds/partitions/*.csv, where its SubType is "littlefs" (0x83); LittleFS mounts by
// label, so the subtype only matters to Update.begin(U_SPIFFS), which cannot find it.
#define FS_PARTITION_LABEL   "littlefs"
#define FS_MOUNT_POINT       "/littlefs"
#define FS_MAX_OPEN_FILES    10

#define REAL_PLAYL   config.getMode()==PM_WEB?PLAYLIST_PATH:PLAYLIST_SD_PATH
#define REAL_INDEX   config.getMode()==PM_WEB?INDEX_PATH:INDEX_SD_PATH

#define MAX_PLAYLIST_ENTRIES 65535 // unint_16 maximum

// The third playlist column is a per-station CUT in dB, written as a TAGGED token: "dB0".."dB24" mean
// measured (0 = no cut needed), a bare "0" means not measured, and any other bare number is foreign and
// gets cleared.  The "dB" prefix keeps atoi() at 0, so a yoRadio build ignores our values completely -
// a suffix like "12dB" would read as their ovol 12.  It never adds gain, so both audio paths honour it
// and normalization can never clip.
#define DBCUT_AUTO_MAX 24
// Auto dBcut has two stages.  ESTIMATE is three short windows, each measured on its own, because a station that opens
// with a preroll advert would otherwise poison its own number; a row that already carries a cut is measured through it
// and HELD.  CALCULATE is two long windows that never reset, each moving half the remaining gap and writing only when
// that changes the file - two writes at most, none for a row that is already right.
#define DBCUT_AUTO_REF -18 // the dBFS-RMS aimed for
#define DBCUT_AUTO_START_DB 12 // where the fade-in starts; needing more than this is rare
#define DBCUT_AUTO_STEP_DB 0.1f // one step of the glide, every 200 ms (0.5 dB/s), so nothing ever steps
#define DBCUT_AUTO_RAMP_MS 3000 // linear from START_DB to (live estimate + 3), so it lands 3 dB quiet
#define DBCUT_AUTO_ESTIMATE_MS 10000 // each estimate window; the accumulator restarts at every window start
#define DBCUT_AUTO_ESTIMATE_WINDOWS 3 // 3 x 10 s = the first 30 s; nothing is written from here
#define DBCUT_AUTO_CALCULATE1_MS 300000 // first calculation: written at 30 s + 5 min
#define DBCUT_AUTO_CALCULATE2_MS 600000 // second calculation: written 10 min later, keeping the first's data
#define DBCUT_AUTO_ADJUST_MS 10000 // inside a calculation window, walk the cut toward the lean this often
#define DBCUT_LEVEL_LOG 0 // 1 = one level line every 10 s while learning, for the I2S/VS1053 comparison

#define WEATHERKEY_LENGTH 64
#define MDNS_LENGTH 32
#define EHDPNAME_LENGTH 32

static constexpr size_t STATION_FIELD_LENGTH = 170; // Max length for station name, URL and title fields
static constexpr uint8_t GOTO_COUNT = 8; // go-to buttons and their stored URL slots
static constexpr size_t WEATHER_STRING_L = 512; // Weather string buffer
static constexpr uint32_t NVS_SLOW_WRITE_MS = 50; // ms a single NVS commit may take before FUNCTIONLOG names the key

#define ESPFILEUPDATER_USERAGENT "ehRadio/" RADIOVERSION "(" GITHUBURL ")"  // used as a user-agent string for downloading with ESPFileUpdater
// The stream identity.  Sent on the FIRST attempt by both audio libraries - the VS1053 fork used to send no
// User-Agent header at all, and a missing one is a common cause of a bare 403 from a CDN front end.
// The alternative is used once, and only for a 403: some fronts admit browser-like agents and nothing else.  It is
// not sent first because it is not who we are, and an operator counting devices should see ehradio in the stats.
// We can't use the same UA as ESPFileUpdater because some streams may reject the URL.
#define STREAM_USERAGENT "ehRadio/" RADIOVERSION
#define STREAM_USERAGENT_ALT "VLC/3.0.21 LibVLC/3.0.21 AppleWebKit/537.36 (KHTML, like Gecko)"
//#define STREAM_USERAGENT_ALT "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/146.0.0.0 Safari/537.36"

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  #define ESP_ARDUINO_3 1
#endif

#define MAX_PLAY_MODE 1
enum playMode_e      : uint8_t  { PM_WEB=0, PM_SDCARD=1 };

void u8fix(char *src);

struct theme_t {
  uint16_t background;
  uint16_t meta;
  uint16_t metabg;
  uint16_t title1;
  uint16_t title2;
  uint16_t digit;
  uint16_t digitbg;
  uint16_t div;
  uint16_t line;
  uint16_t weather;
  uint16_t vuaxis;
  uint16_t vupeak;
  uint16_t vumax;
  uint16_t vumin;
  uint16_t clock;
  uint16_t clockbg;
  uint16_t seconds;
  uint16_t secondsbg;
  uint16_t dow;
  uint16_t date;
  uint16_t clockss;
  uint16_t clockbgss;
  uint16_t secondsss;
  uint16_t secondsbgss;
  uint16_t dowss;
  uint16_t datess;
  uint16_t textss;
  uint16_t buffer;
  uint16_t ip;
  uint16_t vol;
  uint16_t rssi;
  uint16_t battery;
  uint16_t bitrate;
  uint16_t volbarout;
  uint16_t volbarin;
  uint16_t plcurrent;
  uint16_t plcurrentbg;
  uint16_t playlist[5];
};
struct config_t // specify defaults here (and macros in options.h) (defaults are NOT saved to Prefs)
{
  // Internal / player state
  uint16_t  config_set_magic = 1867;
  uint16_t  lastStation = 0;
  char      lastStationUrl[STATION_FIELD_LENGTH] = "";
  uint16_t  countStation = 0;
  uint8_t   lastSSID = 0;
  uint16_t  lastSdStation = 0;
  uint8_t   play_mode = 0;
  uint8_t   volume = SOUND_VOLUME;
  int8_t    balance = SOUND_BALANCE;
  int8_t    treble = EQ_TREBLE;
  int8_t    middle = EQ_MIDDLE;
  int8_t    bass = EQ_BASS;
  bool      sdshuffle = SD_SHUFFLE;
  bool      bootStableMarker = false; // safe mode: set true when boot proves stable
  bool      SDoffline = false; // one-shot: set by AP→SD switch, cleared on next boot

  // Controls
  bool      smartstart = SMART_START;
  bool      oneclickswitch = ONE_CLICK_SWITCH;
  bool      fliptouch = TOUCH_FLIP;
  bool      dbgtouch = TOUCH_DEBUG;
  uint8_t   encacc = ROTARY_ACCEL;
  uint8_t   irtlp = IR_TOLERANCE;

  // Go-tos
  char      goto1[STATION_FIELD_LENGTH] = BTN_GOTO1_URL;
  char      goto2[STATION_FIELD_LENGTH] = BTN_GOTO2_URL;
  char      goto3[STATION_FIELD_LENGTH] = BTN_GOTO3_URL;
  char      goto4[STATION_FIELD_LENGTH] = BTN_GOTO4_URL;
  char      goto5[STATION_FIELD_LENGTH] = BTN_GOTO5_URL;
  char      goto6[STATION_FIELD_LENGTH] = BTN_GOTO6_URL;
  char      goto7[STATION_FIELD_LENGTH] = BTN_GOTO7_URL;
  char      goto8[STATION_FIELD_LENGTH] = BTN_GOTO8_URL;

  // Screen
  bool      flipscreen = SCREEN_FLIP;
  bool      invertdisplay = SCREEN_INVERT;
  bool      inverttitle = INVERT_TITLE;
  uint8_t   layoutId = 0;
  uint8_t   themeId = 0;
  bool      dspon = true;
  bool      numplaylist = NUMBERED_PLAYLIST;
  bool      playlistPages = PLAYLIST_MODE_PAGED;
  bool      clock12 = CLOCK_TWELVE;
  bool      volumepage = VOLUME_PAGE;
  bool      bufferbar = SHOW_BUFFERBAR;
  bool      vumeter = SHOW_VU_METER;
  bool      vupeak = SHOW_VU_PEAK;
  uint8_t   vustyle = VU_STYLE_DEFAULT;
  uint8_t   systemFontId = DISPLAYFONT;
  uint8_t   clockFontId = CLOCKFONT;
  bool      pretextALLCAPS = PRETEXT_ALLCAPS;
  bool      clockglow = CLOCKGLOW;
  bool      digitsglow = DIGITSGLOW;
  uint8_t   brightness = SCREEN_BRIGHTNESS;
  bool      dimmingEnabled = DIMMING_ENABLED;
  uint16_t  dimmingTimeout = DIMMING_TIMEOUT;
  uint8_t   dimmingBrightness = DIMMING_BRIGHTNESS;

  // Screensaver
  bool      screensaverEnabled = SS_NOTPLAYING;
  bool      screensaverBlank = SS_NOTPLAYING_BLANK;
  uint16_t  screensaverTimeout = SS_NOTPLAYING_TIME;
  bool      screensaverPlayingEnabled = SS_PLAYING;
  bool      screensaverPlayingBlank = SS_PLAYING_BLANK;
  uint16_t  screensaverPlayingTimeout = SS_PLAYING_TIME;
  bool      screensaverFullDateTime = SS_FULL_DATETIME;
  bool      screensaverText = SS_INFO_TEXT;
  bool      screensaverClockSmaller = SS_SMALLER_CLOCK;
  bool      screensaverVU = SS_VU;
  uint8_t   screensaverVUStyle = SS_VU_STYLE;
  bool      screensaverVUpeak = SS_VUPEAK;
  bool      sleeptimer = SS_SLEEPTIMER;
  uint16_t  sleepSsTimeout = SS_SLEEPTIME;

  // Locale
  char      locale_webui[6] = WEBUI_LOCALE;
  char      locale_display[6] = DSP_LOCALE;
  char      tz_name[70] = TIMEZONE_NAME;
  char      tzposix[70] = TIMEZONE_POSIX;
  char      sntp1[35] = SNTP_1;
  char      sntp2[35] = SNTP_2;
  uint8_t   timesyncinterval = TIME_SYNC_INTERVAL;

  // Weather
  bool      showweather = false;
  uint8_t   weathersyncinterval = WEATHER_SYNC_INTERVAL;
  char      weatherapi[6] = WEATHER_API;
  char      weatherlang[6] = WEATHER_LANG_OWM;
  char      weatherlat[10] = WEATHER_LAT;
  char      weatherlon[10] = WEATHER_LON;
  char      weatherkey[WEATHERKEY_LENGTH] = "";
  int16_t   weatherelevation = 0;
  bool      weathertempimp = WEATHER_TEMPERATURE_F;
  bool      weatherpressimp = WEATHER_PRESSURE_MMHG;
  char      weatherwindspeed[6] = WEATHER_WIND_SPEED_UNITS;
  bool      weatherfeels = false;
  bool      weatherhumidity = false;
  bool      weatherpressure = false;
  bool      weatherwind = false;

  // System
  bool      dbcutauto = DBCUT_AUTO;
  bool      dbcutautoalways = DBCUT_AUTO_OVERWRITE;
  bool      dbcutenable = DBCUT_ENABLE;
  bool      wifiscanbest = WIFI_SCAN_BEST_RSSI;
  bool      checkForUpdates = CHECK_FOR_UPDATES;
  bool      autoupdate = false;
  uint8_t   newVerAttempts = 0;                // automatic update attempts spent at newVerUpdate
  char      newVerUpdate[16] = "";             // the target version those attempts belong to
  bool      ehdp = EHDP;
  char      ehdpname[EHDPNAME_LENGTH] = "";
  char      mdnsname[MDNS_LENGTH] = "";

  // MQTT
  bool      mqttenable = MQTT_ENABLE;
  char      mqtthost[60] = MQTT_HOST;
  uint16_t  mqttport = MQTT_PORT;
  char      mqttuser[30] = MQTT_USER;
  char      mqttpass[40] = MQTT_PASS;
  char      mqtttopic[60] = MQTT_TOPIC;

  // Battery
  uint16_t  battery_adc_ref_mv = BATTERY_ADC_REF_MV;

  // if adding a variable, you can do it anywhere, just be sure to add it to configKeyMap() in config.cpp
  // if removing a variable and key, add to deleteOldKeys()
  // note that defaults are mostly built from macros, except a few which are disabled by default
};

#define CONFIG_KEY_ENTRY(field, keyname) { offsetof(config_t, field), keyname, sizeof(((config_t*)0)->field) }

struct configKeyMap {
    size_t fieldOffset;
    const char* key;
    size_t size;
};

#if IR_PIN!=255
  /* IR code store: one named field per remote button, 3 codes each.
     Persisted in its own NVS namespace ("ehradioir") using the irKeyMap table in config.cpp.
     Buttons are identified by name (see data-irid in irrecord.html) - never by array index. */
  struct irstore_t
  {
    uint64_t power[3];
    uint64_t mute[3];
    uint64_t up[3];
    uint64_t down[3];
    uint64_t prev[3];
    uint64_t next[3];
    uint64_t play[3];
    uint64_t mode[3];
    uint64_t hash[3];
    uint64_t n0[3];
    uint64_t n1[3];
    uint64_t n2[3];
    uint64_t n3[3];
    uint64_t n4[3];
    uint64_t n5[3];
    uint64_t n6[3];
    uint64_t n7[3];
    uint64_t n8[3];
    uint64_t n9[3];
  };
#endif

struct station_t
{
  char name[STATION_FIELD_LENGTH];
  char url[STATION_FIELD_LENGTH];
  char title[STATION_FIELD_LENGTH];
  uint16_t bitrate;
  int  dBcut;     // dB of attenuation 0..DBCUT_AUTO_MAX, or -1 when the station has not been measured
};

struct neworkItem
{
  char ssid[30];
  char password[40];
};

class Config {
  public:
    static const char* const wwwFiles[];
    static const size_t wwwFilesCount;
    static const char* const dataFiles[];
    static const size_t dataFilesCount;

    config_t store;
    station_t station;
    theme_t   theme;

    #if IR_PIN!=255
      int irindex = -1;
      uint8_t irchck = 0;
      irstore_t irstore;
    #endif

    volatile BitrateFormat configFmt = BF_UNKNOWN;  // volatile: cross-core/task access
    neworkItem ssids[5];
    uint8_t ssidsCount = 0;
    volatile bool     wwwFilesExist = false;
    volatile uint16_t vuThreshold = 0;
    uint32_t          _vuRefMs = 0;              // the reference's release clock; see vuRefTrack()
    volatile uint16_t screensaverTicks = 0;
    volatile uint16_t screensaverPlayingTicks = 0;
    volatile uint16_t sleepTicks = 0;   // seconds the screensaver has been up, for the sleep timer
    volatile bool     isScreensaver = false;
    volatile bool     displayIsInverted = false;
    volatile int      newConfigMode = 0;

    void init();
    void loadPreferences();
    void changeMode(int newmode=-1);
    void initSDPlaylist(bool force = false);
    void initPlaylistMode();
    void loadTheme();
    void loadLayout();
    #if IR_PIN!=255
      void loadIR();
      void saveIR();
      void saveIR(uint8_t button);
      uint64_t* irCodes(uint8_t button);
      void clearIR(uint8_t button, uint8_t slot);
      uint8_t clearDuplicateIR(uint8_t button, uint8_t slot);
      int irButtonByName(const char* name);
      uint8_t irButtonCount();
      const char* irButtonKey(uint8_t button);
      uint8_t irAction(uint8_t button);
    #endif
    void defaultSettings(const char *val, uint8_t clientId);
    void clearUpdateCheck();   // checkForUpdates off: cached result, retry budget and WebUI notice go
    void resetScreensaverTimers(uint16_t value);
    void processDeferredSaves();
    uint8_t setVolume(uint8_t val);
    void setTone(int8_t bass, int8_t middle, int8_t treble);
    uint8_t setLastStation(uint16_t val);
    uint8_t setCountStation(uint16_t val);
    uint8_t setLastSSID(uint8_t val);
    void setTitle(const char* title);
    void setStation(const char* station);
    const char* gotoUrl(uint8_t slot);
    bool setGotoUrl(uint8_t slot, const char* url);
    void setBrightness(bool dosave=false);
    void setDspOn(bool dspon, bool updateState = true);
    void bootInfo();
    void deleteOldKeys();
    void saveLastStationUrl(const char* url, uint16_t waitMs = 10000);
    void setBitrateFormat(BitrateFormat fmt) { configFmt = fmt; }
    uint16_t lastStation() {
      return getMode()==PM_WEB?store.lastStation:store.lastSdStation;
    }
    void lastStation(uint16_t newstation) {
      if (getMode()==PM_WEB) store.lastStation = newstation;
      else saveValueButWait(&store.lastSdStation, newstation, 5000);
    }
    uint8_t getMode() { return _sdOfflineSession ? (uint8_t)PM_SDCARD : store.play_mode; }
    bool vuSourceWanted() const {
      const bool ss = isScreensaver;
      return (store.vumeter && !ss) || (ss && store.screensaverVU);
    }
    // The meter's REFERENCE: the loudest reading since the last stop or title change, with a time-based release.  A
    // reading raises it at once; every VU_REF_DECAY_MS it falls by VU_REF_DECAY_PCT of itself, but never below the live
    // reading - so a sustained loud passage keeps it near the signal (the bar stays up) while a few seconds of quieter
    // material bring it down far enough for the bar to empty.  Time-based deliberately: the old VS1053 decay counted
    // `computeVUlevel()` calls, which made it chase the signal and pin the bar at full.  ONE implementation, called by
    // both audio libraries' computeVUlevel(), so the rule cannot fork with them.
    void vuRefTrack(uint16_t left, uint16_t right) {
      const uint16_t live = (left > right) ? left : right;
      if (live > vuThreshold) vuThreshold = live;            // attack: instant, unthrottled
      const uint32_t now = millis();
      if (_vuRefMs == 0) { _vuRefMs = now ? now : 1; return; }  // first reading arms the clock
      if ((uint32_t)(now - _vuRefMs) < VU_REF_DECAY_MS) return;
      _vuRefMs = now;
      const uint16_t ref = vuThreshold;
      if (ref <= live) return;                                // nothing to release
      const uint16_t step = (uint16_t)(((uint32_t)ref * VU_REF_DECAY_PCT) / 100u);
      const uint16_t next = (step == 0) ? (uint16_t)(ref - 1) : (uint16_t)(ref - step);  // always make progress
      vuThreshold = (next > live) ? next : live;              // never undershoot the live reading
    }
    FS* SDPLFS() { return _SDplaylistFS; }
    void syncSDFS();  // update _SDplaylistFS after external play_mode changes (e.g. button hold)
    void beginOfflineSdSession();  // run this session in SD Offline Mode
    bool isRTCFound() { return _rtcFound; };
    Preferences prefs; // For Preferences, we use a look-up table to maintain compatibility...
    static const configKeyMap keyMap[];

    // Helper to get key map entry for a field pointer
    const configKeyMap* getKeyMapEntryForField(const void* field) const {
        size_t offset = (const uint8_t*)field - (const uint8_t*)&store;
        for (size_t i = 0; keyMap[i].key != nullptr; ++i) {
            if (keyMap[i].fieldOffset == offset) return &keyMap[i];
        }
        return nullptr;
    }
    template <typename T>
    void loadValue(T *field) {
      const configKeyMap* entry = getKeyMapEntryForField(field);
      if (entry) prefs.getBytes(entry->key, field, entry->size);
    }
    bool saveRawValue(const configKeyMap* entry, const void* value, size_t size) {
      const uint32_t _t0 = millis();
      prefs.begin("ehradio", false);
      size_t existingLen = prefs.getBytesLength(entry->key);
      bool keyExists = (existingLen == size);
      bool needSave;
      if (keyExists) {
        uint8_t oldValue[size];
        prefs.getBytes(entry->key, oldValue, size);
        needSave = memcmp(oldValue, value, size) != 0;
      } else {
        // Key not in NVS: always write. Comparing against the in-memory field is unreliable
        // because saveValueButWait updates *field before queuing, so currentField == value always.
        needSave = true;
      }
      if (needSave) {
        prefs.putBytes(entry->key, value, size);
        #ifdef CONFIG_KEY_DEBUG
          if (strcmp(entry->key, "mqttpass") == 0 || strcmp(entry->key, "weatherkey") == 0) {
            FUNCTIONLOG("Config.key", "%s: *", entry->key);
          } else if (size > 4) {
            FUNCTIONLOG("Config.key", "%s: %s", entry->key, static_cast<const char*>(value));
          } else {
            uint32_t rawValue = 0;
            memcpy(&rawValue, value, size);
            FUNCTIONLOG("Config.key", "%s: %lu", entry->key, static_cast<unsigned long>(rawValue));
          }
        #endif
      }
      prefs.end();
      // An NVS commit can block when it has to compact a page, evidence is a long write time
      const uint32_t _dt = millis() - _t0;
      if (_dt > NVS_SLOW_WRITE_MS) FUNCTIONLOG("Prefs", "NVS write took %lums (%s)", (unsigned long)_dt, entry->key);
      return needSave;
    }
    template <typename T>
    void saveValue(T *field, const T &value) {
      const configKeyMap* entry = getKeyMapEntryForField(field);
      if (entry && saveRawValue(entry, &value, entry->size)) {
        *field = value;
        cancelDeferredSave(entry);  // immediate write supersedes any pending debounced write
      }
    }
    void saveValue(char *field, const char *value) {
      const configKeyMap* entry = getKeyMapEntryForField(field);
      if (entry) {
        size_t sz = entry->size;
        char normalizedValue[sz];
        memset(normalizedValue, 0, sz);
        if (value != nullptr) strlcpy(normalizedValue, value, sz);
        if (saveRawValue(entry, normalizedValue, sz)) {
          strlcpy(field, normalizedValue, sz);
          cancelDeferredSave(entry);
        }
      }
    }
    /* Debounced save: updates the in-memory field immediately, defers the NVS write until
       waitMs milliseconds after the last call for this field. Call processDeferredSaves()
       from the main loop. Falls back to immediate saveValue if all slots are occupied or
       the field has no key-map entry. Not for string/char-array fields (static_assert guards). */
    template <typename T>
    void saveValueButWait(T *field, const T &value, uint16_t waitMs = 2000) {
      static_assert(sizeof(T) <= 4, "saveValueButWait: use saveValue for string/char-array fields");
      const configKeyMap* entry = getKeyMapEntryForField(field);
      if (!entry) { saveValue(field, value); return; }
      *field = value;
      for (uint8_t i = 0; i < DEFERRED_SAVE_SLOTS; ++i) {
        if (_deferredSaves[i].entry == entry) {
          memcpy(_deferredSaves[i].data, &value, sizeof(T));
          _deferredSaves[i].dueMs = millis() + waitMs;
          return;
        }
      }
      for (uint8_t i = 0; i < DEFERRED_SAVE_SLOTS; ++i) {
        if (_deferredSaves[i].entry == nullptr) {
          memcpy(_deferredSaves[i].data, &value, sizeof(T));
          _deferredSaves[i].dueMs = millis() + waitMs;
          _deferredSaves[i].entry = entry; /* written last — acts as a release signal to processDeferredSaves */
          return;
        }
      }
      saveValue(field, value); /* all slots occupied — fall back to immediate write */
    }
    uint32_t getChipId() {
      uint32_t chipId = 0;
      for(int i=0; i<17; i=i+8) {
        chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
      }
      return chipId;
    }

  private:
    bool _bootDone = false;
    bool _rtcFound = false;
    bool _sdOfflineSession = false;  // set at boot for SD Offline Mode; play_mode keeps its stored value
    FS* _SDplaylistFS = nullptr;
    uint32_t _lastStationUrlDueMs = 0;

    static constexpr uint8_t DEFERRED_SAVE_SLOTS = 8;
    struct DeferredSave {
      const configKeyMap* volatile entry = nullptr; /* volatile: written by WebSocket task, read by main loop */
      uint8_t data[4] = {};
      uint32_t dueMs = 0;
    };
    DeferredSave _deferredSaves[DEFERRED_SAVE_SLOTS];

    // Cancel a pending deferred save for a field — an immediate write supersedes it.
    void cancelDeferredSave(const configKeyMap* entry) {
      for (uint8_t i = 0; i < DEFERRED_SAVE_SLOTS; ++i) {
        if (_deferredSaves[i].entry == entry) { _deferredSaves[i].entry = nullptr; return; }
      }
    }

    char* gotoField(uint8_t slot);
    void _initHW();
    void setDefaults();

    uint16_t _randomStation() {
      if (store.countStation < 2) return store.countStation ? 1 : 0;
      return random(1, (long)store.countStation + 1);
    }
};

extern Config config;

#endif
