> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## Display fonts/assets

### Runtime font choices and data files
- **Both fonts are runtime choices**: there is no `TIME_SIZE`, `CLOCKFONT5x7`, `Clock_GFXfont` or `fontNN.h` - the
  compile-time font selection is gone.
- **System fonts** — one folder each, `src/displays/fonts/<Name>/`, holding the `.bdf` and the header
  `bdf2adafruit3.py` generates; all are compiled in. `dspfont.h` declares them `extern` and holds
  `_systemFontNames[]`/`_systemFonts[]`; **`fonts/fonts.cpp` is the only TU that includes the headers** (a
  namespace-scope `const` has internal linkage, so including them from `dspfont.h` put the set in flash once per
  TU - measured 39 KB on sh1106/es3c28p, 78 KB on ili9488). `displayFont()` returns
  `_systemFonts[activeSystemFontId]`. Every system font must stay on the 6x8 metric class (`xAdvance == 6`,
  `yAdvance == 8`; layout comes from `CHARWIDTH`/`CHARHEIGHT`), validated at boot.
- **Clock fonts** — one folder per STYLE, `src/displays/clockfonts/<Style>/`, with `{10,15,21,28,35,52,70}.png`
  plus optional `<size>glow.png` / `<size>glow_char.png`. `py makefont.py <Style>` converts the folder into one
  `clockfonts/<Style>.h` and aborts naming every missing size if the set is incomplete. Every glyph is packed at
  its FULL CELL (digit/colon cell width x image height), so all eleven share one ink grid - no trim-to-ink. The
  glow glyph is the union of lit pixels across the digits, injected at `/` (hard-coded). Per size a run resolves
  it from the files in this order: `<size>glow_char.png` (one digit cell used as drawn); `<size>glow.png` (an
  alternative drawing of the same ten digits whose union is used); finally the union from `<size>.png`. An
  existing `<size>glow_char.png` makes that size's glow strip inert until regenerated or deleted. `--glow-out
  [SIZE]` writes that union (from `<size>glow.png` when present, else `<size>.png`, never reading the file it
  writes; white on black, the digit cell), all seven sizes or just SIZE, prompting before overwrite and without
  writing the `.h`. The header defines the seven `GFXfont`s, that glow character and a `ClockFontStyle`; styles
  are declared in `dspfont.h` as `_clockFontStyles[]` and defined in `clockfonts/clockfonts.cpp` (the only TU
  including them). `clockFontStyle()` is the accessor, driven by `config.store.clockFontId`.
- **`YO_MONO` and `DS_DIGI/` are deleted.** `LED` took YO_MONO's id slot (`0`); the ids are the index into
  `_clockFontStyles[]` and must never be renumbered. `/fonts.json` and `/clockfonts.json` are built from those two
  tables by `Display::_buildJsonCache()`, so the WebUI dropdowns cannot drift from what is compiled in.

### Clock size, the Smaller Clock option and compact sizes
- **The clock size is a LAYOUT value** — `clockConf.textsize`, a size index: `0` = the system font (all the 128x32
  panel does), `1..4` = 15, 35, 52, 70 px. It replaced `TIME_SIZE`, which was one number for the whole build
  derived from `DSP_HEIGHT`; shipped confs carry the index that rule produced. `numConf.textsize` is the same index
  for the number page and is independent - the widgets resolve their own `ClockFontSel`, so there is no global
  clock font pointer.
- **The one exception is the screensaver's Smaller Clock option** (`config.store.screensaverClockSmaller`,
  `SS_SMALLER_CLOCK`): while `config.isScreensaver` is true, `ClockWidget::init()` resolves the conf's index
  **one rung lower** through `_clockConfSize()` in `widgets.cpp`, floor `0`. It is applied at the ONE place a size
  is resolved because `_cf` is what every measurement derives from (`_superfont`, `_timeheight`, `_timewidth`,
  `_space`, `_rowgap`, `_clockheight`, `_clockwidth`, the PSRAM framebuffer window); a draw-time `if` would print
  a smaller font into a box measured for the larger one. `ClockWidget::refreshSize(conf)` rebuilds only when the
  resolved index differs and takes the conf as an **argument**, never `_config` (`moveTo()` writes
  `_config.offset/top`). `Display` calls it in exactly two places: `_enterScreensaver()` before
  `_screensaverWidgets()` (`config.isScreensaver` is already true on every route in, including `SSREBUILD`), and
  `_switchMode()`'s PLAYER branch **after** `config.isScreensaver = false` (`_begin()` picks the framebuffer
  window's background from that flag) and **before** `setPage(PG_PLAYER)`. Leaving for `VOL` or `SDMAN`
  deliberately does not refresh: the page on the panel is still the screensaver's and `_begin()` would build a
  theme-background window over a black one. Consequences of rungs being indices: `1 -> 0` drops a 15 px clock
  font to the built-in 6x8 cell, and `2 -> 1` crosses `_compactClock()`, so the divider column and the
  screensaver's date column go with it. The WebUI row (`scrsmall`) is gated by `group_smaller` /
  `hide_group_smaller` on `activeLayout.clockConf.textsize != 0`.
- **The seconds** use that style's `8/15/21/28` sibling at the same ink top the built-in cell used, falling back
  to the built-in font when the style has no sibling at that index. Their glow uses `theme.secondsbg` /
  `theme.secondsbgss`.
- **`fullClock` and `seconds` are per-layout booleans** (`LayoutData`, first two of the TRANSFORMS group),
  replacing "the size is 52 or 70, or the model is an ILI9225" and "this size has a seconds font". The ILI9225
  model hack is gone.
- **At the two smallest sizes `fullClock` degrades to the date alone** (`_compactClock()`, `_superfont <= 1`):
  sizes 0 and 1 have no divider column and no 8 px day-of-week row that reads beside the time, so `_printClock()`
  drops both and keeps the date on its own row below. Seconds are not implied either: drawn only when the layout
  sets `seconds` - the gate is `drawSeconds = _showSeconds || (_fullclock && !_compactClock())` (its 2..4 half is
  the old `_fullclock || _showSeconds`). `_rowwidth` counts the seconds only under `_showSeconds`, so drawing them
  regardless left a centred time off-centre with the seconds outside the box; it also removes a latent collision
  (with `fullClock` AND `seconds` at size 1 the DOW and seconds share the column and their bands overlap). Sizes
  2..4 are untouched; the screensaver clock follows the same rule.
- **The WebUI's two clock rows are gated on the SIZE INDEX the widget has** in `GETACTIVE` (`netserver.cpp`): the
  glow row needs a theme whose `clockbg` (or `digitbg` for the number) differs from the background *and* a widget
  with a clock font at all (`clockConf.textsize` / `numConf.textsize`), while the screensaver's FULL DATE row
  (`group_full_time`) is offered when `(fullClock || seconds)` and the clock has a font - the `seconds` half
  matters at size 1, where the switch still governs the screensaver's seconds. Size 0 is the one with nothing to
  offer. The boundary is a plain literal in `ClockWidget::_compactClock()` (`_superfont <= 1`), deliberately not
  a shared macro.
- **The screensaver's two parts are gated apart**: the seconds follow `showSecondsOnScreensaver` alone, while the
  divider, day and date need BOTH the framebuffer and a size above the compact ones (the flag carries
  `!_compactClock()`, unreachable on the main screen because `!config.isScreensaver` short-circuits first). They
  used to share one flag, so the seconds' gate ANDed in the full clock's permission (which asks for the
  framebuffer): on an OLED a layout with `fullClock` showed no seconds on the screensaver while the same layout
  without it showed them.
- **`_rowgap` is one row's gap for the size** (`_space`, or a whole built-in character row at index 0 where
  `_space` is 0). It serves the seconds' gap and the date's row and replaced `_space` in the three places those
  rows are measured - it is what fixed index 0, where the date landed on the time's row and the seconds were
  raised a row above it. The compact box is `max(time row, date)` so a right-aligned date cannot be pushed out of
  the framebuffer window, and at those sizes the two rows are aligned INDEPENDENTLY: `_rowLeft(rowW)` places each
  inside the box. `_rowLeft()` returns the box's own left edge above these sizes; `_rowwidth` is the time's own
  row (time plus seconds when they follow) measured in `_getTimeBounds()` beside the date's width. The blinking
  colon and the glow follow `_rowLeft()` as well - the glow was drawn at the BOX's edge, which only stops being
  the digits' start once the compact sizes make the box the wider row. `_dateString()` is the one place the date
  string is built, called from `_getTimeBounds()` and the print.
- **The y convention**: a clock font's `setCursor` y is its BASELINE with the ink above; the built-in cell's is
  the glyph TOP with the ink below - which is why the seconds' ink top is `_top()` when there is no clock font,
  and why the built-in seconds must be sized `_cf.textPx` and not `_superfont` (which is 0 there). At every
  clock-font size the seconds' ink top is `_top() - _timeheight` in BOTH fullClock states. The framebuffer WINDOW
  follows the same split: at a clock font the whole `_timeheight` is inside the window and `_begin()` places it
  at `_config.top - _timeheight`; for the system font (size index 0) the window starts at `_config.top`, `_top()`
  is 0 inside it, and `_clockheight` is `CHARHEIGHT * textPx` plus the date's row when `fullClock` - 8, or 16,
  where the clock-font formula gave 8 and 24. Two side effects: `clockHeight()` at index 0 is that 8 or 16 (read
  by the screensaver's clock-move maths), and the drawn pixels did not move.
- **A framebuffer glyph never paints its background**: `psFrameBuffer::write()` renders through `_writeGlyph()`,
  which draws only the LIT pixels, so on a TFT nothing erases itself and every text redraw relies on a `clear()`
  first. The seconds are the one thing redrawn in place every second, so their built-in branch needs the same
  `fillRect(sx, sy, _secwidth, CHARHEIGHT * fs, bgColor)` the `secondsFont` branch already had.
- **The NUMBER widget reads the same index** (`numConf.textsize`) and no longer refuses 0: `NumWidget::_draw()`
  used to return early on `_cf.index == 0`, so the three panels whose confs ask for 0 (128x32 OLED, 284x76,
  160x80) never showed the number while `setText()` erased the cells it would have used. The erase, the bounds
  (`_charWidth()` from `textPx`, 6 px per character) and the size (`_cf.textPx`) already resolve the system font,
  with the ink BELOW `_config.top` - the mirror of the clock's index 0. `NumWidget` draws to the panel directly,
  so it needs none of the clock's window care.

### Glow, the footer and the IP line
- **`clockglow` is a stored setting** (`config.store.clockglow`), gated at draw time by the glow colour differing
  from the backdrop (`clockBgColor != bgColor`, seconds pair likewise), not by a panel macro: a one-bit palette
  makes `clockbg == background` (the glow is then a no-op), and a colour theme that sets them equal is skipped
  too. On greyscale SSD1322 (`clockbg = GRAY_1` against black) the glow is offered and drawn, and its colon's OFF
  phase is drawn in `clockbg` so the blink cannot punch a background-coloured colon out of the glow block. All
  three things the clock's glow touches - the time's glow, the seconds' glow, and the colon's OFF colour, drawn in
  the glow colour so the block stays unbroken while the colon blinks - ask one predicate `ClockWidget::_glowOn()`,
  which needs a clock FONT as well as the stored setting: `init()` can only put the digit `'0'` in
  `_glow`/`_glowSec` at size index 0 (they are the width templates `_timewidth`/`_secwidth` are read off), and
  printing them would paint a literal `00:00` behind the time. Size 0 has NO glow anywhere, and the WebUI row is
  offered on the same rule plus the font test via `group_clockglow` / `hide_group_clockglow` in `GETACTIVE`.
  There are **two rows and two tokens**: `group_clockglow` is `clockbg != background && clockConf.textsize != 0`
  and `group_digitsglow` is `digitbg != background && numConf.textsize != 0`; each is an AND (a "hide when"),
  neither row is affected by the other setting, and the `theme` and `layout` commands re-send the tokens.
- **The NUMBER widget glows too** (`NumWidget`, `numConf`), on its **own stored setting**
  `config.store.digitsglow`: `NumWidget::_glowOn()` needs a clock font, that setting and `digitbg != background`.
  The digits keep `theme.digit` and the glow behind them is `.digitbg` (its own field), so clock and number can
  glow in different colours. A number cannot reserve cells out of nothing, so the widget is told the WIDEST value
  its screen can show (`setFieldMax()`): `VOLUME_SCALE` for volume, `config.store.countStation` for a station or
  track number and the SDCHANGE scan counter. Only the digit COUNT of that figure is kept (`digits(max)`, at
  least one), and with the glow on the value is **zero-filled to it** (`5` at `VOLUME_SCALE` 42 prints `05`), so
  the string itself is the field. One width serves placement, erase and the glow cells (`_textwidth`); the glow
  glyph carries the digit's own advance, so both strings print at the same x. Both print with the one-argument
  `setTextColor()` (transparent) - an opaque print would paint each glyph's background over the glow. The scan
  screen's total is `countStation`, kept from the `countAudioFiles()` walk that decides whether to re-index (or
  the previous index's count); a fresh card has no total, so its zero-fill follows the count. `countStation` is
  refreshed on every mode change: `initPlaylistMode()` ends with `setCountStation(cs)` and
  `Utility::initPlaylist()` refreshes it whenever the web index is rebuilt - without them a station entry was
  padded to one digit and an SD total survived into web mode. The display task never opens the index, so the
  store carries it.
- **The footer is one table per screen** (`Display::_footerMask()`). `_footer` is a sub-page attached to
  `PG_PLAYER` and `PG_DIALOG` only, so it is painted on every dialog; `PLAYER` and `VOL` keep it (`FW_ALL`), and
  every other mode (the two number screens, `UPDATING`/`VALIDATING`, `LOST`, `SLEEPING`, `INFO`, `SETTINGS`,
  `TIMEZONE`, `WIFI`) keeps none of `_volbar`, `_voltxt`, `_volip`, `_battery`, `_rssi`, `_bufferbar`.
  `_applyFooter()` runs in `_switchMode()` BEFORE the page switch, hides with the lock-plus-deactivate pair (a
  `TextWidget` still paints from `setText()` on a lock alone) and shows with `unlock()` alone. Every request that
  writes a footer widget asks `_footerShown(bit)` first, and `_showDialog()` empties `_nums`.
- **The IP line's icon follows the mode, and one helper owns the swap.** `_volip` is written from the conf's
  `iptxtFmt` by `Display::_footerIp()` and by the SDOFFLINE writes in `_applyState()`, `_showNumbers()`, the
  `_switchMode(PLAYER)` return path, `NEWIP` and the layout switch. Confs with a mark carry the two-cell
  **web-mode pair** `"\021\022"` at its head (`WEBMODE_A`/`WEBMODE_B`, slots 17/18); the single-cell `\037` IP
  glyph is gone (`ICON_TABLE` slot `NULL`, bitmap commented in `icons.h`). `displayTFT160x128conf.h` and
  `displayOLED128x32conf.h` carry `"%s"` with no mark, and `displayTFT160x80conf.h` carries `""` (no IP line).
  `ipLineFmt(sd)` returns the conf's string untouched, or `"\030\031%s"` when that string begins with `"\021\022"`
  and `sd` is true - the card pair is a SUBSTITUTE for the conf's mark, never an addition. The swap is pair for
  pair (same width, no space), so it cannot change the line's width, centring or erase rectangle. `sd` is true
  for every SDOFFLINE write and for `PM_SDCARD` in `_footerIp()`; `Config::changeMode()` queues `NEWIP` beside
  `NEWMODE`/`NEWSTATION`/`NEWTITLE` because SD -> WEB leaves the player screen already up (same-mode guard in
  `_switchMode()`), and nothing else would rewrite the icon.
- **The mark is there before the address exists**: `_footerIp()` prints the SAME format with an EMPTY argument
  while the server is not listening - `"\021\022%s"` renders the web-mode pair alone (and `"\030\031%s"` the
  card), two cells, no placeholder or invented address, while the `"%s"` and `""` confs render nothing. The mark
  says which mode the device booted into and is there from the first painted frame; the ADDRESS appearing beside
  it is what says the WebUI answered, which is why `NEWIP` completes the line rather than starts it.

### Flash cost, measured, one copy each
| item | bytes |
|---|---:|
| `MatrixLight8x6` / `MatrixChunky8x6` | 12,752 each |
| `UnixX11_6x9` (`Fixed`) | 13,696 |
| one clock STYLE (all seven sizes, bitmaps + glyph tables) | 13,404 |

Added deltas: +41,220 (sh1106, 128x64), +39,032 (es3c28p), +36,308 (ili9488, already paying for one 70 px font).
**Adding a font now costs its own size and nothing more** - before the linkage fix every one was in the image twice
(three times on the ILI9488 family).

## GFXfont Rendering Pipeline (`src/displays/tools/commongfx.h`, `psframebuffer.h`)

### Glyph dispatch, icons and resolution
- `DspCore::_writeGlyph(uint16_t cp)` is the central glyph renderer replacing the legacy 256-slot glcdfont system.
- **Dispatch**: when `gfxFont != NULL && gfxFont != &DisplayFont`, it delegates to `Adafruit_GFX::write()` (the
  font's native `drawChar`). The check runs **before** `preText()`, so the resolver is never asked about a font
  other than the one that draws the glyph.
- **Icon rendering**: codepoints `0x01-0x1F` map through `iconAt(cp, textsize)` to a bitmap, rendered with
  `startWrite()`/`endWrite()` (needed for Adafruit SPI TFT drivers). A mark is always one cell, `6*textsize` by
  `8*textsize` px - exactly the rectangle `TextWidget::_paint()` erases.
  - Two data shapes in `icons.h`: scale 1 is `static const uint8_t NAME[]` (8 rows, 6 significant bits, leftmost
    pixel = bit `0x20`); a hand-drawn variant is `static const uint32_t NAME_<N>[]` (`8*N` rows of `6*N` bits,
    leftmost = bit `6*N-1`, N <= 5).
  - **One ladder, both renderers**: the scale drawn is the largest existing `k <= min(textsize, 5)` that DIVIDES
    the textsize (the request itself first), else 1 with `ps = textsize`. Excluding the exact match is not a
    detail (at textsize 2 the only candidate left is 1, so seeded scale-2 variants would be unreachable). `ps`
    must be an integer, so a scale-3 mark is ignored at textsize 4 rather than padded; anything above 5 lands on
    scale 1 with `ps = textsize` (the device never clamps `textsize`; `layoutSanitize()` only lifts a present
    widget's 0 to 1).
  - The icon scale is `textsize` (the widget entry's `fontsize`), never `_superfont` (the clock size index).
  - **`iconBits()` is a switch, not an array of table pointers** (`uint8_t* const*` does not convert to
    `void* const*`). Scale-1 rows use `pgm_read_byte`, variants `pgm_read_dword`, identically in both
    `_writeGlyph()` copies; `commongfx` paints clear bits in `textbgcolor` when it differs from `textcolor`,
    `psframebuffer` never paints background. `ICON_TABLE` and `ICON_TABLE_2`..`ICON_TABLE_5` are all emitted,
    `NULL` where a mark has no variant, so the lookup needs no `#if`; a `NULL` slot falls through to normal glyph
    handling (`\011`, `\012`, `\036`).
  - **`src/displays/icons_tool.py` owns the arrays' shape, never their pixels.** Generation is selective and
    seed-only: `-s NAME N` (with `--force`) seeds one variant from the largest existing divisor. Two
    reconciliation DIRECTIONS exist because a row value and its comment can disagree: `-b` rebuilds the value
    from the comment, `-c` regenerates the comment from the value, the bare run asks per mark. `--check` reports
    each fault as a whole-glyph block plus one line each for a row count that is not `8*N`, a row wider than
    `6*N`, a `uint8_t` declaration above scale 1, a name declared twice, a table slot that names a missing or
    misses an existing mark, and a pixel comment that disagrees with its row value. Table faults are settled in
    the bare run by regenerating the tables. `-o LEFT RIGHT` writes two marks to `icon_stitch.txt`; `-i` reads it
    back validating widths, characters, counts, names and codepoints, writing nothing on any problem. `--stats`
    reports the data cost. The header is committed, like `pretext_fold.h`; pixel comments cost no flash.
  - **These arrays are `static` in a header, so each TU that emits `_writeGlyph()` keeps its own copy** - two in
    a PSFBUFFER TFT env, three in an OLED env, accepted at ~64-370 B per array copy.
