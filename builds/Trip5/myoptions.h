#ifndef myoptions_h
#define myoptions_h

/*        ************************************************************************      */
/*        *        This file must be in the root folder of the sketch !!!        *      */
/*        ************************************************************************      */
/*        . . .  CHECK options.h for full options, examples, and overrides   . . .      */

/* --- Trip5 Note --- */

// If you're looking at this file, you can see how I use it to contain various builds inside one myoptions.h file.
// It's a messy file, organized as best as I could keep it as my number of builds expands.
// The pins used are not neccessarily "best practice" as some pre-date my generator and correct knowledge of ESP32-S3.

// In VSCode, the first environment in platformio.ini is used to evaluate the #ifdef chains
// The first "build_flags = -DSH1106_PCM_REMOTE" is a #define... so to debug, we need to undefine it first:
//
//#undef SH1106_PCM_REMOTE
//
// Uncomment the next line for safety (pio does weird things otherwise)...
//
//#error YOU FORGOT TO COMMENT THE TOP OF MYOPTIONS.H AGAIN!
//
// Then uncomment the build to debug:
//
//#define SH1106_PCM_REMOTE            // Self-contained OLED with PCM, Remote
//#define SH1106_PCM_1BUTTON           // Mini OLED with PCM, 1 Button, Speakers built-in
//#define SH1106_VS1053_3BUTTONS       // Ali Speaker with OLED, VS1053, 3 Buttons
//#define ST7735_PCM_1BUTTON           // Color TFT (red board) with PCM I2S, 1 Button
//#define ILI9488_PCM_1BUTTON          // Big Screen with PCM, 1 button
//#define ILI9488_PCM_1BUTTON_FULL     // Big Screen with PCM, 1 button, RTC, IR
//#define ES3C28P                      // ESP32-S3 ES3C28P Dev Board (attached 240x320 screen and ES8311 + FM8002E Decoder)

/* --- Firmware File & Board --- */

//  This shows the format of this section which is processed by prepare_releases.py to create Releases
//
//  filename used for OTA update                 ESP Board family (all boards in the same family will share bootloader, partitions)      * If any of these 3 fields are missing
//  prefix is contributor/builds folder name + _  |                ESP chip family (used by flasher)                                     * (or not formatted exactly like this),
//                    |    the build name + .bin  |                 |          Contributer's Name / Github ID (shown on Releases page)   * this firmware will not be added to Releases
//                    ↓     ↓                     ↓                 ↓           ↓
//  #define FIRMWARE "trip5_my_eh_radio.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
//  #define FIRMWARE_NAME "Nice ehRadio"
//  #define GENERATOR_URL "https://nice.com/ehRadio/generator.html#..."
//                         ↑                          ↑
//  Used by Web-flasher & ehDP as a friendly name    Link to the generator: shown on the device's Update
//                                                   page and on the Releases page (optional, but recommended)
#if defined(SH1106_PCM_REMOTE)
  #define FIRMWARE "Trip5_sh1106_pcm_remote.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "OLED with Remote"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6pAEP0rZJ56E5SC1nr3DZa1blw-wi5yP3KzQaSVBMUItWka__vNUK2mTztnzsxh9uzwAe0RiGPCagcEmIxHzkCOBn55XFQdHdhGaE-SqXFnTwLPmNV5uzGmgWfEMnGDH2DCeg0EfBnrIPKZMDCSc9u-nyCHkp_IuOMONSLBfGzKkeCONO5iGhgY-GXRrMsDkkUF5C-wkGoqFhaevuoPmYEJngp1LNzflzBhy3MYsl_qHKbxOfCjLIR_JhR71BTM1zEPwYTkydNXJH1NZV_WYpmL4TOO2G5wdr0vtvpQbpuuBBNW70BAHar9A5iwB_IBMuaulnQBBBwb5RAHXEZAwB59JSLJMTEGE7hDtfRdIDB2LpAKhNjPHan9KFVY_UlL7VGB-vaFFwlFeA_mxSnsvkAfe0c_z0hmiKa35hGwp7cOErAfb20kYE-uXhKwH24NJYDFF_8ITL85SmA8_bKVwPgRTiYUW_Sqn0exuM-fRXi4ZAl-szu8osOKB-xPFDIgQPNdvs4tt6vzXVcVYAIVEV1olTGxZNeWKGSaCk4XWmZc0fmVwesKLpX22cxNhdJpgkZvum7fEst6qbrN62pYNFurwze13spV2-Vd1exa61DWZd6WrVXnXdl21rp529VNvv4sHRzyddUM9nX-XldtNyzaI15a9g7z8Ok6g_S1nKezmbiZWM6jTHvpbMYSz02-5ZepDphit-nATZSWyr01SoYq1jYQKPLhvmnq4a7bD5vDy4VygMC3_DISacB07D7hLM953aJQxlw1Z4kWLqqPx8PJ-LFfmC8iwlcdTEbDh-k97mTGZ1xL6obaY1LpRPbL3c91MuHY_xa-ljFmXTid_gM"
