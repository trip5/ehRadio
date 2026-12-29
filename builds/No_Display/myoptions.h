#ifndef myoptions_h
#define myoptions_h

/*        ************************************************************************      */
/*        *        This file must be in the root folder of the sketch !!!        *      */
/*        ************************************************************************      */
/*        . . .  CHECK options.h for full options, examples, and overrides   . . .      */

#define ENABLE_UPDATER // enables online updates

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
// filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
#define FIRMWARE_NAME "no_display"
#define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XZFbi9swEIX_ijhPW1BobadpOm-O5YKJL8Ky90IpIheVBtKNWe8GliX_vYytmNAnnTmjGc18-kB_BkUS22cQUqOjcGaimXLn9eE1mQWiDBb1UtwFi2Ilfhw3_R-xLFZCmzouPkFivwdBGW2LSqW5YKXaoniCxIY7ZqERdzopBAvldqe9e-G63QH0E2mZ2CRff-ZTNcNhHiDZD6-J0GfCMbVqSqvz-Okq6_TeyzJ9bLxstReqeii95AEhoQ79Znt0QjnXCXN0rsMviV3H42S11RnfN8omZvB79mOWv3md55PdH_ruuHmHRAf6gNFZbE2yBiEIuZTjIjMVG9FkVCZjI4BkJFZVbQPCNx-ukpwbLHyY1wkIX0cQzIFLOTly4ogrPS5CsLxhBgI_m47kQJj7ygEg4fstRAJPNIEk8AoTTML8Greao-vlASth_uWWLSHi3h4iIeKpRpKEMMBFYveXkQ1zN6kefL-HbvN8eOP15c1Nu_1nXyTOA3NljWaeMVvbdxDKk1XTx7g3EBdc_gE"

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

// Activate multi-environment mode in the generator by inserting an ampersand (&) into the url after the hash.
// For example: .../generator.html#~7Z... becomes .../generator.html#&~7Z...

#endif // myoptions_h
