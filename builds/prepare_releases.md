# Firmware Build Tool

## `prepare_releases.py`

This script proves the tree is releasable and then generates the release metadata. It scans every contributor subfolder under `builds/` for `myoptions.h`, validates the configs, **builds every firmware variant**, and only then merges the results into a single set of outputs under `builds/releases/`.

Nothing under `releases/` is written until the build has passed, so a tree that does not compile can never produce release metadata that looks finished.

### Files Generated

- `releases/firmware.txt`: Machine-readable list of all firmware variants
- `releases/web_assets/manifests/*.json`: ESP Web Tools manifest files for each firmware variant
- `releases/web_assets/firmware-info.json`: Summary file for the web flashers (`docs/flasher.html` / `docs/firmware.html`)

### File Patched

- `releases/releases.md`: Human-readable release notes for GitHub releases

### Usage

```bash
python builds/prepare_releases.py             # validate, build every variant, then generate
python builds/prepare_releases.py --yes       # same, without the confirmation prompt (CI)
python builds/prepare_releases.py --check     # validate only: no build, no writes
python builds/prepare_releases.py --no-build  # skip the build (CI metadata checks for Github Workflow)
python builds/prepare_releases.py --verbose   # stream compiler output instead of capturing it
```

The default run asks `Are you ready to compile all builds? [y/N]` before it starts compiling. With no terminal and no `--yes` it cancels rather than hanging, which is what CI relies on.

**`--check`** runs the two validation phases and stops: contributor naming/filesystem rules plus preprocessor balance. It writes nothing and compiles nothing, so it is the fast gate used by `add_builds.py` STAGE 0 and the `Config check` PR job.

**`--no-build`** skips only the compile. The metadata is still validated and regenerated, so it cannot turn a broken config into a pass. It is used where the compile happens elsewhere: the two release workflows, whose next step compiles the same environments, and the `Release metadata check` on a PR into `main`, where the full build was run locally and happens again on the tag. Fresh committed metadata is the evidence that local run happened, because nothing is written before the build phase passes.

The script runs four phases, stopping at the first failure:
1. **Naming**: scan all immediate subfolders of `builds/` (e.g. `trip5/`, `no_display/`) for a `myoptions.h`, and check every `FIRMWARE` name and filesystem type (see the rules below)
2. **Configs**: check preprocessor balance in every contributor `myoptions.h` - one `#if`/`#ifdef`/`#ifndef` per `#endif`. A leftover `#endif` closes the include guard early, and because `options_overrides.h` includes that file in every translation unit, a single orphan line fails the entire build
3. **Build**: copy the working tree into `.build_all/`, install each contributor's `platformio.ini` + `myoptions.h` there, and run `pio run -e <env>` for every `[env:...]` it declares. The scratch copy is deleted afterwards, so the live root config, `use_build.py`'s lock files and the VS Code File Watcher are never touched. Build logs go to a temp directory, kept only when something fails
4. **Generate**: parse each `myoptions.h` for firmware definitions (commented-out `#define` lines are ignored), skip duplicate `fw_env` names with a `Duplicate!` warning, then write `releases/firmware.txt` in the format `board_env|chip_family|fw_env|friendly_name`, generate the ESP Web Tools manifests in `releases/web_assets/manifests/`, generate `releases/web_assets/firmware-info.json` sorted alphabetically by name, and patch `releases/releases.md` with the per-contributor listings. CI-only folders (see below) are left out of all four files

### Progress output

Every line is flushed as it is written, so the build reports itself while it runs rather than at the end. CI runs it as `python3 -u` with `PYTHONUNBUFFERED: 1`, because a piped stdout is block-buffered:

```
1/4  Another-Taipan: taipan_streamer_1...
1/4        OK! (39s)
3/4  test: test_ci_pcm, test_ci_vs1053...
3/4  (1/2) test_ci_pcm...
3/4  (2/2) test_ci_vs1053...
3/4        OK! (63s)
4/4  trip5: 7 envs...
4/4  (1/7) sh1106_pcm_remote...
```

The `(k/E)` line is printed only for a folder that declares more than one environment. On a failure the last 12 log lines and the log path are printed, the folder stops, and the next folder still runs; the run then exits 1 without writing any release file.

