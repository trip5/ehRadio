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

//  This shows the format of this section which is processed by fix_web_assets_and_releases.py to create Releases
//
//  filename used for OTA update                 ESP Board family (all boards in the same family will share bootloader, partitions)      * If any of these 3 fields are missing
//  prefix is contributor/builds folder name + _  |                ESP chip family (used by flasher)                                     * (or not formatted exactly like this),
//                    |    the build name + .bin  |                 |          Contributer's Name / Github ID (shown on Releases page)   * this firmware will not be added to Releases
//                    ↓     ↓                     ↓                 ↓           ↓
//  #define FIRMWARE "trip5_my_eh_radio.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
//  #define FIRMWARE_NAME "Nice ehRadio" // "https://nice.com/ehRadio/"
//                         ↑                          ↑
//  Used by Web-flasher & ehDP as a friendly name    The URL shown on the Releases page (optional but highly recommended)
#if defined(SH1106_PCM_REMOTE)
  #define FIRMWARE "Trip5_sh1106_pcm_remote.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "OLED with Remote" // "https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9TSDExMDYiLCJkbiI6IlNIMTEwNiAoSTJDIE9MRUQpIiwiYW4iOiJJMlMgKFBDTSBJMlMgRGVjb2RlcikiLCJjaSI6WyJFTkNfQ0xLL0VOQ19EVC9FTkNfU1ciLCJCVE5fUExBWSIsIkJUTl9QUkVWIiwiQlROX05FWFQiLCJCVE5fVVAiLCJCVE5fRE9XTiJdLCJjcCI6WyJMRURfUElOIiwiUkdCX0xFRF9QSU4iLCJTRF9DUyJdLCJjcyI6WyJBIl0sImNvIjpbIkVOQ19TVEVQUyIsIkxFRF9JTlZFUlQiXSwiY2QiOlsiVElNRVpPTkUiLCJDTE9DS19UV0VMVkUiLCJPTkVfQ0xJQ0tfU1dJVENIIiwiUExBWUxJU1RfREVGQVVMVF9VUkwiLCJTU19QTEFZSU5HIiwiU0RfU0hVRkZMRSIsIlNIT1dfQlVGRkVSQkFSIiwiU0hPV19WVV9NRVRFUiIsIlNNQVJUX1NUQVJUIiwiU05UUF8xIiwiU05UUF8yIiwiVk9MVU1FX1BBR0UiLCJXRUFUSEVSX0xBVCIsIldFQVRIRVJfTE9OIiwiV0lGSV9TQ0FOX0JFU1RfUlNTSSJdLCJmbiI6InNoMTEwNl9wY21fcmVtb3RlIiwiYnkiOiJUcmlwNSIsInAiOnsiU1BJQV9TQ0siOiIyMSIsIlNQSUFfTUlTTyI6IjEzIiwiU1BJQV9NT1NJIjoiMTQiLCJJMkNfU0RBIjoiNDIiLCJJMkNfU0NMIjoiNDEiLCJJMlNfRE9VVCI6IjEyIiwiSTJTX0JDTEsiOiIxMSIsIkkyU19MUkMiOiIxMCIsIkVOQ19DTEsiOiI0MCIsIkVOQ19EVCI6IjM5IiwiRU5DX1NXIjoiMzgiLCJCVE5fUExBWSI6IjE4IiwiQlROX1BSRVYiOiIxNyIsIkJUTl9ORVhUIjoiMTYiLCJCVE5fVVAiOiIxNSIsIkJUTl9ET1dOIjoiNyIsIkxFRF9QSU4iOiI4IiwiUkdCX0xFRF9QSU4iOiI0OCIsIlNEX0NTIjoiNDcifSwidiI6eyJFTkNfU1RFUFMiOiI0IiwiU0RfU1BJIjoiQSIsIlRJTUVaT05FIjoiQ2FuYWRhL0F0bGFudGljIiwiRU5DX1BVTExVUCI6InRydWUiLCJFTkNfU1dfUFVMTFVQIjoidHJ1ZSIsIkxFRF9JTlZFUlQiOiJ0cnVlIiwiQ0xPQ0tfVFdFTFZFIjoidHJ1ZSIsIk9ORV9DTElDS19TV0lUQ0giOiJ0cnVlIiwiU1NfUExBWUlORyI6InRydWUiLCJTRF9TSFVGRkxFIjoidHJ1ZSIsIlNIT1dfQlVGRkVSQkFSIjoidHJ1ZSIsIlNIT1dfVlVfTUVURVIiOiJ0cnVlIiwiU01BUlRfU1RBUlQiOiJ0cnVlIiwiVk9MVU1FX1BBR0UiOiJmYWxzZSIsIldJRklfU0NBTl9CRVNUX1JTU0kiOiJ0cnVlIiwiUExBWUxJU1RfREVGQVVMVF9VUkwiOiJodHRwczovL2dpdGh1Yi5jb20vdHJpcDUvd2Vic3RhdGlvbnMvcmVsZWFzZXMvbGF0ZXN0L2Rvd25sb2FkL3RyaXA1LXJhZGlvLXBsYXlsaXN0LmNzdiIsIlNOVFBfMSI6ImNhLnBvb2wubnRwLm9yZyIsIlNOVFBfMiI6InBvb2wubnRwLm9yZyIsIldFQVRIRVJfTEFUIjoiNDQuNjQ3MzgiLCJXRUFUSEVSX0xPTiI6Ii02My41ODAyIn19"
