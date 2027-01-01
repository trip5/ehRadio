> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## `src/core/commandhandler.h` / `commandhandler.cpp`

### Routing, aliases and rules
- `commandhandler.h` declares the command-string execution API. This is the central command router for WS, URL
  params, MQTT and telnet: it maps `key=value` commands into config/player/display/network actions, requests
  websocket state snapshots, and persists settings through `config.saveValue(...)`.
- Source-aware command policy (`WebSocket`, `HttpUrl`, `Mqtt`, `Telnet`) and the shared non-WebUI blocklist for
  HTTP/MQTT/Telnet ingress. `isBlockedForSource()` is the only authority for the *Blocked in HTTP/MQTT/Telnet*
  column of `Commands.md`.
- **`Commands.md` is this file's own reference, in the same order and the same blocks** - an audit is a walk down
  two lists. A command added, renamed or removed here gets its `Commands.md` row in the same block and position
  (guide checklist item 8). Beware the names that are not commands: `config.cpp`'s `CONFIG_KEY_ENTRY` keys are the
  store keys, and `vumeter` / `vupeak` happen to exist as both.
- Owns the shared aliases across ingress channels (`playstation`/`play`, `boot`/`reboot`, `vol+`/`volup`,
  `dim`/`brightness`, `dspon`/`screenon`), player-command parity helpers (including exact-match-first direct-URL
  playback routing for `playurl`/`burl`), curated operations and locale update tasks.
- Cancels the stream retry task (`network.cancelStreamRetry()`) before user-initiated playback commands (`stop`,
  `playstation`, `prev`, `next`, `toggle`, `startstandby`, `burl`, `mode`, `submitplaylist`) so an explicit action
  interrupts an automatic reconnection loop.
- `stopstandby`/`startstandby` delegate to `utility.stopStandby()`/`utility.startStandby()`; `mute` maps to
  `player.mute()`.
- IR recorder commands: `irbtn` resolves a button **name** via `config.irButtonByName()` (`-1` stops recording and
  saves), `chkid` selects the slot, `irclr` clears a slot through `config.clearIR()`.
- Newer commands `theme`, `layout` and `inverttitle` persist via `saveValue` and trigger
  `display._applyState()`.
- **`DSP_TFT` / `DSP_OLED` exist only in a TU that includes `../displays/dspcore.h`** (the driver dispatcher that
  defines them from `DSP_MODEL`); `display.h` does not pull it in. The `theme` command guards its
  `display.applyTheme()` with `#if defined(DSP_TFT)` because OLED has no display palette (there the id is only the
  WebUI choice). That guard once sat here without the include, so it was silently false on a TFT too: the id was
  saved and the dropdown moved, but the panel kept its colours until the next full state apply.

