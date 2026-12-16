> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## VU Widget Rendering (TFT vs OLED, and the runtime style)

### Dispatcher, buffers and blit
- `VuWidget` lives in **`src/displays/widgets/widget_vu.h` / `widget_vu.cpp`**, compiled for every display.
  `widget_vu.h` includes `widgets.h`; **`widgets.h` must not include `widget_vu.h`** (the include cycle) -
  `display.cpp` includes it explicitly.
- `_draw()` is a **dispatcher**: it resolves the area once into `_len`/`_thk`/`_cw`/`_ch`, calls `_levels()`,
  fills the whole area with the background, then switches on `config.store.vustyle` and blits once at the end.
  The styles are `vuStyle_e` from `widgetsconfig.h` - **seven of them**: Bars (0), Digital LED (1), History (2),
  Spectrum Reflect (3), Waveform (4), Lissajous (5), Spectrum Mirror (6). The ids are persisted in
  `config.store.vustyle` and are the keys in `/visuals.json`, so they must never be renumbered (Spectrum Mirror is
  id 6 rather than 4 for that reason; `/visuals.json` lists it beside Spectrum Reflect).
- `_fillLocal()` is the only helper that knows the pixel surface:

| | TFT (`DSP_TFT`) | OLED (`DSP_OLED`) |
|---|---|---|
| Buffer | `Canvas *_canvas`, 16-bit (`GFXcanvas16`) | none - the driver owns the framebuffer |
| `init()` | allocates the canvas | no allocation |
| Fills | `_canvas->fillRect` at widget-local coords | `dsp.fillRect` at `_config.left/top` + local coords |
| Transfer | one `startWrite`/`setAddrWindow`/`writePixels`/`endWrite` | none - `DspCore::loop()` calls `display()` |

- The shared box fill in `_draw()` is the clear for **every** style, including the tail-clear bar family: every
  fill and `_clear()` stops at `len`, so the final (clamped) segment is only clean because the box was cleared
  first. Do not reintroduce `drawRGBBitmap` here - the manual blit is deliberate.
- **The bar family is a full wipe plus a full repaint, and that is deliberate.** A brief incremental path (a band
  between the old and new tip with a dirty-rectangle blit) was removed because its correctness rested on `_prev*`
  state describing the canvas exactly, and it kept leaving leftovers in the vspace gaps and the inter-channel
  strip. `_draw()` wipes the whole box for every style unconditionally, `_blit()` always sends the whole box;
  `_prevMeas*`/`_prevPk*`/`_prevStyle`/`_prevVupeak`, `_selfErasing()` and `Widget::_invalidate()` are gone. Do
  not reintroduce a partial blit without the wipe it depends on.

### Bars, the screensaver box and snapping
- **The bar family's shape is two macros** - `VU_BAR_PERCENT` (20) and `VU_BAR_GAP_PERCENT` (10), at the top of
  `resolveScreensaverBox()` in `widget_vu.cpp`, read as percentages of the content height. Each channel is one
  `VU_BAR_PERCENT`, the gap between them is `VU_BAR_GAP_PERCENT`, the remainder is placement split evenly above
  and below by the centring (shipped shape `25 + 20 + 10 + 20 + 25`). Both Bars and Digital LED use this path
  (`case VU_STYLE_DIGITAL_LED: _drawBars(true);`). Above the pixel budget the bar and gap scale by one factor.
  **The gap row is inside the budget**: the box is `2 * barH + gapH` tall (`hmax = budget / w` caps the sum) and
  the canvas is allocated at that full height (`_ch = _bands.width * 2 + _bands.space`), so the empty row costs
  exactly as much PSRAM as a bar row; the margins outside the box are not counted.