#endif
#if defined(SH1106_PCM_1BUTTON)
  #define FIRMWARE "Trip5_sh1106_pcm_1button.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "OLED with 1-Button"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66UiBNoID8FhynWDgXxQb2opUVQrZESklEXKqq4t9XE0qL-uQ558yM54zmHboTEM-G7QEIMJmOvIEcDYLytKwMHbhW7E6ymXXnTqK5FdZ5t7dm0dxKZeZHP8CG3Q4IBDLVURIwYWEkF657P0ENW16Qdcc9aiWCBViUo8A9ad2lNLIwCMqi2ZVHFIsKyB9gMdVULB18A9U_cgM2zFWsY_ZTwV8bihYzZaCp7GGH0MfwH37Q7fFn3RbP2t2-GNMcwIbtGxBQx6p9ABtaIO8gU-5rSZdAwHPBvuCIywQIuKNPIpEciTHYwD2qZeADgbF3hVQgxHruSR0kK4XZF1nqORXY373qIqMI78G-GgUC0w8U9KU434drAu7k1joBF3MvxgmMp3C2oXhGM32FYmnPgw2CBZrHa5YpIOb4UtqgeMR-JzEDAjQ_5Lvc8U2dH0xVgA1UJHSp1YaJNSZgBdiQxExTwelSyw1XdPGlpML_JbhUOmChvxJKrzLcw96YtiOO81SZ_ct2WDTPjsGVO6_ltjO5qZpD5xzLusy7snPq3JSdcXbN66Fu8t0ldXDMd1UzaOv8ra46Myy6E1qmGWOxDgVPv4aQUuMcPH684QItF6swFDc25CLZ6PkqDFk297Nv_HqlI6bYLR35mdJS-bi7TzJWqXaBQJEP26aphwfTDpvj01XygMA3fp2IVcR06j_ezLJhvlqwTAsfm4_Hw8l4OprdCkkMBAaT0fBhdo9ntOEh15L6sZ4zqXQm-3vs251tOPWXHGiZIuvD-fwf"
#endif
#if defined(SH1106_VS1053_3BUTTONS)
  #define FIRMWARE "Trip5_sh1106_vs1053_3buttons.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "OLED with 3-Buttons"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6JAFP0r5D51ExQRa915G4ZRJ_K1zKjZ3WwmqLSSUDGCNk3jf99ctEr7xNxz7j0czlw-oDoB6Zuw2gEBLmOn35FOx8tOs7xmHdsI7WEyMh7sYeAa4yKttsYocI1YJjT4ASZsNkDAk7EOIo_7Bp7k1LZ7Q-RQ8lIZD6LPjMjnHg6lSCyk3Xt0jAcZC4MeN3lpeNm63GQH7FjnQP4CD5lm_szCp6eah1yCCa4K9SRSkd0691tnB_6ZsN6jRDJxtc89HYsQTJCeZrIhKyQpzmD5jIaqLTrVpwp9aWd1rOtyV4EJq3cgoA75_hFM2AP5ABkLqiWbAQEbX9zUgZARAs4NiKRAAG3KWLjXif6tvk5cFdzbAJgg-kxLjwKBQf-zZD6WyF6yw28h8PNeew1gD1pIwn8h1LtDiVRAoIMy13xRFRsuMQMBBzWvaRNwRl8iJ2APv-ROwH76Ej4BG0fa0RMYjG75Exg8wdmE9Stm2bZVH44ZGtUxVWyqeUhdnwOB57SoMjAB5US44MmtV4mA_4lCbGLpLt2kFq2LdFfnazCB-RGbabXk_gIbcAJMiEKumS_YTMulUGx6Z2Kf_vaFVNrjYzr3lZ4nGPm2rvcVsayXvN4eV911-WrVuA3WW7aq6rTOy11lHbIiS6ussoq0zqra2pRvu6JMN5fWziHd5GVnX6TvRV7V3XV1wjhYwnmox76I7yak1OhDhJMW5mk5nY_HTRif2DRaanc-HvPEpck3fDHXAVe8DQc0UVoqitndwFDFGq90nXb3ZVl0d_W-Wx5ePim83G_4IvLnAdcxnbS8LDlVU55on6L4YNAdDp6atbkREe5AZ-h0H0c9XOilGAstGQ21y6XSiWw2v5E7m3BqLYaMkcFfFVNoChfO5_8"
