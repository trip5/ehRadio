> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## `src/core/player.h` / `player.cpp`

### Responsibilities, volume and dB cut
- `player.h` declares the command queue, playback API and status. `player.cpp` initializes the codec/I2S/VS1053,
  handles queued commands (`PR_PLAY`, `PR_STOP`, `PR_VOL`, ...), the station play/stop/toggle/next/prev flow,
  exact-match-first URL routing (`queueResolvedUrl`, `resumeLastWebSource`), SD/web mode differences, error
  reporting and display/net updates, and direct lifecycle side effects for `rgbled` and `backlightControls`.
- **Volume conversion (`volToI2S`) is for the knob only**: it no longer knows the station, so both branches are a
  plain `0..VOLUME_SCALE` curve (the ES8311 branch keeps its gamma). The per-station `dBcut` is a separate
  attenuation applied at the output stage by the audio library - which is why `_loadVol()` calls `setVolume()` then
  `_applyCut()`, and why `PR_VOL` delegates to `_loadVol()`.
- **Station cut** (`dBcut`: 0 = not measured, 1..24 dB attenuation): `PR_DBCUT` carries `(index << 16) | dB` and is
  accepted only for the loaded station; `setStationCut()` clamps and queues for the `dBcut` websocket command. The
  clamped value reaches the output through `Audio::setCutDb()` (I2S: `m_cutLin`, folded into `computeLimit()`;
  VS1053: a `SCI_VOL` offset, 0.5 dB/LSB), never through the volume curve.
- **`_applyCut()` is the only funnel and the only honour gate**: the number reaches the library while
  `config.getMode() == PM_WEB` **and** `config.store.dbcutauto || config.store.dbcutenable`; otherwise 0 dB is
  pushed and `_dbApplied` still carries the intended value. The mode test is load-bearing - `config.station` is
  reused for card playback, so its `dBcut` still holds the last web station's number (or the fade-in start when
  that number is -1), and a file on the card must never be attenuated. `PR_CUTRESET` (`Player::refreshCut()`, sent
  by both switch commands) re-runs `_loadVol()` so a switch is heard on the station already playing, and does not
  clear mute the way `PR_VOL` does.
- **The learn loop** (`_dbcutTick()`, gated by `config.store.dbcutauto` - the behaviour only; the analysis stays
  compiled): `DB_IDLE` reads the stored value once; `DB_ESTIMATE` is `DBCUT_AUTO_ESTIMATE_WINDOWS` (3) x
  `DBCUT_AUTO_ESTIMATE_MS` (10 s) windows, each resetting the accumulator and holding the cut; `DB_CALCULATE` is
  two never-reset windows (`DBCUT_AUTO_CALCULATE1_MS` 5 min, `DBCUT_AUTO_CALCULATE2_MS` 10 min) that walk the cut
  half the remaining gap every `DBCUT_AUTO_ADJUST_MS` (10 s) and write at their boundary only when the value
  changes (`_dbLeaned()`); `DB_DONE` glides in `DBCUT_AUTO_STEP_DB` (0.1 dB every 200 ms) steps. A station with no
  cut fades in from `DBCUT_AUTO_START_DB` (12); one with a cut is held - unless `config.store.dbcutautoalways`
  (`DBCUT_AUTO_OVERWRITE`) is on. The target is `mean - DBCUT_AUTO_REF`, so a stream louder than the reference gets
  cut. Writes go to a one-shot task, never the audio task (a LittleFS rewrite would starve the DMA).
- **Command queue depth** is `xQueueCreate(10, ...)` (raised from 5) to prevent overflow during rapid mode-switch
  sequences (SD->web transitions) where `PR_STOP`, `PR_PLAY`, `PR_VUTONUS` arrive before the first is processed.
