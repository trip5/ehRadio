# Stages data/ into .pio/fsdata/<env>/ so the LittleFS image is packed from a copy.
# www files are gzipped with mtime=0, so the compressed entries repeat byte-for-byte on one toolchain.
Import("env")
import gzip
import os
import shutil
from pathlib import Path

from SCons.Script import COMMAND_LINE_TARGETS

FILESYSTEM_TARGETS = {"buildfs", "uploadfs"}
UNCOMPRESSED = set()              # no www file ships plain: every one is gzipped into the image
PLAIN_DIRS = set()                # subdirs of www kept plain (gzip+subdir edge cases)
STAMP = 315532800                 # 1980-01-01 UTC; mklittlefs records mtimes, so fix them


def stage(src_root, dst_root):
    """Copy data/ to the staging root, gzipping www files on the way."""
    shutil.rmtree(dst_root, ignore_errors=True)
    dst_root.mkdir(parents=True, exist_ok=True)
    if not src_root.exists():
        print(f"[fsdata] {src_root} does not exist - the image will be empty")
        return 0

    files = {path.relative_to(src_root) for path in src_root.rglob("*") if path.is_file()}
    compressed = 0
    for src in sorted(src_root.rglob("*")):
        if not src.is_file():
            continue
        rel = src.relative_to(src_root)
        # A leftover .gz beats a newer source unless it is dropped here.
        if src.name.endswith(".gz") and Path(str(rel)[:-3]) in files:
            print(f"  [skip] {rel.as_posix()} (stale twin)")
            continue
        plain = (
            rel.parts[0] != "www"
            or src.name in UNCOMPRESSED
            or src.name.endswith(".gz")
            or any(part in PLAIN_DIRS for part in rel.parts[:-1])
        )
        dst = dst_root / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if plain:
            shutil.copy2(src, dst)
            continue
        with open(src, "rb") as fin, open(dst.with_name(dst.name + ".gz"), "wb") as out:
            with gzip.GzipFile(filename="", mode="wb", fileobj=out, compresslevel=9, mtime=0) as gz:
                shutil.copyfileobj(fin, gz)
        gz_path = dst.with_name(dst.name + ".gz")
        size_in, size_out = src.stat().st_size, gz_path.stat().st_size
        saved = 100 * (1 - size_out / size_in) if size_in else 0
        print(f"  + {rel.as_posix()} -> {gz_path.name} ({size_in:,} -> {size_out:,} bytes, {saved:.0f}%)")
        compressed += 1
    return compressed


def stamp_times(root):
    """Give every staged entry one timestamp: mklittlefs stores mtimes in the image."""
    for path in sorted(root.rglob("*"), reverse=True) + [root]:
        os.utime(path, (STAMP, STAMP))


# An image is packed whenever any filesystem target is requested, so stage for each of them.
if any(target in FILESYSTEM_TARGETS for target in COMMAND_LINE_TARGETS):
    project_dir = Path(env.subst("$PROJECT_DIR"))
    staging = project_dir / ".pio" / "fsdata" / env.subst("$PIOENV")

    print(f"\n[fsdata] staging data/ -> {staging}")
    compressed = stage(project_dir / "data", staging)
    stamp_times(staging)
    print(f"[fsdata] {compressed} www file(s) gzipped")

    env.Replace(PROJECT_DATA_DIR=str(staging))

    image = Path(env.subst("$BUILD_DIR")) / "littlefs.bin"
    if image.exists():
        image.unlink()
        print(f"[fsdata] removed cached {image.name} to force a repack")
