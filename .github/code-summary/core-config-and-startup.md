> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## Core Folder Per-File Map (`src/core`)

### Module Convention
- `src/core/` modules follow the **class + global instance** pattern: the header declares `class Foo` with the
  public interface and private members/methods, the `.cpp` defines the `Foo::` methods and the single `Foo foo;`,
  and the header provides `extern Foo foo;` so callers use `foo.method()`.
- Hardware-conditional modules use a real class in the `#if` branch and a no-op stub in `#else`; the `extern`
  declaration goes after the guard.
- **C-style free-function modules are not acceptable in `src/core/`.**

### Naming Style
- **camelCase** for all identifiers (private members, locals, methods, file-scope `static const`); no
  underscore-prefixed names.
- Public API methods use verb-noun camelCase (`init()`, `getStatus()`, `setEncAcceleration()`).
- `ALL_CAPS` applies only to `#define` macros and hardware pin constants from the config cascade.

## `src/core/common.h`
- Shared enums and structs used across modules (display modes, requests, control events). Imported by display,
  controls and command paths.

## `src/core/options.h`
- Cascade and `options.h` details: see [`build-and-config.md`](build-and-config.md).
- `DSP_INVERT_TITLE` was removed in favour of runtime `config.store.inverttitle`; `DSP_TFT` (in `dspcore.h`, for
  all TFT models) gates colour-theme reloading (monochrome displays skip it).
- VU tunables live here: `VU_REFRESH_MS`, `VU_FADE_MS`, `VU_PEAK_FREEZE_MS`, `VU_PEAK_FADE_DIV`,
  `VU_PEAK_THICKNESS_MILLI`, `VU_SPECTRUM_MIN_PX`, `VU_SPECTRUM_SPACE_PX`, `VU_SPECTRUM_DB_FLOOR`,
  `VU_SPECTRUM_MAX_CHANNELS`, `VU_HISTORY_MIN_PX`, `VU_CAPTURE_SAMPLES`, `VU_DUTY_FACTOR`, `VU_STYLE_DEFAULT`.
  `VU_CAPTURE_SAMPLES` must stay a power of two (rolling window = FFT size); `VU_REFRESH_MS` is a floor on the
  redraw interval (a ceiling on frame rate); `VU_DUTY_FACTOR` stretches it by the measured draw cost (see the VU
  Widget Rendering section in [`display-vu-and-fixes.md`](display-vu-and-fixes.md)).

## `src/core/config.h`
- Defines the persistent struct `config_t store`, station/theme structs, the config API and the LittleFS
  path/data-file constants. `Config::keyMap` controls the Preferences key mapping.
- `theme_t`: no `theme.heap` (runtime input rendering uses `theme.buffer`); fields `uint8_t themeId`,
  `bool inverttitle`; no `color565()`. Screensaver clock palette fields (`clockss`, `clockbgss`, `secondsss`,
  `dowss`, `datess`) make screensaver clock/date colours independent of PLAYER mode. Glow backdrops `clockbg` and
  `digitbg` are `uint16_t` directly after their own ink (`clock`, `digit`) in the same order in `ThemeData` - that
  order is what keeps the `memcpy` sound.
- `station_t`'s `name`/`url`/`title` are sized by `STATION_FIELD_LENGTH` (170, `config.h`); RAM-only, not
  NVS-stored. `BUFLEN` is retired - use `STATION_FIELD_LENGTH` for station metadata buffers. `SD_PATH_LENGTH`
  (256, `sdmanager.h`) is for SD paths that may exceed 170.
