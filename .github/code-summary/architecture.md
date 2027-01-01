> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## The Two Audio Libraries (read together)

`src/libraries/I2S_Audio/` and `src/libraries/VS1053_Audio/` are separate backends, selected by whether `VS1053_CS`
is defined. They share their defect classes, and the same bug has repeatedly appeared in both - the fixes in the two
`*-frankenstein-surgery-notes.md` files land under the same dates (`2026.10.11`, `2026-10-21`, `2026.10.24`).

- **A fix in one library is a question about the other.** Check the counterpart before closing the issue, and record
  whether it needed the same change or was already correct.
- **The VS1053 board tends to surface these first** - hardware decoder, DREQ-gated SPI feed, a shallower graft and
  readable per-track counters - and its notes file carries the longer record (fixes from 2026-07 on).
- **The I2S library is often the correct reference** for what the VS1053 graft lost, and sometimes the reverse: its
  `2026.10.24` tail-of-file note predicted on the record that a VS1053 unit stopping at a track end would be the next
  thing to look at, and that is what happened.
- Anything a fix teaches about end-of-stream accounting, per-track state or the reader/consumer split applies to both;
  the histories live in the two notes files, which are the place to look before theorising.

## Fast Architecture Overview

### Build-time chain
- `platformio.ini` selects environment, included libraries, and included source files.
- `myoptions.h` selects hardware profile + defaults; `src/core/options.h` resolves all defaults/fallbacks and feature
  flags (see [`build-and-config.md`](build-and-config.md)).
- `.github/workflows/build-release-firmware.yml` verifies generated contributor release artifacts by re-running
  `builds/prepare_releases.py --yes --no-build` on CI and failing if `git status` shows any change under
  `builds/releases/` (`firmware.txt`, `releases.md`, `web_assets/`). `--no-build` because its next step compiles
  every environment anyway; `git status` rather than `git diff` because manifests are deleted and rewritten, so an
  orphaned one is untracked.
- `builds/prepare_releases.py` is the local and PR gate. Four phases, and nothing is written until the build
  passes: naming/littlefs validation, a preprocessor-balance pre-pass over every contributor `myoptions.h` (one
  orphan `#endif` closes the include guard early and fails every translation unit), a build of every `[env:...]`
  in every contributor folder (`pio run -e <env>` inside a scratch copy at `.build_all/`, which is deleted
  afterwards so the live root `platformio.ini`/`myoptions.h` and `use_build.py`'s locks are never touched), then
  the metadata generation. `pr-check.yml` runs it with `--no-build` in `Release metadata check`; the compile gate
  for a release is `build-release-firmware.yml` on the tag. `--check` stops after the two validation phases.
- **`builds/test` is CI-only.** `CI_ONLY_FOLDERS` keeps it out of `firmware.txt`, the manifests,
  `firmware-info.json` and `releases.md`, while phases 1-3 still validate and build it, because a broken `test`
  config must fail the gate. `firmware.txt` is the asset list every consumer trusts (both release workflows,
  the `firmware-gate` job in `build-deploy-page.yml`, `update-builds-in-release.yml`), so anything listed there
  becomes a required release asset.
- **`releases.md` has no sentinel heading.** `generate_releases_md()` walks the `### X Firmware` sections,
  replaces entries inline, drops a section whose contributor has no firmware left, then appends every unseen
  contributor at the end of the file, sorted. Every section it writes keeps a blank line above it.
- Both release workflows also produce one `<board_env>_filesystem.bin` per board: `pio run -e <env> -t buildfs`,
  then the image is copied out of `$BUILD_DIR/littlefs.bin` and deduplicated with an `fs_done` map, exactly like the
  bootloader and partitions. Content is identical across variants, so one image per partition layout is enough. If
  `buildfs` produces `spiffs.bin` instead, `board_build.filesystem` is wrong in that contributor's `platformio.ini`
  and the step warns rather than shipping an image LittleFS cannot mount.
- `builds/prepare_releases.py` resolves each board's partition CSV (env -> `extends` chain ->
  `board_build.partitions` -> the `littlefs` row) and writes a non-standard `filesystem` entry (`path`, `offset`,
  `size`) into every manifest. ESP Web Tools ignores it; `docs/flasher.html` uses it to write the WebUI filesystem
  when "Full reinstall" is ticked, which is why that path skips the first-boot format and the later download of the
  web files.
- `.github/workflows/build-deploy-page.yml` deploys Pages on a push to `main`, on completion of either firmware
  workflow, and on manual dispatch. A `firmware-gate` job runs first and skips the deploy while a firmware workflow
  is queued or running (push runs only) or while the advertised `firmware-info.json` version has no release carrying
  every `<fw_env>.bin` in `firmware.txt`. The `deploy` job's condition reads
  `always() && needs.build-deploy.result == 'success'` because a skipped `firmware-gate` otherwise makes the
  implicit `success()` false and silently skips the publish. On branch/manual runs the workflow preserves the
  currently published `firmware-info.json` and manifests instead of overwriting them from `builds/*/web_assets`;
  those downloads are retried and fall back to the committed manifest, because Pages answers 503 while a deployment
  is in flight.
