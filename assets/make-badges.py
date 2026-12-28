#!/usr/bin/python3 -I
# SPDX-FileCopyrightText: 2026 Camstraps
# SPDX-License-Identifier: LGPL-2.1-or-later
"""make-badges.py VERSION STATUS   For example: make-badges.py 0.2.0-beta beta

Draws the badges and buttons of the README again, in assets/badges/. Then lists the lines
of the README and of the report form that still name another version. Changes nothing else.

Needs python-fonttools and the Noto Sans font, on this machine only: letters are written as
outlines, so that every reader sees the same ones. The README must show each image at its own
size: 28 high for a badge, 230 wide for a button. Both have a clear margin above and below,
which keeps them apart when a phone puts them on several lines."""
import pathlib
import re
import subprocess
import sys

try:
    from fontTools.pens.svgPathPen import SVGPathPen
    from fontTools.pens.transformPen import TransformPen
    from fontTools.ttLib import TTFont
except ImportError:
    sys.exit("make-badges.py: python-fonttools is missing")

ASSETS = pathlib.Path(__file__).resolve().parent
OUT = ASSETS / "badges"
DARK, DARKER, YELLOW, BRIGHT, LIGHT = "#3c3836", "#282828", "#d79921", "#fabd2f", "#ebdbb2"
FAMILY = "Noto Sans"
ICONS = {  # 20 x 20
    "download": (2, "M10 2.5V13M5.5 8.75L10 13.25L14.5 8.75M3.5 17.25H16.5"),
    "report": (1.8, "M5.5 2.5H14.5Q16 2.5 16 4V16Q16 17.5 14.5 17.5H5.5Q4 17.5 4 16V4Q4 2.5 5.5 2.5ZM7 10.2L9.2 12.4L13.2 7.8"),
    "bug": (1.6, "M10 6.5C13 6.5 14 9 14 11.5S12.5 17 10 17S6 14 6 11.5S7 6.5 10 6.5ZM7.5 6.5C7.5 3 12.5 3 12.5 6.5M10 9.5V17"
                 "M6 9L3 7M14 9L17 7M6 12H2.5M14 12H17.5M6.5 14.5L4 17M13.5 14.5L16 17"),
}


def number(value):
    return f"{value:.2f}".rstrip("0").rstrip(".")


class Face:
    """One weight of the font, from a static or a variable file."""

    def __init__(self, weight, name):
        found = subprocess.run(["fc-match", "-f", "%{family}\n%{file}", f"{FAMILY}:{name}"], capture_output=True, text=True, check=True).stdout
        family, file = found.split("\n")
        if FAMILY not in family.split(","):
            sys.exit(f"make-badges.py: the {FAMILY} font is missing")
        font = TTFont(file, fontNumber=0)
        if "fvar" not in font and font["OS/2"].usWeightClass != weight:
            sys.exit(f"make-badges.py: {FAMILY} has no weight {weight} here")
        self.glyphs = font.getGlyphSet(location={"wght": weight} if "fvar" in font else None)
        self.names, self.em, self.capital = font.getBestCmap(), font["head"].unitsPerEm, font["OS/2"].sCapHeight
        self.pairs = []
        if "GPOS" in font:
            table = font["GPOS"].table
            wanted = {i for f in table.FeatureList.FeatureRecord if f.FeatureTag == "kern" for i in f.Feature.LookupListIndex}
            for i in sorted(wanted):
                tables = [getattr(t, "ExtSubTable", t) for t in table.LookupList.Lookup[i].SubTable]
                self.pairs.append([t for t in tables if t.LookupType == 2])

    def kerning(self, a, b):
        total = 0
        for lookup in self.pairs:
            for t in lookup:
                if a not in t.Coverage.glyphs:
                    continue
                if t.Format == 1:
                    rule = next((r for r in t.PairSet[t.Coverage.glyphs.index(a)].PairValueRecord if r.SecondGlyph == b), None)
                    if rule is None:
                        continue
                else:
                    rule = t.Class1Record[t.ClassDef1.classDefs.get(a, 0)].Class2Record[t.ClassDef2.classDefs.get(b, 0)]
                total += getattr(rule.Value1, "XAdvance", 0) if rule.Value1 else 0
                break  # only the first table that knows the pair counts
        return total

    def line(self, content, size, spacing=0):
        """The glyphs of a line with their places, and its width."""
        scale, x, placed, last = size / self.em, 0, [], None
        for c in content:
            if ord(c) not in self.names:
                sys.exit(f"make-badges.py: {FAMILY} has no {c!r}")
            glyph = self.names[ord(c)]
            if last:
                x += self.kerning(last, glyph) * scale + spacing
            placed.append((glyph, x))
            x += self.glyphs[glyph].width * scale
            last = glyph
        return placed, x

    def draw(self, x, middle, size, color, content, spacing=0):
        """The line as one outline, its capitals centred on the height given."""
        scale, pen = size / self.em, SVGPathPen(self.glyphs, ntos=number)
        y = middle + self.capital * scale / 2
        for glyph, at in self.line(content, size, spacing)[0]:
            self.glyphs[glyph].draw(TransformPen(pen, (scale, 0, 0, -scale, x + at, y)))
        return f'  <path fill="{color}" d="{pen.getCommands()}"/>\n'


MEDIUM, SEMIBOLD = Face(500, "medium"), Face(600, "semibold")


def svg(w, h, margin, title, body):
    """An image of w by h, plus the margin above and below."""
    tall = h + 2 * margin
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{tall}" viewBox="0 {-margin} {w} {tall}" role="img" aria-label="{title}">\n'
            f'  <title>{title}</title>\n{body}</svg>\n')


def badge(label, value, size=12.5, pad=9, h=24, r=5):
    wide = [face.line(t, size)[1] for face, t in ((MEDIUM, label), (SEMIBOLD, value))]
    left, right = (round(w + 2 * pad) for w in wide)
    w = left + right
    return svg(w, h, 2, f"{label}: {value}",
               f'  <path fill="{DARK}" d="M{r} 0H{left}V{h}H{r}A{r} {r} 0 0 1 0 {h - r}V{r}A{r} {r} 0 0 1 {r} 0Z"/>\n'
               f'  <path fill="{YELLOW}" d="M{left} 0H{w - r}A{r} {r} 0 0 1 {w} {r}V{h - r}A{r} {r} 0 0 1 {w - r} {h}H{left}Z"/>\n'
               + MEDIUM.draw((left - wide[0]) / 2, h / 2, size, LIGHT, label)
               + SEMIBOLD.draw(left + (right - wide[1]) / 2, h / 2, size, DARKER, value))


def button(label, icon, filled, w=230, h=40, size=13, spacing=0.35, side=18, gap=9):
    ink = DARKER if filled else BRIGHT
    wide = side + gap + SEMIBOLD.line(label, size, spacing)[1]
    if wide > w - 24:
        sys.exit(f"make-badges.py: {label} is too long for a button")
    x = (w - wide) / 2
    stroke, path = ICONS[icon]
    return svg(w, h, 3, label.capitalize(),
               f'  <rect x="0.75" y="0.75" width="{w - 1.5}" height="{h - 1.5}" rx="8" fill="{YELLOW if filled else DARK}" stroke="{BRIGHT if filled else YELLOW}" stroke-width="1.5"/>\n'
               f'  <path transform="translate({number(x)} {number((h - side) / 2)}) scale({side / 20})" fill="none" stroke="{ink}" stroke-width="{stroke}" '
               f'stroke-linecap="round" stroke-linejoin="round" d="{path}"/>\n'
               + SEMIBOLD.draw(x + side + gap, h / 2, size, ink, label, spacing))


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
