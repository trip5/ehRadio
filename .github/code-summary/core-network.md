> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## `src/core/network.h` / `network.cpp`

### Responsibilities and ticks
- `network.h` declares `MyNetwork` state and API; states: `CONNECTED`, `SOFT_AP`, `FAILED`, `SDREADY`. `network.cpp`
  owns connectivity, the 1 s ticker, weather provider dispatch and time sync.
- STA connect (optional strongest-RSSI/BSSID mode), AP fallback with DNS captive portal, Improv provisioning, and
  the WiFi reconnect/disconnect handlers.
- **ehDP discovery** (`ehdp.loop()` from the 1 s tick) is gated on `netserver.isListening()`: the reply advertises
  UI port 80, so it must not answer while the WebUI is held back or not up. Keying on the server (not the services
  state) also keeps discovery working in the SD-parked boot, where the task stays in `SVC_WILL_RUN` for the session
  but the WebUI starts immediately.
- Ticker: time-sync interval, weather-sync interval, screensaver timing, RSSI updates, and SD hot-insert detection
  (when `SD_AUTOPLAY && SD_CARD_DETECT_PIN!=255`): polls `SD_CARD_DETECT_PIN` every ~2 s in the `divrssi` block and
  calls `config.changeMode(PM_SDCARD)` on insertion.
- Weather providers: `OM1` Open-Meteo, `OW25` OpenWeather 2.5, `OW30` OpenWeather 3.0; plus cache/formatting and
  centralized `FUNCTIONLOG`/`SERIALLOG`/`BOOTLOGX` logging for reconnect/weather/boot-progress/time-sync.
- Web-stream reconnects resume through `player.resumeLastWebSource()`, so direct URL sources recover through
  `/data/laststation.url` instead of always falling back to `lastStation`.
- Coupling: pushes display updates (`display.putRequest(...)`), calls player/netserver hooks, reads/writes
  `config.store`. Successful-connect handling is internal to `network.cpp`; there is no app-level weak
  `network_on_connect` callback.

### The boot Wi-Fi path (`network.begin()` -> `wifiBegin()`)
- With `config.store.wifiscanbest`, one synchronous `WiFi.scanNetworks()` orders candidates by RSSI and pins the
  BSSID; otherwise the saved SSIDs are walked in order. Each candidate gets a **time-based** ceiling of
  `WIFI_ATTEMPTS * 500` ms (8 s), polling `WiFi.status()` every `WIFI_CONNECT_POLL_MS` and printing a dot. The
  ceiling must cover association **and** the lease, because `WL_CONNECTED` is raised only on
  `ARDUINO_EVENT_WIFI_STA_GOT_IP` (0.5 s or 4.8 s after association on this hardware). Association is logged
  separately, from `WiFi.RSSI()` going non-zero (`Associated after Nms (RSSI x) - waiting for the address`).
- **Two attempts per candidate, the second twice as big.** A candidate that hits the ceiling is retried in place
  through `wifiRestartForRetry()`: `WiFi.disconnect(true, false)` (radio off, stored credentials kept), wait for RSSI
  to clear (bounded by `WIFI_SETTLE_MS`), then re-begin the same AP with the same channel/BSSID. The retry window is
  `WIFI_ATTEMPTS * 500 * WIFI_RETRY_SCALE` (`network.cpp`, `WIFI_RETRY_SCALE 2` = 16 s); worst case ~25 s per
  candidate. The restart is real, not a re-association: `WiFi.disconnect(false, false)` leaves the radio and STA
  netif up, esp_netif never stops the DHCP client, and the retry inherits the accumulated DISCOVER backoff (next
  retransmit 16-32 s away). Both connect paths call the one helper. The retry logs `No address after Nms -
  restarting the network and trying <ssid> once more`. Exhausting the list returns false and `network.begin()`
  raises the SoftAP.
- `WIFI_SCAN_DWELL_MS` (`options.h`, default **120**) is passed as `max_ms_per_chan`, but `WiFiScan.cpp` hardcodes
  `scan_time.active.min = 100`, so it is a **ceiling**: per-channel cost is dominated by fixed overhead (~320 ms of
  it, ~441 ms/channel at 120), making a 13-channel scan ~5.7 s. `wifiBegin()` scans a second time at the IDF
  default 300 only when the configured dwell finds nothing; only a failure there reaches the SoftAP.
- `WIFI_CONNECT_POLL_MS` (`options.h`, default **100**) replaces the old hardcoded 500 ms poll that quantised every
  join measurement to half a second; the budget is time-based so a shorter poll cannot shrink the 8 s window.
- `WiFi.setSleep(false)` is applied in `setWifiParams()` **after** a successful connect; nothing clears the
  modem-sleep policy before a connect. The `SCANNINGWIFI` message is sent with
  `display.putRequestDelayed(..., DSP_BOOTMSG_DELAY_MS)` (2000 ms) so the firmware version on the boot line stays
  readable instead of being replaced the moment the scan starts.
- **Do not re-add an asynchronous scan.** `WiFi.scanNetworks(true)` returns `WIFI_SCAN_FAILED` (-2) after 2.5-6 s
  and leaves the radio unable to scan at all: every later synchronous scan returns 0 networks in 2-12 ms, and
  `scanDelete()` does not clear it, so the boot lands in the SoftAP. Three variants failed identically (no driver
  call during the scan, dwell 120 or 300, leaving the modem-sleep policy alone). The ~860 ms saved is not worth a
  radio that stops scanning.
