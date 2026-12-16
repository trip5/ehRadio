# ehRadio Code Summary (Human + AI Operational Map)

This is the **index** of the ehRadio code summary. The summary exists to cut re-analysis cost for humans and AI
agents: it holds file-to-responsibility maps, cross-file contracts and traps that are not visible in any one file.
It is deliberately split into area files so a reader loads only the area a change touches - the whole summary is far
larger than a working context.

## How to use

- Read this index first, then the area file(s) for the area you are changing (Rule #5 in [`ai-coding-guide.md`](ai-coding-guide.md)).
- Keyword-search the folder (for example `search_files` on `.github/code-summary/`); every area file carries `###`
  subheadings so a hit lands inside a small block.
- An area not listed below means the code is the source of truth: read it, then add an area file and a row to the map.
- Link live documents and code comments by area file and heading, never by line number (see *Anchors* below).

## Area map

| Area | File | Read when |
|------|------|-----------|
| Architecture & boot | [`architecture.md`](code-summary/architecture.md) | Touching `main.cpp`/`setup()`, boot order, logging macros, the crash report, task creation or stack sizes, or shared behaviour of the two audio backends |
| Build & config | [`build-and-config.md`](code-summary/build-and-config.md) | Editing `platformio.ini`, `options.h`, `options_overrides.h`, `myoptions.h`, the cloud build, release outputs, or a compile-time variant |
| Core: config & startup | [`core-config-and-startup.md`](code-summary/core-config-and-startup.md) | Changing a persisted setting or NVS key, a default, playlist/index init, the store layout, or the boot sequence |
| Core: network & server | [`core-network.md`](code-summary/core-network.md) | Touching WiFi, time sync, the reconnect/reset ladder, or any HTTP/WebSocket route, request type or response shape |
| Core: commands & controls | [`core-commands-and-controls.md`](code-summary/core-commands-and-controls.md) | Adding or changing a command, a channel's blocklist, a control event, MQTT, or a small hardware peripheral (battery, backlight, RGB LED, RTC, touch) |
| Core: player & audio | [`core-player-and-audio.md`](code-summary/core-player-and-audio.md) | Touching the player request/state machine, stream or track changes, title/bitrate publish, the playlist validator, or playlist-line helpers |
| Core: display | [`core-display.md`](code-summary/core-display.md) | Changing display mode switching, the screen refresh/request queue, the screensaver lifecycle, or the page compose path |
| Core: SD & FileManager | [`core-sd-and-filemanager.md`](code-summary/core-sd-and-filemanager.md) | Touching SD mode, `playlistsd.csv`/`indexsd.dat`, SD Manager routes, uploads, deletes, re-index, or card mutations |
| Displays | [`displays.md`](code-summary/displays.md) | Working in `src/displays`: `dspcore.h`, driver differences, `conf/*.h`, layout/theme registry neighbours, `pretext` |
| Displays: fonts & rendering | [`display-fonts-and-rendering.md`](code-summary/display-fonts-and-rendering.md) | Changing font tables/assets, the GFX render pipeline (`commongfx.h`, `psframebuffer.h`), the framebuffer, or widget memory ownership |
| Displays: VU & render fixes | [`display-vu-and-fixes.md`](code-summary/display-vu-and-fixes.md) | Touching VU drawing, VU style/rotation, or a symptom covered by the SH1106 / rotated-VU fix notes |
| Themes & palette | [`themes-and-palette.md`](code-summary/themes-and-palette.md) | Changing a theme field or id, the `themes.h` table, the `:root` palette in `data/www/style.css`, or running the theme tool |
| Layouts & editor | [`layouts-and-editor.md`](code-summary/layouts-and-editor.md) | Editing layout/conf files, `conf_index.h`, the layout registry, the layout editor page, or the theme-builder page |
| WebUI | [`webui.md`](code-summary/webui.md) | Changing WebUI behaviour or a page, a JS helper, the Playlist Validator UI, or a WebUI data JSON |
| Locale | [`locale.md`](code-summary/locale.md) | Anything locale-related - check Rule #8 first: the maintainer owns the locale files and tools |
| Libraries & hardware | [`libraries-and-hardware.md`](code-summary/libraries-and-hardware.md) | Touching `src/libraries`, an audio backend, a display driver family, a touch controller, or a hardware-specific path |
| Playbooks & matrices | [`playbooks.md`](code-summary/playbooks.md) | Adding or removing a runtime setting, asking which channel serves a behaviour, or changing the playlist format or the `dBcut` token |

## Mandatory Maintenance Directive

If a change affects code interactions (how files/modules interact), storage keys, WebUI contracts,
locale/build/dependency behavior, or other external contracts, update the **relevant area file** in
`.github/code-summary/` in the same change set (Rule #4 in [`ai-coding-guide.md`](ai-coding-guide.md)); bug fixes that
restore expected behavior are exempt unless they also change those contracts.

- Add a row to the area map only when a new area file is created.
- History, measurements, tried-and-rejected options, and dates that are not themselves a contract belong in `plans/`
  (Rule #7), not here.

## Always-true invariants

The cross-cutting traps every firmware change must honour. They are listed here so that an index-only read still
carries them; the area files hold the detailed versions, and the prune passes reduce their copies to pointers back to
this section.

- **Config cascade**: `platformio.ini` (env `#define`) -> `myoptions.h` -> `options.h` (fallback). Libraries never see
  it; the library-visible subset is `src/core/options_overrides.h`, force-included into every TU, preprocessor-only
  and dependency-free. Never force-include `options.h`.
- **Filesystem staging**: builds stage into `.pio/fsdata/<env>/`; nothing writes to `data/`.
- **One `File` has one owning task**: never close or reassign a handle another task may use; open, use and close it
  inside the one call, or take a mutex.
- **Never do flash or SD I/O inside a critical section** (`portENTER_CRITICAL`); use a FreeRTOS mutex.
- **One long operation at a time**: a second request of the same kind is refused (409 + reason), not made to share
  state.
- **Shared state belongs to the owning task**: a web handler stages it and queues a request; the owning task applies it
  without re-reading the live source over the staging area.
- **A long card operation reachable from a web handler feeds the watchdog** (`sdFeedWatchdog()`) and stamps the idle
  clock (`filemanager.touch()`).
- **A subsystem that owns a filesystem is shut down before that filesystem is erased** (`LittleFS.format()` takes
  every open handle).
- **Coalesce repeated display requests in `Display::putRequest()`**, not in the caller.
- **Logging**: only `FUNCTIONLOG` takes a category; `SERIALLOG`, `SERIALLOGX`, `BOOTLOG`, `BOOTLOGX` and `ERRORLOG`
  are `#define X(fmt, ...)`, so passing a category passes it as the format. `ERRORLOG` is for a loss, not for a
  recovered failure.
- **`dsplocale.h` defines its tables inside the header** (~48 KB per TU): never add that include to a new file; call
  `l10n(...)` from one that already has it.
- **Palette**: every colour is a `:root` custom property in `data/www/style.css`; a theme is one
  `:root[data-theme="N"]` block there. Never a second stylesheet, never a colour literal in a rule.
- **One playlist grammar, two implementations**: `Utility::parsePlaylistLine()` (`utility.cpp`) and
  `parsePlaylistLine()` (`script.js`) change together; `formatPlaylistLine()` is the only writer.
- **The `dB` prefix is load-bearing**: yoRadio reads the field with `atoi()`, so `dB12` is inert there while a suffix
  `12dB` would read as their `ovol 12`. Internally `config.station.dBcut == -1` means "not measured".
- **`theme_t` and `ThemeData` are `memcpy_P`'d**: their shapes must match exactly; a new field lands in four places
  (guide checklist item 9).
- **Commands**: a new, renamed or removed command in `commandhandler.cpp` gets its `Commands.md` row in the same block
  and position, matching `isBlockedForSource()` (guide checklist item 8).
- **Locale files and tools are the maintainer's** (Rule #8): never edit `src/locale/**/*.json` or run a locale tool
  unless asked; display strings only via `l10n(L10N_XXX)`.

## Keeping this usable

- Keep each area file under roughly 500 lines. A section that pushes past that needs `###` subheadings (so grep and a
  range read land in the right block) or its own area file and a map row.
- Dates only where the date is itself a contract (a store migration); never as narration.
- History, measurements and rejected options go to `plans/` (Rule #7); the reason a line exists goes in a short
  comment beside it (Rule #6).
- Each area file opens with a one-line pointer back to this index; keep it.

## Anchors

Older `plans/*.md` files cite `.github/code-summary.md:NNNN`. Those line numbers refer to the single-file version before
the split; do not translate them, and do not add new ones - plans are working memory (Rule #7). Live documents and code
must link by area file and heading.

---

> Tracked issues and risk notes are in `.github/code-issues.md`.