#endif
#if defined(ST7735_PCM_1BUTTON)
  #define FIRMWARE "Trip5_st7735_pcm_1button.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "Color Screen with 1-Button"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPbbuIwFPyV6Dx1pUAaoMD6LXEcsHAuig1sd7WyQkhbpJQg4lJVFf--OuFS1H2yz5zbeDT-hOYApGfDagsEmEz7vY7sd4LyMNsY2nGt2B1mY-vOHUa-FVZ582KNI99KZeZFP8CG9RoIBDLVURIwYeFNqtGo_wA25DiS96R1l9LIwktQFvW63GNjsQHyB1hMNRUzB89AtYdcgg2-inXMfin4a0Oxw8ps4mvBAp3yGGyQgaayTTaY9LAFwydc2RgkoHfFq3ZXb8bUW7Bh9QEE1H6zQ2Y7IJ8gU-5pSWdAwO3hTIwjLhMg0Ht4uCKJ5FjingD_3NK7xucWt38Fzh0DsEGFSgcUo_tzRCUQ-HkOMqmAQAdn-RmfTFXMpGzfeOHAe1IHyRzL3EvsU4EURudQZLhgCPZFTiAwwHUnVYFAH_edxSXQH98qTGCAr7_Vl8BgfBWZwGAERxuKVxTtStrs38r_SZ9QdEHAo4jHE81izxcsAAJPedWUYANu4fGCZdcpikfsdxIzIEDzbb7OHc9U-dZsCrCBioTOtFoyscAC7AAbkphpKjidabnkik6_MqnwHgWXSgcs9OZC6XkmgMCLMbuGOM7zxry8rbpF_eoYdIPzXq4ak5tNvW2cfVmVeVM2TpWbsjHOun7fVnW-PpV29vl6U3d2Vf5RbRrTLZoDqkQzxmIdCp5-kUA9hPfI48kNFmg5nYehuHmGnCZL7c_DkGW-l33DF3MdMcVu4cjLlJbKQ-2uYKxS7QKBIu_u6rrqbs2uW--fL6keEPiGLxIxj5hOvckNlyXz1JRlWnitKQbd4WDUWuWaSNAanWG_-zC-R88seci1pF6sfSbRF63v23FHGw7tJwu0TBH14Xj8Bw"
