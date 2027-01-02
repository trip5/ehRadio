> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## Build and Configuration Files

### `platformio.ini`
- Core environment and dependency declaration. Platform pin: `espressif32@8.0.0` (Arduino/IDF next major, GCC 14).
- Important behaviour:
  - `build_src_filter` excludes all by default then re-includes selected folders/files.
  - Board environments add display/audio library includes.
  - `extra_scripts` are used for localization/font replacement and the gzip workflow, plus two lwIP hooks that are
    inert unless a rebuilt archive exists (see `builds/patch/` below).
  - `[ehradio] build_flags` carries `-include src/core/options_overrides.h`, so that file is placed at the top of
    **every** translation unit - our own sources, every managed library, and the framework's `.c` files. It exists
    because libraries never include `options.h` (see below).
  - `[ehradio] build_flags` also carries `-fno-exceptions`: 8.0.0's Arduino/IDF is ~276 KB bigger than 7.1.3 and an
    8 MB board's slots are 3.19 MB, so the ~82 KB it returns is the margin. `-flto` cannot be used - the IDF half
    ships precompiled without fat LTO objects, so the link fails, and `-ffat-lto-objects` then disables it without
    saying so.
  - `[ehradio] build_flags` carries **`-O2`** and `build_unflags = -Os`. The framework hands our sources `-Os`, and
    on 7.1.3 that reached GCC 8.4 while on 8.0.0 it reaches GCC 14.2 - the same flag, a different compiler, and the
    MP3 decoder went from ~3,300 to ~8,100 cycles per frame: 0.66x realtime, which is every stream stuttering with
    `auto_clear` padding the gaps. At `-O2` it returns to 5,300 cycles/frame and 44,100 frames/s. The image got **19
    KB smaller** too, because `-Os` suppresses inlining rather than merely compressing. If a future platform bump
    makes the same source run slower, check the optimisation level before anything else: the flag in the log looks
    unchanged.
- Risk:
  - Wrong env can compile without required modules because files are source-filtered.
  - Editing `options_overrides.h` may not rebuild library objects: only `src/` TUs were recompiled and every
    `libXXX` object was left alone. A changed *value* can therefore stay inert until the affected env is cleaned
    (`pio run -t clean -e <env>`).

### `builds/patch/` (rebuilt ESP-IDF archives, and how they get linked)
- lwIP's TCP receive window is a compile-time constant (`CONFIG_LWIP_TCP_WND_DEFAULT`, 5760 in the shipped package),
  so a larger window requires recompiling `liblwip.a`. `setsockopt(SO_RCVBUF)` cannot do it: lwIP documents
  `recv_bufsize` as "not used for TCP: adjust TCP_WND instead!", and `TCP_WND_MAX(pcb)` *is* `TCP_WND` while window
  scaling is off.
- `make_patch.py` does the one-off rebuild: reads the IDF version from each installed package's `versions.txt`,
  clones ESP-IDF at that tag with submodules into `%TEMP%`, builds only the archives needed with `ninja`, and
  copies them to `builds/patch/<mcu>/` next to a generated `patch-info.txt`. It never writes to the packages tree.
  **With no `--target` it patches every installed `framework-arduinoespressif32-<mcu>-libs` package in one run**;
  an explicit `--target` narrows it. Defaults are `--wnd 32768 --recvmbox 32`, a pair measured on hardware to hold
  a stream buffer that used to empty out.
- `post_patch.py` shadows the folder with `env.Prepend(LIBPATH=[builds/patch/<mcu>])` - the builder resolves
  `-llwip` by name through `LIBPATH`, so the prepended directory wins - and prints one `Patch linked: liblwip.a
  <sha> (N archive(s) ...)` line after the link. `pre_patch.py` compares `patch-info.txt` against the live package
  (IDF version, `sdkconfig` hash, archive hash) and warns if the patch is stale. Both are silent/no-ops when no
  archive exists, and both key off SCons `COMMAND_LINE_TARGETS` to skip a run whose only targets are
  `buildfs`/`uploadfs`, since packing LittleFS never links.
- Reverting is deleting a directory. Two measurement traps: the firmware **byte count does not change** when the
  window does (`ili9488` was 3158691 either way), so compare binary hashes or count `firmware.map` references; and
  `TCP_RECVMBOX_SIZE` (6) caps in-flight data at ~8.6 KB, so a window-only bump would appear to do nothing. The
  window and the mailbox are a pair for the same reason: 32 KB of window is 23 segments at MSS 1436.
- `--mbedtls` also rebuilds `libmbedcrypto/libmbedx509/libmbedtls` with `CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC=y`, which
  moves `mbedtls_calloc` to PSRAM. **Every** TLS user then allocates its handshake buffers from PSRAM - audio
  streams, `HTTPClient`, `WiFiClientSecure`, `ESPFileUpdater` - and the ~40 KB contiguous *internal* figure that
  used to gate TLS work is obsolete. Any gate asking "can a handshake be paid for" must probe the allocator
  (`mbedtls_calloc`, 16 KB + 16 KB + context held at once) rather than name a pool: that is what
  `heapCanAffordTls()` in `network.cpp` and `checkHeapForSSL()` in the local ESPFileUpdater do. A version check
  cannot answer it, because Arduino core 3.3.12 ships `CONFIG_MBEDTLS_INTERNAL_MEM_ALLOC=y` and cannot see a
  rebuilt archive.

### `src/libraries/I2S_utilities/` (diagnostic scripts, not firmware)
- Python/PowerShell tools that read a captured stream off-device: `inspect_ogg_flac.py` walks an Ogg FLAC capture and
  reports every packet and metadata block, `simulate_deogg.py` replays `FLACDeOgg()` over a capture, and
  `test_hls_session.ps1` probes an HLS chain (entry, child playlist, segment) with and without a cookie jar.
- The folder sits under `src/libraries/` but contains no C/C++ source, so the dependency finder ignores it. Captures
  and `*.bin` artifacts do not belong in git.

### `src/libraries/ESPFileUpdater/` (local copy of an external library)
- Kept portable: it must work on cores and boards without PSRAM, and its default behaviour is what upstream would
  ship.
- `checkHeapForSSL()` asks the allocator instead of `ESP.getFreeHeap()`: three `mbedtls_calloc` blocks held at once,
  compiled unchanged where `MBEDTLS_PLATFORM_MEMORY` is undefined. No project switch, no version table.
- `copyBodyToFile()` reads chunk data, the chunk CRLF and the size line through helpers with one overall deadline
  (`setReadDeadline()`, default 15 s). **A short read is not the end of the body**: `Stream::readBytes()` returns
  early whenever the socket timeout fires, and the old code called that "framing invalid or truncated" and discarded
  the download - which is why the 103,587-byte radio-browser search JSON aborted at 36,858 bytes every time while
  curl read it in under a second. `setReadDeadline()` is deliberately *not* `setTimeout()`: the latter bounds one
  socket read, the former bounds total waiting within a chunk. Changes are recorded in
  `upstream-notes-2026.11.12.txt` for that repo.

### `myoptions.h`
- Board/profile selector and hardware wiring table.
- Sets many user defaults that flow into `config_t` via macros.
- Enables/disables many runtime features by compile-time macro presence.
- `GENERATOR_URL` (optional) is the configuration link the generator writes under `FIRMWARE_NAME`. It is the
  only source of the `releases.md` link in `prepare_releases.py`, and the device serves it to the update
  page as `/generatorurl.js`. A URL left in a comment on `FIRMWARE_NAME` is not read.

