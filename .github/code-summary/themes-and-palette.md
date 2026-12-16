> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## `src/displays/themeregistry.h` / `themeregistry.cpp`

### The registry
- **One flat list of ids serving two sources.** Ids `0..12` are the compiled `_themes[]` table, ids `13..22` are the
  ten user slots whose files live in `/data/xtheme1..10.json`. Readers ask for a copy (`themeCopy()`) or a name,
  never for the table, and the rest of the firmware only ever sees `config.theme` - which is why blending the two
  sources needed no changes outside `config.cpp` and `display.cpp`.
- **`themeCount()` is a constant 23, and "is anything there" is a separate question** (`themeFilled()`).
  `config.store.themeId` is persisted, so a count that shrank - or an id that moved because a file was deleted -
  would silently re-point the device at a different theme. `themeAt()` returns `nullptr` for an empty custom slot,
  so nothing can dereference one.
- **`themeValidId()` has a two-phase rule, and it exists purely because of boot order.** `config.loadTheme()` runs
  from `_initHW()`, before LittleFS is mounted, so a custom id cannot be judged on that pass - answering "0" would
  forget the user's choice for the whole session. Until `themeLoadSlots()` has read the files the custom ids are
  left alone, the caller falls back to built-in 0 for the palette, and `Startup::checkLittleFSandVer()` re-runs
  `loadTheme()` once the slots are known.
- **The element table is reached only through `themeElementKey()`, `themeElementLabel()` and
  `themeElementCount()`.** These three are the only way in, so `elementIndex()`, `themeJsonFor()` and the WebUI
  route never index the table and cannot disagree about what an element is called. Past the end they return `""`
  rather than trapping, so a loop over the count needs no guard at each use.
- **One document shape, one parser, and one rule: known keys, missing keys zeroed.** `{ "name": "...", "colors":
  { ".key": 565 } }` is the slot file, the Save body and the Apply body alike. Reading iterates the document's own
  members and matches each key against `_themeElementNames` rather than looking up each of our keys in turn - which
  keeps any key text legal, brackets and dots included, and makes an unknown key simply ignorable. A key the
  document leaves out comes back **black**, in every context: there is no inherit-from-a-base rule any more (it
  made a partial file mean different things in different places - the loader inherited from built-in 0, the preview
  from the theme in use - and the editor always sends all 43 keys). There is no `version` field either - the keys
  are the contract. An `[r,g,b]` array is still accepted in place of a 565 integer.
- **`themeJsonForAllSlots()` is the Backup All writer, and a backup is a SET of themes.** It emits the filled slots
  in slot order and nothing else - no `null` for an empty slot and nothing padded on the end - or, when exactly one
  slot is filled, that slot's own document, so the two export buttons agree on a one-theme device. A restore packs
  these themes into whatever slots are free, so declaring an emptiness would describe an intent the reader does
  not honour.
- **`themeJsonFor()` REPLACES the buffer it is given; it does not append, and the array writer depends on knowing
  that.** Each element is built into its own `String` and then appended. Handing it the array's own buffer
  overwrote the `[` with the first theme and then each element overwrote the one before, leaving the last filled
  slot's document followed by a stray `]` - invalid JSON, invisible until two slots were filled. The contract is
  stated on both functions so the next caller cannot repeat it. `themeJsonFor()` builds the output by hand rather
  than with a serializer, so the keys are emitted exactly as `themes.h` spells them.
- `themeStaging()` is the one scratch theme a preview is parsed into and `themeStagingCopyTo()` is how the display
  task collects it; a second POST overwriting it is harmless, since it carries newer colours for the same repaint
  and a torn read could only mix two of the user's own palettes.
- **A knowingly accepted cost:** the built-in tables are `const` at namespace scope, so including `themes.h` here
  makes a second copy for this translation unit (about 2 KB of flash). Giving them one definition would mean
  restructuring a header that `theme_tool.py` generates into.