### Screensaver and deep-sleep commands
- The three screensaver-composition commands (`screensavertext`, `screensavervu`, `screensavervustyle`) are the
  only screensaver-family commands that also request `GETACTIVE` again, because they change which rows the Screen
  section shows. `GETACTIVE` sends `group_vu_ss` unconditionally inside the VU `#if` (the VU Screensaver checkbox
  needs no VU box in the layout), `group_vu_ss_style` only while `screensaverVU` is on (the style picker and the
  meter's own peaks/axis switch share it), withdraws `group_full_time` while it is on, and keeps `group_vu`'s own
  meaning ("the active layout has a VU box"). `GETSCREENSAVER` carries `scrtext`, `scrvu`, `scrstyle`, `scrpeak`,
  `scrtimer` and `scrtimeout`; the Screen values stay in `GETSCREEN`.
- `screensavervupeak` is deliberately not `vupeaks`: `screensaverVUpeak` is its own store, and the widget reads it
  through `VuWidget::_vupeak()` whenever the instance is the pinned one - the same split `_style()` makes for
  `screensaverVUStyle` against `vustyle`. It owns the peak markers and every axis/reference line in every style.
- **A screensaver setting is applied where it is visible.** Every `screensaver*` command shares one helper that,
  while the device is already in `SCREENSAVER` or `SCREENBLANK`, queues an `SSREBUILD` carrying the mode the blank
  switches now describe (the same choice `network.cpp` makes when the countdown fires) instead of waking to the
  player. `SSREBUILD` calls `Display::_enterScreensaver()` directly rather than `_switchMode()`, which cannot serve
  it: `_switchMode()`'s first guard drops a request for the mode the device is already in, and its second drops any
  request while the network is transient - either would leave the old picture running. `_enterScreensaver()` holds
  what `_switchMode()`'s screensaver branch used to do, including lighting the panel again so a rebuild out of
  `SCREENBLANK` shows the picture. The two enable switches (`screensaverenabled`, `screensaverplayingenabled`)
  still return to the player, because with the governing switch off the screensaver should not be up at all - and
  that exit is what resets `screensaverTicks`/`screensaverPlayingTicks`. The cost is the full panel clear a rebuild
  goes through, which is also what owns the whole panel when a box shrinks.
- The Screensaver settings are their own reset category: `defaultSettings("screensaver")` holds every
  `screensaver*` default plus the two deep-sleep settings, while `defaultSettings("screen")` keeps only the Screen
  ones. Both branches end with `GETACTIVE` for the layout-driven groups (`group_full_time`, `group_smaller`,
  `group_vu_ss_style`). Payloads are separate (`GETSCREEN` vs `GETSCREENSAVER`), so the all-reset order no longer
  decides which defaults the WebUI sees; the Screensaver branch queues an `SSREBUILD` while asleep so the reset is
  visible at once.
- **`sleeptimer` / `sleepSsTimeout`: a deep-sleep timer beside the screensaver timers.** `sleeptimerenable` and
  `sleeptimeout` (5..1080 minutes) are the only screensaver commands that do not call `screensaverHelper()`, because
  the picture does not change. `config.sleepTicks` is a third idle counter: `ticks()` increments it while
  `store.sleeptimer` is true and the device is in `PLAYER` or the screensaver, and calls `utility.doSleepW()` once
  it passes `sleepSsTimeout * 60 + SCREENSAVERSTARTUPDELAY`. It does not wait for a screensaver to appear and
  neither screensaver enable switch gates it, so a 5-minute sleep timeout with a 120-minute screensaver timeout
  deep-sleeps first, while 30 against 5 deep-sleeps 30 minutes from the same start. The block is inside `#ifndef
  DEEP_SLEEP_DISABLE`, and `GETACTIVE` offers the rows through `group_deepsleep` without looking at the screensaver
  switches. While `filemanager.active()` is true, `ticks()` holds all three counters at 0 every second: SD File
  Manager mode has its own `SDMAN_AUTO_EXIT_MS` timeout, and that exit lets the countdowns resume.
- **All three idle counters reset together.** `Config::resetScreensaverTimers(value)` sets `screensaverTicks`,
  `screensaverPlayingTicks` and `sleepTicks`; the six reset sites call it (`ticks()` on a connecting stream, IR
  presses, `screenSaverExit()` and `touch()` with 0; `_switchMode()` and a station start with
  `SCREENSAVERSTARTUPDELAY`). The two sleep commands still zero `sleepTicks`, so enabling or changing the value
  starts a fresh countdown.

## `src/core/controls.h` / `controls.cpp`

### Interface and input paths
- `controls.h` declares `class Controls` with `init()`, `loop()`, `setEncAcceleration()`, `setIRTolerance()`,
  `flipTS()`, `controlsEvent()`; `extern Controls controls;` is the global, and all helpers (`onBtnClick`,
  `encodersLoop`, `irLoop`, ...) are private methods. Static trampoline methods (`_btnClickCb`, ...) exist for the
  `OneButton` callbacks (function-pointer API, cannot capture `this`); `readEncoderISR`/`readEncoder2ISR` remain
  free functions with `IRAM_ATTR` (ISR constraint; they access file-scope `encoder`/`encoder2`).
- Integrates `OneButton`, the rotary encoders, touchscreen gestures and IR decoding, and converts hardware events
  into the same core actions the WebUI uses (`controlsEvent`, player commands, display mode changes).
- `Controls::loop()` calls `backlightControls.controlsLoop()` directly for non-PLAYER backlight wake behaviour; IR
  record debug text routes through the centralized logging macros.
- Physical mute (`EVT_ENC2_SW` / `EVT_BTN_MODE` double-click) calls `player.mute()` and keeps the
  `DSP_MODEL == DSP_DUMMY` no-op guard at the call site.
- **Screensaver wake hardening**: `controlsEvent()` flushes pending display requests (`display.resetQueue()`) and
  zeroes the screensaver tick counters before queueing `NEWMODE, PLAYER` when waking from
  `SCREENSAVER`/`SCREENBLANK`, preventing one-detent rotary wake races where a stale queued screensaver mode
  request could immediately re-apply.

### Go-to buttons
- `BTN_GOTO1`..`BTN_GOTO8` (`options.h`) are the last eight entries of `button[]`, id'd by `EVT_BTN_GOTO1=8`..
  `EVT_BTN_GOTO8=15`, which are **array slots, not go-to numbers**. `buttonPin[]` lists the same pins in the same
  order, and `btnUnused(i)` is the only "255 = no pin" test in the file.
- Only the go-to objects get `setPressMs(BTN_GOTO_LONGPRESS_MS)` (2000); the other eight keep `BTN_PRESS_TICKS`
  (500). `BTN_LONGPRESS_LOOP_DELAY` is the repeat period of the held up/down/prev/next actions and is unrelated.
- A click runs `playGoto()` -> `player.queueResolvedUrl()`, so a URL that is in the playlist plays as that station
  and its dB cut applies, while anything else plays raw. A hold runs `storeGoto()`, which saves
  `config.store.lastStationUrl` (never `config.station.url`, stale after a browse play) and refuses a URL
  `STATION_FIELD_LENGTH` bytes or longer. Both are web mode only, and neither sets `lpId`, so nothing repeats while
  the button is held.

### IR dispatch and learning
- IR dispatch is name-based: `irLoop()` iterates `config.irButtonCount()`, matches codes from
  `config.irCodes(button)`, then switches on the behaviour id from `config.irAction(button)` (`IRACT_POWER`,
  `IRACT_MUTE`, `IRACT_UP`, `IRACT_DOWN`, `IRACT_PREV`, `IRACT_NEXT`, `IRACT_PLAY`, `IRACT_MODE`, `IRACT_HASH`,
  `IRACT_DIGIT`). Digit buttons derive their value from the `n0`..`n9` key; the old positional `IR_UP`..`IR_HASH`
  enum is gone. Power/mute/mode are local actions and are allowed while offline or showing `LOST`.
- Learning a new IR code calls `config.clearDuplicateIR()`, which zeroes that same code in every other button and
  slot so only the newest copy survives (a code can no longer be shadowed by an earlier duplicate at match time).
  Empty slots hold `0` and are never matched. The clear happens in RAM and is persisted by the existing `saveIR()`
  on recording stop; `irValsToWs()` is re-sent only when something was actually cleared.

## `src/core/telnet.h` / `telnet.cpp`
- Telnet and serial command handling: manages client sessions, reads input lines with CR/LF-pair handling so Enter
  submits immediately on CR-only clients and empty Enter is preserved, applies explicit 2000 ms stream timeouts to
  serial and per-client telnet streams, parses through `utility.parseCommandLine(...)` (`key=value`, `key value`,
  `key(value)`, bare URL, bare key - including trimming, one layer of wrapping quotes and the `play` value-shape
  handling), and routes through `cmd.exec(...)` with source `Telnet`.
- `Telnet::printf(...)` is transport-only (no serial echo) and normalizes line endings through
  `utility.normalizeToCRLF(...)`. **The only telnet-private rule** is the `mode` -> `-1` alias for value `2` (telnet's
  help calls 2 "cycle"), applied at the call site immediately after the shared parse; the local string helpers
  (`normalize_to_crlf`, `trimInPlace`, `stripWrappingQuotes`, `startsWithHttp`, `parseTelnetCommand`) were
  duplicates of `utility.*` and are gone.
- `help`, `quit` and `bye` are handled locally before commandhandler dispatch; `quit`/`bye` disconnect only the
  issuing client. Empty input lines re-show the prompt (`> `). Command handling is output-minimal and kept near
  parity with the MQTT/HTTP paths (telnet inherits commandhandler changes, subject to the shared blocklist).

## `src/core/mqtt.h` / `mqtt.cpp`

### Compile gate, client and contract
- MQTT is always compiled in and gated at runtime by `config.store.mqttenable` (WebUI Settings > MQTT); the old
  `MQTT_ENABLE` compile *gate* is gone. The macro now only supplies the setting's *default* (`options.h`:
  `#ifndef MQTT_ENABLE` / `#define MQTT_ENABLE false`, beside the `MQTT_HOST/PORT/USER/PASS/TOPIC` defaults), read
  through `config.h`'s `bool mqttenable = MQTT_ENABLE;`, so it applies only when NVS holds no `mqttenable` key.
  **Known wart**: `Config::defaultSettings("mqtt")` in `config.cpp` still writes
  `saveValue(&store.mqttenable, false)` explicitly, so a WebUI "reset mqtt" turns MQTT off regardless of the macro
  (every neighbour uses its macro; that call should be `(bool)MQTT_ENABLE`).
