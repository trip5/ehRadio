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
TITLE = "Cloud Builds Completed"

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


def issue_login(issue):
    user = issue.get("user") or {}
    login = user.get("login") if isinstance(user, dict) else str(user)
    return (login or "").strip().lower()


def count_windows(issues, now):
    buckets = {key: {"builds": 0, "users": set()} for key in ("7", "28", "year", "since")}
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
        login = issue_login(issue)
        targets = [key for key, cutoff in cutoffs.items() if created >= cutoff]
        if created >= START:
            targets.append("since")
        for key in targets:
            buckets[key]["builds"] += 1
            if login:
                buckets[key]["users"].add(login)
    return {
        key: {"builds": bucket["builds"], "users": len(bucket["users"])}
        for key, bucket in buckets.items()
    }


def table_rows(counts, now):
    rows = [
        ("Last 7 days", counts["7"]["builds"], counts["7"]["users"]),
        ("Last 28 days", counts["28"]["builds"], counts["28"]["users"]),
    ]
    if now >= LAST_YEAR_FROM:
        rows.append(("Last year", counts["year"]["builds"], counts["year"]["users"]))
    rows.append(("All-time (since Dec 3, 2026)", counts["since"]["builds"], counts["since"]["users"]))
    return rows


def text_table(rows):
    header = ("", "Builds", "Users")
    name_w = max(len(header[0]), *(len(row[0]) for row in rows))
    builds_w = max(len(header[1]), *(len(str(row[1])) for row in rows))
    users_w = max(len(header[2]), *(len(str(row[2])) for row in rows))
    lines = [TITLE, f"{header[0]:<{name_w}}  {header[1]:>{builds_w}}  {header[2]:>{users_w}}"]
    for name, builds, users in rows:
        lines.append(f"{name:<{name_w}}  {str(builds):>{builds_w}}  {str(users):>{users_w}}")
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