- **`mute()`**: a volume-0 toggle backed by `_muteVol`, using raw `getVolume()`/`setVolume()` so
  `config.store.volume` and the displayed volume are deliberately untouched. Shared by the physical mute buttons,
  the `mute` command and the IR mute button - the `DSP_DUMMY` suppression lives only at the physical-button call
  site. It **refuses to mute while `config.store.volume` is 0** (already silent, and the way back would restore
  0); unmuting is never refused. `isMuted()` is the only reader of `_muted`, and the WebUI mirrors it:
  `NetServer::loop()` compares it against `_muteSeen` and queues `MUTESTATE` on each transition, so the writers
  (`PR_VOL`, manual `PR_PLAY`, `PR_STOP`, two error paths, `clearMute()`) need no broadcast of their own.
- **The volume line is laid out with spaces**, not a control character: the number sits centred in a **three-cell
  field** (`" 5 "`, `" 42"`, `"100"`, an odd spare cell to the left), so the speaker keeps a fixed x at 1, 2 or 3
  digits. `voltxtFmt` supplies any suffix (`"%d%%"`), whose cells are added on top of the three; `""` means no
  number. The old 2px `0x1E` spacer is gone from `display.cpp`, `TextWidget`, and `DSP_PIXEL_SPACER`, so `icons.h`
  slot 30 is a free icon again. The footer glyph follows the same state: `Display::_updateVolume()` draws `\037`
  while `player.isMuted()` even though the stored volume is above 0, and `mute()` queues `DRAWVOL` because nothing
  else repaints that line. A mute that **ends** goes through `_clearMute()`, which clears the flag and queues
  `DRAWVOL` (the station change, stop, volume change, `playUrl()` and both connect failures call it; `clearMute()`
  on a mode change is exactly that call). `PR_PLAY`/`PR_STOP` do not repaint the volume line by themselves.
- `prev()` / `next()` / `toggle()` delegate retry cancellation to `network.cancelStreamRetry()`.
- **VS1053 SPI**: `Player::Player()` passes `&VS1053_SPIBUS` to `Audio(CS, DCS, DREQ, SPIClass*)`;
  `VS1053_SPIBUS` is the `SPIB`/`SPIA` object resolved by `options.h`. No `SPIClass` is declared in `player.cpp`
  or `player.h`.
- Coupling: updates the display queue and websocket state; uses `config` station and mode state; radio-browser
  click reporting is gated on `!network.lostPlaying` so automatic retry reconnects do not fire clicks (only
  explicit user-initiated plays do); calls `rgbled` and `backlightControls` directly on playback start/stop.