- Client library: `elims/PsychicMqttClient` (`platformio.ini`, `^0.2.4`), wrapping the ESP-IDF `esp_mqtt_client`;
  reconnects are owned by the library (no FreeRTOS reconnect timer). `mqtt.h` declares `class Mqtt` with public
  `init()`, `publishPlaylist()` and `loop()`; every publisher is private because only `loop()` calls them.
  `publishPlaylist()` is the one request another module raises, because a playlist's contents change while its topic
  stays the same. `extern Mqtt mqtt;` is the global.
- Topic set, all retained and published only when the value changes: `status` (JSON attributes `station`, `name`,
  `title`, `image_url`, `max_volume`), `state` (the bare token `off`/`playing`/`idle`/`buffering`), `mode` (0 web
  radio / 1 SD card), `ip`, `volume`, `playlist` (a CRC32 revision of the active playlist file) and `availability`.
  The old `status`/`on` numbers inside the JSON are gone now that `state` exists; `title` deliberately keeps the
  display text including translations - the token is what a consumer binds to.
- **Availability is its own topic with a last will.** `applySettings()` arms
  `setWill(<root>availability, 1, true, "offline", ...)` next to `setServer()`, and `_onConnect` requests the
  retained `online`, so a power cut, crash or deep sleep makes the broker publish `offline` itself. A clean
  DISCONNECT suppresses the will, so the disable and reconfigure paths call `publishOfflineBeforeDisconnect()`
  first (QoS 1, `async = false`, acknowledged before the client is stopped). `availabilityTopic` is a member for
  the same reason as `serverUri`: the library keeps the pointer. `loop()` also announces `online` whenever the
  session is connected and `lastReportedAvailability != 1`, so the announcement cannot be lost to a missed request.
