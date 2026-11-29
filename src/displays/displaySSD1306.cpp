#include "../core/options.h"
#if DSP_MODEL==DSP_SSD1306
#include "dspcore.h"
#include "../core/config.h"
#include "../core/logging.h"

#ifndef SCREEN_ADDRESS
  #define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32 or scan it https://create.arduino.cc/projecthub/abdularbi17/how-to-scan-i2c-address-in-arduino-eaadda
#endif

#ifndef I2CFREQ_HZ
  #define I2CFREQ_HZ 800000UL // set it to 0 for system default
#endif

#ifndef DEF_SPI_FREQ
  #define DEF_SPI_FREQ 8000000UL // set it to 0 for system default
#endif

// Shared post-begin tail for both interfaces. Public members and the global config only - nothing here touches a
// protected driver call, so one free function serves the I2C and SPI branches without straddling the #if.
static void dspMonoTail(DspCore& d) {
  #include "tools/oledcolorfix.h"
  d.cp437(true);
  d.flip();
  d.invert();
  d.setTextWrap(false);
}

// Auto-detect interface from pins: I2C if both I2C pins defined, else SPI
#if I2C_SDA!=255 && I2C_SCL!=255

  #include <Wire.h>

  TwoWire I2CSSD1306 = TwoWire(0);

  DspCore::DspCore(): Adafruit_SSD1306(DSP_WIDTH, DSP_HEIGHT, &I2CSSD1306, I2C_RST, I2CFREQ_HZ) { }

  void DspCore::initDisplay() {
    I2CSSD1306.begin(I2C_SDA, I2C_SCL);
    if (!begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
      ERRORLOG("SSD1306 allocation failed");
      for (;;); // Don't proceed, loop forever
    }
    dspMonoTail(*this);
  }

#else

  DspCore::DspCore(): Adafruit_SSD1306(DSP_WIDTH, DSP_HEIGHT, &SPI, TFT_DC, TFT_RST, TFT_CS, DEF_SPI_FREQ) { }

  void DspCore::initDisplay() {
    if (!begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
      ERRORLOG("SSD1306 allocation failed");
      for (;;);
    }
    dspMonoTail(*this);
  }

#endif

void DspCore::clearDsp(bool black) { fillScreen(TFT_BG); }
void DspCore::flip() {
  #if DSP_WIDTH==DSP_HEIGHT
    if(ROTATE_90) {
      setRotation(config.store.flipscreen?3:1);
    } else {
      setRotation(config.store.flipscreen?2:0);
    }
  #else
    setRotation(config.store.flipscreen?2:0);
  #endif
}
void DspCore::invert() { invertDisplay(config.displayIsInverted != DSP_INVERT_QUIRK); }
void DspCore::sleep(void) { ssd1306_command(SSD1306_DISPLAYOFF); }
void DspCore::wake(void) { ssd1306_command(SSD1306_DISPLAYON); }

#endif
