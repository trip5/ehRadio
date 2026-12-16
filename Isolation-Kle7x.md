# Kle7rx's "No Compromise" Audio/Power Isolation

Hardware documentation and schematics for building an **ehRadio** internet radio receiver based on the **ESP32-S3-DevKitC-1 (N16R8)** featuring strict power domain separation, full galvanic isolation, and comprehensive EMI suppression across the analog audio path.

## Hardware

The project covers two hardware configurations (all pin numbers are labeled directly on the block diagrams and included in the linked `ehRadio` generator configurations):

1. **[I2S / PCM5102](https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9TVDc3OTYiLCJkbiI6IlNUNzc5NiAoU1BJIDQ4MHgzMjAgVEZUKSIsImFuIjoiSTJTIChQQ00gSTJTIERlY29kZXIpIiwiY2kiOlsiRU5DX0NMSy9FTkNfRFQvRU5DX1NXIiwiRU5DMl9DTEsvRU5DMl9EVC9FTkMyX1NXIiwiQlROX0dPVE8xIiwiQlROX0dPVE8yIiwiQlROX0dPVE8zIiwiQlROX0dPVE80IiwiQlROX0dPVE81Il0sImNwIjpbIklSX1BJTiIsIlJUQ19TREEvUlRDX1NDTCIsIlNETU1DX0NMSy9TRE1NQ19DTUQvU0RNTUNfRDAiXSwiY3MiOlsiQSJdLCJjbyI6WyJURlRfUlNUIiwiQlJJR0hUTkVTU19QSU4iLCJFTkNfU1RFUFMiLCJFTkMyX1NURVBTIl0sImNkIjpbIkRTUF9MT0NBTEUiLCJUSU1FWk9ORSIsIk5VTUJFUkVEX1BMQVlMSVNUIiwiU0hPV19CVUZGRVJCQVIiLCJTSE9XX1ZVX01FVEVSIiwiV0VBVEhFUl9MQVQiLCJXRUFUSEVSX0xPTiIsIldJRklfU0NBTl9CRVNUX1JTU0kiXSwicCI6eyJTUElBX1NDSyI6IjEyIiwiU1BJQV9NSVNPIjoiMjU1IiwiU1BJQV9NT1NJIjoiMTEiLCJURlRfREMiOiIxMCIsIlRGVF9DUyI6IjE0IiwiVEZUX1JTVCI6Ii0xIiwiQlJJR0hUTkVTU19QSU4iOiI5IiwiSTJTX0RPVVQiOiIyIiwiSTJTX0JDTEsiOiIxIiwiSTJTX0xSQyI6IjQyIiwiRU5DX0NMSyI6IjQiLCJFTkNfRFQiOiI1IiwiRU5DX1NXIjoiNiIsIkVOQzJfQ0xLIjoiMTUiLCJFTkMyX0RUIjoiMTYiLCJFTkMyX1NXIjoiMTciLCJCVE5fR09UTzEiOiIxMyIsIkJUTl9HT1RPMiI6IjgiLCJCVE5fR09UTzMiOiIxOCIsIkJUTl9HT1RPNCI6IjIxIiwiQlROX0dPVE81IjoiNyIsIklSX1BJTiI6IjM4IiwiUlRDX1NEQSI6IjQ3IiwiUlRDX1NDTCI6IjQ1IiwiU0RNTUNfQ0xLIjoiNDEiLCJTRE1NQ19DTUQiOiI0MCIsIlNETU1DX0QwIjoiMzkifSwidiI6eyJFTkNfU1RFUFMiOiI0IiwiRU5DMl9TVEVQUyI6IjQiLCJSVENfTU9EVUxFIjoiRFMzMjMxIiwiRFNQX0xPQ0FMRSI6ImVuX1VTIiwiVElNRVpPTkUiOiJFdXJvcGUvTG9uZG9uIiwiTlVNQkVSRURfUExBWUxJU1QiOiJ0cnVlIiwiU0hPV19CVUZGRVJCQVIiOiJ0cnVlIiwiU0hPV19WVV9NRVRFUiI6InRydWUiLCJXSUZJX1NDQU5fQkVTVF9SU1NJIjoiZmFsc2UiLCJXRUFUSEVSX0xBVCI6IiIsIldFQVRIRVJfTE9OIjoiIn19) (`I2S / PCM5102`):** External 32-bit I2S DAC **GY-PCM5102** paired with an **ST7796** (480×320 SPI, PWM backlight control) display.

