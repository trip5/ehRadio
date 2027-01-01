#ifndef myoptions_h
#define myoptions_h

/*        ************************************************************************      */
/*        *        This file must be in the root folder of the sketch !!!        *      */
/*        ************************************************************************      */
/*        . . .  CHECK options.h for full options, examples, and overrides   . . .      */

#define ENABLE_OTA_UPDATES // enables online updates

// This is a multi-environment myoptions.h created by the generator at https://trip5.github.io/ehRadio/myoptions/generator.html
// Here is the full URL for these builds: https://trip5.github.io/ehRadio/myoptions/generator.html#~7Zltb5s6FMe_Cjr3Ta9EmxDyVN7xYBpUnoadZLu7k0UTukZKk6jQbtPU7z4dYwhJo269253WrXkTH_vYmGOfH3_MZ8jvwNBVuPgEBrCbxaYHKmS3YBQ3t5kK2eouB-PtZ7hYgQGExnrnmOrHTnZ3vijsY00JtX4yVI60fmAp7jLNr5RhYCkxTczgb1BhPgcDHBrzIHKIr2CJjjSt3cc2HLK0lCOvYyuRTxzslGKD16HKUWwHChacbLaeZzfYOFuA8RZIaHPbP2_hv8PEH52CChYLeeybb6piQiayGJLXTBbHsSw40TSEdyrMNjimTxweeyGoQB1uU9GANw8mFi9xUvkVzpZvZtf8JrteFxmosAHjM9DYMzm1z8GAjoYjoB14NAIDNL2uiKiHFV1QwevYnDomGNDtVKbto4n9vQ7lTjRm6F02U27ZPo6vVe1-YqPZBrUKB_auTAf76qfSolO0hs0IGaANm2EyQBs0Y2WA1t8GzACt14yaAehchcyAYR02A7oDuFdhdo2BERdnJBb1socXTkiCF8A9BiowLyD_RCEBA-x0lc7Tllks01WxmIEKth_Z55xNiT8h2y5RSLjte_Y5p1OP2aNtC96b71HGHeKaY5_xcYJRvSqKTW60Wu8XxdXtxclsfd0qcLe3PmQXeZEWi_Uqb91kyyzNs7y1TIssL1rz9YfVcp3OS9fjm3S-WB9vlumn5SIvTmb5Hd40FeH0wrPtHKjD6Wjsun5jxnQUTbk1dl2SWGayVz8Z84Aw0qwOzIRxysxmoGjIYq6BAbP0ZLNeL09WxeZkffO-auqAAXv1k8gfB4TH5hnO5TJd5jjQlJhsRBLumzh6t3vS7w7E7qgbIlzU475-0hu2cQNOPdfj1DZDbhHKeELFThbzulfhTuSAw2mMtSbc36vPChliw9cg-Jb01y5ui2K9-uXyf9BMf5GydfrX6Vyl9-A_5Gz5WHjeGWsnhITc9b24kVrPKY3lOL9nFk-o1u7pyhGNPcW8nS_WT0vls4hFWqPcaZT1R3JcBWs_z-9ynAnXy1TPD-S6yM3Hc13SwNqjg1X1kCNYdYevsqEMUJm2p1vbERWCLVVNQl5VhJBVCcWtcqw9XTOUcW1QpAxuQzWUEZay4hBXmnMoOTKhPDaZPeIkNC2_-YR6Yc4fxBy5MSrulOQVhvXDIcQGA733vyuGHZoUeMmvqIYHJOn0ek9FSQWfLUsQBsxl3KmVAlo1OdBoEMFKvLMRCwk-C4WoL-fQ1CK9XS0y2JEi_adTRUoRgblDyKhnWPJif4ZlLa6r4wWBF55JkDgvJPnD1csPB4fne6fd4fCnkmOxXOA1fwI6DqmQ7wBH9_liQ-5OseTinYe_GnvJ-bblRZm88OTX5YmXyDPMhIl3iJb4t_1Dp5pfQQ2_vF0uX3jTPDFBgSUjLNWVDHP1HlRF-5G3oBc2vZzU_BCtg3stiJyxEHgO1fS2PNCrFZAKH7PqafcREfTXPLtcrDLFS7g1ZiwKBZAU_LU_um7bddv_rh46jWPhUjrZrn7QCT8L1E4d1znohF8aaqehOzjohNlWO3Vd6_BIvvmmdjLdXhse6D2FUN3uDGPlqFaAgtOPEFkXJywpNo4p4YQOdaGdSgwzKt2rAndZX9f7B0mcnFm8-UkpCEqGy1LgyJLTPnTUnOX6rDPcfAd-a_nW7TflWy3mHtVvlWALpCjb1W-9Hf022BV7w8oUI-G1gzEjFTNRzomg8u0hlzhSataWAMWrMNr0QWunzQvrg2xG5R1pe9DG-22uRS0b5YJUurJel0qE1ssjZai08dVH7BJp4_tOdzuAo_9E3m8jWw6zH9qHtRi-svahjt3e4I7d2bP13-MrwO9_4H_6bc8RsYkmJkZ75J2N5FqQhLtRYhMeRCFSRk5B7qXAfM29juDJsA339-_uvwA

// In VSCode, the first environment in platformio.ini is used to evaluate the #ifdef chains
// The first "build_flags = -DSH1106_PCM_REMOTE" is a #define... so to debug, we need to undefine it first:
//
//#undef SH1106_PCM_REMOTE
//
// Uncomment the next line for safety (pio does weird things otherwise)...
//
//#error YOU MUST COMMENT THE "#undef SH1106_PCM_REMOTE" AT THE TOP OF MYOPTIONS.H!
//
// Then uncomment the build to debug:
//
//#define SH1106_PCM_REMOTE
//#define SH1106_PCM_1BUTTON
//#define SH1106_VS1053_3BUTTONS
//#define ST7735_PCM_1BUTTON
//#define ILI9488_PCM_1BUTTON
//#define ILI9488_PCM_1BUTTON_FULL
//#define ES3C28P

