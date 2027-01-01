#!/usr/bin/env python3
"""
cloud_build.py - validate a user's platformio.ini + myoptions.h for a cloud build.

The uploaded platformio.ini is NEVER executed as-is. The output ini is the repo's own
builds/generator/platformio.ini, with only a board section and an env section appended, both
rebuilt from values that pass the checks below. [platformio], [ehradio] and [library] always
come from the template, because extra_scripts and lib_deps in a user file are arbitrary code
execution on the runner.

Usage:
  python builds/cloud_build.py --check                 # audit every builds/<name>/ pair
  python builds/cloud_build.py --self-test             # built-in malicious cases must be rejected
  python builds/cloud_build.py --extract BODY --out DIR  # issue body -> the two files, plus
                                                         # GENERATOR_URL from the Firmware: line
  python builds/cloud_build.py --ini INI --options H --user NAME --out DIR [--suffix N]
                                  [--github-output FILE]
"""

import argparse
import base64
import configparser
import json
import os
import re
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TEMPLATE = ROOT / "builds" / "generator" / "platformio.ini"
PARTITIONS_DIR = ROOT / "builds" / "partitions"
LIBRARIES_DIR = ROOT / "src" / "libraries"


def set_root(path):
    """Point the lookups at another checkout, so this script can be run from the default branch
    against a release tag's tree - the template and partitions must be the ones being built."""
    global ROOT, TEMPLATE, PARTITIONS_DIR, LIBRARIES_DIR
    ROOT = Path(path).resolve()
    TEMPLATE = ROOT / "builds" / "generator" / "platformio.ini"
    PARTITIONS_DIR = ROOT / "builds" / "partitions"
    LIBRARIES_DIR = ROOT / "src" / "libraries"

MAX_CONFIG_BYTES = 64 * 1024
MAX_OPTIONS_BYTES = 64 * 1024

# The board keys the generator can emit, in the order it emits them. Anything outside the
# board*/upload* families is refused rather than silently dropped.
BOARD_KEY_RE = re.compile(r"^(?:board|upload_speed|(?:board|upload|board_build|board_upload)\.[A-Za-z0-9_.]+)$")
BOARD_VALUE_RE = re.compile(r"^[A-Za-z0-9 .,_/+-]{1,120}$")
FLAG_DEFINE_RE = re.compile(r"^-D[A-Za-z_][A-Za-z0-9_]*(?:=.*)?$")
SAFE_FLAGS = {"-mfix-esp32-psram-cache-issue"}
LIB_REF_RE = re.compile(r"^\$\{library\.([A-Za-z0-9_]+)\}$")
FILTER_TOKEN_RE = re.compile(r"^\+<libraries/([A-Za-z0-9_-]+)/\*>$")
ENV_NAME_RE = re.compile(r"^[a-z0-9_]{1,40}$")
MCU_VALUES = {"esp32", "esp32s2", "esp32s3", "esp32c3", "esp32c6", "esp32h2"}

OPTIONS_GUARD = "#ifndef myoptions_h"
OPTIONS_FORBIDDEN = ("#include", "#include_next", "#pragma", "#import")


class ConfigError(Exception):
    """A rejected configuration: `field` is what the issue comment quotes."""

    def __init__(self, field, message):
        super().__init__(f"{field}: {message}")
        self.field = field
        self.message = message


# ---------------------------------------------------------------------------
# Reading
# ---------------------------------------------------------------------------

def read_text(path):
    raw = Path(path).read_bytes()
    text = raw.decode("utf-8-sig", errors="replace").replace("\r\n", "\n").replace("\r", "\n")
    return text


def parse_ini(text, label="platformio.ini"):
    if len(text.encode("utf-8", errors="replace")) > MAX_CONFIG_BYTES:
        raise ConfigError(label, f"larger than {MAX_CONFIG_BYTES // 1024} KB")
    parser = configparser.ConfigParser(
        interpolation=None, strict=True, inline_comment_prefixes=(";",), delimiters=("=",)
    )
    try:
        parser.read_string(text)
    except configparser.Error as exc:
        raise ConfigError(label, f"is not valid INI: {exc}")
    return parser


def section_lines(parser, section):
    """A multi-line option as clean lines; split also splits filters joined on one line."""
    value = parser.get(section, "build_src_filter", fallback="")
    tokens = re.findall(r"\+<[^>]+>|-\*<[^>]+>", value)
    return tokens


# ---------------------------------------------------------------------------
# platformio.ini
# ---------------------------------------------------------------------------

def library_keys(template_parser):
    if not template_parser.has_section("library"):
        return {}
    return {key: template_parser.get("library", key) for key in template_parser.options("library")}