- **The driver refuses a scan while a station retry is running.** `wifiBegin()` calls `WiFi.disconnect()` before
  each scan pass and `wifiReconnectionTask()` calls `WiFi.reconnect()` before its wait: `disconnect()` ends the attempt
  with `ASSOC_LEAVE`, which is what stops the core's auto-retry. Without it, a reconnect pinned to the old BSSID keeps
  the radio in the connecting state forever and the scan that would find the moved AP never runs - the symptom is a
  device that searches until it is restarted. A refused scan logs `Scan complete: -2`, which is **not** the
  `0 networks` of the async-scan trap above.
- **SNTP must not own the first DNS lookup.** `setWifiParams()` calls `WiFi.hostByName("localhost", ...)` before
  `configTzTime()` as a workaround for arduino-esp32 `#13055` (fixed in core 3.3.13 and 4.0.0; `espressif32@8.0.0`
  ships 3.3.12). Arduino's `NetworkManager::hostByName()` clears the DNS cache without the lwIP core lock, so SNTP's
  pending query fires `sntp_dns_found` -> `sntp_request` -> `dns_gethostbyname` -> `udp_new_ip_type` inside that
  unlocked clear and asserts `Required to lock TCPIP core functionality!` (`udp.c:1278`). Seen on ~3 boots in 30; the
  two observed triggers were the startup version check (`NetworkClientSecure::connect`) and the player's first stream
  connect (`NetworkClient::connect`), ~1.2 s after `GOT_IP`. A panic before `markBootStable()` leaves
  `bootStableMarker` false, so the next boot opens in safe mode and does not smart-start. lwIP answers `localhost`
  itself, so the warm-up costs no query and no timeout. Remove the two lines when the core reaches 3.3.13+.
- **A pinned static address was tried on hardware, worked, and was removed - do not re-attempt.** This lwIP has no
  ACD (`LWIP_ACD` / `LWIP_DHCP_DOES_ACD_CHECK` are absent from every target's `sdkconfig`, and switching them on
  would need the prebuilt IDF libraries rebuilt), and a hand-rolled ARP probe is defeated by lwIP itself: an ARP
  reply whose sender IP equals the netif's own address is treated as us, so no foreign entry is cached and
  `etharp_find_addr()` never sees the competing host. A PC holding the same address still showed the radio using
  it. The failure mode is a **silent LAN collision**, not a slow boot; the firmware cannot verify that an address is
  only a router reservation by MAC or outside the DHCP pool. Facts left behind: `WL_CONNECTED` is set in exactly
  one place, on `ARDUINO_EVENT_WIFI_STA_GOT_IP` (`WiFiGeneric.cpp:1095`); a `WiFi.config()` before the connect only
  fills esp_netif's stored copy while the lwIP netif still reads `0.0.0.0`; a down netif cannot transmit at all
  (`etharp_request()` returning `ERR_OK` means "accepted for transmission", not "sent"). Also not to re-try:
  re-applying the address after association, kicking the DHCP client, priming every connect attempt.
- **SoftAP fallback and its reboot timer.** `raiseSoftAP()` brings up the AP, the DNS captive portal and Improv;
  the optional auto-reboot is `if (SOFTAP_REBOOT_DELAY > 0) rtimer.once((uint32_t)SOFTAP_REBOOT_DELAY * 60,
  rebootTime);` (minutes). `SOFTAP_REBOOT_DELAY` (`options.h`, default **0** = never) is the only control: the WebUI
  field, the stored `softapdelay` key (purged by `deleteOldKeys()`), the `softap` command and the `"softr"` field of
  `GETSYSTEM` were removed, so re-enabling the reboot means editing `options.h`/`myoptions.h`.
- **Improv is `jnthas/Improv WiFi Library@0.0.4`, which leaves its callback pointers uninitialised**, so `begin()`
  sets `onImprovError(nullptr)` and `onImprovConnected(nullptr)`; saving is done entirely by
  `onImprovCustomConnect()`. That callback must **not** call `loopImprov()`: `handleSerial()` is its caller, so
  re-entering nests the parser while `_buffer[128]` is written at `_position++` with no bounds check. A failed join
  ends with `WiFi.disconnect()`, or the driver refuses the next attempt.
- **Stream retry task**: `retryStreamConnection` (40 fast attempts, then a slow infinite tail) is cancelled through
  `MyNetwork::cancelStreamRetry()`, the single owner of `streamRetryTaskHandle` (called by `commandhandler` on
  playback-changing commands, by `player.prev()`/`next()`/`toggle()`, and by `utility.startStandby()`); the task
  also cleans itself up when conditions change (user stops, WiFi drops, playback resumes).

## Network Recovery (the stall, the reset ladder, and the boot-stable marker)

### Two routines, one forced reset
- Everything follows from one measured fact: **`Audio::connecttohost()` runs on the main task**, so a failing
  stream connect blocks `loop()` for its whole timeout and the WebUI looks dead meanwhile.
- `wifiReconnectionTask()` owns the **link** (`WIFI_STA_DISCONNECTED`, gated by `network.beginReconnect`, cadence
  5/10/30 then 60 s capped); `retryStreamConnection()` owns the **stream** (stream died with the link up, gated by
  `network.lostPlaying`, cadence 1/3/6/12/15 s for 40 attempts then 60 s forever). Neither gives up, and a wedged
  stack raises no disconnect event - so the Wi-Fi routine never runs, the stream task can only replay the same
  failing connect, which is why the forced reset exists.
