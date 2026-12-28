#ifndef myoptions_h
#define myoptions_h

/*        ************************************************************************      */
/*        *        This file must be in the root folder of the sketch !!!        *      */
/*        ************************************************************************      */
/*        . . .  CHECK options.h for full options, examples, and overrides   . . .      */

// ESP32-S3-DevKitC-1 N16R8 (16MB Flash 8MB PSRAM)
// Display: Dummy (no physical display)
// Audio Decoder: I2S (PCM I2S Decoder)
// SPI Bus A: SD Card Reader
//
//              |----------|
//          3V3 |          | G
//          3V3 |          | 43
//           -1 |          | 44
//            4 |          | 1 BTN_PLAY
//    I2S_LRC 5 |          | 2 BTN_PREV
//   I2S_BCLK 6 |          | 42 BTN_NEXT
//   I2S_DOUT 7 |          | 41 BTN_UP
//           15 |          | 40 BTN_DOWN
//   ENC_CLK 16 |          | 39 BTN_MODE
//    ENC_DT 17 |          | 38 IR_PIN
//    ENC_SW 18 |          | 37
//            8 |          | 36
//   ENC2_CLK 3 |          | 35
//   ENC2_DT 46 |          | 0
//    ENC2_SW 9 |          | 45
//           10 |          | 48
// SPIA_MOSI 11 |          | 47
//  SPIA_SCK 12 |          | 21 SD_CS
// SPIA_MISO 13 |          | 20
//           14 |          | 19
//           5V |          | G
//            G |          | G
//              |----------|


/* --- Firmware File --- */
#define FIRMWARE "No_Display_no_display.bin" // "esp32_s3_n16r8", "esp32s3", "No_Display"
#define FIRMWARE_NAME "no_display"
#define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XZBba9tAEIX_ynKeEljTSHJdZ95krQrCuixaqUkoZfFlQwxuLKLUEIL_exh5LUyf9syZndv3if4ICiXWryCkRkfhxEQT5Y7L3XsyCUQZzOq5uAlmxUL83K_6FzEvFkKbOi5uIbHdgqCMtkWl0lywUm1RPEFixR2z0IgbnRSChXKbw9a9cd1mB_qNtExski-_8aua4TEPkOyHl0ToM-E5tWhKq_P46SLr9JeXZfrYeNlqL1T1UHrJC0JC7frVeu-Ecq4TZu9chz8Sm47XyWqrM_5vlE3M4Pfsxyyf-ZzXg93u-m6_-oDE-gOE8mDV6HSgTxidxdYkSxCCkJtxXGSmYiMajcpkbASQDMmqqm1A-OHDRZJzg5kP8zoB4fsZDZPhUk6eyXHElR4gIZhfUQSBx3qWIEx95YCUcH-NlcAbjWgJfMKIlzC9xK3m6PJ5AE2Y3l3TJkTc22MlRLzVmS0hDHCS2PxlZMPeTaoH39-h2zwfZry__XPjbf_ZJ4njwFxZo5lnjNPpCw"
#define ENABLE_UPDATER // enables online updates

/* --- SPI Bus Pins --- */
#define SPIA_SCK             12
#define SPIA_MISO            13
#define SPIA_MOSI            11

/* --- Display --- */
#define DSP_MODEL            DSP_DUMMY

/* --- Audio Decoder --- */
#define I2S_DOUT             7
#define I2S_BCLK             6
#define I2S_LRC              5

/* --- Inputs --- */
#define ENC_CLK              16
#define ENC_DT               17
#define ENC_SW               18
#define ENC_STEPS            2         /* rotary encoder steps (default 2) */
#define ENC_PULLUP           true      /* use internal pullup on rotary (default true) */
#define ENC_SW_PULLUP        true      /* use internal pullup on button (default true) */
#define ENC2_CLK             3
#define ENC2_DT              46
#define ENC2_SW              9
#define BTN_PLAY             1
#define BTN_PREV             2
#define BTN_NEXT             42
#define BTN_UP               41
#define BTN_DOWN             40
#define BTN_MODE             39
#define DEEP_SLEEP_DISABLE

/* --- Peripherals and Build Options --- */
#define IR_PIN               38
#define SD_CS                21
#define SD_SPI               'A'       /* assign SD to SPI bus */

#endif // myoptions_h