#endif
#if defined(SH1106_PCM_1BUTTON)
  #define FIRMWARE "Trip5_sh1106_pcm_1button.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "OLED with 1-Button" // "https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9TSDExMDYiLCJkbiI6IlNIMTEwNiAoSTJDIE9MRUQpIiwiYW4iOiJJMlMgKFBDTSBJMlMgRGVjb2RlcikiLCJjaSI6WyJFTkNfQ0xLL0VOQ19EVC9FTkNfU1ciLCJCVE5fTkVYVCJdLCJjcCI6WyJTRF9DUyJdLCJjcyI6WyJBIl0sImNvIjpbIkVOQ19TVEVQUyIsIkxFRF9JTlZFUlQiXSwiY2QiOlsiVElNRVpPTkUiLCJDTE9DS19UV0VMVkUiLCJPTkVfQ0xJQ0tfU1dJVENIIiwiUExBWUxJU1RfREVGQVVMVF9VUkwiLCJTQ1JFRU5fRkxJUCIsIlNTX1BMQVlJTkciLCJTRF9TSFVGRkxFIiwiU0hPV19CVUZGRVJCQVIiLCJTSE9XX1ZVX01FVEVSIiwiU01BUlRfU1RBUlQiLCJTTlRQXzEiLCJTTlRQXzIiLCJWT0xVTUVfUEFHRSIsIldFQVRIRVJfTEFUIiwiV0VBVEhFUl9MT04iLCJXSUZJX1NDQU5fQkVTVF9SU1NJIl0sImZuIjoic2gxMTA2X3BjbV8xYnV0dG9uIiwiYnkiOiJUcmlwNSIsInAiOnsiU1BJQV9TQ0siOiIyMSIsIlNQSUFfTUlTTyI6IjEzIiwiU1BJQV9NT1NJIjoiMTQiLCJJMkNfU0RBIjoiNDIiLCJJMkNfU0NMIjoiNDEiLCJJMlNfRE9VVCI6IjEyIiwiSTJTX0JDTEsiOiIxMSIsIkkyU19MUkMiOiIxMCIsIkVOQ19DTEsiOiI3IiwiRU5DX0RUIjoiMTUiLCJFTkNfU1ciOiIxNiIsIkJUTl9ORVhUIjoiMTciLCJTRF9DUyI6IjQ3In0sInYiOnsiRU5DX1NURVBTIjoiNCIsIlNEX1NQSSI6IkEiLCJUSU1FWk9ORSI6IkNhbmFkYS9BdGxhbnRpYyIsIkNMT0NLX1RXRUxWRSI6InRydWUiLCJPTkVfQ0xJQ0tfU1dJVENIIjoidHJ1ZSIsIlNDUkVFTl9GTElQIjoidHJ1ZSIsIlNTX1BMQVlJTkciOiJ0cnVlIiwiU0RfU0hVRkZMRSI6InRydWUiLCJTSE9XX0JVRkZFUkJBUiI6InRydWUiLCJTSE9XX1ZVX01FVEVSIjoidHJ1ZSIsIlNNQVJUX1NUQVJUIjoidHJ1ZSIsIlZPTFVNRV9QQUdFIjoidHJ1ZSIsIldJRklfU0NBTl9CRVNUX1JTU0kiOiJ0cnVlIiwiUExBWUxJU1RfREVGQVVMVF9VUkwiOiJodHRwczovL2dpdGh1Yi5jb20vdHJpcDUvd2Vic3RhdGlvbnMvcmVsZWFzZXMvbGF0ZXN0L2Rvd25sb2FkL3RyaXA1LXJhZGlvLXBsYXlsaXN0LmNzdiIsIlNOVFBfMSI6ImNhLnBvb2wubnRwLm9yZyIsIlNOVFBfMiI6InBvb2wubnRwLm9yZyIsIldFQVRIRVJfTEFUIjoiNDQuNjQ3MzgiLCJXRUFUSEVSX0xPTiI6Ii02My41ODAyIn19"
