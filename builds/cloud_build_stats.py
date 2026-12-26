#!/usr/bin/env python3
"""Count successful cloud-build requests and draw cloud-builds.png for the Pages site."""

import argparse
import datetime as dt
import json
import os
import pathlib
import sys
import tempfile
import urllib.parse
import urllib.request

LABEL_REQUEST = "firmware request"
LABEL_INVALID = "invalid"
START = dt.datetime(2026, 12, 3, tzinfo=dt.timezone.utc)
LAST_YEAR_FROM = dt.datetime(2027, 12, 3, tzinfo=dt.timezone.utc)   # after December 2, 2027
API = "https://api.github.com"

SANS = [
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    "C:/Windows/Fonts/segoeui.ttf",
    "C:/Windows/Fonts/arial.ttf",
]
SANS_BOLD = [
    "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    "C:/Windows/Fonts/segoeuib.ttf",
    "C:/Windows/Fonts/arialbd.ttf",
]


def parse_time(value):
    text = str(value or "").strip()
    if not text:
        raise ValueError("empty timestamp")
    if text.endswith("Z"):
        text = text[:-1] + "+00:00"
    stamp = dt.datetime.fromisoformat(text)
    if stamp.tzinfo is None:
        stamp = stamp.replace(tzinfo=dt.timezone.utc)
    return stamp.astimezone(dt.timezone.utc)


def issue_label_names(issue):
    names = set()
    for label in issue.get("labels") or []:
        name = label.get("name") if isinstance(label, dict) else str(label)
        if name:
            names.add(name.strip().lower())
    return names


def counted_issue(issue):
    """A non-PR issue tagged firmware request that is not tagged invalid."""
    if issue.get("pull_request"):
        return False
    labels = issue_label_names(issue)
    return LABEL_REQUEST in labels and LABEL_INVALID not in labels


def count_windows(issues, now):
    counts = {"7": 0, "28": 0, "year": 0, "since": 0}
    cutoffs = {
        "7": now - dt.timedelta(days=7),
        "28": now - dt.timedelta(days=28),
        "year": now - dt.timedelta(days=365),
    }
    for issue in issues:
        if not counted_issue(issue):
            continue
        try:
            created = parse_time(issue.get("created_at"))
        except ValueError:
            continue
        for key, cutoff in cutoffs.items():
            if created >= cutoff:
                counts[key] += 1
        if created >= START:
            counts["since"] += 1
    return counts


def stats_lines(counts, now):
    lines = [
        "Builds requested and built:",
        f"    - in the last 7 days: {counts['7']}",
        f"    - in the last 28 days: {counts['28']}",
    ]
    if now >= LAST_YEAR_FROM:
        lines.append(f"    - in the last year: {counts['year']}")
    lines.append(f"    - since December 3, 2026: {counts['since']}")
    return lines


def fetch_issues(repo, token, api_base=API):
    issues = []
    label = urllib.parse.quote(LABEL_REQUEST)
    page = 1
    while True:
        url = (f"{api_base}/repos/{repo}/issues?state=all&labels={label}"
               f"&per_page=100&page={page}")
        request = urllib.request.Request(url, headers={
            "Accept": "application/vnd.github+json",
            "Authorization": f"Bearer {token}",
            "User-Agent": "ehradio-cloud-build-stats",
            "X-GitHub-Api-Version": "2022-11-28",
        })
        with urllib.request.urlopen(request, timeout=30) as response:
            batch = json.load(response)
        if not isinstance(batch, list):
            raise RuntimeError("issues API returned a non-list response")
        issues.extend(batch)
        if len(batch) < 100 or page >= 100:
            return issues
        page += 1


def load_font(size, bold=False):
    from PIL import ImageFont
    for path in (SANS_BOLD if bold else SANS):
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            continue
    try:
        return ImageFont.load_default(size=size)
    except TypeError:
        return ImageFont.load_default()


def render_png(lines, out_path):
    from PIL import Image, ImageDraw

    heading_font = load_font(30, bold=True)
    body_font = load_font(23)
    pad = 28
    bar = 8
    heading_gap = 14
    line_gap = 8
    bg = "#0e1116"
    accent = "#C80C02"
    heading_color = "#ffffff"
    body_color = "#d6d6de"

    rows = []
    for index, text in enumerate(lines):
        font = heading_font if index == 0 else body_font
        bbox = font.getbbox(text)
        rows.append((text, font, bbox[2] - bbox[0], bbox[3] - bbox[1], bbox[1]))

    content_width = max(row[2] for row in rows)
    width = max(440, content_width + bar + pad * 2)
    height = pad
    for index, row in enumerate(rows):
        height += row[3]
        if index < len(rows) - 1:
            height += heading_gap if index == 0 else line_gap
    height += pad

    image = Image.new("RGB", (width, height), bg)
    draw = ImageDraw.Draw(image)
    draw.rectangle([0, 0, bar - 1, height], fill=accent)
    y = pad
    for index, (text, font, _tw, th, top) in enumerate(rows):
        color = heading_color if index == 0 else body_color
        draw.text((bar + pad, y - top), text, font=font, fill=color)
        y += th
        if index < len(rows) - 1:
            y += heading_gap if index == 0 else line_gap

    out = pathlib.Path(out_path)
    out.parent.mkdir(parents=True, exist_ok=True)
    tmp = out.with_name(out.name + ".tmp")
    image.save(tmp, format="PNG")
    os.replace(tmp, out)
    return width, height