- **The screensaver's meter honours `TFT_BORDER`, taken ONCE**: `resolveScreensaverBox()` computes `in =
  TFT_BORDER` (0 where the panel is no wider than two borders) and `w = areaW - 2*in` at the top, and every style
  works against `w` - the bar family returns `box.w = w, box.left = in`, everything else is placed at
  `in + (w - box.w)/2`. The budget is divided by `w` rather than the panel's width because the inset is width the
  canvas no longer occupies. Wherever the budget engages, placement is arithmetically the old one, so only what
  used to be flush to the glass moved. The HEIGHT is never inset - the content area already excludes the info
  line's strip. `vuResolveBox()` is untouched: the player page's box is the layout's own.
- **The bar family has its own pixel ALLOWANCE.** `BARS_ALLOWANCE` (0.75 on TFT, 1 on OLED, beside
  `VU_BAR_PERCENT`/`VU_BAR_GAP_PERCENT`) scales the budget for those two styles before the height cap
  (`hmax = barBudget / w`); `budget` itself is untouched, so Lissajous and the trace styles keep the whole
  rectangle. It is a FRAME-RATE control: two full-width rows cost a full-canvas erase plus full blit every frame,
  so the box *area* is the frame cost - on the 480x360 the 0.75 allowance takes the box from 460x85 (39,100 px,
  ~41 ms, ~8 FPS) to 460x61 (28,060 px, ~30 ms, ~11 FPS).
- **The screensaver's segment GAP and COUNT are its own and PER STYLE**, decided in `initScreensaver()` on the
  copy of `bandsConf` it makes; the shared `_drawBars()` loop then draws them unchanged (the exact-tiling painter
  and its `_ssTiling` flag were removed). `VU_STYLE_BARS` gets `max(layoutBands.vspace, 1 x vuPeakThickness(box.w))`
  (gap equal to the marker, which then fills a gap) and a **square-or-taller** block (`thk >= w`), while
  `VU_STYLE_DIGITAL_LED` gets `2 x` and **1:1.5-or-taller** (`2*thk >= 3*w`). `vuPeakThickness()` is
  `ceil(len * VU_PEAK_THICKNESS_MILLI/1000)`, shared with the marker. The count comes from `ssSegmentCount(...)`:
  start at the layout's `perheight`, add 2 segments at a time, stop at the first count meeting the style's ratio
  or at the **hard cap of 16**. Only "shape met" or "cap" ends the walk; the walk only ever makes blocks
  SHORTER, so a panel already yielding tall enough blocks keeps its count.
- **Because the count rarely divides the span, the AXIS is snapped down to an exact multiple of it**:
  `axis = per * (box.w / per)` becomes `bands.height` and the box's left edge moves by `(box.w - axis) / 2`, so
  `step` is exactly the pitch `ssSegmentCount()` judged and `_drawBars()`'s trailing clamp cannot fire there. The
  pixels given up are fewer than `per` and return as equal background at both ends of a still-centred box. This
  replaced an exact tiling that shortened the two tip segments and drew the last one without its trailing gap.
- **The PLAYER page's bars use the same rule from the other end**: `_draw()` snaps `_len` itself to
  `per * (_len / per)` for the bar family only, right after `_cw`/`_ch` are resolved and BEFORE `_levels()`, so
  one snapped axis serves measurement, erase strips, LED snap and markers. `_cw`/`_ch` stay at the band's full
  size, so the box, canvas and blit do not move and the leftover columns are never painted. The **boombox** splits
  it instead: its two strips read middle-out FROM the box's two ends and its clears/markers are anchored there,
  so `_draw()` also resolves `_b0`/`_b1`, the strip origins, as `_cw - 2*_len - space` halved into an equal margin
  at each outer edge. The trace styles are excluded - their axis is a time or frequency span. Keep the two rules
  in step: the screensaver snaps a copy of `bandsConf`, the player page snaps `_len`.

### Levels, reference and sample styles
- **What the meter draws is `dimension * vuLeft / vuThreshold`** - the live reading as a fraction of the meter's
  REFERENCE - and `get_VUlevel()` returns the length CLEARED from each bar, 8 bits a channel, so **0 means "nothing
  cleared", i.e. a FULL bar**, and `dimension` means empty.
  - **"Nothing to show" answers EMPTY, not 0.** `config.vuThreshold` is zeroed by `Config::setTitle()` on every
    title change and by `_play()` on every start; returning 0 lit both bars to maximum at every track boundary.
    Both libraries return `(dimension << 8) | dimension` when the source is not wanted, and clamp the reference to
    1 (it is also `map()`'s divisor) so silence maps to `dimension`.
  - **The reference releases in real time**: `Config::vuRefTrack(left, right)` in `config.h` raises `vuThreshold`
    to the reading at once, then falls by `VU_REF_DECAY_PCT` every `VU_REF_DECAY_MS` (6% per 250 ms, ~22%/s, a
    2.8 s half-life), never below the live reading. One implementation, called by both `computeVUlevel()`s.
  - **The interface is 8 bits a channel, so `dimension` cannot exceed 255.** `_levels()` asks for 255 units and
    scales to the bar's own length (1.8 px a step on the 460 px screensaver bar); passing `len` directly broke
    every bar longer than 255 px. Both sample styles' display gain is `256 / vuThreshold`.
- **Two kinds of layout, one drawing rule.** The **bar family** (styles 0-1) draws two strips where `bandsConf`
  says they are, so the orientation (`vuConf.align`) and the boombox bit (`bb`, which is `align == WA_CENTER`)
  matter to it. **Every other style** (2-6) draws into one area, `_cw` x `_ch`: time or frequency runs along its
  **width** and the two channels split its **height** - except Spectrum Mirror, which splits its **width** - with
  `bb` never consulted there. Nothing transposes: the OLED, the rotated TFT box, the portrait TFT box and the
  BoomBox ribbon get the same picture. `_rotate` is read in `_draw()` only to size the area: `_cw =
  bandsConf.height` with `_ch = bandsConf.width * 2 + bandsConf.space`, else the other way round.
- **The sample styles need audio the VS1053 does not have.** `player.getWaveform(int16_t* out, uint16_t n)`
  returns `n` interleaved L/R pairs (oldest first) and `player.getSpectrum(uint8_t* bands, uint8_t n)` returns
  `2 * n` band values in 0..255 (L's bands then R's), or `false` when there is nothing to give. On I2S the audio
  task keeps a `VU_CAPTURE_SAMPLES` (512) rolling window, rotated into a published copy on the `f_vu` tick with a
  sequence counter around the copy; a reader that sees the sequence move drops the frame. On the VS1053 both
  methods are stubs returning `false`, which is why the spectrum there is synthesised from the level in the
  widget. The transform only exists where it is used: `getSpectrum()` is dead code on a VS1053 build, so the
  linker drops its twiddle table, Hann table and FFT scratch.
- **The spectrum's scale is two factors that are easy to lose.** `getSpectrum()` returns 0..255 where 255 is a
  full-height bar, as `sqrt(mean power) * (2/N) * (2/32768) * gain`. The first two are the transform's
  normalisation; the third takes the int16 range to 0..1 and gives back the Hann window's 0.5 coherent gain; and
  `gain` is **the meter's reference**, `clamp(256 / config.vuThreshold, 1, 32)`, so the loudest content the level
  meter has seen sits at full scale. Dropping the `2/32768` pins every band at 255. The dB window is
  `VU_SPECTRUM_DB_FLOOR` (60) in `options.h`. The result is **held**: a band rises at once and falls over
  `VU_SPECTRUM_FALL_MS` (400), because one 512-sample window is a noisy estimate. A dropped seqlock frame
  (measured ~7% of frames, ~1.8 a second) now repeats the held frame instead of reporting `false` - which a
  painter reads as "no transform" and answers by switching to its SIMULATED source for one refresh; the strict
  check is what the waveform needs, where a spliced window is visible.
- **Spectrum and trace layout details**: the inter-bar gap is `VU_SPECTRUM_SPACE_PX`, never `bandsConf.space`
  (that separates the two meter strips). Because `barW` is floored, the bar block is centred - under the baseline
  in stacked Spectrum, and inside each half in Spectrum Mirror, which reserves `th + 2` px more at the divider so
  the line gets daylight on both sides. The Lissajous joins each sample pair to the previous with a stepped line
  (one fill per pixel of the longer axis), because isolated dots read as a scatter.
- **The sample styles use the same reference**: `_waveGain()` is `65536 / config.vuThreshold` in 8.8 fixed point
  (256 = unity, clamped to 0.25x..32x), applied to the waveform's amplitude and the Lissajous's X and Y, with the
  hot colouring measured *after* it. An uncalibrated meter (threshold 0) maps to unity. The Lissajous hot test is
  proportional on whichever axis the beam is furthest out on.
- **The `[PSRAM]` core-monitor line is the memory diagnostic, and its fields are a contract**: `Used / total:
  Framebuffer: X, VU FFT: X, WebUI Cache: X, Audio buffered: X, Contiguous Free: X`. `VU FFT` is `vuPsramBytes`
  (declared in `config.h`, defined in `config.cpp`), written by the audio library's scratch allocator, and reads
  0 until a spectrum frame has been drawn because that allocation is lazy. `Contiguous Free` is
  `heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)`. Add new fields at the end rather than reordering.

### Pacing, history and the draw-cost report
- **Pacing is adaptive, not a fixed divisor**: `VuWidget::loop()` times `_draw()` with `micros()`, smooths the
  cost (`_drawUs`, a quarter of each sample) and sets `interval = max(VU_REFRESH_MS, cost * VU_DUTY_FACTOR)`
  (`options.h`; at the default factor 3 a frame spends at most a third of its interval drawing). `VU_REFRESH_MS`
  is the floor, so the limiter can only slow a style below the rate the audio core publishes levels at.
  `_redrawMs` (the limiter's timestamp) is deliberately **not** `_lastMs` (the fade maths' time base).
  `VU_SAMPLE_REFRESH_DIV` is gone. On TFT the blit is inside `_draw()` and counted; on OLED the panel flush is
  paid afterwards by the display task. **Each sample is clamped at 60 ms (`VU_COST_CLAMP_US`)** before smoothing
  - unclamped, one 234 ms read on a 480x320 pulled the mean to ~69 ms and `interval` to 140 ms (7 FPS until the
  mean recovered); `ScrollWidget::_measureStep()` clamps for the same reason.
- **While the startup services are downloading** the floor is multiplied by `VU_STARTUP_SERVICES_DIV` (4), so
  every style redraws a quarter as often for that window (the updater holds up to three TLS sessions and the
  stream is usually already up). The gate is `startup.servicesBusy()`, set around its downloads: **not**
  `SVC_WILL_RUN`, which also covers the SD-mode park and the 10 s countdown, where the display must stay fast.
- **History is the one style a variable redraw rate breaks**, because its x axis *is* time: `_drawHistory()`
  advances by wall clock, pushing however many columns the elapsed time owes (one per `VU_REFRESH_MS`), keeping
  the sub-tick remainder in `_histMs`, filling a longer gap in one go. It draws **two rects per column, not four**
  - the tick at each level is already inside the fill (switch off) or the joined run (switch on), so only the
  first column needs bare ticks. The waveform and Lissajous plot the whole capture window every frame, so only
  their refresh rate moves.
- **The draw-cost report is the measuring instrument**: with `WIDGET_DEBUG` defined, `loop()` prints every 5 s
  `[VU.Widget] Box 404x7, style 3: 28.1 FPS, draw 1.05ms avg / 2.31ms peak, interval 33ms, 12.0 fills/frame, free
  heap 93000`. `fills/frame` counts `_fillLocal()` and `_drawBand()` calls (not the blit); the members and log are
  behind `#ifdef WIDGET_DEBUG`, so a normal build pays nothing.

