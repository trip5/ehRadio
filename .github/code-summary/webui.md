> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## WebUI (`data/www`)

### Playlist Editor and Playlist Validator (one page, one DOM)
- **`player.html` carries the Playlist Editor and, in the same DOM, the Playlist Validator.** A `validator` class on
  `#pleditorwrap` hides the play/Ovol columns and the Replace/Merge/Export/Share buttons and reveals a Status
  column and Check All Streams, all through CSS so `submitPlaylist()`'s input indexing and `plRemove()`'s
  `span[1]` lookup are untouched. The hide rule must outrank `.pleitem span { display:flex }` or the Status cell
  shows in the editor (it is now `#pleditorwrap .plestatus`, centred both ways). The mode is toggled from the
  settings gear while the editor is open, and each icon shows the mode you are **in**; closed, it is the settings
  gear again. Closing - X or Save - resets the mode (`resetValidatorMode()`: classes, title, marks, running state)
  and updates the gear only **after** the wrap is hidden, or the next open came up already in Validator with a
  toggle that was "unaware". `script.js` marks each row from the `PLVALIDATE` events; a failure also ticks the
  row's checkbox and appends a localized `(URL broken?)` to its Name once, so a saved list records the fault.
  - While a sweep runs the Check All Streams button becomes **Cancel** (`plvalidate=0`) and is the only control
    left active - every other validator control is locked by the `validating` rule. In the Validator, Add is
    hidden (`pl-editor-only`); Save and Undo return to **editor mode** instead of closing the overlay (editor mode
    still closes as before), while the X still leaves to the playlist; and during a sweep the settings gear - the
    left-hand mode switch, outside `#pleditorwrap` - is locked through `body.plvalidating`, as is
    `#toggleplaylist` in the toolbar, leaving Cancel as the only active control.
  - In the Validator the rows are not reorderable (the `.grabbable` handle is `pointer-events:none` and
    `startDrag()` refuses) and the header's select-all checkbox is hidden, leaving only the per-row boxes. The
    editor list carries `background-attachment: local` so its striped background scrolls with the rows.
  - The five locale keys (`ttl_playlist_validator`, `btn_pl_validate`, `btn_pl_cancel`, `lbl_status`,
    `msg_url_broken`) live in the **sources** with English fallbacks; the locale files and tools are the
    maintainer's (Rule #8), so they stay untranslated until those tools are run.
  - The editor's Name/URL columns are a **13:7 flex ratio** at the base rule (URL ~35%) rather than a fixed 300px
    Name with URL taking the remainder, and the header Status cell uses the row cell's `flex: 0 0 46px`
    treatment so it cannot shrink away. `clearValidationStatus()` is deliberately scoped to
    `#pleditorcontent .plestatus`: the header cell carries `.plestatus` too, and a document-wide selector emptied
    its "Status" label.
- **Share is described by the URL it sends, so that is what `sharePlaylist()` measures.** The playlist travels
  percent-encoded in the GitHub issue `body`, and GitHub refuses a request line past 8192 characters - that is
  `MAX_SHARE_URL_LENGTH` in `script.js`, a page constant and not a build option, because the limit is GitHub's and
  identical on every build. The guard tests the finished `url.length`; a raw-body test cannot fire before GitHub
  has already refused. Over the cap the issue opens with `SHARE_BODY_FALLBACK_HEADER` asking for the downloaded
  CSV as an attachment, and `downloadCSV(csvData)` runs **after** that open so the download cannot consume the
  click. Both paths share `shareIssueUrl()` and `openShareUrl()`, the latter clicking an anchor because a blocked
  `window.open` would leave Share doing nothing. The inline body uses `\n` where the downloaded file keeps
  `\r\n`: 3 characters of URL per station.

### `editor.html` — two sections, each hiding itself
- `conf.js` carries `editorThemes` (false on an OLED, where there is no palette to edit) and `editorLayouts`
  (false in a build with no display, where there is no registry behind the routes). The page added no locale keys.