### `src/displays/themes.h`
- Runtime theme switching data, loaded from PROGMEM at runtime.
- `ThemeData` struct: 37 `uint16_t` colour fields + `playlist[5]` - 42 in all - and it mirrors `config.h`'s
  `theme_t`, which is what lets `memcpy` carry one into the other. `const ThemeData _themes[] PROGMEM` is the array
  of presets (default + imported), reached only through the registry; `const char _themeNames[][64] PROGMEM` holds
  the WebUI dropdown names; `RGB(r,g,b)` packs 8-bit RGB into RGB565 `uint16_t`.
- **`_themeElementNames[] PROGMEM` is the contract with the theme files and the editor.** One entry per `uint16_t`
  field of `ThemeData`, in declaration order, each pairing a `key` with a `label`. The key is the wire and file
  name - `playlist` is 0-based (`.playlist[0]` is the first entry) so the file and the struct agree directly - and
  the label is what a human reads, which the editor shows by default with the key a click away. A label is never
  parsed, matched or stored, so renaming one cannot touch a byte of a theme file. **One element per line is the
  point:** two parallel tables would let a key be added without its label and shift every entry after it, while a
  count-based check still passed. A `static_assert` ties `sizeof(ThemeData)/sizeof(uint16_t)` to the table's
  length: adding a field to the struct fails the build until an entry is added here, rather than silently orphaning
  that key in every theme file on disk.
- **Every colour in `_themes[]` is written on the 565 steps** - `level * step`, so red and blue are multiples of 8
  and green of 4, the same numbers `editor.html` shows. A spelling of the same colour and not a change to it:
  `(r >> 3) * 8` packs back to the same 565 that `r` did, so the 502 literals `theme_tool.py -q` moved in the
  shipped file compiled to a **byte-identical firmware** in all three environments.
- Populated by `theme_tool.py -i`, which takes either an old-style `#define COLOR_*` file or a WebUI JSON export
  (one theme or a whole backup), routes both through the same fallback rules, and snaps everything it writes onto
  those steps. See [`theme_tool.md`](../../src/displays/theme_tool.md).

