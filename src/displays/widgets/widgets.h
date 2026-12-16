#ifndef widgets_h
#define widgets_h
#if DSP_MODEL!=DSP_DUMMY
#include "widgetsconfig.h"

#define CHARWIDTH   6
#define CHARHEIGHT  8

// Widget text buffers.  The default is the length of the metadata FIELDS rather than a round number:
// STATION_FIELD_LENGTH is 170 (169 bytes plus its terminator), a TextWidget keeps _buffsize - 1 bytes and a
// ScrollWidget _buffsize - 2, so 172 is what lets a station name, title1 or title2 arrive whole - at 140 a long one
// was silently cut.  The two widgets that are handed COMPOSED strings take their own size instead, the weather row
// and the screensaver's info line, both COMPOSED_LINE_BUFF in display.cpp, because network.weatherBuf is built up to
// 511 bytes.
// Every conf used to carry this as ScrollConfig.buffsize and every one of them wrote 140; that value predates the
// 170-byte fields and is where this one came from.
#define WIDGET_BUFF_SIZE 172

class psFrameBuffer;

class Widget{
  public:
    Widget(){ _active   = false; }
    virtual ~Widget(){}
    virtual void loop(){}
    // The panel has ONE scroll slot (`dsp.setScrollId()`) and only a Page may hand it out - see Page::loop().  A line
    // that scrolls answers both of these; every other widget keeps these defaults, which is what lets the page's poll
    // be a plain virtual call on any widget it holds.  `scrollWanted()` must be free of side effects: it is asked on
    // every pass, on every widget, before one of them is chosen.
    virtual bool scrollWanted() const { return false; }
    virtual void scrollTurn() {}
    virtual void init(WidgetConfig conf, uint16_t fgcolor, uint16_t bgcolor){
      _config = conf;
      _fgcolor  = fgcolor;
      _bgcolor  = bgcolor;
      _width = _backMove.width = 0;
      _backMove.x = _config.offset;
      _backMove.y = _config.top;
      _moved = _locked = false;
    }
    // A number, like the member it writes: callers pass either a WA_* name or a stored cell, and an enum
    // converts to an integer but not the other way round.
    void setAlign(uint8_t align){
      _config.align = align;
    }
    // _present = the active layout provides this widget, set only by hideByLayout()/showByLayout(). It outranks
    // _active, which Pager::setPage() re-activates on every mode change.
    void setActive(bool act, bool clr=false) { if(act && !_present) return; _active = act; if(_active && !_locked) _draw(); if(clr && !_locked) _clear(); }
    // Locking is always allowed; unlocking a widget the layout dropped is not. Once absent, nothing but
    // showByLayout() can make it draw again.
    void lock(bool lck=true) { if(!lck && !_present) return; _locked = lck; if(_locked) _reset(); if(_locked && _active) _clear();  }
    void unlock() { if(_present) _locked = false; }
    bool locked() { return _locked; }
    // The other half of the pair hideWeatherIfChanged() sets: a page switch re-activates every widget without
    // touching the lock, so the two can disagree and the hide has to be able to see that.
    bool isActive() { return _active; }
    void setPresent(bool p) { _present = p; }
    bool present() { return _present; }
    void moveTo(MoveConfig mv){
      // Defensive only.  A negative width was the retired `-1` spelling ("keep the conf position"), and a
      // conf that still carries one must stay inert rather than jump to (0, 0).  Never make width
      // unsigned: a stale -1 would become a 65535 px span at the assignment below.
      if(mv.width<0) return;
      // Already there: nothing to erase and nothing to draw.  applyMove() compares a MOVE against the
      // conf position, not against where the widget IS, so a path that applies the same MOVE twice (the
      // screensaver exit does, before and after the page switch) would otherwise re-clear over the page
      // that was just painted.  A width of 0 means "keep the width", so only a MOVE carrying one can
      // change it.
      if(mv.x == _config.offset && mv.y == _config.top
         && (mv.width == 0 || mv.width == _width)) return;
      _moved = true;
      if(_active && !_locked) _clear();
      _config.offset = mv.x;
      _config.top = mv.y;
      if(mv.width>0) _width = mv.width;
      _reset();
      _draw();
    }
    // The geometry half of moveTo() with none of the panel work.  The screensaver uses it to place the
    // clock inside its walk area BEFORE the page is painted: the page's own activation then draws it in
    // the widget order that puts the info line and the meter over it, instead of moveTo() painting the
    // clock once on the outgoing page and again before its neighbours.
    void moveToQuiet(MoveConfig mv){
      if(mv.width<0) return;
      _moved = true;
      _config.offset = mv.x;
      _config.top = mv.y;
      if(mv.width>0) _width = mv.width;
      _reset();
    }
    // Would this MOVE change anything?  A conf spells "this state does not move this line" as the conf's OWN
    // position, because an ALL-ZERO move means something else: it is how a state HIDES its line
    // (_weatherHidden()'s yieldsToVU/yieldsNoVU, mirroring applyMove()'s moveZeroed() guard).  Repainting a move
    // that changes nothing is a visible flicker - the erase and the redraw are two passes over the panel and the
    // gap between them is a background-coloured tear across the line's span, which is the reported "line torn
    // through the row" on every start and stop of the stream.  A width of 0 in a move means "keep the width", so
    // only a move that carries one can change it.
    bool moveIsNoop(const MoveConfig& mv) const {
      return mv.x == _backMove.x && mv.y == _backMove.y
             && (mv.width <= 0 || mv.width == _backMove.width);
    }
    // The same question about where the widget IS rather than where it is being sent: the way back has nothing to
    // do once the line is already at the conf's position.
    bool atBackPosition() const {
      return _config.offset == _backMove.x && _config.top == _backMove.y
             && (int16_t)_width == _backMove.width;
    }
    void moveBack(){
      if(!_moved) return;
      // Already home: nothing to restore, so nothing to erase and nothing to draw.
      if(atBackPosition()) { _moved = false; return; }
      if(_active && !_locked) _clear();
      _config.offset = _backMove.x;
      _config.top = _backMove.y;
      _width = _backMove.width;
      _moved = false;
      _reset();
      _draw();
    }
  protected:
    bool _active, _moved, _locked;
    bool _present = true;   // false when the active layout does not provide this widget
    uint16_t _fgcolor, _bgcolor, _width;
    WidgetConfig _config;
    MoveConfig _backMove;
    virtual void _draw() {}
    virtual void _clear() {}
    virtual void _reset() {}
};