- **Go-tos**: eight optional GPIO buttons that store and replay a station URL. `char goto1..goto8[STATION_FIELD_LENGTH]`
  in `config_t`, NVS keys `goto1`..`goto8` via `keyMap`, `GOTO_COUNT` (8) read by the control ids, netserver frames
  and the WebUI loop. `BTN_GOTO1_URL`..`BTN_GOTO8_URL` (`options.h`) are struct initialisers, so a flashed default
  applies only while NVS holds no `gotoN`. `Config::gotoUrl(slot)` is 1-based and answers `nullptr` for an empty
  or out-of-range slot; `setGotoUrl()` clears on `""` and refuses anything not HTTP(S) or at least
  `STATION_FIELD_LENGTH` bytes; `Config::gotoField(slot)` is the one 1-based name-to-field map. Cost: 1360 bytes
  static RAM and about nine NVS entries per filled key.
  - `GETGOTOS` sends **one frame per slot** (the shared 512-byte `wsbuf` cannot hold eight 170-byte URLs):
    `{"gotoN":"<url>"}`, which `setupElement()` fills because the field is `type="text"`. The options page applies
    with a button rather than `data-command` on the inputs (that handler sends on every keystroke and each send is
    an NVS write).
  - A store pushes three things: the log line, `display.putRequest(GOTOSAVED, slot)` and
    `netserver.requestOnChange(GETGOTO, 0, slot)`; `nsRequestParams_t` carries `slot`. A full `GETGOTOS` sweep is
    not used there because the page may hold an edited-but-unapplied URL in another slot.
  - **Reset** restores all eight from `gotoDefault[]` (the `BTN_GOTOn_URL` macros in `config.cpp`): non-empty
    restores, empty **clears**; only changed slots are pushed with `GETGOTO`. `setDefaults()` deliberately does
    not blank them - it also runs on a magic-mismatch boot, where the struct initialisers are the flashed
    defaults, so a clear would throw them away for the session.
- **IR store**: `struct irstore_t`, one `uint64_t[3]` per button (`power`, `mute`, `up`, `down`, `prev`, `next`,
  `play`, `mode`, `hash`, `n0`..`n9`), persisted in its own NVS namespace `ehradioir` through a dedicated key map
  in `config.cpp`; addressed by name, never by array position; the old positional `ircodes_t` blob is gone.
  Defaults come from the `IR_BUTTON_*` macros (`options.h` 0 fallbacks, `myoptions.h` values) in the `def` column
  of `irKeyMap[]`: because `loadIR()` memsets the store before reading, they are seeded into slot 0 and persisted
  in the same session, only in the magic-mismatch branch. A store carrying `IR_MAGIC` is the user's own and is
  never overwritten; `0` means no default (the empty-slot sentinel of `clearIR()`/`clearDuplicateIR()`).
- `Config::saveValue(...)` has two overloads only: `saveValue(T* field, const T& value)` and
  `saveValue(char* field, const char* value)`. The legacy `commit`, `force` and `size_t N` parameters are removed.
  String saves normalise into a zero-filled fixed buffer before compare/write (no read past short sources); both
  share one write-if-changed path (`missing key` OR `size mismatch` OR `content changed`) before `prefs.putBytes`.
  Saves log telnet+serial by key name, masking `mqttpass` and `weatherkey` as `*`.
- `lastStationUrl` is a separate RAM-backed resume buffer, intentionally not in `config_t`/Preferences;
  persisted to `/data/laststation.url` through a dedicated debounce path because previews and direct URLs change
  more often than prefs.
- `config.store.dspon` is RAM-only runtime state and deliberately **not** in `keyMap`: the display must be on
  after power-on, so a persisted blank would present as a bricked device. It is reported through `GETSCREEN` and
  drives the MQTT off-state token from the live value only; `deleteOldKeys()` also drops its former persisted key.
- `Config::vuSourceWanted()` is the one gate the audio libraries use to decide whether to compute VU/sample data:
  `(store.vumeter && !isScreensaver) || (isScreensaver && store.screensaverVU)`. Awake, the player page's setting
  decides; asleep, only the screensaver meter's own option does - gating on `store.vumeter` alone made the
  screensaver meter read zero. Reads the volatile `isScreensaver` once.

## `src/core/config.cpp`
- Persistent storage, defaults and hardware bootstrap centre. Responsibilities: load/validate Preferences
  (`cfgset` marker), defaults/init, LittleFS mount and Config-owned required-file checks, version marker
  (`/data/ehradio.ver`), the debounced resume hint (`/data/laststation.url`), playlist-mode initialization and
  file-presence checks, canonical asset allowlists (`Config::wwwFiles[]`, `Config::dataFiles[]`), reset section
  handlers (`defaultSettings(...)`), and the `ehradioir` store helpers (`loadIR()`, `saveIR()`, `irCodes()`,
  `clearIR()`, `clearDuplicateIR()`, `irButtonByName()`, `irButtonCount()`, `irButtonKey()`, `irAction()`).