### `.line` and `.vuaxis`, the two derived entries
- **Both derive from `.div`, and their place in the entry is fixed because the entries are designated
  initialisers**: `line` sits between `.div` and `.weather`, `vuaxis` between `.weather` and `.vupeak`. The rules
  are part of the palette now: **`.line` = `.div`** (the divider's ink) and **`.vuaxis` = `.div` x 0.25**
  (truncated per channel, like every other computed colour).
  - `.vuaxis` was originally set to `.clockbg` in all 13 themes, which is wrong in principle and in fact: the axis
    is a *reference line* and `.clockbg` is a *background* shade, so the copy left the axis nearly invisible in
    Graphite (10,10,10), UltraPerfect (0,0,0), White and Black (229,229,229 on a 255 background), Ocean (0,0,62 on
    0,0,91) and vip-cxema (29,29,0). A quarter of the divider keeps contrast on black and on white alike (63 for a
    white divider, 22 for Graphite's 91).
  - Consumers, which is why both had to be wired as well as recalculated: `.vuaxis` is the seventh argument of
    `VuWidget` and colours every reference line it draws (centre cross, bar baseline, histogram line, Spectrum
    divider and mirror divider) - `display.cpp` was constructing and re-initialising the widget with **six**
    arguments, which does not compile against the seven-parameter signature, and the colour reached nothing.
    `.line` colours `_underline` / `_overline`, the two `FillWidget`s built from a layout's `underLineConf` /
    `overLineConf` in `_buildPager()` and re-initialised on a layout switch beside the other fills; the merge
    declared the members and added them to the player page but never created them, so they were always null.
  - Reduced palettes override the rule, deliberately: `displaySSD1322.cpp` sets `.line = GRAY_9` (equal to its
    `.div`) and `.vuaxis = GRAY_3`, since a four-shade grey palette has no quarter of `GRAY_9`, and
    `oledcolorfix.h` sets both to `TFT_FG` because a one-bit panel has a single ink.
- **The two lines are one widget type at two depths, and the depth is where each is added.** `underLineConf` and
  `overLineConf` are `FillConfig`s rendered by `FillWidget` in `theme.line`, and either can be a frame rather than a
  fill (they honour `outlined`). A page draws in two stages: `Page::setActive()` walks its own `_widgets` then its
  `_pages` in insertion order. So the **under line** is added with `addWidgetFirst()` (the first widget of
  `PG_PLAYER`, behind the meta band and the text), while the **over line** goes to `_overLinePage`, attached to
  `PG_PLAYER` after `_footer`, which makes it the last thing that page draws, footer row included. Consequences:
  the footer cannot cross the over line, and a widget `_reinitWidgets()` creates on a layout switch (VU, title2,
  weather, volbar, bufferbar) lands below the over line too. `_overLinePage` is a child of `PG_PLAYER`, not of
  `_footer`, because the footer is shared with `PG_DIALOG`. `Page::loop()` descends only into `_widgets`, never
  into `_pages`, so nothing in a sub-page can be self-updating - which is why the footer holds only bars and text.
- **`outlined` in `FillConfig` means the shape for a fill, and still means "frame plus inset" for the two
  sliders.** `FillWidget::_draw()` reads it and draws `drawRect` instead of `fillRect`, in the same colour the
  widget was constructed with - `theme.line` for the two reference lines, `theme.metabg` for the meta band and the
  boot band, `theme.plcurrentbg` for the playlist highlight - and leaves the interior alone on purpose, because a
  frame that cleared its inside would erase the widgets it exists to enclose. `false` is what every conf in the
  tree writes, so no existing layout changed; and since a rectangle one pixel thick is its own outline, `outlined`
  does nothing visible to a hairline, which is the one thing to tell a layout author. `SliderWidget::init` keeps
  its own reading, used twice: the `drawRect` frame in `_draw()` and the inset `innerWidth = _width - _outlined *
  2` in `_drawslider()`. `SLIDER BARS` is exactly those two fields, and they take two theme colours
  (`volbarin`/`volbarout`) where a fill takes one. The master's section comment in `widgetsconfig.h` - both copies,
  the `BootData` one and the `LayoutData` one - reads `outlined` instead of `false`, as do all 37 occurrences
  across the 14 conf files; the tool copies the master's headers verbatim.
- **`metaBGConfInv` is consumed by a pointer swap, not by a second widget.** When `config.store.inverttitle` is on,
  `_applyState()` re-points `metaBGConf_ptr` at `metaBGConfInv` (falling back to `metaBGConf` when the inv conf is
  empty) and the single band widget is re-initialised from the inv geometry drawn in `config.theme.line` - so it
  reads as the rule under the station name instead of a band. What is dead is the exported `metaBGConf_ptr`'s
  sibling `metaBGConfInv_ptr`: it is assigned in three places (the initialiser, the null block for builds without a
  display, and `_setLayoutPointers()`) and never read, because the swap goes through `metaBGConf_ptr`.

## `src/displays/theme_tool.py`

### Import (`-i`) and fix (`--fix`)
- Imports old-style `#define COLOR_*` theme files and ehRadio JSON exports into `themes.h`, **and** writes the
  `themes.css` block that entry belongs to, so the two sides of a theme never arrive separately.
- Handles `#ifdef`/`#ifndef` branching to generate multiple theme variants (permutation); smart fallbacks for
  missing colours (e.g. `.dow` <- `.date`, `.battery` <- `.rssi`); meta fallback for everything else (uses `.meta`
  instead of zeros).
- `FIELD_ORDER` carries `line` (after `div`) and `vuaxis` (after `weather`), matching the struct: the emitted
  entries are designated initialisers, so the order is load-bearing. `COMPUTED_FALLBACK` derives the two entries
  from `div` - `line` at 100%, `vuaxis` at 25% - and both are listed in `DERIVED_RULES`, which exempts them from
  the `// needs fixing?` marker every other computed fallback keeps: they are rules, not guesses.
- Name truncation at 31 chars for `_themeNames[][32]`; `-n` sets the starting index (without it the entry is
  appended after the last one).
- **`--fix` is `--import`'s mirror and edits in place.** `-i` appends an entry and invents or confirms its name;
  `-f` replaces the *values* of ONE entry that already exists and takes the name from `_themeNames[index]` instead
  of asking - `--name` is ignored there and `_themeNames[]` is never written. `replace_theme_entry()` splices
  `emit_theme_entry()`'s output over the span `parse_entries()` reports, re-terminated with the file's own EOL,
  because the emitter builds with `\n` and `write_text()` does not translate. The input must hold a single theme:
  a `Backup All` array is refused, since a fix replaces one slot. `themes.css` is left alone unless the closing
  `[y/N]` prompt is answered yes, which calls `sync_one_block()` - `build_palettes` -> `theme_deltas` ->
  `collapse_families` -> `render_block` for that id alone. That is the one case where re-deriving after a hand
  edit is right: the entry just corrected is the newer truth.
- **`parse_entries()` spans begin at the entry's indentation, never at the preceding line terminator.** The pattern
  `(?m)^\s+\{\s+//` is matched against a *slice* of the file, so `^` can match at a leading newline and `\s+` then
  swallows it; the start is advanced past any `\r`/`\n` before it is recorded. Every consumer splices with these
  spans: a span that includes the previous terminator welds two entries into `},    {   // Name` the moment the
  entry is replaced - which is what `--fix` did before the normalisation, and nothing noticed because the file
  still compiled. `mode_delete()` consumes the terminator as a unit (`\r\n` or `\n`), since taking only the `\n`
  of a CRLF leaves a stray `\r` and eating every terminator welds the neighbours. `mode_audit()` reports any entry
  whose start is not preceded by a line break, with the line number.

### The palette files and the other modes
- **Three files hold the palette.** `data/www/style.css` keeps `:root` - the hand-authored design, its nine
  families and their aliases - plus every rule, and *imports* `data/www/themes.css` on its first line.
  `themes.css` holds one `:root[data-theme="N"]` block per display theme, each a short list of what differs from
  `:root`, and nothing else. `src/displays/themes.h` stays the authority for how many themes exist and their names.
  Nothing writes `:root`; every tool treats `style.css` as read-only input.
- **`--theme-name` is a declaration, not a comment**, because a page can read a stylesheet's VALUES but never its
  text. It is what lets `webui_tool.html` list the themes, and therefore what lets that page rebuild the file
  without ever seeing it. `themes.h` wins whenever the two disagree: `-i` rewrites every `--theme-name` from it on
  each run.
- **One file, one set of readers and writers**: paths, EOL-preserving read and write, `parse_master()`,
  `parse_blocks()`, `render_block()`, `render_file()`, `apply_edits()`, alias resolution, `ROLE_ORDER`,
  `find_families()`, `collapse_families()`, the `themes.h` readers, and the sync check. Three scripts import it, so
  no two of them can disagree about how a file is read or written.
- **`check_sync()` is the contract, `require_sync()` is the door.** The blocks must be exactly `0 ..
  len(_themeNames)-1`, in order, no duplicates, no gaps; anything else is a hard stop that names the ids and tells
  you to hand-edit until they line up. A name that differs is a warning and never a stop, because `themes.h` is the
  authority and the name is only a cache. A bare run (or `-a`) is exactly this report plus the quantise status and
  nothing else; every other mode calls the same check before touching anything.
- **`:root` is the anchor.** A block is a diff against `:root`, so there is no second reference to name: no
  `--anchor` flag, no `mode=`/`anchor=` marker, no empty-block convention - block `[0]` carrying declarations is
  normal. To retune the design: `--inflate`, edit `:root`, `--deflate`.
- **Maintenance modes**, over `themes.css` with the master from `style.css`, never reading `themes.h`: `--inflate`
  gives every block every role it lacks, at the colour it **already has in that block**, never the master hex, so a
  head's cascade survives being frozen; `--deflate` drops every declaration whose resolved value is exactly the
  `:root` one; `--deflate-lossy` does the same within `NEAR_MASTER`, one `[y/N]` per role per theme, default No.
  `--dry-run` reports instead of writing. Run over a canonical file `--deflate` must report nothing to do - that is
  the file's form check. **`--inflate` then `--deflate` returns the file byte for byte**, given the file is
  already in the canonical alphabetical form every tool writes; on a hand-ordered block it normalises the order.
- **Declarations are alphabetical everywhere, and there is no sort mode.** `ROLE_ORDER` is alphabetical and
  `render_block()` writes `sorted(props)`, so every block any tool creates or rewrites is alphabetical, including
  hand-added properties. `:root` is the one exception by design: grouped by family (standalone first, then
  `surfaces`, `edges`, `fills`, `outlines`, `highlights`, `actives`, `labels`, `infotexts`, `maintexts`),
  alphabetical inside each group.
- **The nine `:root` family heads are NOT roles, but a block may declare one.** `ROLE_ORDER` lists members only, so
  no palette is generated for a head. `find_families()` derives the map from `:root` itself - a head is a name
  another declaration points at that is not a role - so a hand-added family needs no list maintained anywhere. A
  theme can write `--outlines: #e3d25f` and move seven outline roles in one line, and `--deflate` folds members
  back into that line (the value most of them agree on wins; a member that differs stays declared as a deliberate
  split; a tie between two colours goes to the first member in family order). `webui_tool.html` breaks the same tie
  the same way.
- **Values may be `var(--other)`.** `resolve_value()` follows aliases block-first and then `:root`, so every
  comparison is on hex; a block that spells out `#262626` where `:root` says `var(--fills)` is redundant.
- `validate_props()` **checks that every palette declaration begins its line** (indentation only) and fails with the
  file and line number and the offending prefix. A stray character in front of `--role:` makes the declaration
  invalid CSS that the browser drops silently - the role then falls back to its alias, which presents as a colour
  that "does not apply".
- There is no lock and no `--update` any more: a theme is finished by not editing it, and every mode processes
  every block. The three hand-owned colours (`--page-bg`, `--list-bars`, `--playlist-hover`) are never generated,
  because no display theme carries a colour meaning "the browser window" or "the zebra stripe".

## `data/www/style.css`

### The palette: families, roles, hand-owned colours
- Primary stylesheet and the WebUI's only palette: the `:root` block at the top declares every colour variable
  (this was `data/www/theme.css`, folded in), followed by one `:root[data-theme="N"]` block per Display Theme that
  changes the palette. (The blocks themselves live in the imported `themes.css`.)
- On a non-TFT build there is no display palette, so the same setting is labelled "WebUI Theme"
  (`group_webui_theme`) and the `theme` command saves `themeId` without calling `display.applyTheme()` - on OLED
  that would only repaint the panel. On a TFT that call is compiled in, so `commandhandler.cpp` has to include
  `dspcore.h` for `DSP_TFT` to exist there at all.
- Variables are named by **role**, never by the colour they hold, and the **62 declarations in `:root` are grouped
  by family**: 9 family heads, 9 standalone colours and 44 members (53 roles: the generator derives 50, and the
  other three - `--page-bg`, the window around the app column; `--list-bars`, zebra rows; `--playlist-hover`, row
  hover - are hand-owned, though a block may set them like any other role). A head holds the one colour and its
  members point straight at it, so one edit moves the family and a theme splits a member by declaring that member.
  **A head is painted by no rule and never written into a block**: a name that appears only in `:root` is a head,
  and `theme_tool.find_families()` treats it as such.
- The nine standalone colours are `--input-border`, `--list-bars`, `--list-names`, `--logo`, `--logo-shadow`,
  `--logo-text`, `--page-bg`, `--panel-gradient` and `--playlist-hover`. The default palette is deliberately
  neutral (black/white/grey), so a theme is what adds colour; `:root` is also the fallback whenever no `data-theme`
  is set, which is what the on-device editor shows while previewing an unsaved theme. `--accent-text` no longer
  exists (folded into `--heading-text`); `--background` is now `--panel-background`. Families:
  - `--surfaces` = `--panel-background` / `--scrollbar-track` / `--switch-track`
  - `--edges` = `--panel-border` / `--scrollbar-thumb`
  - `--fills` = `--button-fill` / `--control-bg` / `--editor-grid` / `--input-fill` / `--meter-track` /
    `--select-fill`
  - `--outlines` = `--button-outline` / `--icons-outline` / `--list-outline` / `--meter-outline` /
    `--spinner-ring` / `--switch-thumb` / `--warning-outline`
  - `--highlights` = `--button-active-fill` / `--highlight-fill` / `--list-active-bg` / `--meter-fill` /
    `--switch-track-on`
  - `--actives` = `--button-active-text` / `--icon-active-glyph` / `--list-active-text` / `--switch-text`
  - `--labels` = `--button-text` / `--heading-text` / `--input-text` / `--link-text` / `--select-text` /
    `--station-name`
  - `--infotexts` (bright) = `--small-text` (the `#copy` footer) / `--meta-text` / `--info-text` /
    `--eq-label-text` / `--list-urls`
  - `--maintexts` (dim) = `--main-text` (the `body` default) / `--caption-text` / `--editor-cell-text` /
    `--link-quiet` / `--section-title-text` / `--switch-off-text`
- `--info-text` is one role on purpose: bitrate, RSSI, volume and battery share the player's info row.
- **`--control-bg` is the lit part of a checkbox or radio**: the tick of a native `input[type=checkbox]` and the
  dot of a native `input[type=radio]` (`accent-color`), and the disc of the update page's custom radio
  (`.checkmark`, whose ring and dot are `--switch-thumb`). The toggle switches are a different widget and never use
  it: their groove is `--switch-track` / `--switch-track-on` and the knob is `--switch-thumb`. The SD manager's
  round icon buttons are an `--editor-grid` ring with an `--editor-cell-text` glyph.
- Outside the families: `--input-border` (text-field outline), `--list-names` (editor name column), `--list-bars`
  and `--playlist-hover` (fixed list colours), `--panel-gradient` (the wash in a settings card) and the logo trio.
  `--warning-outline` is the editor warning ring. The bitrate box inside a search result took `--list-outline`
  instead of a fixed `#707070` dotted ring; `#equalizerbg`'s `rgba(0, 0, 0, 0.1)` veil and the validator's
  `rgb(0, 200, 0)` / `rgb(255, 60, 60)` pass and fail stay literal on purpose, being transparency and a signal
  rather than theme surfaces. **The IR remote is not themed at all**: `#irremote`, `.irbutton` and its blue/red keys
  use fixed hex values (a real remote looks the same in every theme), so it has no palette roles; the rows under it
  are painted entirely from the button roles.
- `data-theme` is the theme's id in `themes.h` (`0` = ehRadio Blue & Red, `1` = ёRadio Gold, `2` = Graphite, ...),
  written onto `<html>` by `/variables.js` before the first paint. A theme with no block - any custom slot, or a
  built-in never mapped - inherits `:root` whole, so the default palette is the fallback by construction. Adding
  colours for another theme is one block here and nothing else.
- A live theme change is applied by the dropdown handler in `options.js` and by the `themeId` key of the GETSCREEN
  reply in `script.js`; both only set `data-theme`, the colours stay CSS's.

### Layout rules worth keeping
- The theme paints the app column only: `#content`, `#searchcontent`/`#curatedcontent`, `#editorwrap` and the SD
  manager's `#pleditor`. `html`, `body` and `#progress` use `--page-bg`, which no generated theme writes, so a
  light or saturated theme never floods the browser window.
- **`#playerwrap` paints nothing, on purpose.** It is the 440 px column inside the card, not a second surface;
  giving it `--panel-background` changed nothing on a dark theme and double-framed the player on a light one.
- **Every page is one 960 px card with a 580 px column inside it.** `#content` - the shell every fragment is
  injected into, see `index_html` in `netserver.h` - is 960 wide with `align-items: center`, and `#content >
  *:not(#pleditorwrap):not(#playerwrap):not(.fb)` caps its direct children at 580: the first two exclusions keep
  the 880 px editor and the 440 px player column out, and the third keeps a root-level flat button (the settings
  Done) on its own `max-width`. `#searchcontent`/`#curatedcontent` carry the same pair because they are standalone
  documents rather than fragments. `script.js` adds `idx` for the player and `#content.idx` was the 960 px rule,
  now deleted at desktop width while `max-width: 98%` under 1100 px remains, so the player keeps its tablet inset.
  **`editor.html` is deliberately not in this scheme:** it is a two-column tool, not an app page, and has no
  `#content`.
- **The zebra under a list is a gradient, not a base64 PNG.** `#playlist` and `#pleditorcontent` used to carry
  fixed images (two 39 px bands and two 32 px bands of `#272727` / `#2d2d2d`) which could not follow the theme.
  Each is now a `repeating-linear-gradient` in `--list-bars` / `--panel-background` with the same periods and
  `background-attachment: local`, so the bands scroll with the rows. The rows' own zebra remains the `nth-child`
  rule.
- **The editor's preview is a grid cell; only the SD manager's arrows are round.** `.pleitem span.pleplay` takes
  the cell's shape from `.pleitem span` - square, full row height, the 1 px `--editor-grid` border - and differs
  only in being 32 px wide with the glyph centred; that is what keeps the row's horizontal rule unbroken across the
  column (it was a 28 px circle, so the rule visibly stopped there). The fill on hover and on the playing row
  carries `!important` because the odd-row zebra paints every span underneath it. `body.sdman #pleditorcontent
  .sdiconbtn` is the round one - 22 px, ring `--editor-grid`, glyph `--editor-cell-text`, no fill,
  `--icons-outline` and `--list-active-bg` on hover - and its cells are borderless, so a circle breaks no rule.
- **`.fb.done` centres with auto margins** (`margin: 20px auto 10px auto`, `max-width: 140px`), not the old
  `calc(50%)` plus `translateX(-50%)` pair, which was tuned to a 540 px parent and slid off centre at 960.
- **`body.sdman #pleditorwrap` carries no vertical padding** (`padding: 0 5px`): the wrapper is pinned `top: 0;
  bottom: 0`, so the base rule's 5 px and 10 px painted two bands of `--page-bg` above and below the panel.
- `.fb` is the flat button: `--button-fill` / `--button-text` at rest, `--button-active-fill` /
  `--button-active-text` on hover (mouse only) and while it carries `.pressed`, which `script.js` adds for two
  seconds after a press so a touch screen gets the same feedback. There is no permanently highlighted variant -
  the old `.fb.hl` is gone (Apply Changes, Save, Calibrate, the update page's Cancel are ordinary `.fb` buttons).
- `#info` is a one-line flex row by construction: `nowrap`, no per-item minimum widths, and `#bitinfo` the only
  item that flexes (centred, ellipsising). `#batteryinfo` no longer has `width: 100%` or an `order`, so the
  battery shares the row.
- Sizes that must track the text use `em`: the RSSI bars are a `1em` square, which rides the 12/14/18/21px info
  font at the four breakpoints without a rule per breakpoint.
- The playlist editor input carries the **same ladder as `#playlist li span.text`** (20px base, 16px at <=375, 25px
  at 600-899, 30px at 900-1200), so a name reads the same in the list and in the editor.
- The blocks in `data/www/themes.css` are generated by `theme_tool.py -i` when a display theme is imported, and then
  by hand in `webui_tool.html`; `theme_tool.py --inflate`/`--deflate` (or `--deflate-lossy`) keep one lean.
- To judge a change against every screen at once, or to build a theme block, open `src/displays/webui_tool.html` -
  see its own section in [`layouts-and-editor.md`](layouts-and-editor.md).