class TextWidget: public Widget {
  public:
    TextWidget() {}
    TextWidget(WidgetConfig wconf, uint16_t fgcolor, uint16_t bgcolor, uint16_t buffsize = WIDGET_BUFF_SIZE) { init(wconf, fgcolor, bgcolor, buffsize); }
    ~TextWidget();
    using Widget::init;
    void init(WidgetConfig wconf, uint16_t fgcolor, uint16_t bgcolor, uint16_t buffsize = WIDGET_BUFF_SIZE);
    // Virtual because a subclass held as a TextWidget* must still be entered through its own overloads. The boot line
    // is that case: a ScrollWidget kept in a TextWidget*, where only ScrollWidget::setText() sets _doscroll and
    // measures with its own _charWidth. Bound statically, the base ran instead, so the scroll state was never
    // initialised and an over-long string was painted at the underflowed centre offset - invisible.
    virtual void setText(const char* txt);
    virtual void setText(int val, const char *format);
    virtual void setText(const char* txt, const char *format);
    // Paints the CURRENT text again, whether or not it has changed. setText() deliberately does nothing when the
    // string is the one already up, which is right for a value that only moves on events and wrong for a line
    // something else may paint over: the SD manager's countdown blank was issued once and never repeated.
    // Virtual because a ScrollWidget must not go through _paint(): its erase is unclipped and as wide as the whole
    // string, which for a scrolling line reaches past its span.
    virtual void repaint();
    // True when this exact string is already held: setText() will do nothing, so a caller that moved the widget still
    // needs repaint().
    bool hasText(const char* txt) const { return _text && txt && strcmp(_text, txt) == 0; }
  protected:
    char *_text = nullptr;
    char *_oldtext = nullptr;
    // Initialised, so a widget that has never been init()'d is inert rather than full of stack garbage.
    uint8_t _charWidth = 0;
    uint16_t  _buffsize = 0, _textwidth = 0, _oldtextwidth = 0, _oldleft = 0, _textheight = 0;
    // True once _paint() has put text on the panel, so the erase knows whether the recorded old rectangle
    // means anything - see _paint().  Not _painted: ProgressWidget has one of those of its own.
    bool _textPainted = false;
  protected:
    void _paint();
    void _draw();
    uint16_t _realLeft(bool w_fb=false);
    void _charSize(uint8_t textsize, uint8_t& width, uint16_t& height);
};

