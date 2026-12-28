#ifndef myoptions_h
#define myoptions_h

/*        ************************************************************************      */
/*        *        This file must be in the root folder of the sketch !!!        *      */
/*        ************************************************************************      */
/*        . . .  CHECK options.h for full options, examples, and overrides   . . .      */

// This is a multi-environment myoptions.h created by the generator at https://trip5.github.io/ehRadio/myoptions/generator.html
// Here is the full URL for these builds: https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6pAEP0rZJ56E5SC1nr3DZa1blw-wi5yP3KzQaSVBMUItWka__vNUK2mTztnzsxh9uzwAe0RiGPCagcEmIxHzkCOBn55XFQdHdhGaE-SqXFnTwLPmNV5uzGmgWfEMnGDH2DCeg0EfBnrIPKZMDCSc9u-nyCHkp_IuOMONSLBfGzKkeCONO5iGhgY-GXRrMsDkkUF5C-wkGoqFhaevuoPmYEJngp1LNzflzBhy3MYsl_qHKbxOfCjLIR_JhR71BTM1zEPwYTkydNXJH1NZV_WYpmL4TOO2G5wdr0vtvpQbpuuBBNW70BAHar9A5iwB_IBMuaulnQBBBwb5RAHXEZAwB59JSLJMTEGE7hDtfRdIDB2LpAKhNjPHan9KFVY_UlL7VGB-vaFFwlFeA_mxSnsvkAfe0c_z0hmiKa35hGwp7cOErAfb20kYE-uXhKwH24NJYDFF_8ITL85SmA8_bKVwPgRTiYUW_Sqn0exuM-fRXi4ZAl-szu8osOKB-xPFDIgQPNdvs4tt6vzXVcVYAIVEV1olTGxZNeWKGSaCk4XWmZc0fmVwesKLpX22cxNhdJpgkZvum7fEst6qbrN62pYNFurwze13spV2-Vd1exa61DWZd6WrVXnXdl21rp529VNvv4sHRzyddUM9nX-XldtNyzaI15a9g7z8Ok6g_S1nKezmbiZWM6jTHvpbMYSz02-5ZepDphit-nATZSWyr01SoYq1jYQKPLhvmnq4a7bD5vDy4VygMC3_DISacB07D7hLM953aJQxlw1Z4kWLqqPx8PJ-LFfmC8iwlcdTEbDh-k97mTGZ1xL6obaY1LpRPbL3c91MuHY_xa-ljFmXTid_gM&~XVLbbuIwEP2VaJ66UiBNoID8FhynWDgXxQb2opUVQrZESklEXKqq4t9XE0qL-uQ558yM54zmHboTEM-G7QEIMJmOvIEcDYLytKwMHbhW7E6ymXXnTqK5FdZ5t7dm0dxKZeZHP8CG3Q4IBDLVURIwYWEkF657P0ENW16Qdcc9aiWCBViUo8A9ad2lNLIwCMqi2ZVHFIsKyB9gMdVULB18A9U_cgM2zFWsY_ZTwV8bihYzZaCp7GGH0MfwH37Q7fFn3RbP2t2-GNMcwIbtGxBQx6p9ABtaIO8gU-5rSZdAwHPBvuCIywQIuKNPIpEciTHYwD2qZeADgbF3hVQgxHruSR0kK4XZF1nqORXY373qIqMI78G-GgUC0w8U9KU434drAu7k1joBF3MvxgmMp3C2oXhGM32FYmnPgw2CBZrHa5YpIOb4UtqgeMR-JzEDAjQ_5Lvc8U2dH0xVgA1UJHSp1YaJNSZgBdiQxExTwelSyw1XdPGlpML_JbhUOmChvxJKrzLcw96YtiOO81SZ_ct2WDTPjsGVO6_ltjO5qZpD5xzLusy7snPq3JSdcXbN66Fu8t0ldXDMd1UzaOv8ra46Myy6E1qmGWOxDgVPv4aQUuMcPH684QItF6swFDc25CLZ6PkqDFk297Nv_HqlI6bYLR35mdJS-bi7TzJWqXaBQJEP26aphwfTDpvj01XygMA3fp2IVcR06j_ezLJhvlqwTAsfm4_Hw8l4OprdCkkMBAaT0fBhdo9ntOEh15L6sZ4zqXQm-3vs251tOPWXHGiZIuvD-fwf&~XVNdb6JAFP0r5D51ExQRa915G4ZRJ_K1zKjZ3WwmqLSSUDGCNk3jf99ctEr7xNxz7j0czlw-oDoB6Zuw2gEBLmOn35FOx8tOs7xmHdsI7WEyMh7sYeAa4yKttsYocI1YJjT4ASZsNkDAk7EOIo_7Bp7k1LZ7Q-RQ8lIZD6LPjMjnHg6lSCyk3Xt0jAcZC4MeN3lpeNm63GQH7FjnQP4CD5lm_szCp6eah1yCCa4K9SRSkd0691tnB_6ZsN6jRDJxtc89HYsQTJCeZrIhKyQpzmD5jIaqLTrVpwp9aWd1rOtyV4EJq3cgoA75_hFM2AP5ABkLqiWbAQEbX9zUgZARAs4NiKRAAG3KWLjXif6tvk5cFdzbAJgg-kxLjwKBQf-zZD6WyF6yw28h8PNeew1gD1pIwn8h1LtDiVRAoIMy13xRFRsuMQMBBzWvaRNwRl8iJ2APv-ROwH76Ej4BG0fa0RMYjG75Exg8wdmE9Stm2bZVH44ZGtUxVWyqeUhdnwOB57SoMjAB5US44MmtV4mA_4lCbGLpLt2kFq2LdFfnazCB-RGbabXk_gIbcAJMiEKumS_YTMulUGx6Z2Kf_vaFVNrjYzr3lZ4nGPm2rvcVsayXvN4eV911-WrVuA3WW7aq6rTOy11lHbIiS6ussoq0zqra2pRvu6JMN5fWziHd5GVnX6TvRV7V3XV1wjhYwnmox76I7yak1OhDhJMW5mk5nY_HTRif2DRaanc-HvPEpck3fDHXAVe8DQc0UVoqitndwFDFGq90nXb3ZVl0d_W-Wx5ePim83G_4IvLnAdcxnbS8LDlVU55on6L4YNAdDp6atbkREe5AZ-h0H0c9XOilGAstGQ21y6XSiWw2v5E7m3BqLYaMkcFfFVNoChfO5_8&~ZVPbbuIwFPyV6Dx1pUAaoMD6LXEcsHAuig1sd7WyQkhbpJQg4lJVFf--OuFS1H2yz5zbeDT-hOYApGfDagsEmEz7vY7sd4LyMNsY2nGt2B1mY-vOHUa-FVZ582KNI99KZeZFP8CG9RoIBDLVURIwYeFNqtGo_wA25DiS96R1l9LIwktQFvW63GNjsQHyB1hMNRUzB89AtYdcgg2-inXMfin4a0Oxw8ps4mvBAp3yGGyQgaayTTaY9LAFwydc2RgkoHfFq3ZXb8bUW7Bh9QEE1H6zQ2Y7IJ8gU-5pSWdAwO3hTIwjLhMg0Ht4uCKJ5FjingD_3NK7xucWt38Fzh0DsEGFSgcUo_tzRCUQ-HkOMqmAQAdn-RmfTFXMpGzfeOHAe1IHyRzL3EvsU4EURudQZLhgCPZFTiAwwHUnVYFAH_edxSXQH98qTGCAr7_Vl8BgfBWZwGAERxuKVxTtStrs38r_SZ9QdEHAo4jHE81izxcsAAJPedWUYANu4fGCZdcpikfsdxIzIEDzbb7OHc9U-dZsCrCBioTOtFoyscAC7AAbkphpKjidabnkik6_MqnwHgWXSgcs9OZC6XkmgMCLMbuGOM7zxry8rbpF_eoYdIPzXq4ak5tNvW2cfVmVeVM2TpWbsjHOun7fVnW-PpV29vl6U3d2Vf5RbRrTLZoDqkQzxmIdCp5-kUA9hPfI48kNFmg5nYehuHmGnCZL7c_DkGW-l33DF3MdMcVu4cjLlJbKQ-2uYKxS7QKBIu_u6rrqbs2uW--fL6keEPiGLxIxj5hOvckNlyXz1JRlWnitKQbd4WDUWuWaSNAanWG_-zC-R88seci1pF6sfSbRF63v23FHGw7tJwu0TBH14Xj8Bw&~ZVPZbqMwFP0VdJ86EgklW1O_gTGNFbMMNsl0RiOLENoi0RAFJ1VV5d9HJmRR58k-59zNh8sXNAdAAxNWG0BAeDwc9Piw5xWHealwzzZCe5JMjTt7EriGX2XNmzENXCPmiRP8ABPWa0Dg8VgGkUeYoW-U0cfRdAomZLomHXDjLsaBoS9ekdfrYqcz8xLQHyAhlpjNLX16oj34EkxwRShD8kvAXxPyrY7knsS8hY2Gjg7S8EU3KatS95Tb_F3aq71S9Ua-7KsKTFh9AgKxK7djMGEL6At4TB3J8RwQ2AMwTzigPAIEg_H4wkSc6hD7RLhdyuCCzykX3CWACcIX0sMa3HcIc0Dw2IGEC0DQ05FuQp9mIiScy5iGgGAEpvZMelGqg-xxh13MdPuHDrJEl5-AebZQp-pmJycBwVB36wxFMJzeuopg1I7deopg9ABHE_J37c5lPrXbF__Pd2L1d_ZoENDwSZLQcRnxAIHW4CTScEESIX-mNJlfFUa8TjkXEjQgv6OQAAKcbbJ1ZjmqyjaqzMEEzCI8l2JJ2IJci0QhkZhRPJd8SQWeXZWYOc-MciE94jspEzJNGCB4U2rbIMt6LdXbftXP63dL6X2wPopVozJV1pvG2hVVkTVFY1WZKhplreuPTVVn61Nob5ety7q3rbLPqmxUP28O2j6cEBJKn9H4OoQ2ijnPNHy64TzJZ6nvs5tn8Fm0lG7q-yRxneQbv0hlQAS5pQMnEZILR3t3IUMRSxsQ5Fl_W9dVf6O2_Xr3epYGgOAbv4hYGhAZO083syyJI2YkkcxpV2PUn4we2oW5CJFezd5k2B9P7_XmLKlPJcdOKF3C9cK0q9-WO5pwaH8zT_JYsy4cj_8A&~ZVPbbuIwEP0VNE9dKZCGW6nfEscpFs5lYwe2u1pZIaRtpJQgEqiqin9fDYSLuk_2mTkz4zk6_oJ6D6RvwHINBJiMBv2uHHTdfD8rGtq1OoE1jiedO2vsOx2vTOu3zsR3OpGMbf8HGLBaAQFXRtoPXSY6eOOCPw4nEzAgxZ68Lzt3EfU7eHHzrFrlW6zMCiB_gAVUUzEz8XTV8ZALMMBRgQ7YLwV_Dcg2yOSxjngABsSKauna5vGkAgyQrqbyyKyRaWM9whecX5QFPkdvsndtLXdNU631y64swYDlJxBQ22IzAgM2QL5ARtzWks6AgNXHzoh9LkMg0B-NLpFQcqRYp4DTlvQv-FxywW0BGKA8pV2K4L5FVAKBxxbEUgGBLjKdmD9NVcCkPG5OYAgGyqndMEGSNWqxQwWOf2ihiLH9GIyzuliKw04iA4EBTmu1JjCY3ApOwBpgo5PcBKzhVXOEOOUsPQFrctGfwPABDgZk76jkZZdmu8v_3-UURbu43Pd58KRZYDuCuUAAc3BK8mDOYqV_JjyeXTOCuW3m3Ehxn_0OAwYEaLpOV6lpN2W6booMDKAipDOtFkzM2bVJGDBNBaczLRdc0ek1Ewn7WXCptMs8OxFKJzGu-tY0m5qY5mvRvO2Wvax6Nxv0jvmRL-smbYpqXZvbvMzTOq_NMm3yujFX1ce6rNLVidrdpqui6m7K9LMs6qaX1XuUj8aMBdoTPLo-AoUS9jMPnm5irpbTxPPEzRpyGi60k3geix07_hafJ9pnit2GfTtWWiobtbsEAxVpCwhkaW9TVWVv3Wx61fb1nOoDgW_xeSgSn-nIfrp5y4LZaspiLWxsPhz2xsOHo7kuiRAd1R0PeqPJPX6OBfe4ltQOtMMkGub4TY7tDgbs0UjoNT90k-PSrrQG9-hAlCJCrgOHwz8&~ZVTvb6JAEP1Xmvl0l6AIqKX7DZZFNy7gsYv27nLZ4I9rTTw1Qts0jf_7ZQDF2m_73pt9Mzsz8AHFKxDbgMUOCDA5deyOdO6YdKjtTu--nZlObA1T9zsYsFoBgUBOdZQETNzhiQv-4PQtMCBHMZNMM-k6FjLLDZDfoGQTfj7oUA0dZwgG-CrWMXtU8MeA5QGD05GvBQv0lMdggAyiiGoqJmZzioLmFPSqOwXe8fD4F9-wLpyl7R7AgMU7EFDHzWEABhyAfICcck9LOgEClo3eiCMuEyBgDwYXJpEcQ7B-FSodUCDQHzaIStR6DUqlAgIdDPVTPhqrmElZlU6gj47cljqiAnP2G-jX8KyKFP3vGxQkGTq6Z1g5Ye4oU6wxxmx1hzW3qZaBh-TwhqUCWcyi5HUMok8ajzGjhRUo2bzIcq9nQwDfez0YAn37ejpAwMErlyFhBF66zIqA89BiC3WrxTbi1iBwEN_DyYDlPxzdpdfl8WX9tdc1i8sY8Cji8Uiz2PMFwzJQg1rk8YylSv_IeDpplbaztc1ta7-y2L6axX7UrmemfeAnbN9g54wVj9ivJGZAgOa7fJWbXrnNd-VmCQZQkdCJVnMmZqwtOImZpoLTiZZzrui4VabC-ym4VDpgoZcJpbMUJ_1cloeCmObTpnx-WXSX-39miR-G-bZeFGVebva7wjyut-u8WBfmNi_XRWmu9m-77T5f1aGdY77a7DuHbf6-3RRld1m84rSkxpQ8HrU1yEDLcRaG4qpiOU7m2s_CkKW-l97ws0xHTLFrOvJSpaXysK0XMlZTjXuzzLuH_X7b3ZWH7v74dJZwhW74WSKyiOmpN7qqZc48NWapFh6a9_vdYf--2t2LkOB-d4ZOd-D2bFzaOQ-5ltSLtc8kLmL1g6j8Tga84oJWSzTzsNtjPho3s2CpDpOUMh0lMf5lmhKaXYq8R83t6n_i9uB0-g8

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
  //   I2S_LRC 10 |          | 48 RGB_LED_PIN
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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6pAEP0rZJ56E5SC1nr3DZa1blw-wi5yP3KzQaSVBMUItWka__vNUK2mTztnzsxh9uzwAe0RiGPCagcEmIxHzkCOBn55XFQdHdhGaE-SqXFnTwLPmNV5uzGmgWfEMnGDH2DCeg0EfBnrIPKZMDCSc9u-nyCHkp_IuOMONSLBfGzKkeCONO5iGhgY-GXRrMsDkkUF5C-wkGoqFhaevuoPmYEJngp1LNzflzBhy3MYsl_qHKbxOfCjLIR_JhR71BTM1zEPwYTkydNXJH1NZV_WYpmL4TOO2G5wdr0vtvpQbpuuBBNW70BAHar9A5iwB_IBMuaulnQBBBwb5RAHXEZAwB59JSLJMTEGE7hDtfRdIDB2LpAKhNjPHan9KFVY_UlL7VGB-vaFFwlFeA_mxSnsvkAfe0c_z0hmiKa35hGwp7cOErAfb20kYE-uXhKwH24NJYDFF_8ITL85SmA8_bKVwPgRTiYUW_Sqn0exuM-fRXi4ZAl-szu8osOKB-xPFDIgQPNdvs4tt6vzXVcVYAIVEV1olTGxZNeWKGSaCk4XWmZc0fmVwesKLpX22cxNhdJpgkZvum7fEst6qbrN62pYNFurwze13spV2-Vd1exa61DWZd6WrVXnXdl21rp529VNvv4sHRzyddUM9nX-XldtNyzaI15a9g7z8Ok6g_S1nKezmbiZWM6jTHvpbMYSz02-5ZepDphit-nATZSWyr01SoYq1jYQKPLhvmnq4a7bD5vDy4VygMC3_DISacB07D7hLM953aJQxlw1Z4kWLqqPx8PJ-LFfmC8iwlcdTEbDh-k97mTGZ1xL6obaY1LpRPbL3c91MuHY_xa-ljFmXTid_gM"
  #define ENABLE_UPDATER // enables OTA updates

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
  #define RGB_LED_PIN          48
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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66UiBNoID8FhynWDgXxQb2opUVQrZESklEXKqq4t9XE0qL-uQ558yM54zmHboTEM-G7QEIMJmOvIEcDYLytKwMHbhW7E6ymXXnTqK5FdZ5t7dm0dxKZeZHP8CG3Q4IBDLVURIwYWEkF657P0ENW16Qdcc9aiWCBViUo8A9ad2lNLIwCMqi2ZVHFIsKyB9gMdVULB18A9U_cgM2zFWsY_ZTwV8bihYzZaCp7GGH0MfwH37Q7fFn3RbP2t2-GNMcwIbtGxBQx6p9ABtaIO8gU-5rSZdAwHPBvuCIywQIuKNPIpEciTHYwD2qZeADgbF3hVQgxHruSR0kK4XZF1nqORXY373qIqMI78G-GgUC0w8U9KU434drAu7k1joBF3MvxgmMp3C2oXhGM32FYmnPgw2CBZrHa5YpIOb4UtqgeMR-JzEDAjQ_5Lvc8U2dH0xVgA1UJHSp1YaJNSZgBdiQxExTwelSyw1XdPGlpML_JbhUOmChvxJKrzLcw96YtiOO81SZ_ct2WDTPjsGVO6_ltjO5qZpD5xzLusy7snPq3JSdcXbN66Fu8t0ldXDMd1UzaOv8ra46Myy6E1qmGWOxDgVPv4aQUuMcPH684QItF6swFDc25CLZ6PkqDFk297Nv_HqlI6bYLR35mdJS-bi7TzJWqXaBQJEP26aphwfTDpvj01XygMA3fp2IVcR06j_ezLJhvlqwTAsfm4_Hw8l4OprdCkkMBAaT0fBhdo9ntOEh15L6sZ4zqXQm-3vs251tOPWXHGiZIuvD-fwf"
  #define ENABLE_UPDATER // enables online updates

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
  // VS1053_DREQ 10 |          | 48 RGB_LED_PIN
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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6JAFP0r5D51ExQRa915G4ZRJ_K1zKjZ3WwmqLSSUDGCNk3jf99ctEr7xNxz7j0czlw-oDoB6Zuw2gEBLmOn35FOx8tOs7xmHdsI7WEyMh7sYeAa4yKttsYocI1YJjT4ASZsNkDAk7EOIo_7Bp7k1LZ7Q-RQ8lIZD6LPjMjnHg6lSCyk3Xt0jAcZC4MeN3lpeNm63GQH7FjnQP4CD5lm_szCp6eah1yCCa4K9SRSkd0691tnB_6ZsN6jRDJxtc89HYsQTJCeZrIhKyQpzmD5jIaqLTrVpwp9aWd1rOtyV4EJq3cgoA75_hFM2AP5ABkLqiWbAQEbX9zUgZARAs4NiKRAAG3KWLjXif6tvk5cFdzbAJgg-kxLjwKBQf-zZD6WyF6yw28h8PNeew1gD1pIwn8h1LtDiVRAoIMy13xRFRsuMQMBBzWvaRNwRl8iJ2APv-ROwH76Ej4BG0fa0RMYjG75Exg8wdmE9Stm2bZVH44ZGtUxVWyqeUhdnwOB57SoMjAB5US44MmtV4mA_4lCbGLpLt2kFq2LdFfnazCB-RGbabXk_gIbcAJMiEKumS_YTMulUGx6Z2Kf_vaFVNrjYzr3lZ4nGPm2rvcVsayXvN4eV911-WrVuA3WW7aq6rTOy11lHbIiS6ussoq0zqra2pRvu6JMN5fWziHd5GVnX6TvRV7V3XV1wjhYwnmox76I7yak1OhDhJMW5mk5nY_HTRif2DRaanc-HvPEpck3fDHXAVe8DQc0UVoqitndwFDFGq90nXb3ZVl0d_W-Wx5ePim83G_4IvLnAdcxnbS8LDlVU55on6L4YNAdDp6atbkREe5AZ-h0H0c9XOilGAstGQ21y6XSiWw2v5E7m3BqLYaMkcFfFVNoChfO5_8"
  #define ENABLE_UPDATER // enables online updates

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
  #define RGB_LED_PIN          48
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
  //    TFT_DC 10 |          | 48 RGB_LED_PIN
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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPbbuIwFPyV6Dx1pUAaoMD6LXEcsHAuig1sd7WyQkhbpJQg4lJVFf--OuFS1H2yz5zbeDT-hOYApGfDagsEmEz7vY7sd4LyMNsY2nGt2B1mY-vOHUa-FVZ582KNI99KZeZFP8CG9RoIBDLVURIwYeFNqtGo_wA25DiS96R1l9LIwktQFvW63GNjsQHyB1hMNRUzB89AtYdcgg2-inXMfin4a0Oxw8ps4mvBAp3yGGyQgaayTTaY9LAFwydc2RgkoHfFq3ZXb8bUW7Bh9QEE1H6zQ2Y7IJ8gU-5pSWdAwO3hTIwjLhMg0Ht4uCKJ5FjingD_3NK7xucWt38Fzh0DsEGFSgcUo_tzRCUQ-HkOMqmAQAdn-RmfTFXMpGzfeOHAe1IHyRzL3EvsU4EURudQZLhgCPZFTiAwwHUnVYFAH_edxSXQH98qTGCAr7_Vl8BgfBWZwGAERxuKVxTtStrs38r_SZ9QdEHAo4jHE81izxcsAAJPedWUYANu4fGCZdcpikfsdxIzIEDzbb7OHc9U-dZsCrCBioTOtFoyscAC7AAbkphpKjidabnkik6_MqnwHgWXSgcs9OZC6XkmgMCLMbuGOM7zxry8rbpF_eoYdIPzXq4ak5tNvW2cfVmVeVM2TpWbsjHOun7fVnW-PpV29vl6U3d2Vf5RbRrTLZoDqkQzxmIdCp5-kUA9hPfI48kNFmg5nYehuHmGnCZL7c_DkGW-l33DF3MdMcVu4cjLlJbKQ-2uYKxS7QKBIu_u6rrqbs2uW--fL6keEPiGLxIxj5hOvckNlyXz1JRlWnitKQbd4WDUWuWaSNAanWG_-zC-R88seci1pF6sfSbRF63v23FHGw7tJwu0TBH14Xj8Bw"
  #define ENABLE_UPDATER // enables online updates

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
  #define RGB_LED_PIN          48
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
  #define FIRMWARE "Trip5_ili9488_pcm_1button_full.bin" // "esp32_s3_n16r8", "esp32s3", "Trip5"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "ili9488_pcm_1button_full"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPZbqMwFP0VdJ86EgklW1O_gTGNFbMMNsl0RiOLENoi0RAFJ1VV5d9HJmRR58k-59zNh8sXNAdAAxNWG0BAeDwc9Piw5xWHealwzzZCe5JMjTt7EriGX2XNmzENXCPmiRP8ABPWa0Dg8VgGkUeYoW-U0cfRdAomZLomHXDjLsaBoS9ekdfrYqcz8xLQHyAhlpjNLX16oj34EkxwRShD8kvAXxPyrY7knsS8hY2Gjg7S8EU3KatS95Tb_F3aq71S9Ua-7KsKTFh9AgKxK7djMGEL6At4TB3J8RwQ2AMwTzigPAIEg_H4wkSc6hD7RLhdyuCCzykX3CWACcIX0sMa3HcIc0Dw2IGEC0DQ05FuQp9mIiScy5iGgGAEpvZMelGqg-xxh13MdPuHDrJEl5-AebZQp-pmJycBwVB36wxFMJzeuopg1I7deopg9ABHE_J37c5lPrXbF__Pd2L1d_ZoENDwSZLQcRnxAIHW4CTScEESIX-mNJlfFUa8TjkXEjQgv6OQAAKcbbJ1ZjmqyjaqzMEEzCI8l2JJ2IJci0QhkZhRPJd8SQWeXZWYOc-MciE94jspEzJNGCB4U2rbIMt6LdXbftXP63dL6X2wPopVozJV1pvG2hVVkTVFY1WZKhplreuPTVVn61Nob5ety7q3rbLPqmxUP28O2j6cEBJKn9H4OoQ2ijnPNHy64TzJZ6nvs5tn8Fm0lG7q-yRxneQbv0hlQAS5pQMnEZILR3t3IUMRSxsQ5Fl_W9dVf6O2_Xr3epYGgOAbv4hYGhAZO083syyJI2YkkcxpV2PUn4we2oW5CJFezd5k2B9P7_XmLKlPJcdOKF3C9cK0q9-WO5pwaH8zT_JYsy4cj_8A"
  #define ENABLE_UPDATER // enables online updates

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPbbuIwEP0VNE9dKZCGW6nfEscpFs5lYwe2u1pZIaRtpJQgEqiqin9fDYSLuk_2mTkz4zk6_oJ6D6RvwHINBJiMBv2uHHTdfD8rGtq1OoE1jiedO2vsOx2vTOu3zsR3OpGMbf8HGLBaAQFXRtoPXSY6eOOCPw4nEzAgxZ68Lzt3EfU7eHHzrFrlW6zMCiB_gAVUUzEz8XTV8ZALMMBRgQ7YLwV_Dcg2yOSxjngABsSKauna5vGkAgyQrqbyyKyRaWM9whecX5QFPkdvsndtLXdNU631y64swYDlJxBQ22IzAgM2QL5ARtzWks6AgNXHzoh9LkMg0B-NLpFQcqRYp4DTlvQv-FxywW0BGKA8pV2K4L5FVAKBxxbEUgGBLjKdmD9NVcCkPG5OYAgGyqndMEGSNWqxQwWOf2ihiLH9GIyzuliKw04iA4EBTmu1JjCY3ApOwBpgo5PcBKzhVXOEOOUsPQFrctGfwPABDgZk76jkZZdmu8v_3-UURbu43Pd58KRZYDuCuUAAc3BK8mDOYqV_JjyeXTOCuW3m3Ehxn_0OAwYEaLpOV6lpN2W6booMDKAipDOtFkzM2bVJGDBNBaczLRdc0ek1Ewn7WXCptMs8OxFKJzGu-tY0m5qY5mvRvO2Wvax6Nxv0jvmRL-smbYpqXZvbvMzTOq_NMm3yujFX1ce6rNLVidrdpqui6m7K9LMs6qaX1XuUj8aMBdoTPLo-AoUS9jMPnm5irpbTxPPEzRpyGi60k3geix07_hafJ9pnit2GfTtWWiobtbsEAxVpCwhkaW9TVWVv3Wx61fb1nOoDgW_xeSgSn-nIfrp5y4LZaspiLWxsPhz2xsOHo7kuiRAd1R0PeqPJPX6OBfe4ltQOtMMkGub4TY7tDgbs0UjoNT90k-PSrrQG9-hAlCJCrgOHwz8"
  #define ENABLE_UPDATER // enables online updates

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
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVTvb6JAEP1Xmvl0l6AIqKX7DZZFNy7gsYv27nLZ4I9rTTw1Qts0jf_7ZQDF2m_73pt9Mzsz8AHFKxDbgMUOCDA5deyOdO6YdKjtTu--nZlObA1T9zsYsFoBgUBOdZQETNzhiQv-4PQtMCBHMZNMM-k6FjLLDZDfoGQTfj7oUA0dZwgG-CrWMXtU8MeA5QGD05GvBQv0lMdggAyiiGoqJmZzioLmFPSqOwXe8fD4F9-wLpyl7R7AgMU7EFDHzWEABhyAfICcck9LOgEClo3eiCMuEyBgDwYXJpEcQ7B-FSodUCDQHzaIStR6DUqlAgIdDPVTPhqrmElZlU6gj47cljqiAnP2G-jX8KyKFP3vGxQkGTq6Z1g5Ye4oU6wxxmx1hzW3qZaBh-TwhqUCWcyi5HUMok8ajzGjhRUo2bzIcq9nQwDfez0YAn37ejpAwMErlyFhBF66zIqA89BiC3WrxTbi1iBwEN_DyYDlPxzdpdfl8WX9tdc1i8sY8Cji8Uiz2PMFwzJQg1rk8YylSv_IeDpplbaztc1ta7-y2L6axX7UrmemfeAnbN9g54wVj9ivJGZAgOa7fJWbXrnNd-VmCQZQkdCJVnMmZqwtOImZpoLTiZZzrui4VabC-ym4VDpgoZcJpbMUJ_1cloeCmObTpnx-WXSX-39miR-G-bZeFGVebva7wjyut-u8WBfmNi_XRWmu9m-77T5f1aGdY77a7DuHbf6-3RRld1m84rSkxpQ8HrU1yEDLcRaG4qpiOU7m2s_CkKW-l97ws0xHTLFrOvJSpaXysK0XMlZTjXuzzLuH_X7b3ZWH7v74dJZwhW74WSKyiOmpN7qqZc48NWapFh6a9_vdYf--2t2LkOB-d4ZOd-D2bFzaOQ-5ltSLtc8kLmL1g6j8Tga84oJWSzTzsNtjPho3s2CpDpOUMh0lMf5lmhKaXYq8R83t6n_i9uB0-g8"
  #define ENABLE_UPDATER // enables online updates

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

#endif // ES3C28P

#endif // myoptions_h