### Colours on OLED
- `config.theme.vumax` / `vumin` are set per driver, not via `dspcolors.h`: on 1-bit panels
  (`tools/oledcolorfix.h`) both are `TFT_FG` (one bit cannot express two colours, so level reads from geometry
  alone); `OLED_GREYSCALE` (`core/options.h`, default `false`) selects the driver's grayscale palette (only valid
  for `SSD1322`; support removed from `SSD1327`).
- `dspcolors.h` is deliberately minimal: only `BOOT_PRG_COLOR`, `BOOT_TXT_COLOR`, `BOOT_DOT_COLOR`, `TFT_BG`,
  `TFT_FG`. Panel-specific palettes live with their drivers. `BOOT_DOT_COLOR` is the one macro with an `#ifndef`
  guard: it defaults to `BOOT_PRG_COLOR` and exists so a build can lift the animated blob off the speaker and
  boot glyph beside it (`ProgressWidget::setDotColor()`), the only two-colour boot line the panel supports.

## Screen Rendering Fixes (Session: SH1106 YO_MONO)

### The clock only prints a time the device can stand behind
- `ClockWidget::_printClock()` is the single function that puts the time on the glass, and it has two doors:
  `draw()` (the tick-driven path, also formats through `_getTime()`) and `_draw()`/`forceDraw()`, which the widget
  base class calls from `setActive()` and the layout show/hide helpers - so `Pager::setPage()` and every layout
  change repaint the clock. Gating `Display::_time()` does not cover those; the gate is asked by the two callers
  BEFORE they decide how much to repaint, and stays inside `_printClock()` as the last line of defence. The order
  matters because the decision is one-shot: `draw()` calls `_getTime()`, which spends `_forceflag` on a year change
  and rewrites `_timebuffer`, so a paint refused after that leaves the next one a DELTA paint (seconds and colon
  only, not the time/date/day/divider). `_linesleft` is derived in `_getTimeBounds()` for the same reason - pure
  geometry.
