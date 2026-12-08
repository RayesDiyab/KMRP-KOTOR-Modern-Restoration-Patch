#!/usr/bin/env python3
"""A pad glyph is sized by the one rule: every row of the table, at every scale.

KmrpGlyphSize::Fit (K1GlyphSize.h) decides how large every controller glyph is drawn (issue
131): 80% of its element's height, 10% clear above and 10% below, on the element's middle
line, its width from its own proportions. Where a button is too narrow for that, the glyph is
as wide as the button and its height follows, so the two never change apart (the maintainer's
rule since 2026-10-05). K1BadgeKeepsShape decides whether a button's own fill may show its
badge texture instead. Both are compiled from the shipped source and asked about every row of
K1ControllerBadgeShapes.inc, for the areas a button takes when a layout scales it evenly,
scales it only one way (1920x540 is the shape that does most of this), and when its focused
border keeps a different inset. The glyph's proportions are the box the build placed it in.

Run once with the rule broken on purpose (testing/README.md): `--broken` sizes the glyph at
three quarters instead of four fifths, and the test must fail.
Run: python testing/regression/Test-BadgeShape.py
"""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402

SRC = ROOT / "src/controller-native"
SHAPES = SRC / "K1ControllerBadgeShapes.inc"
CONTROLS = SRC / "K1XboxControls.cpp"
SIZE = SRC / "K1GlyphSize.h"
OPTIONS = SRC / "K1OptionsPad.h"

# Across and down, as a layout scales a button.
EVEN = [1.0, 1.25, 4 / 3, 1.5, 2.0, 3.0, 4.0, 6.0]
UNEVEN = [(1.5, 0.75), (2.0, 1.0), (2.67, 0.75), (1.0, 2.0), (0.75, 1.5), (4.0, 1.0)]
# A button's two borders keep clear this many pixels of it, normal and focused (the game's
# BORDER and HILIGHT dimensions; Options' Close has 0 and 6).
INSETS = [(0, 0), (0, 6), (6, 0), (2, 6)]

HARNESS = r'''
#include <cstdio>
#include <cstdlib>
#include "K1GlyphSize.h"
%s
int main()
{
    long long area[2], made[2], glyph[2];
    int limit;
    while (std::scanf("%%lld %%lld %%lld %%lld %%lld %%lld %%d", &area[0], &area[1], &made[0], &made[1],
                      &glyph[0], &glyph[1], &limit) == 7) {
        const KmrpRect box = KmrpGlyphSize::Fit(0, 0, static_cast<int>(area[1]), glyph[0], glyph[1],
                                                limit ? static_cast<int>(area[0]) : 0);
        std::printf("%%d %%d %%d %%d\n", box.top, box.width, box.height,
                    K1BadgeKeepsShape(area[0], area[1], made[0], made[1]) ? 1 : 0);
    }
    return 0;
}
'''


def function(source, signature):
    """The function that starts with SIGNATURE, whole."""
    start = source.index(signature)
    depth, at = 0, source.index("{", start)
    for index in range(at, len(source)):
        depth += {"{": 1, "}": -1}.get(source[index], 0)
        if depth == 0:
            return source[start:index + 1]
    raise ValueError(signature)


def compile_harness(out, broken):
    source = CONTROLS.read_text(encoding="utf-8")
    keeps = function(source, "bool K1BadgeKeepsShape(")
    size = SIZE.read_text(encoding="utf-8")
    rule = "constexpr int kTenths = 8;"
    if size.count(rule) != 1:
        raise SystemExit(f"K1GlyphSize.h no longer says {rule!r}")
    if broken:
        # Three quarters: the floor the old rule kept, which this test must refuse.
        size = size.replace(rule, "constexpr int kTenths = 7;")
    (out / "K1GlyphSize.h").write_text(size, encoding="utf-8")
    (out / "K1Rect.h").write_text((SRC / "K1Rect.h").read_text(encoding="utf-8"), encoding="utf-8")
    vc = vcvarsall()
    path = out / "badge.cpp"
    path.write_text(HARNESS % keeps, encoding="utf-8")
    exe = out / "badge.exe"
    script = out / "build.cmd"
    args = ["cl", "/nologo", "/O2", "/std:c++17", "/EHsc", "/MT", "/W4", f"/I{out}", str(path), f"/Fo{out}\\",
            f"/Fe{exe}"]
    script.write_text(f'@echo off\ncall "{vc}" x86 >nul\n' + subprocess.list2cmdline(args) + "\n",
                      encoding="utf-8", newline="\r\n")
    subprocess.run(["cmd.exe", "/d", "/c", str(script)], check=True, stdout=subprocess.DEVNULL)
    return exe


def rows():
    found = re.findall(r'\{"(kmrp[a-z_0-9]+)",\s*(\d+),\s*(\d+),\s*\d+,\s*\d+,\s*"[^"]*",\s*\d+,\s*\d+,'
                       r'\s*(\d+),\s*(\d+)\}', SHAPES.read_text(encoding="utf-8"))
    return [(name, int(width), int(height), int(box_width) * int(width), int(box_height) * int(height))
            for name, width, height, box_width, box_height in found]