The `releases/` subfolder itself is always skipped. Folders with no `myoptions.h`, incomplete firmware definitions, or names containing spaces/special characters are silently skipped. `builds/test` is skipped in phase 4 only (see [CI-only folder](#ci-only-folder-buildstest)).

### CI-only folder (`builds/test`)

`builds/test` is the config the PR check compiles, so a broken `test` folder must fail the gate. It therefore goes through phases 1-3 like a contributor - naming and filesystem checks, preprocessor balance, and a compile of every env - and is skipped in phase 4: it never appears in `firmware.txt`, the manifests, `firmware-info.json` or `releases.md`. The skip list is `CI_ONLY_FOLDERS` in the script, and phase 4 prints `CI-only (built, never published): test` so the absence is not a surprise.

Nothing downstream may list it either: both release workflows, `build-deploy-page.yml` and `update-builds-in-release.yml` read `firmware.txt` as the authoritative asset list, so an entry there would make `test_*.bin` a required release asset.

### Requirements

Each contributor's `myoptions.h` must have firmware definitions in this format:

```cpp
#elif defined(ESP32_S3_YOURBOARD)
  #define FIRMWARE "yourusername_your_board.bin" // "esp32_s3_n16r8", "ESP32-S3", "YourUserName"
  #define FIRMWARE_NAME "Your Friendly Name"
  #define GENERATOR_URL "https://trip5.github.io/ehRadio/myoptions/generator.html#..."
  #define ARDUINO_ESP32S3_DEV
```

The comments after `FIRMWARE` are critical:
- First field: board environment from `platformio.ini` (e.g., `"esp32_s3_n16r8"`)
- Second field: chip family (e.g., `"ESP32-S3"`, `"ESP32"`, `"ESP32-C3"`)
- Third field: contributor name, which must agree with the contributor folder (e.g., `"Trip5"`, `"Kasperaitis"`)

`GENERATOR_URL` is optional and is the generator link the built device shows on its Update page; it is also the only source of the `releases.md` link. A URL written in a comment on `FIRMWARE_NAME` is not read.

### Naming rules (enforced)

`fw_env` is the FIRMWARE filename minus `.bin` and is used verbatim for the release asset, the manifest filename, and `firmware-info.json`. The release workflows derive every asset name as `<contributor folder>_<env>.bin`, so:

1. `FIRMWARE` must be `"<contributor folder>_<env>.bin"`, where `<env>` is an `[env:...]` name declared in that folder's `platformio.ini`.
2. The contributor field must match that folder name, so the credit and the asset name cannot drift apart.

Comparison ignores case and treats spaces, hyphens and underscores as equivalent, so `"No Display"`/`no_display` and `"Trip5"`/`trip5` are accepted. A define that breaks either rule still compiles, but the binary is never copied into the release — `prepare_releases.py` rejects it in both modes, and that check runs in the PR workflow and in STAGE 0 of `add_builds.py`.

Entries whose filename starts with `board_` are skipped (bare board binaries, not full firmware).

### `releases.md` patching behavior

- Existing `### X Firmware` sections: entries are replaced inline; if X has no firmware data the section is removed entirely (its surrounding blank lines go with it)
- Contributors not yet in `releases.md`: a section is appended at the end of the file, sorted alphabetically. There is no sentinel heading to insert before
- A blank line is kept above every section header the script writes, whether it replaced an existing section or added one
- Entry format: `` [`fw_env.bin`](url) `` if the block carries a `GENERATOR_URL`, else `` `fw_env.bin` ``

### `firmware-info.json` naming

Variant names are formatted as `Contributor FriendlyName` (e.g. `Trip5 Color Screen with 1-Button`) and sorted alphabetically, so contributors with the same friendly name (e.g. `ES3C28P`) remain distinct.

### Adding a New Contributor

1. Create a subfolder under `builds/` using your GitHub username (letters, digits, `_`, `-` only)
2. Add a `myoptions.h` with your firmware definitions following the format above, naming every `FIRMWARE` as `<folder>_<env>.bin`
3. Ensure `releases/releases.md` exists with a `### YourName Firmware` section (or let the script add one at the end of the file)
4. Run `python builds/prepare_releases.py --check` to confirm the naming and config rules pass
5. Run `python builds/prepare_releases.py` — it builds your firmware, then merges your entries into `releases/`. Commit the regenerated files

### Automation

Three CI touch points, all running this one script:

- `pr-check.yml` **Config check** (`--check`) on PRs into `dev` and `main`: naming, filesystem and preprocessor balance. Seconds, no compiler.
- `pr-check.yml` **Release metadata check** on PRs into `main`: `--no-build`, so no compiler runs, then a `git status` check on `builds/releases/`. Regenerated-but-uncommitted metadata blocks the merge to `main`. The compile gate for a release is `build-release-firmware.yml` on the tag, which builds every environment before it creates the release.
- The two release workflows run it with `--no-build` in their verify step, because their next step compiles the same environments, and fail if `git status` shows any change under `builds/releases/`.

The compile jobs are skipped when a PR changes nothing the toolchain reads: `src/**`, any `platformio.ini`, `builds/**`, `data/**`, `*.c/*.cc/*.cpp/*.h/*.hpp/*.ino`, or `.github/workflows/**`. A docs-only PR therefore runs only the branch and config checks. A skipped job still counts as a satisfied required check, so a README change merges without waiting for a build. Add the `force-build` label to a PR to run the compile jobs anyway.