- **Font glyph rendering** is wrapped in `startWrite()`/`endWrite()`. The inner loop iterates all `width` bitmap
  columns but renders only where `(xOffset + xx) < xAdvance` - prevents glyph bleed beyond the cell boundary
  (fixes colon/digit overlap on SH1106 YO_MONO); bleed columns' bits are consumed but not rendered.
- **Space** advances the cursor by the font's first-glyph `xAdvance` without drawing, handled *before* `preText()`
  (resolving it would turn the gap into the substitute character).
- **Resolution (`preText`) is a chain**: keep the glyph when the font has it, else walk `preTextFoldStep()` (it
  folds within the script first, U+1F00 -> U+03B1, then to an ASCII lookalike -> `a`), re-testing the font after
  every step, and substitute `_` only when the chain runs out. The generator's rule is overrides -> canonical
  base -> first ASCII of the NFKD form -> name lookalike; a non-ASCII base counts as a step only when it can
  itself progress.
- **The one-in-one-out contract holds** (`utf8_strlen(text) * charWidth` computed on the string as stored) and is
  never 0. Codepoints are 32-bit through `preText()`/`glyphAvailable()`/`_writeGlyph()` because four-byte
  sequences would otherwise be truncated; the result is always BMP.
- **`preTextString()` resolves a whole string once, at ingress** (`TextWidget::setText`, `ScrollWidget::setText`,
  `NumWidget::setText`, the scroll separator), so a scrolling label re-printing its window every step does not
  repeat the work and measurement and drawing use the same bytes. Invisible codepoints (combining marks,
  zero-width, variation selectors) are dropped there and only there; the per-glyph path substitutes for them.
  Unrenderable codepoints are memoised in a 128-slot direct-mapped cache keyed on the codepoint *and the font
  pointer*; `preTextInvalidateCache()` is for a font whose data changes in place. Cursor advance in the two glyph
  branches is defensive only; `preText()` is the single place deciding what is drawn.
