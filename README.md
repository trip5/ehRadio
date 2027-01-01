<img src="images/logo-color.svg" width="50%">

# ehRadio

***This documentation is the same on the [Github Page](https://trip5.github.io/ehRadio/), which may be easier to read.***

## Introduction

<img src="images/Display_ILI9488_Trip5.jpg" width="50%">

ehRadio runs on an ESP32-S3 to play Internet radio streams.

A radio may be built using an ESP32-S3, an audio decoder, a display, and some inputs.
ESP32-WROVER boards are possible but are untested.
PSRAM is required so WROOM boards without PSRAM are not supported.
In some cases, like for the ES3C28P, everything needed is already on-board.

To develop, I prefer [VS Code](https://code.visualstudio.com/) but you may try other IDEs.
I compile using [Platformio](https://platformio.org/) but it may compile in Arduino IDE as well.
Some libraries may only be available from [Platformio Registry](https://registry.platformio.org/).

If you have zero desire to use VS Code but still want to build a radio, that's OK, too.
I would suggest you read the documentation a bit to make sure you get the right firmware for your radio.

ehRadio was forked from [ёRadio](https://github.com/e2002/yoradio/) / yoRadio v0.9.533 and would not exist without
the years of work e2002 put into it.  Read [A History of ESP Radios](#a-history-of-esp-radios) for more.

---

## Features

ehRadio is focused on increasing usability for a non-builder / non-coder while at the same time
stressing future-compatibility for builders (starting with the ESP32-S3 and future ESP boards).

ehRadio inherits a lot from ёRadio, but improvements have been made to make it more usable, more stable, more customizable,
with more codec support and ability to play high-bitrate streams.

### Features For Users

  - Uses ёRadio input control architecture
    - up to 2 rotaries and 6 control buttons
    - touchscreen control (basic swipes and taps)
    - IR remote control
    - up to 8 Go-To buttons (favorites)

  - Display Options Changeable While Running
    - 37 locales available
      - Matrix fonts contain most Latin / Cyrillic characters
      - other fonts will fallback to available characters
    - system font
    - clock font
    - themes
    - screen layout
    - VU type

  - Mobile-first WebUI design
    - 50 locales available
    - WebUI easily accessed using [ehDP](https://github.com/trip5/eh-Device-Scanner)
    - radio station streams can be explored using [Radio-browser](https://www.radio-browser.info/) API search
    - playlists can be edited, imported, exported to files
    - playlists can be imported, merged, and shared via [webstations](https://github.com/trip5/webstations) curated lists
    - upload files directly using the SD Card Manager
    - WebUI themes match display themes

  - [Web flasher](https://trip5.github.io/ehRadio/flasher.html)
    - updates will preserve your NVS preferences and filesystem

  - Internet OTA updates
    - make getting a new version easy-peasy
    - *caveat:* your build must be in the `builds` folder of this repository

### Features For Builders

  - Development is primarily focused on ESP32-S3
    - 8MB+ flash recommended (4MB possible but will break features)
    - PSRAM is required (2MB supported, 4MB+ recommended)
    - ESP-WROVER with PSRAM supported but untested (feedback is welcome)

  - Multiple decoders supported
    - I2S DAC Modules are recommended and well-supported: PCM5102,UDA1334, MAX98357A, ES8311 (mono)
    - VS1053 updated and well-supported

  - Display architecture based on ёRadio
    - multiple themes and layouts compiled-in
    - tools in codebase to edit/import themes and layouts

  - SPI architecture supports non-standard pins
    - uses custom-named buses `SPIA` and `SPIB` defined in `myoptions.h`
    - recommended to use default pins wherever possible

  - Read the [Hardware Choices](Hardware.md) guide for more information

  - Read below for how to configure and flash firmware all online

### Features For Tinkerers

  - System and user default settings can be set in `myoptions.h`
    - still changeable in WebUI

  - Commands can be sent over MQTT, Telnet, and HTTP
    - almost all WebUI [commands](Commands.md) are available
    - with MQTT, Home Assistant integration is possible, too

  - Many tools are included in the codebase to edit:
    - layouts (on a live display)
    - themes (both display and WebUI)
    - fonts (both system and clock)
    - translations

---

## WebUI

The WebUI is optimized for mobile browsers but looks great on PCs, too.

<img src="images/Screenshot_Player_Web.jpg" width="33%">

More screenshots from the WebUI are [here](WebUI.md).

---

## Documentation

The best starting point is this README, followed by [Hardware Choices](Hardware.md).

Also, many notes are included in the [myoptions Generator](https://trip5.github.io/ehRadio/myoptions/generator.html).

This can assist in making a very good `myoptions.h` file, which should be placed in the root of the build folder next to `platformio.ini` (which the generator also makes).

The generator contains almost all supported hardware peripherals and build options which can be used when building an ehRadio, as well as many notes.
It can generate a shareable link (the configuration is compressed into the URL) and can even contain advanced options and notes.

The generator page and its script are licensed separately from the rest of ehRadio: forking and local
use are allowed, public hosting is not. See [docs/myoptions/LICENSE.txt](docs/myoptions/LICENSE.txt).

If you need to get more advanced options, there are more build options and comments and notes in `options.h`.
You can use these notes to further customize your `myoptions.h`.
Some hardware questions may also be answered within this file.

Want to get even more advanced? There are bunches of notes and tools in the codebase including font editors & builders, localization tools, and more.

### Generator Notes (Building & Flashing Online)

After completing a configuration using the [myoptions Generator](https://trip5.github.io/ehRadio/myoptions/generator.html),
there are options to copy or download `myoptions.h` and `platformio.ini` files.

Important for saving your edits is to click `Copy Link`.
The URL is rebuilt and copied to your clipboard.
This URL contains your entire configuration so it may be useful to paste it to a note for later re-use.

That link also travels inside the firmware as `GENERATOR_URL`, so the device itself remembers it:
the WebUI's settings and update pages both show a **Generator Link** button that opens your own configuration again.

Next to the `Copy Link` is a `Build in the Cloud` button. With that, you can submit an "issue" to the ehRadio repository.
After submission, your firmware will be built (which takes about 10 to 20 minutes).
Pay attention to the comments as a bot will reply with a special link to the online flasher when it is ready to flash.
Your firmware link will expire in two weeks or so.

No need to download and muck about with code at all!

<img src="https://trip5.github.io/ehRadio/cloud-builds.png" width="50%">

---

## Languages

Language-preference may be set using `myoptions.h` but all languages are available in all firmwares and are easily changeable in the WebUI.

If using a display other than English (either on the display or in the WebUI), there may be errors in the translation.
Mostly they were added with machine-translation tools.
Fixes or additions are always welcome.
There are tools in the codebase to assist with translation work but hand-editing the `.json` files is not too hard.

<img src="images/Display_ST7796_Kle7rx.jpg" width="50%">

Language-support is directly hardcoded into the firmware and use the [Matrix-Fonts 8x6-series fonts](https://github.com/trip5/Matrix-Fonts#8x6-series-fonts).
In addition, [Unix X11](https://www.cl.cam.ac.uk/~mgk25/ucs-fonts.html), [HP 100LX](https://int10h.org/oldschool-pc-fonts/),
and [ATI SmallW](https://int10h.org/oldschool-pc-fonts/) are also included.

While the Matrix-Fonts cover more characters than the others, it is still not complete.
Characters not available in a font will be fallback to available characters using a substitution function.
`ATI SmallW` in particular doesn't even have Cyrillic coverage so the results are amusing.

---

## System Options

### dBcut Auto

The `playlist.csv` file has a 3rd column, formerly ovol (offset volume), used to "tame" loud streams. This is now `dBcut`.
It will apply a cut to the dB volume of some streams so that when switching between, a user doesn't suddenly have to lower their volume.

Turning on "Auto dBcut" means the device itself will automatically calculate these values for streams
**as they are played**, and update the playlist on-device.

For a stream with no `dBcut` value, the Playlist Editor will show `?` and, as an auditory clue, the initial volume will ramp up to a safe volume in about 3 seconds.
An initial estimate will be made during the first 30 seconds.
Volume changes may be very obvious during this period.
A first calculation will require 5 minutes after that estimate period, at which point the value is written to the playlist.
A second calculation (which continues based on the first calculation) is made during another 10 minute period, and the playlist is updated again (if the calculation changed).
You may hear slight volume changes as adjustments are made to `dBcut` during these periods.

If enabling it while playing a stream, stop and restart playback to begin learning that station.

### dBcut Auto Always

Turning on "dBcut Auto Always" will continue re-calculating and updating streams even if they already have a valid `dBcut` value.
Turn this off if you would rather have values set once automatically and only later adjusted by using the Playlist Editor
(manually adjusting the playing stream will affect the audio).

### dBcut Enable

This option is available when "dBcut Auto" is disabled.
Turn it on to honor `dBcut` from the playlist without automatic calculation.
Off will ignore `dBcut` numbers in the playlist completely.

### Scan for Best Wi-Fi on Boot

Normally, the device will do a fast and blind connect to the local wireless network.
For networks with only one access point, this is correct but unfortunately on mesh networks, may result in
your radio connecting to a distant, sub-optimal access point.

Checking this will ensure it connects to the AP that has the strongest signal.

### eh Discovery Protocol

Although the radio can also advertise itself on the network using mDNS, ehDP ensures an easy way to connect to the radio's WebUI using an app.
In simple terms, the app will send out a request over the network which devices with a WebUI can respond to.

For devices without a display, this makes connecting to the WebUI extremely simple.

Read more about how it works and get the app [here](https://trip5.github.io/eh-Device-Scanner/).

---

## Mode Icons 

Most displays will show an icon next to the IP address to show which mode the player is in:

**Web Mode** <img src="images/Icon_Web.png">

**SD Mode** <img src="images/Icon_SD.png">

Since the IP is only shown when the WebUI is available, the mode icon will appear alone for a bit.

## Boot Mode Icons 

As part of the boot animation, an icon will appear on the right of the loading animation to reflect the boot modes.

### Smart Start <img src="images/Icon_Play.png">

Selectable in the `Settings` of the WebUI, `Smart Start` will automatically play the station stream or SD file which was playing when last powered-off.

### Safe Mode <img src="images/Icon_Pause.png">

After booting, the device waits a few seconds after all services have finished to mark the boot as stable (in NVS).
If powering off before this time has elapsed, the next boot will enter "safe mode" - which disables smart start, auto update, and will start in online (not SD) mode.

### SD Offline Mode <img src="images/Icon_SD.png">

To enter a special SD-card only mode (with network functionality disabled), hold down any button (including encoder switches) shortly after powering-up (until the display shows something).
It is not necessary to hold this button while powering-up, and actually could cause issues if the builder put that button on a strapping pin.

You can also enter this mode by pressing the play button, clicking a rotary encoder button, or tapping the touch screen
in AP/Improv Mode or when you see `LOST`, which will trigger a reboot.

An RTC module is required for the time to be displayed in this mode.
Otherwise, the clock will not be shown.

Most settings, as set in the WebUI, are preserved in this mode.
These functions are disabled: Safe mode, Deep Sleep, Mode switch.

SD Shuffle (which makes the "previous" button do nothing) will be read from NVS preferences and changeable using Mode switch (the mode button or double-click of a rotary encoder).
It is not saved to NVS preferences in this mode.  All other buttons will have expected behaviour.

Exit this mode (and reboot with network functionality) by powering off and powering on again.
Your radio will boot into whatever mode it did before.

---

## Filesystem (`/data` Folder)

This is the folder that platformio should flash when uploading the filesystem. ehRadio uses LittleFS.
This folder contains no files, only the 2 subfolders.

### `/data/www`

This folder contains all needed file for the WebUI.

The standard ehRadio `platformio.ini` file runs `extra_scripts` to build a staged copy of this folder in `.pio/fsdata/`, gzipping every file.
LittleFS is packed from that copy, so the source tree is never modified, and the smaller `.gz` files increase throughput for the WebUI.

These files can also be uploaded via the WebUI if they fail to download automatically.

### `/data/data`

This folder contains files needed for operation. You can put your own files here that make the radio run "out of the box."
None are mandatory.  All of these files can be exported directly from ehRadio as backups (except `rb_srvrs.json`).

Examples of these files may be found in the `/builds/data` folder:
  - `playlist.csv` contains a list of radio streams (up to 65,535 stations)
  - `wifi.csv` is list of Wireless APs and passwords (up to 5 APs)
  - `theme1.json`...`theme10.json` custom themes (must be single exported themes)
  - `layout1.json`...`layout10.json` custom layouts (must be single exported layouts)
  - `rb_srvrs.json` a list of radio browser servers (the device rebuilds this file)

---

## Serial Output

When in doubt or having issues, check the serial output.  Serial output logs show a lot of useful information.
Check `options.h` for defines you can add to your `myoptions.h` to view extended diagnostic information.
Connecting to the radio via telnet will also show serial logs.

Be aware that logging can add delays to time-sensitve functions so expect decreased decoding speed and minor display glitches.

---


## A Warning & Disclaimer

With the `2026.07.31` release, the display architecture was overhauled to make layouts and colors changeable while running.

Further, recent releases have begun to overhaul more of the the display architecture to make switching VUs and fonts changeable as well.

This involved significant changes to the original ёRadio code and layouts.
Tools are available in the repository to assist in converting files from ёRadio mods for inclusion in ehRadio.

Trip5 builds include OLED 128x64 and TFTs 480x320, 320x240, 160x128.
Other display sizes may have quirks or issues with layouts that need repair.

---

## Radio Creations

I can't 100% confirm this, but I am pretty sure all devices built for other ESP-based radio projects will run ehRadio, as long as the hardware is supported.
And although (as of `2026.06.15`), ehRadio has been reworked so an ESP32-S3 can be wired with an SPI display and a VS1053 (which ёRadio & ESP32-RadioV2 can't),

Below here are some sketches and helpful hints to building one of the "prebuilt" firmwares as available in the Releases and the
[online flasher](https://trip5.github.io/ehRadio/flasher.html).

If you already have a good idea on how the hardware works and would just like to use a prebuilt binary,
check out the [Releases](https://github.com/trip5/ehRadio/releases/) and click on a link to open the generator with that binary's profile,
which includes hardware needed, pins to connect, and more.
There is also a `no_display` build here if you just wish to test functionality.

Note that if following this path, you don't necessarily to attach all peripherals (rotary, buttons, IR Receiver, SD card, display).
The radio needs only the ESP board and the audio decoder to function... although your WebUI may show links to peripherals that don't exist.

### Trip5's Radios

These are a few I have made, using cheap Bluetooth speakers from Aliexpress, gutted, and fitted with plastic cases stuck where the Bluetooth control once was.

![image](images/creations/Trip5_ehRadio_family.jpg)

I exclusively use XH2.54 connectors to connect between components with headers and to the ESP32-S3.
With a bit of practice, it becomes quite easy to make reliable conections that can also be (fairly) easily changed later.
They are way more reliable than using breadboards and duPont connectors.

![image](images/creations/Trip5_SH1106_VS1053_3buttons1.jpg)

And painter's tape keeps the components from making contact with each other when I stuff them into the speaker.

![image](images/creations/Trip5_SH1106_VS1053_3buttons2.jpg)

Of course, switches will still require some soldering.

At some point, I will make a more beautiful and nice-sounding radio, perhaps taking inspiration from:

- [ThomasH358](https://www.instructables.com/How-to-Build-a-Portable-Bluetooth-Tube-Amplifier/)
- [WelshWoodWorking](https://www.instructables.com/Vintage-Style-MP3-Radio/)
- [Peppy Radio Woodware](https://github.com/project-owner/Peppy.doc/wiki/Woodware)
- [Peppy Player on DIY Audio](https://www.diyaudio.com/community/threads/peppy-player.288412/)
- [Google Image Search](https://www.google.com/search?q=diy+arduino+radio+project&tbm=isch)

### ёRadio Builds

Want to see more pictures? e2002 collected a lot of pictures of ёRadio builds [here](Images.md).

---

## A History of ESP Radios

### In the beginning...

Edzelf was probably the first to work on the idea of an ESP-based radio with [Esp-radio](https://github.com/Edzelf/Esp-radio/), making his first Github upload
[April 4, 2016](https://github.com/Edzelf/Esp-radio/tree/0a53a03c2301e9e5f0bfaee418942be67739dee0) which included audio decoding with a VS1053 decoder, built on a ESP8266.

Edzelf then made [ESP32-Radio](https://github.com/Edzelf/ESP32-Radio/), with his first release on [May 23, 2017](https://github.com/Edzelf/ESP32-Radio/tree/c268677dd8e46db2b7a8bfbd12a131c169e32019).
Later, [ESP32Radio-V2](https://github.com/Edzelf/ESP32Radio-V2/) was created on [October 4, 2021](https://github.com/Edzelf/ESP32Radio-V2/tree/81ea92481eb36e49c8983e9dd1e5a34fecca73a9) and includes I2S audio decoding (see below).
Edzelf still maintains ESP32Radio-V2.

karawin began work on [Ka-Radio](https://github.com/karawin/Ka-Radio) with his first Github submission [June 15, 2016](https://github.com/karawin/Ka-Radio/tree/13df16e5bd4dcf646ebfa6ffbb1eeb43173d2093) for VS1053 and ESP8266.
Unlike the other projects and libraries here, it is not done using Arduino code. It uses the ESP8266 RTOS SDK directly using C and assmbly.
karawin continued with [Ka-Radio32](https://github.com/karawin/Ka-Radio32/), with the first commits on Github [September 20, 2017](https://github.com/karawin/Ka-Radio32/tree/8cfd1f9e41fff42723dcfb8ea1a3244bfe5ef4ae).
Ka-Radio32 credits MrBuddyCasino's [ESP32_MP3_Decoder](https://github.com/MrBuddyCasino/ESP32_MP3_Decoder) for its I2S audio decoder, which was first put on Github
[January 19, 2019](https://github.com/MrBuddyCasino/ESP32_MP3_Decoder/tree/f1a92e1fbdcca3f2ffc6570aa599bc24806d8fd1).

At some point, schreibfaul1 began work on the [ESP32-vs1053_ext](https://github.com/schreibfaul1/ESP32-vs1053_ext) library, making his first version available
on Github [October 13, 2017](https://github.com/schreibfaul1/ESP32-vs1053_ext/tree/651dcce0f7d617a81153bc9a078ee8542db200f1), crediting Edzelf's ESP32-Radio as inspiration.
Further work has been done by [nstepanets](https://github.com/nstepanets/ESP32-vs1053_ext) who took over [October 25, 2025](https://github.com/nstepanets/ESP32-vs1053_ext/tree/bddf3137ec361a6b13d0a1687d3065561d507b8c).

schreibfaul1 also created the [ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S) library, making his first version available on Github [October 28, 2018](https://github.com/schreibfaul1/ESP32-audioI2S/tree/dc87801a7b1b369925080276cedd5a019715470a).
Work continues on that library today. Coming full circle, Edzelf likely adapted this library when working on ESP32Radio-V2 radio.

It is hard to say definitively, but more than likely all of these projects have inspired each other in various ways.  The DNA of all these projects are still evident in ёRadio and ehRadio.

If you have more information about the history of these projects or corrections to this story, I'd be interested to know!

### ёRadio

Russian site 4PDA's megathread "WI-FI internet radio DIY" started in [November 21, 2020](https://4pda.to/forum/index.php?showtopic=1010378), at first primarily centered around modifications to Ka-Radio32.
This thread contains a lot of useful information regarding hardware. I can't say how much of this information was used to improve Ka-Radio but easy (e2002) and Wolle (schreibfaul1) both appear to have improved their libraries using this information.

e2002 began sharing his work on the 4PDA "WI-FI internet radio DIY" thread [January 25, 2022](https://4pda.to/forum/index.php?showtopic=1010378&st=1800#entry112992611).

[ёRadio](https://github.com/e2002/yoradio/) v0.4.170 was first added to Github [Feb 4, 2022](https://github.com/e2002/yoradio/tree/6c847cdc308150e786e5340200f8e3ea18c01042), based primarily on schreibfaul1's libraries.

### ehRadio

In July 2023, I built my first radio using Edzelf's [ESP32Radio-V2](https://github.com/Edzelf/ESP32Radio-V2/).
In November 2024, I discovered [ёRadio](https://github.com/e2002/yoradio/) and on December 26, 2024, I made my [first PR](https://github.com/e2002/yoradio/pull/125).

In May 2025 I began adding full support for Radio-browser API with the hope it would improve a user's experience. I also merged many of maleksm's mods.
That PR started [June 13, 2025](https://github.com/e2002/yoradio/pull/184) was abandoned June 19, 2025 with a ridiculous amount of changes.

In retrospect, proposing thousands of lines of changes was rude and unrealistic.  After some thought, ehRadio was forked August 10, 2025.
On May 21, 2026, ehRadio was officially deforked from ёRadio on Github.

I will add a note here that although I do use AI-assisted coding, I am not a "vibe-coder" - except for python and javascript.
I welcome all pull requests but please follow the rules as laid out in `copilot-instructions.md` and `code-summary.md`,
the former of which is a set of hard rules for AI-assisted coding, the latter of which is an AI-generated `Bible` of the codebase to help an LLM maintain codebase consistancy.

#### Audio Libraries

ehRadio was based on the `ESP32-audioI2S` library from [Maleksm's ёRadio mod v0.9.434m](https://4pda.to/forum/index.php?showtopic=1010378&st=11240#entry125839228),
likely mostly from schreibfaul1's library [3.1.0 January 7, 2025](https://github.com/schreibfaul1/ESP32-audioI2S/releases/tag/3.1.0).

For VS1053 decoding, ehRadio based its library on the `ESP32-vs1053_ext` library from `nsteplanets` [PR226](https://github.com/e2002/yoradio/pull/226) to yoRadio.

Both libraries have been further optimized to get the best playback possible.
On `2026.11.16`, ehRadio was updated to `espressif 8.0.0` and includes patches so as to make FLAC streams possible.
Both audio libraries now include fixes to make `OGG/Flac` streams at up to `1.5Mbps` possible.

There are notes in the `libraries` folder regarding some of the "Frankenstein" operations performed.

---

## Update History

### Updates

| Date       | Release Notes    |
| ---------- | ---------------- |
| 2027.01.01 | Generator updated, improved updating flow from WebUI to Generator, many fixes to WebUI files, updating on-device, and 4MB flash size |
| 2026.12.26 | Generator updated, `network.cpp` fixes ([PR #321](https://github.com/trip5/ehRadio/pull/321)) |
| 2026.12.20 | Generator updated (shorter URLs), ILI9488/9486 gamma fix added |
| 2026.12.16 | Documentation updates (esp. RTC & Isolation), `platformio.ini` stages `data` files, fixes to: WebUI, buffer bar flicker, stream re-connect |
| 2026.12.03 | Online builds and flashing now possible, no dBcut on SD, minor fix to WebUI ᶠⁿᵒʳᵈ|
| 2026.12.01 | Fixes to: buttons starting SD Offline Mode, new version check & auto-update, myoptions generator |
| 2026.11.29 | Go-to buttons added, fixes to: scrolling text, playlist, SD pause, `DEEP_SLEEP_DISABLE`, I2C/SPI speeds |
| 2026.11.26 | Fixes to: WebUI, bug fixes to display issues (priority, scroll timing, bitrate) |
| 2026.11.22 | Update to `espressif 8.0.0`, FLAC possible, decoding improvements (I2S and VS1053), dBcut replaces ovol (with Auto options) |
| 2026.11.09 | ***Breaking changes*** LittleFS (not SPIFFS), SD File Manager (and fixes to SD Mode), SDMMC, Playlist Validator, major work on layouts & screen fonts & themes & VU (for all displays & changeable while running, theme/layout editor added), screensaver VU & info text, fixes to: SSD1322 & SSD1327 & NV3007 added (thanks kle7rx!), `ROTATE_90` for square displays, WebUI (options added, fixed for Firefox), IR (mute/power added), recovery from network stack crashes and Wi-fi and stream reconnects, library change: `elims/PsychicMqttClient` & MQTT/HA improved, LCD displays removed, HLS AAC streams fixed, icons prettier, many patches to the audio libraries, boot time shorter |
| 2026.08.19 | Stability and bug fixes (SD Offline), documentation |
| 2026.08.13 | Memory usage, stability, and bug fixes (especially to SD, VS1053) |
| 2026.08.03 | Minor fixes (and whoops) fixed Search and Curated |
| 2026.07.31 | Layouts and Themes changeable while running, various fixes to touchscreen, font glyph fallback behaviour, battery functions simplified, playlist verification, localization 100%? |
| 2026.07.20 | Various fixes to inputs, SD Offline mode, `DSP_DUMMY`, SD metadata, `Controls.md` edit, w/Kle7rx: mute |
| 2026.07.17 | Various fixes to safe mode, boot screen shows version and mode, `Hardware.md` edit |
| 2026.07.12 | SD Offline Mode added, `Hardware.md` added, fixes to Deep Sleep, smart start, SD index, SD metadata, VS1053 volume curve, PSRAM |
| 2026.07.05 | More fixes to VS1053, Wake from Deep Sleep now works on all RTC-capable pins |
| 2026.07.01 | 🍁 Minor fixes: WebUI, Display, Locales, VS1053 patch, smart start (last station plays after OTA/flash upgrade) |
| 2026.06.29 | Unicode 8x6 fonts with full multilingual support, `Share` added to Playlist Editor, Nextion support removed, VS1053 library updated (patch functional) |
| 2026.06.18 | WebUI files now served from PSRAM cache (if available) which eliminates audio stuttering for I2S decoders, adjustments to PSRAM-related code, rotary encoders fix |
| 2026.06.15 | SPI fixed so SPI Display and VS1053 are possible, SD fixes, Wi-fi reconnect smarter, generator indicates safe pins |
| 2026.06.08 | Fixed Search/Curated additions corrupting the playlist, changing stations faster, connect errors fail faster, safe mode entered after unsuccessful boot (disables smartstart, autoupdate) |
| 2026.06.03 | Displays overhauled to support more displays more easily, I2S volume now cubic polynomial, `VOLUME_SCALE 42` reduces volume increments from 254, volume steps removed, generator updated |
| 2026.05.29 | IR fixed, HA component updated, playlist page mode added for ILI9486/9488, playing current station does nothing, documentation completely overhauled |
| 2026.05.26 | `De-fork from ёRadio` Theme updated, Chunky6 font, fixes to `options.h`: `BTN_*` fixed & `ENC_*` renamed, screensaver fixes, battery widgets, ILI9225 from ёRadio v0.9.710, generator updated, partitions changed |
| 2026.05.19 | This readme, myoptions generator, cpu cores/stack sizes optimized (monitor added), auto dimming, plugins removed, general & specific code repair, refactor, optimization |
| 2026.05.08 | SPI buses more flexible, unified commandhandler and error logging, Home Assistant component fixed, OTA & naming methods finalized |
| 2026.04.09 | major and minor changes to structure, aggressive reconnect to wi-fi |
| 2026.03.30 | OTA page reload graceful, 3 javascript files combined to 1 (`script2.js`) |
| 2026.03.22 | ehDP added, playlist editor grabbable fixed |
| 2026.03.18 | multiple weather providers, screensaver mode fixed, https connection improved, w/Kasperaitis: multi-locales in display and WebUI, Kasperaitis: battery handling |
| 2026.02.18 | WebUI improved, Curated Lists, default playlist on first boot, Smart start fixed, SPIFFS cleanup, Kasperaitis: battery monitor and telnet formatting |
| 2026.02.06 | online flasher, improv mode |
| 2026.02.04 | scan/connect wi-fi, use PIO libraries and less local libraries, Kasperaitis: ES8311 and FT6336 (for ES3C28) |
| 2025.08.31 | Display fixes and other fixes from ёRadio up to v0.9.693 including framebuffer |
| 2025.08.20 | Online updater fixed, WebUI fixes for mobile displays, MQTT added to WebUI |
| 2025.08.12 | `builds\` folder added to share configurations, hotspot AP mode fixed, preferences in `myoptions.h`, improvements from ёRadio v0.9.574 |
| 2025.08.10 | `ehRadio begins`, folders restructured, `data\` files stay uncompressed (compressed in from Releases, which radio can download), timezones.json updated automatically |
| 2025.07.23 | more options in WebUI |
| 2025.07.19 | PR to ёRadio v0.9.533: EEProm storage changed to Preferences, fixes for screens that can't display certain characters, ESPFileUpdater added (updates timezones and Radio Browser servers), proper timezones, many macros added to `myoptions.h`, Radio station search, Playback queue now RTOS background task, improved JSON and CSV file importing, maleksm's backlightdown and decoder improvements, ESP8266 support removed |

### Old ёRadio Readme

A full history of ёRadio from v0.4.177 to v0.9.533 can be viewed in the [old ёRadio Readme](README.old.md).

### Credit

Thanks to:

  - [kle7rx](https://github.com/kle7rx) - the best debugger and stress-tester a dev would never ask for... 😉
    `ru_RU` translation, mute functionality, VS1053/I2S fixing, Isolation schematics, SSD1327 fixes, SD1322 fixes, NV3007 support, OLED128x64 Minimal & Compact layouts, Default layouts for OLED256x64 & TFT428x142, nice layouts for TFT480x320
  - [PetarBadzhakov](https://github.com/PetarBadzhakov), `network.cpp` fixes
  - [death-kiss78](https://github.com/death-kiss78) - some `ro_RO` & `it_IT` translations, SDMMC testing, initiated SD File Manager, inspired screensaver info text & screensaver sleep, sleep command fixes
  - [Kasperaitis](https://github.com/kasperaitis) - `lt_LT` translation, initiating locales, battery support and widget, and a bunch of work for ES3C28P (including ES8311 decoder, FT6336 touchscreen)
  - [e2002](https://github.com/e2002) - for [ёRadio](https://github.com/e2002/yoradio/) without which ehRadio would not be possible