- `publishRetained(payload, qos, async)` is the only caller of the library's `publish()`: retained, explicit
  payload length, and it refuses an empty payload. An empty *retained* message means "delete the retained topic",
  so publishing one would wipe the state every consumer sees; this also covers the `length = 0` trap (the library
  forwards it to `esp_mqtt_client_enqueue()`, producing a zero-byte body). Everything publishes QoS 0
  asynchronously except availability.

### Publishing model
- **State-driven and settled, not request-driven.** `loop()` compares the live values (station id, the derived
  state token, name, title, artwork URL) against two stored `StatusSnapshot`s - `reported` (what the broker holds)
  and `candidate` (the current combination, waiting to settle) - and publishes the candidate only once it has
  stayed unchanged for `MQTT_STATUS_SETTLE_MS` (1500 ms). A station switch mutates those inputs at different
  moments (index in `utility.loadStation()`, title `[connecting]`, ICY headers overwriting the name, artwork and
  title last), so publishing every combination would show states that were never true for longer than a moment
  (e.g. the new station name with the old title). The state token (from `dspon`, player status and the connecting
  placeholder) lives inside that snapshot, so a play/pause or standby change restarts the same single window;
  `mode`, `ip`, `volume` and the playlist revision are tracked separately and publish as soon as they differ. Force
  requests skip the wait: `_onConnect` requests a status refresh and raises `rearmRequested`, which `loop()` answers
  with `resetReported()`, so a reconnect republishes everything the broker may have lost. `resetReported()` also
  runs when MQTT is disabled, so a later enable republishes everything.
