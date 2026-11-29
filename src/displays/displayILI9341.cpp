#include "../core/options.h"
#if DSP_MODEL==DSP_ILI9341
#include "dspcore.h"
#include "../core/config.h"

#ifndef DEF_SPI_FREQ
  #define DEF_SPI_FREQ 0 // 0 keeps the library default (40 MHz for ILI9341); set > 0 in myoptions.h to override
#endif

DspCore::DspCore(): Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST) { }

void DspCore::initDisplay() {
  begin();
  if (DEF_SPI_FREQ > 0) setSPISpeed(DEF_SPI_FREQ);
  invert();
  cp437(true);
  flip();
  setTextWrap(false);
}

void DspCore::clearDsp(bool black) { fillScreen(black?0:config.theme.background); }
void DspCore::flip() { setRotation(config.store.flipscreen?1:3); }
void DspCore::invert() { invertDisplay(config.displayIsInverted != DSP_INVERT_QUIRK); }
void DspCore::sleep(void) { sendCommand(ILI9341_SLPIN); delay(150); sendCommand(ILI9341_DISPOFF); delay(150); }
void DspCore::wake(void) { sendCommand(ILI9341_DISPON); delay(150); sendCommand(ILI9341_SLPOUT); delay(150); }

#endif