- `.github/workflows/update-timezones.json-automatically.yml` checks out using `DEPLOY_KEY` and pushes over SSH to
  `dev`, enabling ruleset bypass configured for Deploy keys.

### Runtime chain
- `src/main.cpp` bootstraps system: config -> display -> player -> network -> server/telnet/controls.
- WebUI/WebSocket input path: `netserver` -> `commandhandler` -> `config/player/display/network`.
- State output path: `requestOnChange(...)` in `netserver` -> WebSocket JSON to browser.
- Settings persistence path: `config.saveValue(...)` -> ESP Preferences namespace `"ehradio"`.
- Web-stream resume path: `Config::setLastStationUrl(...)` -> debounced LittleFS file `/data/laststation.url` ->
  `player.resumeLastWebSource()` for smartstart/reconnect/direct-URL resume.

### Logging chain (serial + telnet)
- `src/core/logging.h` / `src/core/logging.cpp` define the common log path. Call sites keep the uppercase macros,
  which wrap function-backed implementations (`serialLog`, `functionLog`, `bootLog`, `bootLogX`, `errorLog`,
  `warningLog`, `serialLogDot`, `audioLog`) so formatting happens in one backend.
- Core macros: `SERIALLOG(...)` (one formatted line to serial and telnet), `SERIALLOGX(...)` (the same without a
  line ending, useful after `BOOTLOGX`), `FUNCTIONLOG(category, ...)` (category-tagged wrapper over `SERIALLOG`),
  `BOOTLOG(...)` / `BOOTLOGX(...)` (`BOOTLOG` ends with a line wrapper, `BOOTLOGX` does not), `ERRORLOG(...)`,
  `SERIALLOGDOT()` (progress dot for long loops), `AUDIOLOG(category, ...)` (callback-safe wrapper for
  stack-sensitive audio callbacks), and `WARNINGLOG(...)` (`[Warning]`, the middle level).
- **`WARNINGS_LOG` is the switch for that level, and it is a plain flag like every other debug switch here**:
  `[Warning]` lines exist only in a debug build - a shipped log carries `[ERROR]` and nothing else. Two traps:
  (1) a flag is on whether it is 1 or 0, so `#define WARNINGS_LOG 0` *enables* it - leave it undefined instead;
  (2) the test sits in the body of `warningLog()` in `logging.cpp`, not around the macro in `logging.h`, because
  that header is included by translation units that cannot see `options.h`, where the flag would be undefined and
  warnings would vanish from exactly those files in a debug build too (the trap `ESPFILEUPDATER_VERBOSE` fell into).
- **Two levels, and what each promises the reader.** `[ERROR]` is what is broken and unhandled: data lost, a mount
  failed, a task could not be created, heap corruption detected. `[Warning]` is what the code already handled: a
  fallback taken (`SD card not inserted` -> web mode), a retry running (`Recovery restarts spent`), a limit reached
  (playlist or SD index full), or an event expected on this path (`Main loop stalled` during an ID3v2 tag read, a
  dropped display request). The test for a site is in its own message text: "failed", "cannot" or "could not" with
  no fallback behind it is an ERROR; anything self-healing is a Warning. Tester rule: a `[Warning]` is worth
  reporting when it repeats or when the audio misbehaves with it; an `[ERROR]` is always worth reporting.
  **Demoting a site to `Warning` therefore also takes it out of a normal build's log**, so a demotion has to hold up
  on both counts: "the code dealt with it" AND "nobody needs to see it in a shipped log".
- **`[Audio.info]` is not a log stream, and that is why it was never gated.** `AUDIO_INFO()` in the audio libraries
  is `sprintf()` plus a call to the weak `audio_info()` callback - the library's event channel into the sketch.
  `AudioHandlers::handleInfo()` is the consumer and changes behaviour on several messages: the codec report sets
  the bitrate format, `BitRate:` sets the station bitrate and pushes it to the WebUI, `stream ready` clears the
  connecting placeholder, `skip metadata` restores the station name. The message is never suppressed - only the
  print, in the handler. Three dispositions: the library's fault lines go through a `kInfoSeverity[]` table (`no
  decode progress` -> `ERRORLOG`; `mp3 err `, `zero read:`, `ring overrun prevented` -> `WARNINGLOG`); metadata has
  its own switch (`METADATA_LOG`, off by default, `[Metadata]` category) covering the ID3 fields in
  `handleId3Data()`, the ICY title in `handleShowStreamTitle()` - including a title refused as non-printable, which
  is the answer to "no title on this station" - the ICY station name in `handleShowStation()`, and the raw
  `StreamTitle=`/`StreamUrl=` copies that arrive through `handleInfo()`; everything else is per-track chatter
  printed only under `AUDIO_DEBUG`. A new fault line has to be added to that table to be heard.
- **Some lines are gated at the source as well**, because they run on a timer rather than once per event: the
  `track 10s` ring arithmetic in `Audio::loop()` sits inside `#ifdef AUDIO_DEBUG` so its sprintf never runs in a
  quiet build, and the two `[SD]` trace lines (`connecttoFS`, `play pos ... card n/m`) are behind
  `SD_PLAY_TRACE_MS`, which defaults to **0** - set it to e.g. 30000 in `myoptions.h` for a soak, since that pair is
  what says whether the card reader or the decoder stopped. `CONFIG_KEY_DEBUG` does the same for the `[Config.key]`
  value dumps in `config.h`.
