> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## `src/core/sdmanager.h` / `sdmanager.cpp`

### Mount, presence and the FS wrapper
- `SDManager sdman` owns mount/retry/unmount, card-present checks, the recursive scan and the SD playlist/index
  creation. `start()` tries up to 4 mount calls and returns early on success (delays only between retries).
  Progress and errors use `SERIALLOGDOT` / `ERRORLOG`. Consumed by config/player for SD mode.
- **Two transports, one object.** `SDManager`'s base is `fs::SDMMCFS` under `SD_USE_MMC` and `fs::SDFS` otherwise
  (`SDMAN_FS_BASE`); both derive from `fs::FS`, so `sdman` is consumed as `fs::FS&` by `Config::SDPLFS()` and
  `Audio::connecttoFS()`.
  - SPI: `SDREALSPI` is `SPIB` when `SD_SPI == 'B'` and `SPIB_SCK` defined, else `SPIA`. Both buses are
    initialised in `Config::init()` before `start()`; no `SPIClass` in `sdmanager.cpp`.
  - SDMMC: `setPins()` with 3 pins (1-bit) or 6 (4-bit, chosen by `SDMMC_D1 == 255`), then
    `begin("/sdcard", mode1bit, false, freq)`. `mode1bit` must match the pin count. No SPI bus is touched;
    `ERRORLOG("SDMMC mount failed")` when all retries fail.
- **Never name an `fs` type unqualified here.** `FSImplPtr` is `fs::FSImplPtr`; `SD_MMC.h` closes its namespace with
  no using-directive, so an unqualified constructor parameter fails only on the MMC branch (`expected ')' before
  'impl'`). The constructor parameter and `sdman` are qualified and `sdmanager.h` includes `<FS.h>` itself;
  `vfs_api.h` would fix it only by leaking `using namespace fs` and its headers into every TU.
- **Presence is transport-specific.** `cardPresent()` probes `sectorSize()`/`readRAW()` on SPI (via
  `diskio_impl.h`, under `#if !defined(SD_USE_MMC)`) and uses `cardSize() > 0` on SDMMC (no raw-sector API).
- **`cardPresentStable()` is the debounced probe and the ONE owner of the strike count.** It reports the card gone
  only after `SDMAN_CARD_GONE_STRIKES` (3) consecutive failures and resets the count on any success; the probe is
  rate-limited to `SDMAN_CARD_PROBE_MS` (1 s) inside `SDManager`. `grantPresenceGrace()` resets the count and holds
  the probe off for `SDMAN_CARD_CHECK_GRACE_MS` (3 s) - `filemanager`'s `leave()` calls it because the freshly
  remounted card's first raw read is the one that used to fail; `presenceProbeAllowed()` gates the player's check.
- `player.cpp`'s `PR_CHECKSD` must use `cardPresentStable()`, never a single raw probe: one busy read used to drop
  SD mode to web right after a delete batch.
- The three probe macros live in `sdmanager.h`, not `filemanager.h`: SDManager owns the probe.
- **SD CS** is `SD_CS`, guarded `#if SD_CS!=255`; `254` is the SDMMC sentinel and must never reach a GPIO call
  (`Startup::deassertCsPins()` skips it; `Config::bootInfo()` logs the SDMMC pins/mode instead of `SD_SPI`/`SD_CS`).

### The index pair: complete or absent
- **The index is written complete or not at all, and its existence means "a walk finished".** The pair is built as
  the `.tmp` twins of `PLAYLIST_SD_PATH` and `INDEX_SD_PATH` and renamed into place as the last act of
  `indexSDPlaylist()`, so an unfinished build leaves no index: nothing to detect or clean up, and the next entry
  rebuilds like a never-indexed card. A pair already on the card stays usable until the swap; only a reset between
  the two renames is inconsistent, and the reader's checks catch that.
- `listSD()` returns `bool` and reports every way a walk can stop early (a directory that will not open, a failed
  allocation, a short write to either file, a failing recursion) because an empty next-name cannot tell a card error
  from a directory end. The swap happens only when the walk finished, both files are open and
  `index.size() == _sdFCount * 4`.
- **Reader validation** in `Config::initSDPlaylist()`: the magic, `storedCount * 4 + 8 == size` and
  `storedCount == sdman.countAudioFiles()` (it re-counts the card). A half-built index stamped with a footer used to
  be read as a real station count by `playlistLength()` (index size minus the 8-byte footer, over 4), so SD mode
  played a truncated list.