#if defined(SH1106_PCM_REMOTE)

  // ESP32-S3-DevKitC-1 N16R8 (16MB Flash 8MB PSRAM)
  // Display: SH1106 (I2C OLED)
  // Audio Decoder: I2S (PCM I2S Decoder)
  // SPI Bus A: SD Card Reader
  //
  //              |----------|
  //          3V3 |          | G
  //          3V3 |          | 43
  //           -1 |          | 44
  //            4 |          | 1
  //            5 |          | 2
  //            6 |          | 42 I2C_SDA
  //   BTN_DOWN 7 |          | 41 I2C_SCL
  //    BTN_UP 15 |          | 40 ENC_CLK
  //  BTN_NEXT 16 |          | 39 ENC_DT
  //  BTN_PREV 17 |          | 38 ENC_SW
  //  BTN_PLAY 18 |          | 37
  //    LED_PIN 8 |          | 36
  //            3 |          | 35
  //           46 |          | 0
  //            9 |          | 45
  //   I2S_LRC 10 |          | 48
  //  I2S_BCLK 11 |          | 47 SD_CS
  //  I2S_DOUT 12 |          | 21 SPIA_SCK
  // SPIA_MISO 13 |          | 20
  // SPIA_MOSI 14 |          | 19
  //           5V |          | G
  //            G |          | G
  //              |----------|


  /* --- Firmware File --- */
  #define FIRMWARE "Trip5_sh1106_pcm_remote.bin" // "esp32_s3_n16r8", "esp32s3", "Trip5"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "sh1106_pcm_remote"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6pAEP0rZJ56E5SC1nr3DZe1blw-wi5yP3KzQaSVBIUI2jRN__vNUK2mTzvnnJnZ2cPwDu0JyMiE9R4IMBmNnIEcDbzitCw7OrCNwJ7EU-POnvgzY15l7daY-jMjkrHr_wATNhsg4MlI-6HHhIGRXNj2_QQ1bPmJjDvuUCMUzMOiDAXuSOMuor6BgVfk9aY4oJiXQP4CC6imYmnh6an-kCmYMFOBjoT7-xLGbHUOA_ZLncMkOgdemAbwz4S8wZ6CeTriAZggPU1lL7QouBg-41DtFqfVTb7Th2JXdwWY0AB5BxlxV0u6BAKOjR0Q-1yGQMAefRGh5EiMwQTuUC09FwiMnQukAiHWc0dqL0wUZn_KUs-owP72RRcxRXgP5sUOrL5AD2tHP89Ipoimtw4RsKe3NhGwH2-9ImBProYRsB9uXSOAyRfLCEy_bCMwfoQPE_IdGtNfrljU8-cKHqxYjBd0hyM6qLjP_oQBAwI022ebzHK7Ktt3ZQ4mUBHSpVYpEyt2LQkDpqngdKllyhVdXBV8m-BSaY_N3UQoncTo6rbrmpZY1kvZbY_rYV7vrO5QNg_Wa7Fuu6wr631rHYqqyNqitaqsK9rO2tSv-6rONp-pg0O2KetBU2VvVdl2w7w94aNlbycPnq4zSE_LRTKfi5uJ5SJM9SyZz1k8c-Nv_CrRPlPslvbdWGmp3FujZKAibQOBPBs2dV0N910zrA8vF8kBAt_4VSgSn-nIfcJZnrOqxUYpc9WCxVq42H08Hk7Gj_12fAkhftTBZDR8mN7jAqZ8zrWkbqBnTCody36T-7k-TDj1_4CnZYSsi9T6DQgo9A1MKI5AMPfjPw"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             21
  #define SPIA_MISO            13
  #define SPIA_MOSI            14

  /* --- Display --- */
  #define DSP_MODEL            DSP_SH1106
  #define I2C_SDA              42
  #define I2C_SCL              41

  /* --- Audio Decoder --- */
  #define I2S_DOUT             12
  #define I2S_BCLK             11
  #define I2S_LRC              10

  /* --- Inputs --- */
  #define ENC_CLK              40
  #define ENC_DT               39
  #define ENC_SW               38
  #define ENC_STEPS            4         /* rotary encoder steps (default 2) */
  #define BTN_PLAY             18
  #define BTN_PREV             17
  #define BTN_NEXT             16
  #define BTN_UP               15
  #define BTN_DOWN             7

  /* --- Peripherals and Build Options --- */
  #define LED_PIN              8
  #define LED_INVERT           true      /* inverted LED behavior */
  #define SD_CS                47
  #define SD_SPI               'A'       /* assign SD to SPI bus */

  /* --- User Defaults --- */
  #define TIMEZONE_NAME        "Canada/Atlantic"
  #define TIMEZONE_POSIX       "AST4ADT,M3.2.0,M11.1.0"
  #define CLOCK_TWELVE         true
  #define ONE_CLICK_SWITCH     true
  #define PLAYLIST_DEFAULT_URL "https://github.com/trip5/webstations/releases/latest/download/trip5-radio-playlist.csv" /* downloaded on fresh install */
  #define SS_PLAYING           true
  #define SD_SHUFFLE           true
  #define SHOW_BUFFERBAR       true
  #define SHOW_VU_METER        true
  #define SMART_START          true
  #define SNTP_1               "ca.pool.ntp.org"
  #define SNTP_2               "pool.ntp.org"
  #define VOLUME_PAGE          false
  #define WEATHER_LAT          "44.64738" /* latitude */
  #define WEATHER_LON          "-63.5802" /* longitude */
  #define WIFI_SCAN_BEST_RSSI  true

#endif // SH1106_PCM_REMOTE