- `clockTrustworthy()` (`utility.cpp`, in `utility.h`) is asked by both callers. With `network.timeinfo` a pure
  cache it asks one thing: has anything set the cache? `network.timeinfo.tm_year + 1900 <= 1901` is the zeroed
  struct (1901 rather than a modern floor, so a device that never syncs can never cross it). **The RTC chip is
  trusted on ANY status, `SDOFFLINE` or not**: a battery-backed chip is expected to know the time at boot and
  holds LOCAL time as plain fields (`RTC::setTime()` writes `tm_hour`/`min`/`sec` into the `DateTime` and
  `doSync()` hands it the local struct), so no timezone is needed to print it. The cost, accepted: a stale chip
  (timezone or DST change while off) shows the old local time until the first sync. There is no RTC-agreement
  test any more: the cache is copied from the system clock whenever it is set.
- **A chip that has STOPPED feeds nothing**: `RTC::getTime()` returns without touching the caller's struct when
  `isRunning()` is false (it used to do `tm_sec++` + `mktime()`, inventing a time). A dead-battery boot therefore
  leaves the cache zeroed and the year test keeps the clock blank.
- **"Is the system clock set" and "what is its local time" are one read**, `systemLocalTime()` (`utility.cpp`):
  the one-year-epoch floor (`now > 31536000`), `time(NULL)` and `localtime_r()`. `refreshClock()` asks it;
  `clockTrustworthy()` no longer does. `localtime()` only becomes local once `configTzTime()` has run (at the
  WiFi-connect event), which governs reading the SYSTEM clock, not printing the chip.