#endif
#if defined(SH1106_VS1053_3BUTTONS)
  #define FIRMWARE "Trip5_sh1106_vs1053_3buttons.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "OLED with 3-Buttons" // "https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9TSDExMDYiLCJkbiI6IlNIMTEwNiAoSTJDIE9MRUQpIiwiYW4iOiJWUzEwNTMgKFNQSSBBdWRpbyBEZWNvZGVyKSIsImNpIjpbIkVOQ19DTEsvRU5DX0RUL0VOQ19TVyIsIkJUTl9HT1RPMSIsIkJUTl9HT1RPMiIsIkJUTl9HT1RPMyJdLCJjcCI6WyJSR0JfTEVEX1BJTiIsIlNEX0NTIl0sImNzIjpbIkEiLCJCIl0sImNvIjpbIlZTMTA1M19SU1QiLCJWU19QQVRDSF9FTkFCTEUiLCJMRURfSU5WRVJUIl0sImNkIjpbIlRJTUVaT05FIiwiQ0xPQ0tfVFdFTFZFIiwiT05FX0NMSUNLX1NXSVRDSCIsIlBMQVlMSVNUX0RFRkFVTFRfVVJMIiwiU0NSRUVOX0ZMSVAiLCJTU19QTEFZSU5HIiwiU0RfU0hVRkZMRSIsIlNIT1dfQlVGRkVSQkFSIiwiU0hPV19WVV9NRVRFUiIsIlNNQVJUX1NUQVJUIiwiU05UUF8xIiwiU05UUF8yIiwiVk9MVU1FX1BBR0UiLCJXRUFUSEVSX0xBVCIsIldFQVRIRVJfTE9OIiwiV0lGSV9TQ0FOX0JFU1RfUlNTSSJdLCJmbiI6InNoMTEwNl92czEwNTNfM2J1dHRvbnMiLCJieSI6IlRyaXA1IiwicCI6eyJTUElBX1NDSyI6IjEyIiwiU1BJQV9NSVNPIjoiMTMiLCJTUElBX01PU0kiOiIxMSIsIlNQSUJfU0NLIjoiMjEiLCJTUElCX01JU08iOiIyIiwiU1BJQl9NT1NJIjoiMSIsIkkyQ19TREEiOiI0MiIsIkkyQ19TQ0wiOiI0MSIsIlZTMTA1M19DUyI6IjkiLCJWUzEwNTNfRENTIjoiMTQiLCJWUzEwNTNfRFJFUSI6IjEwIiwiVlMxMDUzX1JTVCI6Ii0xIiwiRU5DX0NMSyI6IjQwIiwiRU5DX0RUIjoiMzkiLCJFTkNfU1ciOiIzOCIsIkJUTl9HT1RPMSI6IjE2IiwiQlROX0dPVE8yIjoiMTciLCJCVE5fR09UTzMiOiIxOCIsIlJHQl9MRURfUElOIjoiNDgiLCJTRF9DUyI6IjQ3In0sInYiOnsiVlMxMDUzX1NQSSI6IkEiLCJFTkNfU1RFUFMiOiIyIiwiU0RfU1BJIjoiQiIsIlRJTUVaT05FIjoiQ2FuYWRhL0F0bGFudGljIiwiVlNfUEFUQ0hfRU5BQkxFIjoiZmFsc2UiLCJDTE9DS19UV0VMVkUiOiJ0cnVlIiwiT05FX0NMSUNLX1NXSVRDSCI6InRydWUiLCJTQ1JFRU5fRkxJUCI6InRydWUiLCJTU19QTEFZSU5HIjoidHJ1ZSIsIlNEX1NIVUZGTEUiOiJ0cnVlIiwiU0hPV19CVUZGRVJCQVIiOiJ0cnVlIiwiU0hPV19WVV9NRVRFUiI6InRydWUiLCJTTUFSVF9TVEFSVCI6InRydWUiLCJWT0xVTUVfUEFHRSI6InRydWUiLCJXSUZJX1NDQU5fQkVTVF9SU1NJIjoidHJ1ZSIsIlBMQVlMSVNUX0RFRkFVTFRfVVJMIjoiaHR0cHM6Ly9naXRodWIuY29tL3RyaXA1L3dlYnN0YXRpb25zL3JlbGVhc2VzL2xhdGVzdC9kb3dubG9hZC90cmlwNS1yYWRpby1wbGF5bGlzdC5jc3YiLCJTTlRQXzEiOiJjYS5wb29sLm50cC5vcmciLCJTTlRQXzIiOiJwb29sLm50cC5vcmciLCJXRUFUSEVSX0xBVCI6IjQ0LjY0NzM4IiwiV0VBVEhFUl9MT04iOiItNjMuNTgwMiJ9fQ%3D%3D"
