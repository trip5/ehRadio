> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## WebUI <-> `config.store` Integration Playbook (critical section)

This section is specifically for adding/removing settings and avoiding missed linkage points.

### When adding a new runtime setting field
1. Add macro default in `src/core/options.h` (and optionally override in `myoptions.h`).
2. Add field in `config_t` in `src/core/config.h`.
3. Add key mapping in `Config::keyMap` in `src/core/config.cpp`.
4. Add reset behavior in `Config::defaultSettings(...)` branch (the right group).
5. Add getter payload in `netserver.processQueue()`:
   - whichever `GET*` JSON block should include it (`GETSYSTEM`, `GETSCREEN`, etc.).
6. Add command handling in `src/core/commandhandler.cpp`:
   - parse command key
   - persist with `saveValue(...)`
   - trigger display/network side effects and request updates as needed.
7. Add WebUI wiring:
   - element in `data/www/options.html` with id and `data-command`.
   - fallback label text + `data-i18n` key.
   - add i18n key in `src/locale/www/en_US.json` (and optionally others).
8. Ensure websocket UI apply path exists in `data/www/script.js`:
   - `setupElement(...)` supports element type/id.
   - incoming `GET*` payload key matches DOM element id or custom handler.
9. If setting is locale/time/weather related, update `data/www/options.js` apply handlers too.
10. Telnet command handling is thin-dispatch by default: update `src/core/commandhandler.cpp` first, and only extend
    `src/core/telnet.cpp` if protocol normalization needs a new alias/form.
11. If setting affects startup behavior, check `main.cpp`, `config.init()`, and `startup.startupServices()`.
12. Update the relevant area file in `.github/code-summary/`.
13. Update `Commands.md`: the entry goes in the same block and at the same position as its `cmdIs(...)` branch,
    because the file's whole value is that walking it and this router together is mechanical. If the command is
    refused for HTTP/MQTT/Telnet, that comes from `isBlockedForSource()` and the doc's *Blocked* column has to match
    it - nothing else is authoritative for that column.

### When removing a setting field
1. Remove/disable command usage in `commandhandler.cpp`.
2. Remove from `GET*` payload in `netserver.cpp`.
3. Remove UI controls and JS references.
4. Remove from `config_t` + `keyMap`.
5. Add removed key to `Config::deleteOldKeys()` if the old persisted value should be cleaned.
6. Remove locale keys from `src/locale/www/en_US.json` (and regenerate/check).
7. Check telnet/mqtt code paths for orphan logic.
8. Update the relevant area file in `.github/code-summary/`.

### Why changes are often missed
- `Config::defaultSettings(...)` sections
- `Config::keyMap` update
- `GET*` outbound payloads in `netserver`
- DOM id mismatch vs websocket payload key
- locale keys missing from `en_US.json` and `data-i18n`
- telnet parity for advanced settings

## Cross-Link Matrices

### Matrix A: Settings request/response paths
- Browser asks for settings:
  - `script.js` sends `getsystem=1` etc.
  - `commandhandler.cpp` -> `netserver.requestOnChange(GETSYSTEM, cid)`
  - `netserver.cpp` builds JSON from `config.store`
  - `script.js` maps keys to DOM by id
- Browser applies settings:
  - UI emits `key=value` over websocket
  - `netserver.onWsMessage()` -> `cmd.exec()`
  - `cmd.exec()` updates `config.store` and side effects
  - server emits follow-up updates where needed

### Matrix B: Same behaviour surface via different channels
- WebUI: `commandhandler.cpp`
- HTTP URL params: `netserver.cpp` `handleIndex()` multi-param loop -> `commandhandler.cpp` (with source blocklist)
- Telnet/serial: normalized parser -> `commandhandler.cpp` (minimal local handling)
- MQTT: payload parsing stays in `mqtt.cpp` (`processPendingMessage()` on the netserver loop task) ->
  `commandhandler.cpp` dispatch with the source blocklist
- Physical controls: `controls.cpp`

Implication: for universal control behaviour, update `commandhandler.cpp` first; then adjust only channel-specific
parser aliases/blocklists.