def split_flags(value, field):
    """Validate a build_flags value, returning the extra -D tokens it carries."""
    kept = []
    for line in value.splitlines():
        line = line.strip()
        if not line or line.startswith(";"):
            continue
        if line.startswith("${") and line.endswith("}"):
            continue                     # a ${section.build_flags} reference, checked by the caller
        for token in line.split():
            if FLAG_DEFINE_RE.match(token) or token in SAFE_FLAGS:
                kept.append(token)
            else:
                raise ConfigError(field, f"refuses the build flag '{token}'")
    return kept


def validate_board(parser, name, warnings):
    if not parser.has_section(name):
        raise ConfigError("platformio.ini", f"the board section [{name}] is missing")
    extends = parser.get(name, "extends", fallback="").strip()
    if extends != "ehradio":
        raise ConfigError(f"[{name}]", "must extend ehradio")

    board = {}
    for key in parser.options(name):
        if key in ("extends", "build_flags", "lib_ignore"):
            continue
        if not BOARD_KEY_RE.match(key):
            raise ConfigError(f"[{name}]", f"does not allow the key '{key}'")
        value = parser.get(name, key).strip()
        if not BOARD_VALUE_RE.match(value):
            raise ConfigError(f"[{name}] {key}", f"refuses the value '{value}'")
        board[key] = value

    if "board" not in board:
        raise ConfigError(f"[{name}]", "has no board")
    mcu = board.get("board_build.mcu")
    if mcu is not None and mcu not in MCU_VALUES:
        raise ConfigError(f"[{name}] board_build.mcu", f"'{mcu}' is not a known MCU")

    partitions = board.get("board_build.partitions")
    if partitions:
        normalised = partitions.replace("\\", "/")
        prefix = "builds/partitions/"
        if not normalised.startswith(prefix):
            raise ConfigError(f"[{name}] board_build.partitions", f"must be {prefix}<file>.csv")
        basename = normalised[len(prefix):]
        if "/" in basename or not basename.endswith(".csv") or not (PARTITIONS_DIR / basename).is_file():
            raise ConfigError(f"[{name}] board_build.partitions", f"'{partitions}' is not a partition table we ship")
        board["board_build.partitions"] = normalised
    else:
        warnings.append(f"[{name}] has no board_build.partitions; the release supplies one for this board")

    flags = split_flags(parser.get(name, "build_flags", fallback=""), f"[{name}] build_flags")
    if f"${{{extends}.build_flags}}" not in parser.get(name, "build_flags", fallback=""):
        warnings.append(f"[{name}] build_flags does not chain ${{ehradio.build_flags}}")

    lib_ignore = parser.get(name, "lib_ignore", fallback="").strip()
    return board, flags, lib_ignore


def validate_env(parser, name, board_name, lib_keys, warnings):
    """`name` is the bare env name; the section is env:<name>."""
    section = f"env:{name}"
    label = f"[{section}]"
    extends = parser.get(section, "extends", fallback="").strip()
    if extends != board_name:
        raise ConfigError(label, f"must extend the board section [{board_name}], not '{extends}'")

    for key in parser.options(section):
        if key not in ("extends", "build_flags", "lib_deps", "build_src_filter", "lib_ignore"):
            raise ConfigError(label, f"does not allow the key '{key}'")

    flags_value = parser.get(section, "build_flags", fallback="")
    if f"${{{board_name}.build_flags}}" not in flags_value:
        raise ConfigError(label + " build_flags", f"must chain ${{{board_name}.build_flags}}")
    flags = split_flags(flags_value, label + " build_flags")

    deps_value = parser.get(section, "lib_deps", fallback="")
    if "${ehradio.lib_deps}" not in deps_value:
        raise ConfigError(label + " lib_deps", "must chain ${ehradio.lib_deps}")
    deps = []
    for line in deps_value.splitlines():
        line = line.strip()
        if not line or line.startswith(";"):
            continue
        if line == "${ehradio.lib_deps}":
            continue
        match = LIB_REF_RE.match(line)
        if not match:
            raise ConfigError(label + " lib_deps", f"only ${{library.NAME}} is allowed, not '{line}'")
        if match.group(1) not in lib_keys:
            raise ConfigError(label + " lib_deps", f"'${{library.{match.group(1)}}}' is not a library we ship")
        if line not in deps:
            deps.append(line)

    filters_value = parser.get(section, "build_src_filter", fallback="")
    if "${ehradio.build_src_filter}" not in filters_value:
        raise ConfigError(label + " build_src_filter", "must chain ${ehradio.build_src_filter}")
    filters = []
    for token in section_lines(parser, section):
        if token.startswith("-*<"):
            continue
        match = FILTER_TOKEN_RE.match(token)
        if not match:
            raise ConfigError(label + " build_src_filter", f"refuses '{token}'")
        folder = match.group(1)
        if LIBRARIES_DIR.is_dir() and not (LIBRARIES_DIR / folder).is_dir():
            raise ConfigError(label + " build_src_filter", f"'libraries/{folder}' does not exist")
        if token not in filters:
            filters.append(token)

    lib_ignore = parser.get(section, "lib_ignore", fallback="").strip()
    if lib_ignore and not re.match(r"^[A-Za-z0-9 ._+-]{1,80}$", lib_ignore):
        raise ConfigError(label + " lib_ignore", "refuses that value")

    return {"flags": flags, "deps": deps, "filters": filters, "lib_ignore": lib_ignore}