- **`BOOTLOG_TIME`** (set in `myoptions.h` for debug builds) makes every `BOOTLOG` line carry the time since boot,
  zero-padded to five digits, between the 16-character category field and the message: `[BOOT]          00600ms:
  <message>`. `logging.cpp` must include `options.h` or the `#ifdef` is false in that one file alone while the rest
  of the build has the macro - a silent feature loss with a green build. Only `bootLog()` stamps, selected by
  category plus newline (`appendNewline && category == "BOOT"`), because `bootLogX()` writes no newline and a stamp
  there would land mid-line; the value is `millis()` at emit time and self-widens past 100 s, and telnet receives
  the same composed line. Boot logs are the boot-timing measurement: consecutive deltas attribute a slow boot to
  its stages. It is also the switch for the three stage timing logs (`BOOTTIMELOG`, `LITTLEFSTIMELOG`,
  `CONFIGTIMELOG`): undefined, their bodies compile to nothing, so the build has no stage lines and loses the
  `[BOOT] ...ms:` prefixes too. Measured: 216 bytes, 52 of them call sites, which stay as empty functions in the off
  build.
- **Boot stage attribution**: `BOOTTIMELOG(name)` closes each block of `setup()` with the stage's cost, e.g.
  `[BOOT]          01950ms: checkLittleFSandVer                    377ms` - the timestamp is the running total to the
  end of that stage and the message is that stage's share. The init paths announce completion with `BOOTLOGX`
  progress lines, which carry no stamp by design (it would land mid-line before the dots), leaving the whole tail of
  `setup()` unmeasured: about 4.7 s of a 23.4 s boot on the 128x64 VS1053 build. Add a call after every block in
  `setup()` that can block; the first measures from power-on. `LITTLEFSTIMELOG` and `CONFIGTIMELOG` do the same for
  the LittleFS and config paths, all three in `logging.cpp` behind declarations and macros in `logging.h`. Each
  keeps its own stamp, so a marker measures against the previous marker of its own kind. `LITTLEFSTIMELOGRESET()`
  and `CONFIGTIMELOGRESET()` restart the measurement at the entry to the functions whose first stage would otherwise
  be measured from the previous marker (`checkLittleFSandVer()`, `Config::init()`, `loadPreferences()`,
  `initPlaylistMode()`). The functions are declared whatever the build and compile to empty bodies without
  `BOOTLOG_TIME`; the `verifyLittleFS` summary line's `, NNNms` is gated the same way.
- **`ESPFILEUPDATER_VERBOSE` is defaulted to `false` in `options.h`.** It lived in `logging.h` once, where the
  library files that include that header without `options.h` (`FT6336.cpp`, `es8311.cpp`, the four
  `audioVS1053Ex.cpp` variants) resolved it to `false` while the core resolved it to `true` - one macro with two
  values in one build. All six call sites pass it to `ESPFileUpdater::checkAndUpdate()` and include `options.h`; a
  seventh that forgets now fails to compile rather than quietly logging nothing.
- **The log write path is shaped by `Serial` here being USB CDC, not a UART**: `HWCDC::write()` takes its TX lock
  with a timeout, blocks on the ring buffer, then waits 1 ms at a time for the host up to its TX timeout (100 ms
  default; USBCDC 250 ms), after which it declares the host gone and clears `connected`. So one log line could
  stall the boot for up to a timeout, twice over. Two changes: `emitLogMessage()` composes the CRLF into the buffer
  and issues a single `Serial.write()`, and `setup()` applies `BOOTLOG_TX_TIMEOUT_MS` (`options.h`, default 5 ms)
  through `Serial.setTxTimeoutMs()` under `#if ARDUINO_USB_CDC_ON_BOOT`. Not zero: at zero the first failed
  ring-buffer send gives up immediately and `tries` hits zero, so a burst such as the 40-line config dump comes out
  truncated rather than merely bounded. Measured cost before the change: about 4.6 ms per line, 186 ms for the
  config dump alone.
- Contract detail: `Telnet::printf(...)` is telnet-only transport and no longer mirrors to serial; normal logs no
  longer route through it - `logging.cpp` uses `Telnet::logLine(...)` / `Telnet::logRaw(...)` so the shared path
  avoids the prompt-aware telnet formatter and its extra stack use. Logs should use the macros above; direct
  `Serial.print*`/`telnet.printf` is reserved for explicit transport-specific behaviour (client-targeted telnet
  responses, OTA progress streaming).