### myoptions generator (`docs/myoptions/generator.html`, `generator.js`)
- **Separate license.** These two files are **not** under the repo's GPLv3; see
  [`docs/myoptions/LICENSE.txt`](../../docs/myoptions/LICENSE.txt) (source-available: copy, fork,
  modify and redistribute with attribution; no public hosting), effective 2026-12-20 and every later
  version. Other files in the folder (`*.json`, `platformio.ini`) stay under GPLv3 or their own terms;
  generated `myoptions.h` and `platformio.ini` are unrestricted.
- **Host guard.** `hostAllowed()` runs before the JSON bootstrap and permits only the official
  `https://trip5.github.io/ehRadio/myoptions/generator.html`, `file:`, localhost, private IPv4 ranges
  and loopback/ULA/link-local IPv6. Anything else is replaced by a blocked notice linking to the
  official page and `LICENSE.txt`. It is a visible deterrent, not a lock: the JS is public.
- **State URL.** `serializeState()` -> JSON -> `deflate-raw` + base64url with a leading `~` when
  `CompressionStream` exists; otherwise the exact legacy `encodeURIComponent(base64(JSON))` is written
  so an older page can still open it. Two lock prefixes come before the payload: `*` and `&`, `*`
  first. `*` is input-only (the writer never emits it); `&` is written while multi mode holds one
  environment and dropped at two or more, where the `envs` array marks the payload itself. `sv: 3`
  is written in every link this generator makes; `sv` is a mark, not state - the reader decides
  multi by the presence of `envs`, so the `sv: 2` links written before multi still load, and
  `normalizeStateForDiff()` deletes `sv` on both sides so they still report a match.