#endif
#if defined(ILI9488_PCM_1BUTTON)
  #define FIRMWARE "Trip5_ili9488_pcm_1button.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "Big Color Screen with 1-Button"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPZbqMwFP0VdJ86EgklW1O_gTGNFbMMNsl0RiOLENoi0RAFJ1VV5d9HJmRR58k-59zNh8sXNAdAAxNWG0BAeDwc9Piw5xWHealwzzZCe5JMjTt7EriGX2XNmzENXCPmiRP8ABPWa0Dg8VgGkUeYoW-U0cfRdAomZLomHXDjLsaBoS9ekdfrYqcz8xLQHyAhlpjNLX16oj34EkxwRShD8kvAXxPyrY7knsS8hY2Gjg7S8EU3KatS95Tb_F3aq71S9Ua-7KsKTFh9AgKxK7djMGEL6At4TB3J8RwQ2AMwTzigPAIEg_H4wkSc6hD7RLhdyuCCzykX3CWACcIX0sMa3HcIc0Dw2IGEC0DQ05FuQp9mIiScy5iGgGAEpvZMelGqg-xxh13MdPuHDrJEl5-AebZQp-pmJycBwVB36wxFMJzeuopg1I7deopg9ABHE_J37c5lPrXbF__Pd2L1d_ZoENDwSZLQcRnxAIHW4CTScEESIX-mNJlfFUa8TjkXEjQgv6OQAAKcbbJ1ZjmqyjaqzMEEzCI8l2JJ2IJci0QhkZhRPJd8SQWeXZWYOc-MciE94jspEzJNGCB4U2rbIMt6LdXbftXP63dL6X2wPopVozJV1pvG2hVVkTVFY1WZKhplreuPTVVn61Nob5ety7q3rbLPqmxUP28O2j6cEBJKn9H4OoQ2ijnPNHy64TzJZ6nvs5tn8Fm0lG7q-yRxneQbv0hlQAS5pQMnEZILR3t3IUMRSxsQ5Fl_W9dVf6O2_Xr3epYGgOAbv4hYGhAZO083syyJI2YkkcxpV2PUn4we2oW5CJFezd5k2B9P7_XmLKlPJcdOKF3C9cK0q9-WO5pwaH8zT_JYsy4cj_8A"
#endif
#if defined(ILI9488_PCM_1BUTTON_FULL)
  #define FIRMWARE "Trip5_ili9488_pcm_1button_full.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "Big Color Screen with 1-Button (Full)"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPbbuIwEP0VNE9dKZCGW6nfEscpFs5lYwe2u1pZIaRtpJQgEqiqin9fDYSLuk_2mTkz4zk6_oJ6D6RvwHINBJiMBv2uHHTdfD8rGtq1OoE1jiedO2vsOx2vTOu3zsR3OpGMbf8HGLBaAQFXRtoPXSY6eOOCPw4nEzAgxZ68Lzt3EfU7eHHzrFrlW6zMCiB_gAVUUzEz8XTV8ZALMMBRgQ7YLwV_Dcg2yOSxjngABsSKauna5vGkAgyQrqbyyKyRaWM9whecX5QFPkdvsndtLXdNU631y64swYDlJxBQ22IzAgM2QL5ARtzWks6AgNXHzoh9LkMg0B-NLpFQcqRYp4DTlvQv-FxywW0BGKA8pV2K4L5FVAKBxxbEUgGBLjKdmD9NVcCkPG5OYAgGyqndMEGSNWqxQwWOf2ihiLH9GIyzuliKw04iA4EBTmu1JjCY3ApOwBpgo5PcBKzhVXOEOOUsPQFrctGfwPABDgZk76jkZZdmu8v_3-UURbu43Pd58KRZYDuCuUAAc3BK8mDOYqV_JjyeXTOCuW3m3Ehxn_0OAwYEaLpOV6lpN2W6booMDKAipDOtFkzM2bVJGDBNBaczLRdc0ek1Ewn7WXCptMs8OxFKJzGu-tY0m5qY5mvRvO2Wvax6Nxv0jvmRL-smbYpqXZvbvMzTOq_NMm3yujFX1ce6rNLVidrdpqui6m7K9LMs6qaX1XuUj8aMBdoTPLo-AoUS9jMPnm5irpbTxPPEzRpyGi60k3geix07_hafJ9pnit2GfTtWWiobtbsEAxVpCwhkaW9TVWVv3Wx61fb1nOoDgW_xeSgSn-nIfrp5y4LZaspiLWxsPhz2xsOHo7kuiRAd1R0PeqPJPX6OBfe4ltQOtMMkGub4TY7tDgbs0UjoNT90k-PSrrQG9-hAlCJCrgOHwz8"