### Crash report (the core dump, read back on the next boot)
- A panic cannot be logged by us (nothing of ours runs after one), but a core dump is recorded on every crash:
  `CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH=y` with `DATA_FORMAT_ELF=y` is built into the framework's prebuilt ESP32-S3
  libraries, and every partition table in `builds/partitions/` ends with a 64 KB `coredump` partition.
  `src/core/crashreport.h` / `crashreport.cpp` only read it back.
- **The crash black box, `src/core/coredump.cpp` / `.h`.** `crashDumpReport()` prints the dump and leaves it in
  place; `coredump::service()` is called from `loop()`, not `setup()` - a fixed call point in `setup()` always
  stamped the file `clock unverified`, because SNTP answers after `setup()` has moved on. `service()` archives as
  soon as the clock is usable, or without one after `CLOCK_WAIT_MS` (45 s), which is also the offline SD case where
  NTP never comes. It writes `/data/coredump.N` and erases the partition only after that write succeeds; three
  failed writes give up until the next boot. Nine files are kept: the numbers only grow, and the tenth write
  deletes the lowest-numbered first; if that delete fails the write is abandoned rather than letting the ring grow.
  **A version change clears the ring** (`coredump::clear()`, called from `checkLittleFSandVer()` when the stored
  `ehradio.ver` differs from `RADIOVERSION`): a crash log is only meaningful against the firmware that produced it.
  A *pending* dump is not discarded though - it is archived into the fresh ring, with its own `elf sha256` naming
  the build that crashed. Dev builds reusing one `RADIOVERSION` do not trigger the clear, which is the accepted
  cost. A file is one header line - the timestamp with `(clock verified)` or `clock unverified`, the reset reason
  this boot started for, the mode and station the crashed boot was on, and the uptime at archive - then the same
  lines from `emitReport()` (one emitter in `crashreport.cpp` feeds both, so they cannot drift), then two blank
  lines. The crashed build is named by the `elf sha256` in the body, not by the header, because a header md5 would
  be the *current* build. `/coredump` in `handleNotFound` returns every kept file as one `text/plain` stream built by
  `coredump::buildAllText()`, whose own top line carries `RADIOVERSION`, the firmware name and the app md5 - so
  netserver never learns a file name. There is no `COREDUMP_KEEP_DUMP` any more: keeping the dump made every boot
  re-archive the same crash. `esp_core_dump_summary_t` carries no core id (only `exc_tcb`, `exc_task`, `exc_pc`,
  `exc_bt_info`), so the core is implied by the task name and the boot banner's core layout.
- `crashDumpAvailable()` is `esp_core_dump_image_check() == ESP_OK`; `crashDumpReport()` calls
  `esp_core_dump_get_summary()` and BOOTLOGs the crashing task, `exc_pc`, the exception cause and vaddr, up to 16
  on-device backtrace PCs, and the crashing app's ELF SHA256 - either paste-ready for
  `xtensa-esp32s3-elf-addr2line -pfiaC -e firmware.elf <pc>` or needed to know which build those addresses belong
  to. It then erases the dump, or every later boot would report the same crash again. `COREDUMP_KEEP_DUMP`
  (`options.h`) leaves it in flash for `esp-coredump`, and `COREDUMP_SUMMARY_AT_BOOT` (on by default) is the switch
  for the feature; both it and `CONFIG_ESP_COREDUMP_*` must hold or the file compiles to empty stubs.
- `main.cpp` calls it right after the 1 second pre-log delay, inside the same
  `CORE_DEBUG_LEVEL`/`BOOTLOG_TIME`/`CONFIG_KEY_DEBUG` guard, and that delay also fires when a dump is waiting
  (after a crash `esp_reset_reason()` is `ESP_RST_PANIC` or a WDT reason, not `ESP_RST_POWERON`).
- The summary API exists only in the ELF core-dump build of the IDF libraries, so `crashreport.cpp` is guarded by
  `#if defined(COREDUMP_SUMMARY_AT_BOOT) && CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH &&
  CONFIG_ESP_COREDUMP_DATA_FORMAT_ELF`; both sdkconfig macros are 1 here, and the map file confirms
  `esp_core_dump_get_summary` links in from `libespcoredump.a(core_dump_elf.c.obj)`.

### Primary shared state objects
- `config` (`Config` singleton): persistent store + station/theme/runtime state.
- `player` (`Player` singleton): audio control and playback state.
- `display` (`Display` singleton): display mode and render queue.
- `network` (`MyNetwork` singleton): connectivity/time/weather state.
- `netserver` (`NetServer` singleton): HTTP/WS server and outbound state queue.

## Boot and Control Flow

