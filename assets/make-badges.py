#!/usr/bin/python3 -I
# SPDX-FileCopyrightText: 2026 Camstraps
# SPDX-License-Identifier: LGPL-2.1-or-later
"""make-badges.py VERSION STATUS   For example: make-badges.py 0.2.0-beta beta

Draws the badges and buttons of the README again, in assets/badges/. Then lists the lines
of the README and of the report form that still name another version. Changes nothing else."""
import pathlib
import re
import sys

ASSETS = pathlib.Path(__file__).resolve().parent
OUT = ASSETS / "badges"
DARK, DARKER, YELLOW, BRIGHT, LIGHT = "#3c3836", "#282828", "#d79921", "#fabd2f", "#ebdbb2"
FONT = "Verdana, 'DejaVu Sans', 'Noto Sans', sans-serif"
ICONS = {  # 20 x 20
    "download": '<path d="M10 2V13M5 8.5L10 13.5L15 8.5M3 17.5H17" fill="none" stroke-width="2.5" stroke-linecap="round" stroke-linejoin="round" stroke="{}"/>',
    "report": '<path d="M4 2.5H16V17.5H4Z M7 10L9.3 12.3L13.5 7.5" fill="none" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round" stroke="{}"/>',
    "bug": '<path d="M10 6.5C13 6.5 14 9 14 11.5S12.5 17 10 17S6 14 6 11.5S7 6.5 10 6.5ZM7.5 6.5C7.5 3 12.5 3 12.5 6.5M10 9V17M6 9L3 7M14 9L17 7M6 12H2.5M14 12H17.5M6.5 14.5L4 17M13.5 14.5L16 17" fill="none" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" stroke="{}"/>',
}


CAPS = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ ", (774, 762, 734, 830, 683, 683, 821, 837, 372, 372, 775, 637, 995, 837, 850, 733, 850, 770, 720,
                                               682, 812, 774, 1103, 771, 724, 725, 348)))  # of a bold sans-serif, in thousandths


def width(text, size, weight=400):
    """About what the text needs: textLength then makes it exactly that, whatever the font."""
    if weight > 400 and text.isupper() and all(c in CAPS for c in text):
        return round(sum(CAPS[c] for c in text) * size / 1000, 1)
    return round(sum(0.40 if c in "iljtfrI.:-1 " else 0.95 if c in "mwMW" else 0.72 if c.isupper() else 0.64 for c in text) * size * (1.12 if weight > 400 else 1), 1)


def svg(w, h, title, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" role="img" aria-label="{title}">\n'
            f'  <title>{title}</title>\n{body}</svg>\n')


def text(x, y, size, color, content, weight=400):
    return (f'  <text x="{x}" y="{y}" font-family="{FONT}" font-size="{size}" font-weight="{weight}" fill="{color}" '
            f'textLength="{width(content, size, weight)}" lengthAdjust="spacingAndGlyphs">{content}</text>\n')


def badge(label, value):
    left, right = round(width(label, 12) + 18), round(width(value, 12, 700) + 18)
    w = left + right
    return svg(w, 24, f"{label}: {value}",
               f'  <clipPath id="c"><rect width="{w}" height="24" rx="5"/></clipPath>\n'
               f'  <g clip-path="url(#c)"><rect width="{left}" height="24" fill="{DARK}"/><rect x="{left}" width="{right}" height="24" fill="{YELLOW}"/></g>\n'
               + text(9, 16.3, 12, LIGHT, label) + text(left + 9, 16.3, 12, DARKER, value, 700))


def button(label, icon, filled, w=270, h=46):
    ink = DARKER if filled else BRIGHT
    x = round((w - 30 - width(label, 14.5, 700)) / 2, 1)
    return svg(w, h, label.capitalize(),
               f'  <rect x="1.5" y="1.5" width="{w - 3}" height="{h - 3}" rx="9" fill="{YELLOW if filled else DARK}" stroke="{BRIGHT if filled else YELLOW}" stroke-width="2"/>\n'
               f'  <g transform="translate({x},13)">{ICONS[icon].format(ink)}</g>\n' + text(x + 30, 28.3, 14.5, ink, label, 700))


def main():
    if len(sys.argv) != 3 or not re.fullmatch(r"\d+\.\d+\.\d+(-[a-z0-9.]+)?", sys.argv[1]) or not re.fullmatch(r"[a-z]+", sys.argv[2]):
        sys.exit(__doc__)
    version, status = sys.argv[1:]
    OUT.mkdir(exist_ok=True)
    for name, data in {
        "version": badge("version", f"v{version}"), "status": badge("status", status),
        "platform": badge("platform", "Linux"), "license": badge("license", "LGPL-2.1-or-later"),
        "download": button("DOWNLOAD", "download", True), "report": button("COMPATIBILITY REPORT", "report", False),
        "bug": button("REPORT A BUG", "bug", False),
    }.items():
        (OUT / f"{name}.svg").write_text(data)
    old = re.compile(r"(?:releases/tag/v|file-picker-|Version: v|placeholder: \")(\d+\.\d+\.\d+(?:-[a-z]+(?:\.?\d+)?)?)")
    for file in (ASSETS.parent / "README.md", ASSETS.parent / ".github/ISSUE_TEMPLATE/compatibility.yml"):
        for n, line in enumerate(file.read_text().splitlines() if file.exists() else [], 1):
            if any(v != version for v in old.findall(line)):
                print(f"to update: {file.relative_to(ASSETS.parent)}:{n}: {line.strip()[:110]}")


main()
