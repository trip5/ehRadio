> Part of the ehRadio code summary. Index: [code-summary.md](../code-summary.md)

## Locale and Translation Map (`src/locale`)

### `src/core/locale.h` (selector)
- Thin include wrapper: includes `dsplocale.h` and defines `WEBUI_LOCALE` from `DSP_LOCALE` if not overridden.
- `_activeLocale` runtime index (set from `config.store.locale_display`), `l10n()` / `l10n_dow()` / `l10n_month()` /
  `l10n_wind()` helpers, and `l10n_findLocale()` resolving a locale code to an array index at runtime.

### Display locale files (`src/locale/display/*.json`)
- 36 JSON source files (one per locale), compiled via `make_dsplocale.py` into the `dsplocale.h` PROGMEM mega-header.
- Master key set defined by `en_US.json` (67 keys: days, months, wind, weather, status labels).
- `static_assert` validates `DSP_LOCALE` at compile time against known locale codes.
- `dsplocale_index` PROGMEM string served at `/dsplocale.json` for the WebUI dropdown.

### WebUI locale files (`src/locale/www/*.json`)
- 50 JSON source files, compiled via `make_wwwlocale.py` into `wwwlocale.h` PROGMEM (gzip-compressed byte arrays),
  served at `/locale.json` (with `Content-Encoding: gzip`) and `/wwwlocale.json` (index).
- **English is served like every other locale.** `handleDynamicLocale()` used to answer 404 when the requested code
  matched `HARDCODED_WEBUI_LOCALE` ("en_US"), on the reasoning that the HTML already holds that text - which cost a
  failed load and a console warning in devtools and nothing else. Both the check and the define are gone:
  `src/locale/www/en_US.json` is the master `www_tool.py` diffs the other locales against, and the pages are its
  source, so the HTML is English and there is no build-time or runtime switch that makes it anything else.
- No LittleFS files needed - all locale data is compile-time embedded. **Nothing is deployed into `data/www` for a
  locale, and nothing is cleaned up afterwards.** The old pre-build www script used to scan `myoptions.h` and
  `CPPDEFINES` for `WEBUI_LANGUAGE_xx_XX` / `DSP_LANGUAGE_xx_XX` and copy `src/locale/webui/{code}.json` - a
  directory that does not exist - into `data/www`, and its post-build half then deleted `xx_XX.json` again after
  packaging. Both halves are gone (that pair has since become the single staging script), and the `_LANGUAGE_`
  macros were never read by the firmware: it selects on `DSP_LOCALE` and `WEBUI_LOCALE`.

### Locale build tools
- `src/locale/make_dsplocale.py`: validates display JSONs, generates `dsplocale.h` with PROGMEM string tables + enum.
- `src/locale/make_wwwlocale.py`: validates webui JSONs, gzip-compresses into `wwwlocale.h` PROGMEM byte arrays.
- `src/locale/hardcode_locale_to_webui.py` (removed): it rewrote the `data/www` files in another language for the
  `HARDCODED_WEBUI_LOCALE` build, so it went with that define.