### `src/main.cpp`
- `setup()` major sequence:
  1. serial + `bootHeapSnapshot("setup-start")`, then the classic-ESP32 BT memory release
     (`esp_bt_controller_mem_release(ESP_BT_MODE_BTDM)`, `CONFIG_IDF_TARGET_ESP32 && CONFIG_BT_ENABLED`, heap
     snapshotted either side: nothing in `src/` uses Bluetooth and the prebuilt libs hold that RAM - Bluetooth cannot
     be initialised afterwards, see [`libraries-and-hardware.md`](libraries-and-hardware.md)), then LED + RGB +
     battery init
  2. `config.init()`
  3. `backlightControls.init()`
  4. `display.init()` - the boot page comes up with its message line deliberately EMPTY
  5. `player.init()` - a VS1053 build raises the `VS1053` cue from inside it, before the chip is touched
  6. `display.putRequest(BOOTVERSION)` - the version string goes up only now, once, once the audio is up
  7. `startup.checkLittleFSandVer()` - mount, health check, version marker, theme/layout id re-resolve
  8. `battery.bootStatus()`
  9. `network.begin()`
  10. if no connectivity: start minimal server + controls + display start and return
  11. if connectivity:
      - `config.initPlaylistMode()`
      - `telnet.begin()` - early on purpose: a listening socket with no task of ours, so it costs nothing
      - controls init
      - display start
      - MQTT init when enabled in settings
      - optional smart-start playback
      - `startup.startupServices()`
      - `netserver.setBootReady(true)` only after setup work is actually complete
      - **`netserver.begin()` deliberately does NOT happen here.** The WebUI is held back until the startup
        services are out of the way, because `begin()` is where the request queue, the listener, mDNS *and* the
        PSRAM WebUI file cache (~120 KB with .gz files; up to ~400 KB if only plain files) are allocated.
        `Startup::loop()` starts it (see [`core-config-and-startup.md`](core-config-and-startup.md)); the footer
        ADDRESS is the indicator, because `Display::_footerIp()` paints only the conf's mode mark until
        `netserver.isListening()` and adds the address with the `NEWIP` the bring-up sends. The AP and SDOFFLINE
        paths still start it here - the captive portal is the only way in on a first boot, and offline mode runs no
        services at all.
      - **The start runs on its own task, not on the loop** (`Startup::bringUpWebServer()`, spawned as
        `webBringUpTask` at `WEB_BRINGUP_TASK_STACK_SIZE` on `NETWORK_CORE`): `begin()` reads every www file into
        the PSRAM cache and measured **1763 ms** of main-loop stall (`Main loop stalled 1805ms, worst stage startup
        1763ms`), long enough to starve the audio refill and cost the stream. A failed create falls back to running
        it inline (reported, never silent), and the file-local `webBringUpActive` stops `loop()` starting a second
        one. `begin()` still sets `listening` before it returns, so `isListening()` remains the single source of
        truth for the footer, the ehDP gate and every other reader.
- `loop()`: AP mode: Improv + captive DNS; normal: telnet loop, RGB loop, `battery.loop()`, player loop
  (connected/SD ready), controls loop.

## CPU Core Assignments & Stack Sizes

The ESP32 has two hardware cores: **Core 0** (PRO_CPU) and **Core 1** (APP_CPU). The ESP32 Arduino framework runs
`setup()` and `loop()` on Core 1. Audio decoding is isolated on Core 0; all other application tasks run on Core 1.

### Compile-time core macros (`src/core/options.h`)
| Macro | Default | Valid override | Purpose |
|---|---|---|---|
| `AUDIO_CORE` | `0` | `1` | Core for audio decode task |
| `NETWORK_CORE` | `1` | `0` | Core for netserver and all network/utility tasks |
| `DSP_TASK_CORE_ID` | `1` | `0` | Core for the display loop task (independent of `NETWORK_CORE`) |

Both supported targets are dual-core, so the three macros keep their defaults and are never forced. `NETWORK_CORE` is
derived in **`options_overrides.h`** as well as here - a deliberate duplicate (the one place in this codebase where
the same rule lives twice, because the value must reach AsyncTCP, a translation unit that never sees `options.h`).
That header is force-included and compiled first, so it owns the value and the copy here is a no-op in those builds;
in builds without the force-include (the other `builds/*` templates) the copy here defines it. Both copies are
`#ifndef NETWORK_CORE`, so evaluating them twice is harmless. `CONFIG_ASYNC_TCP_RUNNING_CORE` defaults to
`NETWORK_CORE`; both are deliberately overridable in `myoptions.h`.

The health of the force-include channel is observable: the Done-button panic in the SD manager (`LoadProhibited` on
core 1) has not recurred since the override landed, although that is a single observation - correlation, not a proven
mechanism. The unpinned `async_tcp` task floating onto core 1 during a mode switch is the plausible link.

### Stack sizes: real bytes, and they are BYTES to `xTaskCreate` (measured 2026-10-20)
- **In ESP-IDF `StackType_t` is `uint8_t`, so `xTaskCreate`'s stack depth counts BYTES and
  `uxTaskGetStackHighWaterMark()` answers in BYTES.** `KB * 1024` at each call site is therefore correct.
- That is worth recording because a 2026-10-20 refactor got it exactly backwards: it assumed words, so it multiplied
  every KB value by 4 *and* divided by `sizeof(StackType_t)` (which is 1). Every stack grew 4x, ~90 KB of internal
  heap disappeared at boot (134820 -> 45064), and the WebUI could no longer serve its assets - `nsQueue overflow,
  dropped req=...` with `[Heap] 44KB free, 10KB largest block`. The tell was in the build log's own arithmetic:
  `webBringUp task could not be created (32768 words, ...)` printed `32 * 1024 / sizeof(StackType_t)`.