#if defined(SH1106_PCM_1BUTTON)

  // ESP32-S3-DevKitC-1 N16R8 (16MB Flash 8MB PSRAM)
  // Display: SH1106 (I2C OLED)
  // Audio Decoder: I2S (PCM I2S Decoder)
  // SPI Bus A: SD Card Reader
  //
  //              |----------|
  //          3V3 |          | G
  //          3V3 |          | 43
  //           -1 |          | 44
  //            4 |          | 1
  //            5 |          | 2
  //            6 |          | 42 I2C_SDA
  //    ENC_CLK 7 |          | 41 I2C_SCL
  //    ENC_DT 15 |          | 40
  //    ENC_SW 16 |          | 39
  //  BTN_NEXT 17 |          | 38
  //           18 |          | 37
  //            8 |          | 36
  //            3 |          | 35
  //           46 |          | 0
  //            9 |          | 45
  //   I2S_LRC 10 |          | 48
  //  I2S_BCLK 11 |          | 47 SD_CS
  //  I2S_DOUT 12 |          | 21 SPIA_SCK
  // SPIA_MISO 13 |          | 20
  // SPIA_MOSI 14 |          | 19
  //           5V |          | G
  //            G |          | G
  //              |----------|


  /* --- Firmware File --- */
  #define FIRMWARE "Trip5_sh1106_pcm_1button.bin" // "esp32_s3_n16r8", "esp32s3", "Trip5"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "sh1106_pcm_1button"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66UiBNoID8FhynWDgXxQb2opUVQrZESklEDFVV9d9XE0qL-uQ558yM54z9Bt0ZyMiG7QEIMJmOvIEcDYLyvKwMHbhW7E6ymXXnTqK5FdZ5t7dm0dxKZeZHP8CG3Q4IBDLVURIwYWEkF657P0ENW16Qdcc9aiWCBViUo8A9ad2lNLIwCMqi2ZVHFIsKyB9gMdVULB08A9UfcgM2zFWsY_ZTwV8bihYzZaCp7GGH0MfwH17Q7fFm3RbP2t2ejGkOYEML5A1kyn0t6RIIeC7YFxxxmQABd_RJJJIjMQYbuEe1DHwgMPaukAqEWM89qYNkpTD7Iks9pwL7u1ddZBThPdhXb0Bg-oGCvvThA8kNosmtWwIu5l68EhhP4d2G4hnN9BWKpT0PNggWaB6vWaaAmOOptEHxiP1OYgYEaH7Id7njmzo_mKoAG6hI6FKrDRNrTMAKsCGJmaaC06WWG67o4ktJhf9LcKl0wEJ_JZReZbiHvTFtRxznqTL703ZYNM-OOVbtg_NSbjuTm6o5dM6xrMu8Kzunzk3ZGWfXvBzqJt9dUgfHfFc1g7bOX-uqM8OiO6NlmjEW61Dw9GsIKTXOwePHGy7QcrEKQ3FjQy6SjZ6vwpBlcz_7xq9XOmKK3dKRnyktlY-7-yRjlWoXCBT5sG2aengw7bA5Pl0lDwh849eJWEVMp_7jzSwb5qsFy7Twsfl4PJyMp6PZrZDEQGAwGQ0fZvf4jTY85FpSP9ZzJpXOZP8f-3bvNpz7nxxomSLrI7V9BQIKdwk2lKfL-7__Bw"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             21
  #define SPIA_MISO            13
  #define SPIA_MOSI            14

  /* --- Display --- */
  #define DSP_MODEL            DSP_SH1106
  #define I2C_SDA              42
  #define I2C_SCL              41

  /* --- Audio Decoder --- */
  #define I2S_DOUT             12
  #define I2S_BCLK             11
  #define I2S_LRC              10

  /* --- Inputs --- */
  #define ENC_CLK              7
  #define ENC_DT               15
  #define ENC_SW               16
  #define ENC_STEPS            4         /* rotary encoder steps (default 2) */
  #define BTN_NEXT             17

  /* --- Peripherals and Build Options --- */
  #define SD_CS                47
  #define SD_SPI               'A'       /* assign SD to SPI bus */

  /* --- User Defaults --- */
  #define TIMEZONE_NAME        "Canada/Atlantic"
  #define TIMEZONE_POSIX       "AST4ADT,M3.2.0,M11.1.0"
  #define CLOCK_TWELVE         true
  #define ONE_CLICK_SWITCH     true
  #define PLAYLIST_DEFAULT_URL "https://github.com/trip5/webstations/releases/latest/download/trip5-radio-playlist.csv" /* downloaded on fresh install */
  #define SCREEN_FLIP          true
  #define SS_PLAYING           true
  #define SD_SHUFFLE           true
  #define SHOW_BUFFERBAR       true
  #define SHOW_VU_METER        true
  #define SMART_START          true
  #define SNTP_1               "ca.pool.ntp.org"
  #define SNTP_2               "pool.ntp.org"
  #define VOLUME_PAGE          true
  #define WEATHER_LAT          "44.64738" /* latitude */
  #define WEATHER_LON          "-63.5802" /* longitude */
  #define WIFI_SCAN_BEST_RSSI  true

#endif // SH1106_PCM_1BUTTON