#endif
#if defined(ES3C28P)
  #define FIRMWARE "Trip5_es3c28p.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "ES3C28P"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVTvb6JAEP1Xmvl0l6AIqKX7DZZFNy7gsYv27nLZ4I9rTTw1Qts0jf_7ZQDF2m_73pt9Mzsz8AHFKxDbgMUOCDA5deyOdO6YdKjtTu--nZlObA1T9zsYsFoBgUBOdZQETNzhiQv-4PQtMCBHMZNMM-k6FjLLDZDfoGQTfj7oUA0dZwgG-CrWMXtU8MeA5QGD05GvBQv0lMdggAyiiGoqJmZzioLmFPSqOwXe8fD4F9-wLpyl7R7AgMU7EFDHzWEABhyAfICcck9LOgEClo3eiCMuEyBgDwYXJpEcQ7B-FSodUCDQHzaIStR6DUqlAgIdDPVTPhqrmElZlU6gj47cljqiAnP2G-jX8KyKFP3vGxQkGTq6Z1g5Ye4oU6wxxmx1hzW3qZaBh-TwhqUCWcyi5HUMok8ajzGjhRUo2bzIcq9nQwDfez0YAn37ejpAwMErlyFhBF66zIqA89BiC3WrxTbi1iBwEN_DyYDlPxzdpdfl8WX9tdc1i8sY8Cji8Uiz2PMFwzJQg1rk8YylSv_IeDpplbaztc1ta7-y2L6axX7UrmemfeAnbN9g54wVj9ivJGZAgOa7fJWbXrnNd-VmCQZQkdCJVnMmZqwtOImZpoLTiZZzrui4VabC-ym4VDpgoZcJpbMUJ_1cloeCmObTpnx-WXSX-39miR-G-bZeFGVebva7wjyut-u8WBfmNi_XRWmu9m-77T5f1aGdY77a7DuHbf6-3RRld1m84rSkxpQ8HrU1yEDLcRaG4qpiOU7m2s_CkKW-l97ws0xHTLFrOvJSpaXysK0XMlZTjXuzzLuH_X7b3ZWH7v74dJZwhW74WSKyiOmpN7qqZc48NWapFh6a9_vdYf--2t2LkOB-d4ZOd-D2bFzaOQ-5ltSLtc8kLmL1g6j8Tga84oJWSzTzsNtjPho3s2CpDpOUMh0lMf5lmhKaXYq8R83t6n_i9uB0-g8"
#endif

#define ENABLE_UPDATER // enables OTA updates

/* --- SPI Bus Pins --- */

/* SPI Displays always use A, so if SPI Display + VS1053 then VS1053 should probably use B */
#if defined(ST7735_PCM_1BUTTON)
  #define SPIA_DEFAULT_XMISO           /* SCK/CLK 12 and MOSI/SDA 11 (no MISO) */
  #define SPIB_SCK           21        /* Bus B pins (SD) */
  #define SPIB_MISO          13
  #define SPIB_MOSI          14
#elif defined(SH1106_VS1053_3BUTTONS)
  #define SPIA_DEFAULT                 /* SCK 12, MISO 13, MOSI 11 */
  #define SPIB_SCK           21        /* Bus B pins (SD) */
  #define SPIB_MISO          2
  #define SPIB_MOSI          1
#elif defined(ILI9488_PCM_1BUTTON) || defined(ILI9488_PCM_1BUTTON_FULL)
  #define SPIA_DEFAULT_XMISO           /* SCK/CLK 12 and MOSI/SDA 11 (no MISO) */
  #define SPIB_SCK           21        /* Bus B pins (SD) */
  #define SPIB_MISO          2
  #define SPIB_MOSI          1
#elif defined(SH1106_PCM_REMOTE) || defined(SH1106_PCM_1BUTTON)
  #define SPIA_SCK           21        /* Bus A pins (SD) - no Bus B device, no need for default pins */
  #define SPIA_MISO          13
  #define SPIA_MOSI          14
#elif defined(ES3C28P)
  #define SPIA_DEFAULT_XMISO           /* SCK/CLK 12 and MOSI/SDA 11 (no MISO) */
#endif


/* --- Display --- */

/* Display config for I2C displays */
#if defined(SH1106_PCM_REMOTE) || defined(SH1106_PCM_1BUTTON) ||\
    defined(SH1106_VS1053_3BUTTONS)
  #define DSP_MODEL          DSP_SH1106 /* Regular OLED */
  #define I2C_SDA            42
  #define I2C_SCL            41
#endif