- The first genuine paint needs no help from the gate: `ticks()` (RTC) and `doSync()` (network) request `CLOCK`
  the moment they have something to show, and the first paint the gate allows is a FORCE paint - `_forceflag` is
  only spent by a paint that actually happens, because neither caller reaches `_getTime()` while the gate is shut.

### One producer for `network.timeinfo`: `refreshClock()`
- **`refreshClock()` (`network.cpp`) is the single place `network.timeinfo` is made current and the only place
  `ticks()` queues `CLOCK`.** `network.timeinfo` is a **pure cache** of the most reliable clock available,
  refreshed every tick and never advanced by hand. Authority order: (1) the system clock once SNTP has set it
  (`systemLocalTime()`), read **regardless of `network.status`** because it is disciplined and keeps running
  across a WiFi outage; (2) otherwise the RTC chip when present - the only source across an offline boot;
  (3) otherwise nothing, leaving the cache as it is.
- **The old hand-incremented clock is gone** (`tm_sec++` + `mktime()` in `ticks()`, which drifted and bounced when
  NTP snapped it back, was used while merely offline, and let an inaccurate RTC cell lead the display). **The
  `:01s` RTC-drift check is deleted**: with the cache copied from a set system clock, the cached value and
  `localtime()` can never disagree. The chip is kept in step by `doSync()`'s periodic `rtc.setTime()`.
- A seconds-level skip or repeat during an NTP slew is expected and correct.

### Colon blink, screensaver clock boundaries and NumWidget clearing
- **Colon blink**: the seconds-area `fillRect` is guarded by `if (Clock_GFXfontPtr != NULL)` - its Y-position
  formula (`_top() - _timeheight + _space`) is only correct for special clock fonts; YO_MONO renders at `_top()`
  directly and the fillRect would clear into title rows.
- **Screensaver clock boundaries**: `minTop = max(TFT_BORDER, _clock->timeHeight())` (for framebuffer displays
  `_config.top - _timeheight` must stay >= 0 to avoid clipping above the display); `maxTop = dsp.height() -
  clockH - TFT_BORDER` (the `-clockH` term was missing); movement interval uses `% SCREENSAVERMOVE` (default
  5 s) instead of a hardcoded `% 60`; `ClockWidget::timeHeight()` exposes `_timeheight`.