#endif
#if defined(ST7735_PCM_1BUTTON)
  #define FIRMWARE "Trip5_st7735_pcm_1button.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "Color Screen with 1-Button" // "https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9TVDc3MzUiLCJkbiI6IlNUNzczNSAoU1BJIFRGVCkiLCJhbiI6IkkyUyAoUENNIEkyUyBEZWNvZGVyKSIsImNpIjpbIkVOQ19DTEsvRU5DX0RUL0VOQ19TVyIsIkJUTl9ORVhUIl0sImNwIjpbIlJHQl9MRURfUElOIiwiU0RfQ1MiXSwiY3MiOlsiQSIsIkIiXSwiY28iOlsiVEZUX1JTVCIsIkJSSUdIVE5FU1NfUElOIiwiRFNQX0RJTU1JTkdfRU5BQkxFRCIsIkxFRF9JTlZFUlQiXSwiY2QiOlsiVElNRVpPTkUiLCJDTE9DS19UV0VMVkUiLCJPTkVfQ0xJQ0tfU1dJVENIIiwiUExBWUxJU1RfREVGQVVMVF9VUkwiLCJTQ1JFRU5fRkxJUCIsIlNTX1BMQVlJTkciLCJTRF9TSFVGRkxFIiwiU0hPV19CVUZGRVJCQVIiLCJTSE9XX1ZVX01FVEVSIiwiU01BUlRfU1RBUlQiLCJTTlRQXzEiLCJTTlRQXzIiLCJWT0xVTUVfUEFHRSIsIldFQVRIRVJfTEFUIiwiV0VBVEhFUl9MT04iLCJXSUZJX1NDQU5fQkVTVF9SU1NJIl0sImZuIjoic3Q3NzM1X3BjbV8xYnV0dG9uIiwiYnkiOiJUcmlwNSIsInAiOnsiU1BJQV9TQ0siOiIxMiIsIlNQSUFfTUlTTyI6IjI1NSIsIlNQSUFfTU9TSSI6IjExIiwiU1BJQl9TQ0siOiIyMSIsIlNQSUJfTUlTTyI6IjEzIiwiU1BJQl9NT1NJIjoiMTQiLCJURlRfREMiOiIxMCIsIlRGVF9DUyI6IjkiLCJURlRfUlNUIjoiLTEiLCJCUklHSFRORVNTX1BJTiI6IjI1NSIsIkkyU19ET1VUIjoiMTUiLCJJMlNfQkNMSyI6IjciLCJJMlNfTFJDIjoiNiIsIkVOQ19DTEsiOiI0MCIsIkVOQ19EVCI6IjM5IiwiRU5DX1NXIjoiMzgiLCJCVE5fTkVYVCI6IjQyIiwiUkdCX0xFRF9QSU4iOiI0OCIsIlNEX0NTIjoiNDcifSwidiI6eyJFTkNfU1RFUFMiOiIyIiwiU0RfU1BJIjoiQiIsIlRJTUVaT05FIjoiQ2FuYWRhL0F0bGFudGljIiwiRFNQX0RJTU1JTkdfRU5BQkxFRCI6ImZhbHNlIiwiQ0xPQ0tfVFdFTFZFIjoidHJ1ZSIsIk9ORV9DTElDS19TV0lUQ0giOiJ0cnVlIiwiU0NSRUVOX0ZMSVAiOiJ0cnVlIiwiU1NfUExBWUlORyI6InRydWUiLCJTRF9TSFVGRkxFIjoidHJ1ZSIsIlNIT1dfQlVGRkVSQkFSIjoidHJ1ZSIsIlNIT1dfVlVfTUVURVIiOiJ0cnVlIiwiU01BUlRfU1RBUlQiOiJ0cnVlIiwiVk9MVU1FX1BBR0UiOiJ0cnVlIiwiV0lGSV9TQ0FOX0JFU1RfUlNTSSI6InRydWUiLCJQTEFZTElTVF9ERUZBVUxUX1VSTCI6Imh0dHBzOi8vZ2l0aHViLmNvbS90cmlwNS93ZWJzdGF0aW9ucy9yZWxlYXNlcy9sYXRlc3QvZG93bmxvYWQvdHJpcDUtcmFkaW8tcGxheWxpc3QuY3N2IiwiU05UUF8xIjoiY2EucG9vbC5udHAub3JnIiwiU05UUF8yIjoicG9vbC5udHAub3JnIiwiV0VBVEhFUl9MQVQiOiI0NC42NDczOCIsIldFQVRIRVJfTE9OIjoiLTYzLjU4MDIifX0%3D"