def render_platformio(board_name, board, board_flags, board_lib_ignore, env_name, env, firmware_name, share_url):
    template = read_text(TEMPLATE)
    text = template.replace("[radio_name]", firmware_name).replace("[url]", share_url)
    text = text.rstrip("\n") + "\n\n"

    text += "; -----------------------------------------------------------------------\n"
    text += f"; Board section rebuilt from the request: [{board_name}]\n"
    text += "; -----------------------------------------------------------------------\n"
    text += f"[{board_name}]\n"
    text += "extends = ehradio\n"
    for key in sorted(board):
        text += f"{key} = {board[key]}\n"
    text += "build_flags =\n  ${ehradio.build_flags}\n"
    for flag in board_flags:
        text += f"  {flag}\n"
    if board_lib_ignore:
        text += f"lib_ignore = {board_lib_ignore}\n"

    text += "\n; -----------------------------------------------------------------------\n"
    text += f"; Environment rebuilt from the request: [{env_name}]\n"
    text += "; -----------------------------------------------------------------------\n"
    text += f"[env:{env_name}]\n"
    text += f"extends = {board_name}\n"
    text += "build_flags =\n"
    text += f"  ${{{board_name}.build_flags}}\n"
    for flag in env["flags"]:
        text += f"  {flag}\n"
    text += "lib_deps =\n  ${ehradio.lib_deps}\n"
    for dep in env["deps"]:
        text += f"  {dep}\n"
    text += "build_src_filter =\n  ${ehradio.build_src_filter}\n"
    for pattern in env["filters"]:
        text += f"  {pattern}\n"
    if env["lib_ignore"]:
        text += f"lib_ignore = {env['lib_ignore']}\n"
    return text


def parse_with_template(text):
    parser = parse_ini(text)
    template_parser = parse_ini(read_text(TEMPLATE), "builds/generator/platformio.ini")
    return parser, template_parser, library_keys(template_parser)


def env_names_of(parser):
    return [s.split(":", 1)[1] for s in parser.sections() if s.startswith("env:")]


def reject_foreign_sections(parser, env_names, board_names):
    allowed = {"platformio", "ehradio", "library", *board_names, *(f"env:{n}" for n in env_names)}
    for section in parser.sections():
        if section not in allowed:
            raise ConfigError(f"[{section}]", "is not allowed; a cloud build carries one board and one env")


def report_ignored_sections(parser, template_parser, warnings):
    for section in ("platformio", "ehradio", "library"):
        if parser.has_section(section) and template_parser.has_section(section):
            if dict(parser.items(section)) != dict(template_parser.items(section)):
                warnings.append(f"your [{section}] section was ignored; the release's own is used")


def analyse_env(parser, libs, env_name, warnings):
    if not ENV_NAME_RE.match(env_name):
        raise ConfigError("[env:...]", f"'{env_name}' is not a safe environment name")
    board_name = parser.get(f"env:{env_name}", "extends", fallback="").strip()
    if not board_name:
        raise ConfigError(f"[env:{env_name}]", "has no extends")
    board, board_flags, board_lib_ignore = validate_board(parser, board_name, warnings)
    env = validate_env(parser, env_name, board_name, libs, warnings)
    wants = f"-d{env_name}"
    if not any(flag.lower() == wants for flag in env["flags"]):
        warnings.append(f"[env:{env_name}] does not define -D{env_name}; added")
        env["flags"].insert(0, f"-D{env_name}")
    info = {
        "env": env_name,
        "board_env": board_name,
        "board": board.get("board", ""),
        "mcu": board.get("board_build.mcu", ""),
        "partitions": board.get("board_build.partitions", ""),
        "flash_size": board.get("board_upload.flash_size", ""),
    }
    return board, board_flags, board_lib_ignore, env, info


