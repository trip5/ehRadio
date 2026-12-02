---
name: Firmware request
about: Ask for a custom ehRadio firmware, built for your board
title: 'Firmware request: '
labels: ''
assignees: ''
---

<!-- The word "Firmware" in the title is what starts the build. Do not remove it. -->

## Attach both files

The build looks for two attachments, with these **exact** names:

- `myoptions.h`
- `platformio.ini`

Get them from the generator (<https://trip5.github.io/ehRadio/myoptions/generator.html>) with
**Get myoptions.h** and **Get platformio.ini**, then drag both into the box above. Do not rename
them, and do not put them in a zip - a file whose name cannot be read is ignored.

## What happens next

- The issue is labelled `firmware request` when the build starts. One comment is updated with the
  result - either the firmware link or the reason it failed.
- The build comes from the **current release**, not the development branch, so it matches the
  version the flasher and the online updater use.
- On success the issue is closed and the firmware is kept for about 90 days.
- Your `platformio.ini` is checked, not trusted. Only board and library choices are taken from it;
  everything else is replaced with our own template, because `extra_scripts` and a remote
  `lib_deps` would otherwise run code on the build machine.
- If a file is missing or has the wrong name, nothing is built and you get one comment saying
  which file was missing. Comment again with the file attached and it will pick it up.
