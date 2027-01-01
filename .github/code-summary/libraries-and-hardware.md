> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## Hardware-Specific Notes (high-risk paths)

This section calls out hardware implementations that diverge from the common code path and are more likely to regress.

### Audio backend variants (`src/core/player.cpp` + `src/libraries/*`)
- **The I2S audio task's stack lives in the library header, not in `options.h`**: `AUDIO_STACK_SIZE` in
  `I2S_Audio/Audio.h` is a plain `static const size_t` (3500 words since it was raised from 3300 for a station that
  overflowed it - `MPEG-2.5, Layer I` on `echoesofbluemars.org`, panic shape `Stack canary watchpoint triggered
  (PeriodicTask)` on core 0). It is not read from `options.h` and cannot be tuned from `myoptions.h`; the header has
  to be edited. The full write-up is in `src/libraries/i2s-frankenstein-surgery-notes.md`, Addendum 2 - including
  why it was *not* the task watchdog and *not* the AsyncTCP priority or core. The VS1053 library keeps its own
  `AUDIO_STACK_SIZE` (`audioVS1053Ex.h`); it was raised to the same 3500 for parity, which is alignment rather than
  a fix, since that backend hands the bitstream to a hardware decoder and never reaches the software decoder's
  depth (`vs1053-frankenstein-surgery-notes.md`, "Stack Size").
- **The I2S DMA ring depth is `I2S_DMA_DESC_NUM` (`options.h`) and it is per target**: one descriptor is 1 KB of
  internal RAM (256 frames x 2 channels x 2 bytes), so the old fixed 64 cost 64 KB. On S3 that is the headroom for a
  network burst that deschedules the audio task; on a classic ESP32 (WROVER) the same allocation failed with
  `i2s_alloc_dma_desc: allocate DMA buffer failed` and the assert behind it became a boot loop, because its whole
  internal heap is ~159 KB before WiFi and the BT controller's regions (reclaimed at boot, next section). Classic
  ESP32 gets 24 (24 KB, 256 ms at 24 kHz; 16 stuttered on AAC 96k), every other target keeps 64, and `myoptions.h`
  can override either. Range 8..64.
- Two major audio stacks, selected by macros/hardware: the I2S audio library path and the VS1053 external decoder
  path. `options.h` enforces that both are not enabled together.
- Risk notes: behaviour differences between backends (metadata timing, codec handling, volume behaviour) can create
  env-specific bugs; some callback/metadata handling is shared while low-level decoder behaviour is not.