def analyse_all(text, warnings):
    """Audit a file with any number of envs; used by --check."""
    parser, template_parser, libs = parse_with_template(text)
    env_names = env_names_of(parser)
    if not env_names:
        raise ConfigError("platformio.ini", "has no [env:...] section")
    board_names = [parser.get(f"env:{n}", "extends", fallback="").strip() for n in env_names]
    reject_foreign_sections(parser, env_names, [b for b in board_names if b])
    report_ignored_sections(parser, template_parser, warnings)
    return [analyse_env(parser, libs, name, warnings) for name in env_names]


def sanitize_platformio(text, warnings, source=""):
    """Return (normalized_ini, info) for the single env a cloud build carries.

    `source` is what the generated header says the configuration came from: the issue, for a cloud
    build. Anything else would be a pointer to a page that does not hold it.
    """
    parser, template_parser, libs = parse_with_template(text)
    env_names = env_names_of(parser)
    if len(env_names) != 1:
        raise ConfigError("platformio.ini", f"needs exactly one [env:...] section, found {len(env_names)}")
    env_name = env_names[0]
    board_name = parser.get(f"env:{env_name}", "extends", fallback="").strip()
    reject_foreign_sections(parser, env_names, [board_name] if board_name else [])
    report_ignored_sections(parser, template_parser, warnings)
    board, board_flags, board_lib_ignore, env, info = analyse_env(parser, libs, env_name, warnings)
    normalized = render_platformio(
        board_name, board, board_flags, board_lib_ignore, env_name, env, env_name,
        source or "https://trip5.github.io/ehRadio/myoptions/generator.html",
    )
    return normalized, info


# ---------------------------------------------------------------------------
# myoptions.h
# ---------------------------------------------------------------------------

# A cloud build has no OTA updater: options.h #errors on ENABLE_OTA_UPDATES without FIRMWARE, so the
# pair is dropped together and FIRMWARE_NAME carries the build name instead. The old name is stripped too.
STRIPPED_DEFINES = re.compile(r"^\s*#\s*define\s+(FIRMWARE|ENABLE_OTA_UPDATES|ENABLE_UPDATER)\b")


def sanitize_options(text, warnings, strip=True):
    if len(text.encode("utf-8", errors="replace")) > MAX_OPTIONS_BYTES:
        raise ConfigError("myoptions.h", f"larger than {MAX_OPTIONS_BYTES // 1024} KB")
    if OPTIONS_GUARD not in text:
        raise ConfigError("myoptions.h", f"is not the file the generator produces (no '{OPTIONS_GUARD}')")
    lowered = text.lower()
    for token in OPTIONS_FORBIDDEN:
        if re.search(rf"^\s*{re.escape(token)}\b", lowered, re.MULTILINE):
            raise ConfigError("myoptions.h", f"is not allowed to use {token}")

    if not strip:
        return text
    kept, removed = [], []
    for line in text.split("\n"):
        match = STRIPPED_DEFINES.match(line)
        if match:
            if match.group(1) not in removed:
                removed.append(match.group(1))
            continue
        kept.append(line)
    if removed:
        warnings.append(f"dropped #define {', #define '.join(removed)} - a cloud build has no online updater")
    return "\n".join(kept)


def asset_name_for(user, env_name, suffix=None):
    safe_user = re.sub(r"[^A-Za-z0-9._-]+", "_", user or "user").strip("._-") or "user"
    safe_user = safe_user[:40]
    name = f"{safe_user}_{env_name}"
    if suffix:
        name = f"{name}_{suffix}"
    return f"{name}.bin"


PARTITION_ROW = re.compile(
    r"^\s*(?P<name>[A-Za-z0-9_]+)\s*,\s*(?P<type>[a-z]+)\s*,\s*(?P<sub>[a-z0-9_]+)\s*,"
    r"\s*(?P<offset>0x[0-9A-Fa-f]+|\d+)\s*,")


def flash_offsets(info):
    """Where each image goes, from the tag's partition table and the chip family. They travel in
    the flasher link, so a custom build needs no manifest and no JSON to be written."""
    app = 0x10000
    partition_csv = info.get("partitions") or ""
    path = ROOT / partition_csv if partition_csv else None
    if path and path.is_file():
        for line in read_text(path).splitlines():
            match = PARTITION_ROW.match(line)
            if match and match.group("name") in ("app0", "app"):
                app = int(match.group("offset"), 0)
                break
    boot = 0x0 if info.get("mcu") == "esp32s3" else 0x1000
    return {"app": f"0x{app:x}", "boot": f"0x{boot:x}", "part": "0x8000"}


# ---------------------------------------------------------------------------
# Issue body -> the two files
# ---------------------------------------------------------------------------