- Reached by typing the URL or from the options page's Danger Zone button (`data-command="editor"`, which opens
  `/editor.html` in a new tab rather than replacing the settings page). Its label is split by capability the way
  the switch is: "Theme Editor & Layout Editor" where the build reports `group_tft` (the theme routes' own guard),
  "Layout Editor" alone where it does not. The button sits in a `hidden dangerzone` row only the three unlock
  switches reveal - `checkDangerZone()` walks that class, not an id - and the button itself carries
  `hidden group_display`, so the `act` handler unhides it only on a build with a display. The two gates live on
  two elements and neither can undo the other; a build with no display compiles none of the editor's routes and
  the page would hide both of its own halves there. It deliberately does not follow the WebUI's `group_*`
  conventions; it loads `style.css` and `variables.js` like any other page, but its colour fields show the theme's
  own values, never the palette's.
- **Theme half**: two rows, "Load theme" (the source) and "Custom Theme" (the target, with Save, Delete, Export,
  Export All and Import beside it). "Load theme" lists every id (empty slots included) and both *replaces* the
  grid and shows it on the panel when changed; "Custom Theme" only chooses the slot and never touches the grid,
  which is what makes copy-tweak-save-to-another-slot work. The two lists decorate slots their own way - source
  `"[ Custom Theme 1 ] Name"` and `"[ Custom Theme 2 ]"` when empty, target `"[ 1 ] Name"` and `"[ 2 ] (empty)"`.
  - There is deliberately **one button that commits**: `Save` writes the slot and makes it the theme in use.
    Everything else is feedback - every edit is sent on a debounce as a preview, which has no button of its own.
  - Which loads preview is gated by the `quiet` flag, which marks the two fills that must NOT touch the panel: the
    one on page open, and the one after a delete (where the device has applied the fallback itself). The page
    **opens on the theme the device is using** (`GET /themeactive.json`), filled quietly.
  - `Delete` needs a second click. `Export` downloads the selected slot through `GET /xtheme.json?slot=N` - from
    the device, so the file is byte for byte what a save would write and can be posted back through Save.
    `Backup All` downloads every filled slot through `GET /xthemeall.json`; the device decides the shape: one
    theme comes down as that theme's own document, several as the array. Both suggest a file name through
    `Content-Disposition` (`ehRadioTheme-<name>.json`, filtered and with an RFC 5987 form when the name carries
    accents; `ehRadioThemes-Backup.json` for the set). **The RFC 5987 `filename*` value is written unquoted and
    must stay that way**: a closing `"` after `.json` is part of the value there and saves as `.json_`.
  - `Import` is local - it never leaves the browser until written - and splits by shape. A **single theme** is
    written into the selected slot and becomes the theme in use, exactly like Save. An **array is a restore**,
    written into the **free** slots in ascending order, never over an occupied one, each with `use=0`; the slots
    are packed and the confirmation names the slots used. **Capacity is checked before the first write** (more
    themes than free slots aborts, writes nothing, says so in red), which is also why the arming step is gone.
    The free-slot list is asked for fresh from `themeall.json` rather than trusted from page state.
- **Layout half**: one card per `LayoutData` field. The field table comes from `GET /layout-elements.json` - each
  field's type, its cells in the conf file's order, its group heading and flags - so the page draws a scroll as
  ten boxes, a slider as seven, a switch as one, and keeps no list of its own. Cells hold NUMBERS and nothing
  symbolic is stored: the constants from `conf.js` are used only to LABEL a value that equals one (the cell's
  `title` reads `304 = MAX_WIDTH`) and to mark a `left`/`top` that falls off the panel.
  - **The numbers typed are clamped to the panel** (`cellMax()` / `clampEdited()`): `left` to `width-1`, `top` to
    `height-1`, a `width` to what is left after `left`, a `height` to what is left after `top`, and the codec
    badge's `dimension` to the smaller of those two rooms. The same limit is published as the input's own `max`.
    **The clamp runs only on the cell the user edits** - `fillLayout()` calls `paintLimits()` alone and
    `resetCard()`/`clearCard()` call `onLayoutEdit()` with no event - so a value that came in from a document is
    left exactly as it is and the red outline still marks it, which keeps two shipped confs intact:
    `displayTFT220x176` scrolls its meta/playlist/weather lines in a `DSP_WIDTH+10` window and
    `displayTFT240x240round`'s volbar bleeds one pixel below the bottom. A cell whose remaining room is not
    positive answers no limit at all rather than 0.
  - "Load layout" lists every id and previews what it loads, with a **Reload** button beside it (and beside "Load
    theme") that re-reads the source already selected - the same call the dropdown's `change` handler makes - and
    deliberately discards unsaved edits; "Custom Layout" only chooses where Save writes. `Save` blocks on one
    thing only - an empty `metaConf` or `playlistConf`, which the device refuses too, the one way this feature
    could break the device's own screens - and the clock and number cards get a `fontsize` capped at 4 with its
    own hint, since 0 there means the system font rather than "off". Export, Backup All and Import follow the
    theme half's rules with the layout's names, and a restore packs into the FREE slots only.
  - **Presence is stated, not inferred.** Every card except a bool and the two `CONF_REQUIRED` lines carries a
    checkbox whose off position writes that field as zeros into the document, so Save, Export, the preview and
    `conf_tool.py` all agree with no per-type guessing. The numbers stay on the page while it is off and the card
    is struck through. Cells the table marks unused (`CONF_CELL_BIT`: a fill's `fontsize` and `align`, the VU's
    `fontsize`) are labelled "unused", greyed and disabled. Reset reads the loaded document and moves the checkbox
    with the cells; Clear zeroes them and unticks, which is "off" rather than merely "empty".
  - **Reset copies the document the Load dropdown last produced** (`LOADED` / `LLOADED`, cached at fill time), not
    what the device is using now - that is what makes it "undo my edits"; a key the document leaves out resolves
    to zero/black, the device's own rule. **Clear writes zeros**, which for a layout field is an empty widget.
    Every theme element row and every layout card carries the same pair of buttons - Reset (`\u238C`) and Clear
    (`\u1F5D1`, with a margin so it cannot be hit by accident). The theme grid's Clear button was removed: an
    element's "nothing" is black, which Reset already puts back.
- **The two "Temporary" switches reach ten settings through one helper.** `editorOpt(stored)` in `widgetsconfig.h`
  is the whole of it: force-on wins, else force-off, else what the user stored - that if/else IS the priority.
  Neither flag writes `config.store`, and a reboot clears both. Readers: the VU (`vuLive()`/`vuDraws()`, its style
  pinned to Bars for force-on), its peaks (`VuWidget::_vupeak()`), the weather (`weatherLive()`, `weatherWanted()`,
  `weatherDetail()`, `_weatherHidden()`), the battery (present and faked at 50% for force-on, absent for
  force-off, on the panel and in the WebUI battery row), Invert Title, Clock Glow, Volume Page, the Audio Buffer
  bar, Paged Playlist and All Caps. `POST /editorwidgets` takes `mode=on|off|none` and `GET /layoutactive.json`
  answers `widgetsOn` / `widgetsOff`. The page holds no state of its own: every press goes to the route, so two
  open pages cannot disagree. The pair sits under the Custom Layout row, two to a row and mutually exclusive:
  *Temporarily turn on ...* and *Temporarily turn off ...*.
  - **`/editorwidgets` only flips the flags and rebuilds the weather string**, so on its own the following
    re-apply settles on the STORED layout and every unsaved edit snaps back: `pushWidgetMode()` clears `layLastSent`
    and calls `layoutPreview()` once the switch has been accepted, so the page's document follows it.
  - **`weatherLive()` is the weather's one VISIBILITY gate**, the same shape as `vuLive()`; the content is gated
    separately. `weatherWanted()` (`config.store.showweather || widgetsEditorEnabled`) opens the two FETCH gates
    in `network.cpp`, and `weatherDetail(stored)` (`stored || widgetsEditorEnabled`) pretends all four detail flags
    for `buildWeatherString()`, so the line shown is the longest one any layout could show. `LAYOUT_SAMPLE_WEATHER`
    is deleted. The `/editorwidgets` route sets `network.forceWeather = true` and calls `buildWeatherString()` on
    the way ON and again on the way OFF. Accepted consequence: a device with no API key sits on
    `l10n(L10N_LBL_W_LOADING)`.
  - **`Temporary On` pads the three text lines, so the widgets' widths are visible on the panel.**
    `Display::editorFiller()` in `display.cpp` appends about one panel width of `" ~]"` (`DSP_WIDTH / 18 + 12`
    units, at the system font's 6 px cell) to the station name and to each title half while
    `widgetsEditorForceOn` is set AND the stream is playing. It is applied where the text is handed to the
    widgets (`_station()`, `_titleTexts()`), so the conf and the page stay untouched, and it over-fills
    deliberately - a scroll widget truncates to `WIDGET_BUFF_SIZE` regardless.
- **Page traps in `editor.html`**:
  - `PREVIEW_DELAY` is 3000 ms, shared by both halves, raised from 1000 because the rush of previews could
    overwhelm the device and crash it. (The theme half's own debounce is 1000 ms.)
  - **Each field carries its own row index**: `buildGrid()` captures the row in the listener, so `onEdit(idx)` and
    `onSwatch(sw, idx)` paint the row that fired rather than looking one up - `document.activeElement` failed
    because a click on the spinner arrows fires `input` **without focusing the field**.
  - **An initialiser is not a refresher**: after a save or delete it refreshes only the dropdown *labels*, in
    place, by rewriting the text of existing options, because the id set never changes.
  - **A preview must re-apply the MOVEs**: `_applyState()`'s staged branch re-applied the locks but not the moves,
    so editing the weather while playing with the meter on drew the line at its conf position; it now calls
    `_layoutChange(player.isRunning())` at the top, as `_switchMode()` ends.
  - **`paintHint()` takes three arguments** (`field, cell, input`) - one call site passed two and threw a
    `TypeError` on every keystroke, which killed the debounce and the live preview.
  - **The element column reads as English, and the header switches it back to the .h names.** Each row's first
    cell shows the label from `/theme-elements.json` with the key in its `title`; clicking the `Element` header
    rewrites every cell in place. The header is plain text with a dotted hover underline, deliberately **not** a
    button. The view is not persisted; the document and the wire stay keyed by key throughout.
  - **The theme name has its own row above the table, and the R/G/B fields step in 565 levels**: red and blue step
    8 up to 248, green steps 4 up to 252, and the number shown is the level times its step (`r5 << 3`). 248 and
    255 are the same red, so the maximum reads 248 and 249-255 are not offered; a value typed between steps snaps
    on blur; the `565` column plus the swatch stay authoritative. Presentation only - the wire format, the files
    and `RGB(r,g,b)` are untouched.
  - **Each row's acts column reads `⇤ 🗐 ⎌` - paste, copy, reset - and the clipboard is a 565 value.** `CLIP` holds
    the copied colour in the device's own unit, so nothing is rounded twice: copy reads `row565(i)`, paste is
    `setRow(i, CLIP)` + `onEdit(i)`. The glyphs never change colour: only the paste box under the pointer does,
    in the clipboard's own colour (`border-color` from `--clip`, published on `#grid` by the copy). The arrow
    points **left** because the cells it writes are to the left; in `webui_tool.html` the circle is to their
    right.
  - `LIMITED_CELLS` is keyed by cell NAME and drops a limit whose key matches nothing - it was one of the two
    hard-coded keys that had to move when the first cell was renamed.
- **Downloads carry the panel, and an import checks it.** `dspSuffix()` (in `netserver.cpp`) appends `_TFT480x320`
  / `_OLED128x64` to every exported name and turns spaces into underscores, so the suggestion is
  `ehRadioLayout-Big_Text_TFT480x320.json`; `/conf.js` gained `var dspFamily='TFT'` for it and for the editor's
  `Display type: TFT 480x320` line. `importLayout()` refuses a foreign document by name (`That file is for 320x240
  - this display is 480x320!`) for both a single file and a Backup All; a document with no `screen` is still
  accepted.
- **Keep a script inside its page when only that page uses it.** Every file in `Config::wwwFiles[]` is fetched
  separately by the OTA updater and each fetch pays its own HTTPS handshake, so fewer files means a faster update
  for every device in the field - the byte count barely matters beside that. `search.html`, `curated.html` and
  `sdmanager.html` carry their own `<script>` block inline, while `script.js`, `script2.js`, `variables.js` and
  `curated_variables.js` stay separate because more than one page loads them. Removing a file from `wwwFiles[]`
  and from `data/www` must happen together, and firmware plus filesystem must then ship together.
  `generatorurl.js` is not in that list and has no file in `data/www`: it is per-build, generated by
  `handleNotFound` from `GENERATOR_URL` (see core-network.md), and only the settings page requests it.

### Display-side layout plumbing the editor depends on
- **The VU's box is resolved ONCE, at load, and the widget draws what it is handed.** `vuResolveBox(LayoutData&)`
  (declared in `layoutregistry.h`, defined in `layoutregistry.cpp`) is called from `Display::_setLayoutPointers()`,
  the one place every copy into `activeLayout` passes through - `layoutCopy()` for a compiled conf or a LittleFS
  slot, `layoutStagingCopyTo()` for the editor's push. Two rules, in this order: a box over the budget by AREA is
  clamped to the 280x140 rectangle BY ITS SIDES and the clamped sides are written back into `bandsConf` (the same
  rectangle `resolveScreensaverBox()` produces), with `vuConf.left/top` untouched; then a box that runs past the
  panel (`left + boxW`, `top + boxH`) is **not drawable** - `VuWidget` takes a `drawable` flag carried in
  `Display::_vuNotDrawable`: no canvas is allocated, `ready()` is false and `_draw()`/`_clear()` return immediately,
  but the widget stays PRESENT so the clock and weather still hide as though the meter were there.
  `VuWidget::init()`'s scale-and-recentre budget block and `vuScaleToBudget()` are gone. The stored slot keeps the
  typed numbers.
  - **The budget bounds an area, not a position**: band width 220, gap 35, `offset` 10 gives a right edge of 485
    on a 480 px panel. `VuWidget::_blit()` hands `setAddrWindow(offset, top, _cw, _ch)` to the driver with no edge
    test and the canvas is allocated at the box size, so an off-panel box can both fail to allocate and write
    outside the panel - which is why the bail exists and why `paintWarnings()` marks the `vuConf`/`bandsConf` cells
    that put the box past the edge (advisory only, the save is never refused).
  - **The VU's pixel budget is told to the page.** `VU_MAX_WIDTH`/`VU_MAX_HEIGHT` (280/140) live in
    `widgetsconfig.h`, so three readers share one home: `vuResolveBox()`, `conf_index.h` (which lends them to the
    page as `CONF_VU_MAX_WIDTH`/`CONF_VU_MAX_HEIGHT` through `/conf.js`'s `confDsp`, beside `dspFamily`), and a
    build with no display, which still compiles that header. `editor.html` prints `Max Width: 280 / Max Height: 140
    will be enforced if the VU exceeds the pixel budget. This VU uses: N / 39200 maximum pixels.` from
    `vuBoxResolved()`. Informational only: nothing is clamped on the page.
- **The VU's orientation is `vuConf.align`, and the two booleans are gone.** `boomboxVU` and `rotateVU` were two
  `LayoutData` fields for one idea, and `VuWidget` already treated them as mutually exclusive with `align`.
  `LAYOUT_FIELD_COUNT` went 32 -> 30. `WA_LEFT` is the default, `WA_CENTER` the boombox form, `WA_RIGHT` rotated
  90. `VuWidget::init()` reads `_rotate` from `WA_RIGHT` and `bb` from `WA_CENTER`, which leaves **every `!bb`
  branch unreachable** - deliberately left in place rather than swept.
  `displayTFT284x76conf.h`'s Default became boombox (the tree's only "horizontal but not boombox" meter).
- **A text size of 0 is not a size, and `layoutSanitize()` is where that is enforced.** The cell means two
  different things and `conf_index.h` records which: on `numConf` and `clockConf` it is a size INDEX whose 0 IS the
  system font (`CONF_FONT_INDEX`), and three shipped confs ask for it (128x32 OLED, 284x76, 160x80); on every
  other field it multiplies the system font's own cell, where 0 collapses the row and reads as the scroll widgets'
  "init has not run" sentinel (`_setTextParams()`, `_calcX()`, the scroll step), so a station-name or title line
  set to 0 stayed half-built and crashed the device. `layoutSanitize(LayoutData*)` walks `_confFields` and, per
  field: skips the `CONF_FONT_INDEX` ones; finds the fontsize cell BY NAME in `_confCells[type]` and skips it
  where the field marks it `unused` (writing a 1 into an empty conf would flip `presentOf()`, which counts
  `textsize` as a presence bit); clamps `0 -> 1` only where the field is already PRESENT; and touches only
  `CT_WIDGET`/`CT_SCROLL`/`CT_BITRATE`. It is called from `Display::_setLayoutPointers()` beside `vuResolveBox()`,
  so a compiled conf, a LittleFS slot AND the editor's staged push are corrected. `editor.html` sets the
  font-size box's own `min` to 1 wherever the field is not `CONF_FONT_INDEX` (keeping `0`, `max` 4 and the "0 is
  the system font" title where it is), and `clampEdited()` enforces that floor too.
- **`TFT_FRAMEWDT` is `TFT_BORDER` now** - the old name said "frame width" for a value that is the edge inset.
  Renamed across the 16 conf headers, `conf_index.h` (`CONF_FRAMEWDT` unchanged as the page's name),
  `display.cpp` and `widgets.cpp`; `conf_tool.py`'s `emit_import_entry()` rewrites a community conf's
  `TFT_FRAMEWDT` to `TFT_BORDER`.
- **A widget's first cell is `offset`, and it was called `left` because that is true for one of three settings.**
  It is the widget's distance from the edge `align` names: `WA_LEFT` gives `x = offset`; `WA_RIGHT` gives
  `x = width - textwidth - offset`; `WA_CENTER` makes it the left edge of the span the text centres in
  (`TextWidget::_realLeft()`), while the clock instead centres on the screen and ADDS it. Renamed in the member,
  the cell key, the label ("Offset"), `presentOf()` and the twelve accessors (`.widget.offset`, `c->offset`,
  `_config.offset`, `wc.offset`, `apPassConf.offset`, `clockConf_ptr->offset`, `vuConf.offset`) - while
  `VuBox::left`, `_clockleft`, `_oldleft` and `_realLeft` were left alone. A MOVE keeps `left`/`top`: those are
  absolute destinations and a `MoveConfig` has no `align`. No conf file can break, because an entry is positional
  and the name survives only in comments; what changes is the JSON key a document carries.
- **A cell a type offers but its widget never reads is greyed, not hidden.** `BitrateWidget::_draw()` reads
  `offset`, `top` and `dimension` and never `align`, so `fullbitrateConf` carries `CONF_CELL_BIT(3)` like a fill's
  dead `fontsize`/`align`. A fill's dead cells are `0` in the master (`{{ offset, top, 0, 0 }, width, height,
  outlined }`) and `conf_tool.py --fromjson` follows the header - a fill's `align` cell comes back as the number,
  while the VU's header keeps `align` a name, because there it is the orientation.
- **A zeroed MOVE comes back unticked, and `conf_tool.py` spells it `{ }`.** The card checkbox asks "is any cell
  set" (`anyCellSet()`, MOVEs included), while `allCellsZero()` stays the different question "would the device
  draw nothing" - a MOVE stays exempt there, so a zeroed move is never struck through. `is_empty_field()` stopped
  exempting `MoveConfig` for the spelling, `MOVE_EMPTY_TEXT = '{ }'` has no `// unused` comment, and `emit()`
  normalises a `{ 0, 0, 0 }` to it.
- **`conf_tool.py`'s master parse checks itself, and a comment's braces are ignored.** `Master._parse_struct()`
  counted braces on the raw line, but `/* MOVES   { left, top, width */` never closes its own `{`, so the scan ran
  past `struct LayoutData` and read every later `type name;` as a member (a phantom `.stored` field put a
  designated initialiser for a nonexistent member into the conf `--fromjson` wrote). The count now goes through
  `count_braces()` (which strips comments), the header comment is balanced, and the parse `die()`s if its field
  count disagrees with `LAYOUT_FIELD_COUNT`. `--clean` KEEPS an unknown field (reports "no master slot, kept in
  place").
- **`BOOTLOGOTOP` is never revived inside a layout**: `conf_constants()` handed it to `symbolise_number()`, but it
  is the boot logo's own anchor and its value is conditional (`#if BIG_BOOT_LOGO`). The number->name revival was
  removed; `TFT_FRAMEWDT` -> `TFT_BORDER` is the only macro name that tool handles.
- **The RSSI numeric signal form is a percentage, not dBm.** `Display::_setRSSI()` passes `rssiPercent(rssi)` to
  `_rssi->setText(value, rssiFmt)`: 2% per dB from -100 (0%) to -50 (100%), saturating above that. The wording
  stays the conf's `rssiFmt`, so a conf shows the sign with `%%` (`"WiFi %d%%"`); a bare `%` before the closing
  quote is an incomplete conversion, as `batterytxtFmt[] = "%d%%"` already demonstrates.
- **Display options that became runtime toggles**: `PLAYLIST_MODE_PAGED` -> `config.store.playlistPages` ("Paged
  Playlist") and `PRETEXT_ALLCAPS` -> `config.store.pretextALLCAPS` ("All Caps"); each macro stays only as the
  boot default. Both playlist paths are compiled and `PlayListWidget::_paged` (taken in `init()`, so APPLYSTATE
  re-takes it) chooses at draw time; the page carries both playlist widgets.
  - **Both painters feed the same scrolling widget**: the paged painter places `_plcurrent` on the selected row
    with `moveToQuiet()` (a loud `moveTo()` would erase at the row it leaves, over the painter's own repaint),
    hands it the composed label, and stops printing that row's text itself. The band fill stays with the painter
    because it is a whole `_plItemHeight` tall while the widget owns only its glyph height. `TextWidget::hasText()`
    exists for the one case `setText()` cannot see - the row moved but the name did not. The composed label (the
    `numplaylist` number prefix plus the name) is built once per row and used by both paths.
  - Every row goes through `_printRowText()`, which clips the print to the selector's own box
    (`playlistConf_ptr->width` from `TFT_BORDER`) with the same `setClipping()`/`clearClipping()` pair: a glyph at
    the edge is drawn and cut, never dropped. The print is bounded at `width / charW + 1` characters.
  - **The paged painter cannot assume the list area was cleared, and a slot-shaped clear is not enough.**
    `_plcurrent` erases with its own `_bgcolor`, so the band it leaves is highlight-coloured and as wide as the
    name it held, and it can be painted *after* the page's own `clearDsp()`. The full-page path clears the **whole
    panel**, and `_drawTail()` fills the background from the bottom of the last drawn row to the bottom of the
    screen on both paths. `_plbackground` is also **locked in paged mode** (boot and APPLYSTATE) and unlocked for
    fade.
  - `preText()` tests the All Caps flag per codepoint, and the pretext cache key **folds the flag in** - it is
    keyed on the caller's codepoint taken BEFORE the transform. The WebUI never case-transforms.
- **A zeroed `weatherMove` hides the line.** `_weatherHidden()` gained `yieldsNoVU` beside `yieldsToVU`, so each
  MOVE's zeros hide its widget in the state that move governs: `clockMove`/`weatherMoveVU` while the meter is live
  and playing, `weatherMove` while playing with it off. `applyMove()`'s `moveZeroed` guard stays - it keeps the
  hidden widget from also being dragged to (0, 0) and drawn there before the lock erases it.
- **A MOVE that changes nothing no longer repaints.** Because an all-zero move means HIDE, a conf spells "this
  state leaves the line alone" as the widget's own position (`displayOLED256x64conf.h` writes `weatherMove =
  { TFT_BORDER, 64-13, 0 }`). Moving a widget to where it is costs an erase and a redraw of identical pixels, and
  the gap between those two panel passes is a background-coloured tear across the whole recorded span. The guard
  is `Widget::moveIsNoop(MoveConfig)` for a move being applied (consulted by `Display::applyMove()`, after its
  `moveZeroed()` test) and `Widget::atBackPosition()` for the way back, which retires `_moved`. `moveTo()` itself
  is deliberately unguarded: the dialog's own `_updValue->moveTo(...)` must still paint a widget that has never
  been drawn.
- **The buffer bar's `outlined` frame is visible now.** `SliderWidget`'s fifth argument is the frame colour and
  defaults to 0 (black); the volume bar passes `theme.volbarout` but the buffer bar passed nothing. It now passes
  `theme.buffer`, at both the constructor and the `init()` sites.

### `data/www/script.js` — socket lifecycle
- Responsibilities: websocket connect/reconnect; inbound JSON parsing; dynamic page loading (`player`,
  `settings`, `update`, `ir`); shared page bootstrap helpers for logo/version/i18n; safe lazy fallback for
  script2-exposed functions (`ensureFunctionLoaded`); control dispatch from DOM (`data-command`, resolved against
  the NEAREST holder walking up from the innermost `div`/`span`/`li`, so a command wrapper may carry a label div
  of its own); playlist editor/import/export and curated integration; online update UI progress; the shared
  ready-aware redirect helper (`redirectWhenReady`); mode switching (`changeMode`) and its guard (`setModeSwitching`).
- **The reconnect cadence is a ladder, and silence is what starts it.** `onClose` waits `wsRetryDelay(n)`: 2 s for
  the first four failures, 10 s up to twelve, then 30 s, each with +/-25 % jitter so several open tabs do not
  retry in lockstep (a lockstep arrival is the reload-storm shape the device already knows). It is a *gap* rather
  than an interval, so each attempt's own connect timeout is added on top. `wserrcnt` is NOT cleared in `onOpen`:
  it is cleared in `onClose` only when the session lasted longer than `WS_SESSION_OK_MS` (10 s), so a device stuck
  in a boot loop walks away from the fast end. Every number is a `WS_*` constant at the top of the file.
- **The page starts reconnecting on SILENCE, not on an error.** An idle socket to a peer that has gone is not an
  error, so `onclose` may never fire and the page sits on a dead link indefinitely - this, not the retry delay, is
  the dominant delay in the power-off case. `wsStartWatch()`/`wsStopWatch()` run a 1 s timer comparing
  `Date.now()` with the last frame (`wsLastMsg`, stamped in `onMessage` before the payload is parsed, so an
  unparseable frame still counts). `WS_SILENCE_MS` (30 s) is set against the device's own heartbeat: `ticks()` runs
  at 1 s and broadcasts `NRSSI` on every second one, so 30 s is fifteen missed beats. The comparison is on the wall
  clock, so a throttled tab decides on the time that actually passed.
- **Silence alone is not proof, so the watchdog asks before it acts.** `NRSSI` is only sent while `network.status`
  is `CONNECTED`, so a device serving its own access point (`SOFT_AP`, first-time setup) sends nothing on an idle
  page and a bare silence test would churn a healthy socket every 30 s. Stage one sends `getmute=1` - one small
  JSON reply, no state change - and stage two reconnects only if the answer has not arrived within
  `WS_PROBE_GRACE_MS` (5 s). Any frame clears `wsProbeAt`.
- **`initWebSocket()` is the ONLY place a socket is created, and it tears the old one down first.** It nulls
  `onopen`/`onclose`/`onmessage`, calls `close()` and clears the global before constructing. The wake listeners
  are registered while the shell's `<head>` (`index_html` in `netserver.h`) is still parsing, and Firefox Android
  fires `focus`/`visibilitychange` for a NEW document before `load`: a wake trigger opened socket A, `load` opened
  socket B, and A stayed attached; A's `onOpen` ran `continueLoading` and set `loaded`, the page's burst then went
  to B while B was still CONNECTING, `send()` threw `InvalidStateError`, and the throw abandoned the rest of the
  burst (the settings page kept the groups it never unhid, the player page never sent `getindex`). B's own `onOpen`
  could not repair it because `continueLoading` returns early on `loaded`.
- **Stale events are ignored**: `onOpen`, `onClose` and `onMessage` all begin with
  `if (event.target !== websocket) return;`, so a replaced socket can neither arm a retry nor blank the bars.
- **A page's request burst does not depend on the connection's timing.** Each page's load records its request set
  with `wsSetPageBurst(...)` (the player's `getindex`, the settings page's `get*` set, AP mode's `getactive`) and
  asks for it with `wsRequestPageState()`, which sends only while the socket is OPEN. `onOpen` asks for the same
  set on every open, so a reconnect REPOPULATES the page. Deliberately state-only: replaying an action (`reboot`,
  `format`, a delete) after a reconnect would be worse than losing the press.
- **A returning tab reconnects at once, and nothing else does.** `wsWakeReconnect()` is bound to
  `visibilitychange` (visible only), `online` and `focus`; it does nothing until `loaded` is true and replaces only
  a socket whose `readyState` is 3 (CLOSED) - CLOSING is already on its way to `onClose`. It clears `wserrcnt`.
- **The RSSI graphic is the connection indicator.** `wsMarkDown()` calls `setRssiBars(0)` from `onClose` and from
  the watchdog. Nothing writes a label: the tooltip is a hover target over an area not visible at zero bars.
  Coming back needs no code - the next `NRSSI` broadcast repaints the bars within about 2 s. `#rssibars` is in
  `player.html` alone. In `onClose` the retry timer is armed BEFORE the indicator is touched, so a missing element
  can never leave the page without a retry.
- **A press that changes something stays lit for a moment.** The `data-command` handler adds `.pressed` to any
  button carrying `hold` and removes it after `HOLD_MS` (2 s), restarting the timer on a repeated press;
  `style.css` gives `.pressed` exactly the hover colours, so a touch screen sees the press too.
- **A mode switch blanks the page and locks it, and the page never guesses when it is over.** `changeMode(el)`
  flips the two mode icons, calls `setModeSwitching(true)` and only then sends `newmode=`;
  `setModeSwitching(true)` puts the `plloader` spinner into `#playlist`, empties `#pleditorcontent`, and sets
  `body.switching`, which `style.css` turns into a dim plus `pointer-events: none` over every `.gb` control and
  the playlist. Two signals come back with distinct meanings: `playermode` **with a changed mode** is the START of
  a switch (sent at the start of `Config::changeMode()`, before `sdman.start()` and before the card is verified)
  and the page only locks; `playlistready` (request type 35) is the END, sent by the `GETINDEX` burst that
  `changeMode()` queues at its end and at the end of the deferred rebuild in `FileManager::loop()`, and that is
  what unlocks and fetches. It is sent even when a build produced nothing, deliberately: the page waits for the
  device to STOP TRYING, never for a build to succeed. It is also sent when a client connects, and the first
  `playermode` after a load only establishes which mode we are on (`_modeKnown`) rather than counting as a
  switch. A backstop timeout releases the lock and re-asks state (`wsRequestPageState()` - the `playlistready`
  in that reply re-fetches with the real mode; only with the socket closed does it fetch directly), and a
  `visibilitychange` to visible re-asks state when the socket is OPEN.
- **The player-page list never blanks itself on a failed fetch.** `generatePlaylist()` keeps existing rows (the
  spinner is only shown when `#playlist` has no `<li>`), coalesces concurrent fetches behind `plFetchSeq` so
  only the newest response renders, and retries twice at 500 ms; `handlePlaylistData()` returns before clearing
  the `<ul>` on empty data. `/data/playlist.csv` answers **404** when the file cannot be opened (the old
  200-empty body looked like an empty playlist); an empty 200 still clears the list. The editor DOM
  (`#pleditorcontent`) is left as it was by the early return, so its rows and ▶ buttons can outlive the list.
- **Reboot/update redirects**: `redirectWhenReady(...)` only redirects after it has observed at least one not-ready
  state, preventing a false-positive against the still-running pre-reboot instance; `/ready` probes use a short
  client-side fetch timeout; reboot and update add a 1-second post-ready grace before navigation; manual upload
  completion uses a 60 s fallback while OTA uses 180 s, both redirecting early as soon as `/ready` reports true.
  WiFi "Save & Reboot" (`submitWiFi`) uploads `wifi.csv`, which the device imports before `ESP.restart()`, so it
  hands the wait to `rebootSystem(...)`; the old fixed 10 s `setTimeout` could fire while the board was still
  down. The reboot ceiling is 60 s and lives in `rebootSystem`'s default, so call sites pass no number; it is a
  ceiling only. The mDNS rename keeps 8 s because it is not a reboot: `restartmdns` calls `MDNS.end()` +
  `MDNS.begin()` at runtime via `NetServer::restartMdns()`, and the browser swaps the button row for a status
  message then polls the new `.local` host with `redirectWhenReady` (8 s timeout, 500 ms post-ready grace). If
  `mdnsValue` is empty, it saves silently without redirect.
- **Playlist row reordering is one Pointer Events path for mouse and touch, started by MOVEMENT and never by a
  timer.** `pointerdown` on a `.grabbable` handle arms `pressHandle`, `pointermove` starts the drag once either
  axis passes `DRAG_START_PX` (6 px), `pointerup` drops through `elementFromPoint` (so pointer capture cannot hide
  the real target) and `pointercancel` cleans up. `pointerdown` also calls `preventDefault()`, and the handle
  carries no `draggable` attribute, because Firefox Android's long-press gesture owns a held touch: it starts a
  native drag on a `draggable` element and cancels the pointer stream, so a timer-gated grab can never complete
  there (which is why HTML5 DnD and a 1 s long press both did nothing on that browser).
  `#pleditorcontent .grabbable` sets `touch-action: none`, whose price is that a swipe beginning on the number
  column no longer scrolls the list. `startDrag`, `setIndicator`, `doDrop`, `handleAutoScroll` and `updateIndices`
  are shared - they take plain `clientX`/`clientY`.

### `data/www/options.js` — the settings page
- **The Danger Zone's unlock rows are found by class, not by id.** `checkDangerZone()` and `initDangerZone()` call
  `setDangerZoneVisible()`, which walks `.dangerzone` with `classEach()`, so a row behind the three switches joins
  the group by carrying the class. `dangerzone_txt` and `dangerzone_sw1..3` keep their ids, as do the `dz_reboot`,
  `dz_format` and `dz_reset` confirm rows (single targets).
- Responsibilities: timezone JSON loading and dropdown population; locale list loading and locale switch logic;
  weather provider field visibility; MQTT credentials visibility (`setupMqttToggle()` collapses `#mqttsettings`
  while `#mqttenable` is off, synced on click and from the `getmqtt` payload - unlike the layout-driven groups
  this is not a device-reported `act` token); **theme/layout dropdown loading** (fetches `/themes.json` and
  `/layouts.json`, populates `#themeId`/`#layoutId`, sends `theme=N` / `layout=N` on change); `afterSetupElement`
  restores the current ids from WebSocket data; apply handlers for locale/weather/mqtt/wifi; the
  reboot/reset/format status screen:
  - `reboot` uses ready-aware return-to-root (`rebootSystem`, 60 s ceiling, redirect as soon as `/ready` answers)
  - `format` LittleFS shows reboot status but skips automatic reload
  - `reset` (settings reset) does not restart the device, so it only shows the status line and reloads after 2 s
  - `rebootSystem` keeps its `setTimeout` fallback for a page where `redirectWhenReady` is somehow absent

### `data/www/player.html`
- Player page structure (playlist, controls, sliders, status elements).
- The `#info` row is one line by construction: `nowrap`, no per-item minimum widths, and only `#bitinfo` flexes
  (it ellipsises) while volume, battery, shuffle and the RSSI bars keep their natural width. `#batteryinfo` is
  part of that row and carries the label from `ttl_battery` plus the percentage.
- RSSI is a graphic, not a number: `#rssibars` holds a four-path SVG (weakest first) sized in `em` so it tracks
  the info text at every breakpoint, with `<title id="rssititle">` giving `RSSI: -29dBm`. Bars past the reported
  level take the `.off` class and are painted `--main-bg-color` rather than hidden, so the shape never resizes; a
  level of 0 leaves every bar unlit.
- `#shuffle` is a `.gb` button inside `#playernav`, wedged between next and the mode switch, so it is the same
  circle as its neighbours at every breakpoint and inherits the `.active` states from that family. The
  `playermode` branch in `script.js` shows it in the SD player only.
- `#mutebutton` is a 38x25 pill to the LEFT of the volume slider in `#volrow`: the slider's height, its 13px
  radius and the round controls' palette (`--icons-outline` at rest; `--highlight-fill` background with
  `--icon-active-glyph` while muted, hover under the mouse-only query only). The glyph carries a cropped
  `viewBox` (`1.6 3.6 20.5 17.0`) sized 24x20. It is a `cmdbutton` with `data-command="mute"`, so the click path
  needs no JS and no local toggle - `setupElement` mirrors the device's state onto `.active`. Deliberately not a
  `.gb`; the EQ overlay covers it as it covers the slider.

### `data/www/settings.html` (formerly also `update.html`)
- `settings.html` — grouped sections with `data-command` bindings; holds the element IDs expected by the
  websocket payload mapping (the `get*` set).
- **The updater lives here now; `updform.html` and `/update.html` are gone.** Under the Update title
  (`#updateanchor`) are: the `Check for Updates` checkbox `#checkforupdates` (the `checkforupdates` command,
  present in every build), the `#newversionrow` notice, the `Auto Update on Boot` row (`group_update`, which
  needs an OTA slot *and* the check switched on), the `.updaterwrap` firmware form inside
  `group_ota` (`#updateform` with `#binfile`, `accept=".bin"`, the Update button and `#updateprogress`), and the
  `.generator-link` anchor. The WebUI-files uploader is **not** here: it stays the standalone `/uploader` page
  (the embedded `emptyfs_*` head/tail pair), because a device without WebUI files cannot render this one anyway,
  and nothing in Settings links to it any more: it is reached by URL (and the rescue flow lands on it at `/`).
- **While an update runs the page is only the logo, the status line and the bar.** `setUpdating(on)` in
  `script.js` toggles `body.updating`; the CSS hides `#navigation`, `.pagetitle`, the `#settingsdone` Done
  button, every `#settingscontent` section except `group_system`, every `group_system` row except `#updater`,
  and `#updateform` inside it - the `#uploadstatus` line and `#updateprogress` are what is left (logo and footer
  stay). Set by `doUpdate()` and by
  the `onlineupdateprogress` websocket message (the official OTA), cleared by `errorHandler()`/`abortHandler()`
  and by `onlineupdateerror`. A `hidden` class from the `act` tokens cannot isolate one row inside a section,
  which is why this is a body class and not another group token.
- **Only the firmware upload is gated.** Its row carries `group_ota` (hidden until `GetActive` says the partition
  scheme has a second app slot); the generator link is always offered. The generator link is a `.generator-link`
  filled by `showGeneratorLink()`; its two keys, `btn_generator_link` and `btn_generator_link_2`, are separate
  spans around a `<br />`, because `applyI18n`'s `textContent` erases a `<br />` inside a keyed element and the
  scanner stops reading at the first `<`.
- **The version notice is one function and two shapes.** `setUpdateNotice(available, version)` in `script2.js`
  owns `#newversionrow`, the footer `#update_available` badge and the `#check_online_update` button: an OTA build
  gets the button as "Update to X" in place of the text (one click -> `/onlineupdatestart`; the check-then-update
  pair is gone), every other build gets `Update Available: X`. With no update nothing is shown, and there is no
  manual check button any more - the check is the boot services run plus an immediate `/onlineupdatecheck` when
  the checkbox is switched on. The button tests `data-action="start"` rather than its own label, which used to
  break outside English. The player's footer link is `/settings.html#update` and the settings badge is
  `href="#update"`; `script.js` scrolls to `#updateanchor` from the GETACTIVE `act` handler, because the Update
  title sits in `group_system` and is `display:none` until those tokens arrive - a scroll before them is a silent
  no-op. `scrollToUpdate()` refuses while the element has no `offsetParent`, and a `hashchange` listener covers a
  change made after load. In the text shape `#newversionmsg` also carries `.verhint` (`msg_update_flash`: "To
  update this device, upload or flash a firmware built for its configuration."); it lives inside the block the OTA button shape
  hides, so only the builds that cannot OTA are told they need a tool.
- **The file picker is a label, not the native button.** `#updateform` hides the input (1 px, opacity 0) behind
  `<label for="binfile" class="fb">Browse...</label>` so the button is an ordinary `.fb` - same 16 px Times as
  Update - and `showBinName()` prints the chosen file's name into `#binname` centred beneath it; the native
  "No file selected." text would otherwise sit beside the button at the browser's own font size.
- **Update is hidden until a file is chosen.** `#updatebtn` carries `hidden` in the markup and `showBinName()`
  toggles it from whether the input holds a file, so the empty picker shows Browse alone.
- The ids `updateform`, `binfile`, `uploadstatus`, `updateprogress`, `check_online_update` keep `doUpdate()`,
  `progressHandler()` and `checkOnlineUpdate()` working unchanged; `update_cancel_button` and `uploadtype1` are
  gone with the page and their references were made null-safe (as was the `getId("status")` typo in
  `errorHandler`/`abortHandler`, which never existed in any page).
- **`webui_uploader` is the old `webboard` command, and no longer a settings button.** The `#webui_uploader`
  row left `options.html` - on OTA builds `script.js` had hidden it anyway (`onlineUpdCapable`), and that line
  went with it; the local `case "webui_uploader"` still maps the name to `/uploader` (renamed from `/webboard`:
  the GET streams the embedded uploader page, the POST writes `/www` only).
- **The uploader page's locale row only shows at `/`.** `#localebox` holds the label, the `<select>` and the
  `<hr />` under it, and the page's own script hides it (skipping the `/wwwlocale.json` fetch) when
  `location.pathname` is not `/`: the picker redirects to `/?l=XX`, which is the one place `handleIndex`
  applies `locale_webui`. With WebUI files present `/?l=` reaches its command loop instead and answers 404.

### The two pages served without WebUI files (`netserver.h`)
- `emptyfs_head`/`emptyfs_tail` (`/uploader`, and `/` while `!wwwFilesExist`) and
  `emergency_head`/`emergency_tail` (`/emergency`) are streamed as head + `webPageStyle` + tail by
  `sendServerPage()` (`netserver.cpp`): the CSS is one PROGMEM array (2,150 B) paid once, and the chunked filler
  copies from flash by absolute index, so the page also never lands in a `String` the way the `send()` text
  overloads copy it. Both pages carry theme 0's colours in `:root` (`--logo:#f81c00`, `--logo-shadow:#A80C02`,
  `--logo-text:#115fff`, `--page-bg:#000`) and the two logo path rules, because `style.css` and `themes.css` are
  not there; the artwork itself still arrives as `fetch('/logo.svg')` into `#logo`, since an `<img>` cannot see
  page variables. Favicons are `/icon.png` - the base64 data URI is gone with the file it encoded. **No line in
  these pages starts with a space**: PROGMEM is raw bytes, so indentation is flash - the same reason the CSS is
  one line per rule.
- **The uploader page shows the credentials form or the uploaders, never both.** In AP mode `#uploader` is hidden
  and the `#wupload` Credentials form is the whole page; on a phone that is the whole job. Connected, `#wupload`
  hides and the uploaders show. **It takes WebUI files only**: one `www` input on the form (a zip or the 13
  files, below), the old "playlist.csv and wifi.csv" row is gone, and `POST /uploader` writes `/www/<filename>`
  for every file with no filename special-cased - the page can no longer touch `/data` or run `cleanPlaylist()`
  on a half-installed device (the playlist editor's save posts `plfile` to `/upload` instead). There is no
  "downloading" state to draw: while `getRequiredFiles()` runs the WebUI is not up yet, so the old `#downloader`
  message could only ever appear after a FAILED download, where it was false. After that failure the panel shows
  the WEBUP screen and `/` is this uploader - the rescue path.
- **The picker takes `WebUI_Files.zip` or the 13 files, and always posts our own gzip.** `buildForm()` branches on
  a single `*.zip` pick: a central-directory walk (`unzipEntries()`) takes a method 0 entry as it is and inflates
  a method 8 entry with `DecompressionStream('deflate-raw')`, strips directories to the basename and skips dot
  entries (the `__MACOSX/` tree included); otherwise the picked files are read directly. Either way the bytes are
  normalised - a `.gz` name is gunzipped first - and recompressed with `CompressionStream('gzip')` into
  `<name>.gz`, so the device always gets one of our `mtime=0` gzips whatever the zip or the picker used. A decode
  error rejects `buildForm()` before a byte is sent and calls `uploadFailed()`. There is no page-side list of the
  13 names: a missing file fails `verifyLittleFS()` and the device simply comes back to this uploader. The POST is
  ~78 KB instead of ~266 KB plain, and `handleUpload()` strips the `.gz` suffix before `invalidateCache()`, since
  the PSRAM cache key is built from `wwwFiles[]` (`/name`, never `/name.gz`).
- **An upload shows nothing, then a result, then reloads into the player.** The upload form
  (`form[action="/uploader"]`, not `wifiform`) is intercepted: the submit is disabled, `#uploadstatus` is
  cleared and stays empty while the files go in (no percentage, no "Working" - the files are under 300 KB).
  **The success signal is the BODY reaching `loaded == total` in `upload.onprogress`** - not the reply, and not
  `upload.onload`: the POST handler sets `wwwFilesExist` and calls `ESP.restart()`, so the connection is
  abandoned and the browser resolves that XHR only when the rebooted device RSTs its retransmits, i.e. once the
  WebUI is already up. `succeeded()` (one-shot) shows `msg_upload_complete` and starts `waitReady()`; an error
  after the body left counts as success, only one before it re-enables the button with `msg_upload_failed`.
  `waitReady()` polls `GET /ready` every 2 s: a rejected poll is the reboot (`gap`), and `ready:true` after it -
  or past the 8 s gate, the fallback for a reboot no poll caught - does `location.replace('/')`. Two
  `ready:false` answers after the gap are a device up with no WebUI (the files never landed) and fail the same
  way; a 180 s cap replaces the page anyway. The credentials form is left as a native post: its reboot returns
  on an address the browser never knew.
- **`/emergency` is deliberately English-only**: no `/variables.js`, no `/locale.js`, no `data-i18n` - it is the
  page that must work when the WebUI itself may be the broken part, so its words live in the markup.

### `data/www/ir.html`
- IR recording and assignment UI. Every `.irbutton` carries a `data-irid` name (`power`, `mute`, `up`, `down`,
  `prev`, `next`, `play`, `mode`, `number`, `n0`...`n9`) that maps 1:1 to the `irstore` field / NVS key, so DOM
  order is irrelevant. The shell loads the page body from `irrecord.html`.
- **The remote is not themed; the rows under it are.** `#irremote` uses fixed hex in `style.css`, because hardware
  looks the same in every theme. `#irrecord` borrows the flat button: `checkSelect()` puts `active` on the clicked
  `.irradio` plus its sibling `.irrecordvalue` and on nothing else, so an unselected row is a `.fb` at rest and
  the selected row is that button pressed (ring unchanged). Deliberately no hover rule: the row reports a state.
  `.irclear` never receives `active`; its cross is two CSS bars in `--button-text`, replacing a base64 PNG.

### `data/www/search.html`, `curated.html`
- `search.html` — radio-browser search UI; **carries its own script inline** (formerly `data/www/search.js`):
  websocket search progress, results fetch with a 404 retry, pagination, quick searches and the import hooks.
- `curated.html` — curated list browsing/import; **carries its own script inline** (formerly `data/www/curated.js`):
  index fetch, playlist list fetch, and the replace/merge import into the playlist.

### `data/www/script2.js` and the data files
- Consolidated helper script loaded by the main shell and the standalone search/curated pages; contains logic
  previously in `ir.js`, `updform.js`, `playstation.js` and `locale.js`:
  - station preview/play helper (`sendStationAction`)
  - online update check/start UI helpers for the settings Update row, and `showGeneratorLink()` (guards
    `typeof generatorUrl`, which the standalone pages never define, and works on every `.generator-link`)
  - IR setup/learn interactions (`initControls`, `checkSelect`, `irClear`, `backRecord`); `irbuttonClick()` sends
    the button's `data-irid` name as `irbtn=<name>` and `irbtn=-1` on deselect
  - i18n runtime helper (`t(...)`) and translation application (`applyI18n`)
- `locales.json` — locale-code to display-name mapping for the selector.
- `timezones.json` — timezone label -> POSIX tz mapping for the settings UI.
- `rb_srvrs.json` is **not** a WebUI asset: the services task rebuilds it at `/data/rb_srvrs.json`
  (`RADIO_BROWSER_SERVERS_URL`), it is listed in `Config::dataFiles[]` so the prune keeps it, and it is absent
  from `data/www/`, the filesystem image and `WebUI_Files.zip`.