- The contract: **`*_TASK_STACK_SIZE` macros are kilobytes**, each call site passes `KB * 1024` bytes, and nothing
  divides by `sizeof(StackType_t)`. **`STACK_MULTIPLIER` is gone**, with its 2x folded into the defaults. The
  monitor and every `[Core.HWM]` line print `uxTaskGetStackHighWaterMark()` raw, which is bytes - no `* 4` anywhere
  (the old `startup.cpp` and async prints had one, understating their headroom by 4x).
- `MIN_MALLOC` is pinned at 24112 (it used to be `12056 * STACK_MULTIPLIER`) so the guard's behaviour did not move,
  and `config.cpp`'s boot log prints the KB values, which are now truthful.
- **Two comments in the tree still describe the old unit**: `options_overrides.h`'s comment on
  `CONFIG_ASYNC_TCP_STACK_SIZE` says **words** (library default `8192 * 2` = 64 KB, override 8192 = 32 KB), while
  `netserver.cpp`'s own `[Core.HWM]` comment reads the same default as 16 KB. Under the byte rule the default is
  16 KB and the override is 8 KB, which is what the table below uses. A `STACK_KB_TO_WORDS()` helper named in the
  old notes does not exist anywhere in the code.

### Tasks, cores and stacks (bytes; `KB * 1024` at the call site unless noted)
| Task | File | Stack | Priority (macro, default) | Notes |
|---|---|---|---|---|
| `loopTask` | main.cpp | `LOOP_TASK_STACK_SIZE` = 16 KB | 1 (framework) | `SET_LOOP_TASK_STACK_SIZE(LOOP_TASK_STACK_SIZE * 1024)` |
| `DspTask` | display.cpp | `DSP_TASK_STACK_SIZE` = 8 KB | `DSP_TASK_PRIORITY` (2; must be above every other task on its core) | `loopDspTask`, `DSP_TASK_CORE_ID`; sole caller of `display.loop()` |
| `netserverLoopTask` | netserver.cpp | `NETSERVER_TASK_STACK_SIZE` = 8 KB | `NETSERVER_TASK_PRIORITY` (2) | Started by `NetServer::startLoopTask()` (idempotent, result checked, free heap and largest internal block logged on failure); `Startup::loop()` retries a failed create every 5 s; sole caller of `netserver.loop()` |
| `webBringUpTask` | startup.cpp | `WEB_BRINGUP_TASK_STACK_SIZE` = 8 KB | `LOW_TASK_PRIORITY` (1) | `netserver.begin()` + `startLoopTask()` + `NEWIP` |
| `doSync` | network.cpp | `NETWORK_TASK_STACK_SIZE` = 8 KB | `LOW_TASK_PRIORITY` (1) | Time/weather sync - runs a TLS handshake |
| `searchWiFi` x2, `retryStreamConnection`, `wifiReconnectionTask` | network.cpp | `NETWORK_TASK_STACK_SIZE` = 8 KB | `NET_TASK_PRIORITY` (3) | `wifiReconnectionTask` is spawned by the disconnect event and the `ticks()` self-heal |
| `startupServicesAsync` | startup.cpp | `STARTUP_TASK_STACK_SIZE` = 8 KB | `LOW_TASK_PRIORITY` (1) | The three HTTPS downloads |
| `vTaskFetchCuratedIndex` / `vTaskFetchCuratedPlaylist` | commandhandler.cpp | 8192 raw literal | `LOW_TASK_PRIORITY` (1) | HTTPS - still a raw literal |
| `vTaskSearchRadioBrowser` | netserver.cpp | 8192 raw | `LOW_TASK_PRIORITY` (1) | HTTPS |
| `playbackTask` (lambda) | netserver.cpp | 4096 http / 8192 https raw | `PLAYBACK_TASK_PRIORITY` (3) | Stack chosen by URL scheme |
| `rbClickTask` (lambda) | netserver.cpp | 8192 raw | `LOW_TASK_PRIORITY` (1) | HTTPS |
| `checkForOnlineUpdateTask` (lambda) | netserver.cpp | 8192 raw | `LOW_TASK_PRIORITY` (1) | HTTPS |
| `startOnlineUpdateTask` (lambda) | netserver.cpp | 16384 raw | `NET_TASK_PRIORITY` (3) | OTA |
| `dbcutWrite` | player.cpp | 4096 raw | `LOW_TASK_PRIORITY` (1) | PR_DBCUT payload copy for the audio library |
| MQTT client task | PsychicMqttClient | 6144 (library default) | `NET_TASK_PRIORITY` (3) | Plain TCP; `Mqtt::loop()` runs on `netserverLoopTask`. Apply is held while the startup downloads run |
| `async_tcp` | AsyncTCP (library) | `CONFIG_ASYNC_TCP_STACK_SIZE` 8192 | `CONFIG_ASYNC_TCP_PRIORITY` (4; library default 10) | Pinned to `CONFIG_ASYNC_TCP_RUNNING_CORE` = `NETWORK_CORE`; upload and OTA handlers also run on it |