#if defined(SH1106_VS1053_3BUTTONS)

  // ESP32-S3-DevKitC-1 N16R8 (16MB Flash 8MB PSRAM)
  // Display: SH1106 (I2C OLED)
  // Audio Decoder: VS1053 (SPI Audio Decoder)
  // SPI Bus A: VS1053 (SPI Audio Decoder)
  // SPI Bus B: SD Card Reader
  //
  //                |----------|
  //            3V3 |          | G
  //            3V3 |          | 43
  //  VS1053_RST -1 |          | 44
  //              4 |          | 1 SPIB_MOSI
  //              5 |          | 2 SPIB_MISO
  //              6 |          | 42 I2C_SDA
  //              7 |          | 41 I2C_SCL
  //             15 |          | 40 ENC_CLK
  //   BTN_GOTO1 16 |          | 39 ENC_DT
  //   BTN_GOTO2 17 |          | 38 ENC_SW
  //   BTN_GOTO3 18 |          | 37
  //              8 |          | 36
  //              3 |          | 35
  //             46 |          | 0
  //    VS1053_CS 9 |          | 45
  // VS1053_DREQ 10 |          | 48
  //   SPIA_MOSI 11 |          | 47 SD_CS
  //    SPIA_SCK 12 |          | 21 SPIB_SCK
  //   SPIA_MISO 13 |          | 20
  //  VS1053_DCS 14 |          | 19
  //             5V |          | G
  //              G |          | G
  //                |----------|


  /* --- Firmware File --- */
  #define FIRMWARE "Trip5_sh1106_vs1053_3buttons.bin" // "esp32_s3_n16r8", "esp32s3", "Trip5"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "sh1106_vs1053_3buttons"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb-IwEPwr0T71pEAIoZTzm-M4JSJfFxvQ3elkhSQtkVKCSKCqqv730wYKaZ_smd0djcbrd2hOQCwdNjsgwEVsjQfCGjjFaVG2bGBqoTlNZtqdOQ1sza3SZqvNAluLRUKDH6BDngMBR8QqiBzua3gTc9McTbGGkmek3XljpkU-d3AoxcJKmKN7S7sTsafRY17WmlNkdV4csCMrgfwFHjLF_IWBpyO7Q6xBB1uG6jGSkdm7j3t3C_7pkO1RQjiKiQ42CCl2IXxCC80WvalTg06UtTm2bb1rQIc9kHcQsUeVYAsgYKJ6hwNPREhYVyISHhLoRcSefZkYX_Fl4qJgXwdAB2_MlHAoEJiMPyHzEWL1HBDaJ_Dzhp2OMCc9JuG_kBrdqERIIDBAmUuIqIoN5yyBgIWal0gJWLMvuRIwp1_CJWA-fEmYgIkj53wJTB7gQ4fsBYPre2gPxwJdqZhKNlc8pLbPgcBTWjUF6OBzR3nhiifXXukF_E8UYhNLd2meGrSt0l1bZqAD8yO2UHLN_RU24AToEIVcMd9jCyXWnmTzWyX26W_fE1I53KVLX6plgvlu23bfEMN4LtvtcTPM6hejPZT7e-O12DRt2pb1rjEORVWkTdEYVdoWTWvk9euuqtP83Do4pHlZD_ZV-laVTTvMmhPGwRLOQ-X6XnwzIYRCH1742OMcJeZL1-3C-OTm0VrZS9fliU2Tb_xqqQIueZ8OaCKVkBSzu5KhjBW-X5YO93VdDXftflgfnj9L-JLf-FXkLwOuYvrY87LmVM55onyK4pPJcDp56HbkWohC3LCpNbyfjXB7157rKcFoqGwupEpEt-ad3IcOp95iiBgr-BUxhQ7Y2LN5AwISwwUdiuN5IT7-Aw"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             12
  #define SPIA_MISO            13
  #define SPIA_MOSI            11
  #define SPIB_SCK             21
  #define SPIB_MISO            2
  #define SPIB_MOSI            1

  /* --- Display --- */
  #define DSP_MODEL            DSP_SH1106
  #define I2C_SDA              42
  #define I2C_SCL              41

  /* --- Audio Decoder --- */
  #define VS1053_CS            9
  #define VS1053_DCS           14
  #define VS1053_DREQ          10
  #define VS1053_SPI           'A'       /* assign VS1053 to SPI bus */
  #define VS1053_RST           -1        /* pin RST is attached to (-1 for EN pin) */
  #define VS_PATCH_ENABLE      false     /* Enables VU Meter with VS1053b boards - disabled by default */

  /* --- Inputs --- */
  #define ENC_CLK              40
  #define ENC_DT               39
  #define ENC_SW               38
  #define BTN_GOTO1            16
  #define BTN_GOTO2            17
  #define BTN_GOTO3            18

  /* --- Peripherals and Build Options --- */
  #define SD_CS                47
  #define SD_SPI               'B'       /* assign SD to SPI bus */

  /* --- User Defaults --- */
  #define TIMEZONE_NAME        "Canada/Atlantic"
  #define TIMEZONE_POSIX       "AST4ADT,M3.2.0,M11.1.0"
  #define CLOCK_TWELVE         true
  #define ONE_CLICK_SWITCH     true
  #define PLAYLIST_DEFAULT_URL "https://github.com/trip5/webstations/releases/latest/download/trip5-radio-playlist.csv" /* downloaded on fresh install */
  #define SCREEN_FLIP          true
  #define SS_PLAYING           true
  #define SD_SHUFFLE           true
  #define SHOW_BUFFERBAR       true
  #define SHOW_VU_METER        true
  #define SMART_START          true
  #define SNTP_1               "ca.pool.ntp.org"
  #define SNTP_2               "pool.ntp.org"
  #define VOLUME_PAGE          true
  #define WEATHER_LAT          "44.64738" /* latitude */
  #define WEATHER_LON          "-63.5802" /* longitude */
  #define WIFI_SCAN_BEST_RSSI  true

#endif // SH1106_VS1053_3BUTTONS

#if defined(ST7735_PCM_1BUTTON)

  // ESP32-S3-DevKitC-1 N16R8 (16MB Flash 8MB PSRAM)
  // Display: ST7735 (SPI TFT)
  // Audio Decoder: I2S (PCM I2S Decoder)
  // SPI Bus A: ST7735 (SPI TFT)
  // SPI Bus B: SD Card Reader
  //
  //              |----------|
  //          3V3 |          | G
  //          3V3 |          | 43
  //   TFT_RST -1 |          | 44
  //            4 |          | 1
  //            5 |          | 2
  //    I2S_LRC 6 |          | 42 BTN_NEXT
  //   I2S_BCLK 7 |          | 41
  //  I2S_DOUT 15 |          | 40 ENC_CLK
  //           16 |          | 39 ENC_DT
  //           17 |          | 38 ENC_SW
  //           18 |          | 37
  //            8 |          | 36
  //            3 |          | 35
  //           46 |          | 0
  //     TFT_CS 9 |          | 45
  //    TFT_DC 10 |          | 48
  // SPIA_MOSI 11 |          | 47 SD_CS
  //  SPIA_SCK 12 |          | 21 SPIB_SCK
  // SPIB_MISO 13 |          | 20
  // SPIB_MOSI 14 |          | 19
  //           5V |          | G
  //            G |          | G
  //              |----------|


  /* --- Firmware File --- */
  #define FIRMWARE "Trip5_st7735_pcm_1button.bin" // "esp32_s3_n16r8", "esp32s3", "Trip5"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "st7735_pcm_1button"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPbbqMwFPwVdJ66Egkl5LZ-A2MSK-Yi7CTbXa0sQmiLRAMKTqqq6r-vTFIadZ_sGZ_LeHz8Du0ZkGPC7gAICE-c0YA7A784r0qFB7YR2dN0btzZ09Azgiprn4156BkJT93wB5iw3wMCnycyjH3CDL3jYjZzJmBCpkvSETfuEhwaeuMXeb0vjjoxLwH9ARJhidnK0qsvuoVvwQRPRDIivwT8NSFvdCT3JeYdbDV0dZCGj7pJq3RL2eQv0t6dlKoPYEID6B14Ql3J8QoQ2CMwLzikPAYEo8mkZ2JOdYh9IbxryqjH1xTb6YlrxhhMEIGQPtbo_oowBwQ_ryDlAhAMdC0vpYuliAjnMqFRr4GOuPTjtQ6zP7GHmZYwu0KW6gZTMD89AwRj3e5iHSBwdL-rgwic-a2NCMbd7TsTEYxn8GFC_qId6hWq46n4X-GF1e_q0zCk0UKSyPUY8QHBY1a1BZjAiC9ptCFpX0XQkPyOIwIIcHbI9pnlqio7qDIHEzCL8UqKLWEbHaAzwIQ4IhIzileSb6nAy6-ThLkPjHIhfRK4aybkOmWA4FmppkWW9VSq59NumNcvljqWzcR6LXatylRZH1rrWFRF1hatVWWqaJW1r18PVZ3tL6GDY7Yv60FTZW9V2aph3p61SzglJJIBo8mXCO0Hcx9otLjhfMmX6yBgN9fgy3grvXUQkNRz02_8Zi1DIsgtHbqpkFy42ruejEQibUCQZ8OmrqvhQTXD-vj0eTQCBN_4TczWIZGJu7jRsiWuWJJUMrebgPFwOp51c9EfxHoGB1NnOJnf6wHZ0oBKjt1IeoTrueiGvCv3YcK5-1G-5IlmPU3t3gCB0F6CCcXp8v4f_wA"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             12
  #define SPIA_MISO            255
  #define SPIA_MOSI            11
  #define SPIB_SCK             21
  #define SPIB_MISO            13
  #define SPIB_MOSI            14

  /* --- Display --- */
  #define DSP_MODEL            DSP_ST7735
  #define TFT_DC               10
  #define TFT_RST              -1        /* pin RST is attached to (-1 = EN pin) */
  #define BRIGHTNESS_PIN       255       /* pin that controls brightness / backlight (255 = unused) */
  #define DSP_DIMMING_ENABLED  false     /* enable screen dimming (depends on brightness pin) */
  #define TFT_CS               9         /* pin CS is attached to (255 = tied to GND) */

  /* --- Audio Decoder --- */
  #define I2S_DOUT             15
  #define I2S_BCLK             7
  #define I2S_LRC              6

  /* --- Inputs --- */
  #define ENC_CLK              40
  #define ENC_DT               39
  #define ENC_SW               38
  #define BTN_NEXT             42

  /* --- Peripherals and Build Options --- */
  #define SD_CS                47
  #define SD_SPI               'B'       /* assign SD to SPI bus */

  /* --- User Defaults --- */
  #define TIMEZONE_NAME        "Canada/Atlantic"
  #define TIMEZONE_POSIX       "AST4ADT,M3.2.0,M11.1.0"
  #define CLOCK_TWELVE         true
  #define ONE_CLICK_SWITCH     true
  #define PLAYLIST_DEFAULT_URL "https://github.com/trip5/webstations/releases/latest/download/trip5-radio-playlist.csv" /* downloaded on fresh install */
  #define SCREEN_FLIP          true
  #define SS_PLAYING           true
  #define SD_SHUFFLE           true
  #define SHOW_BUFFERBAR       true
  #define SHOW_VU_METER        true
  #define SMART_START          true
  #define SNTP_1               "ca.pool.ntp.org"
  #define SNTP_2               "pool.ntp.org"
  #define VOLUME_PAGE          true
  #define WEATHER_LAT          "44.64738" /* latitude */
  #define WEATHER_LON          "-63.5802" /* longitude */
  #define WIFI_SCAN_BEST_RSSI  true