# GitHub refuses .h and .ini uploads, so the files travel as text between these marks.
BLOCKS = {
    "myoptions.h": ("MYOPTIONS_H_START/", "/MYOPTIONS_H_END"),
    "platformio.ini": ("PLATFORMIO_INI_START/", "/PLATFORMIO_INI_END"),
}

# A compressed block is one line of base64url and nothing else. No source file can look like that,
# so the marks stay as they are and the content alone says which of the two forms arrived.
COMPRESSED_RE = re.compile(r"[A-Za-z0-9_-]{40,}\Z")


def decode_block(name, text):
    """The file text, whether it arrived as source or as the page's deflate + base64url."""
    stripped = text.strip()
    if not COMPRESSED_RE.match(stripped):
        return text
    try:
        raw = base64.urlsafe_b64decode(stripped + "=" * (-len(stripped) % 4))
        out = zlib.decompressobj(-15).decompress(raw, MAX_CONFIG_BYTES + 1)
    except (ValueError, zlib.error) as exc:
        raise ConfigError(name, f"is neither source text nor a compressed block ({exc})")
    if len(out) > MAX_CONFIG_BYTES:
        raise ConfigError(name, f"unpacks to more than {MAX_CONFIG_BYTES // 1024} KB")
    try:
        return out.decode("utf-8")
    except UnicodeDecodeError:
        raise ConfigError(name, "is a compressed block that is not UTF-8 text")


def extract_blocks(body):
    found, missing = {}, []
    for name, (start, end) in BLOCKS.items():
        match = re.search(re.escape(start) + r"(.*?)" + re.escape(end), body, re.S)
        if not match:
            missing.append(f"{name} ({start} ... {end})")
            continue
        found[name] = match.group(1).strip("\n") + "\n"
    return found, missing


# The configuration link rides on the body's first line, never in the compact myoptions.h: a
# 2 KB link in the request would eat the CLOUD_BUILD_MAX_URL budget. It goes into the built
# firmware as GENERATOR_URL, which the device shows as its own Generator Link.
FIRMWARE_LINE_RE = re.compile(r"^Firmware:\s*(\S+)\s*$", re.MULTILINE)
GENERATOR_LINK_RE = re.compile(r"^https?://[A-Za-z0-9._~:/?#@!$&'()*+,;=%\[\]-]{1,4096}$")
GENERATOR_DEFINE_RE = re.compile(r"^([ \t]*)#[ \t]*define[ \t]+GENERATOR_URL\b[^\r\n]*", re.MULTILINE)


def generator_link_of(body):
    """The link on the body's Firmware: line, or '' when it is absent or not a plain URL."""
    match = FIRMWARE_LINE_RE.search(body or "")
    if not match:
        return ""
    link = match.group(1)
    return link if GENERATOR_LINK_RE.match(link) else ""


def _generator_anchor(lines):
    """Where the define goes: under FIRMWARE_NAME, else under the include guard."""
    for prefix in ("#define FIRMWARE_NAME", "#define myoptions_h"):
        for index, line in enumerate(lines):
            if line.lstrip().startswith(prefix):
                return index
    return None


def inject_generator_url(text, link):
    """Put `#define GENERATOR_URL "<link>"` into a myoptions.h, in place where one already exists.

    The generator writes one define per environment, so a multi-environment config has every
    existing line rewritten where it stands (indentation kept) - collapsing them to a single line
    under the first FIRMWARE_NAME would leave environments 2..N building without the link.
    """
    if not link:
        return text
    define = f'#define GENERATOR_URL "{link}"'
    if GENERATOR_DEFINE_RE.search(text):
        return GENERATOR_DEFINE_RE.sub(lambda match: match.group(1) + define, text)
    lines = text.splitlines(keepends=True)
    anchor = _generator_anchor(lines)
    if anchor is None:
        return text
    if not lines[anchor].endswith("\n"):
        lines[anchor] += "\n"
    lines.insert(anchor + 1, define + "\n")
    return "".join(lines)


def cmd_extract(args):
    body = read_text(args.extract)
    found, missing = extract_blocks(body)
    if missing:
        raise ConfigError("the issue body", "has no block for " + "; ".join(missing))
    link = generator_link_of(body)
    if not link and FIRMWARE_LINE_RE.search(body):
        print("warning: the Firmware: line carries no usable URL; GENERATOR_URL is not injected")
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    sizes = {}
    for name, text in found.items():
        decoded = decode_block(name, text)
        if name == "myoptions.h":
            decoded = inject_generator_url(decoded, link)
        (out / name).write_text(decoded, encoding="utf-8", newline="\n")
        sizes[name] = {"sent": len(text.strip()), "decoded": len(decoded)}
    print(json.dumps(sizes))
    return 0


# ---------------------------------------------------------------------------
# Modes
# ---------------------------------------------------------------------------