- **Hiding a framebuffer clock has to push the window**: `psFrameBuffer::clear()` fills the PSRAM buffer only and
  never touches the panel, so `ClockWidget::_clearClock()`'s `PSFBUFFER` branch must `_fb->display()` after it -
  `_clearClock(bool push = true)` is that flag, and only `_printClock()`'s force path passes `false`. Without the
  push, locking a TFT clock wiped its buffer and left the last frame on the panel (the "clock ghost" behind the
  VU, plus the clock's background over the title rows). The erase is deliberately not gated on `painted()` -
  `Widget::lock()` calls `_reset()` first, recreating the buffer and clearing that flag. The erase logs under
  `WIDGET_DEBUG` (tag `Widgets.debug`): window in PANEL coordinates, framebuffer size and `painted()`.
- **Hide the clock BEFORE its neighbours are drawn, or the hide's erase eats them.** `_reinitWidgets()` applies
  the clock's feature lock right after `init()` - `if (_clockHidden()) { _clock->lock(true);
  _clock->setActive(false); } else showByLayout(_clock);` - because `Widget::init()` clears `_locked`, and the
  erase a later hide performs is a background push over the clock's whole window (the band the VU and the moved
  weather line share). Erasing last punched a background rectangle through the weather and nothing repaired it
  (`hideWeatherIfChanged()` returns early for a visible line; `ScrollWidget::setText()` does nothing on an
  unchanged string). `_layoutChange()` still erases on a page that is already drawn and calls `_weather->repaint()`
  for that case. **`repaint()` is virtual, and a `ScrollWidget` overrides it to call its own `_draw()`**:
  `TextWidget::repaint()` reaches `_paint()`, whose erase is unclipped and as wide as `_textwidth` (the whole
  string on a scroll, not the span), so a repaint uncovered the row past its 50 px span through a divider;
  `_draw()` erases only the span while scrolling and clips every print. The SD manager's countdown is a plain
  `TextWidget` where the wide erase is exactly right.
- **The clock's window is offset by `_config.top - _timeheight`, and any trace of it must say so.**
  `_left()`/`_top()` return `0`/`_timeheight` once the canvas is ready and are **buffer** coordinates: a clock
  with `top = 218` and a 70 px cell has its window at y = 148, not the panel top (a log printing only the buffer
  pair hid this).
- **Every mode change used to unlock the clock**: `_switchMode()`'s else-branch (every new mode that is not the
  screensaver) ended with an unconditional `_clock->lock(false)`, but `_reinitWidgets()` and `_layoutChange()` are
  the only sites applying `_clockHidden()` and a mode change goes through neither - so a clock yielding to the VU
  was unlocked by any mode change and painted behind the meter and over the weather. It is
  `lockIfChanged(_clock, _clockHidden())` now, the same one definition the other two sites apply. A widget's
  feature lock belongs to `_clockHidden()`/`vuLive()` and their kin, so every site that changes a lock must apply
  that definition rather than a bare `lock(true)`/`lock(false)`.
- **NumWidget volume-digit clearing**: YO_MONO clear height `realth = _textheight * CHARHEIGHT` (now applies to
  all displays with `Clock_GFXfontPtr == NULL`); special-font clear height `realth = _textHeight() + 1` (actual
  glyph height + 1 px, matching `_clearClock()`).
- **Font directory renamed**: `src/displays/ehfonts/` -> `src/displays/clockfonts/`; `YO_CLASSIC` removed as a
  clock font option (variable-width variant of YO_MONO that broke layout assumptions).

## Screen Rendering Fixes (Session: VU Rotated Layout)

This session is superseded in round 4: `LayoutData::rotateVU` and `LayoutData::boomboxVU` no longer exist - the
VU's orientation is `vuConf.align` (`WA_LEFT` default / `WA_CENTER` boombox / `WA_RIGHT` rotated). The notes below
describe the code as it was when the session landed:

- **New layout flag** `LayoutData::rotateVU` (via `rotateVU_ptr`), treated like `boomboxStyle` (absent = false);
  `VuWidget::_rotate` is read from `rotateVU_ptr` in `init()`.
- **Layout ordering** in `displayTFT480x320conf.h`: `_layoutNames` is `Default`, `Default (VU Rotated)`,
  `BoomBox (VaraiTamas)`; the rotated layout is #2 (`bandsConf = { 32, 130, 4, 2, 10, 3 }`, `.rotateVU = true`).
- **Blit choice**: `_draw()` uses the manual `startWrite()`/`setAddrWindow()`/`writePixels()`/`endWrite()`
  sequence for all three modes; `drawRGBBitmap()` is deliberately not used - the manual path depends only on
  `setAddrWindow`/`writePixels` and issues one bulk transfer rather than one call per scanline. Do not switch it
  back.
- **Direction**: the rotated VU fills left-to-right with `_vumaxcolor` at the right end.