- **`psframebuffer.h` mirrors the same `_writeGlyph` logic** for PSRAM-framebuffer TFTs - any change to one must
  be applied to both.
- **Rendering invariants**: the clip rectangle is half-open (`setClipping({left, top, w, h})` admits
  `left .. left+w-1` and `top .. top+h-1`; `writePixel()` tests both trailing edges with `>=` and
  `writeFillRect()` clamps its rectangle rather than testing only its origin). Never call
  `startWrite()`/`endWrite()` in `write()` or `writePixel`/`writeFillRect` overrides - SPI nesting hangs Adafruit
  TFT drivers. The `gfxFont == NULL` case runs through `_writeGlyph` using DisplayFont, not the built-in glcdfont,
  so the metrics (`yAdvance`, `yOffset`, `xAdvance`) come from DisplayFont.

## Display Widget Memory Ownership

| Member | Owner | Allocated with | Released with |
|---|---|---|---|
| `_text`, `_oldtext` | `TextWidget` (and `NumWidget`, which duplicates it) | `malloc` | `free` |
| `_sep`, `_window` | `ScrollWidget` | `malloc` | `free` |
| `_fb` | `ScrollWidget`, `ClockWidget` | `new psFrameBuffer` | `delete` |
| `_canvas` | `VuWidget` | `new Canvas` | `delete` |