- **The two asset keep-lists hold bare basenames, and a new asset is a two-place edit.** `Config::wwwFiles[]` is
  at once the PSRAM cache manifest, the `/www` prune whitelist and the list `verifyLittleFS()` requires *in full*
  (exact set match - a file added here must reach every device or the check runs the repair path).
  `Config::dataFiles[]` holds the optional `/data` files and only feeds `pruneLittleFS()`, so it may name a file
  that does not exist; `THEME_SLOT_FILES` and `LAYOUT_SLOT_FILES` add the ten `xtheme1..10.json` and ten
  `layout1..10.json` slots there so cleanup does not delete them, and `"rb_srvrs.json"` is listed now that the
  services task rebuilds it at `/data/rb_srvrs.json` (it is no longer a WebUI file). Both compare basenames,
  never paths.
- **`loadTheme()` resolves through the theme registry, not the compiled table, and tolerates an unresolved id.**
  It runs from `_initHW()` before LittleFS is mounted, so a custom id cannot be judged yet
  (`src/displays/themeregistry.*`); `Startup::checkLittleFSandVer()` calls it again once the slot files are read
  and **persists the correction when the resolved id differs** - that write stops a stale id coming back to life
  when a slot is later refilled. It must happen there, not inside `loadTheme()`, whose early call would forget a
  good custom theme on every boot. `loadTheme()` copies
  `memcpy_P(&theme, &_themes[config.store.themeId], sizeof(ThemeData))`; compile-time `COLOR_*` are no longer
  used, and `applyInvertTitle()` moved to Display.
- **SPI bus init**: `Config::init()` calls `SPI.begin(SPIA_SCK, SPIA_MISO, SPIA_MOSI)` only when `SPIA_SCK` is
  defined and `!= 255`, and `SPIB.begin(...)` likewise; I2C-only builds skip SPI entirely. Both run before
  `_initHW()`, `display.init()` and `player.init()`. `SPIClass SPIB(SPI_BUS_SECONDARY)` is file-scope in
  `config.cpp`, extern in `config.h`.
- **Bus A is ended and re-begun after bus B starts** (two-bus builds). Starting the second host on core 3.x
  leaves the first unable to transfer: `spiTransaction()` completes but `cmd.usr` never clears, spinning forever
  with no panic and no log. `SPIClass::begin()` cannot repair it (it returns at once once its handle is set), so
  `Config::init()` re-begins bus A; `SDManager::_mount()` re-begins its own bus for the same reason. Every SPI
  display driver (`Adafruit_SPITFT`, `SSD1322`, `ILI9486_SPI`) has the same no-op `begin()` and is exposed the
  same way, which is why the fix lives here and not in a driver.
- **A safe-mode boot deliberately delays 1 s before anything else**: `setup()` holds
  `if (!config.store.bootStableMarker) delay(1000)`, then `bootInfo` (~196 ms at 115200) - the early stage
  measures ~1586 ms in safe mode against ~590 ms settled, and the NVS path itself (~412 ms) needs no optimisation.
  `bootStableMarker` is set `BOOT_STABLE_TIME` after the WebUI comes up, so rebooting before that puts the next
  boot into safe mode.
- **`bootInfo()` ends with an NVS free-space line in KB**: `nvs_get_stats()` gives `used`, `free` and `total`
  entries (each 32 bytes, hence the `* 5 / 16` tenths-of-a-KB arithmetic). The per-namespace counts were dropped:
  `nvs_get_used_entry_count()` covers only `ehradio` and `ehradioir` (~181 of 340) while the rest is the SDK's
  WiFi namespaces, so the figures could never reconcile with the totals.
