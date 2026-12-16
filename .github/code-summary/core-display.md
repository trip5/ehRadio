> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## `src/core/display.h` / `display.cpp`

### Screensaver page, line and widgets
- `display.h` declares the Display class and the display mode/change API. The screensaver's two extra widgets are
  `Display::_ssvu` and `Display::_sstext` - the only widgets no layout provides. `_screensaverWidgets()` brings
  them up on **every** entry into `SCREENSAVER`, not once at boot, because the meter's segmentation comes from the
  active layout's `bandsConf` and the info line's size from the first conf that states one (`ssTextSize()`:
  `weatherConf`, then `title1Conf`, then `playlistConf`, then `metaConf`), and the WebUI stays reachable while the
  device is asleep.
- While the meter is up the clock is `lock()`ed (`ClockWidget::draw()` and `_draw()` bail on `_locked`), and
  `_time()` skips its random walk on the same recorded answer: its gate is `config.isScreensaver && !_ssMeterUp`,
  **not** the `screensaverVU` option - so the clock walks whenever it is what the screensaver shows (VU-on with
  nothing playing included) and never while the meter owns the panel.
- `_ssContentH()` is the panel less the line's strip - one text row, plus `ssGap()` (1% of the panel height,
  rounded up) above and `ssBottomGap()` below (`max(ssGap(), TFT_BORDER)`, because the screensaver page keeps the
  bezel border and the line was the last thing that did not) - and is the floor the walking clock is clamped to.
  The gap ABOVE stays proportional on purpose (spacing, not a bezel); a panel whose border is 1 or 2 keeps its old
  strip exactly.
- `_sstext` is created and re-init'd like any other scroll line, so it carries the shared mark at its wrap, and
  `_screensaverLine()` joins the line's parts with that same helper - the two cannot differ. **The line runs at
  three quarters of the weather row's speed**: `_screensaverWidgets()` scales `scrolldelta` by 3/4 where it
  divides exactly (a multiple of 4) and otherwise stretches `scrolltime` by 4/3 - the step is preferred because it
  keeps the finer motion, but the OLEDs' 1 px step (and the TFTs' 2 px) would truncate to 0 or half speed, so
  those take the interval path. Start delay and both buffer sizes are `weatherConf`'s own, unmodified.
- **The line is one state or the other, never both**: while `player.isRunning()` it is the station name and the
  two title halves, with weather deliberately left out (a single-row strip that mixes a forecast into a track name
  pushes the track off it); over silence it is `network.weatherBuf` alone - the same split `ssLineHasText()`
  refuses the strip on. Both transitions rebuild it through `config.setTitle()` -> `NEWTITLE` -> `_title()`.
- **It is centred, and scrolls only when it cannot fit.** `_screensaverWidgets()` gives the strip the player
  page's own box (`offset = TFT_BORDER`, `width = dsp.width() - TFT_BORDER * 2`) and `align = WA_CENTER`, which
  `TextWidget::_realLeft()` already answers for any widget with a span. The inset is what makes it true:
  `ScrollWidget::init()` caps the width at `MAX_WIDTH` (`DSP_WIDTH - 2*TFT_BORDER`), so `offset = 0` with the full
  width would centre the text `TFT_BORDER` left of centre. A line that fits is drawn once and sits still; only a
  wider line scrolls, at the three-quarter speed, and only then does its mark appear at the wrap.
  (`ScrollWidget::setTextLooped()` is gone; the line is composed once and centred. Every other row still calls
  plain `setText()`.)
