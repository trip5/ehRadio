#ifndef startup_h
#define startup_h
#pragma once

#include <Arduino.h>

class Startup {
public:
  void deassertCsPins();
  void checkLittleFSandVer();
  void initNetwork();
  void startupServices();
  void checkSafeMode();
  void sdOfflineMode();
  void loop();
  void deferBootStable(const char* reason); // restart boot stable countdown
  void getDefaultPlaylist();
  void cleanStaleSearchResults();
  bool servicesBusy() const { return _servicesBusy; } // true only while the services task is actually downloading
  bool servicesPending() const { return _services == SVC_WILL_RUN; }
  bool safeMode() const { return _safeMode; }
  const char* icon() const;
  void bringUpWebServer();                     // the WebUI start, on its own task - never on the main loop
  void writeVersionMarker();                   // records RADIOVERSION as the version the www files belong to

private:
  void markBootStable(const char* reason);
  void getRequiredFiles();
  void checkNewVersionFile();
  static void startupServicesAsync(void* param);
  static void webBringUpTask(void* param);

  uint32_t _bootStartMs = 0;
  // Whether the startup services run this boot, decided by setup() before loop() can run - there is one call site, in main.cpp, and it is inside setup().
  enum svcState_e : uint8_t {
    SVC_NONE,      // not run: no WiFi, no FILESURL/UPDATEURL, or the web files are missing
    SVC_WILL_RUN,  // the task was created; it may still be parked by SD mode
    SVC_DONE       // finished
  };
  volatile svcState_e _services = SVC_NONE;
  volatile uint32_t _webUpMs = 0;
  volatile bool _servicesBusy = false;
  bool _bootStablePending = false;
  /* Declared last on purpose: it lands in the struct's existing tail padding, so sizeof(Startup) does not grow. */
  bool _safeMode = false;  // set by checkSafeMode(); suppresses this session's automatic autoupdate/smartstart
};

extern Startup startup;

#endif // startup_h
