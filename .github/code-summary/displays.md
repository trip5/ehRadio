> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## Displays Folder Map (`src/displays`) — grouped

### Core abstractions
- `dspcore.h` — common display core wrapper and API layer used by `core/display.cpp`. Includes the panel's conf
  file and, at its tail, `conf_index.h` (each field's type, cells, `offsetof` in `LayoutData`, group, and the conf
  file's own constants — the contract a layout JSON file is read against).
- `widgets/widgets.h`, `widgets.cpp`, `widgetsconfig.h` — widget classes (scroll, text, bars, VU, clock, playlist,
  progress, slider...) and their config structs. Contracts below.
- `widgets/pages.h`, `pages.cpp` — page and pager composition framework.

### The scroll mark, span ownership and erase rules
- **The scroll mark is the widget's own.** `ScrollWidget`'s constructor and `init()` take no separator: they build
  `_sep` from `scrollMark()`, a helper in `widgets.cpp` that owns the mark, its character and its one date, so no
  other file names a character and changing it is one edit. The mark is `«` (`SCROLL_MARK_TEXT`, spelled as UTF-8
  - a bare `0xAB` byte is a stray continuation to `preTextString()` and would be dropped, not drawn) and
  `SCROLL_MARK_ICON` - a two-cell icon from `icons.h`, drawn by the display layer, so it needs no font support -
  on Canada Day: `scrollMark()` asks `network.timeinfo` for `tm_mon == 6 && tm_mday == 1` and nothing else, because
  a wrong clock is simply not 1 July, with `EVERYDAY_IS_CANADA_DAY` as an `#ifdef` for looking at the icon on any
  day. `_setMark()` allocates `strlen(mark) + 1` (the old code hard-coded four bytes, which is what made a two-byte
  mark impossible), measures it with `utf8_strlen` rather than `strlen` - the mark may be multi-byte and
  `_sepwidth` is what the scroll cycle is measured against - and leaves the previous mark in place if the
  allocation fails. `_refreshMark()`, first thing in `loop()`, re-asks and rebuilds only when the mark actually
  differs, so a date that rolls over while the device runs lands on the next pass and nothing is reallocated in
  between. `scrollMark()` is declared in `widgets.h` because the screensaver's info line joins its own parts with
  it too - the literal `" * "` that used to sit in `_screensaverLine()` is gone.
- **A scrolling line owns its whole span, and says so.** `ScrollWidget::_spanPainted()` records
  `_oldleft`/`_oldtextwidth` as the span and sets `_textPainted`; it is called at the end of the scrolling paints
  in `setText()` and in `_draw()`. Both erase sites - `TextWidget::_paint()` and `ScrollWidget::setText()`'s
  non-scrolling branch - erase the UNION of the old and the new rectangle, so without that record a later, shorter
  text erased only its own box and left a previously scrolling line's pixels standing around it. Invisible
  wherever a background bar covers the row (the TFT's `_metabackground`) and obvious where none does: the OLED's
  meta line showing `VOLUME` over a scrolling station name. `_clear()` reads the same two flags, so a hidden
  scrolling line left its pixels behind the same way.
- **A line erases only its OWN box; nothing clears it because another line moved onto it.** Three things remove a
  scroll line's pixels: its own `setText()` (the union above, or the whole recorded span after it has scrolled),
  `lock()`/`_reset()` (`_clear()`, and `freeBuffer()`, which erases the window on the panel only if it was ever
  `display()`ed), and a page repaint. That is deliberate: it is what lets two widgets share one row
  (`_windowRect()` narrows a fitting line to its glyphs). The consequence is geometric - two TEXT rows closer than
  `CHARHEIGHT * textsize` interleave, because the lower one cannot reach above its own top edge.
  `displayTFT480x320conf.h`'s Big Text layout is the one shipped case: `title2Conf` top 95 against `weatherConf`
  top 100 at textsize 3 (a 24 px row), so 19 px of the two rows overlap and five rows of title 2 sit above the
  weather's box. 128x128 and 160x128 overlap by 2 px, 320x240 by 1 px, every other conf is clear. The layout
  editor's collision check cannot flag it: it reports intersecting boxes and cannot tell a background band
  (`metaBGConf`) from two text rows. Left as the layout's own business.
- `TextWidget::setText()` is **virtual** (all three overloads), with `ScrollWidget` and `NumWidget` marking their
  matching overloads `override` so the compiler enforces the match. A subclass can legitimately be held in a
  `TextWidget*`: the boot line is exactly that case (`Display::_bootstring` is a `TextWidget*` over a
  `ScrollWidget`). Bound non-virtually, a call through that pointer runs the **base** version, which never sets
  `_doscroll`/`_x` and measures with the base `_charWidth` - the boot line then could not scroll and, for a string
  wider than the window, was painted at an underflowed centre offset, which reads as "nothing drawn". `_draw()` was
  already virtual, so this removes a static/dynamic mismatch rather than adding a mechanism.
- `TextWidget::_realLeft()` **clamps** rather than underflowing: when `_textwidth` is not smaller than the
  available width it returns the SPAN's left edge - `offset` where the widget has a span, the panel edge where it
  has not - instead of wrapping the subtraction to ~65500 and painting off-panel. Only reachable for text wider
  than its space (a `ScrollWidget` scrolls instead, a plain `TextWidget` is conf-sized), so the clamp is insurance
  against the invisible-rather-than-misplaced failure mode, and it keeps a too-wide line spilling to the RIGHT, the
  direction its own window clips and erases.

### The boot line and its messages
- **Boot-line messages** (what the `_bootstring` line says while the boot is blocked): one request type per message
  in `displayRequestType_e` (`common.h`) plus a case in `Display::draw()` that does
  `_bootstring->setText(l10n(L10N_MSG_...))`. The three are `WAITFORSD`, `FORMATTING` and `SCANNINGWIFI` - the last
  for the boot scan, which blocks the radio for ~5.7 s with nothing else to show, sent from `wifiBegin()` just
  before the scan. **Senders must include a short `delay()` after `display.putRequest(...)`**: it only queues, and
  the blocking work that follows can otherwise start before the display task has drawn the line (the `FORMATTING`
  sender does the same). The strings live in the generated `src/locale/dsplocale.h`, so a new message needs its
  key added to all 36 `src/locale/display/*.json` files and that header regenerated; measured cost of one new key
  across the 36 locales is **~5 KB of flash**, which is the number to weigh before adding one.
  **`BOOTVSPATCH` / `BOOTVERSION` are the pair that is deliberately NOT in the locale tables**: the cue sets the
  line to the literal `"VS1053"` (a chip name needs no translation, and the cue is only ever sent from a VS1053
  build, so a locale key would still have cost its ~5 KB in every other build), and `BOOTVERSION` puts
  `RADIOVERSION` up. `_bootScreen()` starts the line EMPTY, so the version appears exactly once - `setup()` queues
  `BOOTVERSION` immediately after `player.init()` returns, which is past the reset, the chip query, the patch, the
  audio-task start and the first balance/tone/volume writes. `Player::init()` queues the cue under
  `if (VS_PATCH_ENABLE)` inside its VS1053 branch, just before `ResetChip()`/`begin()`. **The restore has to stay
  on the far side of `player.init()`, never beside `loadUserCode()`**: "patch applied" is logged inside `begin()`,
  before the writes that can strand a wedged chip, and the `done` line at the end of `player.init()` is what a
  panel showing `VS1053` is the counterpart of. The cue's paint window is `ResetChip()`'s own `delay(30)` +
  `delay(100)` and `begin()`'s `delay(170)` - no delay was added for it. **Why it earns a request at all**:
  `loadUserCode()` issues one `write_register` per plugin word and each waits on DREQ with a 50 ms ceiling, so a
  chip that refuses the patch (corrupt patch RAM after a fast power cycle, or a patch applied twice) costs
  `PLUGIN_SIZE` x 50 ms - 8414 words, about seven minutes - which is exactly what a "hung" boot looks like.
- The boot text line (`Display::_bootstring`, built in `Display::_bootScreen()`) is a `ScrollWidget` fed from the
  conf's plain `bootstrConf` `WidgetConfig`, so a string that fits is drawn statically at the conf's align
  (`WA_CENTER` still rules) and a longer one parks at the span's edge and scrolls. Its window and buffer are
  derived in code (`offset = TFT_BORDER`, `width = MAX_WIDTH`, `buffsize = BOOTSTR_LEN` 128), and its **pace comes
  from the panel like every other line's**: `setScrollRole(SCROLL_ROLE_BOOT)` selects `SCROLLDELAY_BOOT` and the
  derived speed and step. The block that used to borrow `apSettConf`'s `startscrolldelay`/`scrolldelta`/`scrolltime`
  field by field is gone with those fields - a boot screen no longer inherits a message line's cadence, because
  there is no per-line cadence to inherit. **`offset` is the one field the conf cannot supply**: it is the span's
  LEFT EDGE, not a margin (`WidgetConfig::offset`), and it is dead in the plain centred widget the conf declares -
  which is why every conf leaves it `0`. It goes live as soon as the line becomes a scroll, so with
  `width = MAX_WIDTH` it must be the border inset; left at `0` the line centred inside `[0, MAX_WIDTH)` and sat
  one `TFT_BORDER` left of the glass (10 px on a 480x320, 8 px on the 320x240/240x240 - a character or two at the
  boot sizes). The OTA/validator label in `Display::_buildPages()` had the same shape (`offset = 0` while keeping
  `apSettConf`'s inset width) and now centres that span on the glass instead.

### One scrolling line at a time: the slot, the round robin and the pace
- **One line scrolls at a time, and a DESTROYED line used to leave that slot dangling.** `dsp.setScrollId()` is a
  single pointer for the whole panel: `ScrollWidget::_calcX()` takes it while a line is mid-scroll and releases it
  on wrap, `setText()` releases it when the line owns it, and `_draw()` returns early while it names someone else.
  `_showDialog()` and `_switchMode()` clear it too, because they swap the page. What was missing is destruction:
  nothing cleared the slot when a `ScrollWidget` was deleted, and `Page::~Page()` deletes the widgets it holds - so
  a page torn down while its line held the slot left the pointer aimed at freed memory, and then EVERY scroll line
  on the panel sat still for the rest of the boot. The boot screens do exactly that: `_start()` removes the logo
  page and `_apScreen()`/`_sdmanScreen()`/`_webUploadScreen()` each remove the page they replace. That is the
  reported "the AP screen's
  two lines do not scroll until a reboot": the boot logo's own line is a `ScrollWidget` as well, its window is
  `MAX_WIDTH`, and on a narrow panel the version string (or a scan-progress string) is wider than that, so it took
  the slot - while on a wide TFT the same string fits, `_doscroll` stays false, and the slot is never taken. The
  deciding test is string-versus-window, NOT the panel family: any panel whose boot line or `apTitleConf` overflows
  its window can do it. Fixed in `~ScrollWidget()`, which releases the slot when it owns it, plus an explicit
  `dsp.setScrollId(NULL)` at each of the three page swaps so the idiom stays visible where `_showDialog()` and
  `_switchMode()` already spell it.
- **The slot is handed out by the page in round-robin, not claimed by whichever line is due first.** `Page::loop()`
  polls every widget with `scrollWanted()` - side-effect free, so it does not refresh the stamp it tests - while
  the slot is free, takes the first one **after the widget served last**, and calls its `scrollTurn()`, which makes
  one step and takes the slot. The owner then keeps stepping in its own `loop()`, which claims nothing: `loop()` is
  now "step if I own it", and only the page hands the slot out. Consequences: no line can take two turns in a row
  while another wants one; the page's widget ORDER no longer decides who scrolls (a title 2 appended late in the
  layout path used to sit after the weather row and was therefore never reached first); and a hold of 0 -
  `SCROLLDELAY_WEATHER` and `SCROLLDELAY_BOOT` in `dspconf.h`, against `SCROLLDELAY` for every other role - no
  longer means "always". `_scrollReady()` folds the gates (`_present`, `_active`, `!_locked`, `_doscroll`,
  textsize) so the poll and the step cannot disagree; `_active` is in it because `_calcX()` claims the slot whether
  or not anything is drawn, so an inactive-but-unlocked line used to be able to own the slot invisibly. This is
  the "the weather line scrolls constantly and title 2 never gets a turn" report.
- **The PACE is the panel's, not a layout's.** `ScrollConfig` is `{ WidgetConfig widget; uint16_t width; }` - the
  retired `scrolldelay`/`scrolldelta`/`scrolltime` were the same numbers in nearly every layout, could only be
  written as literals by the editor, and were the sole control over display bandwidth an author could not see.
  `dspconf.h` owns the pace - `SCROLLPX`, its `sqrt(textsize)` scaling, the width nudge, `SCROLL_DUTY`,
  `SCROLL_PUSH_US_PER_PX` and the five holds - and **its comment block there is the reference for all of them**,
  including why each number is what it is. This file deliberately does not repeat the values: it did once, the copy
  went stale, and the pace is the thing that changes most. What a reader here needs: `SCROLLPX` is a DELIVERED
  speed, and `SCROLL_DUTY` is only a cap on how much of the display task one line may take - it no longer buys
  step resolution, because the step follows elapsed time. All of them are `#ifndef`, so `myoptions.h` still
  overrides everything; `SCROLLTIME` and `SCROLLSTEP_MS` are gone - `options.h` warns once if an override still
  defines either - because **there is no pitch knob**. A line says only WHICH KIND it is - `setScrollRole()`, called
  at each construction in `display.cpp` (the screensaver line is `SCROLL_ROLE_WEATHER` at 75%, which is exact now
  instead of a delta truncation) - and `init()` derives the rest.
  - **The size term is the square root of the cell; the reasoning is in `dspconf.h`.** `_applyPace()` computes
    `100 * sqrt(ts)` exactly, by integer search - no table, no `sqrtf`.
  - **The pace is paid by ELAPSED TIME, so the frame rate cannot change the speed.** `_calcX()` keeps `_acc`
    (pixels owed, x1000) and charges it `speed x the real ms since _lastPaintMs`; one paint moves however many
    WHOLE pixels that owes, capped at one character cell (`_stepMax`) so a genuine stall is a pause rather than a
    jump. `_applyPace()` derives only `_speedPxS`, `_paintFloorMs` (the duty share of the measured push cost - the
    shortest gap between two pushes) and `_stepMax`; `_measureStep()` still replaces the cost estimate with the
    measured mean after four steps. A sweep OPENS with one pixel on purpose: a paint that owes nothing yet hands
    the slot back and would never start the line. `scrollWanted()`/`loop()` gate on the hold while parked and on
    `_paintFloorMs` while moving, both through `_scrolldelay`, so the accumulator's stamp is never consumed by a
    delay test.
  - **The design this replaced**: the pitch used to be an interval (`pitch = ceil(1000 * step / speed)`) and the
    widget could only act on a display-task pass, so the DELIVERED interval was `ceil(pitch / pass) x pass` - a
    40 ms pass delivered half to a quarter of `SCROLLPX`, the reported "the scroll speed varies and AUDIO_RISK
    changes it". Dropping frames now costs smoothness alone. The step dithers by one pixel (2, 3, 3, 2) rather
    than alternating with zero; that dither is the one thing to judge on real panels. The older note that "a
    perfect scroll is impossible here, do not chase it" was about a constant step on a fixed pass and no longer
    applies.
  - **The duty test mixes units, which is where it went wrong twice**: the cost is MICROseconds, so the shortest
    admissible gap is `costUs * 100 / (SCROLL_DUTY * 1000)` - without that 1000 a ~2 ms monochrome step asked for a
    2.2 s gap and the cap turned the step into `speed x 1 s`. The second slip was a stray `/10000` where the scale
    `(textsize+8)^2` is ALREADY a percentage, so `60 * 81 / 10000` floored every size to 0 and the `: 1` guard made
    it 1 px/s. Three units meet in `_applyPace()` (px/s, ms, us); each is named at the line it is used on.
  - **One pixel per paint, and no chasing.** `_acc` holds the owed distance and a paint moves exactly one pixel; a
    pass that owes more means the display was busy, and the surplus is dropped rather than repaid. A marquee has no
    external time reference - its wrap point is its own - so a stall that costs a little speed is invisible, while
    a paint that jumps 4 px to catch up is what reads as steppy. The sub-pixel fraction in `_acc` is kept, which is
    what turns 10 ms passes owing 0.41 px into 41 px/s. Attainable speed is the paint rate (~100/s at
    `DSP_TASK_DELAY` 10), far above the fastest shipped line (42 px/s), so only an extreme `SCROLLPX` override
    would notice, by the text running slower than asked rather than by jumping.
  - **Reading `Widgets.pace` when someone reports a steppy line.** One line per 5 s of MOVING time:
    `role=0 41px/s of 41px/s, 205 paints (40.9/s), step 1..1 (0 late, 0px behind) age 49ms mean 1.0, floor 6ms`.
    Delivered px/s beside the COMMANDED `_speedPxS` answers "is it behind?" on its own; `late` counts passes that
    were owed more than a pixel and `Npx behind` totals the distance the display cost us. `step` can only ever be
    1.
    - delivered == commanded, `0 late`, and `floor` well below `1000 / paints/s`: the pacing did its job, so a
      steppy line is the panel's push time or the panel, not this code.
    - `Npx behind` climbing with `age` in the hundreds of ms: the display task is being held. On the ILI9488 that
      is usually an SD transaction on the shared SPI bus, and `[Push] scroll slow ... addr N us` names the wait.
    - delivered below commanded with `0 late`: impossible unless a stamp is stale on another path.
    - `floor` close to `1000 / paints/s`: the duty budget is binding. With one-pixel steps it can no longer make a
      step larger, only less frequent, so it costs speed instead of smoothness - `SCROLL_DUTY` is the knob.
    - `paints/s x mean` disagreeing with delivered px/s: a stamp is stale on another path, not a pacing fault.
- **The window string was one character too short, which popped whole characters in at one edge.** Reported as
  "fontsize 3 draws no partial glyphs, while 2 and 4 do", with the maple separator arriving in two chunks. It was
  never a rendering fault, and four candidates were withdrawn by measurement before the arithmetic gave it away:
  quantisation (the step is fine - the row was run at `SCROLLPX 28`, one display pixel per step, and the symptom
  survived), the block clip (a `textsize`-wide block shaved at the window edge leaves exactly the columns a
  per-pixel test would, and `Adafruit_GFX::writeFillRect()` calls the VIRTUAL `fillRect()`, which `psFrameBuffer`
  overrides with its buffer writer, so the scaled path never bypassed the framebuffer), the missing partial itself
  (`psFrameBuffer::columnInk(x)` reported a non-zero range on every character), and the framebuffer (a
  `SCROLL_NO_FB` bisect forced the row down `dsp` + `setClipping` and fontsize 3 was still wrong there). A glyph
  sits at `cur + i*cell` with `cur` running 0 down to `-(cell-1)`, so it can be partly visible while
  `i < (width - cur)/cell`, which reaches `width/cell + 1`; the code kept only `width/cell + 1` characters, one
  short. The LAST kept glyph therefore always showed exactly `width % charWidth` pixels of itself - a constant
  that does not depend on `cur` - so it appeared that many columns wide on the frame it first showed, and the rest
  slid in normally. On a 460-px room that overhang is 4 px at cells of 6, 12 and 24 px but **10 px at the
  fontsize-3 cell of 18 px**, and minus the font's blank left bearing it leaves four columns of ink popping at
  once. The fix is one character more: `_maxVis()` is `width/charWidth + 2` and `_winBytes()` sizes the string as
  `_maxVis()*4 + 1`, used by `_draw()` and `setText()` on both the framebuffer and `dsp` paths. The probe set that
  found it (`[SCROLL]`, `[PAINT]`, `columnInk()`, `left()`/`top()`) has been removed. The five scroll cells are
  also gone from `conf_index.h`, so the editor page draws no such boxes (it is generic over `f.cells`) and the
  device parser - which walks the CELL LIST, not the document's keys - ignores them in an old slot file;
  `trim_scroll_conf()` in `conf_tool.py` drops them from a `.h` or a layout document on import.

### ProgressWidget, the boot screen's dots
- `ProgressWidget` is the boot screen's animated dots line, with exactly one instantiation (`Display::_bootScreen()`),
  so its behaviour is the boot screen's. The line is `speaker + runway + boot glyph`, hard against both glyphs, and
  `ProgressConfig` is `{ frame interval ms, line character width, blob elements }` - every conf carries that header
  above the field, and `conf_tool.py` emits it for generated confs. `width` is the **whole line budget in
  characters**: `init()` derives the runway as `width - 2`, counting each glyph as **one character regardless of
  its byte length** (the SD pair renders one column wider than the rest, which is invisible on a single row of
  pixels).
- **There are two paint paths, and that split is what keeps a TFT flicker-free**: `_draw()` is the full paint -
  speaker, the runway with the blob where it belongs, boot glyph - reached only from activation, layout changes
  and screensaver restarts, so the two static glyphs are drawn once and then never touched; `_progress()` is the
  animation, and it paints **only the cells that differ from the previous frame**, at most two of them (the cell
  the blob left, the cell it entered), against a whole-line erase plus fourteen glyph writes in the single-path
  version. `_fieldX` records the field's x origin at the last full paint, and `_painted` guards the first tick so a
  delta can never be painted against a picture the widget did not put on the panel; both paths place column `c` at
  `_realLeft() + (frameChars + c) * _charWidth`, which is why a full paint cannot shift the dots.
- **The blob can be a second colour**: `_dotColor` starts as the widget's own `fgcolor`, and `setDotColor()` may
  replace it - the boot screen passes `BOOT_DOT_COLOR` (`dspcolors.h`, guarded and defaulting to `BOOT_PRG_COLOR`,
  so the line stays one colour unless a build asks otherwise). `_dotCell()` inks the blob with it, and `_draw()` -
  which printed the whole line in `_fgcolor` through `TextWidget::_draw()` - re-inks just the blob's cells
  afterwards, only when the two colours differ and at most `barwidth` cells. The two frame glyphs never take part,
  and erasing a cell is a `fillRect()` in `_bgcolor`, so it is colour-free. On a 1-bit panel both values collapse
  to the same lit pixel; on SSD1322/SSD1327 the second has to be a driver-palette value.
- The reason for the split is the panel rather than the animation: an SH1106 is a framebuffer whose refresh hides
  an erase, while an ILI9488 shows every write, so the same code flickers on one and not the other. The blob grows
  in at the speaker, slides right one column per frame and has its head eaten at the far end, which is what makes
  the dots read as vanishing into the boot glyph; the cycle is `runway + blob` frames (the 128x64 OLED conf's
  `{ 90, 14, 4 }` is a twelve-column runway and sixteen frames, 1.44 s), and the character count is identical on
  every frame so the centred position never moves. A blob at or above the runway never reaches the sliding phase -
  it just grows and snaps back.
- **The blob element is an icon codepoint, `\026` (VOL_75) from `icons.h`, not a font glyph**: that is what makes it
  line up, because icon codepoints all share the same seven-row grid as the speaker and the boot glyph, whereas a
  font bullet carries its own vertical metrics and sits off centre between them.
- **The text buffer is sized in BYTES rather than characters, for a reason worth keeping**: with the earlier
  two-byte U+00B7 dot, a character-count buffer truncated the line mid-dot, a dangling `0xC2` made the renderer
  take the terminator as its second byte and draw past the NUL (a glyph no font knows), and the changed character
  count moved the centred x every frame. `_buffsize` is `frame bytes + runway + one extra byte per blob element +
  1`, which reduces to `frame bytes + runway + 1` while the element stays one byte. Nothing here uses
  `Widget::_width`, which `Widget::init()` zeroes and `moveTo()` rewrites - sizing from that drew a completely
  blank line. `_scrolldelay` is set in `init()`; it was previously never initialised.

### SliderWidget
- `SliderWidget` (both bars) paints only the sliver a level change occupies and sends nothing at all when the
  mapped width is unchanged: the buffer bar is re-sent every 2 s by the DSPRSSI tick, and an identical full-inner
  repaint there is a visible blink on a panel that shows every write. The full inner repaint is kept for a box
  whose content is unknown - `init()`, `_reset()` (a hide), or a show that did not draw - which is the stale-pixel
  case.

### Display driver files (`src/displays/display*.h/.cpp`)
- Same pattern each: init hardware; draw primitives/text/pages; sleep/wake/flip/invert where supported.
- `flip()` maps `config.store.flipscreen` to `setRotation(...)`. Rotation values follow the Adafruit GFX convention
  (0=0 deg, 1=90, 2=180, 3=270) relative to each controller's native orientation. `ROTATE_90` (optional, for square
  panels) is applied only when `DSP_WIDTH==DSP_HEIGHT` and adds 90 deg to that controller's normal base rotation.
- Files: `displayST7735*`, `displayST7789*`, `displayST7796*`, `displayILI9341*`, `displayILI9488*`,
  `displayILI9225*`, `displaySSD1306*`, `displaySSD1305*`, `displaySH1106*`, `displaySSD1327*`, `displaySSD1322*`,
  `displayGC9A01A*`, `displayGC9106*`, `displayNV3007*`.

### Display config files (`src/displays/conf/*.h`)
- Mostly widget coordinates/sizing/visibility for each panel class - layout maps rather than logic.
- Consolidated canonical conf files route multiple models by panel type/dimensions: `displayOLED128x64conf.h`
  (SH1106/SH1107/SSD1305/SSD1306 128x64), `displayTFT480x320conf.h` (ILI9488/ST7796),
  `displayTFT320x240conf.h` (ILI9341/ST7789). They are deduplicated masters without per-model `#if DSP_MODEL...`
  branches; model-specific legacy deltas are gone in favour of one shared layout baseline per family.
- Display driver headers include conf files directly; the custom fallback include blocks using
  `__has_include("conf/*_custom.h")` were removed.
- `metaBGConf` / `metaBGConfInv` - runtime-switchable station-name background (full bar vs thin line on TFT; bar vs
  no-bar on OLED), controlled by `config.store.inverttitle`. OLED configs: `metaBGConf` may be `{ }` (normal mode
  no bar) and `metaBGConfInv` has the bar; `conf_tool.py` auto-swaps when importing into OLED targets.
- All conf files must define every `WidgetConfig` / `FillConfig` / `ScrollConfig` / `ProgressConfig` /
  `VUBandsConfig` / `MoveConfig` field that `display.cpp` references - nothing is optional at link time. Disabling a
  feature is done by zeroing the relevant struct (e.g. `height=0`, `buffsize=0`, `dimension=0`); `display.cpp`
  checks those sentinel values at runtime and skips the widget. This eliminated the old `HIDE_*` compile-time macro
  system entirely.

### Display tools
- `tools/pretext.h` / `pretext.cpp` - `preText()` font-aware text resolver (keep / fold / replace), `allCaps()`,
  `foldToBase()`, `glyphAvailable()`, `utf8_strlen()`, `utf8_offset()`.
- `tools/dspstats.h` - Core Monitor counters (`cmGlyphCount`, `cmPreTextCalls`, `cmPreTextHits`, `cmFillCount`,
  `cmPushCount`, `cmDspCore`) with increment helpers that vanish unless `CORE_MONITOR` is defined. Definitions live
  in `core/display.cpp`; the fields are printed and documented under CORE_MONITOR.
- `tools/gen_fold_table.py` -> `pretext_fold.h` - generator for the stepping tables, plus the generated header
  (3,624 entries, 14,496 bytes, emitted in two halves so supplementary keys still fit 4-byte entries). `--stats`
  reports coverage per Unicode block.
- `tools/commongfx.h`, `tools/psframebuffer.h` - the two `_writeGlyph` implementations (see
  `display-fonts-and-rendering.md`).
- `tools/oledcolorfix.h` - OLED monochrome colour initialisation. `DSP_INVERT_TITLE` ifdef removed; the palette no
  longer carries `metafill`/`plcurrentfill` (the meta band takes `metabg`, the rule under an inverted meta takes
  `line`, the playlist highlight takes `plcurrentbg`).
- The old `utf8To.*`, `utf8_common.*`, `utf8Latin.*` and `utf8Cyrillic.*` files are **gone** (replaced by the
  Unicode GFXfont pipeline); `localization-guide.md` still described them as "retained for reference".