- **A part the line would only repeat is left out**: an untagged SD file's "station name" IS its filename, and its
  two title halves are that filename cut at the first `" - "`, so `nameRepeatsTitle()` in `display.cpp` re-joins
  the halves and compares them with the name extension-stripped and case-insensitively (one side is a filesystem
  name, the other came through the audio library's tag path) - skipping the meta only when they match. That skip
  is the SCREENSAVER's alone: the player page's meta line still shows it. The partial duplicate
  `handleId3Artist()` creates in SD mode is deliberately not covered.
- **The line's buffer is `COMPOSED_LINE_BUFF`** (`WEATHER_STRING_L + 2`, 514 bytes), passed to `_sstext` twice -
  at construction and again in the `init()` of the else branch, because `init()` re-mallocs both string buffers
  at the size it is given. The weather row takes the same size in the same two places plus its own
  `_layoutChange()` re-init. The default widget buffer is `WIDGET_BUFF_SIZE` (172) and everything used to be 140
  (138 bytes in a `ScrollWidget`), which silently cut both.
- **A track change blanks the info line for one second** (`SS_LINE_HOLD_MS`, 1000 ms). The trigger is `SSHOLD`,
  queued at the TOP of `Player::_play()` - after its guards, before `setDefaults()`, `loadStation()` and the title
  write - and handled in `Display::loop()` under `if (config.isScreensaver)`. It has to be ahead of that write:
  the write is the first thing that repaints the line, and over the gap `player.isRunning()` (the audio engine's
  `m_f_running`, which let go at EOF) is false, so the line would be repainted with the WEATHER. The
  `isScreensaver` gate keeps the request inert wherever the strip does not exist, and excludes a manual skip for
  free (`screenSaverExit()` queues `NEWMODE, PLAYER` first). Without the hold an SD boundary rewrites the line
  two or three times (the visible reset) and flashes the forecast over the gap. `_ssHoldLine()` blanks the widget
  with `setText("")` - the whole span on both draw paths, because `_windowRect()` widens an empty line to the span
  - and sets `_ssHoldUntil`; `_screensaverLine()` refuses on that deadline, so every writer is covered
  (`NEWTITLE`, `NEWWEATHER`, `SHOWWEATHER`, an `SSREBUILD` re-init); `Display::loop()` clears it and repaints
  once. `_switchMode()` clears the deadline in both screensaver branches while `_enterScreensaver()` deliberately
  does not (`SSREBUILD` re-enters through it). The strip keeps its height while blank.
- **The screensaver owns the panel**: `_weatherHidden()` and `_clockHidden()` both answer for
  `config.isScreensaver` before anything else (the WebUI is reachable while asleep; both predicates are consulted
  from `_applyState()`, which runs its lock lines before its `isScreensaver` early return, and from
  `_layoutChange()` via `SHOWVUMETER`). The weather widget belongs to the player page alone and must never be
  drawn over the screensaver - `_screensaverLine()` carries it there. That method is guarded on `_ssStripH()`
  first and the lock second, because a *refused* strip is locked rather than inactive and `ScrollWidget::setText()`
  paints on `_active` alone. The clock's answer while asleep is the recorded `Display::_ssMeterUp`, set by
  `_screensaverWidgets()` on the one path that locks the clock for the meter, so the two cannot disagree (the
  canvas-allocation failure path, where the clock is what the screensaver shows, is what a derived answer gets
  wrong).
- **The clock's POSITION is the walk's too.** `_layoutChange()` skips every `moveBack()`/`applyMove()` on the
  clock while `config.isScreensaver` (`ssOwnsPanel`), because `PSTART`/`PSTOP` arrive during playback as well - an
  SD EOF track change queues `PSTART` from `_play()`, which deliberately stays in the screensaver, and the old
  unconditional `moveBack()` dragged the wandering clock to `clockConf` and parked it (the reported snap on every
  track change). Placing the clock is `_enterScreensaver()`'s and `_screensaverClockTarget()`'s business. `_moved`
  stays true, so the hand-back in `_switchMode(PLAYER)` still restores the conf position.
- **A user action wakes the panel, explicitly.** The screensaver is only ever left by a `NEWMODE, PLAYER`, issued
  from `Controls::screenSaverExit()` (every panel handler runs it first: clears the display queue, restarts the
  countdown, queues the mode) and from `_play()`'s success branch, **but only when `_play()` was not reached from
  the EOF callback**. `Player::_autoAdvancePlay` is re-derived from `autoAdvance` on every `PR_PLAY` (the only
  call site of `_play()`) and gates three things there: `setDspOn(1)` (which calls `display.wakeup()`, lighting a
  **blanked** panel), `resetScreensaverTimers()` (restarting the screensaver and sleep countdowns) and the `NEWMODE,
  PLAYER` above - without the gate an SD playlist woke the panel, exited the screensaver and restarted its timers
  on every track boundary, and a sleep timer could never expire. `autoAdvance` is set nowhere except
  `handleEofMp3()`. The WebUI transport commands (`toggle`, `prev`, `next`, `playstation`/`play`, `start`, `stop`,
  `burl`/`playurl`) call `Controls::screenSaverExit()` from `CommandHandler::exec` too, which covers pause in SD
  mode (it queues `PR_PAUSE` for `_pauseLocal()`/`_resumeLocal()`, neither of which queues a mode change). Volume
  and mute deliberately do not wake; the helper is a no-op once the mode is not a screensaver.
- **The screensaver's background is always black (0), never `config.theme.background`.** The clock, the info line
  and the meter all erase to black while `isScreensaver`; only their *ink* colours come from the theme
  (`config.theme.textss` for the caption, the four VU colours for the meter). The info line background and the
  meter's pass `0` in `_screensaverWidgets()` and `VuWidget::initScreensaver()`.
- `SHOWWEATHER` and `NEWWEATHER` recompose the screensaver rather than the player page while `isScreensaver`:
  `SHOWWEATHER` queues `SSREBUILD` only when the strip's existence changes with the flag (otherwise it refreshes
  only the line, so a toggle costs no panel clear), and `NEWWEATHER` rebuilds when there is no strip yet but
  `_ssStripH()` has become true (nothing playing and no weather cached at entry) and otherwise updates the line.