### Shuffle, `setReady()`, SD pause and the card
- **Shuffle is a keyed Feistel permutation with cycle-walking** over `1..n`: `_shuffleNext()` deals without repeats
  until the whole playlist has played, with **zero bytes per track** (one `uint32_t` counter is the entire state),
  and because the network is invertible `_shufflePrev()` steps back through the same walk ("the track that played
  three tracks ago" is `counter - 3` re-derived). The domain is the smallest **even-bit** power of two `>= n`, so
  fewer than half of all counters are skipped and a step costs two checks on average. A shuffle bag was rejected
  (4 bytes per track), and seeding a PRNG once cannot do this (reducing a large output space onto `n` repeats by
  the birthday bound whatever the period). The removed uniform-with-replacement draw could never pick the last
  track (`random(1, len)` excludes `max`), repeated, and had no `prev()` branch.
- **`setReady()` is the one place a mode entry decides the title lines** - the text a mode shows before anything
  has started playing in it. Called from `Config::changeMode()` (both directions, beside `NEWSTATION`/`NEWTITLE`),
  `SDManager::trySdRemount()` and the SD manager's close. It clears the player error and then writes the no-SD-card
  text when the boot is SD-offline with no card mounted, `[ready]` when `config.station.url` is non-empty, and
  **nothing** when there is no station at all (an emptied playlist or empty card keeps the blank of the "ehRadio
  and nothing else" state, because `[ready]` would promise a start that cannot come). The two remaining copies are
  deliberate: `display.cpp`'s runs before the playlist is loaded, and `commandhandler.cpp`'s is a `LOST`/`PLAYER`
  state decision, not a mode entry.
- **SD pause is a real pause**: `PR_PAUSE` -> `_pauseLocal()` calls `pauseResume()` and holds `InBuff`, `audiofile`
  and the decoded block; `_resumeLocal()` continues from the same sample. `PAUSED` is a third `plStatus_e`, so
  `isRunning()` is false (VU, screensaver and MQTT see a stopped player) while the file is still open.
  `Config::changeMode()`, `PR_CHECKSD` and `FileManager::enter()` treat `PAUSED` as active so the file is closed
  before any unmount; a false probe alarm does not auto-play it. There is no `sdResumePos`: only the SD slider sets
  `_resumeFilePos` + `_seekPending`, and `_play()` consumes that one explicit seek.
- **A silent audio stop is recorded, because nothing else can report one.** `Player::loop()`'s
  `!isRunning() && _status == PLAYING` gate prints one `Player` line (pos, duration, InBuff fill, `autoAdvance`,
  mode, card `ready`/strike pair) before it stops. That gate also fires on **every normal SD track change** (a
  clean EOF clears `m_f_running` inside `Audio::loop()` a few statements earlier), so `advance 1` with `pos` at
  the end of the file is a completed hand-over and `pos 0` is a dead handle - the line is the split between them.
  The audio callbacks cannot supply this: `AUDIO_INFO` is only produced by code no longer running once the
  library's `processLocalFile()` guard fails, and the EOF exit paths are gated on a valid `audiofile`, so a
  smeared handle prints nothing. **The card heartbeat is `SD_PLAY_TRACE_MS`** (default 30000, `0` disables), an
  `#ifndef` in `player.h` so `myoptions.h` can change it: one `SD` line per interval while a card file plays
  (`pos`, `buffer`, `card ready/strikes`), re-armed on every entry to playback.
- **`PR_CHECKSD` stops the file before it unmounts, and asks the card again before leaving the mode.** The probe
  shares the bus with the file being read, so three misses mean "busy" as easily as "gone": the branch closes the
  audio file first (`stopSync()`, 50 ms settle), re-probes once with nothing reading the card, then decides - a
  card that answers resumes with `PR_PLAY, lastStation()`, a card that does not drops to `PM_WEB` through
  `changeMode()` (which unmounts in its own order), and `SDOFFLINE` handles it locally because `changeMode()`
  returns immediately there. **Rule: the audio file is closed before `sdman.stop()`, always** - unmounting under an
  open `File` leaves the library's guard returning silently with `m_f_running` still true.
- **`lastSdStation` is a deferred save.** Both write sites - the `lastStation()` setter in `config.h` (reached by
  `next()`/`prev()` from inside the audio EOF callback) and `_play()`'s own save - use
  `saveValueButWait(..., 5000)`; an immediate `saveValue` put an NVS commit (and page compaction) on the main loop
  at every track change. The remaining hole: NVS still runs on the main task when the deferred slot fires.

## `src/core/audiohandlers.h` / `audiohandlers.cpp`
- The callback bridge used by the audio libraries. `audiohandlers.h` declares the `AudioHandlers` module and the
  required free `audio_*` callback symbols; the `.cpp` is a normal core TU. Converts decoder callbacks into
  metadata, title/station, bitrate/codec, error updates and SD EOF behaviour - important for the title/bitrate side
  effects to the WebUI and display. Info/bitrate/ID3 notifications go through the shared logging macros.
- Owns runtime artwork state and policy: parses `StreamUrl='...'` from `audio_info(...)`, accepts
  `audio_icylogo(...)` as a fallback image source, and exposes the filtered `image_url` to MQTT through
  `audioHandlers` getters. Uses the shared utility string-normalization helpers.
- **The title line is two halves assembled from two sources**: `_song` and `_second`, each holding its text, the
  time it arrived and which source wrote it. The playlist route is `handleShowStreamTitle()` (an `#EXTINF`/ICY
  string, split at its first `" - "`); the ID3 route is `handleId3Title()` into the song half and
  `handleId3Artist()` into the second, with `handleId3Album()` accepted there only while no artist is known for the
  item. **ID3 outranks the playlist for the same item.** A half older than `META_SETTLE_MS` (1500 ms, file-local,
  deliberately not an `options.h` define) is never paired with a newer partner, and before the window expires a
  lone half is held rather than shown. Publication is one `config.setTitle()`, only when the composed string
  differs from the title field; the due check is `audioHandlers.tick()` from `Player::loop()` (no task, timer or
  heap). In `PM_SDCARD` the window is zero and pairing is unconditional (the old title/album behaviour), and an SD
  artist still names the station. `resetMetadata()` clears both halves (called from `Player::_play()` and
  `playUrl()`); `handleBeginSdRead()` keeps its own clear.
- **The artist has no destination of its own.** The second line is carried inside the title string, and
  `Display::_titleTexts()` splits `config.station.title` at its first `" - "`, so a stream that sends an artist but
  never a song shows it in the first line.
- **An HLS stream recovers from a segment gap on its own.** The library's media-sequence counter is a function
  static whose only reset came from a fresh connect, and the resynchronisation sat after the parsed playlist had
  been cleared, so it could never run: a two-segment gap wedged the stream permanently (silence, a manifest request
  per poll period, no `[Network]` line, because the library reported itself running and the retry ladder's arm gate
  stayed shut; pause/play was the only cure). The accept loop now rebuilds the connect state when both probes miss,
  and the manifest poll waits instead of spinning. Library-side detail (including the matching VS1053 change and
  `TIT2` wiring) is in the frankenstein-surgery notes.

## `src/core/playlistvalidator.cpp`
- Owns the WebUI **Playlist Validator**: a sequential stream check driven from the main loop (the task that owns
  the audio object), never from a second task.
- `start()` stops playback synchronously, mutes via `Audio::getVolume()`/`setVolume()` (not the `Player::mute()`
  toggle), sets the title indicator and queues `NEWMODE VALIDATING`. `loop()` walks the stations one at a time -
  `Utility::loadStation(id)` then `Audio::connecttohost(url)`, so a redirect passes and a 404/connect failure
  fails. A failure is retried up to `PLAYLIST_VALIDATE_ATTEMPTS`; a pass listens `PLAYLIST_VALIDATE_LISTEN_MS`
  (both `options.h`). `stop()` and the natural finish share one `_restore()` - unmute, clear the title, put the
  saved station back and return to `PLAYER`; it calls `Display::clearProgress()` so the shared dialog progress bar
  is blanked on both a natural finish and Cancel.
- Progress is reported over the WebSocket as **`PLVALIDATE`** (`{"plvalidate":{"start":1,"count":N}}`,
  `{"plvalidate":{"i":N,"r":"pass"|"fail"}}`, `{"plvalidate":{"done":1}}`), read live from the module in
  `NetServer::processQueue()`.
- While active it owns the panel: `VALIDATING` is a dialog mode reusing the OTA progress bar, `Controls` ignores
  input, `commandhandler` refuses **every command except `plvalidate` and the read-only `get*` getters** (a
  whitelist, so a command added later is refused by default) while blocking `plvalidate` itself in HTTP/MQTT/
  Telnet, `audiohandlers` drops station/title/error updates so incoming metadata cannot paint over the indicator,
  and `Player::loop()`'s stream-death branch is suppressed.
- `updateProgress()` clamps the ratio into 0..1 **before** the `float` -> `int` cast and bounds the bar width to
  its own `char buf[68]`: without the clamp the conversion is undefined for an out-of-range or NaN ratio, so GCC's
  `-Wstringop-overflow` cannot bound the `memset` size and reports a hypothetical ~4 GB one; the width bound is
  needed because the 2..64 clamp it would rely on is applied to `int _updBarWidth` in `_showDialog()`.
- The panel indicator is localized: `L10N_LBL_VALIDATING` (`"VALIDATING"`, `display/en_US.json`) is used by
  `display.cpp`'s `VALIDATING` branch, and the WebUI meta string comes from `Player::validatingLabel()` - an
  accessor because `playlistvalidator.cpp` must not include `dsplocale.h` (a second copy of every locale table).
  The WebUI keys carry English fallbacks in the sources and are translated by the maintainer's tools (Rule #8).

## `src/core/utility.h` / `utility.cpp`
- Shared helper module (`Utility utility;`). Helpers: `stripWhitespace`, `stripWrappingQuotes`, `ipToStr`,
  `escapeQuotes`; command-ingress helpers so MQTT and Telnet own no parser - `normalizeToCRLF(const char*, char*,
  size_t)` (expands every lone `\n` to CRLF), `isHttpUrl()`, and `parseCommandLine(...)` (bare URL, `key=value`,
  `key(value)`, `key value` or a bare key, plus trimming, one layer of wrapping quotes, and the `play` value-shape
  handling: `play` alone becomes `start`, `play <url>` becomes `burl`).
- Playlist CSV parsing and station lookup/load helpers; WiFi credential parse/save/import helpers; deep-sleep
  entrypoints (`doSleepW`, `sleepForAfter`; `doSleepW()` is also reached from `ticks()`'s deep-sleep timer);
  standby helpers `stopStandby()`, `startStandby()`, `toggleStandby()` (shared by the commands and the IR power
  button; `startStandby()` also calls `network.cancelStreamRetry()`); LittleFS file-maintenance helpers shared
  with startup and the WebUI update paths (`pruneLittleFS()`, `deleteMainwwwFile()`, `updateFile(...)`).
- **`playlistLength()` derives the SD count from the index (`(size - 8) / 4`) and opens and closes it on every
  call**, so it is not free on the main loop (`player.next()`, `player.prev()`, `loadStation()`,
  `findStationByUrl()` and the web handlers call it). **It returns `uint16_t`**, which caps the library at 65,535
  tracks - at 65,536 the count wraps to 0, so the radio sees an *empty playlist*. Capped by
  `MAX_PLAYLIST_ENTRIES` (`config.h`): `playlistLength()` clamps to it and warns once, the three places that could
  create a row past it stop (`SDManager::listSD()`, `SDManager::_countAudioFilesRecursive()`, so the footer count
  still matches, and `Utility::indexPlaylist()`), and the WebUI add endpoint refuses the 65,536th station. The
  index footer already stores the count as 4 bytes, so the file format is not the limit; widening to `uint32_t`
  means `playlistLength()`, `config.countStation`, `config.lastStation`, the `PR_PLAY` payload and the web/display
  station ids (deliberately deferred).
- `parseWsCommand(...)` stays separate from `parseCommandLine(...)` and strict: the WebSocket settings path only
  receives `key=value` and must reject anything else rather than execute a bare command.
- `rssiLevel(int)` is the one reader of `RSSI_STEPS` (`options.h`): 0-4, which `display.cpp` maps to its glyph
  pair and `netserver.cpp` sends to the WebUI as `rssibars`; changing the scale moves both together.
- Holds small reusable scratch/state buffers (`ipBuf`, `stationBuf`) plus the sleep duration state and sleep
  `Ticker`; it does not own playback/artwork runtime state. Consumers include `audiohandlers.cpp`, `battery.cpp`,
  `commandhandler.cpp`, `config.cpp`, `display.cpp`, `mqtt.cpp`, `netserver.cpp`, `network.cpp`, `player.cpp`,
  `telnet.cpp` and the startup/update flows.