CONTRIBUTOR_SKIP = {"releases", "generator"}


def cmd_check():
    failures = 0
    pairs = sorted(p.parent for p in (ROOT / "builds").glob("*/platformio.ini")
                   if p.parent.name not in CONTRIBUTOR_SKIP)
    for folder in pairs:
        options = folder / "myoptions.h"
        warnings = []
        try:
            if not options.is_file():
                raise ConfigError("myoptions.h", "is missing")
            analysed = analyse_all(read_text(folder / "platformio.ini"), warnings)
            sanitize_options(read_text(options), warnings, strip=False)
            envs = ", ".join(entry[4]["env"] for entry in analysed)
            boards = ", ".join(sorted({entry[4]["board_env"] for entry in analysed}))
            print(f"OK    {folder.name:<16} envs={envs}  board={boards}")
            for warning in warnings:
                print(f"      warn: {warning}")
        except ConfigError as exc:
            failures += 1
            print(f"ERROR {folder.name:<16} {exc.field}: {exc.message}")
    print(f"\n{len(pairs) - failures} passed, {failures} failed")
    return 1 if failures else 0


def cmd_self_test():
    template = read_text(TEMPLATE)
    good_board = (
        "\n[esp32_s3_n16r8]\nextends = ehradio\nboard = esp32-s3-devkitc-1\n"
        "board_build.mcu = esp32s3\nboard_build.partitions = builds/partitions/default_16MB.csv\n"
        "board_upload.flash_size = 16MB\nboard_upload.maximum_size = 16777216\n"
        "build_flags =\n  ${ehradio.build_flags}\n  -DBOARD_HAS_PSRAM\n"
    )

    def ini(env_body, board_body=good_board):
        return template + board_body + env_body

    good_env = (
        "\n[env:mine]\nextends = esp32_s3_n16r8\nbuild_flags =\n  ${esp32_s3_n16r8.build_flags}\n  -Dmine\n"
        "lib_deps =\n  ${ehradio.lib_deps}\n  ${library.onebutton}\n"
        "build_src_filter =\n  ${ehradio.build_src_filter}\n  +<libraries/I2S_Audio/*>\n"
    )

    cases = [
        ("baseline accepted", ini(good_env), True),
        ("extra_scripts in env", ini(good_env.replace("lib_deps =", "extra_scripts = pre:evil.py\nlib_deps =")), False),
        ("remote lib_deps", ini(good_env.replace("${library.onebutton}", "https://github.com/x/y.git")), False),
        ("unknown library", ini(good_env.replace("${library.onebutton}", "${library.nothing}")), False),
        ("partitions outside repo", ini(good_env, good_board.replace("default_16MB.csv", "../evil.csv")), False),
        ("file plugin flag", ini(good_env.replace("-Dmine", "-fplugin=/tmp/x.so")), False),
        ("shell flag", ini(good_env.replace("-Dmine", "-Dmine\n  -include /etc/passwd")), False),
        ("second env", ini(good_env + good_env.replace("env:mine", "env:other")), False),
        ("traversal filter", ini(good_env.replace("+<libraries/I2S_Audio/*>", "+<libraries/../../etc/*>")), False),
    ]

    bad_options = [
        ("header include", '#ifndef myoptions_h\n#define myoptions_h\n#include "x.h"\n#endif\n', False),
        ("header pragma", '#ifndef myoptions_h\n#define myoptions_h\n#pragma once\n#endif\n', False),
        ("no guard", '#define FIRMWARE "a.bin"\n', False),
        ("correct file", '#ifndef myoptions_h\n#define myoptions_h\n#define FIRMWARE "old.bin"\n#endif\n', True),
    ]

    failures = 0
    for label, text, should_pass in cases:
        try:
            sanitize_platformio(text, [])
            outcome = True
        except ConfigError as exc:
            outcome = False
            reason = f"{exc.field}: {exc.message}"
        if outcome != should_pass:
            failures += 1
            print(f"FAIL  {label}: expected {'pass' if should_pass else 'reject'}")
        else:
            print(f"ok    {label}{'' if outcome else '  (' + reason + ')'}")

    for label, text, should_pass in bad_options:
        try:
            sanitize_options(text, [])
            outcome = True
        except ConfigError as exc:
            outcome = False
            reason = f"{exc.field}: {exc.message}"
        if outcome != should_pass:
            failures += 1
            print(f"FAIL  {label}: expected {'pass' if should_pass else 'reject'}")
        else:
            print(f"ok    {label}{'' if outcome else '  (' + reason + ')'}")

    offsets = flash_offsets({"partitions": "builds/partitions/default_16MB.csv", "mcu": "esp32s3"})
    if offsets != {"app": "0x10000", "boot": "0x0", "part": "0x8000"}:
        failures += 1
        print(f"FAIL  offsets for a 16MB S3 board: {offsets}")
    elif flash_offsets({"partitions": "", "mcu": "esp32"})["boot"] != "0x1000":
        failures += 1
        print("FAIL  a plain ESP32 bootloader sits at 0x1000")
    else:
        print("ok    flash offsets follow the partition table and the chip family")

    stripped = sanitize_options(
        '#ifndef myoptions_h\n#define myoptions_h\n#define FIRMWARE "a.bin" // "x", "y"\n'
        '#define GENERATOR_URL "https://x/y"\n'
        '#define ENABLE_OTA_UPDATES // enables online updates\n#define ENABLE_UPDATER\n'
        '#define FIRMWARE_NAME "a"\n#endif\n', [])
    if re.search(r"#\s*define\s+ENABLE_OTA_UPDATES", stripped) or \
            re.search(r"#\s*define\s+ENABLE_UPDATER\b", stripped) or \
            re.search(r"#\s*define\s+FIRMWARE\b", stripped) or "FIRMWARE_NAME" not in stripped or \
            "GENERATOR_URL" not in stripped:
        failures += 1
        print("FAIL  upstream defines are dropped, GENERATOR_URL and FIRMWARE_NAME kept")
    else:
        print("ok    upstream defines are dropped, GENERATOR_URL and FIRMWARE_NAME kept")

    # The configuration link comes from the body's Firmware: line and nowhere else.
    link_cases = [
        ("link read from the Firmware: line",
         generator_link_of("Firmware: https://trip5.github.io/ehRadio/myoptions/generator.html#~x\n"),
         "https://trip5.github.io/ehRadio/myoptions/generator.html#~x"),
        ("no Firmware: line means no link", generator_link_of("just text\n"), ""),
        ("a quote in the link is refused", generator_link_of('Firmware: https://x/"\n'), ""),
        ("a non-URL is refused", generator_link_of("Firmware: not-a-url\n"), ""),
    ]
    for label, got, want in link_cases:
        if got != want:
            failures += 1
            print(f"FAIL  {label}: got {got!r}")

    sample_options = ('#ifndef myoptions_h\n#define myoptions_h\n#define FIRMWARE_NAME "a"\n'
                      '#define ENABLE_OTA_UPDATES\n#endif\n')
    link = "https://trip5.github.io/ehRadio/myoptions/generator.html#~abc"
    want = ('#ifndef myoptions_h\n#define myoptions_h\n#define FIRMWARE_NAME "a"\n'
            f'#define GENERATOR_URL "{link}"\n#define ENABLE_OTA_UPDATES\n#endif\n')
    injected = inject_generator_url(sample_options, link)
    if injected != want:
        failures += 1
        print(f"FAIL  the link is injected under FIRMWARE_NAME: {injected!r}")
    elif inject_generator_url(sample_options, "") != sample_options:
        failures += 1
        print("FAIL  no link leaves myoptions.h alone")
    elif '#define myoptions_h\n#define GENERATOR_URL "https://x/y"\n' not in \
            inject_generator_url('#ifndef myoptions_h\n#define myoptions_h\n#endif\n', "https://x/y"):
        failures += 1
        print("FAIL  the include guard anchors the define when there is no FIRMWARE_NAME")
    else:
        print("ok    GENERATOR_URL follows the Firmware: line, or the guard, or nothing")

    multi_env = ('#ifndef myoptions_h\n#define myoptions_h\n'
                 '#if defined(A)\n  #define FIRMWARE_NAME "a"\n  #define GENERATOR_URL "https://old/a"\n#endif\n'
                 '#if defined(B)\n  #define FIRMWARE_NAME "b"\n  #define GENERATOR_URL "https://old/b"\n#endif\n'
                 '#endif\n')
    want_multi = (multi_env.replace('"https://old/a"', f'"{link}"')
                          .replace('"https://old/b"', f'"{link}"'))
    if inject_generator_url(multi_env, link) != want_multi:
        failures += 1
        print(f"FAIL  each environment's GENERATOR_URL is replaced in place: "
              f"{inject_generator_url(multi_env, link)!r}")
    else:
        print("ok    a multi-environment config keeps one GENERATOR_URL per environment")

    # The generated header says where the configuration came from; a build page link was wrong once
    # that page was removed, so the contract is that the caller's source wins.
    rendered, _ = sanitize_platformio(ini(good_env), [], "https://github.com/o/r/issues/7")
    if "https://github.com/o/r/issues/7" not in rendered:
        failures += 1
        print("FAIL  the ini header names the source")
    else:
        print("ok    the ini header names the source")

    # The page sends deflate-raw in base64url; the marks are shared, so this pair is the contract.
    def pack(text):
        stream = zlib.compressobj(9, zlib.DEFLATED, -15)
        return base64.urlsafe_b64encode(stream.compress(text.encode()) + stream.flush()).decode().rstrip("=")

    sample = '#ifndef myoptions_h\n#define myoptions_h\n#define FIRMWARE_NAME "a"\n#endif\n'
    blocked = [
        ("compressed block round-trips", lambda: decode_block("myoptions.h", pack(sample)) == sample, True),
        ("plain text is left alone", lambda: decode_block("myoptions.h", sample) == sample, True),
        ("a blob that is not deflate", lambda: decode_block("myoptions.h", "A" * 60), False),
        ("a blob that unpacks too far",
         lambda: decode_block("myoptions.h", pack("x" * (MAX_CONFIG_BYTES + 10))), False),
    ]
    for label, action, should_work in blocked:
        try:
            action()
            outcome = True
        except ConfigError as exc:
            outcome = False
            reason = f"{exc.field}: {exc.message}"
        if outcome != should_work:
            failures += 1
            print(f"FAIL  {label}: expected {'pass' if should_work else 'reject'}")
        else:
            print(f"ok    {label}{'' if outcome else '  (' + reason + ')'}")

    print(f"\nself test: {'failed' if failures else 'passed'}")
    return 1 if failures else 0