#endif
#if defined(ILI9488_PCM_1BUTTON)
  #define FIRMWARE "Trip5_ili9488_pcm_1button.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "Big Color Screen with 1-Button" // "https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9JTEk5NDg4IiwiZG4iOiJJTEk5NDg4IChTUEkgNDgweDMyMCBURlQpIiwiYW4iOiJJMlMgKFBDTSBJMlMgRGVjb2RlcikiLCJjaSI6WyJFTkNfQ0xLL0VOQ19EVC9FTkNfU1ciLCJCVE5fTkVYVCJdLCJjcCI6WyJTRF9DUyJdLCJjcyI6WyJBIiwiQiJdLCJjbyI6WyJURlRfUlNUIiwiQlJJR0hUTkVTU19QSU4iLCJEU1BfRElNTUlOR19FTkFCTEVEIiwiRFNQX0lOVkVSVF9RVUlSSyIsIkxFRF9JTlZFUlQiXSwiY2QiOlsiVElNRVpPTkUiLCJDTE9DS19UV0VMVkUiLCJPTkVfQ0xJQ0tfU1dJVENIIiwiUExBWUxJU1RfREVGQVVMVF9VUkwiLCJTQ1JFRU5fRkxJUCIsIlNTX1BMQVlJTkciLCJTRF9TSFVGRkxFIiwiU0hPV19CVUZGRVJCQVIiLCJTSE9XX1ZVX01FVEVSIiwiU01BUlRfU1RBUlQiLCJTTlRQXzEiLCJTTlRQXzIiLCJWT0xVTUVfUEFHRSIsIldFQVRIRVJfTEFUIiwiV0VBVEhFUl9MT04iLCJXSUZJX1NDQU5fQkVTVF9SU1NJIl0sImZuIjoiaWxpOTQ4OF9wY21fMWJ1dHRvbl9mdWxsIiwiYnkiOiJUcmlwNSIsInAiOnsiU1BJQV9TQ0siOiIxMiIsIlNQSUFfTUlTTyI6IjI1NSIsIlNQSUFfTU9TSSI6IjExIiwiU1BJQl9TQ0siOiIyMSIsIlNQSUJfTUlTTyI6IjIiLCJTUElCX01PU0kiOiIxIiwiVEZUX0RDIjoiMTAiLCJURlRfQ1MiOiI5IiwiVEZUX1JTVCI6Ii0xIiwiQlJJR0hUTkVTU19QSU4iOiI0IiwiSTJTX0RPVVQiOiIxNSIsIkkyU19CQ0xLIjoiNyIsIkkyU19MUkMiOiI2IiwiRU5DX0NMSyI6IjQwIiwiRU5DX0RUIjoiMzkiLCJFTkNfU1ciOiIzOCIsIkJUTl9ORVhUIjoiNDIiLCJTRF9DUyI6IjQ3In0sInYiOnsiRU5DX1NURVBTIjoiMiIsIlNEX1NQSSI6IkIiLCJUSU1FWk9ORSI6IkNhbmFkYS9BdGxhbnRpYyIsIkRTUF9ESU1NSU5HX0VOQUJMRUQiOiJ0cnVlIiwiRFNQX0lOVkVSVF9RVUlSSyI6InRydWUiLCJDTE9DS19UV0VMVkUiOiJ0cnVlIiwiT05FX0NMSUNLX1NXSVRDSCI6InRydWUiLCJTQ1JFRU5fRkxJUCI6InRydWUiLCJTU19QTEFZSU5HIjoidHJ1ZSIsIlNEX1NIVUZGTEUiOiJ0cnVlIiwiU0hPV19CVUZGRVJCQVIiOiJ0cnVlIiwiU0hPV19WVV9NRVRFUiI6InRydWUiLCJTTUFSVF9TVEFSVCI6InRydWUiLCJWT0xVTUVfUEFHRSI6InRydWUiLCJXSUZJX1NDQU5fQkVTVF9SU1NJIjoidHJ1ZSIsIlBMQVlMSVNUX0RFRkFVTFRfVVJMIjoiaHR0cHM6Ly9naXRodWIuY29tL3RyaXA1L3dlYnN0YXRpb25zL3JlbGVhc2VzL2xhdGVzdC9kb3dubG9hZC90cmlwNS1yYWRpby1wbGF5bGlzdC5jc3YiLCJTTlRQXzEiOiJjYS5wb29sLm50cC5vcmciLCJTTlRQXzIiOiJwb29sLm50cC5vcmciLCJXRUFUSEVSX0xBVCI6IjQ0LjY0NzM4IiwiV0VBVEhFUl9MT04iOiItNjMuNTgwMiJ9fQ%3D%3D"