### Render queue and runtime state switching
- The display owns the render queue + display task + widget/page orchestration; it depends on `config.store` for
  visual toggles, reads `network` time/weather and `player` status, and title changes call
  `rgbled.trackChange()` and `backlightControls.restart()` directly.
- **The render queue cannot refuse a request.** `displayQueue` is 10 slots of `requestParams_t` (two ints: about
  160 B with the FreeRTOS header, internal heap), and `putRequest()` that finds it full waits `DSQ_SEND_DELAY`
  (200 ms) and then **evicts the OLDEST item** (`xQueueReceive` with a 0-tick timeout) to take its place - logged
  with the victim's type and counted in `_evictedRequests`; `_droppedRequests` only counts the case where even
  that failed (unreachable). The oldest is the right victim because everything in the queue is "make the screen
  look like X now": the handlers re-read live state when they run (`_title()` re-reads `config.station.title`,
  `NEWWEATHER` re-reads `weatherBuf`) and the paired ones are last-wins (`PSTART`/`PSTOP` ->
  `_layoutChange(true/false)`, `NEWMODE`, `APPLYSTATE`, `SHOWVUMETER`, `DRAWVOL`). `SDINDEXSTART`/`SDINDEXDONE`
  still wait for room (`DSQ_CRITICAL_WAIT`) rather than queue behind an eviction. This replaced drop-the-newcomer,
  which lost a `NEWTITLE` outright on a saturated queue and left the previous track's title on the panel.
- **`playerQueue` is split by TYPE instead**, because its entries are commands with side effects and an order:
  `PR_CHECKSD`/`PR_VUTONUS` are skipped outright when the queue has one free slot or fewer (idempotent, re-issued
  two seconds later), while `PR_PLAY`/`PR_STOP`/`PR_PREV`/`PR_NEXT`/`PR_TOGGLE`/`PR_VOL`/`PR_BURL` keep trying for
  `PLQ_CRITICAL_WAIT` (500 ms) before giving up.
- **Theme/layout/invert runtime switching**: `_applyState()` is the central state function - loads layout from
  PROGMEM, theme from PROGMEM (TFT only), applies invert (colour swap + `metaBGConf_ptr` switch), reinitializes
  widgets and redraws; called by the `theme`, `layout` and `inverttitle` commands. `_setLayoutPointers()` is the
  30-pointer setup shared by init and runtime paths. `applyLayout()`, `applyTheme()`, `applyInvertTitle()` are
  thin wrappers that set config then call `_applyState()`. `inverttitle` is the runtime boolean
  `config.store.inverttitle` (TFT: swaps `meta`<->`metabg` colours and switches to the `metaBGConfInv` layout;
  OLED: colour swap only) and uses conditional rendering at widget init - no theme mutation.
  `getThemeListJson()`/`getLayoutListJson()` serve dropdown data from PROGMEM `_themeNames[]`/`_layoutNames[]`; on
  a non-TFT build (`!DSP_TFT && !DBGWUI`) the theme list stops at `THEME_BUILTIN_COUNT` (custom slots are display
  themes with no WebUI palette). The `#ifndef HIDE_*` guards were removed from `_reinitWidgets()` and
  `_buildPager()` (runtime null-checks); `_buildPager()` no longer calls `_reinitWidgets()` (`_applyState()`
  handles state), and `_start()` calls `_buildPager()` then `_applyState()`. `DSP_INVERT_TITLE` is eliminated.
- Buffer bar terminology is aligned: `_heapbar` -> `_bufferbar`, `heapbarConf` -> `bufferbarConf`; values come from
  `player.inBufferFilled()` and the visual normalization is `BUFFERBAR_VISUAL_FULL_PERCENT`.