class FillWidget: public Widget {
  public:
    FillWidget() {}
    FillWidget(FillConfig conf, uint16_t bgcolor) { init(conf, bgcolor); }
    using Widget::init;
    void init(FillConfig conf, uint16_t bgcolor);
    void setHeight(uint16_t newHeight);
  protected:
    uint16_t _height;
    bool _outlined = false;
    void _draw();
};

// The mark a looping scroll line prints between its tail and its head, spaces included: " * ", or the holiday icon
// on the holiday dates.  It is also what the screensaver's info line joins its own parts with, so the character
// lives in exactly one place.
const char* scrollMark();

// Which kind of line a scroll widget is.  It is the only thing a line says about its own pace now: the role selects
// the hold before each sweep from dspconf.h, and the speed and step come from the panel.
enum ScrollRole_e : uint8_t {
  SCROLL_ROLE_TITLES = 0, SCROLL_ROLE_META, SCROLL_ROLE_PLAYLIST, SCROLL_ROLE_WEATHER, SCROLL_ROLE_BOOT
};

class ScrollWidget: public TextWidget {
  public:
    ScrollWidget(){}
    ScrollWidget(ScrollConfig conf, uint16_t fgcolor, uint16_t bgcolor, uint16_t buffsize = WIDGET_BUFF_SIZE);
    ~ScrollWidget();
    using Widget::init;
    void init(ScrollConfig conf, uint16_t fgcolor, uint16_t bgcolor, uint16_t buffsize = WIDGET_BUFF_SIZE);
    // Declare which kind of line this is: SCROLLDELAY_META/_TITLES/_PLAYLIST/_WEATHER/_BOOT is the hold, and speedPct
    // scales SCROLLPX for the one line that should move slower than the rest (the screensaver's).  Call it after
    // init(), which is when the width and the font the derivation needs are both known.  The default is TITLES at
    // 100%, so a line that never says is still paced sanely.
    void setScrollRole(ScrollRole_e role, uint8_t speedPct = 100);
    void loop();
    void setText(const char* txt) override;
    void setText(const char* txt, const char *format) override;
    void repaint() override;      // its own _draw(), not TextWidget's unclipped erase
    // The scroll slot, handed out by Page::loop() in round-robin order: `scrollWanted()` says whether this line could
    // use it now, `scrollTurn()` takes it and makes one step (and keeps it until the sweep ends - see _calcX()).
    bool scrollWanted() const override;
    void scrollTurn() override;
  private:
    char *_sep = nullptr;
    char *_window = nullptr;
    int16_t _x;
    bool _doscroll;
    // The pace is DERIVED, never configured.  _speedPxS is pixels per second: SCROLLPX, which is px/s at fontsize 1,
    // scaled by sqrt(textsize), so a bigger font moves faster in px/s while its character rate falls.
    // The distance is paid by ELAPSED TIME through _acc, and a paint moves ONE pixel: when the display is late the line
    // is late with it rather than jumping, because a marquee has no external time reference.  _paintFloorMs is the
    // shortest gap between pushes.
    uint16_t _speedPxS = 0;
    uint16_t _paintFloorMs = 0;
    uint32_t _acc = 0;             // pixels owed, x1000; its fraction is what turns 0.41 px a pass into 41 px/s
    uint32_t _lastPaintMs = 0;     // last advance, and the moving gate loop() tests
    uint16_t _stepCostUs = 0;      // measured mean cost of one step - 0 until a step has been timed
    uint8_t  _stepCount = 0;
    #ifdef WIDGET_DEBUG
      // Delivered pace, reported every 5 s of MOVING time: px/s and paints/s are what the overhaul is judged on.
      // _dbgAgeMax is the elapsed time behind the largest step, which is the only thing that separates a long pass
      // from a stamp gone stale on some other path.  _dbgLate counts paints that were owed more than one pixel, and
      // _dbgDroppedPx totals the pixels NOT moved because of it - the display's cost, and the reason a delivered px/s
      // reads below _speedPxS.
      uint32_t _dbgMoved = 0, _dbgPaints = 0, _dbgStepSum = 0, _dbgWinMs = 0;
      uint16_t _dbgSeenMin = 0xFFFF, _dbgSeenMax = 0, _dbgAgeMax = 0, _dbgLate = 0;
      uint32_t _dbgDroppedPx = 0;
    #endif
    ScrollRole_e _role = SCROLL_ROLE_TITLES;
    uint8_t  _speedPct = 100;
    uint32_t _scrolldelay;
    uint16_t _sepwidth, _startscrolldelay;
    uint8_t _charWidth;
    psFrameBuffer* _fb=nullptr;
    // The window this line paints through, on a framebuffer build.  _width stays what it has always
    // meant - the span from the conf or a MOVE, and what decides whether the line scrolls - while the
    // window is that span only WHILE the line scrolls.  A line that fits owns only its own glyphs, so
    // its window is the text's rectangle, and a repaint stops at the last glyph instead of wiping a
    // neighbour that shares the row (the codec badge, in the reported case).
    uint16_t _winx = 0, _winw = 0;   // the framebuffer window currently made
  private:
    // Is this line in a state to scroll at all?  The gates loop() has always used, in one place so the poll and the
    // step cannot disagree about them.
    bool _scrollReady() const;
    void _windowRect(uint16_t& x, uint16_t& w);
    void _syncWindow(bool force = false);
    // Characters the window string may carry: the room in cells, plus the two the edge clip needs - the glyph leaving at
    // the left and the one entering at the right.  One shorter and the entering glyph is never emitted, so it appears
    // `width % charWidth` px wide instead of a column at a time.
    uint16_t _maxVis() const { return (uint16_t)(_width / _charWidth + 2); }
    uint16_t _winBytes() const { return (uint16_t)(_maxVis() * 4 + 1); }   // worst case: 4-byte UTF-8, plus the NUL
    void _setTextParams();
    bool _calcX();                 // true when the advance actually moved the line
    void _applyPace();             // derive _speedPxS, the paint floor and the step cap from the panel and this geometry
    void _measureStep(uint32_t us);// fold a timed step in, and re-derive once enough of them are in
    void _drawFrame();
    void _draw();
    void _setMark(const char* mark);   // import a mark into _sep and re-measure it
    void _refreshMark();               // re-ask while the line is live: a holiday can begin at midnight
    void _spanPainted();               // a scrolling paint owns the whole span, not just its own box
    bool _checkIsScrollNeeded();
    bool _checkDelay(int m, uint32_t &tstamp);
    void _clear();
    void _reset();
};