def cmd_build(args):
    warnings = []
    # The header points at where this configuration lives: the issue, which is the whole input.
    repo = os.environ.get("GITHUB_REPOSITORY", "trip5/ehRadio")
    source = f"https://github.com/{repo}/issues/{args.suffix}" if args.suffix else ""
    normalized, info = sanitize_platformio(read_text(args.ini), warnings, source)
    asset = args.asset or asset_name_for(args.user, info["env"], args.suffix)
    if not re.match(r"^[A-Za-z0-9._-]{1,80}\.bin$", asset):
        raise ConfigError("asset name", f"'{asset}' is not a safe file name")
    options = sanitize_options(read_text(args.options), warnings)

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / "platformio.ini").write_text(normalized, encoding="utf-8", newline="\n")
    (out / "myoptions.h").write_text(options, encoding="utf-8", newline="\n")

    summary = dict(info, asset=asset, warnings=warnings, **flash_offsets(info))
    print(json.dumps(summary, indent=2))
    if args.github_output:
        with open(args.github_output, "a", encoding="utf-8") as handle:
            for key in ("env", "board_env", "board", "mcu", "partitions", "flash_size",
                        "asset", "app", "boot", "part"):
                handle.write(f"{key}={summary[key]}\n")
    return 0


def write_reason(args, text):
    """One clean line for the issue reply. The workflow reads this before falling back to the log,
    so a crash or a multi-line output cannot leave the reply with nothing in it."""
    path = getattr(args, "reason", None)
    if path:
        Path(path).write_text(text.strip() + "\n", encoding="utf-8")


