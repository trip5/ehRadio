---
name: Firmware request
about: Ask for a custom ehRadio firmware, built for your board
title: 'Firmware request: '
labels: ''
assignees: ''
---

<!-- The word "Firmware" in the title is what starts the build. Do not remove it. -->

Firmware: <generator link here>

## How this works

- The build looks for the contents of both `myoptions.h` and `platformio.ini`, between the appropriate marks.
- The text of both files is compressed and encoded by the generator so it may appear strange.
- The issue is labelled `firmware request` and gets two comments: one when the build is queued, and then the result - the firmware link or the reason it failed.
- On success the issue is closed and the firmware is kept for up to 14 days (but this is not guaranteed).
- If the firmware is not built, you will get a (hopefully) helpful comment. Open a new issue to try again.

MYOPTIONS_H_START/

/MYOPTIONS_H_END

PLATFORMIO_INI_START/

/PLATFORMIO_INI_END