- **Backward compatibility.** Legacy links (no `~`) still decode through
  `decodeStateFragment()`; `recoverStateFromHash()` (cut-short repair) runs only for them. A truncated
  `~` link is undecodable by design. `normalizeStateForDiff()` maps legacy `co`/`cd` + `v` to the new
  `cm` shape for the JSON debug panel, so legacy links do not raise the URL warning. A `v` entry whose
  optional/default checkbox is unchecked (e.g. Trip5 line 64's orphan `v.ENC_STEPS`) is ignored for
  the diff; the raw payload text stays visible.
- **New state shape.** `cm` replaces `co` + `cd` and carries the control value, or boolean `true` for
  pins and flags; a unique display/audio define omits its duplicate `dn`/`an` name. The decoder
  accepts both shapes.
- **Multi-environment builds.** `&` in the fragment (or a payload with two or more `envs`) turns on
  multi mode: `buildPageWith(count)` builds one `.env-column` per environment inside `#env-columns`
  under a shared Builder box, and every DOM lookup goes through `genEl()`/`genOne()`/`genAll()` -
  scoped to `gActiveCol` (`withCol()`), falling back to `document` - with `bindColEvents()` giving a
  column's handlers that scope in the capture phase. `addColumnDom(position)` inserts a column at a
  position in `gCols` and `#env-columns`. `+` clones the source board and the User Defaults only
  (`defaultsStateOf()`), FIRMWARE_NAME blank; `−` removes a column; both work in place and **leave
  the address bar alone** - the bottom buttons serialise the live page (`shareUrls()` ->
  `stateHash()`), so an F5 before one discards them like any other edit. `−` is hidden with one
  column and only the buttons hide with `+`/`−` - the `.env-nav` row holds FIRMWARE_NAME. Duplicate
  normalised env names (`envNameKey()`) set `gNameError`. `applyEnvMode()` is a **page-level**
  toggle and runs its body under `withCol(null, …)`: called from a column handler its `genAll()`
  calls would otherwise touch only the clicked column's buttons (a new column kept its hidden `−`).
- **Paste-to-import.** Enter in a column's FIRMWARE_NAME passes the text to `pastedFragment()`
  (everything after the first `#`, else the whole text, with `*`/`&` stripped) and
  `decodeStateFragment()`. A state that decodes and carries no `envs` array replaces that column
  (`importColumnState()` -> `addColumnDom(idx)` + `applyEnvState()`); a multi link or plain text is
  left as an ordinary name. The pasted link's `by`/`eu` are ignored. Multi mode shows a `.name-hint`
  line under the name warning saying so; single mode keeps the hint hidden.
- **User Defaults Copy All / Paste All (multi only).** A `.defaults-nav` row under the section
  heading holds two `.env-btn` circles with `.env-btn-label` text: "Copy All" (U+1F5D0, the glyph
  `webui_tool.html`'s clipbtn uses) and "Paste All" (U+21A7). `copyDefaults()` stashes
  `defaultsStateOf(serializeEnvState())` - the same `{ cd, cm }` slice `+` clones - in the
  page-local `gDefaultsStash`, and `refreshDefaultsNav()` adds `.armed` to every nav; until then the
  paste group is `visibility: hidden` so it keeps its space. `pasteDefaults()` unchecks every
  `input[data-def-item]` in `#defaults-section`, hides its `.default-item-ctrl`, then runs
  `applyStateNew({ cd, cm })` so the existing state code checks and fills the items; `updatePreview()`
  follows. Hover brightens through `.env-btn:hover`. `gDefaultsSource` remembers the column
  `copyDefaults()` came from, and `refreshDefaultsNav()` puts `.copied` on that column's Copy All
  button (the column is found as `nav.closest('.env-column').__col`, the back-reference
  `addColumnDom()` sets), which repeats the `.env-btn:hover` colours (`#300` / `#C80C02` / `#fff`)
  so the stash's source stays lit until another Copy All.
- **Move environments (multi only).** A `.env-move` row under FIRMWARE_NAME holds
  `button.env-btn.move-left` (U+2190), a "Move" label and `.move-right` (U+2192);
  `moveEnvColumn(col, dir)` moves the column's root and its `gCols` entry together, so the visual
  order and the state / platformio env order stay the same thing. `applyEnvModeNow()` hides the row
  in single mode and puts `.invisible` on `←` for the first column and on `→` for the last
  (`visibility: hidden`, so the row does not shift).
- **Column layout.** `--col-w: calc(min(100vw, 960px) - 80px)` is the single-environment column
  width; in multi `#content` becomes `width: max-content` so the **page** scrolls sideways, and
  `#content.multi > :not(#gen-root)` plus `#builder-section` keep one column width, centred over the
  strip. `.env-columns.multi` is a grid (`grid-auto-flow: column`, `repeat(var(--env-count), var(--col-w))`
  columns, `repeat(var(--env-rows), auto)` rows, both set by `applyEnvMode()`) and `.env-column` is
  `display: contents`, so the Nth child of every column is the same row and the same section lines
  up across environments. Every column adds the same children in the same order (an extra or missing
  one would shift the rows). Each column ends with its own `.preview-section` / `.preview-text`
  (`buildColumnPreview()`): multi shows those, single mode keeps the global `#preview-section` below
  the buttons; `updatePreview()` follows `_multiMode`, not the column count.
- **State shape and links.** One environment is the flat payload (plus `by`/`eu` when a
  builder is set) with `&` on the fragment; two or more are `{ by?, eu?, envs: [...] }`.
  `serializeEnvState()` is the per-environment payload and `envShareUrls()` encodes one `sv: 2` link
  per column for that block's `GENERATOR_URL`, while the multi `myoptions.h` header carries the multi
  link. A `by` with no `eu` is a pre-checkbox link and reads as `eu: true`; `eu: false` is written
  whenever a builder exists and the checkbox is off. `normalizeStateForDiff()` and
  `stateDiffKeys()` walk `envs[]` for the debug panel, and `by` without `eu` normalises to `true` on
  both sides so old links still report a match.
- **Builder box and rule B.** The shared Builder box (`#builder-section`) sits above the columns and
  shows with `*`, `&`, an existing builder or a ticked checkbox; `Enable Updater` (`#enable-updater`)
  needs `*`. A Builder Name writes the release `FIRMWARE` line and its three-field comment in every
  environment; the checkbox adds `#define ENABLE_OTA_UPDATES` once below the `CHECK options.h` banner plus
  the OTA comment under each `FIRMWARE` line; ticking it without a builder sets `gNameError`.
  Name-level errors disable the Get/Copy file buttons; pin errors keep gating only the cloud build.
- **Multi output.** Two or more environments write `generateOptionsH(shareUrl, envUrls)` as
  `#if defined(<GUARD>)` blocks indented two spaces, a blank line before `#endif // <GUARD>` and one
  between blocks, after the multi header comments and `multiEnvDebugBlock()` (`#undef` + `#error`
  for the first guard, every guard as `//#define`). One environment writes today's unwrapped file
  even from an `&` link, ending with two comment lines that tell a reader of the file how to reach
  multi mode (`// Activate multi-environment mode … inserting an ampersand (&) …` and the
  `#~7Z` -> `#&~7Z` example) above `#endif // myoptions_h`; the compact cloud-build request and the
  multi file do not carry them.
  `generatePlatformioIni()` dedupes board sections by the settings they emit
  (`boardSectionSignature()`): identical settings share one `[<env>]`, a clash gets `_1`, `_2` in the
  section, `extends`, `${...build_flags}` and the FIRMWARE comment; the header becomes
  `; <Builder>'s Radios` when a builder is set; `-D` flags are uppercase in every build; one
  `; RADIO FIRMWARES` banner covers all env sections. `builds/prepare_releases.py` reads every
  `#define FIRMWARE` in a file, so a multi `myoptions.h` yields one firmware per block with the
  first comment field as its board environment.
- **Board JSON: `urls`, and the pin table.** A board file may carry
  `"urls": [{ "Label": "https://…", … }]` - an array of label/link objects rendered by
  `updateBoardImageArea()` under the board image, one `<a class="board-url-link">` per entry on its
  own line with the label as its text (http/https only; a legacy `"url"` string still renders as
  the single "click here for more information" link). `urls`, `url`, `image`, `info`, `left_pins`,
  `right_pins`, `default_pins`, `default_selects`, `spi`, `valid_pins` and `safe_pins` are skipped
  by `buildBoardSection_pio()` and by `boardSectionSignature()`, so they never reach `platformio.ini`
  or split a shared board section. `buildPinDiagram()` draws the ASCII diagram from `left_pins` /
  `right_pins`, then lists **used** pins that are not in those lists (or all used pins when the
  board has no lists, as on the ES3C28P) as a `Pin  Function` table under the diagram - so a board
  needs no `other_pins` field; a pin appears there only once a visible pin input uses it.
- **Board JSON: the two pin lists do different jobs.** `valid_pins` is a hard gate - a pin outside it paints
  red *and* raises `gPinErrors`, which disables the cloud build - so it holds every exposed GPIO **plus** any
  on-board-only pin a define names (the ESP32-S3 Zero's RGB LED is GPIO21 and is on no header). `safe_pins`
  only picks the blue *Safe* colour: `valid` minus strapping (0, 3, 45, 46), UART0 (43, 44), the RGB LED pin
  and anything the board itself consumes (on the ES3C28P every pin its own defaults name). GPIO35-37 are
  valid only where the PSRAM is quad (N4R2, N16R4, Super Mini); on the octal 8 MB parts they are PSRAM.
- **Board JSON: PSRAM mode.** 2 MB and 4 MB S3 PSRAM is quad, so those boards take
  `board_build.arduino.memory_type = qio_qspi` with `psram_type = qspi`; only the 8 MB part takes
  `qio_opi` / `opi`. A 4 MB board uses `ehradio_4MB.csv`, which has no app1, so the online updater
  cannot run there. The S3 has no chip-default SPIB (`options.h` `#error`s), so 38/39/40 and the I2C 42/41
  are house conventions kept the same across the S3 files; SPIA 12/13/11 is the chip default.
- **Board JSON: serial follows the USB connector count.** `-DARDUINO_USB_CDC_ON_BOOT=1` belongs to the
  one-connector boards with no USB-UART bridge (`es3c28p`, Zero, Super Mini): it makes `Serial` the USB CDC
  port. The two-connector DevKitC keeps UART0, so `Serial` appears on the CP2102 UART port. Flashing is
  unaffected either way - esptool talks to the ROM bootloader over USB-Serial/JTAG.
- **Board JSON: classic ESP32 is WROVER-only.** WROOM has no PSRAM, so the three `ESP32-DevKitC_{4,8,16}MB`
  files differ only by flash size, which picks the partition table; PSRAM size changes no build flag and no
  pin. `platform-espressif32` 8.0.0's `esp-wrover-kit.json` injects neither `BOARD_HAS_PSRAM` nor the cache
  fix (`esp32cam.json` does), so both stay in `build_flags`. `-mfix-esp32-psram-cache-issue` works around a
  pre-ECO-V3 silicon bug: needed on rev<3, harmless but slightly slower on rev3, and the revision is not
  visible on a board - hence unconditional. GPIO16/17 are the PSRAM CS/CLK and GPIO6-11 the flash on every
  WROVER, so none of them is in `valid_pins`; the classic chip has no octal-PSRAM block like the S3's 35-37.
  SPI/I2C defaults follow `options.h` (SPIA 18/19/23, SPIB 14/12/13, I2C 21/22) - GPIO15 is deliberately not
  a SPIB default because it is the MTDO strap.
- **`boards.json` is built from `esp*.json` only** (`update_jsons_and_platformio.py`, `BOARD_SRC`): a board
  file whose name does not start with `esp` never reaches the generator's board list, and `boards.json` is
  only ever regenerated by that script, never edited by hand.
- **Buttons and cloud builds.** One environment keeps the row in `#buttons-area2` with
  `#cloud-build-btn`; multi hides it and shows `#multi-buttons-area` under the JSON panel with
  all-environment Get/Copy and Copy Link / Copy Local Link only, and no note about cloud builds
  being single-environment (the cloud button is disabled and out of sight). `requestCloudBuild()`,
  `generateOptionsHCompact()` and `generatePlatformioIniCompact()` stay single-environment.
- **Pin errors belong to their column.** `#pin-warning` is a child of every column, built by
  `buildPinWarning()` between the Extra Defines section and that column's own preview, and
  `--env-rows` counts the column's children, so it counts this one. It is emptied with `.invisible`
  and **never** `.hidden`: `display: none` drops the item out of the grid while `--env-rows` still
  counts the child, and the column auto-flow then pours the next environment's sections into the
  empty row - every section lands in the wrong column. `validateAllPins()` - the only caller of
  `validatePinsInCol()` - writes that column's own count there (`N pin needs/pins need to be fixed!`),
  while `gPinErrors` stays the sum that gates the cloud build. The page-level `#cloud-gate-note`
  carries the name side of the gate only (`gGateMsg`); `pinBad` stays on the cloud button's
  `disabled` state and `title`.
- **JSON debug panel colours.** `#json-text` renders the payload through `jsonTextHtml()` - the layout of
  `JSON.stringify(payload, null, 2)` with a path per line (`.key`, `[i]`) - so every line whose path equals
  or descends from a `stateDiffKeys()` entry is wrapped in a span: `span.json-err` (`#ffff88`) for
  `URL payload errors:` and the salvaged/incomplete-link branch, `span.json-note` (`#c0c0ff`, the
  `.json-verdict.ok` colour) for the informational `URL payload vs page:` diffs. The body text is grey
  (`#b0b0b0`). All diff keys are marked, not only the eight named in the verdict; a key the page has and the
  payload does not has no line to mark and appears only in the verdict text.
- **Unknown payload keys are ignored, not preserved.** A link from a fork or older generator can carry
  defines/items not in this folder's JSON. `applyStateNew()` finds no matching DOM control and does
  nothing; `serializeState()` rewrites the URL without them; `updateJsonDebug()` still shows them in the
  raw JSON and reports them as payload errors (`v.X`, `p.X`, normalized `cm.X`; an unknown entry in
  `ci`/`cp`/`cs` names the whole array; unknown `bn`/`dd`/`ad` fall back to index 0 and report the key).
  This is intentional: unknown data is dropped rather than guessed or carried forward.
- **Firmware Name minimum and default.** `validateNameFields()` (renamed from `validateBuilderName()`)
  enforces the 7-character minimum of `options.h`'s `FIRMWARE_NAME` static_assert on the trimmed value,
  on load and on every input. Blank is allowed and means `my firmware`: the input shows the
  `placeholder` `my firmware`, the `#name-warning` line shows a grey (`muted`) hint, and
  `firmwareNameValue()` substitutes `FIRMWARE_NAME_DEFAULT` in `myoptions.h`, the `platformio.ini`
  `[radio_name]` header, the `[env:...]` name (`my_firmware`) and the cloud-build issue title.
  `serializeState()` still omits `fn` for blank, so the state URL shape is unchanged. 1-6 characters
  shows `Firmware Name must be 7 characters or more.` red and sets `gNameError`. Builder Name and
  missing `board_build.mcu` warnings stay red and combine with the name message.
  `updateCloudBuildGate()` and the stale-handler guard in `requestCloudBuild()` disable the cloud
  build while `gNameError` is set, with a combined note/title when pins also fail.
- **Optional-control reset leak (fixed 2026-12-20).** `clearAllSections()` now selects item checkboxes
  by `[data-item-id]`; the old `#input-section`/`#peripherals-section` checkbox queries also matched
  `data-opt-for` boxes, unchecked them before their own reset block, and left optional cells visible.
  `clearStateQuiet()` then put defaults into those controls and `serializeState()` wrote them into
  `v` (the `v.ENC_STEPS` leak after same-tab hash changes). Item, optional, default and SPI resets are
  unconditional; optional cells hide their `div[id]`, clear `.opt-label.checked`, and uncheck nested
  `data-type="flag"` boxes. `applyDefaultSelectObject()` also always applies the hidden state when a
  default-select entry is disabled.
- **Async share URL.** `stateHash()`, `buildShareUrl()`, `buildLocalUrl()` and `updateAddressBar()`
  return promises; `shareUrls()` computes the hash once per action, and
  `generateOptionsH(shareUrl)` and `assembleRequest(template, parts, shareUrl)` take the precomputed link.
- **The link is a define, not a comment or an ini line.** Both full myoptions.h outputs (the old-style
  section and `outputExtendedFirmwareBlock()`) write `#define GENERATOR_URL "<shareUrl>"` under
  `FIRMWARE_NAME`; the compact cloud-build request block still carries `FIRMWARE_NAME` only. The generated
  `platformio.ini` no longer substitutes `[url]`: `buildPioHeader()` strips the template's `; [url]` line,
  because `builds/generator/platformio.ini` keeps it for `cloud_build.py`, which stamps the issue URL there.
- **Measured sizes (2026-12-20, 9 embedded links):** legacy 16,208 chars; deflate-raw 8,115;
  deflate-raw + `cm`/name slimming 7,298; LZString 10,960 (rejected - no library bundled). The
  Another-Taipan sample link is 1,550 -> 689 chars in the page.

### Cloud build (`builds/cloud_build.py`, `.github/workflows/cloud-build.yml`)
- **Both workflows refuse to run on a copy.** A `repository` job starts each run: it hashes
  `$GITHUB_REPOSITORY` with sha256 and compares it to a constant, so any other repository fails before
  anything else runs. In `build-deploy-page.yml` the `always()` on `build-deploy` also checks
  `needs.repository.result == 'success'`, or a failed guard would be stepped around. The owner is not
  written in the guard, so a find-and-replace of the name does not find it. This deters the copy-and-rename
  case; it is not a boundary, since the workflows are public and the job can be deleted.
- **Contract**: an open issue whose title contains `firmware`, carrying both files between the marks
  `MYOPTIONS_H_START/` ... `/MYOPTIONS_H_END` and `PLATFORMIO_INI_START/` ... `/PLATFORMIO_INI_END`, is built from
  the current release tag (GitHub refuses `.h`/`.ini` uploads, so attachments are not an option and the body is the
  only input). A block is either the file's text or - as the generator sends it - one line of deflate-raw in
  base64url; `decode_block` tells them apart by that shape alone, since no source file is one unbroken line of
  `A-Za-z0-9-_`, and inflates under the 64 KB cap with `unconsumed_tail` checked. The line above the marks is the
  configuration link, which the workflow ignores. The build publishes three images - app, bootloader and
  partitions - as an artifact named `custom-build-<issue>`, kept 14 days. **Any** deploy adopts every artifact
  the site does not have yet and mirrors it into `docs/custom/<issue>/`, then re-reads the rest from the
  deployed site, so the site itself is the cache. That is what makes a cancelled deploy harmless: GitHub
  keeps one pending run per concurrency group, so a merge can cancel a cloud build's deploy, and the next
  deploy picks the orphan artifact up. Artifacts from before the rename are still named `custom-build`;
  those are downloaded to read the id, and the runs already dealt with are listed in
  `custom/artifacts.json` on the site so they are not fetched twice.
- The issue gets **two comments and neither is edited**: a queued note from the build (carrying
  `<!-- firmware-build-start -->`) and, once the site deploy is live, the result - carrying the
  `flasher.html?build=<issue>&version=...&board=...&app=...&boot=...&part=...` link plus
  `<!-- firmware-build: <asset> -->`. The result is posted by the **deploy** job, not the build: the build's own
  completion is what starts the deploy, so waiting there would deadlock. It posts one comment per build the
  mirror step adopted, using `custom_builds` - a JSON list of id, asset, version, board, env and offsets from the
  step's outputs - so no network guess decides what a message says. The step is `continue-on-error` and never
  fails, because a failed job marks its own Pages deployment failed and Pages reverts the site. A refusal or a
  compile failure is posted by the build. One shot per issue: `issues: opened` is the only trigger, so a failed
  build is retried by opening a new issue.
- **Request labels.** The request job adds `firmware request` to a firmware-titled issue as soon as
  it passes the state/PR/title checks, so every request carries it from the start. `refuse()` in that
  job adds `invalid` (creating `firmware request` and `invalid` when missing) before commenting and
  closing; in the build job the Claim step keeps `firmware request` and `Post a refusal` adds
  `invalid` (and re-adds `firmware request`) before closing. A successful build keeps only
  `firmware request`; a refused or failed request ends with both. Non-firmware titles are not
  tagged, and `invalid` is created without `--force` so an existing label keeps its metadata.
- **The uploaded ini is never executed.** `cloud_build.py` emits the release's own `builds/generator/platformio.ini`
  plus a board and an env section rebuilt from an allowlist: `board`, `board_build.*`, `board_upload.*`,
  `upload_speed`, `-D...` flags (and `-mfix-esp32-psram-cache-issue`), `${library.X}` deps that exist in the
  template, and `+<libraries/NAME/*>` filters whose folder exists. `extra_scripts`, a remote `lib_deps`, a foreign
  section or a second env is refused with the offending key named. `myoptions.h` is capped at 64 KB, must carry the
  `#ifndef myoptions_h` guard, may not `#include`, `#include_next` or `#pragma`, and has `#define FIRMWARE` and
  `#define ENABLE_OTA_UPDATES` (the older `ENABLE_UPDATER` too) **stripped** - a cloud build has no OTA updater,
  and `options.h` #errors if the pair is split. The asset name is `<github-user>_<env>_<issue>.bin`.
- **`GENERATOR_URL` is injected from the issue, not carried in the request.** `cloud_build.py --extract` reads
  the body's `Firmware:` line, accepts only an `http(s)://` URL of URL-safe characters, and writes
  `#define GENERATOR_URL "<link>"` **in place of every define the file already has** (indentation kept) - the
  generator emits one per environment, so collapsing them to a single line under the first `FIRMWARE_NAME`
  would leave environments 2..N building without the link. A config with none gets one inserted under
  `FIRMWARE_NAME` (else under the `#define myoptions_h` guard). No line, or an unusable link, means no
  injection and `options.h`'s `""` fallback. `STRIPPED_DEFINES` keeps the define, so the built device can
  offer its own Generator Link; putting a 2 KB link in the request instead would spend the
  `CLOUD_BUILD_MAX_URL` budget. The pr-check codec job strips the define from **both** sides before the diff
  (the fixture carries one per environment) and greps that the decoded file has the body's link.
- **A cloud build waits for the release pipeline.** Before resolving a tag, the build job polls
  `actions/workflows/<wf>/runs` and waits while `build-release-firmware.yml`, `update-builds-in-release.yml` or
  `build-deploy-page.yml` has a run that is not completed. Resolving a tag mid-publish, or stacking a deploy on a
  half-published site, is what pairs a new binary with an old manifest - the names under `docs/firmware/` carry no
  version. `WAIT_MINUTES` (45) bounds the wait and then proceeds with a warning, and the claim comment is written
  before the wait so the issue is acknowledged immediately. **Not** a concurrency group: GitHub keeps one pending
  run per group and cancels the older pending ones, and a cloud build is one shot per issue.
- **Abuse is capped per author, in two windows.** `HOURLY_LIMIT` (3) and `DAILY_LIMIT` (20) both count the issues
  the author opened, through one issues-list call: not search, which lags behind indexing, and not the `firmware
  request` label, which only exists once a build has been claimed. The list is `creator=<author>&since=<24 h>`;
  `created_at` is compared in the script because `since` filters the update time, and the current issue is excluded
  so each window allows exactly N. An `author_association` of `OWNER`, `MEMBER` or `COLLABORATOR` skips the check.
  `CUSTOM_MAX_MB` (400) is a size limit for the Pages artifact, not a rate limit: pruning oldest-first means
  pressure evicts other people's builds.
- **One active build per author.** Before the rate-limit list, the request job lists
  `actions/workflows/cloud-build.yml/runs?per_page=100` (permission `actions: read`) and refuses a
  non-trusted author whose `actor.login` matches a run that is not completed, is not the current
  `github.run_id`, and has a lower `run_number` than the current one. The lower-number test means two
  simultaneous runs cannot refuse each other. The refusal comments "already has a cloud build queued
  or running", closes the new issue and carries `<!-- build-limit -->`. An API or JSON failure prints
  `::warning title=Concurrency check skipped` and proceeds (fail open); the same `TRUSTED`
  `OWNER`/`MEMBER`/`COLLABORATOR` association skips this block entirely.
- **A rejection is quoted back to the reporter**: the workflow passes `--reason <file>`, the validator writes one
  line there for any failure (including an unexpected exception), and the comment shows that line in bold plus the
  validator's output in a collapsed block. An empty log means the body never reached a file.
- **The generator writes the issue body itself.** A `body=` parameter *replaces* the template GitHub would fill in,
  so `requestCloudBuild()` fetches `.github/ISSUE_TEMPLATE/cloud-build.md` from
  `raw.githubusercontent.com/<repo>/main/` at click time (falling back to `CLOUD_BUILD_BARE_BODY`), strips the front
  matter, writes `Firmware: <share link>` over the template's placeholder line, fills the two marks and opens the
  issue in a window it opened during the click (so no popup blocker drops it). Compact means: no banner, no summary,
  no pin diagram, no section titles, no end-of-line comments at all, `#define name value` with one space, and a
  `platformio.ini` limited to the board and env sections with whole-line `;` comments removed. `FIRMWARE` and
  `ENABLE_OTA_UPDATES` are never emitted, and the configuration link lives on the post's first line instead of in a
  `FIRMWARE_NAME` comment - it costs 2-3 KB and a comment would carry it twice. Each block is then compressed with
  `CompressionStream('deflate-raw')` and written as base64url without padding; where the browser has no
  `CompressionStream` the blocks stay plain text. `replaceBlock()` puts a blank line before each closing
  mark, so both the generated and the bare fallback body show `MARK/`, a blank line, the block, a blank
  line, `/MARK`. The guard is on the encoded URL - `CLOUD_BUILD_MAX_URL` (7500)
  against `cloudBuildIssueUrl(body).length`, because GitHub refuses a request over 8192 characters and encoding
  inflates a body by about half again - and when it is passed the template opens alone and the whole request goes
  to the clipboard.
- **The two codecs are pinned against each other.** `builds/cloud_build_compress_test.mjs` compresses the sample
  files with the page's own `CompressionStream`, and the PR job runs `--extract` on that body and diffs both files.
  It tests only the two file blocks: the `Firmware:` line is filler that `extract_blocks()` never reads, and the
  generator state-link codec is browser-only, so it is not part of this test. `GENERATOR_URL` lines are dropped
  before compressing (the page's compact file has none, the validator injects one from the `Firmware:` line) and
  stripped from both sides before the diff. The same step fails if the URL-encoded body passes 8192 characters; the
  sample is a full generator download - banner, pin diagram and comments included - so it is bigger than any real
  request, and the per-click gate stays `CLOUD_BUILD_MAX_URL` (7500) in the page.
- **Stats image (`builds/cloud_build_stats.py`).** The script lists every issue via
  `GET /repos/{repo}/issues?state=all&labels=firmware%20request` (paginated, `GH_TOKEN` or
  `GITHUB_TOKEN`), drops PRs and issues that also carry `invalid`, and counts `created_at` in the
  last 7 days, 28 days and 365 days, plus since 2026-12-03 UTC. Each window also counts unique
  authors: the lowercased `user.login` of the counted issues, so a missing author adds a build but
  no user. It renders a dark card table PNG (bold title `Cloud Builds Completed`, a header row with a
  blank first cell plus `Builds` and `Users`, Pillow, DejaVu/Segoe UI, red `#C80C02` left bar,
  header rule) atomically to `--out`; the "Last year"
  row is added only once UTC is past 2027-12-02 (from 2027-12-03 on). `--self-test`, `--now` and
  `--issues-json` support offline checks. Cost is one API request per 100 issues (`per_page=100`,
  page cap 100), so 1,000 builds is ~10 requests and 10,000 ~100. `build-deploy-page.yml` installs
  `pillow==13.0.0`, fetches the live `cloud-builds.png` as a fallback and runs the script to
  `docs/cloud-builds.png` before `mkdocs build --strict` with `continue-on-error: true` and
  `timeout-minutes: 10`. `mkdocs` copies it to `site/cloud-builds.png`, which is what
  README line 157 loads; the image is generated in the runner and never committed.
- **Retention is a date test at deploy time**: `CUSTOM_KEEP_DAYS` (14) and `CUSTOM_MAX_MB` (400) are
  top-level `env:` entries in `build-deploy-page.yml`; the mirror and post steps read them from the
  environment with no defaults of their own. They drop folders oldest-first, and the survivors become
  `custom/index.json`, which also carries `keep_days` - `flasher.html` reads it for the "expired"
  message, falling back to `about two weeks`. Static copies of the window: `.github/ISSUE_TEMPLATE/cloud-build.md`
  (14 days), `README.md` and the `cloud-build.yml` header comment (two weeks). `user-builds` is
  no longer written; the pruning step in `build-release-firmware.yml` still skips that tag.
- **A custom build is same-origin, which is the whole point.** The page reads `custom/<issue>/build.json` to tell
  present from expired - a real 200/404, impossible against a release asset (`github.com` sends no CORS header on
  the 302, measured 2026.12.02). It flashes the three images from the offsets carried in the link, with no manifest
  and no picker, and lists them with the esptool command; the download links are named
  `ehradio_<version>_<asset>_{bootloader,partitions,firmware}.bin` over the short `custom/<issue>/<kind>.bin`
  URLs (the esptool command keeps the short local names). Under them the page says the firmware can instead be
  uploaded from Settings, and links the release's `WebUI_Files.zip` as `ehradio_<version>_WebUI_Files.zip` - that
  one is the cross-origin release asset (no copy in `custom/<issue>/`), so the `download` alias is best-effort and
  the browser may save it as `WebUI_Files.zip`; `#custom-webui` stays hidden when the link carries no release
  version. The official path is unchanged: manifests, the version
  selector, and the optional pre-packed filesystem image. Offsets come from the tag's partition table (`app0`), the
  chip family (bootloader 0x0 on S3, 0x1000 otherwise) and the fixed 0x8000 partition table, computed by
  `flash_offsets()`.

### Release versions on the site (`docs/versions/<tag>/`, `versions/index.json`)
- `build-deploy-page.yml` copies the newest `RELEASES_TO_KEEP` (10) non-prerelease releases into
  `docs/versions/<tag>/` with today's layout (`firmware-info.json`, `manifests/`, `firmware/`), which is why the
  manifests' `../firmware/...` paths need no change at all. The number matches `build-release-firmware.yml`'s
  `KEEP_LATEST` (10), so the flasher offers every release that exists; at ~20-28 MB each that is ~250 MB of the 1 GB
  Pages limit, next to the root copy and `CUSTOM_MAX_MB`. Every deploy re-fetches them all, so the count is a
  deploy-time cost as well as a size one.
- `versions/index.json` is written from folders that completed, newest first. Both `flasher.html` and
  `firmware.html` read it, default to its first entry and use `?version=<tag>` to preselect; a missing index leaves
  the page on the root copy, which is the pre-version behaviour.
- The root `firmware-info.json`, `manifests/` and `firmware/` stay for old links, ESP Web Tools and the
  preserve-published-assets logic. Cost: about 20 MB per version, against the 1 GB Pages limit.
- Variants in `firmware-info.json` carry `board` (the board env) so `flasher.html?board=` can preselect a variant
  without fetching every manifest.

### `src/core/options.h`
- Canonical fallback defaults and compile flags; includes `myoptions.h` when present; **owns all compile-time
  guardrails** inline, right next to each respective define.
- Holds only genuine user tweaks: hardware defaults, feature gates, and the one connection-attempt count worth
  changing per site (`WIFI_ATTEMPTS`). Stable values that nobody tunes live with the code that reads them instead -
  network timings in `network.cpp`, buffer sizes in `netserver.cpp` / `mqtt.cpp` / `config.h`, task delays in
  `display.cpp` / `player.cpp`, and the two cross-cutting sizes (`STATION_FIELD_LENGTH` in `config.h`,
  `MQTT_URL_SIZE` in `mqtt.h`).
- Defines: hardware defaults (pins, feature gates); source URLs (`FILESURL` for WebUI files, `CHECKUPDATEURL` /
  `VERSIONSTRING` / `CHECKUPDATEURL_TIME` for the version check on every build, `UPDATEURL` only with
  `ENABLE_OTA_UPDATES`); `CHECK_FOR_UPDATES` is the default of the runtime "Check for Updates" setting, on for
  the `ENABLE_OTA_UPDATES` builds; weather defaults and thresholds; battery defaults/curve/thresholds; WebUI and
  localization defaults; curated list defaults. **Exception**: locale and language options are handled by
  `locale.h`.
- **SPI architecture - Named Bus System** (internals auto-derived; do NOT define `SPI_BUS_SECONDARY`, `SPIA` or
  `VS1053_SPIBUS` in `myoptions.h`):
  - **Bus A** = `SPIA` (alias for `&SPI`, the default ESP32 SPI instance). Pins configured by
    `SPI.begin(SPIA_SCK, SPIA_MISO, SPIA_MOSI)` in `Config::init()` when `SPIA_SCK` is defined; otherwise
    `SPI.begin()` uses hardware defaults.
  - **Bus B** = `SPIB` (`SPIClass SPIB(SPI_BUS_SECONDARY)` declared and initialized in `config.cpp`). Only exists
    when `SPIB_SCK` is defined. `SPI_BUS_SECONDARY` uses symbolic constants: `VSPI` (ESP32) / `FSPI` (ESP32-S3) for
    the primary bus, `HSPI` for the secondary bus on all targets.
  - **Bus pin defines** (set in `myoptions.h`): `SPIA_SCK/MISO/MOSI` manually, or `SPIA_DEFAULT` (chip default
    pins), `SPIA_DEFAULT_XMISO` (chip default SCK/MOSI, MISO=255 - for display-only Bus A); `SPIB_SCK/MISO/MOSI`
    manually, or `SPIB_DEFAULT`. `SPI.begin()` / `SPIB.begin()` are only called when the respective SCK is defined
    and `!= 255`; I2C-only builds skip SPI init entirely.
  - **Per-peripheral bus assignment** (char literals `'A'` or `'B'` - NOT strings): `SD_SPI`, `TS_SPI`,
    `VS1053_SPI`. `VS1053_SPI` resolves `VS1053_SCK/MISO/MOSI` from the matching bus pins (soft - does not override
    direct pin defines). SD and TS use the bus *object* directly (`SPIA`/`SPIB`).
  - **`VSPI FSPI` shim** - defined when target is not ESP32 (`!CONFIG_IDF_TARGET_ESP32`) for third-party library
    compatibility.
  - **VS1053 bus assignment** - `VS1053_SPIBUS` auto-derived. `VS1053_CS != 255` requires `VS1053_SCK` to be set
    (via `VS1053_SPI` or directly); `#error` if missing. Resolves to `SPIB` if `VS1053_SCK == SPIB_SCK`, otherwise
    `SPIA`. Used as `&VS1053_SPIBUS` in the `Audio` constructor in `player.cpp`.
  - **SD bus selection** - `SDREALSPI` macro in `sdmanager.cpp` (SPI transport only): `SPIB` when `SD_SPI == 'B'`
    and `SPIB_SCK` is defined, otherwise `SPIA`.
  - **Touchscreen bus selection** - inline in `touchscreen.cpp` `init()`: `SPIB` when `TS_SPI == 'B'` and `SPIB_SCK`
    is defined; `SPIA` when `TS_SPI == 'A'`; `ts.begin()` (default `&SPI`) otherwise.
- **SD card defines** (set in `myoptions.h`, fallback `255` = disabled in `options.h`): `SD_CS` (chip-select pin;
  `255` disables SD entirely; **`254` is a sentinel meaning "SD present but on SDMMC"**, set automatically by
  `options.h` when SDMMC pins are defined, so every pre-existing `SD_CS!=255` test keeps working); `SD_SPI 'A'/'B'`
  (not required when `SD_USE_MMC` is set); `USE_SD` (feature presence macro, derived from `SD_CS!=255`).
- **SDMMC transport (ESP32-S3 only)** - defining any of `SDMMC_CLK`/`SDMMC_CMD`/`SDMMC_D0`/`SDMMC_D1`/`SDMMC_D2`/
  `SDMMC_D3` in `myoptions.h` defines `SD_USE_MMC` and switches the card from SPI to the native SD host.
  `SDMMC_CLK`/`SDMMC_CMD`/`SDMMC_D0` are required; adding `SDMMC_D1`/`SDMMC_D2`/`SDMMC_D3` selects 4-bit mode. Only
  all-six or first-three is accepted - a partial set, or any non-S3 target with SDMMC pins, is a compile `#error`.
  `SDMMC_FREQ` (0 = driver default 40MHz high speed) overrides the mount frequency. The header comment records that
  SD modules carrying a 74LVC125A/level-shifter cannot work, because CMD must be bidirectional.
- **I2S internal DAC**: `USE_AUDIO_ESP32_DAC` - defined directly in `myoptions.h` to use the ESP32 internal DAC
  (ESP32 only, not S3). `I2S_INTERNAL` boolean is removed.
- **Guardrail conventions** (maintain these when adding new options):
  - `#error` for hard-invalid values: wrong board type, mutually exclusive decoders, enum/constant out of range
    (e.g. `TS_MODEL`, `RTC_MODULE`), bad logical cross-constraints (e.g. `BTN_PRESS_TICKS <= BTN_CLICK_TICKS`,
    `BATTERY_CRITICAL_THRESHOLD >= BATTERY_LOW_THRESHOLD`).
  - `#warning` + `#undef` for out-of-range tunables in `/* USER DEFAULTS */` (e.g. `SOUND_VOLUME`,
    `SCREEN_BRIGHTNESS`): reverts silently to default but emits a visible warning in the build log.
  - `static_assert` with `__builtin_strcmp` for enumerated string options (e.g. `WEATHER_API`,
    `WEATHER_WIND_SPEED_UNITS`). **Update the `static_assert` whenever a new provider/value is added.**
- **What is intentionally NOT guarded**: booleans (compiler error is obvious), pin numbers (board-dependent range),
  free-form strings (`AP_SSID`, `MQTT_*`, URLs), colour macros (R,G,B triplets), `AUTOBACKLIGHT(x)` (C macro
  function), `BATTERY_CURVE_MV/PCT` (already has `static_assert` in `battery.cpp`).
- **PSRAM is mandatory** - `options.h` refuses any build without `BOARD_HAS_PSRAM` and accepts only
  `ARDUINO_ESP32_DEV` / `ARDUINO_ESP32S3_DEV` (ESP32-C3 is rejected by name). Add `-DBOARD_HAS_PSRAM` to
  `build_flags` in `platformio.ini`. The libraries keep their SRAM fallbacks as last-resort degradation, but a
  PSRAM-less build is no longer supported.
- **PSRAM budget** - the per-consumer sizes and the per-build totals are tabulated at the top of `options.h`, right
  after the board/PSRAM guards. The display framebuffer and VU canvas lines are TFT-only (an OLED build has neither);
  the WebUI cache is opportunistic and falls back to LittleFS, so it is headroom rather than a hard requirement.
- **Buffer bar visual mapping**: `BUFFERBAR_VISUAL_FULL_KB` is the byte count at which `player.inBufferFilled()`
  renders as a full bar (`1024 * 250`); the widget's `setValue()` is clamped to it by `normalizeBufferbarValue()` in
  `display.cpp`. It is a fixed byte count on purpose: the bar shows fill, not listening time, so it saturates at a
  different number of seconds on every bitrate. (`BUFFERBAR_VISUAL_FULL_PERCENT`, default 82, no longer exists.)
- **The audio-risk display limiter was removed on 2026.11.27.** It multiplied `DSP_TASK_DELAY` by 4 while the audio
  ring was thin (`AUDIO_RISK_ENGAGE_MS` / `AUDIO_RISK_RELEASE_MS`, `audioRingAtRisk()`, and the
  `streamBytesPerSecond()` rate that only it read). `DSP_TASK_PRIORITY 5` gives the display the slices it needed, so
  the throttle had nothing left to win and made the VU and scroll visibly stutter. `loopDspTask()` sleeps plain
  `DSP_TASK_DELAY` again. The boot-phase slowdown, which is a different mechanism, is untouched.

### `src/core/options_overrides.h` (the force-included config)
- **Why it exists**: third-party libraries are their own translation units and never include `options.h`, so a value
  defined only there never reaches them. `AsyncTCP.h` guards each macro with `#ifndef`, so anything defined before it
  is first included wins; without this header the library's own defaults (`CONFIG_ASYNC_TCP_RUNNING_CORE -1`,
  `CONFIG_ASYNC_TCP_USE_WDT 1`, `CONFIG_ASYNC_TCP_QUEUE_SIZE 64`) were what ran.
- **`options.h` must never be force-included**: it is not library-safe. It `#include <SPI.h>` (a library TU's
  compile line lacks the SPI include path: `options.h:273:10: fatal error: SPI.h: No such file or directory`, the
  `Wire.cpp`/`libf41` failure) and uses C++-only `static_assert` while `build_flags` also apply to `.c` TUs.
- **Rules for the file**: preprocessor only, no framework/library includes, no types, no C++ syntax, and only values
  a library must agree with us about. `es3c28p` compiles the framework's `esp32-hal-*.c` files through it, which
  proves it stays C-safe.
- **Contents**: the `myoptions.h` include (first, so user values beat every default here), the `VS1053_CS 255`
  default (the core rule needs it; `myoptions.h` defines it only for VS1053 builds), the `NETWORK_CORE` derivation,
  and the `CONFIG_ASYNC_TCP_*` overrides: queue size (64 on S3, 32 otherwise), running core, WDT, priority (4) and
  `CONFIG_ASYNC_TCP_STACK_SIZE 8192`.
- **`CONFIG_ASYNC_TCP_STACK_SIZE 8192` is a raw `xTaskCreate` depth** (`AsyncTCP.cpp` passes it straight through).
  Its comment here calls that depth **words** (library default `8192 * 2` = 64 KB, override 8192 = 32 KB), while
  `netserver.cpp`'s `[Core.HWM]` comment reads the same default as 16 KB - the byte reading that matches the rest of
  the tree, and see the stack section in [`architecture.md`](architecture.md). Going lower than the value set needs an
  SD-upload HWM reading first, because the file manager's upload and OTA handlers also run on that task.
- **⚠ Editing this header does not rebuild the libraries.** A plain `pio run` after a change here reuses a stale
  `AsyncTCP.cpp.o`, so the new value silently does not take effect (observed: only the project's own TUs
  recompiled). After any change here, `pio run -e <env> -t clean` first, and confirm the log shows
  `Compiling .pio/build/<env>/libXXX/AsyncTCP/AsyncTCP.cpp.o`.
- **The `NETWORK_CORE` derivation is written to be evaluated twice**, with no marker macro: this header is compiled
  first, so `options.h` then meets the same lines with `NETWORK_CORE` already set. The `#ifndef NETWORK_CORE` guard
  is what makes the second evaluation a no-op. Keep the two copies identical.
- **`myoptions.h` is the user channel**: values set there (e.g. `CONFIG_ASYNC_TCP_USE_WDT 0`) reach the libraries
  because it is read here before any default - only in builds carrying the force-include (root `platformio.ini` and
  `builds/trip5/platformio.ini`; the other `builds/*` templates do not, and there the classic `options.h` copy is
  live).
- sdkconfig macros (`CONFIG_IDF_TARGET_ESP32S3`) are defined at force-include time, so a target check works here
  without a board-macro proxy.
- **The AsyncTCP core is pinned, not locked**: `CONFIG_ASYNC_TCP_RUNNING_CORE` defaults to `NETWORK_CORE` but both
  may be overridden. Its task priority is overridden to 4 (the library default is 10), which puts it above every
  task we create except the display; on a VS1053 build it shares core 0 with the audio decode.

## Compile-Time Modularity and Build Variants (`#if` / `#ifdef` behaviour)

This codebase is strongly compile-time modular. Runtime behaviour can differ significantly even with the same source,
depending on the selected PlatformIO environment and macro definitions.

### Where behaviour is selected
- `platformio.ini`: which board/env is built; source inclusion via `build_src_filter`; build flags that
  enable/disable subsystems.
- `myoptions.h`: hardware profile pins and feature toggles; indirectly controls which code paths in `src/core/*` and
  `src/displays/*` compile.
- `src/core/options.h`: fallback defaults and many `#ifndef` guards; the central place where missing user macros are
  filled.

### What commonly changes between builds
- Audio backend: I2S vs VS1053 are mutually exclusive - enforced via `#error` in `options.h`.
- Display backend:
  - `DSP_MODEL` = controller chip, `DSP_WIDTH`/`DSP_HEIGHT` = panel resolution; SPI or I2C may be detected by the
    `I2C_SDA`/`I2C_SCL` pin defines. Resolution defaults per `DSP_MODEL` in `options.h`, overridable in
    `myoptions.h`.
  - **`dspcore.h`**: one `#elif` per `DSP_MODEL`, sets the feature flags (`PSFBUFFER` for the TFT class, `DSP_OLED`
    for the monochrome class).
  - **`dspfont.h`**: selects the bootlogo by resolution, and holds the system-font and clock-font tables (the clock
    font and its size are runtime values, not resolution-derived ones).
  - **`dspconf.h`**: selects `conf/display*conf.h` by resolution x display category. Display driver `.h` files
    delegate conf/font/bootlogo to these central files - no per-file branches for resolution. Conf files no longer
    define `DSP_WIDTH`/`DSP_HEIGHT` (set upstream in `options.h`).
  - **Removed enum values** (collapsed into resolution variants): `DSP_ST7789_240`, `DSP_ST7789_76`,
    `DSP_SSD1306x32`, `DSP_SSD1305I2C`, `DSP_SSD1327_64`. I2C variants are detected by `I2C_SDA` and `I2C_SCL`.
    ST7735 `DTYPE` is still required for the library; resolution auto-derived from `DTYPE` in `displayST7735.h`.
  - **Display-driver file style** (`display*.cpp`): all `#define`s (`SCREEN_ADDRESS`, `I2CFREQ_HZ`, `DEF_SPI_FREQ`)
    sit at the top outside any `#if`; the one `#if I2C_SDA!=255 && I2C_SCL!=255` / `#else` holds a COMPLETE
    constructor and a COMPLETE `initDisplay()` on each side (no function straddles the boundary); `#if` bodies are
    indented like `if` bodies; the shared post-begin tail (palette + cp437/flip/invert/setTextWrap) is a file-local
    `static void dspMonoTail(DspCore&)` called from both branches. A tail that needs a protected driver call
    (SSD1327's `oled_command` brightness block) is duplicated inside each branch instead.
  - **I2C/SPI frequencies**: `I2CFREQ_HZ` defaults to 800000 - 2x the 400 kHz most modules guarantee and below the
    1 MHz I2C ceiling. The fontsize-2 meta line needs it (400 kHz dropped it to 23/28 px/s, 23 px behind). Every I2C
    OLED constructor must PASS it as `clkDuring`; SH1107 and SSD1305 used to omit it and ran at the library's
    400 kHz default. `DEF_SPI_FREQ` must be a clean divisor of the 80 MHz SPI source (8/16/20/40 MHz); 24 and 60
    are not `80/integer` and silently fall back to the nearest achievable rate, so the declared number would lie.
  - **How each SPI driver applies its speed** - three mechanisms, and the macro must be present in every file or a
    `myoptions.h` override is dead:
    - `Adafruit_SPITFT` family (GC9A01A, ST7735/89/96, NV3007, ILI9341): `begin(); if (DEF_SPI_FREQ > 0)
      setSPISpeed(DEF_SPI_FREQ);` - a `0` default is valid here and means "keep the library default". ILI9341 was
      the last one wired this way.
    - Constructor `bitrate`/`clkDuring` arg (SSD1306, SSD1305, SH1106/7, SSD1327, Jamis SSD1322): speed is set at
      construction, so the default **must be a real value** (8 or 16 MHz) - `0` is not valid there.
    - ILI9486_SPI (ILI9488): the macro is used directly in `SPISettings`; it was called `SPI_SPEED` and was renamed
      to `DEF_SPI_FREQ` on 2026.11.29. The file is ours now, so its own `#ifndef DEF_SPI_FREQ` supplies the default.
    - ILI9225: `Adafruit_ILI9225` exposes no `setSPISpeed()`/`begin(freq)`; speed is the library default and has no
      macro.
- Network/update features: some online update and service behaviour is compiled out by feature flags.
- Touch, RTC, SD, battery helper behaviour: each has compile gates that can remove handlers/routes or no-op logic.
- **MQTT is the exception**: it is always compiled and gated at runtime by the `mqttenable` setting.

### Build-variant risk pattern
- A fix validated in one env may not compile or behave in another env because different source files are included,
  different `#ifdef` branches are active, and defaults from `options.h` may mask missing `myoptions.h` values.

### Practical checklist before merging a change
1. Confirm which env(s) the change targets in `platformio.ini`.
2. Check affected macro guards in touched files.
3. Verify any new setting has safe defaults in `options.h`.
4. Ensure mutually-exclusive hardware blocks still compile (audio/display especially).
5. If possible, do at least one alternate-env compile sanity check.
