> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## `src/displays/conf/conf_tool.py`

### Modes and placement
- **One tool, four modes** (it replaced `importlayout.py`, which is gone): `--clean` repairs every `display*conf.h`
  in its own directory; `--import <file> --name "X" [--target file.h]` converts a community yoRadio conf file,
  creating the file when the target does not exist; `--fromjson <layout.json>` writes a layout saved by the
  on-device editor back into an existing conf; `--check` reports intersecting rectangles; `--dry-run` in the
  writing modes. There is deliberately no bare invocation - no mode prints a two-line pointer and exits 2, and
  `-h`/`--help` prints the module docstring, which is the only copy of the help.
- **A layout is placed by its NAME, and an existing name is updated rather than duplicated.** `place_entries()`
  (used by both writing passes) compares each label against the entry names in `_layouts[]` - truncated to 50,
  trimmed, case-insensitive (`name_key()`), because the editor's name field is free text - then regenerates a
  match **where it stands** via `entry_spans()`: same index, `_layoutNames[]` untouched, so a persisted
  `config.store.layoutId` still means the same layout and the entry keeps the conf's own spelling. Only a name
  that is not there is appended, entry and name together at the end. An existing name is **asked about first**
  (`Update "X"? [y/N]`), and `n` writes nothing at all; `--name "<something else>"` is how a copy is made. The
  prompt also names the hand-written comments the replaced entry will lose (excluding the tool's own `// unused`
  and `NEEDS EDITING` markers): the entry is rebuilt from values, so a note like `// clock disappears when VU is on`
  has nowhere to come from. This is the edit round trip the layout editor was built for - export the slot,
  re-import it, answer `y`.
- **Two guards an update makes mandatory.** `check_target_size()` refuses a conf whose `{W}x{H}` (from its name, or
  from `DSP_WIDTH`/`DSP_HEIGHT` when it is named to another scheme) is not the layout's size, so a 128x64 document
  cannot overwrite a 480x320 layout; `--fromjson` also refuses a document with no `metaConf`/`playlistConf`, the two
  load-bearing lines `--clean` will not repair.
- **Target resolution is shared** (`target_conf()`): `--target` first (the `.h` may be left off), then the size,
  then the OLED/TFT token in the **source file's own name** (`_family_hint()` - `..._OLED128x64.json`), then a
  question. That hint exists because 128x128 is the one size with both a `displayOLED128x128conf.h` and a
  `displayTFT128x128conf.h`; with no conf at a size, `--import` asks and creates, while `--fromjson` stops, since a
  document carries no `#define`s, no `BootData` and no `STRINGS` and so cannot create a file. `--import` on a
  `.json` says to use `--fromjson` instead of "is this a valid conf file?".

### The master, the invariants and the rewrite rules
- **The master is `widgetsconfig.h`.** `struct LayoutData` and `struct BootData` supply the field order, each
  field's type (which decides `{ }` versus `false`), the section headers, and the per-field comments. The tool
  keeps no list of its own, so a field added to the struct reaches every conf on the next run. The hand-maintained
  `LAYOUT_FIELDS` in the old importer was already stale - no `underLineConf`, `overLineConf` or `rotateVU` - and
  that is exactly how the files drifted.