Measured headroom, from boots that were healthy: `[async_tcp]` 4.6 KB free of 8 KB; `[startupServices]` ~5 KB free
of 8 KB (its raw HWM 4952 before the `*4` was removed). Those are tight-looking but they are what has been running;
a future pass can now read them correctly and shrink deliberately, one task at a time.

- **`DSP_TASK_PRIORITY` must be ABOVE every other task pinned to `DSP_TASK_CORE_ID`.** At equal priority FreeRTOS
  round-robins them every 10 ms tick, so a panel write that begins late in a slice finishes in the next one: the
  measured symptom was `pager` peaks of 93 / 107 / 124 / 257 / 340 ms - near multiples of the tick - with the
  write's own bus lock and command phase still in microseconds. Raising it to 4 removed every slow write on a
  480x320 build. A pass that long also preempts the Arduino loop, so `Max Main Loop Time` rises to the length of the
  display's own worst pass; that is expected, not a second fault.
- `netserver.loop()` is **not** called from `loop()` or from DspTask; it runs exclusively in `netserverLoopTask`.
  All Arduino `loop()` calls (`telnet.loop()`, `battery.loop()`, `player.loop()`, `controls.loop()`) run on Core 1.
- All formerly scheduler-assigned (`xTaskCreate`) utility tasks are explicitly pinned to `NETWORK_CORE` via
  `xTaskCreatePinnedToCore`.
- Both audio libraries pin their `PeriodicTask` (audio decode loop) to `m_audioTaskCoreId`;
  `Player::init()` calls `setAudioTaskCore(AUDIO_CORE)` (defaults to Core 0).
- Stack sizes and priorities are controlled by macros in `src/core/options.h` (`/* Tweaks for Core Processes */`).
  Higher priority = more CPU; Arduino `loop()` runs at priority 1, and priority 0 is idle-level and never used.

### CORE_MONITOR debug feature (opt-in)
Enabled with `#define CORE_MONITOR` in `myoptions.h` only. The counters and helpers in
`src/displays/tools/dspstats.h` compile to nothing when it is not defined, so a build without the monitor pays
nothing for them. Emits to serial + telnet every 5 seconds:

- **Task rates**: `DspTask(core1) loops/s: 77 (12.99ms/loop), Main(core1) loops/s: 824 (1.21ms/loop), Max Main Loop
  Time: 12.580ms, Free Heap: 139880`
  - The two figures are per **task**, not per core. Field 1 is the display task (`cmDspLoopCount`, incremented in
    `loopDspTask`), field 2 the Arduino `loop()` (`cmMainCount`). Each is labelled with the core it actually runs
    on: the display task reports its own core via `cmDspCore`, the main loop via `xPortGetCoreID()`. **Do not read
    field 1 as "core 0"** - in the common configuration both tasks are pinned to core 1, and the old literal
    `Core0`/`Core1` prefixes attached core 0's subsystem names to the display task's counter.
  - The display task sleeps `DSP_TASK_DELAY` (10 ms) after every iteration, so its period is work + 10 ms and its
    ceiling is ~100 loops/s: a figure at the ceiling means the display was idle, below it means it was drawing.
  - Rates are per **measured** second (the `millis()` delta between prints, which includes the time the printing
    takes). Dividing by a hardcoded 5 inflated every figure by 5-7%.