- **An empty title is treated as *no news*, not as a value**: at publish time `wouldEraseTitle()` holds the update
  when it would replace a title already reported for the same station with an empty one (`holdStatus()` consumes the
  change via `markReported()` so it is not re-evaluated every pass). The device blanks its title for an instant
  around a (re)connect (the play path in `player.cpp` re-runs `setTitle("")` after the first metadata has landed),
  and a retained topic would keep that blank until the next song.
- `publishPlaylistNow()` is the only publisher that touches the filesystem (`config.SDPLFS()->open(REAL_PLAYL)` +
  `fileCRC32()`), so it runs on the loop task when `playlistRequested` is set rather than inside the request (which
  arrives from the AsyncTCP task); it publishes `none` when the file is missing. The state token asks
  `player.isConnecting()` rather than comparing the localized "connecting" placeholder, because `dsplocale.h`
  defines its tables inside the header and including it in another TU embeds another full copy (~48 KB of flash).
- `reported`/`candidate` live in the object and are compared field by field (`matchesCandidate()`,
  `differsFromReported()`), never built as a local: `loop()` runs on the netserver loop task, whose stack is 4 KB on
  the non-S3 builds and is shared with the queue work and deferred command execution. The `StatusSnapshot` local it
  replaced cost that task 812 bytes of high-water mark (`[Core.monitor]` showed 5856 -> 5044 when MQTT was enabled).

### Task model, settings and library quirks
- **Task model**: the entry points other modules call - `init()`, `publishPlaylist()`, and the private publish
  helpers `loop()` itself uses - only record a request (`applyRequested` plus one flag per published topic),
  because their callers are the AsyncTCP task (`async_tcp` runs the WebSocket/HTTP handlers and is enrolled in the
  task watchdog) and the WiFi event task. `Mqtt::loop()` is the single owner of the client library and is serviced
  by `netserverLoopTask` via `NetServer::loop()` (priority 2, core 0, 1 ms cadence, not watchdog-enrolled).
  Blocking `async_tcp` past the 5 s watchdog window panics the board, so `init()` must never connect inline.
- **Settings changes take effect live**: the `mqtt*` option commands (enable, host, port, user, pass, topic) and the
  WiFi-reconnect path only request a re-apply - no reboot. The debounce is measured from the **last request**
  (`applyDebounceMs`, 500 ms), so the six commands of one WebUI "Apply Changes" collapse into one reconfiguration
  with the final values. An apply whose URI and credentials are unchanged against a session already up is skipped;
  since `connected()` is still false while a client is coming up, `clientStarted` is tracked separately so a
  reconfigure always stops the old client first (a second `connect()` hit the library's
  `ESP_ERROR_CHECK_WITHOUT_ABORT ... esp_mqtt_client_start`). The apply also waits while `Startup::servicesBusy()`
  is true (bounded by `servicesWaitLimitMs`, 60 s): the startup downloads are three concurrent TLS sessions needing
  large contiguous internal RAM, and creating the MQTT task stack and client buffer in the middle competes with the
  boot's riskiest window. Booting is unaffected: `main.cpp` requests MQTT before the services start.
- IDF transport logging is silenced unless `MQTT_DEBUG` is defined in `myoptions.h`: the `MQTT_CLIENT`,
  `TRANSPORT_BASE`, `TRANSPORT_SSL` and `esp-tls` tags are set to `ESP_LOG_NONE` on the first apply (the `[MQTT]`
  lines already report the target, session and failures; the silencing also hides raw `esp-tls` detail from the
  stream and updater, which report their own failures).
