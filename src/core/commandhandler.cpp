#include "options.h"
#include <Arduino.h>
#include "backlightcontrols.h"
#include "battery.h"
#include "commandhandler.h"
#include "config.h"
#include "controls.h"
#include "display.h"
#include "../displays/dspcore.h"
#include "logging.h"
#include "mqtt.h"
#include "netserver.h"
#include "network.h"
#include "player.h"
#include "playlistvalidator.h"
#include "utility.h"
#ifdef USE_SD
  #include "filemanager.h"
#endif

CommandHandler cmd;

const char* CommandHandler::sourceName(CommandSource source) {
  switch (source) {
    case CommandSource::WebSocket: return "websocket";
    case CommandSource::HttpUrl:   return "http";
    case CommandSource::Mqtt:      return "mqtt";
    case CommandSource::Telnet:    return "telnet";
    default:                       return "unknown";
  }
}

bool CommandHandler::isBlockedForSource(const char *command, CommandSource source) const {
  if (source != CommandSource::HttpUrl && source != CommandSource::Mqtt && source != CommandSource::Telnet) {
    return false;
  }
  return cmdIs(command,
    "getindex", "getactive",
    "getsystem", "getscreen", "getscreensaver", "getlocale", "getcontrols", "getgotos", "getweather", "getmqtt", "getbattery", "getmute",
    "curated_import", "loadindex", "loadplaylist",
    "newmode", "locale_webui", "plvalidate", "dBcut",
    "irbtn", "chkid", "irclr"
  );
}