### Locale maintenance tools
- `src/locale/www_tool.py` (was `scan_www_check_json.py`): scan HTML/JS for i18n keys, check/add/translate/sort www
  locale JSONs. Run it as `py src/locale/www_tool.py * --fast` to add every newly found key to all 50 locales using
  the master text; `--clean` and `--sort` are the same pass with the tidy-ups. On Windows it fails with a `cp949`
  encoding error when it reaches the non-Latin locales unless `PYTHONIOENCODING=utf-8` is set -
  `display_tool.py` does this for itself and this one does not.
  - **`--merge <file.json>`: upsert a partial locale JSON into one locale.**
    `www_tool.py de_DE --merge changes.json [--clean] [--sort]`. One locale only - `*`, the prompt modes
    (`--fast/--every/--diff/--ndiff`) and `--translate` are each refused with their own message. A merge never
    prompts, which includes the translation-service question. The partial may carry any subset of keys;
    `locale_code` in it is ignored (the filename is the authority) while `locale`/`locale_en` merge normally. The
    run reports added/updated/unchanged counts, then how many master keys are missing from the file and how many
    are present but empty.
  - **A key the master does not know is skipped and named, and never written** (exit 0, the rest of the partial
    merges as usual). The master key set is the `data/www` scan for www, the master JSON for display. The report is
    `Ignored: N key(s) in <file> are not in the master key set`, naming the three readings: the name is wrong, the
    key is old, or it is new and belongs in the master first. The first version refused the whole file and wrote
    nothing, which was wrong about the common case: a translator working from an older copy hands back keys that
    have since been retired. What stays a hard rule is that such a key is never written, because
    `make_dsplocale.py` treats an extra key exactly as it treats a missing one, as a build error.
  - **`--newkeys`/`-k [FILE]`: write the keys the locale(s) lack into a template** - key -> master text, for a
    translator to fill in and hand back for `--merge`. **It is a pre-pass, not an alternative to the normal run**:
    with a mode given it collects first, while the keys are still missing, and the pass then fills the locales - so
    `* --translate --fast --clean --sort --newkeys` yields both the filled files and the list to send out. With no
    mode it collects and stops. It composes with `*` and with `--clean`/`--sort` (which apply to the template), and
    refuses only `--merge`, being the opposite direction. `*` unions the missing keys across every locale and writes
    **once**. An existing template is never rebuilt: keys it already has keep their values, and only new keys are
    appended; `--clean` then means "drop template keys the master no longer has".
    - **The template lives beside the tools, not in the locale folders** (`src/locale/www_newkeys.json`,
      `src/locale/display_newkeys.json`, overridable with `-k FILE`). Both generators glob their own folder as
      locale files, so a template dropped into `www/` or `display/` would fail validation and be embedded in
      `wwwlocale.h` as a bogus locale. Verified: `make_wwwlocale.py --verify` still counts 50 files with both
      templates present.
  - **How it collects keys, and the rule that follows from it.** It matches `data-i18n` attributes (patterns 1a-1i:
    element text, `placeholder`, `value`, `title`, `alt`) and literal `t('key', 'default')` calls (patterns 2 and 3),
    across `data/www/*.html`, `data/www/*.js` and `netserver.h` (for the embedded uploader page). **Never wrap `t()` in a helper
    function, and never keep keys in a table of bare strings.** `tr('key', 'text')` does not match `\bt\(` - the
    character after the `t` is `r` - and `{ 'code': 'err_key' }` is not a call at all, so both forms are invisible
    to the scanner, and a `--clean` run then deletes those keys from every locale as unused. `locale.js` is compiled
    in from `locale_js.h` and cannot fail to load, which is the only reason a wrapper was ever wanted. Where a
    message is selected at runtime each arm must still be a real `t(...)` call - `errText()` in
    `data/www/sdmanager.html` is a `switch` of literal calls for exactly this reason.
  - **The unchanged-translation prompt differs between the automatic pass and the interactive one.**
    `confirm_source_text_use()` asks before writing the source text when the service failed or returned it
    unchanged. In `--fast` it offers `y` / `a` (always for this key, held in the module-level `_source_text_always`
    set for the rest of the run - the same key is asked once per locale under `*`) / `n`, and **`n` ends the run**
    with a message naming both causes and saying that finished locales are saved and the one in progress is not.
    `prompt_for_key()` calls it with `auto_pass` left false and keeps plain `y/n`: there `n` means "not this key",
    and `y` hands the key to the normal edit prompt anyway.
    - **`a` suppresses the question, never the attempt.** `translate_text()` runs first for every key, and the set
      is consulted only when the result was empty or identical to the source text, so a key settled with `a` still
      receives a real translation in any later locale that produces one. The set is per key, not per run: a service
      failing everywhere still asks once per key, and `n` - not `a` - is the answer to that.
  - **The two ways this collector invents keys from prose or from concatenation.** (1) Never write the call form out
    in a comment, even when the comment is explaining the scanner itself: pattern 2 cannot tell prose from code, and
    the header comment of `data/www/sdmanager.html` plus the comment above its `errText()` switch each produced a
    bogus `key` entry that then spread to all 50 locales. (2) Do not put `data-i18n` on a tag whose markup is
    assembled by string concatenation: pattern 1a reads from the attribute to the next `>`, then the element text to
    the next `<`, and in `'... data-i18n="k" title="' + esc(t('k','text')) + '">' + SVG + '</span>'` the next `>` is
    the one closing the attribute - so the tool recorded the following concatenation fragment as that key's source
    text in every locale. Build such tooltips with `t()` as the row is rendered and leave `data-i18n` off. Check
    any page after editing it with
    `python -c "import sys;sys.path.insert(0,'src/locale');import www_tool as
    w;print(w.extract_keys_from_html_js('data/www/<page>.html'))"`.
- `src/locale/display_tool.py`: manage display JSONs against master. Sort uses master key order (never
  alphabetizes). Clean never touches master. Supports `--merge <file.json>` and `--newkeys`/`-k [FILE]` with the
  same upsert, unknown-key-skip and template rules as `www_tool.py`, except that the master key set comes from the
  master JSON and the sort uses master key order.
- **`--create` was removed from both tools.** It laid down a locale file holding every key with an empty value,
  which turned out to be useless: a translator starts from a real file - the master, or a language they can read -
  and copies it. The option, the `auto_create` plumbing and
  `create_locale_from_master()`/`create_locale_file_from_master()` are gone, so both tools now only ever edit a
  locale that already exists, and a merge into a missing file says so and names the fix.
- **`--key NAME` was added to both tools: redo exactly one key across every locale.** The name is looked up in that
  tool's own master - the `data/www` scan for `www_tool.py`, the master JSON for `display_tool.py` - once, before
  any locale file is opened, so a typo exits 1 with a single message instead of one per locale in a `*` run. Both
  `missing` and `fast` normally skip a key the locale already has, which is exactly the case the option exists for,
  so it writes the key where it exists as well as where it does not; it is orthogonal to the modes and to
  `--translate`/`--clean`/`--sort`, so `* --translate --fast --clean --sort --key X` re-translates one key
  everywhere. In the interactive modes the key is still prompted when a value exists, but through the `all` prompt
  layout, so the current text appears as `[JSON]` and ESC keeps it. Refused with its own message: `--merge` and
  `--newkeys`. One key per run; a sweep for many is still `--ndiff`. Verified on a scratch copy of `fr_FR.json`
  (deleted afterwards): the pass wrote 1 key and `fc` against the original showed exactly one differing line.
- `src/locale/trans_deepl.py` (was `scan_trans_deepl.py`): DeepL translation module. Uses the `trans_*.key`
  discovery pattern (was `scan_trans_*.key`), documented in `src/locale/trans_deepl.md`.
