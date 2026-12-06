#!/usr/bin/env python3
"""HD Font's atlases packed to the cells one code page uses (K1AtlasCompact.h); no game.

Since issue 122 one HD atlas holds every code page's letters, and the module packs the
cells of the game's code page into a smaller atlas before fitting it (CachedFont,
K1RuntimeAssets.cpp). For each of the 17 atlases in assets/hd-original-fonts and each code
page's TXI (Windows-1252's and cp1250 to cp1257), the header's code is run on the files
(atlas_compact_harness.cpp) and checked:

  * the packed atlas is a square, a multiple of 4 a side: the engine takes texturewidth for
    the atlas's height too (Draw steps from line to line by v span x texturewidth,
    0x0045AA88), so a packed atlas narrower than it is tall halved the lines' spacing in
    game (2026-12-06);
  * every cell's pixels are the same, at its new place;
  * no two cells touch: the builder's 4-pixel gap is kept;
  * every glyph is as wide as before, as the game reckons it: trunc(((lower right u -
    upper left u) x texturewidth + spacingR) x 100) in single precision, the texturewidth
    CachedFont writes, at drawn sizes from a fifth of the bake size to one and a half times.
    The product before truncation may move by float rounding alone, at most TOLERANCE px,
    so a width may differ only where the old product fell that close to a whole pixel (a
    tie float rounding settled either way); such differences are counted;
  * every line step, (upper left v - lower right v) x texturewidth x 100, moves by at most
    TOLERANCE px;
  * for Windows-1252, no atlas is larger than KMRP 1.6.0's (before issue 122), but
    fnt_console, which then held ASCII alone: at most twice its area; and every code page's
    atlases together are no larger than KMRP 1.6.0's.
"""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall        # noqa: E402

ATLASES = ROOT / 'assets/hd-original-fonts'
PAGES = ['cp1252', 'cp1250', 'cp1251', 'cp1253', 'cp1254', 'cp1257']
# Each atlas's side in KMRP 1.6.0 and until issue 122 (read from 6bdcec6^, 2026-12-06).
SIDE_160 = {
    'dialogfont10x10': 1024, 'dialogfont10x10a': 1024, 'dialogfont10x10b': 2048, 'dialogfont12x16': 2048,
    'dialogfont16x16': 2048, 'dialogfont16x16a': 1024, 'dialogfont16x16b': 2048, 'dialogfont32x32': 4096,
    'fnt_console': 1024, 'fnt_credits': 2048, 'fnt_creditsa': 1024, 'fnt_creditsb': 2048, 'fnt_d10x10b': 2048,
    'fnt_d16x16': 2048, 'fnt_d16x16a': 1024, 'fnt_d16x16b': 2048, 'fnt_dialog16x16': 1024,
}
FACTORS = np.round(np.arange(0.20, 1.5001, 0.0125), 6)
# px: a float step of a corner near 1 (6e-8) times the largest fitted atlas here, 4096 at 1.5
# times (6144 px), is 0.00037; measured 2026-12-06 at most 0.00024 for widths, 0.00021 for steps.
TOLERANCE = 4e-4


def harness(out: Path) -> Path:
    vc = vcvarsall()
    exe = out / 'atlas-compact.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/atlas_compact_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    return exe


def read_txi(path: Path):
    """Header values, and the corners as the TXI writes them (strings)."""
    lines = [l.split() for l in path.read_text(encoding='latin-1').splitlines() if l.strip()]
    head = {l[0]: l[1] for l in lines if len(l) == 2}
    up = next(i for i, l in enumerate(lines) if l[0] == 'upperleftcoords')
    lo = next(i for i, l in enumerate(lines) if l[0] == 'lowerrightcoords')
    n = int(lines[up][1])
    return head, [lines[up + 1 + c][:2] for c in range(n)], [lines[lo + 1 + c][:2] for c in range(n)]


def boxes(upper, lower, width, height):
    return [(round(float(u0) * width), round((1 - float(v0)) * height), round(float(u1) * width), round((1 - float(v1)) * height))
            for (u0, v0), (u1, v1) in zip(upper, lower)]


def widths(upper, lower, texturewidth: float, spacing: float):
    """Each glyph's width as the line breaker takes it, in single precision, and the
    product it truncates."""
    f = np.float32
    span = np.array([f(u1) - f(u0) for (u0, _), (u1, _) in zip(upper, lower)], dtype=np.float32)
    t = (span * f(float(f'{texturewidth:.6f}')) + f(float(f'{spacing:.6f}'))) * f(1.0) * f(100.0)
    return np.trunc(t), t


def pitches(upper, lower, texturewidth: float):
    """Each glyph's step from one line to the next as Draw takes it from a line's first
    character (0x0045AA88 to 0x0045AAA8): (upper left v - lower right v) x texturewidth x
    100, in single precision, in pixels at scale 1."""
    f = np.float32
    span = np.array([f(v0) - f(v1) for (_, v0), (_, v1) in zip(upper, lower)], dtype=np.float32)
    return span * f(float(f'{texturewidth:.6f}')) * f(100.0)