def render_png(rows, out_path):
    from PIL import Image, ImageDraw

    header_font = load_font(24, bold=True)
    body_font = load_font(22)
    pad = 26
    bar = 8
    col_gap = 38
    row_extra = 14
    bg = "#0e1116"
    accent = "#C80C02"
    header_color = "#ffffff"
    body_color = "#d6d6de"
    rule_color = "#3a3f4b"

    def measure(text, font):
        if not text:
            return 0, 0, 0
        bbox = font.getbbox(text)
        return bbox[1], bbox[2] - bbox[0], bbox[3] - bbox[1]

    headers = ("", "Builds", "Users")
    header_cells = [measure(text, header_font) for text in headers]
    title_cell = measure(TITLE, header_font)
    body_cells = [
        [measure(name, body_font), measure(str(builds), body_font), measure(str(users), body_font)]
        for name, builds, users in rows
    ]

    col_widths = [
        max([header_cells[i][1]] + [row[i][1] for row in body_cells])
        for i in range(3)
    ]
    header_height = max(cell[2] for cell in header_cells)
    body_height = max(cell[2] for row in body_cells for cell in row)
    header_row_h = header_height + row_extra
    body_row_h = body_height + row_extra

    col0_left = bar + pad
    col1_right = col0_left + col_widths[0] + col_gap + col_widths[1]
    col2_right = col1_right + col_gap + col_widths[2]
    width = max(520, col2_right + pad, col0_left + title_cell[1] + pad)

    title_row_h = title_cell[2] + 10
    header_top = pad + title_row_h
    rule_y = header_top + header_row_h + 2
    body_top = rule_y + 12
    height = body_top + body_row_h * len(rows) + pad

    image = Image.new("RGB", (width, height), bg)
    draw = ImageDraw.Draw(image)
    draw.rectangle([0, 0, bar - 1, height], fill=accent)

    def draw_cell(text, font, left, right, top, row_h, color, align_right):
        top_offset, text_width, text_height = measure(text, font)
        tx = (right - text_width) if align_right else left
        ty = top + (row_h - text_height) // 2 - top_offset
        draw.text((tx, ty), text, font=font, fill=color)

    draw_cell(TITLE, header_font, col0_left, col0_left, pad, title_cell[2], header_color, False)
    for index, text in enumerate(headers):
        if not text:
            continue
        x = col0_left if index == 0 else (col1_right if index == 1 else col2_right)
        draw_cell(text, header_font, x, x, header_top, header_row_h, header_color, index > 0)
    draw.line([col0_left, rule_y, col2_right, rule_y], fill=rule_color, width=1)

    for row_index, row in enumerate(rows):
        row_top = body_top + row_index * body_row_h
        cells = (row[0], str(row[1]), str(row[2]))
        for index, text in enumerate(cells):
            x = col0_left if index == 0 else (col1_right if index == 1 else col2_right)
            draw_cell(text, body_font, x, x, row_top, body_row_h, body_color, index > 0)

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

    def issue(created, labels, user="", **extra):
        item = {
            "created_at": created,
            "labels": [{"name": name} for name in labels],
            "user": {"login": user} if user else {},
        }
        item.update(extra)
        return item

    fixture = [
        issue("2028-01-14T12:00:00Z", ["firmware request"], "alice"),
        issue("2027-12-20T12:00:00Z", ["firmware request"], "bob"),
        issue("2027-11-01T12:00:00Z", ["firmware request"], "carol"),
        issue("2026-12-05T12:00:00Z", ["firmware request"], "alice"),
        issue("2026-12-01T12:00:00Z", ["firmware request"], "dave"),
        issue("2028-01-13T12:00:00Z", ["firmware request", "invalid"], "erin"),
        issue("2028-01-12T12:00:00Z", ["firmware request"], "frank", pull_request={"url": "x"}),
        issue("2028-01-11T12:00:00Z", ["invalid"], "grace"),
        issue("2028-01-10T12:00:00Z", ["firmware request", "question"], "alice"),
        issue("2028-01-09T12:00:00Z", ["Firmware Request"], "BOB"),
    ]
    counts = count_windows(fixture, now)
    expected_counts = {
        "7": {"builds": 3, "users": 2},
        "28": {"builds": 4, "users": 2},
        "year": {"builds": 5, "users": 3},
        "since": {"builds": 6, "users": 3},
    }
    check("fixture counts and unique users", counts == expected_counts, counts)

    rows = table_rows(counts, now)
    expected_rows = [
        ("Last 7 days", 3, 2),
        ("Last 28 days", 4, 2),
        ("Last year", 5, 3),
        ("All-time (since Dec 3, 2026)", 6, 3),
    ]
    check("table includes last year on 2028-01-15", rows == expected_rows, rows)

    lines = text_table(rows)
    check("text table title and header",
          lines[0] == TITLE and lines[1].split() == ["Builds", "Users"], lines[:2])

    zero_counts = {key: {"builds": 0, "users": 0} for key in ("7", "28", "year", "since")}
    before = table_rows(zero_counts, dt.datetime(2027, 12, 2, 23, 59, 59, tzinfo=dt.timezone.utc))
    check("last-year row hidden before Dec 3, 2027",
          [row[0] for row in before] == ["Last 7 days", "Last 28 days", "All-time (since Dec 3, 2026)"],
          before)
    edge = table_rows(zero_counts, dt.datetime(2027, 12, 3, 0, 0, 0, tzinfo=dt.timezone.utc))
    check("last-year row shown on Dec 3, 2027",
          [row[0] for row in edge] == ["Last 7 days", "Last 28 days", "Last year", "All-time (since Dec 3, 2026)"],
          edge)

    no_user = count_windows([issue("2028-01-14T12:00:00Z", ["firmware request"])], now)
    check("missing author counts the build but no user",
          no_user["7"] == {"builds": 1, "users": 0}, no_user["7"])

    try:
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp) / "cloud-builds.png"
            size = render_png(rows, out)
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
    rows = table_rows(counts, now)
    try:
        size = render_png(rows, args.out)
    except ImportError as exc:
        print(f"error: Pillow is required: {exc}", file=sys.stderr)
        return 1
    print("\n".join(text_table(rows)))
    print(f"wrote {args.out} ({size[0]}x{size[1]})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