- **Display work**: `DspTask work/s: glyphs 1830, fills 240, preText 1830 (hit 99%), fb flushes 77 (1.0/loop)`
  - `glyphs` is counted at the top of `_writeGlyph()` in both `commongfx.h` and `psframebuffer.h`. `fills` is
    counted in `DspCore::writeFillRect()` after its clip test, so it is the class-agnostic "how much rectangle
    drawing reached the panel" figure.
  - `preText` calls and hits live in `pretext.cpp`; a hit is an answer that did not need the fold chain. On real
    station names the hit rate sits at **100%**, because the display font carries every codepoint they use: the
    fold table is a safety net, not a hot path.
  - `fb flushes` counts OLED `display()` calls and TFT **PSRAM region blits only**. On a TFT build only
    `ScrollWidget` and `ClockWidget` draw through a `psFrameBuffer`; every other widget writes straight to the
    driver over SPI, so this can legitimately read 0 while the screen is visibly updating - scrolling the playlist
    is exactly that case.
  - `glyphs` exceeds `preText` calls by the number of spaces and control codepoints, which `preText()` answers
    before it starts counting.
  - `max stage pager / req / dsp` is that maximum split into the three parts of one pass: the page's widgets, the
    queue request handler (`type` is the worst one's own request type, 255 = none yet), and `dsp.loop()`. They are
    wall-clock like the total, so a preempted task shows up in whichever stage it was in - compare the three, do not
    read them as CPU time.
- **A slow panel write is a real unit of measurement.** `psFrameBuffer::display()` and the monochrome flush report
  themselves above `SLOW_WRITE_MS` (30 ms) under `WIDGET_DEBUG`, with the `startWrite` / `setAddrWindow` / data
  split and, for a framebuffer, its window size and pixel count. That separates "we drew too much" from "the bus or
  driver stalled". `commongfx.h` defines `SLOW_FLUSH_MS` = 150 ms on I2C and reuses `SLOW_WRITE_MS` on SPI.
- **A monochrome panel's flush cost is the panel's, not ours.** On an SH1106 the flush is ~7 ms when little changes
  and 30-140 ms when a wide line repaints (a fontsize-2 scroll sweeps the whole buffer), and that worst case does
  not scale with the I2C clock (measured flat across 400 kHz / 800 kHz / 1 MHz while the average roughly tripled).
  It is a wait inside `Adafruit_SH110X::display()`.
- **`I2CFREQ_HZ` must be an in-spec I2C rate.** It was `4000000UL` in `displaySH1106.cpp` and `displaySSD1306.cpp`
  and `6000000UL` in `displaySSD1327.cpp`, inherited from yoRadio; an older Arduino core clamped them, the ESP32 3.x
  driver does not. 1000000 is the fastest legal value (fast-mode-plus) and is measurably the best average on an
  SH1106: 26-36 ms at 400 kHz, 18-30 at 800 kHz, 8-16 at 1 MHz, while the worst-case spikes are flat. **SSD1327's
  macro never reaches its constructor** - the argument is commented out there.
- **I2C may be pushed to its legal limit where SPI may not, because the failure modes differ.** An over-fast I2C is
  acknowledged: a NACK or timeout comes back to the driver, and the display drivers `ERRORLOG` and halt on a failed
  `begin()`. An over-fast SPI is not acknowledged, which is why `DEF_SPI_FREQ` stays at 40 MHz while `I2CFREQ_HZ`
  goes to 1 MHz.
- **`DEF_SPI_FREQ` stays at 40000000UL on the ILI9488.** 80 MHz was measured at `DSP_TASK_PRIORITY 4` and made no
  difference at all (`max stage pager` 15.8-16.8 ms, `VU draw` 7.63-7.71 ms against 16.0-17.0 and 7.68-7.78 at
  40 MHz), so the panel write is **not bandwidth-bound** - what remains is per-transaction and per-window overhead.
  40 MHz is already a 4x overclock of a ~10 MHz interface, and 80 MHz would only widen the window for silent data
  corruption.
- **Core layout**: `Core layout: core0 (Audio+Net+TCP), core1 (Main+Disp)` - built at compile time from the `CORE_0`
  / `CORE_1` string macros in `options.h`, which concatenate `+Audio`, `+Net`, `+TCP` and `+Disp` according to where
  `AUDIO_CORE`, `NETWORK_CORE`, `CONFIG_ASYNC_TCP_RUNNING_CORE` and `DSP_TASK_CORE_ID` are assigned. Only defined on
  a dual-core build.
- **Stack high water marks**: `Main`, `Display`, `Netserver` minima, never reset between windows.
- **The `[Heap]` line and its integrity walk run EVERY cycle** (5 s), not every fifth: the TLSF assertion inside
  `block_locate_free` fires within seconds of a corruption appearing, so a 25-second window usually misses it. The
  walk is what makes a free-list corruption visible at all - `tlsf_check()` validates the `fl_bitmap`/`sl_bitmap`
  against the free lists, so `heap ok` means it, but only for the instant it ran. Because the other core is
  allocating throughout, a single `CORRUPT` is a strong suspicion rather than a proof; the reading that matters is a
  `CORRUPT` followed by a panic. **A `CORRUPT` reading is stashed in RTC memory**
  (`coredump::noteHeapCorruption()`), which a panic's `RTC_SW_CPU_RST` does not clear - the same mechanism
  `recoveryReboots` uses. The next boot's `coredump::archive()` prints it **above** the crashdump text, so the file
  says the heap was already broken before the allocation that tripped over it.
- **LittleFS and PSRAM lines** stay rate-limited by `CORE_MONITOR_ETC_LOOPS` (default 5 cycles = 25 s).
- **The monitor does not measure audio.** It counts the display task and the Arduino `loop()`; on the common builds
  both are pinned to core 1, so a `Core layout: core0 (Audio)` line means core 0 carries no counter at all and its
  load has to be read from the `[PSRAM] Audio buffered` figure instead.
- **Each group ends with a blank line** via `SERIALLOGLF()` - a prefix-free `serialLog("%s", "")` in
  `core/logging.cpp`, so serial and telnet both get a bare CRLF.

Implementation: `src/displays/tools/dspstats.h` (counter declarations plus increment helpers, no-ops when
`CORE_MONITOR` is undefined), `src/core/display.cpp` (defines the counters beside `cmDspLoopCount`; the display task
reports its own core on every iteration), `src/main.cpp` (reads and resets them, times the main loop with
`micros()`, prints the lines above plus the trailing blank line).