def main():
    broken = "--broken" in sys.argv
    table = rows()
    print(f"{len(table)} rows" + (" (rule broken on purpose)" if broken else ""))
    failures = 0

    def check(condition, what):
        nonlocal failures
        if not condition:
            failures += 1
            if failures <= 20:
                print(f"  FAIL  {what}")

    check(len(table) >= 100, f"only {len(table)} rows read from the table")
    requests = []
    for name, width, height, glyph_width, glyph_height in table:
        glyph = (glyph_width, glyph_height)
        for scale in EVEN:
            requests.append((name, "even", round(width * scale), round(height * scale), width, height, *glyph, 1))
            requests.append((name, "tall", round(width * scale), round(height * scale), width, height, *glyph, 0))
        for across, down in UNEVEN:
            requests.append((name, "uneven", round(width * across), round(height * down), width, height, *glyph, 1))
        # A whole scale with the height a pixel or three off: the shape is then a percent or
        # two out, which 2 per cent let through as a fill until 2026-10-09, when the main
        # menu's Quit was drawn 46 wide and 50 tall.
        for scale in (2, 3, 4, 6):
            for off in (1, 2, 3):
                requests.append((name, "near", width * scale, height * scale + off, width, height, *glyph, 1))
        # A button narrower than its glyph at four fifths: the glyph is held to its width.
        for scale in (1, 2, 3):
            tall = round(height * scale)
            fits = ((tall * 8 + 5) // 10 * glyph_width + glyph_height // 2) // glyph_height
            if fits > 2:
                requests.append((name, "narrow", fits // 2, tall, width, height, *glyph, 1))
        for normal, focused in INSETS:
            # The area each border fills once the button is three times the size it was
            # made for, and the area that texture was made for (ShowK1BadgeOverlay).
            step = 2 * (normal - focused)
            made_width, made_height = width + step, height + step
            if made_width > 0 and made_height > 0:
                requests.append((name, "focused", (width + 2 * normal) * 3 - 2 * focused,
                                 (height + 2 * normal) * 3 - 2 * focused, made_width, made_height, *glyph, 1))

    with tempfile.TemporaryDirectory(dir=ROOT / "build", ignore_cleanup_errors=True) as temporary:
        exe = compile_harness(Path(temporary), broken)
        text = "".join(" ".join(str(v) for v in r[2:]) + "\n" for r in requests)
        result = subprocess.run([str(exe)], input=text, capture_output=True, text=True, timeout=120)
    answers = [tuple(map(int, line.split())) for line in result.stdout.splitlines()]
    check(len(answers) == len(requests), f"{len(answers)} answers to {len(requests)} questions")

    by_width = whole = 0
    for request, (top, drawn_width, drawn_height, keeps) in zip(requests, answers):
        name, kind, area_width, area_height, made_width, made_height, glyph_width, glyph_height, limit = request
        where = f"{name} {kind} area {area_width}x{area_height} made {made_width}x{made_height}"
        check(drawn_width > 0 and drawn_height > 0, f"{where}: drawn {drawn_width}x{drawn_height}")
        # The glyph's own proportions: within the half pixel of rounding either side gets.
        ratio = glyph_width / glyph_height
        check(abs(drawn_width - drawn_height * ratio) <= 0.5 + ratio / 2 + 1e-9,
              f"{where}: drawn {drawn_width}x{drawn_height} is not the glyph's shape")
        rule = max(1, (area_height * 8 + 5) // 10)
        limited = limit and (rule * glyph_width + glyph_height // 2) // glyph_height > area_width
        if limited:
            # Too narrow for four fifths: as wide as the button, no taller than the rule.
            by_width += 1
            check(drawn_width == area_width, f"{where}: narrow button, glyph {drawn_width} wide")
            check(drawn_height <= rule, f"{where}: narrow button, glyph {drawn_height} tall over {rule}")
        else:
            check(drawn_height == rule, f"{where}: glyph {drawn_height} tall, the rule says {rule}")
        # The middle line: the same space above and below, the odd pixel below.
        above, below = top, area_height - top - drawn_height
        check(above >= 0 and below >= 0 and below - above in (0, 1),
              f"{where}: {above} above and {below} below")
        # "Exact for the same area at any whole scale": a part scale rounds the area, and
        # then the label draws it, which keeps the shape by the checks above.
        if kind == "even" and area_width % made_width == 0 and area_height % made_height == 0 and \
                area_width // made_width == area_height // made_height:
            whole += 1
            check(keeps == 1, f"{where}: a whole scale keeps the shape")
        if kind == "near" or (kind == "uneven" and made_height >= 10):
            across, down = area_width / made_width, area_height / made_height
            apart = max(across, down) / min(across, down) - 1
            check((keeps == 1) == (apart * area_height < 0.5), f"{where}: the half-pixel test answers {keeps}")
            check(not keeps or apart * area_height < 0.5, f"{where}: an uneven scale passes as a fill")
    print(f"{len(answers)} areas, {whole} at whole scales, {by_width} held to their button's width")

    # Every badge is sized through the one rule; none by a rule of its own.
    source = CONTROLS.read_text(encoding="utf-8")
    check("K1UniformBadge(" not in source and "K1DrawnBadge(" not in source,
          "an old sizing rule is back in K1XboxControls.cpp")
    check(source.count("KmrpGlyphSize::Fit(") >= 3,
          "the overlay, its width and KmrpGlyphFitK1 size through KmrpGlyphSize::Fit")
    check(source.count("K1BadgeKeepsShape(") >= 3, "the overlay tests both borders")
    check('"KmrpGlyphFitK1"' in OPTIONS.read_text(encoding="utf-8"),
          "KMRP's option pages ask the controller patch's KmrpGlyphFitK1")

    if failures:
        print(f"FAILED ({failures})")
        return 1
    print("PASSED")
    return 0


if __name__ == "__main__":
    sys.exit(main())