class SliderWidget: public Widget {
  public:
    SliderWidget(){}
    SliderWidget(FillConfig conf, uint16_t fgcolor, uint16_t bgcolor, uint32_t maxval, uint16_t oucolor=0){
      init(conf, fgcolor, bgcolor, maxval, oucolor);
    }
    using Widget::init;
    void init(FillConfig conf, uint16_t fgcolor, uint16_t bgcolor, uint32_t maxval, uint16_t oucolor=0);
    void setValue(uint32_t val);
  protected:
    uint16_t _height, _oucolor, _oldvalwidth;
    uint32_t _max, _value;
    bool _outlined;
    bool _valPainted = false;
    uint16_t _innerW() const;
    uint16_t _innerH() const;
    uint16_t _valWidth() const;   // the fill width _value maps to
    void _draw();
    void _drawslider();
    void _clear();
    void _reset();
};

// The clock font a widget is drawing with, resolved from its own WidgetConfig.textsize.  This is a
// struct rather than three globals because a layout sizes the clock (clockConf) and the number page
// (numConf) independently now, so there is no single "current" clock font any more.  textsize is the
// SIZE INDEX, not a pixel height: 0 is the system font (font stays nullptr and the built-in cell is
// used at textPx = 1), and 1..4 are 15, 35, 52 and 70 px — see clockSizePx() in dspfont.h.
struct ClockFontSel {
  const GFXfont* font;    // nullptr for index 0 — draw with the display font
  uint8_t        index;   // 0..4, what the layout asked for
  uint8_t        textPx;  // the built-in cell's multiplier when font is nullptr (always 1)
};