def main(argv=None):
    parser = argparse.ArgumentParser(description="Validate configs for an ehRadio cloud build.")
    parser.add_argument("--check", action="store_true", help="audit every builds/<name>/ pair")
    parser.add_argument("--self-test", action="store_true", help="run the built-in rejection cases")
    parser.add_argument("--extract", default=None, metavar="BODY_FILE",
                        help="write the two files out of an issue body")
    parser.add_argument("--ini")
    parser.add_argument("--options")
    parser.add_argument("--user", default="user")
    parser.add_argument("--suffix", default=None, help="issue number, to keep asset names unique")
    parser.add_argument("--asset", default=None, help="exact asset name to use")
    parser.add_argument("--out", default=".")
    parser.add_argument("--root", default=None, help="repo root the template and folders come from")
    parser.add_argument("--reason", default=None, help="write a one-line failure reason to this file")
    parser.add_argument("--github-output")
    args = parser.parse_args(argv)

    try:
        if args.root:
            set_root(args.root)
        if args.check:
            return cmd_check()
        if args.self_test:
            return cmd_self_test()
        if args.extract:
            return cmd_extract(args)
        if args.ini and args.options:
            return cmd_build(args)
    except ConfigError as exc:
        write_reason(args, f"{exc.field}: {exc.message}")
        print(f"REJECTED {exc.field}: {exc.message}", file=sys.stderr)
        return 2
    except Exception as exc:   # a bug here, not a bad upload: the log keeps the traceback
        write_reason(args, f"the validator failed unexpectedly ({type(exc).__name__}): {exc}")
        raise
    parser.print_help()
    return 2


if __name__ == "__main__":
    sys.exit(main())