#endif // ST7735_PCM_1BUTTON

#if defined(ILI9488_PCM_1BUTTON)

  // ESP32-S3-DevKitC-1 N16R8 (16MB Flash 8MB PSRAM)
  // Display: ILI9488 (SPI 480x320 TFT)
  // Audio Decoder: I2S (PCM I2S Decoder)
  // SPI Bus A: ILI9488 (SPI 480x320 TFT)
  // SPI Bus B: SD Card Reader
  //
  //                  |----------|
  //              3V3 |          | G
  //              3V3 |          | 43
  //       TFT_RST -1 |          | 44
  // BRIGHTNESS_PIN 4 |          | 1 SPIB_MOSI
  //                5 |          | 2 SPIB_MISO
  //        I2S_LRC 6 |          | 42 BTN_NEXT
  //       I2S_BCLK 7 |          | 41
  //      I2S_DOUT 15 |          | 40 ENC_CLK
  //               16 |          | 39 ENC_DT
  //               17 |          | 38 ENC_SW
  //               18 |          | 37
  //                8 |          | 36
  //                3 |          | 35
  //               46 |          | 0
  //         TFT_CS 9 |          | 45
  //        TFT_DC 10 |          | 48
  //     SPIA_MOSI 11 |          | 47 SD_CS
  //      SPIA_SCK 12 |          | 21 SPIB_SCK
  //               13 |          | 20
  //               14 |          | 19
  //               5V |          | G
  //                G |          | G
  //                  |----------|


  /* --- Firmware File --- */
  #define FIRMWARE "Trip5_ili9488_pcm_1button.bin" // "esp32_s3_n16r8", "esp32s3", "Trip5"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "ili9488_pcm_1button"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVNrb5swFP0r6H7aJBKaZ1N_A2MaK-Yx7CTrpskihLVINKBAUlVV__t0CXmo-2Sfc-6L48sH1EcgIxM2OyDAZDQa9uSo52bHRd7Q3sAIBtN4ZnwbTH3H8IqkfjFmvmNEMrb972DCdgsEXBlpP3SZMPDGBX8Yz2ZgQoI1-VAa3yLqG3hxs7TcZnvMTHMgv4EFVFOxsPB0VXvINZjgqEAH7KeCPyakFUZKV1PZwhqhjUEI_2KTvMixp67SVz3YHJqm3IEJFZAPkBG3taQLIDAYgnnCPpchEBhOJhcmlBxDBifC6VKGF3xOueAuAUxQntIuRXDXISqBwEMHYqmAQA8jnZg_zlXApNQRD4DAGEx0SLvhEoMGkw47VGD7-w6KGMtPwTwbhqnY7OQbEBhht84-AqPZrYcExu3YrYMExvfwaUL6iu5c5mv2h-z_-U4svqrLfZ8Hj5oFtiOYCwRQg5PIgxWLlf6x5PHiqgjmdsq5kOI--xUGDAjQZJdsE8tuimTX5CmYQEVIF1qtmVixa5EwYJoKThdarrmi86sSCftJcKm0yzx7KZRexgIIvDRNVRPLes6bl8Omn5avVrPPq4n1lm3qJmnycldb-6zIkjqrrSJpsrqxtuXbriiT7Sm0t0-2edmriuS9yOumn9ZHtI_GjAXaEzy6DoFGCfuJB483nKvlfOl54uYz5Dxca2fpeSx27PgLv1pqnyl2S_t2rLRUNnp3IQMV6QEQSJN-VZZFf9dU_XL_fJaGQOALvwrF0mc6sh9vZlkzW81ZrIXdrsa4Px3ftwtzEUJczd501J_M7nBz1tzjWlI70A6TuDDt6rflPk04tr-Zq2WErIPU5h0IKPQSTMgOp_f__Ac"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             12
  #define SPIA_MISO            255
  #define SPIA_MOSI            11
  #define SPIB_SCK             21
  #define SPIB_MISO            2
  #define SPIB_MOSI            1

  /* --- Display --- */
  #define DSP_MODEL            DSP_ILI9488
  #define TFT_DC               10
  #define TFT_RST              -1        /* pin RST is attached to (-1 = EN pin) */
  #define BRIGHTNESS_PIN       4         /* pin that controls brightness / backlight (255 = unused) */
  #define DSP_DIMMING_ENABLED  true      /* enable screen dimming (depends on brightness pin) */
  #define DSP_INVERT_QUIRK     true      /* fixes display inversion quirk (very common in IPS models) */
  #define TFT_CS               9         /* pin CS is attached to (255 = tied to GND) */

  /* --- Audio Decoder --- */
  #define I2S_DOUT             15
  #define I2S_BCLK             7
  #define I2S_LRC              6

  /* --- Inputs --- */
  #define ENC_CLK              40
  #define ENC_DT               39
  #define ENC_SW               38
  #define BTN_NEXT             42

  /* --- Peripherals and Build Options --- */
  #define SD_CS                47
  #define SD_SPI               'B'       /* assign SD to SPI bus */

  /* --- User Defaults --- */
  #define TIMEZONE_NAME        "Canada/Atlantic"
  #define TIMEZONE_POSIX       "AST4ADT,M3.2.0,M11.1.0"
  #define CLOCK_TWELVE         true
  #define ONE_CLICK_SWITCH     true
  #define PLAYLIST_DEFAULT_URL "https://github.com/trip5/webstations/releases/latest/download/trip5-radio-playlist.csv" /* downloaded on fresh install */
  #define SCREEN_FLIP          true
  #define SS_PLAYING           true
  #define SD_SHUFFLE           true
  #define SHOW_BUFFERBAR       true
  #define SHOW_VU_METER        true
  #define SMART_START          true
  #define SNTP_1               "ca.pool.ntp.org"
  #define SNTP_2               "pool.ntp.org"
  #define VOLUME_PAGE          true
  #define WEATHER_LAT          "44.64738" /* latitude */
  #define WEATHER_LON          "-63.5802" /* longitude */
  #define WIFI_SCAN_BEST_RSSI  true