def main() -> int:
    failures = []

    def check(ok: bool, what: str) -> None:
        if not ok:
            print('FAIL  ' + what)
            failures.append(what)

    out = ROOT / 'build/atlas-compact-check'
    out.mkdir(parents=True, exist_ok=True)
    exe = harness(out)
    jobs = []
    for name in SIDE_160:
        for page in PAGES:
            txi = ATLASES / f'{name}.txi' if page == 'cp1252' else ATLASES / page / f'{name}.txi'
            jobs.append((name, page, ATLASES / f'{name}.tga', txi, out / f'{name}-{page}.tga', out / f'{name}-{page}.txi'))
    sizes = []
    for start in range(0, len(jobs), 6):
        batch = jobs[start:start + 6]
        args = [str(exe)] + [str(p) for job in batch for p in job[2:]]
        result = subprocess.run(args, cwd=out, check=True, capture_output=True, text=True)
        sizes += [int(v) for v in result.stdout.split()]
    check(len(sizes) == len(jobs), f'the harness answered for all {len(jobs)} pairs')

    before = dict.fromkeys(PAGES, 0)
    after = dict.fromkeys(PAGES, 0)
    flips = dict.fromkeys(PAGES, 0)
    worst = dict.fromkeys(PAGES, 0.0)
    shift = dict.fromkeys(PAGES, 0.0)
    sources = {}
    for (name, page, tga, txi, new_tga, new_txi), size in zip(jobs, sizes):
        label = f'{name} {page}'
        check(size >= 1, f'{label}: read as an atlas and its TXI')
        if name not in sources:
            sources[name] = np.asarray(Image.open(tga).convert('RGBA'))
        old = sources[name]
        new = np.asarray(Image.open(new_tga).convert('RGBA'))
        side, (new_height, new_width) = old.shape[0], new.shape[:2]
        check(new_width == size and new_height == size and size % 4 == 0 and size <= side,
              f'{label}: {new_width} by {new_height}, a square of {size}, a multiple of 4, at most {side}')
        head, upper, lower = read_txi(txi)
        new_head, new_upper, new_lower = read_txi(new_txi)
        # Pixels: each place's cell the same, at its new place.
        a, b = boxes(upper, lower, side, side), boxes(new_upper, new_lower, new_width, new_height)
        same = all(np.array_equal(old[t0:t1, l0:l1], new[nt0:nt1, nl0:nl1])
                   for (l0, t0, r0, b0), (nl0, nt0, nr0, nb0) in zip(a, b)
                   for t1, l1, nt1, nl1 in [(b0, r0, nb0, nr0)])
        check(same, f'{label}: every cell\'s pixels unchanged')
        # Apart: each cell once, grown by 2 pixels a side, overlaps no other.
        seen = np.zeros((new_height + 4, new_width + 4), dtype=np.uint8)
        for l0, t0, r0, b0 in set(b):
            if r0 > l0 and b0 > t0:
                seen[t0:b0 + 4, l0:r0 + 4] += 1
        check(seen.max() <= 1, f'{label}: the cells keep their 4-pixel gap')
        # Widths, at every drawn size: CachedFont's texturewidth before and after. A width
        # may differ only where the old product fell within TOLERANCE of a
        # whole pixel (float rounding settled it either way); those are counted.
        spacing = float(head.get('spacingR', '0'))
        for factor in FACTORS:
            width = max(1, int(np.floor(float(np.float32(side) * np.float32(factor)) + 0.5)))
            was, product = widths(upper, lower, width / 100.0, spacing * factor)
            # CachedFont's: width x size / side / 100, rounded up to six decimals.
            packed_width = -(-(width * size * 10000) // side) / 1000000.0
            now, after_product = widths(new_upper, new_lower, packed_width, spacing * factor)
            shift[page] = max(shift[page], float(np.abs(after_product.astype(np.float64) - product.astype(np.float64)).max()))
            moved = was != now
            noise = np.abs(product.astype(np.float64) - np.round(product.astype(np.float64))) < TOLERANCE
            flips[page] += int((moved & noise).sum())
            if (moved & ~noise).any():
                check(False, f'{label}: {int((moved & ~noise).sum())} glyph widths change at {factor}')
                break
            step = np.abs(pitches(new_upper, new_lower, packed_width).astype(np.float64)
                          - pitches(upper, lower, width / 100.0).astype(np.float64))
            worst[page] = max(worst[page], float(step.max()))
            if step.max() >= TOLERANCE:
                check(False, f'{label}: a line step moves {step.max():.5f} px at {factor}')
                break
        if page == 'cp1252':
            # fnt_console held ASCII alone until issue 122 (95 letters, now 216): twice the area.
            allowed = SIDE_160[name] ** 2 * (2 if name == 'fnt_console' else 1)
            check(new_width * new_height <= allowed,
                  f'{label}: {new_width} by {new_height}, KMRP 1.6.0 had {SIDE_160[name]} a side')
        before[page] += side * side * 4
        after[page] += new_width * new_height * 4
        print(f'{label:24} {side:5} -> {new_width:5} x {new_height:5}')
    mb = 2 ** 20
    print(f'At the bake size, KMRP 1.6.0 (Windows-1252 alone): {sum(s * s * 4 for s in SIDE_160.values()) / mb:.0f} MB')
    shipped = sum(s * s * 4 for s in SIDE_160.values())
    for page in PAGES:
        print(f'{page}: {before[page] / mb:.0f} MB of atlases before packing, {after[page] / mb:.0f} MB after; '
              f'{flips[page]} glyph widths at whole-pixel float noise differ (all sizes tested); '
              f'line steps within {worst[page]:.6f} px, widths before truncation within {shift[page]:.6f} px')
        check(after[page] <= shipped, f'{page}: {after[page] / mb:.0f} MB, more than KMRP 1.6.0\'s {shipped / mb:.0f} MB')
    for page in PAGES:
        check(shift[page] < TOLERANCE, f'{page}: a width moves {shift[page]:.6f} px before truncation')
    print(f'{len(failures)} failure(s)')
    return 1 if failures else 0


if __name__ == '__main__':
    raise SystemExit(main())
