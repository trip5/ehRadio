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
  - [`Trip5_sh1106_pcm_remote.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6pAEP0rZJ56E5SC1nr3DZe1blw-wi5yP3KzQaSVBIUI2jRN__vNUK2mTzvnnJnZ2cPwDu0JyMiE9R4IMBmNnIEcDbzitCw7OrCNwJ7EU-POnvgzY15l7daY-jMjkrHr_wATNhsg4MlI-6HHhIGRXNj2_QQ1bPmJjDvuUCMUzMOiDAXuSOMuor6BgVfk9aY4oJiXQP4CC6imYmnh6an-kCmYMFOBjoT7-xLGbHUOA_ZLncMkOgdemAbwz4S8wZ6CeTriAZggPU1lL7QouBg-41DtFqfVTb7Th2JXdwWY0AB5BxlxV0u6BAKOjR0Q-1yGQMAefRGh5EiMwQTuUC09FwiMnQukAiHWc0dqL0wUZn_KUs-owP72RRcxRXgP5sUOrL5AD2tHP89Ipoimtw4RsKe3NhGwH2-9ImBProYRsB9uXSOAyRfLCEy_bCMwfoQPE_IdGtNfrljU8-cKHqxYjBd0hyM6qLjP_oQBAwI022ebzHK7Ktt3ZQ4mUBHSpVYpEyt2LQkDpqngdKllyhVdXBV8m-BSaY_N3UQoncTo6rbrmpZY1kvZbY_rYV7vrO5QNg_Wa7Fuu6wr631rHYqqyNqitaqsK9rO2tSv-6rONp-pg0O2KetBU2VvVdl2w7w94aNlbycPnq4zSE_LRTKfi5uJ5SJM9SyZz1k8c-Nv_CrRPlPslvbdWGmp3FujZKAibQOBPBs2dV0N910zrA8vF8kBAt_4VSgSn-nIfcJZnrOqxUYpc9WCxVq42H08Hk7Gj_12fAkhftTBZDR8mN7jAqZ8zrWkbqBnTCody36T-7k-TDj1_4CnZYSsi9T6DQgo9A1MKI5AMPfjPw)
  - [`Trip5_sh1106_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66UiBNoID8FhynWDgXxQb2opUVQrZESklEDFVV9d9XE0qL-uQ558yM54z9Bt0ZyMiG7QEIMJmOvIEcDYLyvKwMHbhW7E6ymXXnTqK5FdZ5t7dm0dxKZeZHP8CG3Q4IBDLVURIwYWEkF657P0ENW16Qdcc9aiWCBViUo8A9ad2lNLIwCMqi2ZVHFIsKyB9gMdVULB08A9UfcgM2zFWsY_ZTwV8bihYzZaCp7GGH0MfwH17Q7fFm3RbP2t2ejGkOYEML5A1kyn0t6RIIeC7YFxxxmQABd_RJJJIjMQYbuEe1DHwgMPaukAqEWM89qYNkpTD7Iks9pwL7u1ddZBThPdhXb0Bg-oGCvvThA8kNosmtWwIu5l68EhhP4d2G4hnN9BWKpT0PNggWaB6vWaaAmOOptEHxiP1OYgYEaH7Id7njmzo_mKoAG6hI6FKrDRNrTMAKsCGJmaaC06WWG67o4ktJhf9LcKl0wEJ_JZReZbiHvTFtRxznqTL703ZYNM-OOVbtg_NSbjuTm6o5dM6xrMu8Kzunzk3ZGWfXvBzqJt9dUgfHfFc1g7bOX-uqM8OiO6NlmjEW61Dw9GsIKTXOwePHGy7QcrEKQ3FjQy6SjZ6vwpBlcz_7xq9XOmKK3dKRnyktlY-7-yRjlWoXCBT5sG2aengw7bA5Pl0lDwh849eJWEVMp_7jzSwb5qsFy7Twsfl4PJyMp6PZrZDEQGAwGQ0fZvf4jTY85FpSP9ZzJpXOZP8f-3bvNpz7nxxomSLrI7V9BQIKdwk2lKfL-7__Bw)
  - [`Trip5_sh1106_vs1053_3buttons.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb-IwEPwr0T71pEAIoZTzm-M4JSJfFxvQ3elkhSQtkVKCSKCqqv730wYKaZ_smd0djcbrd2hOQCwdNjsgwEVsjQfCGjjFaVG2bGBqoTlNZtqdOQ1sza3SZqvNAluLRUKDH6BDngMBR8QqiBzua3gTc9McTbGGkmek3XljpkU-d3AoxcJKmKN7S7sTsafRY17WmlNkdV4csCMrgfwFHjLF_IWBpyO7Q6xBB1uG6jGSkdm7j3t3C_7pkO1RQjiKiQ42CCl2IXxCC80WvalTg06UtTm2bb1rQIc9kHcQsUeVYAsgYKJ6hwNPREhYVyISHhLoRcSefZkYX_Fl4qJgXwdAB2_MlHAoEJiMPyHzEWL1HBDaJ_Dzhp2OMCc9JuG_kBrdqERIIDBAmUuIqIoN5yyBgIWal0gJWLMvuRIwp1_CJWA-fEmYgIkj53wJTB7gQ4fsBYPre2gPxwJdqZhKNlc8pLbPgcBTWjUF6OBzR3nhiifXXukF_E8UYhNLd2meGrSt0l1bZqAD8yO2UHLN_RU24AToEIVcMd9jCyXWnmTzWyX26W_fE1I53KVLX6plgvlu23bfEMN4LtvtcTPM6hejPZT7e-O12DRt2pb1rjEORVWkTdEYVdoWTWvk9euuqtP83Do4pHlZD_ZV-laVTTvMmhPGwRLOQ-X6XnwzIYRCH1742OMcJeZL1-3C-OTm0VrZS9fliU2Tb_xqqQIueZ8OaCKVkBSzu5KhjBW-X5YO93VdDXftflgfnj9L-JLf-FXkLwOuYvrY87LmVM55onyK4pPJcDp56HbkWohC3LCpNbyfjXB7157rKcFoqGwupEpEt-ad3IcOp95iiBgr-BUxhQ7Y2LN5AwISwwUdiuN5IT7-Aw)
  - [`Trip5_st7735_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPbbqMwFPwVdJ66Egkl5LZ-A2MSK-Yi7CTbXa0sQmiLRAMKTqqq6r-vTFIadZ_sGZ_LeHz8Du0ZkGPC7gAICE-c0YA7A784r0qFB7YR2dN0btzZ09Azgiprn4156BkJT93wB5iw3wMCnycyjH3CDL3jYjZzJmBCpkvSETfuEhwaeuMXeb0vjjoxLwH9ARJhidnK0qsvuoVvwQRPRDIivwT8NSFvdCT3JeYdbDV0dZCGj7pJq3RL2eQv0t6dlKoPYEID6B14Ql3J8QoQ2CMwLzikPAYEo8mkZ2JOdYh9IbxryqjH1xTb6YlrxhhMEIGQPtbo_oowBwQ_ryDlAhAMdC0vpYuliAjnMqFRr4GOuPTjtQ6zP7GHmZYwu0KW6gZTMD89AwRj3e5iHSBwdL-rgwic-a2NCMbd7TsTEYxn8GFC_qId6hWq46n4X-GF1e_q0zCk0UKSyPUY8QHBY1a1BZjAiC9ptCFpX0XQkPyOIwIIcHbI9pnlqio7qDIHEzCL8UqKLWEbHaAzwIQ4IhIzileSb6nAy6-ThLkPjHIhfRK4aybkOmWA4FmppkWW9VSq59NumNcvljqWzcR6LXatylRZH1rrWFRF1hatVWWqaJW1r18PVZ3tL6GDY7Yv60FTZW9V2aph3p61SzglJJIBo8mXCO0Hcx9otLjhfMmX6yBgN9fgy3grvXUQkNRz02_8Zi1DIsgtHbqpkFy42ruejEQibUCQZ8OmrqvhQTXD-vj0eTQCBN_4TczWIZGJu7jRsiWuWJJUMrebgPFwOp51c9EfxHoGB1NnOJnf6wHZ0oBKjt1IeoTrueiGvCv3YcK5-1G-5IlmPU3t3gCB0F6CCcXp8v4f_wA)
  - [`Trip5_ili9488_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVNrb5swFP0r6H7aJBKaZ1N_A2MaK-Yx7CTrpskihLVINKBAUlVV__t0CXmo-2Sfc-6L48sH1EcgIxM2OyDAZDQa9uSo52bHRd7Q3sAIBtN4ZnwbTH3H8IqkfjFmvmNEMrb972DCdgsEXBlpP3SZMPDGBX8Yz2ZgQoI1-VAa3yLqG3hxs7TcZnvMTHMgv4EFVFOxsPB0VXvINZjgqEAH7KeCPyakFUZKV1PZwhqhjUEI_2KTvMixp67SVz3YHJqm3IEJFZAPkBG3taQLIDAYgnnCPpchEBhOJhcmlBxDBifC6VKGF3xOueAuAUxQntIuRXDXISqBwEMHYqmAQA8jnZg_zlXApNQRD4DAGEx0SLvhEoMGkw47VGD7-w6KGMtPwTwbhqnY7OQbEBhht84-AqPZrYcExu3YrYMExvfwaUL6iu5c5mv2h-z_-U4svqrLfZ8Hj5oFtiOYCwRQg5PIgxWLlf6x5PHiqgjmdsq5kOI--xUGDAjQZJdsE8tuimTX5CmYQEVIF1qtmVixa5EwYJoKThdarrmi86sSCftJcKm0yzx7KZRexgIIvDRNVRPLes6bl8Omn5avVrPPq4n1lm3qJmnycldb-6zIkjqrrSJpsrqxtuXbriiT7Sm0t0-2edmriuS9yOumn9ZHtI_GjAXaEzy6DoFGCfuJB483nKvlfOl54uYz5Dxca2fpeSx27PgLv1pqnyl2S_t2rLRUNnp3IQMV6QEQSJN-VZZFf9dU_XL_fJaGQOALvwrF0mc6sh9vZlkzW81ZrIXdrsa4Px3ftwtzEUJczd501J_M7nBz1tzjWlI70A6TuDDt6rflPk04tr-Zq2WErIPU5h0IKPQSTMgOp_f__Ac)
  - [`Trip5_ili9488_pcm_1button_full.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~bVRdj5s6EP0raO5Lr0RCyHf9BsZsrJiPYpPcbe-VRRK2i8SGKJDtVtX-96shCYna5cWcmTMznqMZ_4L6FcjIhM0eCDAZj4Y9Oep5-euyaGjPNkJ7msyNT_Y0cA2_zOpnYx64RiwTJ_gbTNjtgIAnYx1EHhMG_nHBP4_nczAhw5x8KI1PMQ0M_PHybbXLjxi5LYB8AxZSTcXSwtNT7SHXYIKrQh2yfxT8Z8L2gEye6JiHYEKiqJaeY7UnFWCC9DSVLbNGpoPxCJ-wflEWeB192L5oe3Nqmmqvn05lCSYcgPwCGXNHS7oEAvYQkyEOuIyAwHAy6SyR5Eixzwb3EjLs8DWkw5cAMEH5SnsUweCCqAQCny8gkQoI9JDpJvxhoUImZdssgTGYqKD2ohRJ9uSCXSqw_OwCRYLpp2BeBcVQLHbWFQiMsNpFXgKj-b3GBOwRJjorTMAe32RGiFWuahOw553kBMYzeDdh-4JKdr00x1P-Zy9nK06Ix4OAhw-ahY4rmAcE0AdnJw9XLFH6S8qT5c0jmHfxXBMpHrCvUciAAM322S6znKbM9k2xBROoiOhSqzUTK3ZLEoVMU8HpUss1V3Rx88TCeRRcKu0x30mF0mmCrT43zaEmlvW9aJ5Pm_62erGaY3GYWD_yTd1kTVHta-uYl3lW57VVZk1eN9au-rEvq2x3pvaO2a6oeocy-1kWddPf1q8oH00YC7UveHy7BAolnEcePtzZPC0Xqe-LuzbkIlprN_V9lrhO8pt9leqAKXZvDpxEaakc1K4zhirWNhDYZv1DVZX9fXPoV8fvV9cQCPxmX0UiDZiOnYe7u6yZoxYs0cLB5ONxfzqetcPVOSKcqN501J_MB7gca-5zLakTapdJHJh2Tdp07ya84iDhrAWRl7ZNe9IeDWYXKWLkukh8y6-D8IZP0F-7_KnY5wZPtJsqFYXtg2TgN3jz_YHvD_7d_0lK45ZyJlF_9CHJi9ZhRxr63oekOGGrjjT3Zx-ScNs60th3P84knMeO5PgTXOPNTyCgcJ7AhPx0bv39fw)
  - [`Trip5_es3c28p.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVRdb-IwEPwr1T7dSYFAktLUb8FxwML5uNiB3p1OVoBci8QBImmrqup_P20SCKVvnpn17Hp35XcoX4DYBix3QIDJxLZ60r5h0qaWm9x8OzG9aDhK3e9gwHoNBHyZ6DD2mbjBExf83naGYECOYiaZZtK1h8isNkB-g5Jt-OmgAzWy7REYMFaRjtiDgj8GrA4YnE7GWjBfJzwCA6QfhlRTMTPbU-i3J39Q3ynxjofHv_iGorRXlnsAAw5A3kEm3NOSzoDA0EI7xCGXMRCwbm_PTCw5hmDJKlDap0DAGbWIStQGLUqlAgI9DB2nfDJVEZOyrpaAg47ckjqkAnM6LRw38KSKFP3vWuTHGTq6J1g7Ye4wU6w1xmxNUzW3qJa-h-ToiqUCWcyi5GUMok8ajzDjECtQsn3R0L0cBwF87-UsCDjW5UCAgI1XznPBCLx0Hg8B-77DQ9SHHbYQdwa-jfgOPgxY_cPRnXtdHZ-Lr71uWNw_n4chjyaaRd5YMCwDNWhEHs1ZqvSPjKezTuk629hct_Yri-1rWOxH43piugd-wtYVtk9Y8ZD9iiMGBGi-y9e56VXbfFdtVmAAFTGdabVgYs66guOIaSo4nWm54IpOOyUR3k_BpdI-C7xMKJ2lOOmnqjqUxDQfN9XT87K_2v8zq-PmcGu-FsuyyqvNfleax2Jb5GVRmtu8KsrKXO9fd9t9vm5Ce8d8vdn3Dtv8bbspq_6qfMFpSY0peTTpapC-ltMsCMRFxXIaL_Q4CwKWjr30ip9nOmSKXdKhlyotlYdtPZORSjTuzSrvH_b7bX9XHfr74-NJwhW64uexyEKmE29yUcuCeWrKUi08NHec_si5q3f3LMS4372R3b91BxYu7YIHXEvqRXrMJC5i_UHUfh8GvOCC1ks097DbUz6ZtrNgqQ7ilDIdxhH-Mm0J7S6F3oPmVv2fuAN0Wr4BAYXtBgOK52ZFPv4D)
### No_Display Firmware
  - [`No_Display_no_display.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XZFbi9swEIX_ijhPW1BobadpOm-O5YKJL8Ky90IpIheVBtKNWe8GliX_vYytmNAnnTmjGc18-kB_BkUS22cQUqOjcGaimXLn9eE1mQWiDBb1UtwFi2Ilfhw3_R-xLFZCmzouPkFivwdBGW2LSqW5YKXaoniCxIY7ZqERdzopBAvldqe9e-G63QH0E2mZ2CRff-ZTNcNhHiDZD6-J0GfCMbVqSqvz-Okq6_TeyzJ9bLxstReqeii95AEhoQ79Znt0QjnXCXN0rsMviV3H42S11RnfN8omZvB79mOWv3md55PdH_ruuHmHRAf6gNFZbE2yBiEIuZTjIjMVG9FkVCZjI4BkJFZVbQPCNx-ukpwbLHyY1wkIX0cQzIFLOTly4ogrPS5CsLxhBgI_m47kQJj7ygEg4fstRAJPNIEk8AoTTML8Greao-vlASth_uWWLSHi3h4iIeKpRpKEMMBFYveXkQ1zN6kefL-HbvN8eOP15c1Nu_1nXyTOA3NljWaeMVvbdxDKk1XTx7g3EBdc_gE)
### Add Yours
  - you can either fork my `ehradio` repo and edit these files or request a build be added
    - use [the generator](https://trip5.github.io/ehRadio/myoptions/generator.html) and copy the link and include it in your request