#endif // ILI9488_PCM_1BUTTON

#if defined(ILI9488_PCM_1BUTTON_FULL)

  // ESP32-S3-DevKitC-1 N16R8 (16MB Flash 8MB PSRAM)
  // Display: ILI9488 (SPI 480x320 TFT)
  // Audio Decoder: I2S (PCM I2S Decoder)
  // SPI Bus A: ILI9488 (SPI 480x320 TFT)
  // SPI Bus B: SD Card Reader
  //
  //                  |----------|
  //              3V3 |          | G
  //              3V3 |          | 43
  //       TFT_RST -1 |          | 44
  // BRIGHTNESS_PIN 4 |          | 1 SPIB_MOSI
  //                5 |          | 2 SPIB_MISO
  //        I2S_LRC 6 |          | 42
  //       I2S_BCLK 7 |          | 41
  //      I2S_DOUT 15 |          | 40 ENC_CLK
  //               16 |          | 39 ENC_DT
  //       RTC_SDA 17 |          | 38 ENC_SW
  //       RTC_SCL 18 |          | 37
  //                8 |          | 36
  //                3 |          | 35
  //               46 |          | 0
  //         TFT_CS 9 |          | 45
  //        TFT_DC 10 |          | 48
  //     SPIA_MOSI 11 |          | 47 SD_CS
  //      SPIA_SCK 12 |          | 21 SPIB_SCK
  //      BTN_NEXT 13 |          | 20
  //        IR_PIN 14 |          | 19
  //               5V |          | G
  //                G |          | G
  //                  |----------|


  /* --- Firmware File --- */
  #define FIRMWARE "Trip5_ili9488_pcm_1button_full.bin" // "esp32_s3_n16r8", "esp32s3", "Trip5"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "ili9488_pcm_1button_full"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~bVRdj5s6EP0raO5Lr0RCyHf9BsZsrJiPYpPcbe-VRRK2i8SGKJDtVtX-96shCYna5cWcmTMznqMZ_4L6FcjIhM0eCDAZj4Y9Oep5-euyaGjPNkJ7msyNT_Y0cA2_zOpnYx64RiwTJ_gbTNjtgIAnYx1EHhMG_nHBP4_nczAhw5x8KI1PMQ0M_PHybbXLjxi5LYB8AxZSTcXSwtNT7SHXYIKrQh2yfxT8Z8L2gEye6JiHYEKiqJaeY7UnFWCC9DSVLbNGpoPxCJ-wflEWeB192L5oe3Nqmmqvn05lCSYcgPwCGXNHS7oEAvYQkyEOuIyAwHAy6SyR5Eixzwb3EjLs8DWkw5cAMEH5SnsUweCCqAQCny8gkQoI9JDpJvxhoUImZdssgTGYqKD2ohRJ9uSCXSqw_OwCRYLpp2BeBcVQLHbWFQiMsNpFXgKj-b3GBOwRJjorTMAe32RGiFWuahOw553kBMYzeDdh-4JKdr00x1P-Zy9nK06Ix4OAhw-ahY4rmAcE0AdnJw9XLFH6S8qT5c0jmHfxXBMpHrCvUciAAM322S6znKbM9k2xBROoiOhSqzUTK3ZLEoVMU8HpUss1V3Rx88TCeRRcKu0x30mF0mmCrT43zaEmlvW9aJ5Pm_62erGaY3GYWD_yTd1kTVHta-uYl3lW57VVZk1eN9au-rEvq2x3pvaO2a6oeocy-1kWddPf1q8oH00YC7UveHy7BAolnEcePtzZPC0Xqe-LuzbkIlprN_V9lrhO8pt9leqAKXZvDpxEaakc1K4zhirWNhDYZv1DVZX9fXPoV8fvV9cQCPxmX0UiDZiOnYe7u6yZoxYs0cLB5ONxfzqetcPVOSKcqN501J_MB7gca-5zLakTapdJHJh2Tdp07ya84iDhrAWRl7ZNe9IeDWYXKWLkukh8y6-D8IZP0F-7_KnY5wZPtJsqFYXtg2TgN3jz_YHvD_7d_0lK45ZyJlF_9CHJi9ZhRxr63oekOGGrjjT3Zx-ScNs60th3P84knMeO5PgTXOPNTyCgcJ7AhPx0bv39fw"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             12
  #define SPIA_MISO            255
  #define SPIA_MOSI            11
  #define SPIB_SCK             21
  #define SPIB_MISO            2
  #define SPIB_MOSI            1

  /* --- Display --- */
  #define DSP_MODEL            DSP_ILI9488
  #define TFT_DC               10
  #define TFT_RST              -1        /* pin RST is attached to (-1 = EN pin) */
  #define BRIGHTNESS_PIN       4         /* pin that controls brightness / backlight (255 = unused) */
  #define DSP_DIMMING_ENABLED  true      /* enable screen dimming (depends on brightness pin) */
  #define DSP_INVERT_QUIRK     true      /* fixes display inversion quirk (very common in IPS models) */
  #define TFT_CS               9         /* pin CS is attached to (255 = tied to GND) */

  /* --- Audio Decoder --- */
  #define I2S_DOUT             15
  #define I2S_BCLK             7
  #define I2S_LRC              6

  /* --- Inputs --- */
  #define ENC_CLK              40
  #define ENC_DT               39
  #define ENC_SW               38
  #define BTN_NEXT             13

  /* --- Peripherals and Build Options --- */
  #define IR_PIN               14
  #define RTC_SDA              17
  #define RTC_SCL              18
  #define RTC_MODULE           DS1307
  #define SD_CS                47
  #define SD_SPI               'B'       /* assign SD to SPI bus */

  /* --- User Defaults --- */
  #define TIMEZONE_NAME        "Canada/Atlantic"
  #define TIMEZONE_POSIX       "AST4ADT,M3.2.0,M11.1.0"
  #define CLOCK_TWELVE         true
  #define ONE_CLICK_SWITCH     true
  #define PLAYLIST_DEFAULT_URL "https://github.com/trip5/webstations/releases/latest/download/trip5-radio-playlist.csv" /* downloaded on fresh install */
  #define SCREEN_FLIP          true
  #define SS_PLAYING           true
  #define SD_SHUFFLE           true
  #define SHOW_BUFFERBAR       true
  #define SHOW_VU_METER        true
  #define SMART_START          true
  #define SNTP_1               "ca.pool.ntp.org"
  #define SNTP_2               "pool.ntp.org"
  #define VOLUME_PAGE          true
  #define WEATHER_LAT          "44.64738" /* latitude */
  #define WEATHER_LON          "-63.5802" /* longitude */
  #define WIFI_SCAN_BEST_RSSI  true

  /* --- Extra defines --- */
  #define IR_BUTTON_MODE     0xFF0FF0
  #define IR_BUTTON_UP       0xFFCF30
  #define IR_BUTTON_DOWN     0xFF2FD0
  #define IR_BUTTON_PREV     0xFF8F70
  #define IR_BUTTON_NEXT     0xFF4FB0
  #define IR_BUTTON_PLAY     0xFFAF50