- The battery widget is runtime-guarded (`_battery` null-check at every call site); configs without a battery
  leave `batteryConf` zeroed (height 0) - no compile-time guard.

### Empty confs, meta fill and the number screens
- **Which confs may be empty**: `height == 0` is a valid "none" for `apTitleBGConf` (the boot band, so `{ }` is
  how a panel declines one - `displayOLED128x32conf.h` does) and for the two reference lines `underLineConf` /
  `overLineConf`: **no widget is made for an empty conf**, and `_syncLineRule()` in `display.cpp` can create it
  later when a layout switch brings one in - which is what `Page::addWidgetFirst()` is for, or a lazily created
  under line would be appended and painted over the text it exists to sit beneath. By contrast `metaBGConf`,
  `metaBGConfInv` and `playlBGConf` are allocated unconditionally on purpose: their confs are re-pointed behind
  the widget's back (`_applyMetaInvert()`, and `_plbackground`'s per-mode `setHeight()`), so a zeroed conf there
  is a state rather than an absence. Everywhere else zeros simply draw nothing.
- **The meta fill pair belongs to `LayoutData`; the boot band to `BootData`.** `metaBGConf`/`metaBGConfInv` are
  alternatives selected by *invert title* (`Display::_applyMetaInvert()`), never both, and with **no fallback**:
  an empty `metaBGConfInv` means invert mode draws no bar, which is how a layout declines one. Both are plain
  fills drawn in `config.theme.metabg`, except that when the title is inverted the band uses `config.theme.line`
  instead. The OLED drivers point `line` at a foreground shade (`oledcolorfix.h`, `displaySSD1322.cpp`), so a
  band there reads as a solid block rather than a tint - hence the OLED confs carry a hairline or `{ }` in
  `metaBGConf` and the bar in `metaBGConfInv` (the reverse of a yoRadio conf). `_apScreen()` and `_sdmanScreen()`
  draw `_bootConfig.apTitleBGConf` and ignore *invert title*, so a setup screen is independent of the selected
  layout. `conf_tool.py` normalises an imported pair by height for an OLED target, derives `.apTitleBGConf` from
  it, and asks OLED-or-TFT only when creating a new conf. **`metaBGConf`/`metaBGConfInv` are deliberately absent
  from `BootData` and `apTitleBGConf` absent from `LayoutData`**: same-named fields in both structs would make
  `emit_import_entry()` treat them as boot-only and blank them in every imported layout.
- **The big-number screen is one code path, and it owns the panel while it is up.** `VOL`, `NUMBERS` and
  `SDCHANGE` all draw through `Display::_showNumbers(header, value, fmt, dialogPage)`, which also performs the
  shared-row tidy-up the volume screen has always done: locks and clears the weather (that line shares the bottom
  row with the IP text on several layouts), hides the battery and re-activates the RSSI (the other shared row),
  and repoints the IP line. `dialogPage` selects the variant - true switches to `PG_DIALOG` (the panel wipe leaves
  the number alone with the header on the meta line); false is the volume overlay over the live player page. A
  negative value blanks the number widget, which is how `SDCHANGE` starts before `SDFILEINDEX` delivers a count.
  Checking a layout's number geometry from the volume screen therefore covers all three.
- **`_ownScreen()`** is true for `SDCHANGE`, `NUMBERS` and `VOL` with `volumepage` on, plus the active file
  manager, because a page switch only stops the *page pass* - the clock is drawn directly by
  `_layoutChange()`/`redrawIfVisible()`, and the self-drawing requests write to widgets that live on `PG_PLAYER`,
  so neither obeys the page system. The volume *overlay* is deliberately excluded (it shares a live player page, so
  its title, RSSI and battery keep updating; the row tidy-up keeps the number legible).
- **One request is exempt from that drop, in `_drawsOverOwnScreen()`**: `DRAWVOL` *is* the volume screen's
  content (`_volume()` updates the volume bar, the footer text and the number), so it passes while `VOL` or
  `NUMBERS` is up and stays dropped on the manager and the card-change screen, where the player's volume row would
  paint over them (dropping it for the volume page froze the number and bar for as long as that page was up). The
  predicate is a member function because it has to know which screen is up.
