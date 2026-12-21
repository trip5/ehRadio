## Pre-built Firmwares & WebUI Assets

You do not need to download any of these files if you use use the [ehRadio Flasher](https://trip5.github.io/ehRadio/flasher.html).

But you can click the binary name to see how that firmware is configured... skip down to [Boards](#boards).

eh Device Scanner app can be used to connect to the WebUI easily - get the app [here](https://trip5.github.io/eh-Device-Scanner/).

### Flashing Notes
  - You can download .bin files and flash to your ESP with `esptool`
  - you will need a firmware file appropriate to your build (see below)
  - depending on your board, choose the appropriate `board_*_bootloader.bin` and `board_*_partitions.bin`
  - for most ESP32s, use:
    - `esptool --chip esp32 --port com14 --baud 460800 write_flash -z 0x1000 esp32_bootloader.bin 0x8000 esp32_partitions.bin 0x10000 [firmware.bin]`
  - for ESP32-S3s (like the ESP32-S3-N16R8) use:
    - `esptool --chip esp32s3 --port com8 --baud 460800 write_flash -z 0x0000 esp32_s3_n16r8_bootloader.bin 0x8000 esp32_s3_n16r8_partitions.bin 0x10000 [firmware.bin]`
  - to install the WebUI files in the same pass, append the filesystem image at the end:
    - `esptool --chip esp32s3 --port com8 --baud 460800 write_flash -z 0x0000 esp32_s3_n16r8_bootloader.bin 0x8000 esp32_s3_n16r8_partitions.bin 0x10000 [firmware.bin] 0xC90000 esp32_s3_n16r8_filesystem.bin`
    - without it, a freshly flashed radio formats its storage on first boot (3 to 5 minutes on 16MB, up to 8 on 32MB) and then downloads the WebUI once it joins Wi-Fi
    - with it, the radio boots with the pages already in place: no format, no download, works offline afterwards
    - it replaces `wifi.csv`, the saved stations and the playlists, so treat it as a fresh install, not an update
  - the filesystem offset comes from the board's partition table, not from the image:
    - 8MB flash: `0x670000`, 1.5MB
    - 16MB flash (the ESP32-S3-N16R8): `0xC90000`, 3.38MB
    - 32MB flash: `0x1910000`, 6.75MB
    - 4MB flash without OTA: `0x340000`, 768KB

### Shared Binaries (Bootloader/Partitions/Filesystem)
  - `esp32_s3_n16r8_bootloader.bin` / `esp32_s3_n16r8_partitions.bin`
  - `esp32_s3_n16r8_filesystem.bin` - the pre-packed WebUI filesystem; the offset for each layout is listed in above
  - more will be added as contributors add their boards

### Upload_Files.zip
  - this is an easy-to-download file that contains all of the LittleFS files
  - you can use this to upload necessary WebUI files instead of allowing automatic download
    - extract all files
    - connect to the `ehRadio` AP and upload all of the files in the `data` folder
    - you may also edit `wifi.csv` and the `playlist.csv` files and upload those as well

### Web Assets
  - all other files are needed for the WebUI functionality
  - they are available here to allow automatic downloading to LittleFS during first installs or after an OTA update

## Boards
  - each of the pre-built board binaries have pre-set hardware configurations, they cannot be changed
  - to view pin usage, click the firmware's link below


### Trip5 Firmware
  - [`Trip5_sh1106_pcm_remote.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6pAEP0rZJ56E5SC1nr3DZa1blw-wi5yP3KzQaSVBMUItWka__vNUK2mTztnzsxh9uzwAe0RiGPCagcEmIxHzkCOBn55XFQdHdhGaE-SqXFnTwLPmNV5uzGmgWfEMnGDH2DCeg0EfBnrIPKZMDCSc9u-nyCHkp_IuOMONSLBfGzKkeCONO5iGhgY-GXRrMsDkkUF5C-wkGoqFhaevuoPmYEJngp1LNzflzBhy3MYsl_qHKbxOfCjLIR_JhR71BTM1zEPwYTkydNXJH1NZV_WYpmL4TOO2G5wdr0vtvpQbpuuBBNW70BAHar9A5iwB_IBMuaulnQBBBwb5RAHXEZAwB59JSLJMTEGE7hDtfRdIDB2LpAKhNjPHan9KFVY_UlL7VGB-vaFFwlFeA_mxSnsvkAfe0c_z0hmiKa35hGwp7cOErAfb20kYE-uXhKwH24NJYDFF_8ITL85SmA8_bKVwPgRTiYUW_Sqn0exuM-fRXi4ZAl-szu8osOKB-xPFDIgQPNdvs4tt6vzXVcVYAIVEV1olTGxZNeWKGSaCk4XWmZc0fmVwesKLpX22cxNhdJpgkZvum7fEst6qbrN62pYNFurwze13spV2-Vd1exa61DWZd6WrVXnXdl21rp529VNvv4sHRzyddUM9nX-XldtNyzaI15a9g7z8Ok6g_S1nKezmbiZWM6jTHvpbMYSz02-5ZepDphit-nATZSWyr01SoYq1jYQKPLhvmnq4a7bD5vDy4VygMC3_DISacB07D7hLM953aJQxlw1Z4kWLqqPx8PJ-LFfmC8iwlcdTEbDh-k97mTGZ1xL6obaY1LpRPbL3c91MuHY_xa-ljFmXTid_gM)
  - [`Trip5_sh1106_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66UiBNoID8FhynWDgXxQb2opUVQrZESklEXKqq4t9XE0qL-uQ558yM54zmHboTEM-G7QEIMJmOvIEcDYLytKwMHbhW7E6ymXXnTqK5FdZ5t7dm0dxKZeZHP8CG3Q4IBDLVURIwYWEkF657P0ENW16Qdcc9aiWCBViUo8A9ad2lNLIwCMqi2ZVHFIsKyB9gMdVULB18A9U_cgM2zFWsY_ZTwV8bihYzZaCp7GGH0MfwH37Q7fFn3RbP2t2-GNMcwIbtGxBQx6p9ABtaIO8gU-5rSZdAwHPBvuCIywQIuKNPIpEciTHYwD2qZeADgbF3hVQgxHruSR0kK4XZF1nqORXY373qIqMI78G-GgUC0w8U9KU434drAu7k1joBF3MvxgmMp3C2oXhGM32FYmnPgw2CBZrHa5YpIOb4UtqgeMR-JzEDAjQ_5Lvc8U2dH0xVgA1UJHSp1YaJNSZgBdiQxExTwelSyw1XdPGlpML_JbhUOmChvxJKrzLcw96YtiOO81SZ_ct2WDTPjsGVO6_ltjO5qZpD5xzLusy7snPq3JSdcXbN66Fu8t0ldXDMd1UzaOv8ra46Myy6E1qmGWOxDgVPv4aQUuMcPH684QItF6swFDc25CLZ6PkqDFk297Nv_HqlI6bYLR35mdJS-bi7TzJWqXaBQJEP26aphwfTDpvj01XygMA3fp2IVcR06j_ezLJhvlqwTAsfm4_Hw8l4OprdCkkMBAaT0fBhdo9ntOEh15L6sZ4zqXQm-3vs251tOPWXHGiZIuvD-fwf)
  - [`Trip5_sh1106_vs1053_3buttons.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6JAFP0r5D51ExQRa915G4ZRJ_K1zKjZ3WwmqLSSUDGCNk3jf99ctEr7xNxz7j0czlw-oDoB6Zuw2gEBLmOn35FOx8tOs7xmHdsI7WEyMh7sYeAa4yKttsYocI1YJjT4ASZsNkDAk7EOIo_7Bp7k1LZ7Q-RQ8lIZD6LPjMjnHg6lSCyk3Xt0jAcZC4MeN3lpeNm63GQH7FjnQP4CD5lm_szCp6eah1yCCa4K9SRSkd0691tnB_6ZsN6jRDJxtc89HYsQTJCeZrIhKyQpzmD5jIaqLTrVpwp9aWd1rOtyV4EJq3cgoA75_hFM2AP5ABkLqiWbAQEbX9zUgZARAs4NiKRAAG3KWLjXif6tvk5cFdzbAJgg-kxLjwKBQf-zZD6WyF6yw28h8PNeew1gD1pIwn8h1LtDiVRAoIMy13xRFRsuMQMBBzWvaRNwRl8iJ2APv-ROwH76Ej4BG0fa0RMYjG75Exg8wdmE9Stm2bZVH44ZGtUxVWyqeUhdnwOB57SoMjAB5US44MmtV4mA_4lCbGLpLt2kFq2LdFfnazCB-RGbabXk_gIbcAJMiEKumS_YTMulUGx6Z2Kf_vaFVNrjYzr3lZ4nGPm2rvcVsayXvN4eV911-WrVuA3WW7aq6rTOy11lHbIiS6ussoq0zqra2pRvu6JMN5fWziHd5GVnX6TvRV7V3XV1wjhYwnmox76I7yak1OhDhJMW5mk5nY_HTRif2DRaanc-HvPEpck3fDHXAVe8DQc0UVoqitndwFDFGq90nXb3ZVl0d_W-Wx5ePim83G_4IvLnAdcxnbS8LDlVU55on6L4YNAdDp6atbkREe5AZ-h0H0c9XOilGAstGQ21y6XSiWw2v5E7m3BqLYaMkcFfFVNoChfO5_8)
  - [`Trip5_st7735_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPbbuIwFPyV6Dx1pUAaoMD6LXEcsHAuig1sd7WyQkhbpJQg4lJVFf--OuFS1H2yz5zbeDT-hOYApGfDagsEmEz7vY7sd4LyMNsY2nGt2B1mY-vOHUa-FVZ582KNI99KZeZFP8CG9RoIBDLVURIwYeFNqtGo_wA25DiS96R1l9LIwktQFvW63GNjsQHyB1hMNRUzB89AtYdcgg2-inXMfin4a0Oxw8ps4mvBAp3yGGyQgaayTTaY9LAFwydc2RgkoHfFq3ZXb8bUW7Bh9QEE1H6zQ2Y7IJ8gU-5pSWdAwO3hTIwjLhMg0Ht4uCKJ5FjingD_3NK7xucWt38Fzh0DsEGFSgcUo_tzRCUQ-HkOMqmAQAdn-RmfTFXMpGzfeOHAe1IHyRzL3EvsU4EURudQZLhgCPZFTiAwwHUnVYFAH_edxSXQH98qTGCAr7_Vl8BgfBWZwGAERxuKVxTtStrs38r_SZ9QdEHAo4jHE81izxcsAAJPedWUYANu4fGCZdcpikfsdxIzIEDzbb7OHc9U-dZsCrCBioTOtFoyscAC7AAbkphpKjidabnkik6_MqnwHgWXSgcs9OZC6XkmgMCLMbuGOM7zxry8rbpF_eoYdIPzXq4ak5tNvW2cfVmVeVM2TpWbsjHOun7fVnW-PpV29vl6U3d2Vf5RbRrTLZoDqkQzxmIdCp5-kUA9hPfI48kNFmg5nYehuHmGnCZL7c_DkGW-l33DF3MdMcVu4cjLlJbKQ-2uYKxS7QKBIu_u6rrqbs2uW--fL6keEPiGLxIxj5hOvckNlyXz1JRlWnitKQbd4WDUWuWaSNAanWG_-zC-R88seci1pF6sfSbRF63v23FHGw7tJwu0TBH14Xj8Bw)
  - [`Trip5_ili9488_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPZbqMwFP0VdJ86EgklW1O_gTGNFbMMNsl0RiOLENoi0RAFJ1VV5d9HJmRR58k-59zNh8sXNAdAAxNWG0BAeDwc9Piw5xWHealwzzZCe5JMjTt7EriGX2XNmzENXCPmiRP8ABPWa0Dg8VgGkUeYoW-U0cfRdAomZLomHXDjLsaBoS9ekdfrYqcz8xLQHyAhlpjNLX16oj34EkxwRShD8kvAXxPyrY7knsS8hY2Gjg7S8EU3KatS95Tb_F3aq71S9Ua-7KsKTFh9AgKxK7djMGEL6At4TB3J8RwQ2AMwTzigPAIEg_H4wkSc6hD7RLhdyuCCzykX3CWACcIX0sMa3HcIc0Dw2IGEC0DQ05FuQp9mIiScy5iGgGAEpvZMelGqg-xxh13MdPuHDrJEl5-AebZQp-pmJycBwVB36wxFMJzeuopg1I7deopg9ABHE_J37c5lPrXbF__Pd2L1d_ZoENDwSZLQcRnxAIHW4CTScEESIX-mNJlfFUa8TjkXEjQgv6OQAAKcbbJ1ZjmqyjaqzMEEzCI8l2JJ2IJci0QhkZhRPJd8SQWeXZWYOc-MciE94jspEzJNGCB4U2rbIMt6LdXbftXP63dL6X2wPopVozJV1pvG2hVVkTVFY1WZKhplreuPTVVn61Nob5ety7q3rbLPqmxUP28O2j6cEBJKn9H4OoQ2ijnPNHy64TzJZ6nvs5tn8Fm0lG7q-yRxneQbv0hlQAS5pQMnEZILR3t3IUMRSxsQ5Fl_W9dVf6O2_Xr3epYGgOAbv4hYGhAZO083syyJI2YkkcxpV2PUn4we2oW5CJFezd5k2B9P7_XmLKlPJcdOKF3C9cK0q9-WO5pwaH8zT_JYsy4cj_8A)
  - [`Trip5_ili9488_pcm_1button_full.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPbbuIwEP0VNE9dKZCGW6nfEscpFs5lYwe2u1pZIaRtpJQgEqiqin9fDYSLuk_2mTkz4zk6_oJ6D6RvwHINBJiMBv2uHHTdfD8rGtq1OoE1jiedO2vsOx2vTOu3zsR3OpGMbf8HGLBaAQFXRtoPXSY6eOOCPw4nEzAgxZ68Lzt3EfU7eHHzrFrlW6zMCiB_gAVUUzEz8XTV8ZALMMBRgQ7YLwV_Dcg2yOSxjngABsSKauna5vGkAgyQrqbyyKyRaWM9whecX5QFPkdvsndtLXdNU631y64swYDlJxBQ22IzAgM2QL5ARtzWks6AgNXHzoh9LkMg0B-NLpFQcqRYp4DTlvQv-FxywW0BGKA8pV2K4L5FVAKBxxbEUgGBLjKdmD9NVcCkPG5OYAgGyqndMEGSNWqxQwWOf2ihiLH9GIyzuliKw04iA4EBTmu1JjCY3ApOwBpgo5PcBKzhVXOEOOUsPQFrctGfwPABDgZk76jkZZdmu8v_3-UURbu43Pd58KRZYDuCuUAAc3BK8mDOYqV_JjyeXTOCuW3m3Ehxn_0OAwYEaLpOV6lpN2W6booMDKAipDOtFkzM2bVJGDBNBaczLRdc0ek1Ewn7WXCptMs8OxFKJzGu-tY0m5qY5mvRvO2Wvax6Nxv0jvmRL-smbYpqXZvbvMzTOq_NMm3yujFX1ce6rNLVidrdpqui6m7K9LMs6qaX1XuUj8aMBdoTPLo-AoUS9jMPnm5irpbTxPPEzRpyGi60k3geix07_hafJ9pnit2GfTtWWiobtbsEAxVpCwhkaW9TVWVv3Wx61fb1nOoDgW_xeSgSn-nIfrp5y4LZaspiLWxsPhz2xsOHo7kuiRAd1R0PeqPJPX6OBfe4ltQOtMMkGub4TY7tDgbs0UjoNT90k-PSrrQG9-hAlCJCrgOHwz8)
  - [`Trip5_es3c28p.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVTvb6JAEP1Xmvl0l6AIqKX7DZZFNy7gsYv27nLZ4I9rTTw1Qts0jf_7ZQDF2m_73pt9Mzsz8AHFKxDbgMUOCDA5deyOdO6YdKjtTu--nZlObA1T9zsYsFoBgUBOdZQETNzhiQv-4PQtMCBHMZNMM-k6FjLLDZDfoGQTfj7oUA0dZwgG-CrWMXtU8MeA5QGD05GvBQv0lMdggAyiiGoqJmZzioLmFPSqOwXe8fD4F9-wLpyl7R7AgMU7EFDHzWEABhyAfICcck9LOgEClo3eiCMuEyBgDwYXJpEcQ7B-FSodUCDQHzaIStR6DUqlAgIdDPVTPhqrmElZlU6gj47cljqiAnP2G-jX8KyKFP3vGxQkGTq6Z1g5Ye4oU6wxxmx1hzW3qZaBh-TwhqUCWcyi5HUMok8ajzGjhRUo2bzIcq9nQwDfez0YAn37ejpAwMErlyFhBF66zIqA89BiC3WrxTbi1iBwEN_DyYDlPxzdpdfl8WX9tdc1i8sY8Cji8Uiz2PMFwzJQg1rk8YylSv_IeDpplbaztc1ta7-y2L6axX7UrmemfeAnbN9g54wVj9ivJGZAgOa7fJWbXrnNd-VmCQZQkdCJVnMmZqwtOImZpoLTiZZzrui4VabC-ym4VDpgoZcJpbMUJ_1cloeCmObTpnx-WXSX-39miR-G-bZeFGVebva7wjyut-u8WBfmNi_XRWmu9m-77T5f1aGdY77a7DuHbf6-3RRld1m84rSkxpQ8HrU1yEDLcRaG4qpiOU7m2s_CkKW-l97ws0xHTLFrOvJSpaXysK0XMlZTjXuzzLuH_X7b3ZWH7v74dJZwhW74WSKyiOmpN7qqZc48NWapFh6a9_vdYf--2t2LkOB-d4ZOd-D2bFzaOQ-5ltSLtc8kLmL1g6j8Tga84oJWSzTzsNtjPho3s2CpDpOUMh0lMf5lmhKaXYq8R83t6n_i9uB0-g8)
### Another-Taipan Firmware
  - [`Another-Taipan_taipan_streamer_1.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVHRbuIwEPyVaJ96UqAEOKB-SxxDLewkZzugu9PJCpBekWiCklCpqvj305LQcupTdmZ2dteTd6hfgQxd2BRAgOlkNOzpUS_MX5f7hvY8J_ImaubceRMZOPNDVj87Mxk4iVa-_AYu7HZAINSJlXHIhIOVNtPpwwRcyHAkH2rnLqHSwSLMt-Uur9C43QP5DUZ3xmth52YyGqGbRdRSsbzHb2guH72GPy5sj-hUi8AKFtqERxeyRtLH8gnXmmx_zApbN1WeveSV9cCFzRsQ8Iuyec6rXtsALhyBvINOuG81XQIBbwhuiyXXMRKjDyLWHAkcZubGhhQIPHSAapQGHVLaAIEedgaKLx5NxLS-HEvAG4OLudgwTrFr7HU4oAIvGA86LBQuGONBRlsd-mj-3iEqEGFSRlse4SBv2qJ2uTf7TBEIXDMNUcMhXaIE0HUbJ4HxDM4ubF8wmo_XNNUp__qalsX_HnIpebSwLPIDwUIggBq0Io9WTBn7I-UKj3nKDjVKAV_YII6NFfEi_nQwPM2wBCPF1yNOUiHS5Mbb3v-Vx3Uipr5gQCAvbKoxFS7ZrzhCyj_VTZUd9tm9zA-b8lQV6KIipktr1kyssKk7JEplwBTmIvyfgl9y7ST9GK_tKrWSGaZuaOkrY7Xx1W1vZBLrAYFB_1iWh37RHPtl9feqDIHAf_z5_A8)
### No_Display Firmware
  - [`No_Display_no_display.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XZBba9tAEIX_ynKeEljTSHJdZ95krQrCuixaqUkoZfFlQwxuLKLUEIL_exh5LUyf9syZndv3if4ICiXWryCkRkfhxEQT5Y7L3XsyCUQZzOq5uAlmxUL83K_6FzEvFkKbOi5uIbHdgqCMtkWl0lywUm1RPEFixR2z0IgbnRSChXKbw9a9cd1mB_qNtExski-_8aua4TEPkOyHl0ToM-E5tWhKq_P46SLr9JeXZfrYeNlqL1T1UHrJC0JC7frVeu-Ecq4TZu9chz8Sm47XyWqrM_5vlE3M4Pfsxyyf-ZzXg93u-m6_-oDE-gOE8mDV6HSgTxidxdYkSxCCkJtxXGSmYiMajcpkbASQDMmqqm1A-OHDRZJzg5kP8zoB4fsZDZPhUk6eyXHElR4gIZhfUQSBx3qWIEx95YCUcH-NlcAbjWgJfMKIlzC9xK3m6PJ5AE2Y3l3TJkTc22MlRLzVmS0hDHCS2PxlZMPeTaoH39-h2zwfZry__XPjbf_ZJ4njwFxZo5lnjNPpCw)
### Add Yours
  - you can either fork my `ehradio` repo and edit these files or request a build be added
    - use [the generator](https://trip5.github.io/ehRadio/myoptions/generator.html) and copy the link and include it in your request