- `retryStreamConnection()` waits for `player.connectSeq` (bumped by the `Player::_play()` wrapper and by
  `playUrl()` when a connect attempt has ended), not for `lastConnectMs` to differ: a duration repeats, and a slow
  DNS or TLS can outlast any fixed cap. An attempt still in flight after `STREAM_ATTEMPT_WAIT_MS` (6000 ms) is not
  counted and not probed.
- **The LOST page has one owner.** `MyNetwork::enterLost(why)` / `leaveLost()` with `network.lostShown`
  (`volatile`), each entry logging one line naming the caller. Shown by the ladder on a WEDGED verdict, by
  `WiFiLostConnection` on a link loss and by the VS1053 dead-decoder path in `player.cpp`; released by
  `cancelStreamRetry()` (fatal verdict, standby, prev/next), a successful ladder resume, `WiFiReconnected`, and a
  `ticks()` safety release when the link is up and the player is running. A link reset deletes the ladder task, so a
  flag local to that task could strand the page.
- **One summary line per outage**, logged by `ticks()` when the outage ends: duration, stream attempts, link resets,
  Wi-Fi rounds.
- **The traps around that reset**: it is `WiFi.disconnect(true, false)` - never `eraseap = true`; its budget must
  be a **file-static**, because `WiFiReconnected` recreates the task and a local would give each instance a fresh
  budget (four back-to-back teardowns, measured); the handle must be cleared before `vTaskDelete`; and
  `WiFiLostConnection` must use `network.lostPlaying || player.isRunning()`, never an assignment (during a reset
  nothing is playing, so an assignment wrote `false` and the Wi-Fi returned to a silent radio).
- **The ladder has a floor and a ceiling**, and the reset is reached from two places through one helper,
  `forceLinkReset()`. The floor is a ladder that cannot be created at all: the create needs a contiguous
  `NETWORK_TASK_STACK_SIZE * 1024` of heap (8 KB; the unit rule is in [`architecture.md`](architecture.md)), and
  the heap is lowest exactly when the stack is wedged. A failed create used to be logged once and forgotten,
  every 5 s forever (`stream retry task is gone with a resume still owed` alternating with a bare `[ERROR] Network`
  while the heap sat at 7204-8424 bytes). Two failures in a row now escalate, and the reset needs no task, no heap
  and no scheduler. The ceiling is `STREAM_RESET_MAX` (3) resets and then **`ESP.restart()`**.
- **The reboot rung writes nothing to `bootStableMarker`.** Setting it true would mean a network wedge could never
  reach safe mode; setting it false would mean one always could. Left alone it keeps its meaning: a boot that never
  proved itself still lands in safe mode, and a device up for hours still boots normally. The restart count is
  `RTC_DATA_ATTR` so it survives `esp_restart()` and a power cycle clears it; `RECOVERY_REBOOT_MAX` (2) consecutive
  restarts stops the escalation and returns to patient retries, because a device that wedges on every boot would
  otherwise reboot every ~100 s forever (each boot *does* prove itself stable before the network fails).
  `RECOVERY_HEALTHY_MS` (10 min) of continuous playback clears the count so a later wedge gets the full escalation
  again.

### Verdicts, probes and the wedge
- **The verdict is asked for on every completed failed attempt.** The probe's LAN leg tries the gateway and then
  the DHCP-provided DNS server (`WiFi.dnsIP(0)`) across `kGatewayProbePorts` (`network.cpp`: 80, 53, 443, 8080),
  ~30 ms when it answers, and falls back to one bare-IP connect (`1.1.1.1:53`, `NETHEALTH_TIMEOUT_MS` 700 ms).
  Three verdicts: `NET_STACK_OK`, `NET_STACK_WEDGED` (silent) and `NET_NO_SOCKET` (every leg failed in under
  `NET_FAST_FAIL_MS` 50 ms - no socket to allocate, not a silent stack). Only WEDGED acts: a merely offline station
  still gets the patient 15 s then 60 s tail forever.