- Library specifics: `setServer()` takes a URI (not host+port) and keeps the pointer, so the `serverUri` member
  builds `mqtt://host:port` or passes `mqtthost` through when it contains `://`. What makes MQTT "not configured" is
  a disabled switch or an empty host, port (`0`) or topic; **an empty `mqttuser` is valid** - anonymous brokers need
  no credentials, `setCredentials()` is skipped for it, and the disconnect log names the field that is actually
  missing instead of claiming "host not configured". Blanking the credentials works from every channel and needs no
  parser change: the WebUI's Settings > MQTT field sends `mqttuser=` when it is empty, `parseWsCommand()` and
  `parseCommandLine()` both return an empty value with a non-empty command, `cmdIs()` matches on the command only,
  the blocklist passes `mqtt*` through, and `Config::saveValue(char*, const char*)` stores `""`. `MQTT_USER` /
  `MQTT_PASS` default to the placeholder strings `mqttuser` / `mqttpass` (reset restores them), so an anonymous
  broker needs those two fields cleared. `_onMessage` is registered through `onMessage(char* topic, char* payload, int retain, int qos, bool
  dup)`; the payload is NUL-terminated with no length, so it is measured with `strlen()` (zero-length returns
  immediately), rejected above `MQTT_URL_SIZE`, and copied (`len + 1`) into a single-slot mailbox (`incomingPayload`
  + `messagePending`) before returning - a payload arriving while one is queued is dropped, the library's client
  task is never held up, and the copy must happen inside the callback because a multipart reassembly buffer is freed
  on return. Callbacks live in `std::vector`s and are bound once (`callbacksBound`, because `applySettings()` runs
  again on every enable change). The library only resubscribes topics registered through `onTopic()`, so
  `_onConnect` subscribes `.../command` (QoS 2) itself on every (re)connect through a local topic buffer (`topic[]`
  /`status[]` belong to `loop()`). `applySettings()` tears the client down when MQTT is disabled or a required field
  is empty, and it uses the library's `forceStop()`, never `disconnect()`: `disconnect()` spins on `_stopMqttClient`
  with no timeout waiting for the disconnected event, and this runs on the netserver loop task, so one unanswered
  event froze the WebUI. The retained "offline" is published first (blocking QoS 1), so the broker still holds the
  right state and the will that fires later repeats the same payload. `setBufferSize`
  is sized from the status/topic buffers so the status payload is not split; the client task keeps its default
  6144-byte stack at `NET_TASK_PRIORITY` (`setTaskStackAndPriority(6144, NET_TASK_PRIORITY)`); every `publish()`
  gets an explicit length; the stack is not enlarged (only library callbacks run there - commands execute on the
  netserver loop) and the priority stays in the network tier so a busy client cannot preempt the stream or display
  tasks during their TLS work.
- Private static callbacks (`_onConnect`, `_onDisconnect`, `_onMessage`) are required by the library interface and
  must return immediately.
- Responsibilities: connection lifecycle; subscribe to `.../command`; publish the retained topics from `loop()`;
  parse command payload forms (`key=value`, `key value`, `key(value)`, bare URL) with
  `utility.stripWhitespace(...)` + `utility.parseCommandLine(...)` - the same shared helper the telnet path uses, so
  `mqtt.cpp` defines no parser of its own; dispatch through `cmd.exec(...)` with source `Mqtt` in
  `processPendingMessage()` on the netserver loop task; apply the non-WebUI blocklist rejections.