- **The conf-file invariant, now enforced:** `_layoutNames[]` and `_layouts[]` are the same length and order (the
  index is the layout's position in both and is persisted in `config.store.layoutId`); every layout entry writes
  every `LayoutData` field and `_bootConfig` every `BootData` field, booleans as `false` and structs as `{ }`;
  fields are in declaration order, which the compiler requires of a designated initialiser; and the section
  headers (`SCROLLS`, `SLIDER BARS`, `LINES + RECTANGLES`, `WIDGETS`, `CODEC BADGE`, `VU BANDS`, `MOVES`,
  `TRANSFORMS`) come from the master. The five booleans are per layout and always written, so only their value
  carries meaning.
- **Comments survive the rewrite.** Trailing comments are kept verbatim (`// unused`, `// <--------- NEEDS
  EDITING!`, `// clock disappears when VU is on`); a commented-out alternative stays on the side of its field - the
  `// .bufferbarConf = {...}` under `{ }, // unused` and the `//.clockConf` above the live line are both in the
  shipped files; a note above a field travels with the field below it unless a blank line ends the group, in which
  case it belongs to the field above; a comment naming a field travels with that field; `// ??? (Unused by
  ehRadio) ...` travels with the field it followed.
- **A missing `metaConf` or `playlistConf` is never repaired.** Dialogs write into the meta line and the playlist
  page is built on `playlistConf`, so the tool warns loudly, leaves that entry byte-identical and lists the file as
  NEEDS HAND EDITING. No layout is ever removed: that would shift every index after it and the index is persisted.
- **Writes are two-stage.** Both modes write `<file>.new.h` (the `.h` extension so it reads in the editor), print a
  per-file report and a summary, and install only on `Update <file>? [y/N]`; declining offers to delete the temps;
  `--dry-run` writes the same temps but never installs. `--clean` is idempotent - a second run reports every file
  unchanged, which is also how to confirm that an updated entry is a conforming one.
- Import mode keeps the old format's behaviour: `BOOMBOX_STYLE` yields two entries, the BoomBox one with
  `vuConf`'s `align` set to `WA_CENTER` by `force_vu_boombox()`; `HIDE_*` zeroes a config and keeps the original
  commented beneath it; `HIDE_IP_ONLY_MAIN_SCREEN` and `RSSI_DIGIT` become `true` switches; the
  `BITRATE_FULL`/`TITLE_FIX` block is stripped and substituted; an obsolete `fadespeed` sixth value is dropped from
  `bandsConf` (a sixth plain integer only, so an expression is never lost); OLED targets get
  `metaBGConf`/`metaBGConfInv` swapped; and anything the source did not provide is written as `{ }` with `//
  <--------- NEEDS EDITING!`.
- Docs: [`conf_tool.md`](../../src/displays/conf/conf_tool.md) covers all four modes, including *A name that already
  exists is updated, not duplicated*; [`layout_key.md`](../../src/displays/conf/layout_key.md) documents every field
  and states the write-every-field, keep-the-headers and index-is-persisted rules.

## `src/displays/conf/conf_index.h`

- **The conf file's own table, described for the layout JSON parser and the editor page.** `dspcore.h` includes it
  at its TAIL, after the driver chain, because the `CONF_*` names at the bottom are the selected conf file's macros
  and the panel's own pace (`DSP_WIDTH`, `DSP_HEIGHT`, `TFT_BORDER`, `MAX_WIDTH`, `SCROLLPX`, `BOOTLOGOTOP`) - the
  editor's "Display type" line explains the pace with `SCROLLPX` instead of telling an author to type a scroll
  delay, because a layout no longer has one.
- **`CONF_HAS_CONF_MACROS` is guarded on `DSP_TFT` / `DSP_OLED`, not on `DUMMYDISPLAY`.** Those two are what prove a
  conf file was included; in a build with no display there is no `TFT_BORDER` or `MAX_WIDTH` to read, so every
  constant falls back to 0.
- **Seven shapes, one per struct** - `CT_WIDGET`, `CT_SCROLL`, `CT_FILL`, `CT_BITRATE`, `CT_BANDS`, `CT_MOVE`,
  `CT_BOOL` - each with its own cell list in `_confCells[]` / `_confCellCounts[]`, indexed by `confType_e`. It is
  seven rather than two because `bandsConf`, `moveConf` and `fullbitrateConf` share no cell with a widget or a
  scroll. `CT_BOOL` is one number under the field's own key and has no cells; a cell's `kind` is a number box, the
  align dropdown, or a checkbox.
- **`_confFields[]` is every member of `LayoutData`, in declaration order, each carrying `offsetof`.** The offset
  comes from the struct, so a field and its reader cannot drift, and the order is the order of both the designated
  initialisers in the conf files and the cards on the editor page.
- **`LAYOUT_FIELD_COUNT` in `widgetsconfig.h` is asserted against the table** (`CONF_FIELD_COUNT`), so adding a
  `LayoutData` field fails the build here rather than orphaning a key in every layout file already on disk. It is
  **30**: round 4 removed `boomboxVU` and `rotateVU` (the VU's orientation is `vuConf.align` now). Flags:
  `CONF_REQUIRED` (`metaConf`, `playlistConf`), `CONF_FONT_INDEX` (`numConf`, `clockConf` - fontsize is a clock size
  index there, so 0 is meaningful), `CONF_OUTLINE_FRAME` (the two sliders), `CONF_ALIGN_ORIENT` (`vuConf` - its
  align cell renders as the Orientation dropdown Default / Boombox / Rotate 90 rather than Left / Centre / Right),
  and `CONF_CELL_BIT` (the per-cell unused marker, so a fill stops offering a font size and an align).
- **No notation is ever stored.** The constants exist so the page can state the panel's own numbers and validate a
  value against the panel. The per-cell macro tooltip was removed (the values are now one line under `Display
  type`) and `conf_tool.py`'s revival of a number into a macro name is gone, which is why a `bandsConf` cell meaning
  "how many bands" can no longer come back as `TFT_FRAMEWDT`.

## `src/displays/layoutregistry.h` / `layoutregistry.cpp`

- **`widgetsEditorEnabled` is the editor's own switch, and it is runtime-only.** It is a file-scope `bool` in
  `display.cpp`, **defined ABOVE the `#ifndef DUMMYDISPLAY` block** - not inside it, because `netserver.cpp`'s
  `GETBATTERY` reads it and that route exists in every build, display or not - `extern` in `widgetsconfig.h`
  because `widget_vu.cpp` reads it too, and a reboot clears it, so a session cannot leave the device showing a
  battery it does not have. It lifts the three hardware gates that would otherwise hide a widget the user is
  trying to position: battery (`battery.isInitialized()` and the 50% fake), weather (`_weatherHidden()` returns
  false), and the VU (`vuLive()`/`vuDraws()` treat the meter as on AND `VuWidget::_style()` returns
  `VU_STYLE_BARS`, because a layout is laid out against the bar). `POST /editorwidgets` sets it and queues
  `APPLYSTATE`, since a gate the display task cannot see has to be re-inited to move.
- **The layout registry: one flat list of ids serving the compiled `_layouts[]` table and ten user slots** reserved
  for `/data/layout1..10.json`. Same shape as the theme registry, and the same reason - `config.store.layoutId` is
  persisted, so the id set has to be stable and "is anything at this id" must be a separate question from "how many
  ids are there". Readers ask for a COPY or a name, never for the table.
- **`layoutCount()` is the compiled table plus `LAYOUT_SLOT_COUNT` (10), always.** `layoutFilled(id)` is the only
  test a caller needs before using an id; `layoutName(id)` returns `""` past the end; `layoutCopy(id, dst)`
  returns false and writes nothing for an empty slot, so a caller can keep what it had rather than apply a zeroed
  layout. A slot is filled when its name is non-empty - the loader supplies a default name for a file carrying
  none, so that one test cannot disagree with "a file was read successfully".
- **The compiled table's length is a file-local constant rather than a macro**, because `_layouts[]` and
  `_layoutNames[]` exist only where the conf file was included: this header has to stay includable without them. A
  build with no display has neither, and the whole implementation sits behind `#ifndef DUMMYDISPLAY`, where
  `display.h`'s own stub class answers instead and never reaches this file.
- **`layoutCount` is no longer a global variable** (`widgetsconfig.h` no longer declares one, `display.cpp` no
  longer defines one). `Display::getLayoutListJson()` caches on `layoutGeneration()` the way the theme list caches
  on `themeGeneration()`, and the list is **sparse** - filled ids only, keyed by the real id - which is what lets
  `options.js` show a saved layout with no JavaScript change. The loop it replaced indexed `_layoutNames[i]` for
  `i < layoutCount`, which would have read past that array once the count grew past the table's length.
- **Storage cost, measured:** ten `LayoutData` is 3920 bytes, because `sizeof(LayoutData)` is **392** - `enum
  WidgetAlign` has no fixed underlying type, so it is 4 bytes rather than 1. With ten 33-byte name buffers the
  slots cost about **4.25 KB of RAM**, and the second copy of the selected conf table this translation unit
  includes costs about **1.6-2.0 KB of ROM**. Giving the enum `: uint8_t` would return roughly 800 B of the RAM.
- **One document shape, one parser, one writer, and the theme files' own rule: known keys, missing keys zeroed.**
  `layoutParseDoc()` reads `{ "name", "screen", "layout": { "<field>": { "<cell>": n } } }` and `layoutDocFor()`
  writes it back by hand, so the keys come out exactly as `conf_index.h` spells them. The parser is liberal where
  the theme one is: the records may sit at the top level instead of under `"layout"`, and a cell is written by
  INDEX into the type's cell list, so the shape of a record lives in exactly one place and the clamps are the
  storage's own widths (a `uint8_t` cell cannot hold 300, and `MoveConfig::width` is signed).
- **`screen` is checked, and a mismatch makes the slot read as EMPTY.** A document naming a different panel size is
  a set of pixel positions for another screen, so it is refused at load and again at Save and Apply; a document
  carrying no `screen` at all is accepted, because that is what a hand-written file looks like.
- **The two-phase resolve is the theme one, and `layoutValidId()` is why it must be.** `Config::loadLayout()` runs
  from `_initHW()` before LittleFS is mounted, so a custom id cannot be judged there; `Startup` reads the slots
  after the pruning, re-resolves, and persists the correction when it changed.
- **`layoutRequiredOk()` answers the one question a layout can fail** - whether a `CONF_REQUIRED` field is empty,
  which today means `metaConf` or `playlistConf`. `layoutStaging()` is the one scratch layout a preview is parsed
  into; `layoutSaveSlot()` writes the whole document and installs it in RAM at once, so a save reaches the display
  task without a reboot, and a short write REMOVES the file rather than leaving a half layout behind;
  `layoutDocForAllSlots()` is Backup All - the filled slots in order, or one slot's own document when exactly one
  is filled.
- **`Display::_applyState()` takes an `applyMode_e` instead of a bool**, because the two previews stage different
  halves: `APPLY_STAGED_THEME` takes the staged colours and keeps the stored layout, `APPLY_STAGED_LAYOUT` takes
  the staged layout and keeps the live theme. A single "in place" flag cannot say which half is staged, and reading
  the stored one on a preview path is the bug the first theme preview shipped.

## `src/displays/webui_tool.html`

- Dev-only **theme builder and sampler**: one page showing every kind of coloured element from the player, playlist
  editor, settings (Controls), search, curated lists, IR recorder and the equaliser popup, plus the
  loader/progress states, with the whole palette beside it. Fake data; the only script is the builder, and it
  never touches `style.css`. It exists because a palette edit in DevTools dies on page navigation (the next page
  reloads the stylesheet) and because a theme block is the real deliverable.
- **Three columns on a wide screen:** a sticky help column (`.helpcol`, 420-560 px, with its own scrollbar)
  carrying the text and the variable table, and `.samples` split into two page columns (`.sample`), the playlist
  editor spanning both because `#pleditor` needs 880 px. Under 1580 px the samples fold to one column; under
  980 px the help moves to the top and stops being sticky. Each sample is its own `.pagewrap` app column, so the
  page-bg shows between them; `.narrow` keeps settings/search/curated at 580 px and the editor centres at 960.
- **The help note is folded away by default**: `#whyq` toggles `#whybody`, which wraps everything from the first
  paragraph to the table. Hovering underlines it and brightens it, and a caret (`\25B8` / `\25BE` from CSS content)
  reports the state.
- **A sample is a `div`, never a `section`, and its frame is hardcoded.** `style.css` has a bare `section {}` rule -
  the settings card, with a `--panel-border` ring, card padding and a gradient - and `section` exists nowhere but
  options.html's cards and editor.html's `#themebox`/`#laybox`. While the frames were `<section class="sample">`
  they inherited that wash. The Settings sample keeps its real `section#group_controls`. The frame is a fixed
  `#323232` ring on a `#000` cell, so no palette variable paints a frame - the instrument never borrows the
  subject's colours.
- The real pages are exactly one screen tall and scroll their own boxes, so the harness relaxes a few heights -
  `#playerwrap`, `#equalizerwrap`, `#playlist`, `#pleditor`, `#pleditorcontent`, `#settingswrap`, `#searchcontent`,
  `#curatedcontent` go `height: auto`, the two lists are capped at 340 px, and `#pleditorwrap` becomes `position:
  static`. Those rules are layout only and define no colour.
- Links the real stylesheet (`../../data/www/style.css`) and carries **no `data-theme`**, so the page's base is
  the real `:root` and theme 0 is just another slot. The loader sets that attribute for one synchronous read and
  restores it.
- **The dropdown is the block a save writes; Load only fills the table from it.** `CURRENT` is where the colours
  on screen came from (set by Load, cleared by Reset), while the *slot* is `parseInt(themePick.value)` - whatever
  the dropdown names, whether or not Load was pressed. `blockText()` takes the slot's id and `--theme-name`,
  `allValues()` skips the slot when it reads the other blocks, and `buildFile()` injects `modelDeltas()` into the
  slot, so retargeting moves the box's header and the save's destination together and never touches the colours.
  The loadnote says where a save would land whenever the slot is not `CURRENT`.
- **The tool's own chrome is hard-coded on purpose** (`--tool-*`, a fixed dark palette declared in the harness
  `<style>`): the help column, table, output block and sample captions are the instrument, not the subject. They
  used to borrow the theme, and theme 6 (black text on a light page) made the editor unreadable mid-edit.
  Everything inside `.pagewrap` and the circle fills still come from `style.css`. The IR remote graphic is fixed by
  the stylesheet itself; the recorder rows beside it are palette-driven in both states. The **equaliser popup** is
  `#samplereq`, a framed panel in the free grid cell to the right of the Player with inline slider gradients - an
  id rule beats any class, so a `.sampler-eq` override never applied to `#equalizer`. It is the only place
  `--eq-label-text` is painted and also shows `--meter-fill` / `--meter-track` and the `.fb` OK.
- The sample markup reuses the production ids and classes (`#playerwrap`, `#playlist`, `#pleditor`,
  `#settingscontent`, `#searchcontent`, `#curatedcontent`, `#irremote`, the `.gb`/`.fb`/`.pleitem` families). Both
  dropdowns carry real data: the thirteen names from `_themeNames[]` and real `timezones.json` pairs. The IR sample
  shows the recorder forced open with two rows, one selected and one at rest.
- **The table in the help column is also the editor.** It lists all 62 declarations grouped the way `:root` is: the
  nine standalone colours first, then the nine families, each opened by a bold head row (`tr.fam[data-head]`) with
  its members beneath (`tr[data-role]`), one combined line each saying where it shows and what it does.
- **The circles are the controls.** Every row carries a `button.circle` (a head's has a double ring), coloured
  from the live palette, and it opens one shared `<input type="color">` parked at the circle clicked. The choice is
  written as an **inline custom property on `<html>`** - the strongest origin, one element below `:root` - so the
  preview repaints while every rule, hover and layout still comes from `style.css`; **Reset all** just removes those
  properties. Reading the starting colours is `getComputedStyle`, with a `var()` walk for a browser that hands back
  the token stream instead of the substituted value.
- **A head moves its followers, and the collapse rule is the other half.** Setting a head (`state.heads`) changes
  only the members still following it - a split keeps its own colour; a pick while nothing follows the head sets a
  colour no member uses until `Optimize` regroups the family. Setting a member (`state.members`) splits only that
  member and marks the row `splitrow` with an arrow that rejoins it. When fewer than two members still follow a
  head, its colour is handed to the last followers and the head is forgotten - which is why the copied block drops
  the head line at exactly the same point `theme_tool.py --deflate` would.
- **Two arrows per row, and the ROW decides what each resets.** `button.rejoin` goes back to `:root`, revealed by
  `paint()` adding `setrow` to the row. `tr[data-head]` clears the head **and** every split in its family;
  `tr[data-role]` clears that one role. The key is read from the row's own `data-head` / `data-role` - **never from
  a second attribute on the button**, because a rename then has one place to go wrong instead of two. The
  standalone roles have no group colour to reset, so each keeps only its own arrows beside its own circle.
  `setrow` follows any override - standalone included - while `splitrow` needs a family to be split from. Family
  head rows are boxed (`tr.fam td` draws top and bottom, the first and last cell close the ends).
- **`button.reload` is the second undo: back to what the loaded theme gave the row.** `LOADED` is a `{heads,
  members}` snapshot taken at the end of `loadTheme()`, refreshed after a save, and cleared by `Reset all` - so it
  always means "the last file in or out", and the arrow disappears when nothing has been loaded. `paint()` adds
  `loadrow` when `valueIn(state, name) !== valueIn(LOADED, name)`, and `valueIn()` resolves member, own head,
  family head, then `:root`, so a split, a head line and plain inheritance compare exactly as `valueOf()` paints
  them. On a head row `reloadFamily()` restores the head line the theme carried, or the individual splits it had.
  **Where the block never named a role the two arrows coincide** - the loaded value IS the `:root` one. Both sit
  after the circle and are `display: none` until their row class appears.
- **A jump is marked by a rainbow, not by an accent colour.** `jump()` rings the element it lands on with
  `.jump-hit`, whose `jump-rainbow` keyframes step the hue 60 degrees at a time for three 0.8 s cycles; the class
  lives 2.5 s. The ring is deliberately a colour no palette can contain, because `--tool-accent` sat close enough
  to a theme's own colour to be mistaken for it. A repeat jump restarts the animation (class off, forced reflow,
  class on) and clears the element's own `jumphitTimer`. `prefers-reduced-motion` drops the animation and keeps a
  still magenta ring. An outline takes no space.
- **Copy / paste uses a clipboard of the page's own, and the pair belongs to one row.** Hovering a `td.sw` makes
  that row `hot` - a 3 s timer refreshed by movement *inside the cell* - which reveals `button.clipbtn`;
  `button.pastebtn` waits for `#roles.hasclip` and Esc empties the clipboard. Both carry no name:
  `tr.dataset.role || tr.dataset.head` decides, as with the reset arrow. Their two slots are reserved with
  `visibility: hidden`, never `display`, because a pair that appeared on hover would shove the circle sideways. A
  copy reads `valueOf()` (what the circle shows, so a follower copies its family colour) and a paste goes through
  the same `setValue()` the picker's `input` handler calls, so the head lock and the last-follower collapse are
  written once. The clipboard colour is published as `--clip` on the table, and while `hasclip` holds it is the
  **paste** arrow's glyph colour, with a faint white glow; **the copy chip keeps the tool's dim grey**.
- **`Stash all` / `Load from stash` is a temporary save of the model, not of the file.** `STASH` is one `{heads,
  members}` snapshot taken with the same `snapshot()` the picker rollback uses, and a load assigns it back whole
  and calls `apply()`, so colours changed after the stash are undone rather than merged. Nothing clears it - not
  `Reset all`, a theme `Load` nor a `Save` - and `LOADED` is left alone, a stash being neither a file in nor a file
  out. `#loadStashBtn` starts `disabled`, the note counts `Object.keys(modelDeltas()).length` colours, and it lives
  in page memory only.
- **`Optimize` re-spells a family; it never recolours one.** A block is a head line plus one line per member that
  differs from it, so the cheapest spelling of a family is its most-used colour in the head. `planFamily(f, valOf,
  st)` prices "no head" and every distinct colour as a candidate through `familyDeltas()` - the function that
  writes the block, so the head-with-one-follower rule is priced as the line it really is - widest group first,
  strict improvement only. `optimiseFamilies()` adopts the winner in each family that gets shorter. `refreshOptimise()`
  runs at the end of `apply()`, keeping the button disabled unless a family would shed a line, and `loadTheme()`
  reuses the same pass.
- **Every block in a save is spelled by that pass, and that is what keeps a re-save stable.** `valueDeltas()` -
  the path that writes the themes not being edited, from values alone - used to carry its own copy of the fold rule
  and refused a head on a tie, so a family split 3-3 was written as six member lines (theme 9's `maintexts` lost
  its `#ffffff` head that way). It now builds a fully split state and asks `planFamily()`, deciding a tie by the
  widest group instead of dodging it. `collapse_families()` follows the same rule, so `--deflate`, `-i`,
  `--theme` and a save here all write the same shortest block.
- **Cancel is a real cancel, and accept wins the race.** A native colour dialog fires `input` on every drag (the
  live preview) but `change` only when accepted, so the circle click snapshots `{heads, members}`, `input` marks
  the session dirty (an `input` whose colour equals the current one is ignored), and `change` accepts it. The
  close is seen on `blur`, on `window.focus` and on an outside `pointerdown`, but those can arrive **before**
  `change`, so the rollback is deferred one 200 ms tick and abandons itself if `session` has been replaced; a
  session that is still clean is never rolled back at all. Every path ends in `apply()`.
- **A line must say something.** `blockText()` drops any line whose colour equals the one that role would inherit
  *without* that line - `defaults[head]` for a head, the printed head (or `defaults[member]` when no head line is
  printed) for a member - so a value left behind by a cancelled picker never reaches the pasted block. The
  single-follower case still emits the follower explicitly when it differs from its own default.
- **Clicking a name jumps** to the first element that uses that colour: a `LOOK` map of role -> selector, a head
  falling through to one of its members, and `#samples .sample` as the last resort. Each sample has an id for deep
  links: `#sample-player`, `#sample-eq`, `#sample-editor`, `#sample-settings`, `#sample-search`, `#sample-curated`,
  `#sample-ir`, `#sample-states`.
- **The loader takes a numeric id, not a list.** No theme names live in the page: it cannot read a linked
  stylesheet's rules on a `file://` page and `themes.h` is not reachable. Typing an id and pressing Load sets
  `data-theme` for one synchronous read of all 65 names, restores the attribute, splits every role that differs
  from `:root`, and runs the same `optimiseFamilies()` the button runs. The note reports how many colours differed,
  or that the id came back as the `:root` palette. **Reset all to :root** clears the state. **Copy to Clipboard**
  emits `:root[data-theme="X"] { /* Name here - and replace the X! */ ... }`, with `execCommand` as the fallback.
- The logo is a **snapshot of `data/www/logo.svg` inlined** into `#logo`, not an `<img>`: the SVG paints itself
  with `var(--logo)`, `var(--logo-shadow)` and `var(--logo-text)`, and only an inline SVG inherits the page's
  custom properties (an `<img>` is a document of its own, which is why the device inlines it in `loadLogoThen()`
  too). If the artwork changes, paste the new file over the logo block again.
- Never served: it lives outside `data/www` and is not in `Config::wwwFiles[]`, so it cannot reach the firmware
  image.