Rules: never `free()` a `new`-allocated object (`free()` skips the destructor and leaks the internal buffer);
`init()` is re-called on every layout/theme change so it releases its previous buffers first; resize an existing
`psFrameBuffer` with `freeBuffer()` then `begin()`, never by allocating a second one. (`_caps` was removed with
the spectrum caps and the widget carries no per-band state.)

### Optional widget guard fields
- Each config type has its own field that makes a widget meaningful, and the creation guard in `display.cpp`
  tests that field - never a coordinate, since `{0,0}` is a legitimate position:

| Config type | Fields | Guard field |
|---|---|---|
| `WidgetConfig` | `left`, `top`, `textsize`, `align` | any cell non-zero |
| `ScrollConfig` | `widget`, `width`, `startscrolldelay`, `scrolldelta`, `scrolltime` | any cell non-zero |
| `FillConfig` | `widget`, `width`, `height`, `outlined` | any cell non-zero |
| `BitrateConfig` | `widget`, `dimension` | any cell non-zero |
| `VUBandsConfig` | `width`, `height`, `space`, `vspace`, `perheight` | any cell non-zero |

- `ScrollConfig` used to carry `buffsize` and `uppercase`; both are gone. The buffer is `WIDGET_BUFF_SIZE` in
  `widgets.h` (default **172** = `STATION_FIELD_LENGTH` + 2, which a 169-byte station name or title needs because
  a `ScrollWidget` keeps `_buffsize - 2`), with the boot line passing `BOOTSTR_LEN`, and the weather row and the
  screensaver's info line passing `COMPOSED_LINE_BUFF` (`WEATHER_STRING_L` + 2) for the 511-byte forecast. A
  widget's size is repeated at every `init()` (it re-mallocs).