- Coupling: command behaviour is centralized in commandhandler; `netserver` does not trigger MQTT republishes (the
  ARTWORK/TITLE/STATION/ITEM/MODE/VOLUME hooks are removed) - `Mqtt::loop()` owns that decision, so what MQTT
  reports cannot depend on queue entries that may be dropped or coalesced. Artwork payload data is read from
  `audioHandlers`, not `config.station`. `NetServer::triggerMqttPlaylistSync()` and its Ticker were removed; a
  playlist import calls `mqtt.publishPlaylist()` directly from commandhandler, and `netserver.cpp`'s only MQTT
  interaction is the `mqtt.loop()` call in its loop (`netserver.h` no longer mentions MQTT).
  `HA/custom_components/ehradio/media_player.py` is the shipped consumer: it subscribes to `status`, `state`,
  `volume`, `mode`, `ip`, `playlist` and `availability`, maps `off` to `MediaPlayerState.STANDBY`, and builds the
  station-list URL from `ip` + `mode` so the source list follows the SD card; firmware and component versions move
  together. Status buffer sizing derives from `STATION_FIELD_LENGTH` plus `MQTT_URL_SIZE`.

## `src/core/battery.h` / `battery.cpp`
- `battery.h` declares `class Battery` (real class under the hardware guard; no-op stub in `#else`);
  `extern Battery battery;` is the global. Public: `init()`, `bootStatus()`, `isInitialized()`, `getStatus()`,
  `recalcNow()`, `loop()`, `calibrate()`. ADC state and helpers are private.
- Responsibilities: ADC sampling (median of several reads), EMA voltage smoothing, percentage from the discharge
  curve, presence detection inside `BATTERY_PRESENT_MIN_MV`..`BATTERY_PRESENT_MAX_MV` (clamped the same way in
  `init()`), pushes `DSPBATTERY` to the display and `GETBATTERY` to the WebUI when the percentage changes, and
  `calibrate()` turns a multimeter reading into a corrected `battery_adc_ref_mv`.
- **There is no charge/discharge inference and no charge-status reporting.** The device has no charge pin and no
  trend analysis, so `BatteryStatus` is percentage/voltage/present only and the payload is
  `volt: NmV, percentage: N%`. `Battery::formatStatusLine()` and the WebUI's three status spans
  (`battery_charging` / `battery_discharging` / `battery_idle`) are gone; there was never an `applyPowerPolicy()`.

## `src/core/backlightcontrols.h` / `backlightcontrols.cpp`
- `backlightcontrols.h` declares `class BacklightControls` (real class under `BRIGHTNESS_PIN` +
  `DSP_DIMMING_ENABLED`; no-op stub in `#else`); `extern BacklightControls backlightControls;` is the global.
  Public: `init()`, `restart()`, `controlsLoop()`.
- Responsibilities: owns the persisted idle-dimming timer state and the non-blocking brightness ramp; uses
  `config.store.dimmingEnabled`, `dimmingTimeout` and `dimmingBrightness` instead of board-only compile-time
  thresholds; clamps the dim target to the current screen brightness, restores the configured brightness, and
  restarts the idle timer on explicit activity/settings events. It centralizes the former `main.cpp` backlight code
  without moving it into the display task owner.
- Call sites: `main.cpp` after `config.init()`; `config.cpp` screen-default reset; `commandhandler.cpp` brightness/
  dimming/display-on; `player.cpp` playback start/stop; `display.cpp` title change; `controls.cpp` loop;
  `battery.cpp` low-battery recovery/restore when the dimmer is enabled.

## `src/core/rgbled.h` / `rgbled.cpp`
- `rgbled.h` declares `class RgbLed` (real class under the `RGB_LED_PIN` guard; no-op stub in `#else`);
  `extern RgbLed rgbled;` is the global. Public: `init()`, `isInitialized()`, `set()`, `playing()`, `stopped()`,
  `trackChange()`, `loop()`. State machine: playing/stopped colours, track-change flashing, optional cycle
  behaviour.

## `src/core/touchscreen.h` / `touchscreen.cpp`
- Controllers: XPT2046, GT911, FT6336. Responsibilities: init and orientation/flip, swipe and tap/long-press mapping
  to control events; touch debug coordinates route through the centralized logging macros.

## `src/core/rtcsupport.h` / `rtcsupport.cpp`
- RTC init/get/set wrappers for DS3231/DS1307 when configured; `rtcsupport.h` has the compile guards.
