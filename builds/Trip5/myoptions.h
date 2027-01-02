#ifndef myoptions_h
#define myoptions_h

/*        ************************************************************************      */
/*        *        This file must be in the root folder of the sketch !!!        *      */
/*        ************************************************************************      */
/*        . . .  CHECK options.h for full options, examples, and overrides   . . .      */

#define ENABLE_OTA_UPDATES // enables online updates

// This is a multi-environment myoptions.h created by the generator at https://trip5.github.io/ehRadio/myoptions/generator.html
// Here is the full URL for these builds: https://trip5.github.io/ehRadio/myoptions/generator.html#~7Vltb9pIEP4r1tyXnOQEbPNWf_PLOljxW70LtNerVgScBokCip20VZX_fpr12hiC0su1jdocfPHO7Ozb7Mzjx8NXyO_ANFS4_AImsJvFpgsqZLdgFje3mQrZ6i4H891XuFyBCYQmhn5KjVM3u7tYFM6ppkRaLx0oJ1ovtBVvOc2vlUFoKwlNrfBPUGE-BxNcmvAwdkmgYIsONa3dwz6cspSUE193lDggLg6aYoevU-UkcUIFG242W8-zG-ycLcB8ByRyuBNctPDpMvGgE1DBZhFPAutt1UzJWDYj8obJ5iiRDTeeRPBehdkG5wyIyxM_AhWoyx0qOvDwYGHzCjeVX-Nu-Wb2kd9kH9dFBipswPwKNPEtTp0LMEHXcAaUQ5_GYIJm1IqY-qjogAq-7nDqWmBCR69EJ0ARx_s65W48YmhddlNuOwHOr1X9Qeqg2Aa1cgeOrkQXxxqvpEQnKA2aHjJBGzTdZILWb_rKBK23dZgJWrfpNRPQuHKZCYPabSZ0-nCvwuwjOkYszkgi9HKEH41JigtgjIEKzA_JX3FEwARnuprOpy2rWE5XxWIGKjhB7FxwNiHBmGyHxBHhTuA7F5xOfOYMtz14tsCnjLvEs0YB46MUvXpdFJvcbLU-LIrr28uz2fpjq8Bob33KLvNiWizWq7x1ky2zaZ7lreW0yPKiNV9_Wi3X03lpenoznS_Wp5vl9MtykRdns_wOD02FO_3ofLsH6nI6HHle0NgxHcYTbo88j6S2le7pxyMeEkaa6tBKGafMajqKRizhGpgwm55t1uvl2arYnK1vPlRdOpiwp58Qiw1JygML5-l0znqdvoiDuiPG6zvtGWfdQRtDbeJ7PqeOFXGbUMZTKmJW7OBehTsR7S6nCWotuL9XfytwEKFdp_y_SXTt8rYo1qtfLtP7zUQXyVknep24VSL3_0N2li-AY27-vNwcx8EoJDyxzhs48TITdky1dtdQTmjiK9btfLF-WtaexyzWGm290TYeSWcV7P2UvstxJ9woszo_kNYiDR9Pa5n49h4Q2NUIOYNdD_gmDJQOKjP01VZ2hULASKVJyesKDKQqpRgqp9rTiUDp1wZglM5tUIHSw5IrHIKQ5h5KyBhTnljMGXISWbZ4BV5NlznG9hFeXia8yBioIKYkQEKwfzjesH7f6P50HrADHAUu-Q0u8AA09G73qahR4cwWNjDvmce4W7__UapBAoVG8tupfz5kEUFKKkh5uYcmw-juMoz-DsHoPR1AJMEQiHYIHeodltCwv8NSi_fq-mHoR-cSM9wjaPx_OMkPxwg_8F91BoNnBYnFcoFrPgNKHOIW34ERnd8XIWR0iisXHy389chPL7Y9R75xhI5fAjr8VFYWUyY-Alri6QSHao3fQBV-dbtcHqGlWd1A2iQ9LDmTdHP1IVN5-5HPmCMMvZSK5_MxGAyrMHZH4tAu1Yy2rLPVvEaFz1n1DvuMaPPHPLtarDLFT7k9YiyOBPYo-Gt_9ry257X_Xj00GiXCpDRyPOOgEdblayPdcw8aYam_Nhp4_YNGmFi1UcezD88UWG9rI8vrtuEBi1MINRx9kCgnNa8TbO4R8DVENWSKnSNKOKEDQzCiEnEZleZVg3usZxi9g6Cbntu8-Z9OGJZwLVuhK1tu-1AFOMuNmT7YfAfS1qSs02uSspqiPcrKKhoWSqq1y8q6O6ysv0vhBpUoZsK1wxEjFTwiSRNO5duClCj_NLUlVuIqjDZtUNrp86O6vsyoPJG2h8943uZd1GRQXkjFFut7qahlfT2SXEoZ4UBEiZQRAzrbCVzjGaF969lymn3XPtSi-0rtQ3a6PeCOrO_JxrE4_5JeIyHG0NjCtBr650P5HyZJuRenDuFhHCHIyB3IUAqtN9zXBZwM2nB___7-Hw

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66UiBNoJT1W7DNYuFcFBuyF62sELIlUiARSamqqv--mhQK6pPnnDMzHh_PG7QnICMbNgcgwFU88gZqNGDFaVl2dOBaoTtJptadOwlm1rzK2p01DWZWrBI_-AY2bLdAgKnYBBHj0sJILVz3foIatvxA1p3wqBVJzrAoQ0F4yrqLaWBhwIq83hZHFPMSyB_gITVULh08me4PlYINMx2aWPq_LmHC1-cw5D_1OVzF54BFaQh_bcgb7Ck5M7EIwQbFDFW90KLgY_gPh2p3OK1p8r05Fvu6K8CGBsgbqFj4RtElEPBc7IA4ECoCAu7ok4iUQGIMNgiPGsV8IDD2LpBKhFgvPGVYtNKY_SErM6MS-7sXXSYU4T3YFzuw-gIZ1o6-n5FKEU1vHSLgTm9tIuA-3npFwJ1cDSPgPty6RgCTL5YRmH7aRmD8CO825Hs0pr9c87jnzxUiXPMEL-iOz-igFgH_HYUcCNDskG0zx--q7NCVOdhAZUSXRqdcrvm1JAq5oVLQpVGp0HRxVfBtUihtGJ_7K6nNKkFXd13XtMRxnspu97wZ5vXe6Y5l8-C8FJu2y7qyPrTOsaiKrC1ap8q6ou2cbf1yqOps-5E6OGbbsh40VfZalW03zNsTPlr1dorwx3UGxYxarOZzeTOxWkSpma3mc57M_OQLv16ZgGt-Swd-oo3S_q1RKtSxcYFAng2buq6Gh64Z1seni-QBgS98yn294ImRPvYZj4eT8WO_B59ChN83mIyGD9N7XLVUzIVR1A_NjCttEtXvbD_Buw2nftuZUTGyPlKbVyCg0SGwoXgGgrnv_wE"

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66kiFNoBT5zTimRDgXxQb2opUVQrZESklEXKqq6r-vJpQW9clzzpm75w26E9ARge0BKAiVjvyBGg2C8rSsLB94TuxNsqlz402imTOv827vTKOZk6qMRT-AwG4HFAKVmigJhHTQUgvPu52ghinPyLkJfe4kUgQYlKMQ-sq5SXnkoBGURbMrjygWFdA_IGJuuFy6-Aa6f9QGCMx0bGLxU8NfAkWLniowXPWwQ8jQ_IcFuj1WNm3xZLzts7XNAQi0QN9ApSEzii-Bgu8BOeMoVAlQ8EafRKJCJMZAIPS5UQEDCmP_ArlEiPGhr0yQrDR6n2VlZlxifu-iy4wjvAVymQ0o3H-goA-9-0Bqg2hyPS0FD33Ps1IY38M7geIJh-kjtEh7HghIEZgwXotMA7XH55KADiPxO4kFUOD5Id_lLrN1frBVAQS4TPjS6I2Qa3TACCCQxMJwGfKlUZtQ88WXkkr2S4ZKm0DM2Upqs8pwD3tr24667mNl98_bYdE8ufZYtXfuS7ntbG6r5tC5x7Iu867s3Dq3ZWfdXfNyqJt8d3YdHPNd1QzaOn-tq84Oi-6EIyuDJcP44asHFRi1WM3n8qpjtUg2Zraaz0U2Y9k3fr0ykdDimo5Ypo3SDNf0ScY6NR5QKPJh2zT18GDbYXN8vEg-UPjGrxO5ioRJ2cNVLxvB9EJkRjJMPh4PJ-P70fRaSGKgMJiMhnfTW7yYTTgPjeIsNjOhtMlUf3p9uncCp_5oA6NSZBlS21egoHFtQKB8Pn_1-38"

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6JAFP0r5D51ExQRa915G4axEvlaZtTsbjYTBFpJqBgZbZqm_31z0artE3POvfdwOHN5h_YIxDFhvQUCXCTOsCecnlce55VmPduI7HE6Me7scega0zprN8YkdI1EpDT8ASYUBRDwRKLC2OOBgScxs-3BGGsoeULGnT9kRhxwD4cyLCyFPbh3jDuR-AY9FFVjeGXeFOUeO_IKyF_gEVMsmFv49GT3ECswwZWReoxlbN-chzdnB_6ZkO9QQniKiQ62CCl2IXxCC-0Gvalji06Usz5o3WxbMGEH5B1E4lMl2BwI2Kje4dAXMRLOhYiFjwR6EYnvnieGF3yeOCu4lwEwwR8yJTwKBEbDT8gChFg9BYT2Cfy8Yq8j7NENk_JfSA2uVCokEOihzDlEVMWGU5ZAwEHNc6QEnMmXXAnY4y_hErAfviRMwMaRU74ERg_wYUL-gsHdetD7Q4muVEIlmykeUTfgQOApq9sSTAi4p_xoydNLr_RD_ieOsIll26zILKrrbKurHExgQczmSq54sMQGnAAT4ogrFvhsrsTKl2x2rSQB_R34QiqPT-kikGqRYr4brXctsaznSm8O637evFh6X-3urddy3epMV822tfZlXWZt2Vp1pstWW0Xzuq2brDi19vZZUTW9XZ291VWr-3l7xDiEwlf60ePVg_CUmC2m0-67P7lZvFLuYjrlqUvTb_xyoUIu-S0d0lQqISnGdCEjmSi8qjzr75qm7m_1rt_snz9LeGnf-GUcLEKuEvp442XFqZzxVAUUxUej_nj00K3DpRBHuExjp38_GeCirvyprwSjkXK5kCoV3UZ3ch8mHG92QCRYwb8OU-iAiz3rNyAgMUcwoTyc7v7jPw"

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPZbqMwFP0VdJ9mJBJKyDZ-YzGNFbMIO8ksGlmE0BaJhig4qaqq_z66JKVR58k-526H48sbtGcgjgnbPRCgInVGA-EMgvK8rLQ_sI3YnmZz45s9jTwjrPP2yZhHnpGKzI2-gwm7HRAIRKqiJKDcwJuQs5kzARNybMlGwviW-pGBl6Asml15xMKiAvIHaOwrny8tPAPZHWIDJngyVjH9KeGvCcUBM0WgfNHBFqGLSQgfcEircaQ6FM_K3p60bvZgwgHIG4iUuUr4SyBgj8C84IiJBAiMJpOeSQTDFPtCeNeSUY-vJbbTE9eKMZggQ6kCH9HdFfkCCPy4gkxIIDDAXl7G7hcypkKolMW9BjYSKkhWmGZ_YM_nKGF2hTzDAVMwPzwDAmMcd7EOCDg47-ogAWd-ayOBcff1nYkExjN4N6F4Rod6hfp4Kv9XeGHxXQMWRSy-VzR2PU4DIPCQ120JJnAaKBavadZ3kSyiv5OYAgE_3-e73HJ1ne91VYAJPk_8pZIbyteYgBVgQhJT5XPmL5XYMOkvPiMpd39xJqQKaOiuuFSrjAOBJ60PLbGsx0o_nbbDonm29LE6TKyXctvqXFfNvrWOZV3mbdlada7LVlu75mVfN_nukjo45ruqGRzq_LWuWj0s2jO6JBSOZPH9pwYRKLFYhSG_USwWyUZ5qzCkmedmX_j1SkVU0ls6cjOphHTRpp6MZapsIFDkw0PT1MO9Pgyb4-NHaAQEvvDrhK8iqlL3_kbLhrpyQTPF3e6xx8PpeNatQB9IcN0GU2c4md_hLmxYyJTw3Vh5VOAKdPvctXs34dz9PIESKbIeUttXICDRNjChPF2e-v0f"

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPZbqMwFP0VdJ86EgklW1O_sZjGilkGm2QWjSxCmBaJBhRIqqrqv48uIYs6T_Y55246vv6A5ghkrMNmBwSoiMajgRgP3Py4LFpnYGqBOYvn2p05823NK9PmRZv7thaJ2PK_gQ7bLRBwRaT80KVcwxvj7HEyn4MOKdZkI6HdRY6v4cXNs2qb7zEzK4D8Bho4yuFLA09XdodYgw62DFRAf0j4o0NWY6RwlSM62CC0MAjhX2xSlAX2VHX2qszNoW2rHehQA_kAETFLCWcJBMwR6CfsMxECgdF0emFCwTDEPBF2nzK64HPKBfcJoIP0pHIdBPc9cgQQeOxBLCQQGGCkHbOnhQyoECpiARCYgI4OKTdMMMic9th2OLZ_6CGPsfwM9LNhmIrNTr4BgTF26-0jMJ7fekhg0o3dOUhg8gCfOmSv6M5lvnZ_yP-f78Tiq7rM91nwpGhg2Zy6QAA1OIksWNFYqu8Ji5dXhVO3V86FJPPprzCgQMBJd-k2Nay2THdtkYEODg-dpZJrylf0WiQMqHI4c5ZKrJl0Flcl4tZPzoRULvWshEuVxBwIvLRt3RDDeC7al8NmmFWvRrsv6qnxlm-aNm2LatcY-7zM0yZvjDJt86Y1ttXbrqzS7Sl0sE-3RTWoy_S9LJp2mDVHtE8obMmCp-sMwlVikXgev5lYLMK1shPPo7FtxV_4VaJ8Kukt7VuxVEJaaNOFDGSkTCCQpcO6qsrhrq2H1f75LI2AwBd-FfLEpyqynm5mWVNLLmisuNVtwWQ4mzx0u3ERQtzCwWw8nM7vcUnWzGNKOFagbCpwN7ot78p96nDsfpSrRISsjdTmHQhItA10yA-np_78Bw"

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~bVTbjqM4EP0VVPsyK5EQch-_gTEdK9wGm2RnL7IIoaeRaIgC6enRqP99VYSQ1kzzYp-qU1WuQ9k_oXkBMtPhUAEBJqLZdCRmIyd_2RYtHZlaYC7jtfbJXPq25pZp86StfVuLRGz5f4IOxyMQcESk_NBhnoY77vHP8_UadEgxJ58K7VNEfQ03Tp7Vx_yMkVkB5B9gAVXU2xq4OrJbxB50sGWgAvaXhP90yE7I5LGKeAA6xJIq4VhGt1IPdBCOoqJjNsi0MB7hI9YvygKPo07ZszIPl7atK_V4KUvQ4QTkJ4iIW0rQLRAwp5gMsc9FCASmi8VgCQVHink12H3IdMC3kAH3AaCDdKVyKIJJj6gAAp97EAsJBEbItGP-sJEBE6JrlsAcdFRQOWGCJHPRY5t6WH7VQy_G9EvQb4JiKBa76goEZlitl5fAbP1eYwLmDBNdFSZgzu8yI8QqN7UJmOtBcgLzFbzpkD2jkkMv7fmS_97L1YoT4nDf58GDYoFle8wBAuiDq5MHOxZL9SXh8fbu8ZjTe26JJPfZ32HAgABNq_SYGlZbplVbZKAD9UK6VXLPvB27JwkDpqjH6VaJPZd0c_dEnvXV40Iqh7lW4kmVxNjqU9ueGmIY34r26XIYZ_Wz0Z6L08L4nh-aNm2LumqMc17maZM3Rpm2edMax_p7Vdbp8UodndNjUY9OZfqjLJp2nDUvKJ9QWJIHD_czCEeJTeK63rsTi024V3biuiy2rfgX-y5RPpPsvdm3YqmEtFCmwRjISJlAIEvHp7oux1V7GtfnbzfXFAj8Yt-FXuIzFVkP786yZ5bcsFh5Fiafz8fL-aqbo8ER4vCMlrPxYj3Be7DnLleCWoGymcDZ6G5El-5NhxecGRwrP3SSrmlHmLPJqpciQq6NxNf89s9f8bX545g_FlWu8VjZiZRh0L09Gn6TV9eduO7k3-p3UhJ1lCuJurMPSU64DwbS1HU-JEUx2w2ktbv6kIQXayDNXfvjTJ71dSBZ7gJv7OEHEJA4OqBDfrm2_vY_"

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVRdb-IwEPwr1T7dSYGQhFLqt8RxwML5uNiB3p1OVghci8QRRNJWVdX_floSCKVvnpn17Hp35XeoXoA4Bix3QIDJxLF70rlh0qH2OLn5dmJ6kTVKx9_BgNUKCPgy0WHsM3GDJy74vTO0wIAcxUwyzeTYsZApNkB-g5Jt-OmgAzVynBEY4KlIR-xBwR8Dij0GpxNPC-brhEdggPTDkGoqZmZ7Cv325A-Odyq84-LxL75hXTmFPd6DAXsg7yAT7mpJZ0DAstEOcchlDATs29szE0uOIViyCpT2KRAYjlpEJWqDFqVSAYEehnopn0xVxKQ8VktgiI7cljqkAnMOW-g18KSKFP3vWuTHGTqOT_DohLnDTLHWGLM1TdXcplr6LpKjK5YKZDGLkpcxiD5pPMKMFlagZPsia3w5DgL43stZEBjalwMBAg5eOc8FI_DSeTwEnPsOW6hbHbYRdwa-g_gOPgwo_uHozr2uD8_rr71uWNw_n4chjyaaRa4nGJaBGjQij-YsVfpHxtNZp3SdbWyuW_uVxfY1LPajcT0x3QM_YfsKOyeseMh-xREDAjTf5avcdOttvqs3BRhARUxnWi2YmLOu4DhimgpOZ1ouuKLTTkmE-1NwqbTPAjcTSmcpTvqprvcVMc3HTf30vOwX5T-zPmz2t-brelnVeb0pd5V5WG_XebWuzG1er6vaXJWvu22Zr5rQ3iFfbcrefpu_bTdV3S-qF5yW1JiSR5OuBulrOc2CQFxULKfxQntZELDUc9Mrfp7pkCl2SYduqrRULrb1TEYq0bg3Rd7fl-W2v6v3_fLweJJwha74eSyykOnEnVzUsmCumrJUCxfNh8P-aHh33N2zEON-90ZO_3Y8wC1f8IBrSd1Ie0ziHh7_h6PdhwEvuJ_HHZq72Owpn0zbUbBUB3FKmQ7jCD-ZtoJ2lUL3QXP7-J2MB-i0fAMCCrsNBqyfmw35-A8"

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
  #define WEATHER_LON          "-63.5802" /* longitude */
  #define WIFI_SCAN_BEST_RSSI  true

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
//#define MQTT_DEBUG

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
//#undef ENABLE_OTA_UPDATES // disables OTA updates

#endif // myoptions_h