def self_test():
    failures = []

    def check(name, ok, detail=""):
        print(("ok    " if ok else "FAIL  ") + name + ("" if ok else f"  ({detail})"))
        if not ok:
            failures.append(name)

    now = dt.datetime(2028, 1, 15, 12, 0, tzinfo=dt.timezone.utc)

    def issue(created, labels, **extra):
        item = {"created_at": created, "labels": [{"name": name} for name in labels]}
        item.update(extra)
        return item

    fixture = [
        issue("2028-01-14T12:00:00Z", ["firmware request"]),
        issue("2027-12-20T12:00:00Z", ["firmware request"]),
        issue("2027-11-01T12:00:00Z", ["firmware request"]),
        issue("2026-12-05T12:00:00Z", ["firmware request"]),
        issue("2026-12-01T12:00:00Z", ["firmware request"]),
        issue("2028-01-13T12:00:00Z", ["firmware request", "invalid"]),
        issue("2028-01-12T12:00:00Z", ["firmware request"], pull_request={"url": "x"}),
        issue("2028-01-11T12:00:00Z", ["invalid"]),
        issue("2028-01-10T12:00:00Z", ["firmware request", "question"]),
        issue("2028-01-09T12:00:00Z", ["Firmware Request"]),
    ]
    counts = count_windows(fixture, now)
    check("fixture counts", counts == {"7": 3, "28": 4, "year": 5, "since": 6}, counts)

    lines = stats_lines(counts, now)
    expected = [
        "Builds requested and built:",
        "    - in the last 7 days: 3",
        "    - in the last 28 days: 4",
        "    - in the last year: 5",
        "    - since December 3, 2026: 6",
    ]
    check("lines include last year on 2028-01-15", lines == expected, lines)

    before = stats_lines({"7": 0, "28": 0, "year": 0, "since": 0},
                         dt.datetime(2027, 12, 2, 23, 59, 59, tzinfo=dt.timezone.utc))
    check("last-year line hidden before Dec 3, 2027",
          not any("last year" in line for line in before), before)
    edge = stats_lines({"7": 0, "28": 0, "year": 0, "since": 0},
                       dt.datetime(2027, 12, 3, 0, 0, 0, tzinfo=dt.timezone.utc))
    check("last-year line shown on Dec 3, 2027", any("last year" in line for line in edge), edge)

    try:
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp) / "cloud-builds.png"
            size = render_png(lines, out)
            data = out.read_bytes()
            check("png signature", data[:8] == b"\x89PNG\r\n\x1a\n", data[:8])
            from PIL import Image
            with Image.open(out) as image:
                check("png opens with the rendered size", image.size == size, (image.size, size))
            check("no temp file left behind", not (pathlib.Path(tmp) / "cloud-builds.png.tmp").exists())
    except Exception as exc:
        check("png render", False, exc)

    if failures:
        print(f"self test: {len(failures)} failed", file=sys.stderr)
        return 1
    print("self test: passed")
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo", default=os.environ.get("GITHUB_REPOSITORY", ""),
                        help="GitHub repository owner/name (defaults to GITHUB_REPOSITORY)")
    parser.add_argument("--out", default="docs/cloud-builds.png",
                        help="PNG path to write")
    parser.add_argument("--now", default="",
                        help="UTC timestamp for the windows (for tests)")
    parser.add_argument("--issues-json", default="",
                        help="Read an issues JSON fixture instead of the API")
    parser.add_argument("--self-test", action="store_true",
                        help="Run the built-in count and rendering checks")
    args = parser.parse_args(argv)

    if args.self_test:
        return self_test()

    now = parse_time(args.now) if args.now else dt.datetime.now(dt.timezone.utc)
    if args.issues_json:
        try:
            issues = json.loads(pathlib.Path(args.issues_json).read_text(encoding="utf-8"))
        except Exception as exc:
            print(f"error: could not read issues fixture: {exc}", file=sys.stderr)
            return 1
    else:
        token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN") or ""
        if not token:
            print("error: GH_TOKEN or GITHUB_TOKEN is required", file=sys.stderr)
            return 2
        if not args.repo:
            print("error: --repo or GITHUB_REPOSITORY is required", file=sys.stderr)
            return 2
        try:
            issues = fetch_issues(args.repo, token)
        except Exception as exc:
            print(f"error: could not fetch issues: {exc}", file=sys.stderr)
            return 1

    counts = count_windows(issues, now)
    lines = stats_lines(counts, now)
    try:
        size = render_png(lines, args.out)
    except ImportError as exc:
        print(f"error: Pillow is required: {exc}", file=sys.stderr)
        return 1
    print("\n".join(lines))
    print(f"wrote {args.out} ({size[0]}x{size[1]})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