class NumWidget: public TextWidget {
  public:
    using Widget::init;
    void init(WidgetConfig wconf, uint16_t fgcolor, uint16_t bgcolor, uint16_t buffsize = WIDGET_BUFF_SIZE);
    void setText(const char* txt) override;
    void setText(int val, const char *format) override;
    // The widest value this screen can show.  With the glow on, the value is zero-filled to that many digits,
    // so every glow cell has a digit in it.  The source owns the figure: VOLUME_SCALE for the volume, the
    // playlist total for a station/track number, 0 for "no field".
    void setFieldMax(uint32_t maxval);
  protected:
    ClockFontSel _cf {nullptr, 0, 1};
    uint8_t _padwidth = 1;     // digits of that widest value; 1 pads nothing
    char _glowField[6] = "";   // one glow cell per printed digit + NUL; a uint16_t total is at most 5
    bool _glowOn();
    void _getBounds();
    void _draw();
};

class ProgressWidget: public TextWidget {
  public:
    ProgressWidget() {}
    // pconf.width is the whole line budget in characters, frame included: the dot runway is what remains after the
    // frame, so a conf author only has to know how many characters this line may occupy. Both glyphs are used exactly
    // as given and must outlive the widget - each is a string literal, the speaker from display.cpp and the boot-mode
    // glyph from startup.icon().
    ProgressWidget(WidgetConfig conf, ProgressConfig pconf, uint16_t fgcolor, uint16_t bgcolor,
                   const char* frameLeft = nullptr, const char* frameGlyph = nullptr) {
      init(conf, pconf, fgcolor, bgcolor, frameLeft, frameGlyph);
    }
    using Widget::init;
    void init(WidgetConfig conf, ProgressConfig pconf, uint16_t fgcolor, uint16_t bgcolor,
              const char* frameLeft = nullptr, const char* frameGlyph = nullptr);
    void loop();
    // The blob may be a different colour from the two frame glyphs (the boot screen's BOOT_DOT_COLOR).  Set it after
    // init(): _dotColor starts as the widget's own fgcolor, so a caller that never calls this gets a one-colour line.
    void setDotColor(uint16_t c) { _dotColor = c; }
  protected:
    // Full paint, and the only path that draws the two static glyphs: activation, layout changes and screensaver
    // restarts come through here, while the animation paints single cells in _progress(). That split keeps a TFT from
    // flashing the whole line - the glyphs never change, so they are never redrawn.
    void _draw();
  private:
    // The two glyphs framing the line. Both are string literals owned by the caller - the speaker from display.cpp
    // and the boot-mode glyph from startup.icon() - so no copy of either is kept here.
    const char* _frameL = nullptr;
    const char* _frameR = nullptr;
    // The runway in CHARACTERS. Both glyphs count as one character each however many bytes they are: the SD pair
    // renders one column wider and that is invisible on a single row. The buffer is sized separately in BYTES,
    // because a U+00B7 dot is two of them and a character count cuts the line mid-dot.
    uint16_t _runway = 0;
    uint16_t _fieldX = 0;                  // x of the first dot column, recorded by the last full paint
    uint16_t _dotColor = 0;                // the runway's ink; init() sets it to fgcolor, setDotColor() may change it
    uint16_t _oldLead = 0, _oldDots = 0;   // what the last painted frame showed, for the cell delta
    bool _painted = false;                 // false until _draw() has put a known picture on the panel
    uint8_t _pg;
    uint16_t _speed, _barwidth;
    uint32_t _scrolldelay;
    void _blob(uint16_t& lead, uint16_t& dots) const;
    void _dotCell(uint16_t col, bool on);
    void _progress();
    bool _checkDelay(int m, uint32_t &tstamp);
};