### Matrix C: Playlist actions
- Edit/import in browser -> `POST /upload` (`plfile`) -> `TMP_PATH` -> `Utility::importPlaylist()` (LittleFS write, both indexes dropped, `cleanPlaylist()`)
- `netserver` triggers `PLAYLISTSAVED`
- `config.indexPlaylist()/initPlaylist()` refresh index
- `player` and display refresh via request queue events

### The playlist line grammar, and the `dBcut` token it carries
The third column is `dBcut`, attenuation only, never a gain (`DBCUT_AUTO_MAX` in `config.h`). It is a **tagged
token**:

| stored | meaning |
|--------|---------|
| `dB0`..`dB24` | measured; 0 means no cut is needed |
| bare `0` | **not measured** - the device learns it on the next play |
| any other bare number | foreign (a yoRadio or ka-radio `ovol`), cleared to `0` |

The `dB` **prefix** is load-bearing: yoRadio parses the field with `atoi()`, so `atoi("dB12")` is 0 and our whole
file is inert there, while a suffix (`"12dB"`) would read as their `ovol 12`. Internally `config.station.dBcut == -1`
carries "not measured"; `_applyCut()` maps it to 0 dB and `_loadVol()` maps it to `DBCUT_AUTO_START_DB` so an
unmeasured station is quiet rather than blasting while it learns.

**One grammar, two implementations** - `Utility::parsePlaylistLine()` in `utility.cpp` and `parsePlaylistLine()` in
`script.js`, which must be changed together:

- the on-device shape is `<name, spaces allowed> <url> <value>`, read from the right (last token is the value,
  second-to-last the URL, the rest is the name). URLs never contain spaces, so nothing needs quoting and the file is
  hand-editable.
- the old TAB shape is still **read** (a flashed or uploaded yoRadio file), and `cleanPlaylist()` converts it on
  boot - that is the "sanitise into our format on our filesystem" step, and it is idempotent: a canonical file is
  never rewritten twice.
- `formatPlaylistLine()` is the only writer, so the shape cannot fork again. `cleanPlaylist()`, `writeStationCut()`
  and the WebUI's Save/export all go through it.
- the WebUI's importers are **the same rule, not a second one**: `parseAndAddCSV()` calls `parsePlaylistLine()` first
  and only falls back to a loose shape (a URL token anywhere, a value token last, everything else is the name) for
  lines the device would reject - url first, two columns, no value column. It used to take `tokens[0]` as the name
  whenever the URL was not the first token, which cut every space-delimited name down to its first word, and it
  carried a `/\s{2,}/` branch that the right-anchored rule already covered; both are gone. `parseAndAddJSON()` reads
  `name`/`url`/`dBcut` from the object, and a `dBcut` that is absent, `null` or unparsable means unmeasured
  (`readCut()`), never 0.
- fields are trimmed at their edges in `splitPlaylistLine()`, so a padded TAB row (`Name \t url \t dB3`) reads the
  same on the device and in the editor, and `cleanPlaylist()` writes the padded spaces away.
- `Utility::writeStationCut(index, value)` persists one learned value with the TMP/rename/`indexPlaylist()` idiom,
  `PM_WEB` only, and only if that row's URL still matches `config.station.url`.

The WebUI's Save and Undo both end in an HTTP re-fetch of the file, so `syncDbcutToDevice()` in
`handlePlaylistData()` re-pushes the playing row's file value after either - which is what makes the live `dBcut`
websocket command safely temporary, and why nothing else has to persist it.

## Telnet Section Interactions (explicit)

`telnet.cpp` primarily acts as a command ingress path now. Most command behaviour is owned by `commandhandler.cpp`
and shared with MQTT/HTTP paths.

- Input-line handling is delimiter-based (`\r` or `\n`) with explicit 2000 ms timeouts, which avoids delayed command
  execution on clients that submit CR without LF.
- The command line itself is parsed by `Utility::parseCommandLine(...)`, shared with the MQTT ingress path; telnet's
  only private rule is the `mode 2` -> `-1` alias applied immediately after that call.
- If you add a setting command in `commandhandler.cpp`, telnet and MQTT generally inherit it automatically unless
  blocked by the shared HTTP/MQTT/Telnet non-WebUI policy.