- **SD-specific behaviour**: `_initHW()` configures `SD_CARD_DETECT_PIN` as `INPUT_PULLUP` when available;
  `initPlaylistMode()` short-circuits to `PM_WEB` without calling `sdman.start()` when the pin reports the slot
  empty during an SD boot; `changeMode()` short-circuits SD mode switches the same way, avoiding the SPI retry
  path when the slot is empty.
- **SD Offline Mode is a session, not a stored mode.** `_sdOfflineSession` (RAM only, never in `store`) is raised
  in `Config::init()` from the one-shot `store.SDoffline` flag and by `Config::beginOfflineSdSession()` from
  `Controls::checkButtonsHeldOnBoot()`. While it is set, `getMode()` answers `PM_SDCARD`, `syncSDFS()` points at
  `sdman`, and `initPlaylistMode()` skips its `play_mode` save. None of the three offline entry points (hold at
  boot, the AP/LOST switch in `changeMode()`, the centre button on that screen) writes `playmode` to NVS, so the
  next normal boot returns to the stored mode. Boot code must read `getMode()`, never `store.play_mode` - the two
  differ for exactly that session.
- **A held button is an offline-mode trigger, found from the button tables rather than a second list.**
  `checkButtonsHeldOnBoot()` walks `buttonPin[]`/`buttonPullup[]` (the tables `button[]` is built from) and looks
  up `SDOFFLINE_BTN` in those same tables, so a named button keeps its pullup while a bare GPIO falls back to
  `SDOFFLINE_BTN_ACTIVE_LOW`/`SDOFFLINE_BTN_PULLUP` (both defaulted in `options.h`). The raw-GPIO case is the
  only one that raises `gpioheld` (for its distinct log line); everything else counts as `held`.
- Coupling: almost every module reads/writes through `config`.

## `src/core/startup.h` / `startup.cpp`
- Boot-only orchestration module (`Startup startup;`).
- **`loop()` is also where the WebUI starts, and the three service states decide it.** The condition is at the
  very top of `loop()`:
  `!netserver.isListening() && !webBringUpActive && network.status == CONNECTED && (_services != SVC_WILL_RUN || cardInUse())`
  - above its `_bootStablePending` early return, which is why it cannot live at the end of `setup()`.
  - Waiting only for `SVC_DONE` would leave **SD mode with no WebUI**: `SVC_WILL_RUN` means the task was created
    and parks in `while (cardInUse())`, the very time the WebUI is needed; `SVC_NONE` is the opposite trap - no
    WiFi, no `UPDATEURL` or missing web files means no services are coming.
  - `begin()` creates a fresh queue on every call, so `isListening()` keeps the trigger idempotent; the trigger
    sends `NEWIP` so the footer ADDRESS lands with the server (the mode mark is already on that line).
- **The trigger only spawns the task; `bringUpWebServer()` does the work.** `begin()` + `startLoopTask()` +
  `NEWIP` run on `webBringUpTask` (one-shot, `WEB_BRINGUP_TASK_STACK_SIZE`, `NETWORK_CORE`) because on the loop
  they cost 1763 ms of stall and take the audio refill with them. `webBringUpActive` covers spawning to
  listening and is cleared by the task; if the create fails the work runs inline and says so.
- **`SVC_DONE` is set the moment the last download returns**, clearing `_servicesBusy`; there is no settle delay
  (`STARTUP_ASYNC_SERVICES_DELAY` is gone). `_servicesBusy` brackets exactly the downloads, holding off the MQTT
  apply and the VU startup throttle.