class ClockWidget: public Widget {
  public:
    using Widget::init;
    ~ClockWidget();
    void init(WidgetConfig wconf, uint16_t fgcolor, uint16_t bgcolor);
    // Rebuild for the size the current screen state gives this clock (see _clockConfSize() in widgets.cpp), doing
    // nothing when that is the size it is already drawn at.  The Display calls it entering and leaving the
    // screensaver: the Smaller Clock option is not a layout change, and init() is the only place a size is resolved.
    void refreshSize(WidgetConfig conf);
    void draw();
    void forceDraw() { _draw(); }
    uint8_t textsize(){ return _config.textsize; }
    void clear(){ _clearClock(); }
    inline uint16_t dateSize(){ return _space+ _dateheight; }
    inline uint16_t clockWidth(){ return _clockwidth; }
    inline uint16_t clockHeight(){ return _clockheight; }
    inline uint16_t timeHeight(){ return _timeheight; }
    bool _compactClock() const { return _superfont <= 1; }
  private:
    Adafruit_GFX &getRealDsp();
  protected:
    char  _timebuffer[20]="00:00";
    char _tmp[64], _datebuf[30];
    // The size INDEX (0..4), not a pixel height and no longer TIME_SIZE/17.  It is the built-in
    // font's textSize for the day-of-week string and the multiplier behind _space and _clockheight.
    uint8_t _superfont;
    // The two shapes the clock draws with, built in init() from the active style's ONE glow
    // character (ClockFontStyle.glowChar): the clock's <g><g>:<g><g>, which is ALSO its width
    // template, and the seconds' <g><g>.  Arrays, not pointers, because the character is a runtime
    // value.  The initialisers are the size-index-0 case — no clock font to ask, so the digit '0'
    // stands in, which every system font is guaranteed to have at CHARWIDTH; there the clock is
    // drawn by the display font and the string is only ever measured, never printed.  _glowOn()
    // enforces that, and the characters must NOT be blanked for size 0 instead: they are the width
    // templates _timewidth and _secwidth are read off.
    char _glow[6] = "00:00";
    char _glowSec[3] = "00";
    // The seconds block's width IN PIXELS, measured in _getTimeBounds() from the SECONDS font's own
    // advances.  It used to be computed as CHARWIDTH * _superfont * 2, which was right for every
    // rung until the 10 px one arrived: a digit's width is not proportional to its height (8 px ->
    // 6, 10 px -> 8, 15 px -> 12, 21 px -> 18, 28 px -> 24), so measuring is the only safe rule -
    // the same reason the clock's own width is measured from its glow string rather than assumed.
    uint16_t _secwidth = 0;
    // The clock font resolved from this widget's own clockConf.textsize.
    ClockFontSel _cf {nullptr, 0, 1};
    uint16_t _clockleft, _clockwidth, _timewidth, _dotsleft, _linesleft;
    // The clock's OWN row: the time, plus the seconds when they follow it on that row.  The compact sizes
    // align the two rows against each other inside the box (see _rowLeft), so this width has to be known to
    // the print as well as to _getTimeBounds(), which is where it is measured.
    uint16_t _rowwidth = 0;
    uint8_t  _clockheight, _timeheight, _dateheight, _space;
    // One row's worth of gap for this size, used for the seconds' gap and for the date's row.  Identical to
    // _space for indices 1..4; at index 0, where _space is 0, it is a whole built-in character row - a clock
    // font's ink sits above its cursor and the built-in cell's below it, so that is the honest gap there.
    uint8_t  _rowgap = 0;
    // The date line, built into _datebuf.  _getTimeBounds() builds it as well as the print, because at the
    // compact sizes the date is usually the wider of the clock's two rows and the box is sized for it.
    void _dateString();
    // Where a row of width rowW starts.  At the compact sizes the two rows are aligned INDEPENDENTLY inside the
    // box - the box is the wider of them - so a centred clock centres its time row and its date row separately
    // rather than centring the block as a whole.  Above those sizes it is the box's own left edge, because
    // there the box is one row and is placed as a whole.
    uint16_t _rowLeft(uint16_t rowW);
    // Whether this clock glows: the stored setting AND a clock font to glow with.  One predicate because three
    // draws ask it - the time's glow, the seconds' glow and the colon's own off colour.
    bool _glowOn();
    uint16_t _forceflag = 0;
    bool dots = true;
    // The layout's two clock transforms (LayoutData.fullClock / .seconds).  Neither is derived from
    // the size any more: a panel's clock size says nothing about whether its layout wants a date
    // column or a seconds block, and the ILI9225 model hack is gone with them.
    bool _fullclock;
    bool _showSeconds;
    psFrameBuffer* _fb=nullptr;
    void _draw();
    void _clear();
    void _reset();
    void _getTimeBounds();
    void _printClock(bool force=false);
    // `push` is whether the erase itself must take the panel (see the definition): every caller wants that
    // except _printClock()'s force path, which repaints and displays the same window a few lines later.
    void _clearClock(bool push = true);
    bool _getTime();
    uint16_t _left();
    uint16_t _top();
    void _begin();
};