- **The go-to page is the fourth `_showNumbers` screen, and it is a MODE because the way back needs one.**
  `GOTOSAVED` (the display request; the websocket event is `GETGOTO` - distinct names because both enums are
  unscoped) both switches to `GOTO` and draws `_showNumbers(l10n(L10N_LBL_GOTO), slot, "%d", true, GOTO_COUNT)`,
  so a second save while the page is up redraws the number instead of being refused by `_switchMode()`'s
  `newmode == _mode` guard. The mode is not decoration: the page is left by the return ticker, which queues
  `NEWMODE PLAYER`, and that request would be dropped if `_mode` were still `PLAYER` while a dialog page was up -
  leaving the number on screen for good. `_setReturnTickerMs()` is the milliseconds sibling of the seconds-only
  `_setReturnTicker()` that `VOL` calls (`GOTO_SAVED_MS` is 2500). `_ownScreen()` includes `GOTO` (the only guard
  a non-SD build has, since the `_drawsOverOwnScreen()` path is `#ifdef USE_SD`), `DRAWVOL` passes while `GOTO`
  is up, and `_footerMask()` leaves it out, so the page carries the banner and the number with no footer.

### Screen ownership: the file manager, SDCHANGE and the index hold
- **A page switch does not stop a widget drawing itself.** `Pager::setPage()` fills the panel with the background
  and activates one page, stopping the *pager* drawing the others - but a widget asked to draw directly paints
  wherever it is. The SD File Manager exposed it: `enter()` stopped the player, and the stop
  (`PSTOP`/`SHOWVUMETER` -> `_layoutChange()`) re-evaluated `_clockHidden()`, which hid a yielded Big-VU clock only
  while `player.isRunning()` was true; the clock was unlocked and redrawn over the manager's page, then never
  ticked again (`case CLOCK` is gated to `PLAYER`/`SCREENSAVER`).
- **Both the manager and the card-change wait screen are therefore decided in one place**,
  `Display::_ownScreen()` (`_mode == SDCHANGE || filemanager.active()`): `_clockHidden()` and `_weatherHidden()`
  return true while `filemanager.active()`, and `drawsOverOwnScreen()` in `Display::loop()` drops `PSTART`,
  `PSTOP`, `SHOWVUMETER`, `SHOWWEATHER`, `NEWWEATHER`, `NEWTITLE`, `NEWSTATION`, `DRAWVOL`,
  `SHOWBUFFERBAR`, `DSPRSSI`, `DSPBATTERY` and `NEWIP` while it is true. `_switchMode(PLAYER)` calls
  `_layoutChange(player.isRunning())` after its page switch so the dropped state is re-derived from the live
  player on the way back. `_ownScreen()` drives the drop and the hiding of clock and weather because their refresh
  paths are not mode-gated (the title, IP line and RSSI/battery icons have their own paths too), and neither the
  clock nor the weather is advanced outside `PLAYER`/`SCREENSAVER` - a widget left visible would be painted once
  by the page pass and then sit frozen for the whole wait (including the common case where the index is valid and
  no counter ever appears). Leaving the mode redraws the clock in full, because `_layoutChange()` prints it when
  a widget comes back from hidden.
- **A re-index that is not the boot scan owns the panel through a QUEUED hold.** `SDINDEXSTART` / `SDINDEXDONE`
  (`common.h`) bracket it: the File Manager's close-time walk and `SDManager::trySdRemount()` send START *before*
  their `NEWMODE SDCHANGE`, and DONE both clears the flag and performs `_switchMode(PLAYER)` in one display-task
  action. `_switchMode()` refuses every mode except `SDCHANGE` while `_indexHold` is up, naming the refused mode
  in one `[Warning]`. The flag had to live on the display task: an out-of-task flag would still be set when this
  task processed the walk's own final PLAYER request, and the guard would refuse its own exit. This stops the
  scan screen vanishing a split second into a walk - the walk pumps `player.loop()` for its whole duration, so a
  play that finally starts, a `PR_CHECKSD` resume, `WiFiReconnected()` or the `returnPlayer()` ticker can all
  queue a `NEWMODE` in that window, and the counter is only sent while the mode is `SDCHANGE`. Both requests are
  exempt from the queue's drop-on-full rule (they retry for `DSQ_CRITICAL_WAIT`), because a dropped DONE would
  leave every later mode change refused and the controls inert.
- Main responsibilities: initialize the rendering task and widgets; mode switching (`PLAYER`, `VOL`, `STATIONS`,
  `LOST`, `UPDATING`, screensaver); draw station/title/weather/clock/VU/bitrate/playlist; update the progress bar
  during an update; render the battery indicator.