#endif // ILI9488_PCM_1BUTTON_FULL

#if defined(ES3C28P)

  // ESP32-S3 ES3C28P (ESP32-S3-N16R8)
  // Display: ILI9341 (SPI 320x240 TFT)
  // Audio Decoder: ES8311 (PCM I2S Mono Decoder)
  // SPI Bus A: ILI9341 (SPI 320x240 TFT)
  //
  //  Pin  Function
  //  ---  --------
  //  -1   TFT_RST
  //  0    BTN_NEXT
  //  1    MUTE_PIN
  //  4    I2S_MCLK
  //  5    I2S_BCLK
  //  6    I2S_DIN
  //  7    I2S_LRC
  //  8    I2S_DOUT
  //  10   TFT_CS
  //  11   SPIA_MOSI
  //  12   SPIA_SCK
  //  15   ES8311_I2C_SCL + TS_SCL
  //  16   ES8311_I2C_SDA + TS_SDA
  //  17   TS_INT
  //  18   TS_RST
  //  38   SDMMC_CLK
  //  39   SDMMC_D0
  //  40   SDMMC_CMD
  //  41   SDMMC_D1
  //  42   RGB_LED_PIN
  //  45   BRIGHTNESS_PIN
  //  46   TFT_DC
  //  47   SDMMC_D3
  //  48   SDMMC_D2


  /* --- Firmware File --- */
  #define FIRMWARE "Trip5_es3c28p.bin" // "es3c28p", "esp32s3", "Trip5"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "es3c28p"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVRdb-IwEPwr1T7dSYFAktLUb8FxwML5uNiB3p1OVoBci8QBImmrqup_P20SCKVvnpn17Hp35XcoX4DYBix3QIDJxLZ60r5h0qaWm9x8OzG9aDhK3e9gwHoNBHyZ6DD2mbjBExf83naGYECOYiaZZtK1h8isNkB-g5Jt-OmgAzWy7REYMFaRjtiDgj8GrA4YnE7GWjBfJzwCA6QfhlRTMTPbU-i3J39Q3ynxjofHv_iGorRXlnsAAw5A3kEm3NOSzoDA0EI7xCGXMRCwbm_PTCw5hmDJKlDap0DAGbWIStQGLUqlAgI9DB2nfDJVEZOyrpaAg47ckjqkAnM6LRw38KSKFP3vWuTHGTq6J1g7Ye4wU6w1xmxNUzW3qJa-h-ToiqUCWcyi5GUMok8ajzDjECtQsn3R0L0cBwF87-UsCDjW5UCAgI1XznPBCLx0Hg8B-77DQ9SHHbYQdwa-jfgOPgxY_cPRnXtdHZ-Lr71uWNw_n4chjyaaRd5YMCwDNWhEHs1ZqvSPjKezTuk629hct_Yri-1rWOxH43piugd-wtYVtk9Y8ZD9iiMGBGi-y9e56VXbfFdtVmAAFTGdabVgYs66guOIaSo4nWm54IpOOyUR3k_BpdI-C7xMKJ2lOOmnqjqUxDQfN9XT87K_2v8zq-PmcGu-FsuyyqvNfleax2Jb5GVRmtu8KsrKXO9fd9t9vm5Ce8d8vdn3Dtv8bbspq_6qfMFpSY0peTTpapC-ltMsCMRFxXIaL_Q4CwKWjr30ip9nOmSKXdKhlyotlYdtPZORSjTuzSrvH_b7bX9XHfr74-NJwhW64uexyEKmE29yUcuCeWrKUi08NHec_si5q3f3LMS4372R3b91BxYu7YIHXEvqRXrMJC5i_UHUfh8GvOCC1ks097DbUz6ZtrNgqQ7ilDIdxhH-Mm0J7S6F3oPmVv2fuAN0Wr4BAYXtBgOK52ZFPv4D"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             12
  #define SPIA_MISO            255
  #define SPIA_MOSI            11

  /* --- Display --- */
  #define DSP_MODEL            DSP_ILI9341
  #define TFT_DC               46
  #define TFT_RST              -1        /* pin RST is attached to (-1 = EN pin) */
  #define BRIGHTNESS_PIN       45        /* pin that controls brightness / backlight (255 = unused) */
  #define DSP_DIMMING_ENABLED  true      /* enable screen dimming (depends on brightness pin) */
  #define DSP_INVERT_QUIRK     true      /* fixes display inversion quirk (very common in IPS models) */
  #define TFT_CS               10        /* pin CS is attached to (255 = tied to GND) */

  /* --- Audio Decoder --- */
  #define I2S_MCLK             4
  #define I2S_BCLK             5
  #define I2S_LRC              7
  #define I2S_DOUT             8
  #define I2S_DIN              6
  #define MUTE_PIN             1         /* pin MUTE is attached to (255 for unused) */
  #define ES8311_I2C_SDA       16        /* may fix volume control on boot */
  #define ES8311_I2C_SCL       15        /* may fix volume control on boot */
  #define USE_ES8311
  #define MUTE_VAL             HIGH      /* enables turning off audio amplifier */
  #define ES8311_MAX_I2S       180       /* maximum I2S value to allow when mapping to ES8311 codec (0..254) */
  #define PLAYER_FORCE_MONO    true      /* forces VU meter to mono mode */

  /* --- Inputs --- */
  #define TS_MODEL             TS_MODEL_FT6336
  #define TS_SDA               16
  #define TS_SCL               15
  #define TS_INT               17
  #define TS_RST               18
  #define BTN_NEXT             0

  /* --- Peripherals and Build Options --- */
  #define RGB_LED_PIN          42
  #define SDMMC_CLK            38
  #define SDMMC_CMD            40
  #define SDMMC_D0             39
  #define SDMMC_D1             41
  #define SDMMC_D2             48
  #define SDMMC_D3             47

  /* --- User Defaults --- */
  #define TIMEZONE_NAME        "Canada/Atlantic"
  #define TIMEZONE_POSIX       "AST4ADT,M3.2.0,M11.1.0"
  #define CLOCK_TWELVE         true
  #define ONE_CLICK_SWITCH     true
  #define PLAYLIST_DEFAULT_URL "https://github.com/trip5/webstations/releases/latest/download/trip5-radio-playlist.csv" /* downloaded on fresh install */
  #define SS_PLAYING           true
  #define SD_SHUFFLE           true
  #define SHOW_BUFFERBAR       true
  #define SHOW_VU_METER        true
  #define SMART_START          true
  #define SNTP_1               "ca.pool.ntp.org"
  #define SNTP_2               "pool.ntp.org"
  #define VOLUME_PAGE          true
  #define WEATHER_LAT          "44.64738" /* latitude */
  #define WEATHER_LON          "-63.58029" /* longitude */
  #define WIFI_SCAN_BEST_RSSI  true
  //#undef ENABLE_OTA_UPDATES

