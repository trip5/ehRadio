#ifndef myoptions_h
#define myoptions_h

/*        ************************************************************************      */
/*        *        This file must be in the root folder of the sketch !!!        *      */
/*        ************************************************************************      */
/*        . . .  CHECK options.h for full options, examples, and overrides   . . .      */

// ESP32-S3-DevKitC-1 N16R8 (16MB Flash 8MB PSRAM)
// Display: ST7796 (SPI 480x320 TFT)
// Audio Decoder: I2S (PCM I2S Decoder)
// SPI Bus A: ST7796 (SPI 480x320 TFT)
//
//                   |----------|
//               3V3 |          | G
//               3V3 |          | 43
//        TFT_RST -1 |          | 44
//                 4 |          | 1
//          ENC_DT 5 |          | 2
//         ENC_CLK 6 |          | 42 I2S_LRC
//          ENC_SW 7 |          | 41 I2S_DOUT
//         TS_SDA 15 |          | 40 I2S_BCLK
//         TS_SCL 16 |          | 39
//         TS_INT 17 |          | 38
//         TS_RST 18 |          | 37
//                 8 |          | 36
//                 3 |          | 35
//                46 |          | 0
//          TFT_DC 9 |          | 45
//         TFT_CS 10 |          | 48 RGB_LED_PIN
//      SPIA_MOSI 11 |          | 47
//       SPIA_SCK 12 |          | 21
//      SPIA_MISO 13 |          | 20
// BRIGHTNESS_PIN 14 |          | 19
//                5V |          | G
//                 G |          | G
//                   |----------|


/* --- Firmware File --- */
#define FIRMWARE "Another-Taipan_taipan_streamer_1.bin" // "esp32_s3_n16r8", "esp32s3", "Another-Taipan"
#define FIRMWARE_NAME "Taipan_streamer_1" // "https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9TVDc3OTYiLCJkbiI6IlNUNzc5NiAoU1BJIDQ4MHgzMjAgVEZUKSIsImFuIjoiSTJTIChQQ00gSTJTIERlY29kZXIpIiwiY2kiOlsiVFNfTU9ERUwgVFNfTU9ERUxfRlQ2MzM2IiwiRU5DX0NMSy9FTkNfRFQvRU5DX1NXIl0sImNwIjpbIlJHQl9MRURfUElOIl0sImNzIjpbIkEiXSwiY28iOlsiVEZUX1JTVCIsIkJSSUdIVE5FU1NfUElOIiwiRFNQX0RJTU1JTkdfRU5BQkxFRCIsIkRTUF9JTlZFUlRfUVVJUksiLCJCSUdfQk9PVF9MT0dPIiwiRU5DX1NURVBTIiwiRU5DX1BVTExVUCIsIkVOQ19TV19QVUxMVVAiXSwiY2QiOlsiRFNQX0xPQ0FMRSIsIlRJTUVaT05FIiwiQ0xPQ0tfVFdFTFZFIiwiTlVNQkVSRURfUExBWUxJU1QiLCJTSE9XX1ZVX01FVEVSIiwiU01BUlRfU1RBUlQiLCJTTlRQXzEiLCJTTlRQXzIiXSwiZm4iOiJUYWlwYW5fc3RyZWFtZXJfMSIsImJ5IjoiQW5vdGhlci1UYWlwYW4iLCJwIjp7IlNQSUFfU0NLIjoiMTIiLCJTUElBX01JU08iOiIxMyIsIlNQSUFfTU9TSSI6IjExIiwiVEZUX0RDIjoiOSIsIlRGVF9DUyI6IjEwIiwiVEZUX1JTVCI6Ii0xIiwiQlJJR0hUTkVTU19QSU4iOiIxNCIsIkkyU19ET1VUIjoiNDEiLCJJMlNfQkNMSyI6IjQwIiwiSTJTX0xSQyI6IjQyIiwiVFNfU0RBIjoiMTUiLCJUU19TQ0wiOiIxNiIsIlRTX0lOVCI6IjE3IiwiVFNfUlNUIjoiMTgiLCJFTkNfQ0xLIjoiNiIsIkVOQ19EVCI6IjUiLCJFTkNfU1ciOiI3IiwiUkdCX0xFRF9QSU4iOiI0OCJ9LCJ2Ijp7IkVOQ19TVEVQUyI6IjIiLCJEU1BfTE9DQUxFIjoiZW5fVVMiLCJUSU1FWk9ORSI6IkF1c3RyYWxpYS9NZWxib3VybmUiLCJEU1BfRElNTUlOR19FTkFCTEVEIjoidHJ1ZSIsIkRTUF9JTlZFUlRfUVVJUksiOiJmYWxzZSIsIkJJR19CT09UX0xPR08iOiJ0cnVlIiwiRU5DX1BVTExVUCI6ImZhbHNlIiwiRU5DX1NXX1BVTExVUCI6ImZhbHNlIiwiQ0xPQ0tfVFdFTFZFIjoidHJ1ZSIsIk5VTUJFUkVEX1BMQVlMSVNUIjoidHJ1ZSIsIlNIT1dfVlVfTUVURVIiOiJ0cnVlIiwiU01BUlRfU1RBUlQiOiJ0cnVlIiwiU05UUF8xIjoiMC5wb29sLm50cC5vcmciLCJTTlRQXzIiOiJwb29sLm50cC5vcmcifX0%3D"
#define ENABLE_UPDATER // enables online updates

/* --- SPI Bus Pins --- */
#define SPIA_SCK             12
#define SPIA_MISO            13
#define SPIA_MOSI            11

/* --- Display --- */
#define DSP_MODEL            DSP_ST7796
#define TFT_DC               9
#define TFT_RST              -1        /* pin RST is attached to (-1 = EN pin) */
#define BRIGHTNESS_PIN       14        /* pin that controls brightness / backlight (255 = unused) */
#define DSP_DIMMING_ENABLED  true      /* enable screen dimming (depends on brightness pin) */
#define DSP_INVERT_QUIRK     false     /* fixes display inversion quirk (very common) */
#define BIG_BOOT_LOGO        true      /* set to false to save space */
#define TFT_CS               10        /* pin CS is attached to (255 = tied to GND) */

/* --- Audio Decoder --- */
#define I2S_DOUT             41
#define I2S_BCLK             40
#define I2S_LRC              42

/* --- Inputs --- */
#define TS_MODEL             TS_MODEL_FT6336
#define TS_SDA               15
#define TS_SCL               16
#define TS_INT               17
#define TS_RST               18
#define ENC_CLK              6
#define ENC_DT               5
#define ENC_SW               7
#define ENC_STEPS            2         /* rotary encoder steps (default 2) */
#define ENC_PULLUP           false     /* use internal pullup on rotary (default true) */
#define ENC_SW_PULLUP        false     /* use internal pullup on button (default true) */

/* --- Peripherals and Build Options --- */
#define RGB_LED_PIN          48

/* --- User Defaults --- */
#define DSP_LOCALE           "en_US"
#define TIMEZONE_NAME        "Australia/Melbourne"
#define TIMEZONE_POSIX       "AEST-10AEDT,M10.1.0,M4.1.0/3"
#define CLOCK_TWELVE         true
#define NUMBERED_PLAYLIST    true
#define SHOW_VU_METER        true
#define SMART_START          true
#define SNTP_1               "0.pool.ntp.org"
#define SNTP_2               "pool.ntp.org"

#endif // myoptions_h