#endif
#if defined(ILI9488_PCM_1BUTTON_FULL)
  #define FIRMWARE "Trip5_ili9488_pcm_1button_full.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "Big Color Screen with 1-Button (Full)" // "https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9JTEk5NDg4IiwiZG4iOiJJTEk5NDg4IChTUEkgNDgweDMyMCBURlQpIiwiYW4iOiJJMlMgKFBDTSBJMlMgRGVjb2RlcikiLCJjaSI6WyJFTkNfQ0xLL0VOQ19EVC9FTkNfU1ciLCJCVE5fTkVYVCJdLCJjcCI6WyJJUl9QSU4iLCJSVENfU0RBL1JUQ19TQ0wiLCJTRF9DUyJdLCJjcyI6WyJBIiwiQiJdLCJjbyI6WyJURlRfUlNUIiwiQlJJR0hUTkVTU19QSU4iLCJEU1BfRElNTUlOR19FTkFCTEVEIiwiRFNQX0lOVkVSVF9RVUlSSyIsIkxFRF9JTlZFUlQiXSwiY2QiOlsiVElNRVpPTkUiLCJDTE9DS19UV0VMVkUiLCJPTkVfQ0xJQ0tfU1dJVENIIiwiUExBWUxJU1RfREVGQVVMVF9VUkwiLCJTQ1JFRU5fRkxJUCIsIlNTX1BMQVlJTkciLCJTRF9TSFVGRkxFIiwiU0hPV19CVUZGRVJCQVIiLCJTSE9XX1ZVX01FVEVSIiwiU01BUlRfU1RBUlQiLCJTTlRQXzEiLCJTTlRQXzIiLCJWT0xVTUVfUEFHRSIsIldFQVRIRVJfTEFUIiwiV0VBVEhFUl9MT04iLCJXSUZJX1NDQU5fQkVTVF9SU1NJIl0sImZuIjoiaWxpOTQ4OF9wY21fMWJ1dHRvbl9mdWxsIiwiYnkiOiJUcmlwNSIsInAiOnsiU1BJQV9TQ0siOiIxMiIsIlNQSUFfTUlTTyI6IjI1NSIsIlNQSUFfTU9TSSI6IjExIiwiU1BJQl9TQ0siOiIyMSIsIlNQSUJfTUlTTyI6IjIiLCJTUElCX01PU0kiOiIxIiwiVEZUX0RDIjoiMTAiLCJURlRfQ1MiOiI5IiwiVEZUX1JTVCI6Ii0xIiwiQlJJR0hUTkVTU19QSU4iOiI0IiwiSTJTX0RPVVQiOiIxNSIsIkkyU19CQ0xLIjoiNyIsIkkyU19MUkMiOiI2IiwiRU5DX0NMSyI6IjQwIiwiRU5DX0RUIjoiMzkiLCJFTkNfU1ciOiIzOCIsIkJUTl9ORVhUIjoiMTMiLCJJUl9QSU4iOiIxNCIsIlJUQ19TREEiOiIxNyIsIlJUQ19TQ0wiOiIxOCIsIlNEX0NTIjoiNDcifSwidiI6eyJFTkNfU1RFUFMiOiIyIiwiUlRDX01PRFVMRSI6IkRTMTMwNyIsIlNEX1NQSSI6IkIiLCJUSU1FWk9ORSI6IkNhbmFkYS9BdGxhbnRpYyIsIkRTUF9ESU1NSU5HX0VOQUJMRUQiOiJ0cnVlIiwiRFNQX0lOVkVSVF9RVUlSSyI6InRydWUiLCJDTE9DS19UV0VMVkUiOiJ0cnVlIiwiT05FX0NMSUNLX1NXSVRDSCI6InRydWUiLCJTQ1JFRU5fRkxJUCI6InRydWUiLCJTU19QTEFZSU5HIjoidHJ1ZSIsIlNEX1NIVUZGTEUiOiJ0cnVlIiwiU0hPV19CVUZGRVJCQVIiOiJ0cnVlIiwiU0hPV19WVV9NRVRFUiI6InRydWUiLCJTTUFSVF9TVEFSVCI6InRydWUiLCJWT0xVTUVfUEFHRSI6InRydWUiLCJXSUZJX1NDQU5fQkVTVF9SU1NJIjoidHJ1ZSIsIlBMQVlMSVNUX0RFRkFVTFRfVVJMIjoiaHR0cHM6Ly9naXRodWIuY29tL3RyaXA1L3dlYnN0YXRpb25zL3JlbGVhc2VzL2xhdGVzdC9kb3dubG9hZC90cmlwNS1yYWRpby1wbGF5bGlzdC5jc3YiLCJTTlRQXzEiOiJjYS5wb29sLm50cC5vcmciLCJTTlRQXzIiOiJwb29sLm50cC5vcmciLCJXRUFUSEVSX0xBVCI6IjQ0LjY0NzM4IiwiV0VBVEhFUl9MT04iOiItNjMuNTgwMiJ9fQ%3D%3D"