bool CommandHandler::exec(const char *command, const char *value, uint8_t cid, CommandSource source) {
  if (isBlockedForSource(command, source)) {
    return false;
  }

  #ifdef USE_SD
    // block all commands if SD File Manager is active
    if (filemanager.active()) {
      FUNCTIONLOG("SDFileManager", "command '%s' from %s refused, SD File Manager is open", command, sourceName(source));
      return false;
    }
  #endif

  // The playlist validator owns the audio for the whole sweep, so only its own command and the read-only state
  // getters pass.  A whitelist, so a command added later is refused by default rather than needing to be listed.
  // plvalidate is the Cancel path; the get* names only queue state to a client, which keeps a page loaded
  // mid-sweep able to populate itself.
  if (playlistValidator.active() &&
      !cmdIs(command, "plvalidate",
             "getindex", "getactive", "getsystem", "getscreen", "getscreensaver", "getlocale",
             "getweather", "getcontrols", "getmqtt", "getbattery", "getmute"))
    return false;

  /* Websockets for Player */
  if (cmdIs(command, "pause", "toggle")) { network.cancelStreamRetry(); controls.screenSaverExit(); player.toggle(); return true; }
  if (cmdIs(command, "prev"))        { network.cancelStreamRetry(); controls.screenSaverExit(); player.prev(); return true; }
  if (cmdIs(command, "next"))        { network.cancelStreamRetry(); controls.screenSaverExit(); player.next(); return true; }
  if (cmdIs(command, "voldown", "volumedown", "volm", "vol-")) { player.stepVol(false); return true; }
  if (cmdIs(command, "volup",   "volumeup",   "volp", "vol+")) { player.stepVol(true);  return true; }
  if (cmdIs(command, "newmode"))     { config.newConfigMode = atoi(value); netserver.requestOnChange(CHANGEMODE, cid); return true; }
  if (cmdIs(command, "balance"))     { int b = atoi(value); b = (b < -16) ? -16 : (b > 16 ? 16 : b); config.saveValueButWait(&config.store.balance, static_cast<int8_t>(b), 5000); player.setBalance(static_cast<int8_t>(b)); netserver.requestOnChange(BALANCE, 0); return true; }
  if (cmdIs(command, "treble"))      { int v = atoi(value); v = (v < -16) ? -16 : (v > 16 ? 16 : v); config.setTone(config.store.bass, config.store.middle, (int8_t)v); return true; }
  if (cmdIs(command, "middle"))      { int v = atoi(value); v = (v < -16) ? -16 : (v > 16 ? 16 : v); config.setTone(config.store.bass, (int8_t)v, config.store.treble); return true; }
  if (cmdIs(command, "bass"))        { int v = atoi(value); v = (v < -16) ? -16 : (v > 16 ? 16 : v); config.setTone((int8_t)v, config.store.middle, config.store.treble); return true; }
  if (cmdIs(command, "volume", "vol")) { int v = atoi(value); v = v < 0 ? 0 : (v > VOLUME_SCALE ? VOLUME_SCALE : v); config.store.volume = v; player.setVol(v); return true; }
  if (cmdIs(command, "mute"))        { player.mute(); return true; }
  if (cmdIs(command, "startstandby")) { utility.startStandby(); return true; }
  if (cmdIs(command, "stopstandby")) { utility.stopStandby(); return true; }
  if (cmdIs(command, "togglestandby")) { utility.toggleStandby(); return true; }
  if (cmdIs(command, "burl", "playurl")) { network.cancelStreamRetry(); controls.screenSaverExit(); return player.queueResolvedUrl(value); }
  if (cmdIs(command, "sdpos")) {
    if (config.getMode()==PM_SDCARD) {
      uint32_t sdval = static_cast<uint32_t>(atoi(value));
      if (!player.isRunning()) { player.setResumeFilePos(sdval-player.sd_min); player.sendCommand({PR_PLAY, config.store.lastSdStation}); }
      else { player.setFilePos(sdval-player.sd_min); }
    }
    return true;
  }
  if (cmdIs(command, "playstation", "play")) { network.cancelStreamRetry(); controls.screenSaverExit(); uint16_t id = atoi(value); uint16_t cs = utility.playlistLength(); id = (id < 1) ? 1 : (id > cs ? cs : id); player.sendCommand({PR_PLAY, id}); return true; }
  if (cmdIs(command, "shuffle"))         { config.saveValue(&config.store.sdshuffle, static_cast<bool>(atoi(value))); if (config.store.sdshuffle) player.next(); return true; }
  if (cmdIs(command, "start"))           { controls.screenSaverExit(); if (config.getMode() == PM_WEB) return player.resumeLastWebSource(); player.sendCommand({PR_PLAY, config.lastStation()}); return true; }
  if (cmdIs(command, "stop"))            { network.cancelStreamRetry(); controls.screenSaverExit(); player.sendCommand({PR_STOP, 0}); return true; }
  if (cmdIs(command, "plvalidate"))      { if (atoi(value)) playlistValidator.start(); else playlistValidator.stop(); return true; }
  #ifndef DEEP_SLEEP_DISABLE
    if (cmdIs(command, "sleep")) {
      if (value[0] == '\0') {
        network.cancelStreamRetry();
        utility.requestSleep();   // the message is shown and held by serviceSleep(), then the device sleeps
        return true;
      }
      int sfor = 0;
      int safter = 0;
      if (sscanf(value, "%d,%d", &sfor, &safter) != 2 && sscanf(value, "%d %d", &sfor, &safter) != 2) {
        if (sscanf(value, "%d", &sfor) != 1) return false;
        safter = 0;
      }
      if (sfor < 0 || safter < 0 || (sfor == 0 && safter == 0)) return false;
      network.cancelStreamRetry();
      utility.sleepForAfter(static_cast<uint16_t>(sfor), static_cast<uint16_t>(safter));
      return true;
    }
  #endif // DEEP_SLEEP_DISABLE
  if (cmdIs(command, "mode"))            { network.cancelStreamRetry(); config.newConfigMode = atoi(value); netserver.requestOnChange(CHANGEMODE, cid); return true; }
  if (cmdIs(command, "submitplaylist"))  { network.cancelStreamRetry(); player.sendCommand({PR_STOP, 0}); return true; }
  if (cmdIs(command, "submitplaylistdone")) {
    char currentUrl[STATION_FIELD_LENGTH];
    strncpy(currentUrl, config.station.url, STATION_FIELD_LENGTH);
    uint16_t newLen = utility.playlistLength();
    uint16_t foundIdx = utility.findStationByUrl(currentUrl);
    if (foundIdx > 0) {
      utility.loadStation(foundIdx);
    } else if (newLen > 0) {
      player.sendCommand({PR_STOP, 0});
      utility.loadStation(1);
    } else {
      player.sendCommand({PR_STOP, 0});
      config.setLastStation(0);
    }
    mqtt.publishPlaylist(); // the playlist URL changes even when its host does not, so this is a request
    return true;
  }

  /* Hidden Websockets */
  if (cmdIs(command, "getindex"))      { netserver.requestOnChange(GETINDEX, cid); return true; }
  if (cmdIs(command, "getactive"))     { netserver.requestOnChange(GETACTIVE, cid); return true; }
  if (cmdIs(command, "clearfs"))       { utility.pruneLittleFS(); config.saveValue(&config.store.play_mode, static_cast<uint8_t>(PM_WEB)); return true; }
  // Live, temporary, never persisted: Save/Undo own the file. Value is "<index>,<dB of cut>".
  if (cmdIs(command, "dBcut"))         { unsigned idx = 0; int db = 0;
                                         if (value && sscanf(value, "%u,%d", &idx, &db) == 2) player.setStationCut((uint16_t)idx, db);
                                         return true; }

  /* Options: Load Settings */
  if (cmdIs(command, "getcontrols"))   { netserver.requestOnChange(GETCONTROLS, cid); return true; }
  if (cmdIs(command, "getscreen"))     { netserver.requestOnChange(GETSCREEN, cid); return true; }
  if (cmdIs(command, "getscreensaver")){ netserver.requestOnChange(GETSCREENSAVER, cid); return true; }
  if (cmdIs(command, "getlocale"))     { netserver.requestOnChange(GETLOCALE, cid); return true; }
  if (cmdIs(command, "getweather"))    { netserver.requestOnChange(GETWEATHER, cid); return true; }
  if (cmdIs(command, "getsystem"))     { netserver.requestOnChange(GETSYSTEM, cid); return true; }
  if (cmdIs(command, "getmqtt"))       { netserver.requestOnChange(GETMQTT, cid); return true; }
  if (cmdIs(command, "getbattery"))    { netserver.requestOnChange(GETBATTERY, cid); return true; }
  if (cmdIs(command, "getmute"))       { netserver.requestOnChange(MUTESTATE, cid); return true; }
  if (cmdIs(command, "getgotos"))      { netserver.requestOnChange(GETGOTOS, cid); return true; }

  /* Options: Controls */
  if (cmdIs(command, "smartstart"))    { config.saveValue(&config.store.smartstart, static_cast<bool>(atoi(value))); return true; }
  if (cmdIs(command, "fliptouch"))     { config.saveValue(&config.store.fliptouch, static_cast<bool>(atoi(value))); controls.flipTS(); return true; }
  if (cmdIs(command, "dbgtouch"))      { config.saveValue(&config.store.dbgtouch, static_cast<bool>(atoi(value))); return true; }
  if (cmdIs(command, "encacc"))        { int e=atoi(value); controls.setEncAcceleration(static_cast<uint8_t>(e < 0 ? 0 : (e > 7 ? 7 : e))); return true; }
  if (cmdIs(command, "oneclickswitch")){ config.saveValue(&config.store.oneclickswitch, static_cast<bool>(atoi(value))); return true; }
  if (cmdIs(command, "irtlp"))         { controls.setIRTolerance(static_cast<uint8_t>(atoi(value))); return true; }
  // Go-tos: an empty value clears the slot
  if (cmdIs(command, "goto1"))         { return config.setGotoUrl(1, value); }
  if (cmdIs(command, "goto2"))         { return config.setGotoUrl(2, value); }
  if (cmdIs(command, "goto3"))         { return config.setGotoUrl(3, value); }
  if (cmdIs(command, "goto4"))         { return config.setGotoUrl(4, value); }
  if (cmdIs(command, "goto5"))         { return config.setGotoUrl(5, value); }
  if (cmdIs(command, "goto6"))         { return config.setGotoUrl(6, value); }
  if (cmdIs(command, "goto7"))         { return config.setGotoUrl(7, value); }
  if (cmdIs(command, "goto8"))         { return config.setGotoUrl(8, value); }

  /* Options: Screen */
  if (cmdIs(command, "flipscreen"))    { config.saveValueButWait(&config.store.flipscreen, static_cast<bool>(atoi(value)), 5000); display.flip(); display.putRequest(NEWMODE, CLEAR); display.putRequest(NEWMODE, PLAYER); return true; }
  if (cmdIs(command, "invertdisplay")) { config.saveValueButWait(&config.store.invertdisplay, static_cast<bool>(atoi(value)), 5000); return true; } //display.invert();
  if (cmdIs(command, "inverttitle"))   { config.saveValueButWait(&config.store.inverttitle, static_cast<bool>(atoi(value)), 5000); display.applyTheme(config.store.themeId); return true; }
  if (cmdIs(command, "layout"))        { uint8_t id = constrain(atoi(value), 0, display.getLayoutCount() - 1); config.saveValueButWait(&config.store.layoutId, id, 5000); display.applyLayout(id); netserver.requestOnChange(GETACTIVE, 0); return true; }
  if (cmdIs(command, "theme")) {
    uint8_t id = constrain(atoi(value), 0, display.getThemeCount() - 1);
    config.saveValueButWait(&config.store.themeId, id, 5000);
    #if defined(DSP_TFT)
      display.applyTheme(id);
    #endif
    netserver.requestOnChange(GETACTIVE, 0);
    return true;
  }
  if (cmdIs(command, "sysfont"))       { uint8_t id = constrain(atoi(value), 0, display.getSystemFontCount() - 1); config.saveValueButWait(&config.store.systemFontId, id, 5000); display.applySystemFont(id); netserver.requestOnChange(GETACTIVE, 0); return true; }
  if (cmdIs(command, "clockfont"))     { uint8_t id = constrain(atoi(value), 0, display.getClockFontCount() - 1); config.saveValueButWait(&config.store.clockFontId, id, 5000); display.applyClockFont(id); netserver.requestOnChange(GETACTIVE, 0); return true; }
  if (cmdIs(command, "allcaps"))       { config.saveValueButWait(&config.store.pretextALLCAPS, static_cast<bool>(atoi(value)), 5000); display.putRequest(APPLYSTATE); return true; }
  if (cmdIs(command, "numplaylist"))   { config.saveValueButWait(&config.store.numplaylist, static_cast<bool>(atoi(value)), 5000); display.putRequest(NEWMODE, CLEAR); display.putRequest(NEWMODE, PLAYER); return true; }
  if (cmdIs(command, "playlistpages")) { config.saveValueButWait(&config.store.playlistPages, static_cast<bool>(atoi(value)), 5000); display.putRequest(APPLYSTATE); return true; }
  if (cmdIs(command, "clock12"))       { config.saveValueButWait(&config.store.clock12, static_cast<bool>(atoi(value)), 5000); display.putRequest(CLOCK); return true; }
  if (cmdIs(command, "clockglow"))     { config.saveValueButWait(&config.store.clockglow, static_cast<bool>(atoi(value)), 5000); display.putRequest(APPLYSTATE); return true; }
  if (cmdIs(command, "digitsglow"))    { config.saveValueButWait(&config.store.digitsglow, static_cast<bool>(atoi(value)), 5000); display.putRequest(APPLYSTATE); return true; }
  if (cmdIs(command, "volumepage"))    { config.saveValueButWait(&config.store.volumepage, static_cast<bool>(atoi(value)), 5000); display.putRequest(NEWMODE, PLAYER); return true; }
  if (cmdIs(command, "bufferbar"))     { config.saveValueButWait(&config.store.bufferbar, static_cast<bool>(atoi(value)), 5000); display.putRequest(SHOWBUFFERBAR); return true; }
  if (cmdIs(command, "vumeter"))       { config.saveValueButWait(&config.store.vumeter, static_cast<bool>(atoi(value)), 5000); display.putRequest(SHOWVUMETER); return true; }
  if (cmdIs(command, "vupeaks"))       { config.saveValueButWait(&config.store.vupeak, static_cast<bool>(atoi(value)), 5000); return true; }
  if (cmdIs(command, "vustyle"))       { uint8_t id = constrain(atoi(value), 0, VU_STYLE_COUNT - 1); config.saveValueButWait(&config.store.vustyle, id, 5000); display.putRequest(SHOWVUMETER); return true; }
  if (cmdIs(command, "brightness", "dim")) {
    if (!config.store.dspon) netserver.requestOnChange(DSPON, 0);
    int bri=atoi(value);
    config.store.brightness = (uint8_t)(bri < 1 ? 1 : (bri > 100 ? 100 : bri));
    if (config.store.dimmingBrightness > config.store.brightness) {
      config.store.dimmingBrightness = config.store.brightness;
      config.saveValueButWait(&config.store.dimmingBrightness, config.store.dimmingBrightness, 5000);
    }
    config.setBrightness(true);
    backlightControls.restart();
    return true;
  }
  if (cmdIs(command, "dimmingenabled"))            { config.saveValue(&config.store.dimmingEnabled, static_cast<bool>(atoi(value))); backlightControls.restart(); return true; }
  if (cmdIs(command, "dimmingbrightness"))         {
    int dimbr=atoi(value);
    const uint8_t clampedBrightness = static_cast<uint8_t>(dimbr < 0 ? 0 : (dimbr > 100 ? 100 : dimbr));
    const uint8_t effectiveBrightness = (clampedBrightness > config.store.brightness) ? config.store.brightness : clampedBrightness;
    config.store.dimmingBrightness = effectiveBrightness;
    config.saveValueButWait(&config.store.dimmingBrightness, config.store.dimmingBrightness, 4000);
    backlightControls.restart();
    return true;
  }
  if (cmdIs(command, "dimmingtimeout"))            { config.saveValue(&config.store.dimmingTimeout, static_cast<uint16_t>(constrain(atoi(value), 5, 65520))); backlightControls.restart(); return true; }
  if (cmdIs(command, "screenon", "dspon"))         { config.setDspOn(static_cast<bool>(atoi(value))); backlightControls.restart(); return true; }

  /* The screensaver commands' shared route: apply the change where it is visible */
  auto screensaverHelper = []() {
    const uint8_t mode = (uint8_t)display.mode();
    const bool up = (mode == SCREENSAVER || mode == SCREENBLANK);
    // The switch that governs depends on whether anything is playing; with it off the screensaver should
    // not be up at all, so only then is the screen sent back to the player.
    const bool wanted = player.isRunning() ? config.store.screensaverPlayingEnabled
                                           : config.store.screensaverEnabled;
    if (up && wanted) {
      // Blank or picture as the switches now read - the same choice network.cpp makes when the countdown
      // fires, so toggling Blank takes effect here instead of on the next entry.  The request is a rebuild,
      // not a mode change: _switchMode() drops a request for the mode already in use and any request at all
      // while the network is transient, and either would leave the old picture running.
      const bool blank = player.isRunning() ? config.store.screensaverPlayingBlank
                                            : config.store.screensaverBlank;
      display.putRequest(SSREBUILD, blank ? SCREENBLANK : SCREENSAVER);
      return;
    }
    display.putRequest(NEWMODE, PLAYER);
  };

  /* Options: Screensaver */
  if (cmdIs(command, "screensaverenabled"))        { config.saveValue(&config.store.screensaverEnabled, static_cast<bool>(atoi(value))); screensaverHelper(); netserver.requestOnChange(GETACTIVE, 0); return true; }
  if (cmdIs(command, "screensaverblank"))          { config.saveValue(&config.store.screensaverBlank, static_cast<bool>(atoi(value))); screensaverHelper(); return true; }
  if (cmdIs(command, "screensavertimeout"))        { config.saveValue(&config.store.screensaverTimeout, static_cast<uint16_t>(constrain(atoi(value), 5, 65520))); screensaverHelper(); return true; }
  if (cmdIs(command, "screensaverplayingenabled")) { config.saveValue(&config.store.screensaverPlayingEnabled, static_cast<bool>(atoi(value))); screensaverHelper(); netserver.requestOnChange(GETACTIVE, 0);return true; }
  if (cmdIs(command, "screensaverplayingblank"))   { config.saveValue(&config.store.screensaverPlayingBlank, static_cast<bool>(atoi(value))); screensaverHelper(); return true; }
  if (cmdIs(command, "screensaverplayingtimeout")) { config.saveValue(&config.store.screensaverPlayingTimeout, static_cast<uint16_t>(constrain(atoi(value), 1, 1080))); screensaverHelper(); return true; }
  if (cmdIs(command, "screensaverfull"))           { config.saveValue(&config.store.screensaverFullDateTime, static_cast<bool>(atoi(value))); screensaverHelper(); return true; }
  if (cmdIs(command, "screensaversmaller"))        { config.saveValue(&config.store.screensaverClockSmaller, static_cast<bool>(atoi(value))); screensaverHelper(); return true; }
  if (cmdIs(command, "screensavertext"))           { config.saveValue(&config.store.screensaverText, static_cast<bool>(atoi(value))); screensaverHelper(); netserver.requestOnChange(GETACTIVE, 0); return true; }
  if (cmdIs(command, "screensavervu"))             { config.saveValue(&config.store.screensaverVU, static_cast<bool>(atoi(value))); screensaverHelper(); netserver.requestOnChange(GETACTIVE, 0); return true; }
  if (cmdIs(command, "screensavervustyle"))        { config.saveValue(&config.store.screensaverVUStyle, static_cast<uint8_t>(constrain(atoi(value), 0, VU_STYLE_COUNT - 1))); screensaverHelper(); netserver.requestOnChange(GETACTIVE, 0); return true; }
  if (cmdIs(command, "screensavervupeak"))         { config.saveValue(&config.store.screensaverVUpeak, static_cast<bool>(atoi(value))); screensaverHelper(); return true; }
  if (cmdIs(command, "sleeptimerenable"))          { config.saveValue(&config.store.sleeptimer, static_cast<bool>(atoi(value))); config.sleepTicks = 0; return true; }
  if (cmdIs(command, "sleeptimeout"))              { config.saveValue(&config.store.sleepSsTimeout, static_cast<uint16_t>(constrain(atoi(value), 5, 1080))); config.sleepTicks = 0; return true; }

  /* Options: Locale */
  if (cmdIs(command, "locale_webui")) { config.saveValue(config.store.locale_webui, value); return true; }
  if (cmdIs(command, "locale_disp"))  {
    config.saveValue(config.store.locale_display, value);
    _activeLocale = l10n_findLocale(value);
    display.putRequest(CLOCK, true);
    if (config.store.showweather) network.buildWeatherString();
    if (player.status() != PLAYING && player.status() != PAUSED && display.mode() != UPDATING) {
      if (player.hasError()) {
        player.setError("");  // we don't remember the error so can not translate - so just clear and do "ready"
        config.setTitle(l10n(L10N_MSG_READY));
      } else if (display.mode() == LOST) {
        display.putRequest(NEWMODE, LOST);
      } else if (display.mode() == PLAYER && !player.isRunning()) {
        config.setTitle(l10n(L10N_MSG_CONNECT));
      } else {
        config.setTitle(l10n(L10N_MSG_READY));
      }
    }
    return true;
  }
  if (cmdIs(command, "tz_name"))      { config.saveValue(config.store.tz_name, value); return true; }
  if (cmdIs(command, "tzposix"))      { config.saveValue(config.store.tzposix, value); network.forceTimeSync = true; network.requestTimeSync(true); return true; }
  if (cmdIs(command, "sntp1"))        { config.saveValue(config.store.sntp1, value); network.forceTimeSync = true; network.requestTimeSync(true); return true; }
  if (cmdIs(command, "sntp2"))        { config.saveValue(config.store.sntp2, value); return true; }
  if (cmdIs(command, "timeinterval")) { config.saveValue(&config.store.timesyncinterval, static_cast<uint8_t>(atoi(value))); return true; }

  /* Options: Weather */
  if (cmdIs(command, "wenable"))       { config.saveValue(&config.store.showweather, static_cast<bool>(atoi(value))); network.forceWeather=true; display.putRequest(SHOWWEATHER); return true; }
  if (cmdIs(command, "wen_feelslike")) { config.saveValue(&config.store.weatherfeels, (atoi(value) != 0)); network.buildWeatherString(); return true; }
  if (cmdIs(command, "wen_humidity"))  { config.saveValue(&config.store.weatherhumidity, (atoi(value) != 0)); network.buildWeatherString(); return true; }
  if (cmdIs(command, "wen_pressure"))  { config.saveValue(&config.store.weatherpressure, (atoi(value) != 0)); network.buildWeatherString(); return true; }
  if (cmdIs(command, "wen_wind"))      { config.saveValue(&config.store.weatherwind, (atoi(value) != 0)); network.buildWeatherString(); return true; }
  if (cmdIs(command, "wtempunit"))     { config.saveValue(&config.store.weathertempimp, (atoi(value) != 0)); network.buildWeatherString(); return true; }
  if (cmdIs(command, "wpressunit"))    { config.saveValue(&config.store.weatherpressimp, (atoi(value) != 0)); network.buildWeatherString(); return true; }
  if (cmdIs(command, "wspeedunit"))    { config.saveValue(config.store.weatherwindspeed, value); network.buildWeatherString(); return true; }
  if (cmdIs(command, "wapi"))          { config.saveValue(config.store.weatherapi, value); network.forceWeather = true; display.putRequest(SHOWWEATHER); return true; }
  if (cmdIs(command, "wlang"))         { config.saveValue(config.store.weatherlang, value); network.forceWeather = true; display.putRequest(SHOWWEATHER); return true; }
  if (cmdIs(command, "wkey"))          { config.saveValue(config.store.weatherkey, value); network.forceWeather=true; display.putRequest(SHOWWEATHER); return true; }
  if (cmdIs(command, "winterval"))     { config.saveValue(&config.store.weathersyncinterval, static_cast<uint8_t>(atoi(value))); return true; }
  if (cmdIs(command, "wlat"))          { config.saveValue(config.store.weatherlat, value); config.store.weatherelevation = 0; config.saveValue(&config.store.weatherelevation, static_cast<int16_t>(0)); network.forceWeather = true; return true; }
  if (cmdIs(command, "wlon"))          { config.saveValue(config.store.weatherlon, value); config.store.weatherelevation = 0; config.saveValue(&config.store.weatherelevation, static_cast<int16_t>(0)); network.forceWeather = true; return true; }

  /* Options: System */
  if (cmdIs(command, "wifiscan"))    { config.saveValue(&config.store.wifiscanbest, static_cast<bool>(atoi(value))); return true; }
  if (cmdIs(command, "checkforupdates")) {
    const bool on = static_cast<bool>(atoi(value));
    config.saveValue(&config.store.checkForUpdates, on);
    netserver.requestOnChange(GETACTIVE, cid);   // the Auto Update row follows this switch
    if (!on) {
      // Off: the cached check result goes too, or it resurfaces on the next boot.
      if (LittleFS.exists(NEWVER_PATH)) LittleFS.remove(NEWVER_PATH);
      if (LittleFS.exists(NEWVER_META_PATH)) LittleFS.remove(NEWVER_META_PATH);
      netserver.newVersion = String(RADIOVERSION);
      netserver.newVersionAvailable = false;
      config.saveValue(&config.store.newVerAttempts, static_cast<uint8_t>(0));
      config.saveValue(config.store.newVerUpdate, "");
      char msg[96];
      snprintf(msg, sizeof(msg), "{\"onlineupdateavailable\":false,\"remoteVersion\":\"%s\"}", RADIOVERSION);
      websocket.textAll(msg);
    }
    return true;
  }
  if (cmdIs(command, "autoupdate"))  { config.saveValue(&config.store.autoupdate, static_cast<bool>(atoi(value)));
                                       config.saveValue(&config.store.newVerAttempts, static_cast<uint8_t>(0)); return true; }  // toggling it is the user's retry
  if (cmdIs(command, "dbcutauto"))   {
    config.saveValue(&config.store.dbcutauto, static_cast<bool>(atoi(value)));
    netserver.requestOnChange(GETACTIVE, cid);   // "Auto Always" only means anything while "Auto" is on
    player.refreshCut();                         // and the switch has to be heard on the station playing now
    return true;
  }
  if (cmdIs(command, "dbcutautoalways")) { config.saveValue(&config.store.dbcutautoalways, static_cast<bool>(atoi(value))); return true; }
  if (cmdIs(command, "dbcutenable")) { config.saveValue(&config.store.dbcutenable, static_cast<bool>(atoi(value))); player.refreshCut(); return true; }
  if (cmdIs(command, "ehdp"))        { config.saveValue(&config.store.ehdp, static_cast<bool>(atoi(value))); return true; }
  if (cmdIs(command, "ehdpname"))    { config.saveValue(config.store.ehdpname, value); network.ehDPinit(); return true; }
  if (cmdIs(command, "mdnsname"))    { config.saveValue(config.store.mdnsname, value); netserver.restartMdns(); return true; }

  /* Options: MQTT */
  if (cmdIs(command, "mqttenable")) { config.saveValue(&config.store.mqttenable, static_cast<bool>(atoi(value))); mqtt.init(); return true; }
  if (cmdIs(command, "mqtthost"))   { config.saveValue(config.store.mqtthost, value); mqtt.init(); return true; }
  if (cmdIs(command, "mqttport"))   { config.saveValue(&config.store.mqttport, static_cast<uint16_t>(atoi(value))); mqtt.init(); return true; }
  if (cmdIs(command, "mqttuser"))   { config.saveValue(config.store.mqttuser, value); mqtt.init(); return true; }
  if (cmdIs(command, "mqttpass"))   { config.saveValue(config.store.mqttpass, value); mqtt.init(); return true; }
  if (cmdIs(command, "mqtttopic"))  { config.saveValue(config.store.mqtttopic, value); mqtt.init(); return true; }

  /* Options: Battery */
  if (cmdIs(command, "battref"))     { if (battery.calibrate(atoi(value))) netserver.requestOnChange(GETBATTERY, cid); return true; }
  if (cmdIs(command, "battrecalc"))  { battery.recalcNow(); netserver.requestOnChange(GETBATTERY, cid); return true; }

  /* Options: Danger Zone */
  if (cmdIs(command, "reboot", "boot"))  { FUNCTIONLOG("REBOOT", "Reboot triggered by command."); delay(10); ESP.restart(); return true; }
  if (cmdIs(command, "format"))  { player.sendCommand({PR_STOP, 0}); FUNCTIONLOG("FORMAT", "Formatting LittleFS."); delay(10); LittleFS.format(); FUNCTIONLOG("REBOOT", "Rebooting."); delay(10); ESP.restart(); return true; }
  if (cmdIs(command, "reset"))   { FUNCTIONLOG("RESET", "Reset all settings requested."); config.defaultSettings(value, cid); return true; } // also used by Section resets

  /* IR Recorder */
  #if IR_PIN!=255
    if (cmdIs(command, "irbtn"))  { config.irindex = config.irButtonByName(value); netserver.irRecordEnable = (config.irindex >= 0); config.irchck = 0; netserver.irValsToWs(); if (config.irindex < 0) config.saveIR(); return true; }
    if (cmdIs(command, "chkid"))  { config.irchck = static_cast<uint8_t>(atoi(value)); return true; }
    if (cmdIs(command, "irclr"))  { if (config.irindex < 0) return true; int irslot = atoi(value); if (irslot < 0 || irslot > 2) return true; config.clearIR(static_cast<uint8_t>(config.irindex), static_cast<uint8_t>(irslot)); return true; }
  #endif

  /* Curated Playlists */
  if (cmdIs(command, "loadindex")) {
    extern volatile TaskHandle_t g_curatedTaskHandle;
    extern portMUX_TYPE taskSpawnMux;
    if (ESP.getFreeHeap() > MIN_MALLOC) {
      taskENTER_CRITICAL(&taskSpawnMux);
      if (g_curatedTaskHandle == NULL) {
        xTaskCreatePinnedToCore(vTaskFetchCuratedIndex, "curatedIndex", 8192, NULL, LOW_TASK_PRIORITY, (TaskHandle_t*)&g_curatedTaskHandle, NETWORK_CORE);
      }
      taskEXIT_CRITICAL(&taskSpawnMux);
    }
    return true;
  }
  if (cmdIs(command, "loadplaylist")) {
    extern volatile TaskHandle_t g_curatedTaskHandle;
    extern portMUX_TYPE taskSpawnMux;
    if (ESP.getFreeHeap() > MIN_MALLOC) {
      taskENTER_CRITICAL(&taskSpawnMux);
      if (g_curatedTaskHandle == NULL) {
        char* filename = new char[strlen(value) + 1];
        if (filename) {
          strcpy(filename, value);
          if (xTaskCreatePinnedToCore(vTaskFetchCuratedPlaylist, "curatedPlaylist", 8192, filename, LOW_TASK_PRIORITY, (TaskHandle_t*)&g_curatedTaskHandle, NETWORK_CORE) != pdPASS) {
            delete[] filename;
          }
        }
      }
      taskEXIT_CRITICAL(&taskSpawnMux);
    }
    return true;
  }
  if (cmdIs(command, "curated_import")) {
    // Import the downloaded playlist file (pl_import.json)
    // Value is "replace" or "merge"
    // This prepares the file for review but doesn't save permanently yet
    // Copy pl_import.json to tmp_pl for editing
    if (LittleFS.exists("/www/pl_import.json")) {
      LittleFS.remove(TMP_PATH);
      File src = LittleFS.open("/www/pl_import.json", "r");
      File dst = LittleFS.open(TMP_PATH, "w");
      if (src && dst) {
        uint8_t buffer[512];
        while (src.available()) {
          size_t len = src.read(buffer, sizeof(buffer));
          dst.write(buffer, len);
        }
        src.close();
        dst.close();
        FUNCTIONLOG("Curated", "Prepared playlist for review (mode: %s)", value);
        // Send signal to frontend to open editor with this file
        char msgbuf[64];
        snprintf(msgbuf, sizeof(msgbuf), "{\"curated_ready\":true,\"mode\":\"%s\"}", value);
        websocket.text(cid, msgbuf);
      } else {
        FUNCTIONLOG("Curated", "Failed to prepare playlist");
        websocket.text(cid, "{\"curated_failed\":true}");
      }
    } else {
      FUNCTIONLOG("Curated", "pl_import.json not found");
      websocket.text(cid, "{\"curated_failed\":true}");
    }
    return true;
  }

/* end of commandHandler */
  return false;
}
