---
name: Firmware request
about: Ask for a custom ehRadio firmware, built for your board
title: 'Firmware request: '
labels: ''
assignees: ''
---

<!-- The word "Firmware" in the title is what starts the build. Do not remove it. -->

## Paste the contents of both files

The build looks for the contents of both `myoptions.h` and `platformio.ini`, between the appropriate marks (Github does not allow attachments for these types of files).

## What happens next

- The issue is labelled `firmware request` when the build starts. One comment is updated with the result - either the firmware link or the reason it failed.
- The build comes from the **current release**, not the development branch, so it matches the version the flasher and the online updater use.
- On success the issue is closed and the firmware is kept for up to 7 days (but this is not guaranteed).
- If the firmware is not built, you will get a (hopefully) helpful comment. Comment again with the blocks fixed and pasted, and it will pick it up.

MYOPTIONS_H_START/

/MYOPTIONS_H_END

PLATFORMIO_INI_START/

/PLATFORMIO_INI_END