#endif // ES3C28P


/* Congratulations on searching around!  This myoptions.h shows off a multi-environment way to build. */

// It interacts with platformio.ini with a -D[define] to build a bunch of firmwares.  Cool, right?
// Activate multi-environment mode in the generator by inserting an ampersand (&) into the url after the hash.
// For example: .../generator.html#~7Z... becomes .../generator.html#&~7Z...

// Below here contains some of my personal notes.

/* --- Other Useful Options --- */
/* options.h will list even more but it's a big file... */

/* --- Hate the idea of your device reporting to Radio Browser API which stations you like? --- */
//#define RADIO_BROWSER_NO_SEND_CLICKS

/* --- Don't want to see curated lists? --- */
//#define CURATED_LISTS false

/* --- Want your weather in freedom units? --- */
//#define WEATHER_METRIC false
/* --- Can also default specifics */
//#define WEATHER_TEMPERATURE_F true
//#define WEATHER_PRESSURE_MMHG true
//#define WEATHER_WIND_SPEED_UNITS "kmh" // valid: "kmh" or "mph" or "kn" or "m/s"

/* Only use this if you've decided to use your own Github as the source of files */
/* ...or your firmware is not available from Trip5's Github... yet. */
/* Read the notes in the ./builds folder for more detailed information */
//#define GITHUBURL "https://github.com/myid/ehradio" // used by the radio to update firmware and files...

/* Disable automatic runtime downloads from GitHub (ESPFileUpdater) for this board only. */
//#undef ENABLE_OTA_UPDATES // disables OTA updates

/* --- Locales Notes --- */
//#define DSP_LOCALE "de_DE" // sets the display language - see the available options by checking files in locale/display folder 
//#define WEBUI_LOCALE "de_DE" // can set a default WebUI locale different than the display - check locale/webui folder .json files (user-configurable)

/* --- Debug? --- */
/* A normal build prints [ERROR] (something is broken) and nothing else.  Everything below, the [Warning] level included, is extra detail and is off unless you ask for it. */
//#define WARNINGS_LOG           // show [Warning] lines: handled, expected or recoverable events. Never write "0" - a flag is on whatever its value
//#define CORE_MONITOR           // CPU core load plus heap, PSRAM and LittleFS, every 5s
//#define BOOTLOG_TIME           // prefix BOOT lines with the time since power-on
//#define CONFIG_KEY_DEBUG       // every Prefs key and the value written to it
//#define ESPFILEUPDATER_VERBOSE true
//#define WIDGET_DEBUG

/* --- Display --- */
// Display Font:
//#define DISPLAYFONT MATRIXCHUNKY
//#define DISPLAYFONT MATRIXLIGHT
//#define DISPLAYFONT X11

// Clock:
//#define CLOCKFONT CHUNKY6
//#define CLOCKFONT CHUNKY6_PX
//#define CLOCKFONT YO_MONO
//#define CLOCKFONT LEDCLOCK
//#define NIXIE_TUBE

// Other:
//#define EVERYDAY_IS_CANADA_DAY
//#define DEEP_SLEEP_DISABLE

#endif // myoptions_h