/* Bitrate in kbit/s, rendered in THREE characters, which is what both the codec badge and the bitrate text widget
   are placed for.  Up to 999 it is what it always was; from 1000 the decimal point IS the unit ("1.4" = 1.4 Mbit/s),
   so a FLAC stream neither overruns the text widget nor pins at the badge's old 999 ceiling.  Rounded (1999 is "2.0",
   not "1.9") and saturating at "9.9", because three characters cannot spell 10.0 and no stream here comes close.
   0 renders as "0": callers that want a blank on zero test for zero themselves. */
void formatBitrate3(uint16_t kbps, char* out, size_t room);

class BitrateWidget: public Widget {
  public:
    BitrateWidget() {}
    BitrateWidget(BitrateConfig bconf, uint16_t fgcolor, uint16_t bgcolor) { init(bconf, fgcolor, bgcolor); }
    ~BitrateWidget(){}
    using Widget::init;
    void init(BitrateConfig bconf, uint16_t fgcolor, uint16_t bgcolor);
    void setBitrate(uint16_t bitrate);
    void setFormat(BitrateFormat format);
  protected:
    BitrateFormat _format;
    char _buf[6];
    uint8_t _charWidth;
    uint16_t _dimension, _bitrate, _textheight;
    void _draw();
    void _clear();
    void _charSize(uint8_t textsize, uint8_t& width, uint16_t& height);
};

class PlayListWidget: public Widget {
  public:
    using Widget::init;
    void init(ScrollWidget* current);
    void drawPlaylist(uint16_t currentItem);
    inline uint16_t itemHeight(){ return _plItemHeight; }

    // Both playlist paths are compiled now: playlistPages is a runtime option (it was PLAYLIST_MODE_PAGED), so the
    // state and the two painters always exist and currentTop()/drawPlaylist() choose between them.
    void resetState() { _plPrevItem = 0; }
    uint16_t currentTop();

  private:
    ScrollWidget* _current;
    uint16_t _plItemHeight;
    int _plYStart;
    uint8_t _fillPlMenu(int from, uint8_t count);
    void _printPLitem(uint8_t pos, const char* item);

    uint8_t  _plPageSize;
    uint16_t _plPageStart, _plPrevItem;
    uint16_t _plPlaylistTop, _plPlaylistBottom;
    uint16_t _plTtemsCount, _plCurrentPos;
    bool     _paged;          // playlistPages() as init() read it; the option is a runtime setting now
    void _drawPaged(uint16_t currentItem);
    void _printPLitemPaged(uint16_t stationId, uint16_t y, bool selected, const char* name);
    uint16_t _rowTextY(uint16_t rowTop) const;
    void _placeSelection(uint16_t rowTop);
    void _printRowText(const char* txt, uint16_t y);
    void _drawTail(uint16_t stationsCount, uint8_t safeCount);
    void _drawFade(uint16_t currentItem);
};

#endif
#endif