2. **[SPI B / VS1053](https://trip5.github.io/ehRadio/myoptions/generator.html#eyJzdiI6MiwiYm4iOiJFU1AzMi1TMy1EZXZLaXRDLTEgTjE2UjggKDE2TUIgRmxhc2ggOE1CIFBTUkFNKSIsImRkIjoiRFNQX01PREVMIERTUF9JTEk5NDg4IiwiZG4iOiJJTEk5NDg4IChTUEkgNDgweDMyMCBURlQpIiwiYW4iOiJWUzEwNTMgKFNQSSBBdWRpbyBEZWNvZGVyKSIsImNpIjpbIkVOQ19DTEsvRU5DX0RUL0VOQ19TVyIsIkVOQzJfQ0xLL0VOQzJfRFQvRU5DMl9TVyIsIkJUTl9HT1RPMSIsIkJUTl9HT1RPMiIsIkJUTl9HT1RPMyIsIkJUTl9HT1RPNCIsIkJUTl9HT1RPNSJdLCJjcCI6WyJJUl9QSU4iLCJSVENfU0RBL1JUQ19TQ0wiLCJTRE1NQ19DTEsvU0RNTUNfQ01EL1NETU1DX0QwIl0sImNzIjpbIkEiLCJCIl0sImNvIjpbIlRGVF9SU1QiLCJCUklHSFRORVNTX1BJTiIsIkRTUF9JTlZFUlRfUVVJUksiLCJWUzEwNTNfUlNUIiwiVlNfUEFUQ0hfRU5BQkxFIiwiVlMxMDUzX1ZPTF9DVVJWRSIsIkVOQ19TVEVQUyIsIkVOQzJfU1RFUFMiXSwiY2QiOlsiRFNQX0xPQ0FMRSIsIlRJTUVaT05FIiwiTlVNQkVSRURfUExBWUxJU1QiLCJPTkVfQ0xJQ0tfU1dJVENIIiwiU0hPV19CVUZGRVJCQVIiLCJTSE9XX1ZVX01FVEVSIiwiV0VBVEhFUl9MQVQiLCJXRUFUSEVSX0xPTiIsIldJRklfU0NBTl9CRVNUX1JTU0kiXSwicCI6eyJTUElBX1NDSyI6IjEyIiwiU1BJQV9NSVNPIjoiMjU1IiwiU1BJQV9NT1NJIjoiMTEiLCJTUElCX1NDSyI6IjQyIiwiU1BJQl9NSVNPIjoiMzgiLCJTUElCX01PU0kiOiI0NyIsIlRGVF9EQyI6IjEwIiwiVEZUX0NTIjoiMTQiLCJURlRfUlNUIjoiLTEiLCJCUklHSFRORVNTX1BJTiI6IjkiLCJWUzEwNTNfQ1MiOiIxIiwiVlMxMDUzX0RDUyI6IjIiLCJWUzEwNTNfRFJFUSI6IjQ2IiwiVlMxMDUzX1JTVCI6Ii0xIiwiRU5DX0NMSyI6IjQiLCJFTkNfRFQiOiI1IiwiRU5DX1NXIjoiNiIsIkVOQzJfQ0xLIjoiMTUiLCJFTkMyX0RUIjoiMTYiLCJFTkMyX1NXIjoiMTciLCJCVE5fR09UTzEiOiIxMyIsIkJUTl9HT1RPMiI6IjgiLCJCVE5fR09UTzMiOiIxOCIsIkJUTl9HT1RPNCI6IjIxIiwiQlROX0dPVE81IjoiNyIsIklSX1BJTiI6IjMiLCJSVENfU0RBIjoiNDUiLCJSVENfU0NMIjoiMCIsIlNETU1DX0NMSyI6IjQxIiwiU0RNTUNfQ01EIjoiNDAiLCJTRE1NQ19EMCI6IjM5In0sInYiOnsiVlMxMDUzX1NQSSI6IkIiLCJFTkNfU1RFUFMiOiI0IiwiRU5DMl9TVEVQUyI6IjQiLCJSVENfTU9EVUxFIjoiRFMzMjMxIiwiRFNQX0xPQ0FMRSI6ImVuX1VTIiwiVElNRVpPTkUiOiJFdXJvcGUvTG9uZG9uIiwiRFNQX0lOVkVSVF9RVUlSSyI6InRydWUiLCJWU19QQVRDSF9FTkFCTEUiOiJ0cnVlIiwiVlMxMDUzX1ZPTF9DVVJWRSI6InRydWUiLCJOVU1CRVJFRF9QTEFZTElTVCI6InRydWUiLCJPTkVfQ0xJQ0tfU1dJVENIIjoidHJ1ZSIsIlNIT1dfQlVGRkVSQkFSIjoidHJ1ZSIsIlNIT1dfVlVfTUVURVIiOiJ0cnVlIiwiV0lGSV9TQ0FOX0JFU1RfUlNTSSI6ImZhbHNlIiwiV0VBVEhFUl9MQVQiOiIiLCJXRUFUSEVSX0xPTiI6IiJ9fQ%3D%3D) (`SPI B / VS1053`):** Hardware **VS1053** audio decoder (*LC Technology*) on a dedicated SPI B bus paired with an **ILI9488** (480×320 SPI, PWM backlight control) display.

If you want a more simplified approach that keeps the F0505S-3WR2 isolation core
but uses commodity parts for the filtering, take a look at [Trip5's "Budget" build](Isolation-Trip5.md).

---

## Schematics

### I2S / PCM5102

![image](images/isolation/Kle7rx_isolation_PCM5102.png)

### SPI B / VS1053

![image](images/isolation/Kle7rx_isolation_VS1053.png)

(made with [draw.io](https://www.drawio.com/))

---

## Architecture Comparison

| Feature | Option 1: `I2S / PCM5102` | Option 2: `SPI B / VS1053` |
| :--- | :--- | :--- |
| **Microcontroller** | `ESP32-S3-DevKitC-1 N16R8` (16 MB Flash / 8 MB PSRAM) | `ESP32-S3-DevKitC-1 N16R8` (16 MB Flash / 8 MB PSRAM) |
| **Audio Module** | `GY-PCM5102` DAC (`I2S` bus) | `VS1053` decoder, green *LC Technology* board (`SPI B` bus) |
| **Audio Module Power** | Isolated digital `+5V / DGND` rail (without `XRR6H-6*10-3T`) | Isolated digital `+5V / DGND` rail via `XRR6H-6*10-3T` |
| **Audio Galvanic Isolation** | `2 × EI14 600:600 Ω` transformers before `LTK5128` amps | `2 × EI14 600:600 Ω` transformers before `LTK5128` amps |
| **Display** | `ST7796` (480×320, `SPI A` + PWM `BL` on `GPIO 9`) | `ILI9488` (480×320, `SPI A` + PWM `BL` on `GPIO 9`) |
| **Decorative Case LEDs** | `LD06AJSA` constant-current driver + `LED Filament` (`LED` rail) | `LD06AJSA` constant-current driver + `LED Filament` (`LED` rail) |
| **Storage & RTC** | `1-bit SDMMC` + `RTC DS3231 (ZS-042)` | `1-bit SDMMC` + `RTC DS3231 (ZS-042)` |
| **User Controls** | `2 × EC11` encoders + `5 × Go-To` buttons + `VS1838B` IR | `2 × EC11` encoders + `5 × Go-To` buttons + `VS1838B` IR |

---

## Core Architectural Principles

1. **Power Domain Separation & Common-Mode Filtering:**
   * The primary 5 V power supply (`MEAN WELL RS-15-5` or a 5 V USB PD trigger) is buffered by a `1000 µF` electrolytic capacitor and a `0.1 µF` ceramic capacitor.
   * Power is split into **4 independent branches** (`AUDIO`, `DIGITAL`, `DISPLAY`, `LED`), each isolated by a **PLY17BN9612R0B2B** common-mode choke and local decoupling capacitors.
2. **Full Galvanic Isolation Between Digital & Audio Domains:**
   * The digital domain is powered through an isolated **MORNSUN F0505S-3WR2** DC-DC converter followed by a Pi-filter (`10 µF` → `RCH664NP-100M` inductor → `470 µF` + `0.1 µF`), establishing an isolated **`DGND`** reference.
   * Analog audio outputs are decoupled from the **LTK5128** Class AB mono amplifiers (powered from the clean `AUDIO` branch) via **EI14 600:600 Ω** audio isolation transformers, eliminating ground loops and isolating the virtual `GBUF` midpoint on the `VS1053`.
3. **Bus Decoupling & Peripheral Protection:**
   * All 11 mechanical control lines (`2 × EC11` and `5 × Go-To`) in both builds are mapped strictly within the **RTC GPIO (`4–21`)** domain for reliable `Deep Sleep` wake-up and protected by **`33 Ω` + `0.1 µF`** RC filters to `DGND`. Core system interfaces—the onboard **RGB LED (`GPIO 48`)**, native **USB (`GPIO 19, 20`)**, **UART0 (`GPIO 43, 44`)**, and **Octal PSRAM (`GPIO 35, 36, 37`)**—remain completely free.
   * In **Option 1 (`I2S / PCM5102`)**, `I2S` signal lines (`BCK`, `DIN`, `LRCK`) are filtered by **XRR6H-6*10-3T** ferrite beads placed directly at the `GY-PCM5102` board inputs.
   * In **Option 2 (`SPI B / VS1053`)**, the green *LC Technology* board is powered from `+5V / DGND` via `XRR6H-6*10-3T` + `100 µF` + `0.1 µF` (supporting its onboard `AMS1117-3.3` and `AMS1117-1.8` regulators), while `MISO` (`GPIO 38`) is wired directly without a series resistor to preserve sharp signal edges during patch uploads (`VS_PATCH_ENABLE`).
   * Peripherals on the `+3V3` rail use dedicated supply filters: `XRR6H-6*10-3T` + `100 µF` + `0.1 µF` for the SD card, `100 Ω` + `47 µF` + `0.1 µF` for the `VS1838B` IR receiver, and `33 Ω` + `10 µF` + `0.1 µF` for the `DS3231`.

---

## Important Build Notes

* **Option 2 (`SPI B / VS1053`) Specifics:**
  * **ESP32-S3 Boot Strapping Pins:**
    * **`GPIO 46` (`VS1053_DREQ`):** Held `LOW` at startup while the `VS1053` chip is in reset—the expected, safe boot state. **Do not install an external pull-up resistor to `+3V3` on `GPIO 46`**, as pulling it high during boot will prevent normal ROM boot.
    * **`GPIO 0` (`RTC_SCL`) and `GPIO 45` (`RTC_SDA`):** Pulled up to `3.3 V` via the onboard `4.7 kΩ` resistors on the `DS3231 (ZS-042)` module, ensuring reliable normal boot behavior.
  * **Splitting Reset Lines (`TFT_RST = -1` and `VS1053_RST = -1`):** When tying both reset pins (`RST` on the display and `XRST` on the `VS1053` board) to the ESP32-S3 hardware reset pin (`RST / EN`), install **two separate `33 Ω` series resistors—one on each branch** (one to the display, one to the `VS1053`) to prevent coupled antenna noise across wiring runs. Do not add an extra capacitor to `XRST`.
* **ESP32-S3 Reset Pin (`RST / EN`):**
  * Depending on your `ESP32-S3-DevKitC-1` board revision, the hardware reset pin may be silk-screened as either **`RST`** or **`EN`**—both labels refer to the same physical pin.
* **MicroSD Module for 1-bit SDMMC:**
  * Use **any simple passive MicroSD breakout board without an onboard level-shifter/buffer IC** (such as the *Waveshare Micro SD Storage Board*).
* **DS3231 RTC Module (ZS-042) & CR2032 Battery Mod:**
  * When using a non-rechargeable **`CR2032`** cell, **completely remove the onboard trickle-charging circuit** on the `ZS-042` board (desolder the diode or `200 Ω` resistor connected to `VCC`), which is meant only for rechargeable `LIR2032` cells.
* **Using an I2C OLED Display instead of SPI TFT:**
  * Place **only `33 Ω` series damping resistors** on `SDA` and `SCL`. **Do not add `0.1 µF` shunt capacitors to ground**, as they will degrade open-drain `I2C` edges.

---

## Consolidated Bill of Materials (BOM)

For a detailed list and description of all hardware supported by the project, see [`Hardware.md`](https://github.com/trip5/ehRadio/blob/main/Hardware.md).

| Subsystem | Components & Values | Purpose |
| :--- | :--- | :--- |
| **Microcontroller** | `ESP32-S3-DevKitC-1 N16R8` | Main MCU module (16 MB Flash, 8 MB PSRAM; `GPIO 48` free for RGB) |
| **Primary PSU** | `MEAN WELL RS-15-5` (or 5 V USB PD trigger) | Main 5 V power source |
| **Common-Mode Filters** | `4 × PLY17BN9612R0B2B` | Isolation of `AUDIO`, `DIGITAL`, `DISPLAY`, and `LED` power rails |
| **Galvanic Isolation** | `MORNSUN F0505S-3WR2` + `RCH664NP-100M` (`10 µH`) inductor | Isolated `+5V / DGND` supply for the digital domain |
| **Audio Path (Option 1)** | `GY-PCM5102` DAC, `2 × EI14 600:600 Ω`, `2 × LTK5128` | I2S DAC, transformer isolation, and Class AB mono amplifiers |
| **Audio Path (Option 2)** | `VS1053` decoder (*LC Technology*), `2 × EI14 600:600 Ω`, `2 × LTK5128` | SPI audio decoder, transformer isolation, and Class AB mono amplifiers |
| **Display & Case LEDs** | `ST7796` or `ILI9488` (480×320 SPI TFT, PWM `BL` on `GPIO 9`), `LD06AJSA` LED driver | TFT display with PWM brightness control and constant-current driver for decorative case LEDs (`LED Filament`) |
| **Peripherals** | Bufferless MicroSD breakout (*Waveshare Micro SD Storage Board*), `RTC DS3231 (ZS-042)`, `VS1838B` IR | `1-bit SDMMC` storage, real-time clock, and IR remote receiver |
| **User Controls** | `2 × EC11` rotary encoders, `5 ×` tactile pushbuttons (`Go-To`) | UI navigation and direct station presets (RTC GPIO domain `4–21`) |
| **Passives** | Metal-film resistors: `33 Ω`, `100 Ω`; Ferrites: `XRR6H-6*10-3T` (`4 pcs` Opt. 1 / `2 pcs` Opt. 2); Ceramic capacitors: `0.1 µF`, `4.7 µF`; **Low-ESR** electrolytics: `10 µF`, `47 µF`, `100 µF`, `470 µF`, `1000 µF`, `2200 µF` | Edge damping, hardware debouncing, and power rail filtering |