- No name-sized buffer may be shorter than the field it carries: `PlayListWidget`'s two scratch arrays became one
  file-scope `_plNames[31][STATION_FIELD_LENGTH]` (the painters are dispatched exclusively and every row is copied
  by the widget that takes it, so the array never outlives a draw), `Utility::fillPlaylistRange()`/`stationBuf`,
  the MQTT `statusNameSize`/`statusTitleSize` and the paged label are all `STATION_FIELD_LENGTH`, and the
  Playlist Editor's inputs say `maxlength="169"`. The sweep costs 232 bytes of static RAM on `es3c28p`.
- **The guard is one rule, in one place**: `presentOf()` in `widgetsconfig.h` - every cell zero means absent -
  replaced five per-type `present()` overloads and the `zeroed()` patch, because five copies answered the question
  (`display.cpp`'s tests, `layoutRequiredOk()`, the page's `isEmptyField()`, the tool's `is_empty_field()`).
  `MoveConfig` is exempt everywhere: zero there is a displacement, which makes a widget yield to the VU.
  `VuWidget::init()` clamps `perheight` to 1 so the rule feeds `_drawBars()`'s division nothing degenerate.
- **The badge and the bitrate text keep what they were last handed**: `Display::_applyBitrate()` is the one place
  that pushes `config.station.bitrate` and `config.configFmt` into them - called from the `DBITRATE` request (the
  only thing that queues it) and from `_reinitWidgets()` right after the pair is created or re-inited. `_fullbitrate`
  and `_bitrate` are **independent**, not alternatives: the badge is drawn when `fullbitrateConf.dimension > 0`,
  the text when `bitrateConf.textsize > 0`, both when a layout fills both, neither when it fills neither. Neither
  is ever deleted - `_reinitWidgets()` hides the one a layout does not ask for with `hideByLayout()` - and
  `Page::removeWidget()` deletes the widget handed to it, so a caller that removes and then deletes it too is a
  **double free** (the last widget still deleted on a switch; it rebooted the board with `CORRUPT HEAP` when
  switching between a `.bitrateConf` and a `.fullbitrateConf` layout). `BitrateWidget::_draw()` also returns early
  on `!_active`: a hidden badge still receives `setBitrate()`/`setFormat()` on every `DBITRATE`, and its ungated
  `_clear()` would paint a background square where the badge would have been.
