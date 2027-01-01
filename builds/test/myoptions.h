#ifndef myoptions_h
#define myoptions_h

// ==========================================================================
// CI TEST BUILD — builds/test/myoptions.h
//
// This file is used only by the GitHub Actions PR check workflow.
// It is copied to the repo root before running pio build.
// Do not use at as a good example of myoptions.h!
// ==========================================================================

// Full "https://trip5.github.io/ehRadio/myoptions/generator.html#~lZVbb6M6EMe_CprzkiNRLeBcqN8AQ2KV22KSvctqG6qN1KZVc1GrKt99NcYQSNpzyQue8XgyHv_-9hts9kCJCTevQGFbbbZgQrUDun3eVSZU6_0G6I83uFkDhVDkxLkQ5IJV-6vVNriwjdQeF64xsMeJb0T315vfhpv4Ri4KL_kbTFgugQITuUwyFsYGjsTMtq0xzmHK2jIG3AmMLA4ZLrrGiYWwrRExBiLnhrdbrh4NVt0-LqtnjLhdAf0BYRrIIL76hF9Wqo_4Aib4ZSqnWZnZnbHTGRP4ZcLtE6YQTAZCmbhN8DAKzTssYfMba5P7DVYiyc1uu31cb8CEJ6BvIHLuSRFcAQUbsys74SJDB2kdmeDowFpEzn29wmltvUJn8NsFYAJ3AimYBxSGTmMGMZo4WzcIy6dwebSZctjDjqcIP6PLOroKUQKFC0yjm4hZMaDuJVAgmFO3lAJxe32lYI97zaVgT3odpmDjkrq_FIYTOJhw-4CN69ZQU7YQMvfKYCbD1PPjECjcXd9vKjAhDpnk6SIsdOzBhH0nh8ixV3hqgmnDh8PB7PGqYTUGbsPoB2TymF8OXbchkDvCGORBYuDgf8GXhl_LI2O8kDlPwYSiVOf5SX2DuG3PB_hVmyfiyNX9Shd1Rp17Qp0zGp1g55A-dgqLLnb2GXe4ooxKyQKgMNJGzdSltjr0-AWfzso0FELtkQL-AXeEZNkcg-yRtv2aMcU92nGB-R2nRyAZ_wOBo25zKTjIm24tbv3YXzQxUdNmCsTpoEjIEcV2NzWHp7upvYgG40nC06kGlOFV-bxDQBU3ClD5ec6Lq-PMR-hiWUnG5opzJmxiTU74NeGlav78BTH9a1ndrdaVwQvpz8sySxW0Bv6slyiyosj6uT4PmucqpA4KIvJuEMu-pG2QE7F3g_IiXLRBbjR5NwgPpg0aRv77mWLvWxvkRSMLTtQqyMX36vnRGAzbF8X5lxeFzZPkG6oWp-YilKFwibpxa6mWQgc3AxmVY0LGR4kWU1_iedU6FSxJanHrUcL0iFldsTZCXe4eHl7lcrV5ur9-_S_Pw7lQ7UYXib6L-7IZ9VQz6WvMbUylBCQ_mZehFoa64lU75PE5UZd316tUorRaim4MWr05nipVYwWl0BeBuoe6HWyet6aNzfvRdrN5bNqmKrG3qjyWX2vgtP5zL9ZYez9Sncq58HAvMz6dgQlIYljIKCuCUCZZigejpatTJ95XyR119bkWHA6_Dn8A"

// ENABLE_OTA_UPDATES moved to 1st config

#if defined(SH1106_VS1053_3BUTTONS)

  #define ENABLE_OTA_UPDATES // enables online updates

  /* --- Firmware File --- */
  #define FIRMWARE "test_sh1106_vs1053_3buttons.bin" // "esp32_s3_n16r8", "esp32s3", "test"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "sh1106_vs1053_3buttons"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~VVHbauMwFPwVMU8pKDSysmlWb7bktia-rY9pH5ZF5OLSQLcptRMopf--nMSbuE86MzozGkafaA8wWmL1CoOYSh2MSY9dc1hsOztWIlezai5GapZF4vZl2T6LeRaJkqowu4LEZgMDR6XPChengie6V2oy4zu2PCExSgIrijR2LFryxQOpyQ8tRlQmItxvtjvhmvVu07zzxnoL8xtxbr1NF9d8uvp40CMkojr3d0VdqMEcDGaNPxLrN7Yg5y0dYcsw5C2GTxyhfeZs_tByEq9X-67bvbaQeIP5BJVJ6MkuYKDY_YizhAom9JkoKGGCs1CZRL0iOONe0TtEZwEkksB6ciEMpsF_aFOGfHsqiOMb_LxgdyTUdMBU8S-mJheqohoGY7bpS2RXXjh1CQPNnn2lBnr-rVcDxT94KddA3Xxr2ECx5NSvwfQGXxLrv1zcMEP3vm84lS_D2t77OA-jNIbB0_KlbSCRxs4n-UNc9btfEoeBB5XcFf8auR5E_NDqAwZd03aQaPa99B8"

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

#endif // SH1106_VS1053_3BUTTONS