### Classic ESP32: Bluetooth is not available (its memory is released at boot)
- `main.cpp` `setup()` calls `esp_bt_controller_mem_release(ESP_BT_MODE_BTDM)` under
  `CONFIG_IDF_TARGET_ESP32 && CONFIG_BT_ENABLED`, before anything else allocates. The prebuilt libs ship with the
  controller enabled and holding internal RAM (the target's `sdkconfig.h` has `CONFIG_BT_ENABLED 1` with Bluedroid)
  and nothing in `src/` uses Bluetooth - Improv is the WiFi variant (`jnthas/Improv WiFi Library`). The classic-ESP32
  internal heap is ~159 KB, so that memory is what makes the 24-descriptor DMA ring and the 8 KB netserver task fit.
- **Once that has run, Bluetooth cannot be initialised for the rest of the session**: the controller's memory has
  been handed back to the general heap, so `esp_bt_controller_init()` has nothing to allocate from. On a classic ESP32
  build, "ehRadio supports Bluetooth" and "this call is present" are therefore mutually exclusive - a Bluetooth
  feature would have to remove or guard the call and recover that RAM another way, not work around it. Read this as
  a decision, not an optimisation.
- It is compiled only for `CONFIG_IDF_TARGET_ESP32`, so the S3 never runs it and a future BLE feature there is
  unaffected; `ESP_BT_MODE_BTDM` (classic BT + BLE dual mode) is a classic-ESP32 mode in any case.
- The return code and the heap either side are BOOTLOGged, so a release that did not happen is visible as
  `BT memory release: not freed (already released or in use)`.

### Display driver families (`src/displays/display*.cpp/.h`)
- Most drivers implement similar APIs but capability differences exist: sleep/wake/invert support varies; colour
  depth and text rendering differ; touch coupling only exists for certain panel combinations.
- Risk notes: UI assumptions tested on one controller may fail on another due to geometry, fonts or refresh
  behaviour, and conf-layout headers can hide clipping/overlap issues until specific display targets are built.

### Touch controllers (`src/core/touchscreen.cpp`)
- Multiple controller backends (XPT2046, GT911, FT6336) with shared gesture mapping.
- Risk notes: orientation/flip and calibration behaviour can diverge by controller; long-press/swipe thresholds can
  feel different across hardware even with the same app logic.

## Custom Libraries (`src/libraries`)

These are **not** third-party packages installable via PlatformIO's registry. They are custom or heavily-modified
libraries embedded directly in the repository, mostly inherited from yoRadio and extended for ehRadio. Consult
`src/libraries/libraries-note.md` for the origin, upstream source and modification status of each library.

### Display driver libraries
- `Adafruit_GC9106Ex/` - GC9106 TFT driver (not a real Adafruit library; adapted from prenticedavid)
- `Adafruit_ST7796S/` - ST7796S TFT driver (same origin)
- `ILI9225Fix/` - ILI9225 TFT driver (heavily modified)
- `ILI9488/` - ILI9486/ILI9488 SPI driver (modified from ZinggJM)
- `SSD1322/` - SSD1322 OLED driver (slightly modified from JamesHagerman)
- `FT6336_Touchscreen/` - FT6336 capacitive touch driver (written for ehRadio by kasperaitis)

### Audio decoder libraries
- `I2S_Audio/` - software I2S audio decoder (adapted from schreibfaul1/ESP32-audioI2S via Maleksm's yoRadio mod).
  The audio input and FLAC reserved buffer sizes are set inside the library; PSRAM is required (enforced in
  `options.h`).
- `VS1053_Audio/` - VS1053 hardware decoder driver (adapted from schreibfaul1/ESP32-vs1053_ext via Maleksm's yoRadio
  mod). PSRAM is required. `stopSong()`'s SM_CANCEL sequence is guarded by `if(m_f_running)` - prevents a
  permanently stuck CANCEL bit when stop is called during init with no song playing. `VS_PATCH_ENABLE` is forced
  `false` on this hardware - FLAC patches produce audio silence on this VS1053 variant. **The chip performs no
  Parametric Stereo, so HE-AAC v2 (`mp4a.40.29`) plays as mono** - see below before touching its variant table.
- `ES8311_Audio/` - ES8311 codec driver (written for ehRadio by kasperaitis)

### I2S AAC decode: the facts that decide whether a stream keeps up (2026-11-03)
- **Decode cost is per profile, and that is the whole story.** AAC-LC uses roughly two thirds of the audio task's
  wall time and keeps up easily; HE-AAC v2 (SBR + PS) used ~98% and could not, heard as slow playback and stutter.
  Any "I2S audio is slow" report starts by checking which profile the stream chose.
- **`FIXED_POINT` is OFF in `aac_decoder/libfaad/neaacdec.h`.** FAAD's float paths run the FFT and QMF on the S3's
  hardware FPU, and that is what makes HE-AAC v2 keep up. Turning it back on restores the deficit.
- **`neaacdec.cpp` must keep `#pragma GCC optimize("Os")` while `FIXED_POINT` is off.** This toolchain's Xtensa GCC
  8.4 hits an internal compiler error (float constant load, postreload) in FAAD's float path at both `-O2` and
  `-O1`; `-Os` is the only level that compiles. The pragma is per-file, so the rest of the project's flags are
  unaffected. Revert the pragma only together with `FIXED_POINT`.
- **`FIXED_POINT` off also re-enables `MAIN_DEC`**, because the fixed-point block is what undefines it.
- **The decoder owns its own core.** `playAudioData()`/`playChunk()` run on `AUDIO_CORE` 0; the Main task only
  refills the input ring. A Main stall therefore costs nothing unless the ring drains - so Main-loop stalls are not
  evidence about audio health.
- **`AUDIO_TASK_PRIORITY` is 6** (library default was 2), which puts the decoder above AsyncTCP (4) but below lwIP
  (18) on core 0. At 2, every playlist GET and socket log line preempted it.
- **The three IIR filter chains are skipped when their coefficients are identity.** With a flat equaliser they
  otherwise run 5 float multiplies, 4 adds, 8 loads and 8 stores per channel per sample pair to compute `y = 1 * x`.
- **Playlist polling has a floor of one poll per segment**, because one segment per poll is what sustains playback.
  The wait is `M3U8_NO_SEGMENT_WAIT_MS` (500 ms) scaled 1-4x by consecutive empty answers. A fill-based gate on the
  poll cannot work.
- **The `no_host_timer` pause at the top of the m3u8 branch of `Audio::loop()` is load-bearing.** Scoping it to the
  poll made `frames/s` collapse and starved the DMA - measured, not assumed. Its comparison is not wrap-safe; leave
  it.
- **Segment identity is `EXT-X-MEDIA-SEQUENCE` plus the entry index** (`m_m3u8BaseSeq`, `m_m3u8EntryIdx`,
  `m_lastM3u8Seq`, `m_m3u8SeqValid`), never a URL substring. `m_lastM3U8host` is the variant's media playlist;
  `m_lastHost` is the master. A retry must use the former and must never call `connecttohost()`, which is a full
  session reset (frees buffers, clears the ring, rebuilds the decoder).
- **Instruments to keep while in doubt**: the `i2s:` line every 10 s (`frames/s`, `decode`/`write` ms, `short`,
  worst audio-task `gap`, `sil` runs, ring), `lost N seq` on the occupancy line, and a `join:` line per segment
  boundary. `frames/s` is only meaningful against the clock printed on the same line. `sil` counts runs of 480
  consecutive all-zero frames, i.e. 20 ms at 24 kHz.
- **Global `-O2` buys nothing here**: decode time was unchanged and flash grew ~180 KB.

### VS1053: HE-AAC v2 is mono, because the chip has no Parametric Stereo (2026-11-04)
- **The failure is a lost channel, not a preference.** HE-AAC v2's AAC core is mono by construction; the stereo
  image is synthesised by Parametric Stereo. The I2S path runs PS (`PS_DEC`) and plays those streams in stereo. The
  VS1053 decodes in hardware, does not do PS, and therefore outputs the mono core. Confirmed on hardware by forcing
  the HE-AAC v1 variant: stereo returned immediately.
- **`mp4a.40.29` is ranked last in `VS1053_Audio/`'s codec table** and LC and v1 sit above it. Never re-order that
  table for bandwidth or quality reasons without testing the chip; on this backend the order decides whether a
  stream has two channels at all.
- **Both forks' tables were unable to decide the profile until 2026-11-04.** The match was `indexOf()`, and
  `mp4a.40.2` is a literal prefix of `mp4a.40.29`, so every v2 line scored as AAC LC and ties went to whichever
  variant the manifest listed first. Both now reject a match followed by a digit.
- **The two tables differ in one position on purpose**: xHE is last on I2S (least likely supported), v2 is last on
  VS1053 (loses a channel).
- A `variant:` line naming the chosen `EXT-X-STREAM-INF` is printed once per master-playlist redirect; it is the
  only record of which profile reached the decoder.

### Logging integration, and include conventions in library files
- Selected library-level diagnostic prints use the centralized logging macros: `VS1053_Audio/audioVS1053Ex.cpp`
  (VU meter status/error), `ES8311_Audio/es8311.cpp` (register dump helper), `FT6336_Touchscreen/FT6336.cpp`
  (startup probe log), `ILI9225Fix/TFT_22_ILI9225Fix.cpp` (`DEBUG` macro print path).
- Library `.cpp` files that reference project defines begin with `#include "../../core/options.h"` as the **first
  line** (before any `#if` guard), then gate all remaining includes and code behind the relevant `#if` condition
  (e.g., `#if DSP_MODEL==DSP_ILI9488`, `#if defined(USE_AUDIO_I2S) || defined(USE_AUDIO_ESP32_DAC)`, `#if
  defined(USE_AUDIO_VS1053)`). This pattern is acceptable and intentional.
- Library `.h` files do not include `options.h`; they are self-contained and guarded with `#ifndef`/`#pragma once`.