- **A failed build is a debt, not a loss.** `FileManager::loop()` re-arms it when the index is still missing, after a
  4 s delay and at most twice, resetting the count on a build that wrote an index - the same "no index means build
  one" predicate mode entry uses.
- **`_endsWith()` compares the whole suffix** (dropping its last character let `.mp4` pass as `.mp3`, `.ogv` as
  `.ogg`, `.m4b` as `.m4a`, truncated `.flac` as `.flaX`-style, so video files were indexed as tracks and a walk
  failed halfway on a mixed card).

## `src/core/filemanager.h` / `filemanager.cpp` (SD card manager mode)

### Lifecycle: enter, leave, idle
- Runtime-only browse/edit mode, compiled under `#ifdef USE_SD`. `SDMAN_AUTO_EXIT_MS` (180000) lives in
  `filemanager.h` under `#ifndef` rather than `options.h` (Rule #3), so a `myoptions.h` can override it.
- `FileManager filemanager` is the global. `enter()` returns bool, stops the player, mounts the card if needed, sets
  the active flag and asks the display for `SDMAN`. `leave(bool resumeAudio = true)` clears the flag, asks for
  `PLAYER`, grants the presence grace and (under SmartStart) hands audio back. `loop()` (from `main.cpp`) asks the
  shared debounced probe, redraws the countdown once a second and runs the idle timeout.
- **A mount from scratch refuses the mode when there is no card**: `enter()` returns false, logs one line and
  changes nothing (no stop, no display change, no `_active`); `hEnterApi()` answers 409 `no_card`. The mount runs
  BEFORE the stop only on that path; an already-mounted card must not be remounted until the player is stopped,
  because the step-down discards every handle.
- **The mode hands back only the playback it took.** `_wasPlaying = player.isRunning() || player.isPaused()` is
  captured on the transition into the mode only: SmartStart must not turn the player's own stop into playback, and a
  reload or second tab calling `/sdman/enter` again must not redo the stop or recapture after the stop. Everything
  else in `enter()` (on-demand mount, clock refresh) is idempotent on purpose. `leave()` resumes
  `player.resumeLastWebSource()` for `PM_WEB` or `{PR_PLAY, config.lastStation()}` otherwise; there is no byte
  offset to keep (implicit SD resume was removed 2026.11.28, so the track restarts). Done and the idle timeout both
  resume; only the card-gone exit calls `leave(false)`.
- **A changed card never resumes.** `_cardChanged`, set by every mutation through `markCardChanged()`, suppresses
  the **card** resume in `leave()` only: a station number indexes the CSV, so after a delete it points at another
  file, and the re-index picks a station at random. A web stream is untouched, so SmartStart still hands it back.
- **Never remount while anything can still hold a handle.** The manager's clock change is a remount, and
  `SD.end()` discards every open handle. `enter()` calls `player.stopSync()` (which closes the audio file
  synchronously) before the remount and reads `_wasPlaying` before that stop; `leave()` closes `_listDir` before
  remounting back to `SDSPISPEED`. Rule: a remount is a mode boundary - every handle the boundary's own side owns
  is closed before it, and the ones it does not own (the player's) are closed by the owner synchronously.
- **The manager always hands back to SD mode.** `leave()` forces `play_mode = PM_SDCARD` + `syncSDFS()` (when the
  card is mounted) before the resume decision; the web branch is gone - this mode edits the CARD.
- **One idle clock, shared by every client.** `_lastActivity` is one device value; `enter()` refreshes it **before**
  its own `if (_active) return`, so a second tab loading the page silently restarts the 180 s clock (the
  `open (...)` line prints only on the transition into the mode). The page's `scheduleIdleReload()` is armed only by
  responses carrying `idle`; an expired tab navigates to "/", which `handleIndex` redirects to `/sdmanager.html`
  while the mode is open, re-entering the mode and resetting the device clock. The user-driven reset is
  `keepAlive()` on document click (1000 ms floor) and keydown (15000 ms), both via `/sdman/info`. A native file
  picker leaves no event; the opening click bought the 180 s.
- **The idle redirect is judged when it fires, and held for a whole batch.** `scheduleIdleReload()` tests
  `state.batch` inside the timer callback, not `state.uploading` when arming (the delay is the whole idle window,
  so an early timer could fire mid-batch); `keepAlive()` respects it too and only `done()` clears it.
- **The countdown is drawn only below `SDMAN_COUNTDOWN_FROM_MS` (2 minutes), from the user clock** via
  `idleRemainingMs()`. The upload deadline is still enforced by the stall branch; while an upload or delete runs
  the line is blank, so the remaining number reads as a no-activity timer. `TextWidget::setText()` early-returns on
  an equal string; the hidden countdown's blank is re-asserted with `TextWidget::repaint()` every tick from
  `Display::sdmanCountdown()` (the two transitions are logged with the remaining time).
- **An upload HOLDS the mode open; a stalled upload is the only early release.** The idle branch in `loop()` is
  guarded by `!uploadOpen()`, and the stall branch abandons a quiet transfer (`uploadOpen() && uploadIdleMs() >=
  SDMAN_UPLOAD_STALL_MS`; 120 s while it can still succeed, 3 s once a chunk has failed, overridable). `hDone()`
  refuses with 409 `uploading` while `uploadOpen()` is true and with 409 `busy` while a delete batch holds
  `markBusy(true)`; `leave()` clears the flag as a backstop.
- **Closing a `File` while another task is inside it is the cross-task hazard** (`_upInWrite`): the stall branch
  does nothing while a write executes, only marks the reason (`stalled`) so the transfer ends at its next step; a
  wedged write is left to the task watchdog, fed outside the write. `abortUpload()` is the single owner of an upload
  that will not finish: it always sets the reason before closing and always removes the partial, and its line names
  the byte count.
- **Every close names its cause.** `leave()` takes a `why` string; `hDone()` logs `closing on request (Done button)`,
  the idle branch logs the tested numbers, the card-gone branch logs its strike count. The idle branch re-tests
  `_active` because `idleRemainingMs()` is also zero when inactive. A Done press from another tab/device is refused
  with 409 `uploading` without `touch()`ing the clock, and the page shows `msg_upload_in_progress` instead of
  navigating.
- **Entry works in AP mode.** The `network.status != CONNECTED` guard was removed: `_switchMode()` refuses every
  mode change while the status is neither `CONNECTED` nor `SDOFFLINE`, so the AP screen is never taken over;
  SD-offline needs no test of its own (`NetServer::begin()` returns before the web server starts).
- **Coupling while open**: `controls.cpp` returns early on every physical input path (both encoder loops, the IR loop
  and number entry, click/double-click/long-press callbacks, `controlsEvent()`); `display.cpp` `_switchMode()`
  refuses any mode other than `PLAYER`/`SDMAN`; `commandhandler.cpp` drops commands; `Player::_play()` refuses
  playback; `startup.cpp`'s async services task parks (released by itself when the manager closes, within one
  2-second poll). Holding the park does not affect the boot-stable proof, which counts from `_webUpMs`
  (`core-config-and-startup.md`).
- **Encoder guards drain, not merely return**: `encoderChanged()` is delta-since-last-call, so skipping a session
  delivers every detent as one `int8_t` delta on the first loop after close (a volume slam or phantom station
  step); the long-press-stop guard also clears `lpId`, because `Controls::loop()` keeps calling
  `onBtnDuringLongPress()` while that latch is set.

### Mutations and the derived pair
- Mutations are POST-only and each calls `invalidateSdIndex()` (removes `INDEX_SD_PATH`), so playlists and the index
  are rebuilt rather than trusted after an edit.
- **The derived pair is dropped only when the playable set can have changed.** `playlistsd.csv` (the rows) and
  `indexsd.dat` (4 bytes per audio file plus an 8-byte footer `[magic 0x1867][count]`) are one object in two files.
  `dropSdDerivedFiles(bool audioChanged)` deletes both and sets `_cardChanged` only when `audioChanged`; keeping
  them does NOT call `markCardChanged()` and logs nothing, while the drop line prints once per session. Callers:
  upload asks `sdman.isAudioName(target)`; delete asks of each path and treats a DIRECTORY as unknown; rename asks
  of both names; a new folder is never audio-affecting.
- **The extension test is one function, `SDManager::isAudioName()`**: `.mp3 .m4a .aac .wav .flac .ogg .opus`. Both
  `listSD()` and `_countAudioFilesRecursive()` call it (each carried a copy and a `strlwr()` that lowercased the
  caller's buffer; the dead `_endsWith()` helper went with them).
- **The pair is validated together on the way in.** `initSDPlaylist()` checks the index (magic, size, count) and
  the playlist beside it: a row is `<name>\t<path>\t0\r\n`, the shortest possible row (`a.mp3` at the root) is
  16 bytes, so a CSV smaller than 16 bytes per track forces a re-index. An empty card is not that case - its count
  is 0 and a 0-byte playlist is correct.
- **Mutations owe ONE re-index, paid after the mode closes.** Nothing walks the card while the manager is open.
  `FileManager::loop()` (called by `main.cpp` whether or not the mode is open) runs it: `SDINDEXSTART` + `SDCHANGE`,
  a retry and a named `[Warning]` if that handshake does not arrive, a forced `config.initSDPlaylist(true)`, a
  `PLAYLIST` notification, then `SDINDEXDONE` back to `PLAYER`. A hundred deletes therefore cost one walk instead of
  a hundred; no request handler blocks AsyncTCP on it; if the card left the slot the bit is dropped. The counting
  screen is held by the display's queue (`core-display.md`).
- **One walk, one visible path.** `SDManager::indexSDPlaylist()` is single flight: `_indexing` (cleared on every exit
  by a guard object) refuses and logs a second caller, because this block and the WebUI playlist save at
  `PLAYLISTSAVED` both write the same temp pair. `Player::_play()` refuses while `filemanager.rebuilding()`; the
  player's "File not found" self-heal calls `filemanager.markCardChanged()` instead of walking on the player task.
  `indexSDPlaylist()` creates the SD data folder if missing and logs plainly if it cannot: FATFS cannot create a
  file in a directory that does not exist (that failure once returned without a word, so SD mode reported
  `no playable station` for ever while uploads still worked).
- **The walk announces itself with one boolean.** `PLAYLISTREADY` carries `filemanager.rebuilding()`:
  `FileManager::loop()` sets `_rebuilding = true` and sends the request before the first flash write, clears it with
  a second request at the end (sent even when the build failed). The client-connect notice hands out the same flag,
  so a tab that connects mid-walk behaves like the one that started it.
- **A card with nothing playable is a state, not an error.** `Utility::loadStation()` returns the result of the
  entry read (not unconditional true); `_play()` refuses a card-mode play with an empty url (`nothing to play:
  station N has no file`); `Config::initPlaylistMode()` installs the `ehRadio` placeholder when
  `_lastStation > 0 && utility.loadStation(_lastStation)` fails (a count is not the test); `initSDPlaylist()` applies
  the same state when a re-index leaves the list empty. One helper, `setNoStationState()`: url cleared,
  `name = "ehRadio"`, `config.setTitle("")`.
- **The three text lines are derived and none repaints on its own**: `_station()` renders the meta line from
  `config.station.name`; `_title()` renders both title lines from `config.station.title`, split on `" - "`. Anything
  that rewrites those fields must request the repaint: `initPlaylistMode()` sends both at its end, `changeMode()`
  sends `NEWTITLE` beside `NEWSTATION`, the FileManager post-exit re-index sends both *after* it switches back to
  `PLAYER`. `Player::_stop()` skips its `L10N_MSG_STOPPED` title when `config.station.url[0] == '\0'` (an empty url
  is the no-play state), so a stop does not overwrite the placeholder.

### Page, routes and status
- **The page is `data/www/sdmanager.html` and keeps that address for the whole session.** While the mode is open
  `handleIndex` redirects "/" to it (a bookmark, second tab, captive portal or HA link lands on the manager). A
  redirect, not the page body at "/": the manager then has one address, its own reloads never depend on the device's
  mode at that instant, and the root response stays a constant. `handleNotFound` does not redirect
  `/sdmanager.html`; the page does not `location.replace('/')`.
- **Routes**: `/sdman/enter` (GET), `/sdman/done` (POST), `/sdman/info`, `/sdman/list`, `/sdman/mkdir`,
  `/sdman/rename`, `/sdman/move`, `/sdman/delete` (POST, selection in the body), `/sdman/download`, `/sdman/upload`
  (POST with its own chunk handler). Every handler except `enter`/`done` calls `requireActive()`, which answers 409
  `not_active` (session ended - the page re-enters) or 409 `no_card` (no card - the page leaves the manager).
- **There is no route at bare `/sdman`.** `AsyncURIMatcher::matches()` treats a plain URI as exact or prefix+"/", so
  a handler at `/sdman` also matched `/sdman/list`; `/sdman/enter` is the only way in.
- **`SDMANACTIVE` keeps every client in step**: a `requestType_e` carrying `{"sdmanactive":0|1}` from
  `filemanager.active()`, sent by `enter()` once `_active` is true and by `leave()` once the exit is real, so every
  close is covered in one place (Done, idle timeout, card removed, another tab/box). A connecting client gets the
  current value in `onWsEvent` beside `GETBATTERY`. `sdmanager.html` opens `/ws` and returns to "/" on the 1->0
  transition ONLY (a connect-time 0 never acts). `playermode` is not reused (`leave()` forces `PM_SDCARD`); polling
  was rejected because `/sdman/info` touches the idle clock. The `no_card` request paths remain the fallback.
- **Protection**: `isProtected()` covers `SD_DATA_DIR` (`/ehradio.data`) and anything under it - the only protected
  folder. `/` (the root) is refused by name in `hDelete()`, which is the one guard against a recursive wipe; `/data`,
  the old name, is ordinary clutter the user may delete. Browsing is always allowed; the page dims the controls.
- **Error codes are stable strings** mapped in the page's `errText()`: `protected`, `exists`, `no_space` (507),
  `not_found`, `no_card`, `bad_name`, `no_dir`, `not_dir`, `not_active`, `failed`; handlers also use `bad_path`,
  `bad_target`, `in_use`, `uploading`, `busy`, `write_failed`, `cut_off`, `card_fault`, `resume_refused`.
- **One walker at a time**: `/sdman/list` uses a chunked response whose filler keeps the directory handle in
  module-static state (`_listDir`/`_listDone`) between callbacks; `hList()` answers 409 `busy` while a listing is in
  flight (within `SDMAN_LIST_ABANDON_MS` = 5000 ms of its start) and 409 `uploading` while an upload holds
  `_upFile`. The page retries those quietly. The walk feeds the watchdog every eight entries; `_listT0`/`_listDone`
  is why a torn-down response does not wedge the next one.
- **Figures are recomputed on every request, never cached** - `usedBytes()` is the walk, the total comes from
  `cardSize()` (the CSD, instant), and the cost is logged (`figures: used X of Y, N ms`, `walked N entries in M ms`).
  `Disk used: <used> of <total> bytes (<ms> ms walk)` is said only when the figure changes or the walk exceeds
  `SDMAN_INFO_SLOW_MS` (20 ms).
- **Delete** takes the whole selection as a newline-separated body and walks it once. Refusals (protected or in use)
  and failures (missing, rmdir failed) share one `failed` counter in `{"ok":<bool>,"deleted":N,"failed":M}`; the log
  keeps them apart. Child names are collected before removal (deleting during a directory walk advances the position
  under the removal). The batch sets `markBusy(true)` and calls `player.loop()` once per item (queue drain, below).
  `isPlaying()` refusals stay in rename, delete and upload as a backstop.
- **The player header's SD badge is the entry point**: `player.html` wraps the badge in
  `div.gb.nb.local[data-command="sdfilemanager"]`; `script.js` navigates to `/sdmanager.html` (the page opens the
  mode itself). The id (`sdmanbtn`) is on the **wrapper**, not the glyph - the playermode handler shows/hides it, and
  a wrapper left visible is an invisible hot spot over the playlist glyph. `#toggleplaylist.sd-mode { pointer-events:
  none; }` and `#toggleplaylist.sd-mode .gb { pointer-events: auto; }` restore the badge's hit-test in SD mode. No
  `sdinit` gate is needed (a non-SD build never sets `modesd`).

### Uploads: streaming, verification, retries
- **One file per request**, multipart, streamed straight to the card with no RAM buffer. `path` and `name` choose
  the target (`name` wins over the multipart filename). Replace (no `skip`) opens with `FILE_WRITE` (truncates) and
  has no `exists()` test; `skip=1` leaves an existing name untouched with `{"ok":true,"skipped":true}` and does not
  touch the index. Free space is measured *after* the truncating open (the open releases the replacement's room);
  exceeding it fails 507 and removes the partial.
- **The abandoned open handle**: there is no `UPLOAD_FILE_ABORTED`, so a cut-off upload leaves the handle open and
  the file half-written; the next request closes it at `index == 0` before opening anything, and the log names the
  previous target and its byte count. `hUploadDone()` closes a still-open handle and answers 409 `cut_off`. The page
  retries a network-level failure once and continues the batch.
- **A write's return value is what the STREAM accepted, not what reached the card.** `onUploadChunk()` checks
  `_upFile.write(data, len)` and answers 500 `write_failed` when fewer bytes landed; it also stamps
  `filemanager.touch()` AND `sdFeedWatchdog()` on every chunk (AsyncTCP is subscribed to the watchdog).
  `hUploadDone()` re-opens the target by name and compares `size()` with `_upBytes`, answering 500 `write_failed`
  with the file removed when they differ. **Rule**: never report a write done on its return value alone; measure the
  file. Verification runs every `SDMAN_UPLOAD_VERIFY_BYTES` (64 KB): `flush()` then `size()`.
- **Retry budget follows the transfer, not a flat count**: `SDMAN_UPLOAD_RETRY_BURST` (4) consecutive refusals with
  no success between them fails the file at once (`burst - the card is not recovering`); otherwise the budget is
  `SDMAN_UPLOAD_RETRY_FLOOR` (8) plus one per `SDMAN_UPLOAD_RETRY_PER_BYTES` (64 KB) written (`rescue budget
  reached`). Only the first rescue is logged per file, the rest counted. A retry waits `SDMAN_UPLOAD_RETRY_DELAY_MS`
  (2 ms) first; the page's pause grows with consecutive refusals (2, 4, 8, 16, 32, 50 ms, capped by
  `SDMAN_UPLOAD_RETRY_MAX_DELAY_MS`).
- **Both failure shapes are rescued**: `wrote == 0` (nothing accepted, the stream has not moved) is re-issued; a
  short write whose verified card position is still at or ahead of `_upBytes` rewinds to `size()` and re-sends the
  tail. Only a shortfall reaching past the bytes we still hold fails the file. A rescue is proved (flush + `size()`)
  on the same chunk, not at the next checkpoint.
- **A lagging card ends the transfer; the browser re-sends.** The size is read, the card gets
  `SDMAN_UPLOAD_LAG_SETTLE_MS` (50 ms) to settle, and it is read again; only a shortfall that survives the pause
  fails the file, with the reason `card_lagging`, logging how far behind. That reason, `write_failed` and `cut_off`
  are retryable in the page; a protected name, no space, or a refusal the page itself caused is not.
- **The stall window has two values**: `SDMAN_UPLOAD_STALL_MS` (120 s) while the transfer can still succeed;
  `SDMAN_UPLOAD_STALL_FAILED_MS` (1 s) once a chunk has failed (the file is lost; do not keep the WebUI locked for
  the healthy window). The stall branch in `loop()` enforces it. The page's watcher runs every 2000 ms and
  `waitForRelease()` polls `/sdman/info?up=1` every 1000 ms, so the page - not the device window - gates the retry
  cadence; `/sdman/info?up=1` touches no card (`open`, `lost`, `up`, `landed`), while the figures body walks FAT.
- **Resume on retry (built)**: the device keeps a partial when the card ended the transfer (`write_failed`,
  `card_lagging`, `stalled`) and answers `landed: N` - the last position the 64 KB verification proved, never the
  accepted byte count. The page remembers `landed` per file and sends `f.slice(landed)` with `offset=landed`. The
  device accepts the offset only if it equals the value advertised for the same path, opens with `r+` (no truncate),
  seeks and continues; a mismatch is refused as `resume_refused` (retryable; the page drops its figure and sends the
  whole file). `_upVerified` is the card's own `size()` after flush, floored to the assembly unit by
  `resumeFloor()`. A file kept for a resume is a loan: `discardResume()` forgets the record and deletes the file
  when another file starts and from `leave()`; a partial is kept only when a verified position exists, anything else
  removes it. A resume takes precedence over Skip Existing on both sides (`canResume` is computed before the refusal
  chain in `onUploadChunk` and gates the skip branch; the page bypasses its own pre-check for a file it holds a
  `landed` offset for).
- **Page-side accounting**: the attempt ceiling scales with the file -
  `attemptCeiling(size) = min(max(MAX_ATTEMPTS 8, ceil(size / ATTEMPT_BYTES 256 KB)), MAX_ATTEMPTS_HARD 200)` - while
  `MAX_STALLED_TRIES` (3) is the size-independent no-progress guard: a retry that moved by `PROGRESS_BYTES` (32 KB)
  or more is free, less spends a stalled try. Progress is per file: `from + loaded` over `f.size`, a device loss
  freezes it at `landed / f.size`, and a per-NAME high-water mark stops the bar moving backwards (reset by `busy()`
  and on a name change). A retried file that lands clears its `sending it again: <file>` notice - a message that
  describes a state is withdrawn when that state ends. One batch summary at the end counts files, never names
  (`msg_files_upload_failed`, `msg_files_upload_skipped`); `xhr.onerror` counts into it without the reload.
- **Busy state and overlay**: `busy(on, text)` and `busyUpload()` toggle a `busy` class on `<body>` beside the
  overlay; `.fb` and `input` under it are dimmed with `pointer-events: none`. `busy()` calls `armDelete(false)` so
  the Delete button's "Delete 3?" wording belongs to the press that armed it.
- **The status line lives in state, not in the element**: `notice()` writes `state.notice`, `paintNotice()` renders
  it; the listing's success path and `render()` do not clear it. What clears it: a new message, leaving the folder,
  or a capture-phase press on any button under the list (before the button's own handler). No timer - an expiring
  message is the bug this exists to fix. The protected-folder banner is the one `sticky` derived message, flagged
  as an error too.
- **The page watches upload PROGRESS** (`UPLOAD_STALL_MS` = 20 s aborts a file whose progress has not moved; `onabort`
  gets the same single retry as a dropped connection). There is no event for a stalled transfer: the device answers
  nothing until the last byte, so `xhr.timeout` cannot fire.
- **`abortUpload()` never overwrites a reason that is already set**, and the stall branch prints the quiet time it
  tested; `_upReason` is set before the close. `abortUpload()`/`hUploadDone()` both fold per-file totals through
  `fileFoldAttempt()` (guarded static `_fileFolded` called at the top of both while `_upPath` is set; `_upBytes` is
  deliberately not zeroed by `abortUpload()`, which is what tells a retry of the same file from a new one).

### Card, bus and timing findings (traps)
- **The SD bus is shared; gate and rate-limit anything that touches it from outside the operation that owns it.**
  `FileManager::loop()` used to call `sdman.cardPresent()` every iteration (~60 Hz), each a raw `readRAW()` on SPI,
  while AsyncTCP wrote to the same card - and 60 Hz spent the 3-strike debounce inside 50 ms. The probe is skipped
  while an upload is open or a delete batch runs and is limited to once a second by `_lastCardCheckMs`.
- **Do not tune `SDSPISPEED` globally.** Measured at 20, 30 and 40 MHz the write throughput was the same (~135 KB/s,
  card-limited: ~4 ms per 512-byte sector), while the clock does affect **reads**, which high-bitrate FLAC streaming
  needs - do not lock in 20000000 for playback. `SDSPISPEED_MANAGER` (10000000) is the manager's session clock,
  applied by `enter()` and restored to `SDSPISPEED` by `leave()` before the card goes back to the player. One clock
  for the whole session, because a speed change is a REMOUNT and a remount discards handles. An automatic
  step-down (halving the clock on resumes) was built, tested and removed: a budget card failed at the same offset
  across a 64x clock range. The kept part: `ensureSpeed()` falls back to the clock that worked and keeps the card
  mounted.
- **The card's ALLOCATION UNIT (cluster) decides whether a marginal card copes.** `SDManager::allocationUnit()` reads
  `csize * ssize` from the volume `f_getfree()` returns, once per mount (`0` reported as `unknown`); it is printed
  on the `Open (...)` line and carried in `/sdman/info`; `ff.h` is included unconditionally for it. Cheap cards
  failed at 8 KB units and were clean at 512 B; a branded card was fine at 16 KB. Reformatting to 512 B is the
  workaround; the cluster assembly below is the cure. `SDMAN_WRITE_SECTOR` (sector alignment) was refuted and
  removed - the unit that matters is the CLUSTER.
- **Cluster assembly (CMD25)**: `filemanager.cpp` holds incoming bytes until a whole allocation unit is ready and
  writes it in one call; FatFs's multi-sector path then issues one `WRITE_MULTIPLE_BLOCK` (CMD25) per cluster
  instead of one CMD24 per 512 B. Unit is the card's cluster size, capped at `SDMAN_ASM_UNIT_MAX` (64 KB); a
  512-byte card stands aside and says so once. One buffer of `unit + SDMAN_ASM_SLACK`, taken when an upload opens (a
  refused or skipped file never pays), reused across the batch, released when the manager closes; PSRAM first, then
  internal heap, both logged; not `.bss`. Accounting follows the WRITE, not the arrival (`_upBytes`/`_upVerified`),
  which is why `resumeFloor()` rounds to the assembly unit and the tail flush (`sdFlushTail()`) runs at the end and
  before the final size check. It reduces refusals but does not eliminate them - keep the whole recovery path
  (refusal rescue with backoff/budget, short-write repair, checkpoints, stall release, resume).
- **Transport verdict**: same card and batch, 4-bit and 1-bit SDMMC landed every file with zero refusals where SPI
  refused per batch; throughput spread between sessions exceeds the transport difference, so the refusals are the
  SPI transport's (a command round trip per sector). Recommend SDMMC where pins can be dedicated, SPI as the
  universal fallback. Caveat measured on es3c28p: SDMMC sessions showed main-loop stalls of 628-1896 ms that the SPI
  build does not, worst stage `controls` - investigate before recommending it without qualification.
- **The main-loop stalls are NOT the allocation unit**: they appear at 512 B too, are absent from one slow 16 KB
  run, and were recorded during a delete burst with `playerQueue overflow` (no upload at all); a good 16 KB run had
  `ESPFileUpdater` writing LittleFS during the upload. The fit is contention on the shared flash/card paths, not
  the format. **NOT FIXED** - the fix shape is to defer a flash write while an upload is open, the way the manager
  defers its re-index.
- **`playerQueue overflow`**: `Player::sendCommand()` drops a command and logs `request.type` (1 PLAY, 2 STOP,
  3 PREV, 4 NEXT, 5 VOL, 6 CHECKSD, 7 VUTONUS, 8 BURL, 9 TOGGLE) when the 10-slot `playerQueue` is still full after
  `PLQ_SEND_DELAY` (100 ms). The only drain is `player.loop()` in `loop()`, gated on `status == CONNECTED ||
  SDOFFLINE`, plus two opportunistic calls in `SDManager::listSD()`. Producers are the 1 Hz
  `ctimer.attach(1, ticks)` (the `attach()` unit is SECONDS; the "1ms" comment in `startup.cpp` is stale) with
  `divrssi` halving it. `hDelete()`'s batch loop drains once per item, as the index walk does. **Open**: `SOFT_AP`
  and `FAILED` are outside the drain gate while `ticks()` is not gated on status - commands accumulate, get dropped,
  and a stale one can fire after reconnect; `config.changeMode()`'s `player.resetQueue()` is the existing answer.
- **Watchdog**: `sdFeedWatchdog()` in `sdmanager.h` (`esp_task_wdt_reset()` plus one tick, so other tasks run) is
  called from every long card walk: the listing filler every eight entries, either side of the FAT walk, both index
  walks (`listSD()`, `_countAudioFilesRecursive()`), `removeRecursive()`'s two loops (name collection and delete
  recursion), the delete batch loop, and every upload chunk. AsyncTCP subscribes its task to the watchdog
  (`CONFIG_ASYNC_TCP_USE_WDT 1` in `options_overrides.h`), turning a handler wedged on a stalled SD call into an
  automatic reboot; the cost is the library's 33-200 us per TCP event; `myoptions.h` can switch it off through the
  force-include. Where the caller is not subscribed the reset reports `ESP_ERR_NOT_FOUND` and is harmless.
  **Rule**: every long card operation reachable from a web handler feeds the watchdog and stamps the idle clock.
- **Logging in `filemanager.cpp`**: (1) `ERRORLOG` is for a LOSS only (nothing vouchable, no partial kept);
  recoverable failures are ordinary `FUNCTIONLOG` lines. (2) One line per upload -
  `Finished Upload <file> (N bytes moved in T, R KB/s, A attempt(s), X refused chunk(s) rescued, Y partial(s)
  recovered)` - per-file totals accumulated across attempts; the request-finished line prints only when it says
  something the outcome cannot. `_upBytes - _upResumedFrom` is the bytes moved; times print in seconds. (3) One
  close line with its `why`. (4) Capitalise the first word. (5) A line that reports a measurement reads the value
  ONCE and prints what it tested, and clamps a clock subtraction (`millis() - stamp` wraps to 4294967289 ms when the
  stamp is written between the reads). (6) A superseded request's chunks are dropped by multipart index (the index
  restarts at 0 for every request; a chunk below the highest seen is the tail of an abandoned request), dropped
  before the clock is stamped.
- **Diagnostics must never read through a handle already decided invalid**: `indexSDPlaylist()`'s failure line once
  read a handle after closing it and printed memory contents as sizes. The open result is now captured at the open,
  each failure carries its `errno`, the walk counts `_walkEntries`/`_walkDirs`, and both temp files are re-opened by
  name for a card-derived size (`sdFileSize()`).

### Storage paths
- **The SD card's data folder is `/ehradio.data` (`SD_DATA_DIR` in `config.h`), NOT LittleFS's `/data`.**
  `PLAYLIST_SD_PATH`, `INDEX_SD_PATH` and their `.tmp` twins are derived from it by concatenation. The five LittleFS
  paths (`PLAYLIST_PATH`, `SSIDS_PATH`, `VERSION_PATH`, `TMP_PATH`, `INDEX_PATH`) did NOT move - they are web
  endpoints. An existing card keeps its old `/data` until the new folder is created and the index rebuilt; nothing
  migrates or deletes it, and `/data` is not protected. The page has its own copy of the name (`sdmanager.html`'s
  lock test) and it does not move with the macro.