/* Display config for SPI displays */
#if defined(ILI9488_PCM_1BUTTON) || defined(ILI9488_PCM_1BUTTON_FULL)
  #define DSP_MODEL          DSP_ILI9488 /* Big Display */
  #define TFT_DC             10
  #define TFT_CS             9
  #define BRIGHTNESS_PIN     4
  #define TFT_RST            -1        /* set to -1 if connected to ESP EN pin */
  #define DSP_DIMMING_ENABLED true
  #define DSP_INVERT_QUIRK   true
#elif defined(ST7735_PCM_1BUTTON)
  #define DSP_MODEL          DSP_ST7735         /* Red board / 1.8" Black Tab, if problems try one of DTYPE */
  /* DSP_ST7735 DTYPES BELOW (add if needed but so far, not needed)*/
  //#define DTYPE            INITR_GREENTAB      /* add for Green Tab */
  //#define DTYPE            INITR_REDTAB        /* add for Red Tab */
  //#define DTYPE            INITR_144GREENTAB   /* add for 1.44" Green Tab */
  //#define DTYPE            INITR_MINI160x80    /* add for 0.96" Mini 160x80 */
  #define TFT_DC             10
  #define TFT_CS             9
  #define BRIGHTNESS_PIN     255       /* Red Smaller TFT doesn't have brightness control so 255 */
  #define TFT_RST            -1        /* set to -1 if connected to ESP EN pin */
  #define DSP_DIMMING_ENABLED false
#elif defined(ES3C28P)
  #define DSP_MODEL          DSP_ILI9341
  #define TFT_CS             10
  #define TFT_DC             46
  #define TFT_RST            -1
  #define BRIGHTNESS_PIN     45
  #define DSP_INVERT_QUIRK   true
  #define DSP_DIMMING_ENABLED true
#endif


/* --- Audio Decoder --- */

#if defined(SH1106_VS1053_3BUTTONS)
  #define VS1053_SPI         'A'       /* assign VS1053 to Bus A */
  #define VS1053_CS          9
  #define VS1053_DCS         14
  #define VS1053_DREQ        10
  #define VS1053_RST         -1        /* set to -1 if connected to ESP EN pin */
  #define VS_PATCH_ENABLE    true
#elif defined(ST7735_PCM_1BUTTON) || defined(ILI9488_PCM_1BUTTON) || defined(ILI9488_PCM_1BUTTON_FULL)
  #define I2S_DOUT           15
  #define I2S_BCLK           7
  #define I2S_LRC            6
#elif defined(SH1106_PCM_REMOTE) || defined(SH1106_PCM_1BUTTON)
  #define I2S_DOUT           12
  #define I2S_BCLK           11
  #define I2S_LRC            10
#elif defined(ES3C28P)
  #define USE_ES8311
  #define I2S_MCLK           4
  #define I2S_BCLK           5
  #define I2S_DIN            6
  #define I2S_LRC            7
  #define I2S_DOUT           8
  #define ES8311_I2C_SDA     16        /* May be not needed? */
  #define ES8311_I2C_SCL     15
  /* Audio amplifier control (IO1 low -> enable). 
     Default: write MUTE_VAL (HIGH) while stopped, write !MUTE_VAL while playing.
     Set MUTE_PIN to enable control (for FM8002/ES8311, etc). */
  #define MUTE_PIN           1
  #define MUTE_VAL           HIGH
  /* Maximum I2S value to allow when mapping to ES8311 codec (0..254). */
  #define ES8311_MAX_I2S 180
  #define PLAYER_FORCE_MONO true
#endif


/* --- Input --- */

#if defined(SH1106_VS1053_3BUTTONS) || defined(ST7735_PCM_1BUTTON) ||\
    defined(ILI9488_PCM_1BUTTON) || defined(ILI9488_PCM_1BUTTON_FULL) ||\
    defined(SH1106_PCM_REMOTE)
  #define ENC_CLK            40
  #define ENC_DT             39
  #define ENC_SW             38
  #if defined(SH1106_PCM_REMOTE)
    #define ENC_STEPS          4
  #endif
#elif defined(SH1106_PCM_1BUTTON)
  #define ENC_CLK            7
  #define ENC_DT             15
  #define ENC_SW             16
  #define ENC_STEPS          4
#endif

#if defined(SH1106_VS1053_3BUTTONS)
  #define BTN_GOTO1          16
  #define BTN_GOTO2          17
  #define BTN_GOTO3          18