#endif
#if defined(ES3C28P)
  #define FIRMWARE "Trip5_es3c28p.bin" // "esp32_s3_n16r8", "ESP32-S3", "Trip5"
  #define FIRMWARE_NAME "ES3C28P" // "https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMyBFUzNDMjhQIChFU1AzMi1TMy1OMTZSOCkiLCJkZCI6IkRTUF9NT0RFTCBEU1BfSUxJOTM0MSIsImRuIjoiSUxJOTM0MSAoU1BJIDMyMHgyNDAgVEZUKSIsImFkIjoiVVNFX0VTODMxMSIsImFuIjoiRVM4MzExIChQQ00gSTJTIE1vbm8gRGVjb2RlcikiLCJjaSI6WyJUU19NT0RFTCBUU19NT0RFTF9GVDYzMzYiLCJCVE5fTkVYVCJdLCJjcCI6WyJSR0JfTEVEX1BJTiIsIlNETU1DX0NMSy9TRE1NQ19DTUQvU0RNTUNfRDAiXSwiY3MiOlsiQSJdLCJjbyI6WyJURlRfUlNUIiwiQlJJR0hUTkVTU19QSU4iLCJEU1BfRElNTUlOR19FTkFCTEVEIiwiRFNQX0lOVkVSVF9RVUlSSyIsIk1VVEVfUElOIiwiRVM4MzExX0kyQ19TREEiLCJFUzgzMTFfSTJDX1NDTCIsIkxFRF9JTlZFUlQiLCJTRE1NQ19EMSIsIlNETU1DX0QyIiwiU0RNTUNfRDMiXSwiY2QiOlsiVElNRVpPTkUiLCJDTE9DS19UV0VMVkUiLCJPTkVfQ0xJQ0tfU1dJVENIIiwiUExBWUxJU1RfREVGQVVMVF9VUkwiLCJTU19QTEFZSU5HIiwiU0RfU0hVRkZMRSIsIlNIT1dfQlVGRkVSQkFSIiwiU0hPV19WVV9NRVRFUiIsIlNNQVJUX1NUQVJUIiwiU05UUF8xIiwiU05UUF8yIiwiVk9MVU1FX1BBR0UiLCJXRUFUSEVSX0xBVCIsIldFQVRIRVJfTE9OIiwiV0lGSV9TQ0FOX0JFU1RfUlNTSSJdLCJmbiI6ImVzM2MyOHAiLCJieSI6IlRyaXA1IiwicCI6eyJTUElBX1NDSyI6IjEyIiwiU1BJQV9NSVNPIjoiMjU1IiwiU1BJQV9NT1NJIjoiMTEiLCJURlRfREMiOiI0NiIsIlRGVF9DUyI6IjEwIiwiVEZUX1JTVCI6Ii0xIiwiQlJJR0hUTkVTU19QSU4iOiI0NSIsIkkyU19NQ0xLIjoiNCIsIkkyU19CQ0xLIjoiNSIsIkkyU19MUkMiOiI3IiwiSTJTX0RPVVQiOiI4IiwiSTJTX0RJTiI6IjYiLCJNVVRFX1BJTiI6IjEiLCJFUzgzMTFfSTJDX1NEQSI6IjE2IiwiRVM4MzExX0kyQ19TQ0wiOiIxNSIsIlRTX1NEQSI6IjE2IiwiVFNfU0NMIjoiMTUiLCJUU19JTlQiOiIxNyIsIlRTX1JTVCI6IjE4IiwiQlROX05FWFQiOiIwIiwiUkdCX0xFRF9QSU4iOiI0MiIsIlNETU1DX0NMSyI6IjM4IiwiU0RNTUNfQ01EIjoiNDAiLCJTRE1NQ19EMCI6IjM5IiwiU0RNTUNfRDEiOiI0MSIsIlNETU1DX0QyIjoiNDgiLCJTRE1NQ19EMyI6IjQ3In0sInYiOnsiTVVURV9WQUwiOiJISUdIIiwiVElNRVpPTkUiOiJDYW5hZGEvQXRsYW50aWMiLCJEU1BfRElNTUlOR19FTkFCTEVEIjoidHJ1ZSIsIkRTUF9JTlZFUlRfUVVJUksiOiJ0cnVlIiwiUExBWUVSX0ZPUkNFX01PTk8iOiJ0cnVlIiwiQ0xPQ0tfVFdFTFZFIjoidHJ1ZSIsIk9ORV9DTElDS19TV0lUQ0giOiJ0cnVlIiwiU1NfUExBWUlORyI6InRydWUiLCJTRF9TSFVGRkxFIjoidHJ1ZSIsIlNIT1dfQlVGRkVSQkFSIjoidHJ1ZSIsIlNIT1dfVlVfTUVURVIiOiJ0cnVlIiwiU01BUlRfU1RBUlQiOiJ0cnVlIiwiVk9MVU1FX1BBR0UiOiJ0cnVlIiwiV0lGSV9TQ0FOX0JFU1RfUlNTSSI6InRydWUiLCJFUzgzMTFfTUFYX0kyUyI6IjE4MCIsIlBMQVlMSVNUX0RFRkFVTFRfVVJMIjoiaHR0cHM6Ly9naXRodWIuY29tL3RyaXA1L3dlYnN0YXRpb25zL3JlbGVhc2VzL2xhdGVzdC9kb3dubG9hZC90cmlwNS1yYWRpby1wbGF5bGlzdC5jc3YiLCJTTlRQXzEiOiJjYS5wb29sLm50cC5vcmciLCJTTlRQXzIiOiJwb29sLm50cC5vcmciLCJXRUFUSEVSX0xBVCI6IjQ0LjY0NzM4IiwiV0VBVEhFUl9MT04iOiItNjMuNTgwMjkifX0%3D"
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

#undef ENABLE_UPDATER
#undef FIRMWARE
#undef FIRMWARE_NAME

#endif // myoptions_h