- **Boot stability is proved by the WebUI coming up, not by the services finishing.** `_webUpMs` is stamped the
  first time `loop()` sees `netserver.isListening()` true and the marker is set `BOOT_STABLE_TIME` later ("10 s
  after the WebUI came up"). The services are not consulted: the earlier designs could set the marker before
  `netserver.begin()` finished, and the first page load is the largest allocation burst in the session. The stamp
  in `loop()` covers every path (the deferred bring-up sets `listening` inside `begin()`; the AP/soft-AP and
  SD-offline paths call `netserver.begin()` from `setup()`). `deferBootStable()` (from `network.cpp` on a stream
  or WiFi loss, or a reconnect inside the boot window) restarts the countdown, or clears the stamp if the server
  is not up, so the proof restarts when the WebUI does. This is also what lets **SD mode survive a restart**: its
  services stay parked while the WebUI comes up.
- **SD offline still never calls `checkSafeMode()`** (`network.offlineMode || config.store.SDoffline`), so
  `_bootStablePending` stays false and the marker is untouched. That expression is the only thing deciding the
  offline boot; the session's SD mode comes from `Config::_sdOfflineSession`, set before `setup()` reads
  `offlineBoot` and clears `SDoffline`. Nothing on that path stores `play_mode`.
- **The startup services are not the peak risk; the WebUI's first page load is.** The three sequential downloads
  each take ~21 KB transiently and hand it back (143520 free before, 122544 during the first handshake, 131712
  after, 140844 after the settle). The first page load took a boot from 140844 to **9 KB free with a 2 KB largest
  block** - no handshake, no 8 KB stack and no response String can be allocated and the stream cannot be re-read.
  That is why bring-up runs off the main loop and the radio-browser click yields to it.
- **Two accessors publish the state**: `servicesBusy()` is true only inside the task body (the VU limiter and
  `mqtt.cpp` want exactly that), while `servicesPending()` is `SVC_WILL_RUN` and covers the park and the
  countdown - the wider one is what to hold other jobs back with (`netserver.cpp` holds its radio-browser click on
  it and again for the WebUI's quiet window, dropping it when `heapCanAffordTls()` finds no contiguous block).
- **Startup-time helpers** previously mixed into `config.cpp`:
  - `checkLittleFSandVer()` - boot-time version marker and required LittleFS/WebUI file verification (the
    verification itself lives in `Utility::verifyLittleFS()`, below).
  - **The partition-size lookup penalty belonged to SPIFFS and is gone.** Under SPIFFS a missing-name probe cost
    ~187 ms on the 3.38 MB partition vs ~87 ms on 1.5 MB, mount 229→103 ms, `netserver.begin()` cache 797→382 ms;
    LittleFS proves a name by walking directory entries and mounts from a superblock, neither scaling with
    partition size (mount 229→27 ms). **Partition-table choice is no longer a filesystem-speed decision.** Size
    still governs free-block headroom and wear rotation (1.5 MB ~384 blocks of 4 KB, 3.38 MB ~864) and room for
    the ~300 KB peak (`code-issues.md` section 3.2). The only size-sensitive call left is space accounting
    (`usedBytes()`/`totalBytes()` traverse the filesystem) - measure rather than assume.
  - **Web-file verification is one listing pass, not N lookups.** `Utility::verifyLittleFS()` lists `/www` once,
    matching each listed name against `Config::wwwFiles` and storing only two bitmasks (plain seen, `.gz` seen).
    Its single write removes a plain file whose `.gz` twin exists. It replaced two identical per-file probe loops
    (`requiredWebFilesExist()` in `startup.cpp` and `Config::_wwwFilesExist()`) that cost **7.48 s of a 23.2 s
    boot** (33 lookups each, run twice); `config.wwwFilesExist` is computed once there and reused by
    `initPlaylistMode()`.
  - **The filesystem is LittleFS; four differences from SPIFFS are load-bearing**:
    - **The partition's Name and SubType are both `littlefs`** (0x83). `FS_PARTITION_LABEL` /
      `FS_MOUNT_POINT` (`config.h`) are passed explicitly to `LittleFS.begin()` (the Arduino default is still
      `spiffs`), so mounting matches on the *label* and the subtype is invisible to it. It is not invisible to
      `Update.begin(size, U_SPIFFS)`, which searches for SubType `spiffs` (0x82), finds nothing and reports
      `NO_PARTITION` - the reason the manual `littlefs.bin` upload was removed from the WebUI; WebUI files
      arrive through the online updater or `POST /uploader` instead.
    - **Directories are real, so `/www` and `/data` must exist.** `checkLittleFSandVer()` calls
      `LittleFS.mkdir("/www")` and `mkdir("/data")` on the common path of a successful mount and a fresh format,
      because every `/data/*` and `/www/*` write needs its parent. The image ships `/data` (`data/data/wifi.csv`,
      `playlist.csv`) but the `format` command erases both directories.
    - **A root listing yields directory entries, not files.** `LittleFS.open("/")` returns only `www` and `data`,
      so `verifyLittleFS()` lists `/www` directly and `pruneLittleFS()` walks `/www` and `/data` explicitly,
      comparing basenames.
    - **`rename()` no longer overwrites an existing target.** Call sites remove the destination first
      (`importWifi()`/`saveWifi()`, `cleanPlaylist()` in `utility.cpp`) and `ESPFileUpdater` does
      `exists`→`remove`→`rename` internally; any new rename must preserve it.
    - Names changed with the migration: `clearspiffs`→`clearfs`, `updatetarget` value `spiffs`→`littlefs`,
      `checkSpiffsandVer`/`verifySpiffs`/`pruneSpiffs`→`checkLittleFSandVer`/`verifyLittleFS`/`pruneLittleFS`,
      `SPIFFSTIMELOG`→`LITTLEFSTIMELOG`. The emergency form in `netserver.h` stays firmware-only with hidden
      `updatetarget=fw`: `U_SPIFFS` writes raw flash under a mounted LittleFS with no `LittleFS.end()` and no
      image/partition validation, and `getParam()` returns nullptr when the parameter is absent (hence the
      guarded dereference). Build side, `board_build.filesystem = littlefs` selects `mklittlefs`, and both gzip
      `extra_scripts` key off `$BUILD_DIR/littlefs.bin` - a stale `spiffs.bin` there silently disables
      compress/restore.
    - **There is no SPIFFS→LittleFS upgrade path.** A full flash (bootloader + partitions + firmware) is
      required; a firmware-only OTA leaves an unmountable partition because the in-flash partition table still
      carries the old label, and saved `playlist.csv`/`wifi.csv` do not survive.
    - **Boot-time FS cost**: on the SH1106/VS1053 build LittleFS mounts 8.5x faster (229→27 ms) and is much faster
      on lookup-miss-heavy paths, but costs ~4-25x more per small file operation; total boot regressed
      15402→15747 ms. Two changes claw it back: `StaticFileCache::loadOne()` no longer calls `exists()` before
      `open()` (`open()` is the existence test, and `size > 0` covers the core quirk), and the FS health check
      runs only when `bootStableMarker` says the previous boot did not prove stable (the same condition
      `checkSafeMode()` uses). The largest single regression was `netserver.begin` (the 17-file PSRAM cache) at
      798→1284 ms.
    - **The verify pass and the update churn are deliberate, not oversights.** `checkLittleFSandVer()` lists all
      17 www files via `verifyLittleFS()`, then `netserver.begin()` opens them again in `loadAll()`: presence must
      be known at `main.cpp:73` before `initPlaylistMode()` reads `config.wwwFilesExist` at `main.cpp:108` and
      before `loadAll()` at `main.cpp:110`, and the early `pruneLittleFS()`/version-marker write depends on it
      too. Folding the passes would mean reordering boot stages across `main.cpp`, `startup.cpp`, `config.cpp` and
      `netserver.cpp` - reviewed and declined. Cost: 385 ms under SPIFFS, 422-555 ms under LittleFS.
    - **`ESPFileUpdater`'s `.meta` sidecars and their churn are load-bearing.** Each updated file costs a `.tmp`
      create plus appends, `exists`→`remove`→`rename`, then `writeMeta(localPath + ".meta")` - and the
      `NOT_MODIFIED` path still rewrites the `.meta` to bump its timestamp, so every boot rewrites one `.meta`
      per checked URL. That is the intended mechanism for deciding whether a download is needed. LittleFS pays it
      synchronously (a metadata commit, often a block erase) where SPIFFS deferred it to GC - which is the whole
      of the perceived "slower file operations" difference.
    - **`pruneLittleFS()` is an update-scoped reset, not a periodic cleaner**, and deleting the `.meta` sidecars
      is part of that by design. Its trigger is `!config.wwwFilesExist || !LittleFS.exists(VERSION_PATH)`
      (`startup.cpp:292`), so it runs in exactly three cases: a firmware version change, a new install, or a
      missing www file while the version matches. It never runs on a healthy boot. The marker is written only
      once the files are present (verified, or downloaded by `getRequiredFiles()`), so a failed recovery
      re-enters the version-change case on the next boot; a build with no `FILESURL` writes it immediately.
      Besides `.meta` it removes `/data/index.dat`, `/www/searchresults.json`, `/www/search.txt`,
      `/www/curated.json`, `/www/pl_import.json` and `/data/new_ver.txt` - all rebuildable, so a firmware change
      starts clean. The only cost is intact assets re-fetched on that one boot.
    - **An open descriptor blocks `unlink`**, so a directory walk cannot delete the entry it is holding:
      esp_littlefs refuses the unlink and `File::remove` returns false while `openNextFile()` hands back a real
      open handle. `pruneLittleFS()` closes the entry, removes it and **restarts the listing after every
      successful removal** (a readdir cursor does not survive a removal; a per-directory budget of 64 stops the
      restarting if a filesystem ever reports success without deleting). `verifyLittleFS()`'s duplicate removal
      runs after its listing is closed, so it was never affected; its result is logged.
    - **LittleFS has no fsck and needs none**: consistency is resolved atomically at mount (the force-consistency
      step inside `LittleFS.begin()`), reclamation is continuous, and there is no repair or defrag pass - which is
      why `begin(false)` falling back to `begin(true)` is the complete recovery path. The only maintenance knob,
      `block_cycles` (the wear-levelling relocation threshold), cannot be set: arduino-esp32 3.2's
      `LittleFSFS::begin()` exposes only `formatOnFail`, `basePath`, `maxOpenFiles`, `partitionLabel`. The
      ongoing risk is **free space**, not corruption (`code-issues.md` section 3.2).
  - **`pruneLittleFS()` is a repair, not a verifier, and must never run on the boot path**: it deletes everything
    outside the `wwwFiles`/`dataFiles` keep lists (including the six rebuildable files above), so it stays on the
    missing-files and version-mismatch paths and the `clearfs` command. Formerly `cleanupSpiffs()`.
  - Loading saved SSIDs from `/data/wifi.csv` into `config.ssids`; stale search-result cleanup under
    `/www/searchresults.*`.
  - Required WebUI asset download and recovery, keyed to `FILESURL`; version-file parsing for new-version
    detection, keyed to `CHECKUPDATEURL` and switched at runtime by `config.store.checkForUpdates` (default
    `CHECK_FOR_UPDATES`). **Three gates, not two**: `FILESURL` is the WebUI files, `CHECKUPDATEURL` is the check
    every build can run, and `ENABLE_OTA_UPDATES` adds only the autoupdate decision and the OTA download
    (`UPDATEURL` + `FIRMWARE`). A build with no OTA still starts the services (timezones, `rb_srvrs.json`,
    default playlist), recovers its www files from `FILESURL` and still knows a release exists.
  - **`startupServicesAsync` background update scheduling** (FreeRTOS task on `NETWORK_CORE`, low priority):
    - starts immediately once the card is free (no pre-delay; see `BOOT_STABLE_TIME`'s note in `options.h`);
      verifies the WebUI locale JSON files and downloads missing ones.
    - checks for a new firmware version via `new_ver.txt` while `checkForUpdates` or `autoupdate` is on, and
      deletes `new_ver.txt` plus its sidecar when both are off, so a cached answer cannot outlive the switch;
      triggers OTA when `autoupdate` is on and not in safe mode. The check is a cached download gated by
      `CHECKUPDATEURL_TIME` (`"6 hours"`), a wall-clock time kept in the `new_ver.txt!` sidecar, so it survives
      reboots - only an absent file forces an immediate re-fetch.
      `newVersionAvailable` stays `remote != RADIOVERSION`, so a local build newer than the latest release is
      offered that release (accepted).
    - the automatic update is capped at `NEWVER_ATTEMPTS_MAX` (2) attempts per target:
      `config.store.newVerAttempts` is counted **before** the attempt and belongs to the version in
      `config.store.newVerUpdate`. A different target, or one that has become the running version, starts the
      budget over; toggling `autoupdate` clears it (the user's retry). Past the cap the check still reports the
      version so the WebUI offers a manual update, and `FUNCTIONLOG("Update", ...)` says why it stopped.
    - a successful OTA deletes `/data/new_ver.txt` and its `!` sidecar and sets `bootStableMarker` before
      restarting, so the next boot re-fetches the version (resetting the budget) and does not land in safe mode.
    - **The reset of the two switches runs the same cleanup.** `Config::clearUpdateCheck()` holds the off
      side effects (delete `new_ver.txt` + `!` sidecar, `netserver.newVersion = RADIOVERSION`,
      `newVersionAvailable = false`, zero `newVerAttempts`/`newVerUpdate`, broadcast
      `onlineupdateavailable:false`); the `checkforupdates` command calls it when switched off, and
      `defaultSettings("system")` calls it when the reset leaves the check off (otherwise it zeroes the retry
      budget). That reset also pushes `GETACTIVE` beside `GETSYSTEM`, so the `group_update` row's visibility
      follows the reset switch in the WebUI (the `checkforupdates` command pushes it for the same reason).
    - **A failed download is a rescue, not a dead end.** `getRequiredFiles()` returns on the first failed file
      after `NEWMODE = WEBUP` and leaves `_services` at `SVC_NONE`, so `Startup::loop()` still starts the WebUI;
      WEBUP is the AP screen's sibling ("WebUI Uploader" + the local IP) with the controls inert like LOST, and
      `/` is the uploader page. A finished `POST /uploader` with `!wwwFilesExist` writes the version marker when
      `verifyLittleFS()` now passes, so the reboot after the upload finds the files instead of looping back into
      the same failure (the marker used to be written only by a successful download).
    - downloads the default `playlist.csv` from `PLAYLIST_DEFAULT_URL` if missing; updates
      `/www/timezones.json.gz` and `/data/rb_srvrs.json`; cleans stale search results older than 24 hours.
    - sets `SVC_DONE` and clears `servicesBusy()` as soon as the last download returns; deletes the
      `ESPFileUpdater` param and self-terminates via `vTaskDelete(NULL)`.
  - `deassertCsPins()` - called from `main.cpp` `setup()` before any device init; sets `VS1053_CS`, `SD_CS`,
    `TFT_CS`, `TS_CS` to `OUTPUT`+`HIGH` so a floating CS cannot cause bus contention during peripheral
    detection.
  - **Safe-mode boot crash-loop detection** (`checkSafeMode`, `markBootStable`, `loop`): reads NVS key
    `bootstablemark` at boot; if the previous boot did not complete, `_safeMode` suppresses the automatic
    version check/autoupdate and automatic smartstart playback, so the device does not auto-reconnect to a
    crash-causing stream. The stored `smartstart`/`autoupdate` values are deliberately not overwritten (they feed
    `GETCONTROLS` and `GETSYSTEM`). The marker is set `BOOT_STABLE_TIME` after the WebUI comes up, not by a fixed
    uptime or by the services finishing.
  - `icon()` - the boot-dots glyph: SD pair (`\030\031`) when `network.offlineMode` or `SDoffline`, PAUSE
    (`\034`) when the previous boot never proved itself, PLAY (`\035`) for smart start, VOL_75 (`\026`)
    otherwise. `Display::_bootScreen()` reads it while the screen is built, because `display.init()` in `setup()`
    runs *before* `checkSafeMode()` clears `bootStableMarker`; the widget keeps the returned literal, so the
    glyphs must stay string literals.
- Coupling: drives `utility` for shared update/download helpers; reads the Config-owned asset allowlists during
  required-file recovery; updates `netserver.newVersion`/`newVersionAvailable`; stops playback and drives
  `display` during recovery; `main.cpp` calls `startup.startupServices()` after network/server startup;
  `network.cpp` calls `startup.initNetwork()` during WiFi credential load.