- **A link reset needs two consecutive WEDGED verdicts** (`NET_WEDGED_CONFIRM`); the first logs `stack looks wedged
  - confirming on the next attempt before a reset` and the ladder takes the next attempt in its cadence.
  `NET_NO_SOCKET` neither resets nor shows LOST (the next attempt's `setDefaults()` closes both audio clients),
  and is promoted to WEDGED after `STREAM_NO_SOCKET_MAX` (3) in a row so a pool held elsewhere still reaches the
  escalation. The counter is a file-static so it survives the task teardown a reset causes.
- **A silent timeout and an exhausted pool are different wedges, and the durations tell them apart.** `gateway FAIL
  1607ms` (4 ports x 400 ms) and `internet TCP FAIL 702ms` (the full bound) are silent timeouts; a pool outage fails
  instantly and reads as `NET_NO_SOCKET` (raising `CONFIG_LWIP_MAX_ACTIVE_TCP` would need a pioarduino
  `custom_sdkconfig`). `heapCanAffordTls(bytes)` (`network.cpp`) is the test that can see a TLS-sized hole: one
  **contiguous** block, which `ESP.getFreeHeap()` and `MIN_MALLOC` cannot express. A never-answering stack is
  identified on the first attempt; the reset lands after the second confirming verdict, ~11 s after the stream is
  lost. The LAN leg stops at the first answer, because a router UI or DNS is frequently not on 80 and a wrong guess
  reads as "gateway silent".
- **Only `NET_STACK_WEDGED` resets**: no link means the Wi-Fi routine owns it, a LAN or internet TCP answer means the
  stack is fine and the host refused, both legs silent while the driver reports connected means WEDGED - and the
  reset follows the second consecutive verdict.
- **One spawner, and a ladder that cannot lose its task.** Everything that starts `retryStreamConnection` - the
  arm gate in `player.loop()`, `WiFiReconnected`, and the self-heal - goes through **`spawnStreamRetry()`**: the
  check-and-claim is a critical section (two callers could win the race and leave a stray task with the handle
  cleared) and the `xTaskCreatePinnedToCore` result is checked, because `player.loop()` sets
  `network.lostPlaying = true` **before** creating the task and nothing else clears it except a fresh Wi-Fi
  reconnect event (a silent failure closed the arm gate until reboot). `ticks()` (the 1 s `Ticker` heartbeat,
  `ctimer.attach(1, ticks)`) self-heals the same way: `lostPlaying` set, no task servicing it, `!beginReconnect` and
  link up -> re-spawn, rate-limited by `STREAM_RETRY_RESPAWN_MS`, escalating to a link reset when the re-spawns
  keep failing. `wifiReconnectionTask` has the same shape: `WiFiLostConnection` and the self-heal in `ticks()` go
  through `spawnWifiReconnect()`, a failed create is logged, and the self-heal retries every
  `WIFI_RECONN_RESPAWN_MS` (5 s) and escalates to `recoveryReboot()` after `WIFI_RECONN_SPAWN_FAIL_MAX` (2). That
  matters because `forceLinkReset()` drops the link while the old stream task's 8 KB stack is still held, so the
  first create can fail on a fragmented heap with `beginReconnect` already true - the AP is only re-found on the
  next disconnect event.
- **A failed user play enters the same ladder.** `Player::_play()` and `playUrl()` call
  `MyNetwork::noteConnectFailure()` when `connecttohost()` fails; it probes first and, only on WEDGED, sets
  `lostPlaying` and takes rung 1 with `forceLinkReset()` - `GOT_IP` then restarts the ladder, which spends 2/3 and
  3/3 before `recoveryReboot()`. The failed station is saved as the resume target first. A played-stream ladder
  probes once per attempt; this entry does the same, one probe per failed press.

### Stream verdicts, the validator and the arm gate
- **A stream verdict is not a slow station.** Both libraries can refuse a URL outright: `setRefuse()` records one
  `streamRefuse_e` verdict (`UNSUPPORTED` - fMP4, encrypted HLS; `NOT_AUDIO` - a page, an API answer, an unknown
  content type; `NO_HEAD` - nothing usable arrived), logs one line naming the detected shape and the URL, and
  stops. `Player::loop()` polls `refuseReason()` once per tick behind a seen-guard. A permanent verdict
  (`UNSUPPORTED`, `NOT_AUDIO`) is **one-shot**: `noteFatalStream()` runs at once (message, one log line, no ladder,
  no `LOST` page) and the pending Radio-Browser click is cancelled. Only `NO_HEAD` is a failed attempt counted by
  the arm gate.
- `AUDIO_ERROR(...)` **is** the `audio_error` callback in both forks, so a library error line would land on the
  display; `AudioHandlers::handleError()` logs and skips `setError` while `refuseReason()` is non-zero, leaving
  "Error connecting" as the only thing the user sees. The sniff (`sniffHead()`, positive signatures only - an
  unusual but working stream is never refused) lives in each library at the HLS `firstBytes` block and at the
  plain-stream point where `f_stream` is set, **not** in `readAudioHeader()` (a live stream never reaches it).
- In `player.cpp`, the arm gate counts consecutive starts that never produced audio (`_startAttempts`, reset by
  10 s of a ring over 4096 bytes, and **not** reset by the ladder's own `resumeLastWebSource()` - that goes through
  `_play()`, which is why `_ladderResume` exists) and gives up after `STREAM_START_MAX_ATTEMPTS` (3);
  `STREAM_START_DEADLINE_MS` (30 s) stops an attempt that delivered nothing at all, because
  `streamDetection()` only runs after the first audio byte. Verdicts and the deadline are suppressed while
  `playlistValidator.active()`. The validator judges by the same rules: `_sawAudio` (a codec decision plus bytes in
  the ring) makes a probe pass, a permanent verdict fails it at once without the retry budget, a probe with no
  evidence waits only to four times `PLAYLIST_VALIDATE_LISTEN_MS`, and `clearRefuse()` empties the verdict between
  probes so nothing outlives the sweep.
- **Why VS1053 depended on this ladder more than I2S.** Both libraries retry a dead stream themselves every 5 s
  (`streamDetection()` -> `connecttohost(m_lastHost)`), but only the VS1053 failure branch erased the host
  (`m_lastHost[0] = '\0'`), turning every later library retry into `connecttohost("")` - a guaranteed failure for
  the rest of the session - while I2S kept the URL and kept retrying. I2S had two independent recovery paths and
  VS1053 had one. The erase is gone and `streamDetection()` returns early when the host is empty or NULL.

### Manual Wi-Fi, the boot marker and instruments
- `captureCurrentAp()` runs at GOT_IP *and* at the end of `MyNetwork::begin()` (the handlers register after the
  boot connect), letting `wifiBeginFast()` reconnect by BSSID/channel with no scan and giving up after
  `WIFI_FAST_ATTEMPTS`, since a moved AP needs the scan and a reset does not. `WIFI_SETTLE_MS` applies only when
  `WiFi.mode()` reports a change, and an empty scan is retried once. `Startup::deferBootStable()` re-stamps the
  countdown while unproven and no-ops once settled.
- **Instruments, all unconditional**: `MAIN_LOOP_STALL_MS` names the worst stage of a slow `loop()`,
  `NVS_SLOW_WRITE_MS` logs a slow NVS commit, `[Heap]` gives internal free **and the largest contiguous block**
  (what a TLS handshake needs), recovery logs under `Network`, and `Telnet::loop()` must never block.
- Three diagnostics for the WebUI's own cost, all under `CORE_MONITOR`: `netserver.begin N ms` (one line for the
  deferred start's total) with `Netserver | begin phase: X at N ms` marks inside it (queue / routes / psram cache /
  webserver.begin / mdns / ota); and `[Core.HWM] [async_tcp] stack HWM: N bytes` on every websocket connect plus
  the final chunk of both upload paths (`handleUpload()`, `filemanager.cpp`'s `onUploadChunk()`), which is the
  reading `CONFIG_ASYNC_TCP_STACK_SIZE` is set against. Note the units it is read in: `netserver.cpp`'s comment
  takes the library default `8192 * 2` as 16 KB (bytes), while `options_overrides.h`'s own comment calls the same
  default 64 KB (words); the byte reading is the one that matches the rest of the tree (see
  [`architecture.md`](architecture.md)), and the header comment is the older of the two.
- Every cadence and threshold above is a macro in `options.h`, **except the connect bound**:
  `m_connectTimeout_ms` / `_ssl` in `src/libraries/I2S_Audio/Audio.h` (1200 ms), separate from
  `CONNECT_HTTP_HTTPS_TIMEOUT`, which doubles as the socket READ timeouts and must stay patient for slow streams.
- **The reload storm is the trigger, and the guard was withdrawn.** A reload opens a new websocket before the old
  closes (22 clients, 3 KB heap); the `MIN_MALLOC` guard in `onWsEvent()` went away because that websocket carries
  every setting to `script.js` (`setupElement`), so a refused client shows the page its defaults and the user
  thinks the radio forgot everything. The loader-side wait was not built.

## `src/core/netserver.h`
- Declares the request enums, websocket/server globals, the `StaticFileCache` class, the `CachedFile` struct and the
  NetServer API; also the embedded pages: `webPageStyle` (the CSS both share, one copy), the
  `emptyfs_head`/`emptyfs_tail` and `emergency_head`/`emergency_tail` pairs `sendServerPage()` streams around
  it, and `index_html`.
- `StaticFileCache` is the PSRAM-backed cache for the static WebUI files listed in `Config::wwwFiles[]`.
  `CachedFile` is the per-file entry: URL path, plain data pointer, gzipped data pointer, content-type.

## `src/core/netserver.cpp`

### Serving, routes and state
- **HTTP sleep queries**: `sleep` is an optional wake-up duration and `after` an independent delay before deep
  sleep (both minutes); an omitted or zero wake duration leaves the timer wake source disabled. The HTTP handler
  folds the two into one comma-encoded `sleep=sfor,after` command and skips the bare `after`.
- Static file serving comes from the PSRAM cache (`StaticFileCache`) - no LittleFS reads during HTTP serving; there
  is a fallback to LittleFS for dynamic files not in the cache (`searchresults.json`, `curated.json`, etc.).
  `handleNotFound` checks the PSRAM cache first for GET requests; cache-busting `?v=` stripping was removed
  (`max-age=60` handles freshness). `handleIndex` serves `player.html` from the PSRAM cache for `GET /`.
  `fileCache.loadAll()` runs in `begin()` before `webserver.begin()`; `invalidateCache()` is exposed for
  `utility.cpp` runtime updates; all cached static files get `Cache-Control: max-age=60`.
- `/settings.html` and `/ir.html` are answered with `index_html` (the shell) by `handleNotFound`; the page's own
  fragment (`options.html`, `irrecord.html`) comes from the PSRAM cache when `script.js` injects it. There is no
  `/update.html` any more: the firmware upload, the online update and the WebUI-files uploader all live in
  `options.html`'s Update row.
- **`/uploader` is the WebUI-files page** (formerly `/webboard`) and takes WebUI files ONLY: the GET streams the
  embedded uploader page, which is also what `handleIndex` serves at `/` while `!config.wwwFilesExist`; the POST
  stores every file through `handleUpload()`'s else-branch into `/www/<filename>`, no filename special-cased, so
  the page can never write `/data` or run `cleanPlaylist()` on a half-installed device. The page gzips everything
  it sends (see webui.md), so the files arrive as `/www/<name>.gz`; `handleUpload()` strips that suffix before
  `invalidateCache()`, because the PSRAM cache key comes from `wwwFiles[]` (`/name`). The playlist and Wi-Fi
  CSVs come in through `POST /upload` (`plfile` / `wifile`) instead: the upload lands in `TMP_PATH` and
  `NetServer::loop()`'s `importRequest` switch calls `Utility::importPlaylist()` / `Utility::importWifi()` - the
  playlist path removes both index files, calls `cleanPlaylist()`, and `PLAYLISTSAVED` reindexes and reloads the
  player. The two POST routes beside `/uploader` (the `!wwwFilesExist` reboot and the plain redirect) carry the
  same name, and `/variables.js` sends it as `formAction` once connected with WebUI files present. The
  `!wwwFilesExist` POST end is also where a manual rescue is accepted: if `utility.verifyLittleFS()` passes once
  the upload is in, it sets `wwwFilesExist` and calls `startup.writeVersionMarker()` before the redirect and
  restart, or the next boot would take the version-mismatch branch and wipe the upload back to a failed download.
- **Captive-portal probes redirect to `/`** (`/hotspot-detect.html`, `/library/test/success.html`,
  `/generate_204`, `/gen_204`, `/ncsi.txt`, `/connecttest.txt` and Windows' portal tab `/redirect`): in AP mode
  the wildcard DNS (`dnsServer->start(53, "*", WiFi.softAPIP())`) hands every host name to the device, and the
  302 where a probe expects its 200/204 is what makes the OS declare a captive portal. Windows then opens its
  own `http://www.msftconnecttest.com/redirect` in the browser, which now lands on the WebUI instead of a 404;
  Android only raises its "Sign in to Wi-Fi network" notification.
- **`/generatorurl.js` is the WebUI's Generator Link**, served by `handleNotFound` beside `/variables.js`:
  `var generatorUrl="<GENERATOR_URL>";`. Unlike every other dynamic js file it builds no `char buf[N]` - the body
  is one literal concatenated by the compiler, so a 1-2 KB link (up to whatever `options.h` allows) has no buffer
  and costs no RAM. `options.h` defaults the macro to `""`; `script.js`'s `/settings.html` branch fetches the file
  through `loadGeneratorLink()` without gating the page init on it, and `showGeneratorLink()` in `script2.js`
  fills every `.generator-link` anchor and unhides it only for a non-empty value - so a build without the define,
  or a failed fetch, leaves it hidden.
- **`hasOtaSlot()` gates the firmware row.** `esp_ota_get_next_update_partition(NULL)` must be non-null and not
  the running partition (a single-slot table can wrap to it); `GetActive` sends `group_ota` or `hide_group_ota`
  from that probe, and `group_update` (auto-update on boot) now needs it too. A one-app scheme such as
  `builds/partitions/ehradio_4MB.csv` has no slot, so every `Update` path fails there; `/update` and
  `startOnlineUpdate()` refuse up front with a readable message instead of `NO_PARTITION`.
- **The version check is not the OTA.** `CHECKUPDATEURL` / `VERSIONSTRING` / `CHECKUPDATEURL_TIME` are defined in
  every build; `checkForOnlineUpdate()` and the `/onlineupdatecheck` route sit behind `CHECKUPDATEURL` and refuse
  while `checkForUpdates` and `autoupdate` are both off, whereas `/onlineupdatestart`, `startOnlineUpdate()` and
  `UPDATEURL` stay behind `ENABLE_OTA_UPDATES`. A successful check also stores `netserver.newVersion` /
  `newVersionAvailable`, so a later page load agrees with the websocket answer. `GETSYSTEM` carries
  `checkforupdates` and `/variables.js` carries `newVerVersion` beside `newVerAvailable` (escaped, 32-byte cap -
  it is remote text).
- **`onlineUpdCapable` asks the partition table too.** `/variables.js` reports it only with `UPDATEURL` *and*
  `hasOtaSlot()`: a 4 MB board flashed with `ENABLE_OTA_UPDATES` has the define but no second app slot, so it
  takes the non-OTA shape instead of offering a button that `startOnlineUpdate()` would refuse. `group_update`
  (the Auto Update on Boot row) now means `hasOtaSlot() && config.store.checkForUpdates` inside the `UPDATEURL`
  guard: **one token per row**, because the `act` tokens are OR-ed by class (`group_x` only removes `hidden`), so
  a second class could never AND with the first - and with no `UPDATEURL` no token is sent at all, so a stored
  `chkupdates=1` cannot bring the row back. `checkforupdates` requests `GETACTIVE` so the row follows the
  checkbox without a reload.
- **`GET /logo.svg` and `GET /icon.png` are PROGMEM, not files.** `src/core/webimages.h` holds the two
  always-static images (logo gzipped 5,377 -> 2,642 B, icon 689 B raw - gzip made it 14 bytes larger) and
  `handleNotFound` answers both before the PSRAM cache lookup, so they work with no WebUI files and no network.
  They are gone from `data/www/` and from `Config::wwwFiles[]` (cache manifest, prune whitelist and
  required-files list all shrink together); `pruneKeep()` deletes the stale `/www` copies on the next version
  change. Regenerate with `gzip -9 -n data/www/logo.svg` plus a hex dump - without `-n` the timestamp changes the
  bytes on every run.
- **The WebUI debug view is `/settings.html?debug=1`**, an unlinked URL. `script.js` sets `webuiDebugPage` from the
  query; after every `GETACTIVE` frame and once at page init, `unhideAllGroups()` removes `hidden` from every
  element with a class starting `group_`. `hide_group_*` tokens still run first and the sweep overrides them, so a
  later `GETACTIVE` cannot re-hide a row. Rows hidden by their own JS rule (weather language/key, `mqttsettings`,
  danger-zone confirmations) are not touched, and the ordinary page is unchanged because the flag is absent.
- Websocket command parsing and outbound updates, the state request queue (`GETSYSTEM`, `GETSCREEN`, `GETLOCALE`,
  etc.), IR websocket helpers `irToWs()` (protocol + code) and `irValsToWs()` (the active button's 3 codes through
  `config.irCodes()`), online update check/start tasks, and radio-browser search/curated task management.
- **The outbound queue (`nsQueue`, 64 entries) drains up to 16 requests per pass**, and a request that reads a file
  (`PLAYLIST`, `PLAYLISTSAVED`, `GETINDEX`, `ARTWORK`) ends the pass, so one pass never becomes 16 card reads. One per
  pass could not keep up with the loop task's 1 ms cadence: a page load plus the periodic telemetry filled the queue
  and every sender then waited `NSQ_SEND_DELAY` (300 ms) per send - the reported `nsQueue overflow, dropped req=7`
  and dead WebUI. `requestOnChange()` keeps that 300 ms wait for user-initiated requests; **`requestOnChangeDrop()`**
  is the non-blocking variant for periodic telemetry (`NRSSI` and `SDPOS` in `network.ticks()`), which drops when the
  queue is full instead of blocking its caller and logs at most once per `NSQ_DROP_LOG_INTERVAL` (5 s).
- **`startLoopTask()` is checked and self-healing.** It returns bool, is idempotent on `nsTaskHandle`, and on a
  failed create logs `ERRORLOG` with the free heap and the largest internal block and sets `loopTaskMissing()`;
  `Startup::loop()` then retries it from the main loop every 5 s. Without this task nothing drains `nsQueue`, so the
  failure used to be silent until the first overflow line.
- **Chunked file responses (`chunkedHtmlPage`) carry their own path and mount per response** (captured in the
  filler; there is no shared buffer). The file is probed before the headers are sent: an unopenable file answers
  **404** with one `Netserver` log line naming the path and mount, instead of the old 200 with an empty body. The
  filler returns the real `read()` count, and `index >= filesize` ends the response rather than underflowing.
  **A card-backed response feeds the watchdog once per chunk** (`sdFeedWatchdog()` when the path is
  `PLAYLIST_SD_PATH`): the filler runs in AsyncTCP's task, which is subscribed to the TWDT, and a card read there
  must feed it or a slow or remounting card aborts the device instead of merely delaying the download.
- **A mode switch never runs on the queue task.** `CHANGEMODE` spawns a one-shot `modeChange` task (8 KB,
  `LOW_TASK_PRIORITY`, `NETWORK_CORE`) because `Config::changeMode()` mounts/unmounts and may walk the card to
  index it - on the netserver task that silences every outbound frame for the whole walk. The `mode` command
  queues `CHANGEMODE` the way `newmode` does, instead of calling `changeMode()` in the AsyncTCP task.
  `changeMode()` queues `GETINDEX` alone (no separate `PLAYLISTREADY`), because `GETINDEX` ends with
  `PLAYLISTREADY` after `GETPLAYERMODE`, so the page sees the mode before the unlock.
  **One switch at a time**: `launchModeChangeTask()` claims a flag in a critical section and ignores (with a log
  line) a `CHANGEMODE` arriving while one is in flight - two would both mount the card, both index it and both
  write `play_mode`. The page is not left guessing: the running `changeMode()` ends by broadcasting the mode.
- `/search` handles exact-match-first preview/add; an unmatched preview uses the same direct-URL playback path as
  `playurl` instead of a mutating playlist scan. Logging for search/curated/playback/radio-browser-click/update/
  not-found paths goes through `FUNCTIONLOG`.
- `/visuals.json` is **built at request time** from one static `{ id, label, needsPcm }` table, so the WebUI select
  can only offer what the build can draw: waveform and Lissajous are omitted on a VS1053 (they need PCM); the ids
  are `vuStyle_e`, the same numbers as `vustyle=<n>` and `GETSCREEN`. There is deliberately no box-based filtering.
- **`PLVALIDATE`** (`requestType_e`) carries the Playlist Validator's progress: start/count, one `{i, r}` per
  station, then done (`src/core/playlistvalidator.cpp`).
- **`MUTESTATE`** (`requestType_e`; not `MUTE`, which `icons.h` owns) carries
  `{"payload":[{"id":"mutebutton","value":0|1}]}` from `player.isMuted()`. It is queued when `NetServer::loop()`
  sees the state differ from `_muteSeen` (one place covering every writer of `Player::_muted`) and sent to a client
  as it connects; the `getmute` command also answers it on demand because the player page sends it after
  `player.html` is injected (the connect-time message arrives before the markup exists).
- **RSSI and battery payloads**: the RSSI payload carries the raw dBm (`rssi`, kept for the bars' tooltip) and
  the bar count (`rssibars`, from `rssiLevel()`), so the WebUI holds no scale. `GETBATTERY` sends
  `volt: NmV, percentage: N%`; while `widgetsEditorEnabled` is on it synthesises that at a flat 50% with voltage
  interpolated across the presence window, so the row can be laid out with no battery fitted
  (`BATTERY_FORCE_DISPLAY` was removed for it).
- **`GETSCREEN`** also carries `invtitle`, `layout`, `theme` and `vustyle` for the WebUI dropdown state.
  **`GETSCREENSAVER`** is the Screensaver category's own payload: `scre`..`scrpeak` plus `scrtimer` and
  `scrtimeout`; `GETSCREEN` keeps only the Screen values and `script.js` requests both on page load.
  `getscreensaver` is blocked for HTTP/MQTT/Telnet like the other getters and is in the playlist-validator
  passthrough whitelist.
- Virtual endpoints `/themes.json` and `/layouts.json` serve dropdown data from PROGMEM arrays; `/visuals.json` is
  the first *runtime* one and the WebUI loads it through `loadVisuals()` + `populateNamedDropdown('vustyle', data)`.
- **`GETACTIVE` carries `group_tft` on the TFT class** (`#if defined(DSP_TFT)`, the same guard the theme routes
  use). The options page's editor button carries it on the two label divs that make its wording, so the button
  reads "Theme Editor & Layout Editor" where emitted and "Layout Editor" alone on a mono build. The token is inside
  the `network.status == CONNECTED` block like every other display group, so in SoftAP the editor link is not
  offered. (`group_tft` is a deliberate reuse: the old token was deleted in the font-overhaul round.)
- `/ready` returns `{"ready":true}` only when `netserver.bootReady` is true, the required web files exist, and the
  network state is stable (`CONNECTED` + `WL_CONNECTED`, or `SDREADY`).
- OTA start/end/error callbacks and OTA progress use `FUNCTIONLOG` (line-oriented output, no raw `\r` streaming).
- Coupling: uses `cmd.exec(...)` from `commandhandler`; emits JSON consumed by `data/www/script.js`.

### Theme editor API (`handleNotFound()`, `#if defined(DSP_TFT) || DBGWUI`)
- Eight routes serve `/editor.html` and nothing else links to them:
  `GET /theme-elements.json` (one object per element - key and label - in table order),
  `GET /themeall.json` (every id, empty slots included, because the source dropdown must offer them; an empty
  string for an empty slot), `GET /themeactive.json`, `GET /themedata.json?id=N`, `GET /xtheme.json?slot=N` (as
  `ehRadioTheme-<name>.json`), `GET /xthemeall.json` (every filled slot in order, as
  `ehRadioThemes-Backup.json`), `POST /xtheme` (`action=save|delete`) and `POST /themeapply`.
- The theme travels as ONE `data=` field holding the same document the slot files use, so `themeParseTheme()` is
  the only parser and there is no second shape; for the same reason **Save is also the import** (the export writes
  what a save would have written). `POST /xtheme` also takes an optional **`use=0`**, which writes and installs
  the slot *without* selecting it - the page's bulk import uses it, because ten sequential saves would leave the
  device on the last imported theme.
- **`themeapply` previews and writes nothing; `xtheme action=save` commits.** The preview parses into
  `themeStaging()` and queues `THEMEPREVIEW`, and the display task takes the staged colours from there - no file,
  no NVS, no `themeId`. The page sends it on a debounce as you edit (the whole of the "live" behaviour, with no
  control of its own). Save writes the slot, sets `themeId`, persists it and calls `display.applyTheme()` - the
  ordinary path the WebUI dropdown uses - so the panel shows it and `options.html` agrees; it also resets the
  pre-sleep countdown like any theme change. Delete is the other NVS write: when the slot being removed is in use,
  `themeId` falls back to 0 and is persisted. `GET /themes.json` picks up a save or delete by itself:
  `Display::getThemeListJson()` rebuilds when the registry's generation has moved.
- `/themeall.json` sends an empty string for an empty slot, not a label: the editor's two dropdowns describe the
  same slot differently (source vs target), so decoration is the page's job. `/themes.json`, which the options page
  uses, instead omits empty slots entirely.
- The routes sit outside the WebUI's `group_*` conventions on purpose and only the page consumes them (the options
  page's Danger Zone links to `/editor.html` but calls none of these). The two exports exist because the slot files
  are the only copy of a custom theme and a LittleFS reflash takes all ten with it.

### Layout editor API (`#ifndef DUMMYDISPLAY`)
- `GET /layout-elements.json` (the groups plus one object per `LayoutData` field - key, label, type, group, flags
  and its own cells), `GET /layoutall.json` (every id, `""` for an empty slot), `GET /layoutactive.json` (the
  layout in use plus the runtime-only `widgetsEditor` switch, which therefore has to come back with the layout),
  `GET /layoutdata.json?id=N`, `POST /layoutapply`, `POST /editorwidgets` (`on=0|1`), `POST /xlayout`
  (`action=save|delete`, same optional `use=0`), `GET /xlayout.json?slot=N` as `ehRadioLayout-<name>.json`,
  `GET /xlayoutall.json` as `ehRadioLayouts-Backup.json`, plus `GET /conf.js` - the build's conf constants and the
  two flags the page hides its halves with.
- The guard differs from the theme half on purpose: a layout is a set of pixel positions rather than a palette, so
  an OLED uses it too; only a build with no display is out, which is where `layoutregistry.cpp` compiles nothing.
- A save or an apply is refused when the document names another panel size (`"screen"` against
  `DSP_WIDTH`x`DSP_HEIGHT`) or when a `CONF_REQUIRED` field is empty; a widget merely off the panel edge is
  accepted, because only the page can judge whether that was deliberate.

### The heap gate and the radio-browser click
- Radio-browser click reporting holds the queued click while the startup services are pending instead of letting
  the heap check drop it: `processRadioBrowserClick()` leaves `clickDelayActive` set and re-tests every pass, capped
  at `RADIO_BROWSER_SEND_CLICK_DELAY + rbClickServicesWaitMs` (60 s, the same protection
  `Mqtt::servicesWaitLimitMs` gives its re-apply). The click is still dropped outright while the card is off limits
  (`PM_SDCARD`, or the SD File Manager).
- **The gate is the contiguous block, and nothing else.** The spawn is dropped - not held - when
  `heapCanAffordTls(rbClickTlsMinBlock)` (40 KB contiguous, the `ESPFILEUPDATER_MIN_HEAP_FOR_SSL` figure) says the
  handshake cannot fit; the log carries both numbers. The old `ESP.getFreeHeap() <= MIN_MALLOC` test (24 KB of
  *total* free) could not answer a contiguity question. There is deliberately no time window: a 30 s "WebUI quiet"
  hold expired too late for a page load at 30.5 s and too early for one at 29 s, and delayed a played-station
  statistic; the block check is the real protection and costs nothing when the heap is healthy.