#elif defined(SH1106_PCM_1BUTTON)
  #define BTN_NEXT           17
#elif defined(SH1106_PCM_REMOTE)
  #define BTN_PREV           17
  #define BTN_NEXT           16
  #define BTN_PLAY           18
  #define BTN_DOWN           7
  #define BTN_UP             15
#elif defined(ST7735_PCM_1BUTTON) || defined(ILI9488_PCM_1BUTTON)
  #define BTN_NEXT           42
#elif defined(ILI9488_PCM_1BUTTON_FULL)
  #define BTN_NEXT           13
  #define IR_BUTTON_MODE     0xFF0FF0
  #define IR_BUTTON_UP       0xFFCF30
  #define IR_BUTTON_DOWN     0xFF2FD0
  #define IR_BUTTON_PREV     0xFF8F70
  #define IR_BUTTON_NEXT     0xFF4FB0
  #define IR_BUTTON_PLAY     0xFFAF50
#elif defined(ES3C28P)
  #define TS_MODEL           TS_MODEL_FT6336
  #define TS_SDA             16
  #define TS_SCL             15
  #define TS_INT             17
  #define TS_RST             18
  #define BTN_NEXT           0
#endif


/* --- Peripherals and Build Options --- */

#if defined(SH1106_PCM_REMOTE)
  #define LED_PIN            8
  #define LED_INVERT         true
#elif defined(ES3C28P)
  #define RGB_LED_PIN        42
#else
  /* LED config for all others - keep LEDs off */
#endif

#if defined(ST7735_PCM_1BUTTON) || defined(SH1106_VS1053_3BUTTONS) ||\
   defined(ILI9488_PCM_1BUTTON) || defined(ILI9488_PCM_1BUTTON_FULL)
  #define SD_SPI          'B'     /* assign SD to Bus B */
  #define SD_CS           47
#elif defined(SH1106_PCM_REMOTE) || defined(SH1106_PCM_1BUTTON)
  #define SD_SPI          'A'     /* assign SD to Bus B */
  #define SD_CS           47
#endif

#if defined(ILI9488_PCM_1BUTTON_FULL)
  #define IR_PIN          14
  #define RTC_MODULE      DS1307
  #define RTC_SDA         17
  #define RTC_SCL         18
  //#define RTC_CS         8 //oops
#endif

#if defined(ES3C28P)
  //old SPI config:
  //#define SD_SPI          'B'     /* assign SD to Bus B */
  //#define SD_CS           47
  #define SDMMC_CLK 38
  #define SDMMC_CMD 40
  #define SDMMC_D0 39
  #define SDMMC_D1 41
  #define SDMMC_D2 48
  #define SDMMC_D3 47
  //#define SDMMC_FREQ 20000 // in kHz: 0 = driver default (BOARD_MAX_SDMMC_FREQ = SDMMC_FREQ_HIGHSPEED, 40MHz); set
#endif

/* MQTT is enabled and configured from the WebUI (Settings > MQTT) - no build-time define needed. */

/* --- Battery --- */

#if defined(ES3C28P)
  /* Battery monitoring on ES3C28P board */
  #define BATTERY_PIN     9       /* GPIO9: ADC pin for battery voltage */
  #define BATTERY_DIVIDER_RATIO 2.0   /* 100k + 100k voltage divider = 1:2 ratio */
  #define BATTERY_ADC_REF_MV 3438     /* ESP32-S3 ADC reference voltage (calibrated EL103565 3000mAh 11.1Wh) */
  #define BATTERY_UPDATE_INTERVAL 60  /* Update interval in seconds */
#endif


/* --- User Defaults --- */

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

#if defined(SH1106_PCM_REMOTE)
  #undef VOLUME_PAGE
  #define VOLUME_PAGE false
#endif


/* --- Time Zone --- */

#define TIMEZONE_NAME   "Canada/Atlantic"
#define TIMEZONE_POSIX  "AST4ADT,M3.2.0,M11.1.0"

/* Congratulations on searching around!  This myoptions.h really shows why I build the way that I do. */
/* It interacts with platformio.ini with a -D[define] to build a bunch of firmwares.  Cool, right? */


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
//#undef ENABLE_UPDATER // disables OTA updates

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