#if defined(ESP32_ILI9488)

  /* --- Firmware File --- */
  #define FIRMWARE "test_esp32_ili9488.bin" // "esp32_devkitc_8mb", "esp32", "test"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "esp32_ili9488"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~bVJdb5swFP0r6Oylk6ga7LCmfgPbdFb4GoZ20zZZbUK1SF0WNWmUqep_ny4QOqnhxZx7z7kfx37Bdg_BfdyvIaBtydm5avfz1U56Z7Ms9pLHu-2vj_CxXEJA2dJlhdKpR38mNVfT2Qw-7khtmPXOSpl59KPaxZ9l-0TKxQriO3QunUznF3SqujvsLXzEde5y_bXGTx-LDTFN5UqTw0dVS2dVdNGdMoUPq5y0HXNLzIj0BB-of7vdcOZWj6thqA3EC2xpImflHAIBBTucGVtAgIXhGCmsoQjvA_FRMj3iQRKwMdArAlLUSe2UhEA4AGkpdTWgytYQOA9o2spcf65zbW23owA1MMw6VTRECsIBxzKlAVgw4LSi-ozaD05CgH8aoCItp36DrwI8_N9cAXZJlXprafU3fwlSoaPNApyNXgtwjlcfi9_k5rjN7um5fb9NH6WnoUyWmfza6TyKU60gQDn0SZPf6Kp2XxpTzd8yqVZDpi_06mNPPWmsrFBNqrsHGPAJbWKVsyVdQEzTHdpj8wM90w_L9mG1bj1Tubip6yLvHq1H3-SQJJMkmfxYvyc1ZUfpSTLhJ0mquM1HEkvUSVJZ6ZuRNEsuT5LoYkbSNIlPV0qjbyMpSsIJfNz_Jdfa7Q4-2ufBrX8"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             18
  #define SPIA_MISO            255
  #define SPIA_MOSI            23
  #define SPIB_SCK             14
  #define SPIB_MISO            12
  #define SPIB_MOSI            13

  /* --- Display --- */
  #define DSP_MODEL            DSP_ILI9488
  #define TFT_DC               5
  #define TFT_RST              -1        /* pin RST is attached to (-1 = EN pin) */
  #define BRIGHTNESS_PIN       4         /* pin that controls brightness / backlight (255 = unused) */
  #define DSP_DIMMING_ENABLED  true      /* enable screen dimming (depends on brightness pin) */
  #define DSP_INVERT_QUIRK     true      /* fixes display inversion quirk (very common in IPS models) */
  #define TFT_CS               19        /* pin CS is attached to (255 = tied to GND) */

  /* --- Audio Decoder --- */
  #define I2S_DOUT             15
  #define I2S_BCLK             21
  #define I2S_LRC              22

  /* --- Inputs --- */
  #define ENC_CLK              36
  #define ENC_DT               39
  #define ENC_SW               35
  #define BTN_NEXT             27

  /* --- Peripherals and Build Options --- */
  #define IR_PIN               25
  #define RTC_SDA              26
  #define RTC_SCL              32
  #define RTC_MODULE           DS1307
  #define SD_CS                33
  #define SD_SPI               'B'       /* assign SD to SPI bus */

  /* --- Extra defines --- */
  #define IR_BUTTON_MODE     0xFF0FF0
  #define IR_BUTTON_UP       0xFFCF30
  #define IR_BUTTON_DOWN     0xFF2FD0
  #define IR_BUTTON_PREV     0xFF8F70
  #define IR_BUTTON_NEXT     0xFF4FB0
  #define IR_BUTTON_PLAY     0xFFAF50

#endif // ESP32_ILI9488

#if defined(DUMMY_DISPLAY)

  /* --- Firmware File --- */
  #define FIRMWARE "test_dummy_display.bin" // "esp32_s3_zero", "esp32s3", "test"
  // filename used for OTA update: prefix is contributor/builds folder name + _ + the build name + .bin // ESP Board family, ESP chip family, Contributer's Name / Github ID
  #define FIRMWARE_NAME "dummy_display"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVFdT8JAEPwrzTxpckRoBfXeSu-QC7226RbjR8wFaY0mooSKCTH-d7NQK8rbztzs7uzcJ-oPyEDg4RUSmrLA71DQua1Wb97RqR16o5dZ_eT5duhllIf2GAJlCQlFmbOp0rHHlZpaewOBGT9NSTtN50GvB4H5M-QdCmrEP4UbFYMgGOBeYL5kRX45dLFWLjMJBEhZG7konpw0lVVNpbrbnpp7Qi4f2Xi5Xiw2rnyuly-zDQSWkJ-gzISOogkkej4PZWwNpZDw-_2WScmwhN0an5yNYm45beBwB_sNjPMIEmcNUum0gMT5DzQJJAYQsNNCb2-R4Lm7OJzxI0cqZHLwj41iZnlLQfsaRn_eTMIbe-ygIJfTFrGB_QQlfF7bxgiJgDVtmnxgtyVUlwUX-BKYLzi6X_vvq3V16P-QZY87lj2Y5ErnxY75EvhoZ16FfMvYXI4hkMXhjc7dKM0j7Wya8Mdwx280Nrx2xqftiV2297BhTVW_Q6BaNwu-AQ"

  /* --- SPI Bus Pins --- */
  #define SPIA_SCK             12
  #define SPIA_MISO            255
  #define SPIA_MOSI            11

  /* --- Display --- */
  #define DSP_MODEL            DSP_DUMMY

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

  /* --- Peripherals and Build Options --- */
  #define RGB_LED_PIN          21
  #define SDMMC_CLK            38
  #define SDMMC_CMD            40
  #define SDMMC_D0             39

#endif // DUMMY_DISPLAY

#define WARNINGS_LOG           // show [Warning] lines: handled, expected or recoverable events. Never write "0" - a flag is on whatever its value
#define CORE_MONITOR           // CPU core load plus heap, PSRAM and LittleFS, every 5s
#define BOOTLOG_TIME           // prefix BOOT lines with the time since power-on

#endif // myoptions_h
