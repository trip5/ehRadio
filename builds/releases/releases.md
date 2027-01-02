## Pre-built "Official" Firmwares & WebUI Assets

These firmwares are meant for pre-built radios. They must match the device's hardware configuration.

You do not need to download any of these files if you use use the [ehRadio Flasher](https://trip5.github.io/ehRadio/flasher.html).

Click the binary name to see how that firmware is configured... skip down to [Boards](#boards).

If you need a custom hardware configuration, read the main [README](https://trip5.github.io/ehRadio) more.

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

### WebUI_Files.zip
  - this is an easy-to-download file that contains all of the WebUI files
  - you can use this to upload necessary WebUI files if automatic download fails
  - it can be uploaded as a single ZIP file (no need to extract the files)

### Web Assets
  - all other files are needed for the WebUI functionality
  - they are available here to allow automatic downloading to LittleFS during first installs or after an OTA update

## Boards
  - each of the pre-built board binaries have pre-set hardware configurations, they cannot be changed
  - to view pin usage, click the firmware's link below


### Trip5 Firmware
  - [`Trip5_sh1106_pcm_remote.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66UiBNoJT1W7DNYuFcFBuyF62sELIlUiARSamqqv--mhQK6pPnnDMzHh_PG7QnICMbNgcgwFU88gZqNGDFaVl2dOBaoTtJptadOwlm1rzK2p01DWZWrBI_-AY2bLdAgKnYBBHj0sJILVz3foIatvxA1p3wqBVJzrAoQ0F4yrqLaWBhwIq83hZHFPMSyB_gITVULh08me4PlYINMx2aWPq_LmHC1-cw5D_1OVzF54BFaQh_bcgb7Ck5M7EIwQbFDFW90KLgY_gPh2p3OK1p8r05Fvu6K8CGBsgbqFj4RtElEPBc7IA4ECoCAu7ok4iUQGIMNgiPGsV8IDD2LpBKhFgvPGVYtNKY_SErM6MS-7sXXSYU4T3YFzuw-gIZ1o6-n5FKEU1vHSLgTm9tIuA-3npFwJ1cDSPgPty6RgCTL5YRmH7aRmD8CO825Hs0pr9c87jnzxUiXPMEL-iOz-igFgH_HYUcCNDskG0zx--q7NCVOdhAZUSXRqdcrvm1JAq5oVLQpVGp0HRxVfBtUihtGJ_7K6nNKkFXd13XtMRxnspu97wZ5vXe6Y5l8-C8FJu2y7qyPrTOsaiKrC1ap8q6ou2cbf1yqOps-5E6OGbbsh40VfZalW03zNsTPlr1dorwx3UGxYxarOZzeTOxWkSpma3mc57M_OQLv16ZgGt-Swd-oo3S_q1RKtSxcYFAng2buq6Gh64Z1seni-QBgS98yn294ImRPvYZj4eT8WO_B59ChN83mIyGD9N7XLVUzIVR1A_NjCttEtXvbD_Buw2nftuZUTGyPlKbVyCg0SGwoXgGgrnv_wE)
  - [`Trip5_sh1106_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVLbbuIwEP2VaJ66kiFNoBT5zTimRDgXxQb2opUVQrZESklEXKqq6r-vJpQW9clzzpm75w26E9ARge0BKAiVjvyBGg2C8rSsLB94TuxNsqlz402imTOv827vTKOZk6qMRT-AwG4HFAKVmigJhHTQUgvPu52ghinPyLkJfe4kUgQYlKMQ-sq5SXnkoBGURbMrjygWFdA_IGJuuFy6-Aa6f9QGCMx0bGLxU8NfAkWLniowXPWwQ8jQ_IcFuj1WNm3xZLzts7XNAQi0QN9ApSEzii-Bgu8BOeMoVAlQ8EafRKJCJMZAIPS5UQEDCmP_ArlEiPGhr0yQrDR6n2VlZlxifu-iy4wjvAVymQ0o3H-goA-9-0Bqg2hyPS0FD33Ps1IY38M7geIJh-kjtEh7HghIEZgwXotMA7XH55KADiPxO4kFUOD5Id_lLrN1frBVAQS4TPjS6I2Qa3TACCCQxMJwGfKlUZtQ88WXkkr2S4ZKm0DM2Upqs8pwD3tr24667mNl98_bYdE8ufZYtXfuS7ntbG6r5tC5x7Iu867s3Dq3ZWfdXfNyqJt8d3YdHPNd1QzaOn-tq84Oi-6EIyuDJcP44asHFRi1WM3n8qpjtUg2Zraaz0U2Y9k3fr0ykdDimo5Ypo3SDNf0ScY6NR5QKPJh2zT18GDbYXN8vEg-UPjGrxO5ioRJ2cNVLxvB9EJkRjJMPh4PJ-P70fRaSGKgMJiMhnfTW7yYTTgPjeIsNjOhtMlUf3p9uncCp_5oA6NSZBlS21egoHFtQKB8Pn_1-38)
  - [`Trip5_sh1106_vs1053_3buttons.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~XVNdb6JAFP0r5D51ExQRa915G4axEvlaZtTsbjYTBFpJqBgZbZqm_31z0artE3POvfdwOHN5h_YIxDFhvQUCXCTOsCecnlce55VmPduI7HE6Me7scega0zprN8YkdI1EpDT8ASYUBRDwRKLC2OOBgScxs-3BGGsoeULGnT9kRhxwD4cyLCyFPbh3jDuR-AY9FFVjeGXeFOUeO_IKyF_gEVMsmFv49GT3ECswwZWReoxlbN-chzdnB_6ZkO9QQniKiQ62CCl2IXxCC-0Gvalji06Usz5o3WxbMGEH5B1E4lMl2BwI2Kje4dAXMRLOhYiFjwR6EYnvnieGF3yeOCu4lwEwwR8yJTwKBEbDT8gChFg9BYT2Cfy8Yq8j7NENk_JfSA2uVCokEOihzDlEVMWGU5ZAwEHNc6QEnMmXXAnY4y_hErAfviRMwMaRU74ERg_wYUL-gsHdetD7Q4muVEIlmykeUTfgQOApq9sSTAi4p_xoydNLr_RD_ieOsIll26zILKrrbKurHExgQczmSq54sMQGnAAT4ogrFvhsrsTKl2x2rSQB_R34QiqPT-kikGqRYr4brXctsaznSm8O637evFh6X-3urddy3epMV822tfZlXWZt2Vp1pstWW0Xzuq2brDi19vZZUTW9XZ291VWr-3l7xDiEwlf60ePVg_CUmC2m0-67P7lZvFLuYjrlqUvTb_xyoUIu-S0d0lQqISnGdCEjmSi8qjzr75qm7m_1rt_snz9LeGnf-GUcLEKuEvp442XFqZzxVAUUxUej_nj00K3DpRBHuExjp38_GeCirvyprwSjkXK5kCoV3UZ3ch8mHG92QCRYwb8OU-iAiz3rNyAgMUcwoTyc7v7jPw)
  - [`Trip5_st7735_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPZbqMwFP0VdJ9mJBJKyDZ-YzGNFbMIO8ksGlmE0BaJhig4qaqq_z66JKVR58k-526H48sbtGcgjgnbPRCgInVGA-EMgvK8rLQ_sI3YnmZz45s9jTwjrPP2yZhHnpGKzI2-gwm7HRAIRKqiJKDcwJuQs5kzARNybMlGwviW-pGBl6Asml15xMKiAvIHaOwrny8tPAPZHWIDJngyVjH9KeGvCcUBM0WgfNHBFqGLSQgfcEircaQ6FM_K3p60bvZgwgHIG4iUuUr4SyBgj8C84IiJBAiMJpOeSQTDFPtCeNeSUY-vJbbTE9eKMZggQ6kCH9HdFfkCCPy4gkxIIDDAXl7G7hcypkKolMW9BjYSKkhWmGZ_YM_nKGF2hTzDAVMwPzwDAmMcd7EOCDg47-ogAWd-ayOBcff1nYkExjN4N6F4Rod6hfp4Kv9XeGHxXQMWRSy-VzR2PU4DIPCQ120JJnAaKBavadZ3kSyiv5OYAgE_3-e73HJ1ne91VYAJPk_8pZIbyteYgBVgQhJT5XPmL5XYMOkvPiMpd39xJqQKaOiuuFSrjAOBJ60PLbGsx0o_nbbDonm29LE6TKyXctvqXFfNvrWOZV3mbdlada7LVlu75mVfN_nukjo45ruqGRzq_LWuWj0s2jO6JBSOZPH9pwYRKLFYhSG_USwWyUZ5qzCkmedmX_j1SkVU0ls6cjOphHTRpp6MZapsIFDkw0PT1MO9Pgyb4-NHaAQEvvDrhK8iqlL3_kbLhrpyQTPF3e6xx8PpeNatQB9IcN0GU2c4md_hLmxYyJTw3Vh5VOAKdPvctXs34dz9PIESKbIeUttXICDRNjChPF2e-v0f)
  - [`Trip5_ili9488_pcm_1button.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVPZbqMwFP0VdJ86EgklW1O_sZjGilkGm2QWjSxCmBaJBhRIqqrqv48uIYs6T_Y55246vv6A5ghkrMNmBwSoiMajgRgP3Py4LFpnYGqBOYvn2p05823NK9PmRZv7thaJ2PK_gQ7bLRBwRaT80KVcwxvj7HEyn4MOKdZkI6HdRY6v4cXNs2qb7zEzK4D8Bho4yuFLA09XdodYgw62DFRAf0j4o0NWY6RwlSM62CC0MAjhX2xSlAX2VHX2qszNoW2rHehQA_kAETFLCWcJBMwR6CfsMxECgdF0emFCwTDEPBF2nzK64HPKBfcJoIP0pHIdBPc9cgQQeOxBLCQQGGCkHbOnhQyoECpiARCYgI4OKTdMMMic9th2OLZ_6CGPsfwM9LNhmIrNTr4BgTF26-0jMJ7fekhg0o3dOUhg8gCfOmSv6M5lvnZ_yP-f78Tiq7rM91nwpGhg2Zy6QAA1OIksWNFYqu8Ji5dXhVO3V86FJPPprzCgQMBJd-k2Nay2THdtkYEODg-dpZJrylf0WiQMqHI4c5ZKrJl0Flcl4tZPzoRULvWshEuVxBwIvLRt3RDDeC7al8NmmFWvRrsv6qnxlm-aNm2LatcY-7zM0yZvjDJt86Y1ttXbrqzS7Sl0sE-3RTWoy_S9LJp2mDVHtE8obMmCp-sMwlVikXgev5lYLMK1shPPo7FtxV_4VaJ8Kukt7VuxVEJaaNOFDGSkTCCQpcO6qsrhrq2H1f75LI2AwBd-FfLEpyqynm5mWVNLLmisuNVtwWQ4mzx0u3ERQtzCwWw8nM7vcUnWzGNKOFagbCpwN7ot78p96nDsfpSrRISsjdTmHQhItA10yA-np_78Bw)
  - [`Trip5_ili9488_pcm_1button_full.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~bVTbjqM4EP0VVPsyK5EQch-_gTEdK9wGm2RnL7IIoaeRaIgC6enRqP99VYSQ1kzzYp-qU1WuQ9k_oXkBMtPhUAEBJqLZdCRmIyd_2RYtHZlaYC7jtfbJXPq25pZp86StfVuLRGz5f4IOxyMQcESk_NBhnoY77vHP8_UadEgxJ58K7VNEfQ03Tp7Vx_yMkVkB5B9gAVXU2xq4OrJbxB50sGWgAvaXhP90yE7I5LGKeAA6xJIq4VhGt1IPdBCOoqJjNsi0MB7hI9YvygKPo07ZszIPl7atK_V4KUvQ4QTkJ4iIW0rQLRAwp5gMsc9FCASmi8VgCQVHink12H3IdMC3kAH3AaCDdKVyKIJJj6gAAp97EAsJBEbItGP-sJEBE6JrlsAcdFRQOWGCJHPRY5t6WH7VQy_G9EvQb4JiKBa76goEZlitl5fAbP1eYwLmDBNdFSZgzu8yI8QqN7UJmOtBcgLzFbzpkD2jkkMv7fmS_97L1YoT4nDf58GDYoFle8wBAuiDq5MHOxZL9SXh8fbu8ZjTe26JJPfZ32HAgABNq_SYGlZbplVbZKAD9UK6VXLPvB27JwkDpqjH6VaJPZd0c_dEnvXV40Iqh7lW4kmVxNjqU9ueGmIY34r26XIYZ_Wz0Z6L08L4nh-aNm2LumqMc17maZM3Rpm2edMax_p7Vdbp8UodndNjUY9OZfqjLJp2nDUvKJ9QWJIHD_czCEeJTeK63rsTi024V3biuiy2rfgX-y5RPpPsvdm3YqmEtFCmwRjISJlAIEvHp7oux1V7GtfnbzfXFAj8Yt-FXuIzFVkP786yZ5bcsFh5Fiafz8fL-aqbo8ER4vCMlrPxYj3Be7DnLleCWoGymcDZ6G5El-5NhxecGRwrP3SSrmlHmLPJqpciQq6NxNf89s9f8bX545g_FlWu8VjZiZRh0L09Gn6TV9eduO7k3-p3UhJ1lCuJurMPSU64DwbS1HU-JEUx2w2ktbv6kIQXayDNXfvjTJ71dSBZ7gJv7OEHEJA4OqBDfrm2_vY_)
  - [`Trip5_es3c28p.bin`](https://trip5.github.io/ehRadio/myoptions/generator.html#~ZVRdb-IwEPwr1T7dSYGQhFLqt8RxwML5uNiB3p1OVghci8QRRNJWVdX_floSCKVvnpn17Hp35XeoXoA4Bix3QIDJxLF70rlh0qH2OLn5dmJ6kTVKx9_BgNUKCPgy0WHsM3GDJy74vTO0wIAcxUwyzeTYsZApNkB-g5Jt-OmgAzVynBEY4KlIR-xBwR8Dij0GpxNPC-brhEdggPTDkGoqZmZ7Cv325A-Odyq84-LxL75hXTmFPd6DAXsg7yAT7mpJZ0DAstEOcchlDATs29szE0uOIViyCpT2KRAYjlpEJWqDFqVSAYEehnopn0xVxKQ8VktgiI7cljqkAnMOW-g18KSKFP3vWuTHGTqOT_DohLnDTLHWGLM1TdXcplr6LpKjK5YKZDGLkpcxiD5pPMKMFlagZPsia3w5DgL43stZEBjalwMBAg5eOc8FI_DSeTwEnPsOW6hbHbYRdwa-g_gOPgwo_uHozr2uD8_rr71uWNw_n4chjyaaRa4nGJaBGjQij-YsVfpHxtNZp3SdbWyuW_uVxfY1LPajcT0x3QM_YfsKOyeseMh-xREDAjTf5avcdOttvqs3BRhARUxnWi2YmLOu4DhimgpOZ1ouuKLTTkmE-1NwqbTPAjcTSmcpTvqprvcVMc3HTf30vOwX5T-zPmz2t-brelnVeb0pd5V5WG_XebWuzG1er6vaXJWvu22Zr5rQ3iFfbcrefpu_bTdV3S-qF5yW1JiSR5OuBulrOc2CQFxULKfxQntZELDUc9Mrfp7pkCl2SYduqrRULrb1TEYq0bg3Rd7fl-W2v6v3_fLweJJwha74eSyykOnEnVzUsmCumrJUCxfNh8P-aHh33N2zEON-90ZO_3Y8wC1f8IBrSd1Ie0ziHh7_h6PdhwEvuJ_HHZq72Owpn0zbUbBUB3FKmQ7jCD-ZtoJ2lUL3QXP7-J2MB-i0fAMCCrsNBqyfmw35-A8)
