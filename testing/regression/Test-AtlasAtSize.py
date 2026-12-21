#!/usr/bin/env python3
"""HD Font's and Original Font's atlases made again at the size they are drawn, every glyph
on whole pixels (K1AtlasAtSize.h); no game. Original Font (the game's letters at their own
size, made larger as well as smaller) is checked the same way at ORIGINAL_SCALES.

The module makes each font's atlas at the size text is drawn (CachedFont and
OverrideFontFitted, K1RuntimeAssets.cpp). For each of the 17 atlases in
assets/hd-original-fonts, each code page's TXI (Windows-1252's and cp1250 to cp1257) and a
spread of drawn sizes, the header's code is run on the files (atlas_at_size_harness.cpp) and
checked:

  * the atlas is a square, a power of two a side: the engine takes texturewidth for its
    height too (Draw steps lines by v span x texturewidth, 0x0045AA88);
  * every corner is a whole texel (u and v times the side, read as the engine reads them,
    single precision);
  * every glyph is a whole number of pixels wide as the line breaker counts it,
    trunc(((u1 - u0) x texturewidth + spacingR) x 100 + 0.25) (0x0045A552), and as Draw
    advances, the same product untruncated (0x0045AF6F): never more than WHOLE px from it.
    Until 2026-12-08 the two differed by a glyph's fraction, and lines the breaker filled
    ran past their box (694 to 712 px in a 688 px reply row at 800x600);
  * every glyph is within half a pixel of its exact width at that size, the same for
    every place sharing a cell;
  * every cell is the same height, its source's times the scale rounded up (no glyph's
    foot cut: the underscore lost a third of its ink when it was rounded to the nearest),
    so every line steps the same (Draw takes the line's first character's v span);
  * no two cells touch (2 texels apart);
  * the letters stand on one line: every glyph's ink is as far down its cell as its
    source's times the scale (its middle top to bottom within VERTICAL texel), so each
    glyph is drawn the same distance below the line's top, its cell's top a whole texel.
    Until 2026-12-08 a cell's top was a different fraction of a texel for each row of the
    atlas, and a glyph moved a pixel with it (e one pixel below n at 800x600);
  * the ink is where it was across: each glyph's alpha mass is its source's times the
    scale squared (within 3%), and its ink's middle across within 0.6 texel of the
    source's, scaled and centred.

Actual drawn sizes at 3840x2160 (issue 147) are checked whole-pixel, with a fractional control.

The checks are first run on fnt_d16x16b made the old way (the whole atlas scaled by 1/6, as
at 800x600): the width check and the corner check must both fail on it, so a check that
passes everything is caught.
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
FONTS = ['dialogfont10x10', 'dialogfont10x10a', 'dialogfont10x10b', 'dialogfont12x16', 'dialogfont16x16',
         'dialogfont16x16a', 'dialogfont16x16b', 'dialogfont32x32', 'fnt_console', 'fnt_credits', 'fnt_creditsa',
         'fnt_creditsb', 'fnt_d10x10b', 'fnt_d16x16', 'fnt_d16x16a', 'fnt_d16x16b', 'fnt_dialog16x16']
# Drawn size over the bake size: 1/6 (the original size, 600 lines at 100%), 0.4 (1440 lines),
# and others between that give every kind of fraction.
SCALES = [1 / 6, 0.1, 0.1371, 0.2213, 0.3, 0.4, 0.4567, 0.6, 0.83]
# Original Font's drawn size over its own, for fnt_d16x16b (fontheight 0.19) at the default
# text size: 0.16 at 600 lines (0.8421), 0.22 at 990 (1.1579), 0.24 at 1080 (1.2632), 0.32 at
# 1440 (1.6842), 0.40 at 1800 (2.1053), 0.48 at 2160 (2.5263); and its own size (1).
ORIGINAL_SCALES = [0.8421, 1.0, 1.1579, 1.2632, 1.6842, 2.1053, 2.5263]
WHOLE = 0.002          # px a drawn width may be from its whole number (float rounding)
VERTICAL = 0.25        # texels a glyph's middle top to bottom may move (resampling and
                       # rounding to bytes alone: a thin underscore at a tenth of its size)


def harness(out: Path) -> Path:
    vc = vcvarsall()
    exe = out / 'atlas-at-size.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/atlas_at_size_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    return exe


def read_txi(path: Path):
    """Header values, and the corners as numbers."""
    lines = [l.split() for l in path.read_text(encoding='latin-1').splitlines() if l.strip()]
    head = {l[0]: l[1] for l in lines if len(l) == 2}
    up = next(i for i, l in enumerate(lines) if l[0] == 'upperleftcoords')
    lo = next(i for i, l in enumerate(lines) if l[0] == 'lowerrightcoords')
    n = int(lines[up][1])
    return (head, [tuple(map(float, lines[up + 1 + c][:2])) for c in range(n)],
            [tuple(map(float, lines[lo + 1 + c][:2])) for c in range(n)])


def products(upper, lower, head):
    """Each place's width as Draw takes it and as the breaker counts it, in single precision."""
    f = np.float32
    tw, sr = f(float(head['texturewidth'])), f(float(head.get('spacingR', '0')))
    span = np.array([f(u1) - f(u0) for (u0, _), (u1, _) in zip(upper, lower)], dtype=np.float32)
    drawn = (span * tw + sr) * f(100.0)
    return drawn, np.trunc(drawn + f(0.25))


def at_height(source: Path, scale: float, target: Path) -> None:
    """The TXI as the module has it before the atlas is made (FontTxiAtHeight): fontheight
    the size drawn, baselineheight, texturewidth, spacingR and spacingB times the scale."""
    out = []
    for line in source.read_text(encoding='latin-1').splitlines():
        parts = line.split()
        if len(parts) == 2 and parts[0] in ('fontheight', 'baselineheight', 'texturewidth', 'spacingR', 'spacingB'):
            line = f'{parts[0]} {float(parts[1]) * scale:.6f}'
        out.append(line)
    target.write_text('\n'.join(out) + '\n', encoding='latin-1', newline='\n')


def at_sized(source: Path, sized, own, target: Path) -> None:
    """The TXI as FontTxiAtHeight makes it (K1RuntimeAssets.cpp), drawn at `sized` px."""
    factor = float(sized) / float(own)
    out = []
    for line in source.read_text(encoding='latin-1').splitlines():
        parts = line.split()
        if len(parts) >= 2 and parts[0] in ('fontheight', 'baselineheight', 'texturewidth', 'spacingR', 'spacingB'):
            try:
                value = float(parts[1])
                line = f'{parts[0]} {float(sized) if parts[0] == "fontheight" else value * factor:.6f}'
            except ValueError:
                pass
        out.append(line)
    target.write_text('\n'.join(out) + '\n', encoding='latin-1', newline='\n')


def cell_height(source_height, scale):
    """Build's cell height: source height times scale, rounded up past 1e-6 (issue 147)."""
    height = source_height * scale
    return max(1, int(np.ceil(height - height * 1e-6)))


def boxes(upper, lower, side):
    return [(round(u0 * side), round((1 - v0) * side), round(u1 * side), round((1 - v1) * side))
            for (u0, v0), (u1, v1) in zip(upper, lower)]


def run(exe: Path, out: Path, jobs):
    sides = []
    for start in range(0, len(jobs), 6):
        batch = jobs[start:start + 6]
        args = [str(exe)] + [str(p) for job in batch for p in job]
        result = subprocess.run(args, cwd=out, check=True, capture_output=True, text=True)
        sides += [int(v) for v in result.stdout.split()]
    return sides


def main() -> int:
    sys.stdout.reconfigure(encoding='utf-8')
    failures = []

    def check(ok: bool, what: str) -> None:
        if not ok:
            print('FAIL  ' + what)
            failures.append(what)

    out = ROOT / 'build/atlas-at-size-check'
    out.mkdir(parents=True, exist_ok=True)
    exe = harness(out)

    # The checker against the old way: fnt_d16x16b at 800x600, the whole atlas scaled by
    # 1/6 (its texturewidth the rounded side over 100), as the module made it until that day.
    head, upper, lower = read_txi(ATLASES / 'fnt_d16x16b.txi')
    side = Image.open(ATLASES / 'fnt_d16x16b.tga').size[0]
    old = dict(head, texturewidth=f'{round(side / 6) / 100:.6f}')
    drawn, counted = products(upper, lower, old)
    used = np.array([u1 > u0 for (u0, _), (u1, _) in zip(upper, lower)])
    check(bool((np.abs(drawn - counted)[used] > WHOLE).any()),
          'the width check finds the fractional widths of the old way (known positive)')
    fitted = round(side / 6)
    f = np.float32
    old_corners = np.array([[f(u) * f(fitted), f(v) * f(fitted)] for (u, v) in upper + lower], dtype=np.float64)
    check(bool((old_corners != np.round(old_corners)).any()),
          'the corner check finds the cells between texels of the old way (known positive)')

    jobs, meta = [], []
    for name in FONTS:
        for page in PAGES:
            txi = ATLASES / f'{name}.txi' if page == 'cp1252' else ATLASES / page / f'{name}.txi'
            for k, scale in enumerate(SCALES):
                stem = out / f'{name}-{page}-{k}'
                sized = out / f'{name}-{page}-{k}-in.txi'
                at_height(txi, scale, sized)
                jobs.append((ATLASES / f'{name}.tga', sized, f'{scale:.9f}', '1', stem.with_suffix('.tga'),
                             stem.with_suffix('.txi')))
                meta.append((name, page, scale, txi))
    # fnt_galahad14 is made at build time from the game's own letters and never committed
    # (build_native_assets.hd_original); its TXI has a blank line after every line, which a
    # first build of the header did not read, so the module lost every font (2026-12-08).
    galahad = ROOT / 'build/native-runtime/hd-original-fonts/fnt_galahad14'
    if galahad.with_suffix('.tga').exists():
        for k, scale in enumerate(SCALES):
            stem = out / f'fnt_galahad14-cp1252-{k}'
            sized = out / f'fnt_galahad14-cp1252-{k}-in.txi'
            at_height(galahad.with_suffix('.txi'), scale, sized)
            jobs.append((galahad.with_suffix('.tga'), sized, f'{scale:.9f}', '1', stem.with_suffix('.tga'),
                         stem.with_suffix('.txi')))
            meta.append(('fnt_galahad14', 'cp1252', scale, galahad.with_suffix('.txi')))
    else:
        print('fnt_galahad14 not built (build/native-runtime/hd-original-fonts): not checked')
    # Original Font, the game's own letters at their own size (build_original_fonts.py, made at
    # build time, never committed), made larger as well as smaller: Windows-1252 only, the one
    # code page it has. Until 2026-12-08 the module scaled only its TXI, and its widths were
    # fractions (its lines past the reply row at 800x600, like HD Font's).
    original = ROOT / 'build/native-runtime/original-fonts'
    if (original / 'kmrfog00.tga').exists():
        for i in range(18):
            source = original / f'kmrfog{i:02d}'
            for k, scale in enumerate(ORIGINAL_SCALES):
                stem = out / f'kmrfog{i:02d}-cp1252-{k}'
                sized = out / f'kmrfog{i:02d}-cp1252-{k}-in.txi'
                at_height(source.with_suffix('.txi'), scale, sized)
                jobs.append((source.with_suffix('.tga'), sized, f'{scale:.9f}', '1', stem.with_suffix('.tga'),
                             stem.with_suffix('.txi')))
                meta.append((f'kmrfog{i:02d}', 'cp1252', scale, source.with_suffix('.txi')))
    else:
        print('Original Font not built (build/native-runtime/original-fonts): not checked')
    sides = run(exe, out, jobs)
    check(len(sides) == len(jobs), f'the harness answered for all {len(jobs)} atlases')

    sources = {}
    widest = worst_y = 0.0
    for job, (name, page, scale, txi), size in zip(jobs, meta, sides):
        label = f'{name} {page} x{scale:.4f}'
        if size < 1:
            check(False, f'{label}: made')
            continue
        if name not in sources:
            sources[name] = np.asarray(Image.open(job[0]).convert('RGBA')).astype(np.float64)
        src = sources[name]
        src_side = src.shape[0]
        new = np.asarray(Image.open(job[4]).convert('RGBA')).astype(np.float64)
        head, upper, lower = read_txi(job[5])
        src_head, src_upper, src_lower = read_txi(txi)
        check(new.shape[0] == size and new.shape[1] == size and size & (size - 1) == 0,
              f'{label}: {new.shape[1]} by {new.shape[0]}, a square of {size}, a power of two')
        f = np.float32
        corners = np.array([[f(u) * f(size), f(v) * f(size)] for (u, v) in upper + lower], dtype=np.float64)
        check(bool((corners == np.round(corners)).all()), f'{label}: every corner a whole texel')
        drawn, counted = products(upper, lower, head)
        used = np.array([u1 > u0 for (u0, _), (u1, _) in zip(upper, lower)])
        miss = np.abs(drawn.astype(np.float64) - counted)[used]
        widest = max(widest, float(miss.max()) if miss.size else 0.0)
        check(bool((miss <= WHOLE).all()), f'{label}: {int((miss > WHOLE).sum())} widths not whole pixels '
                                           f'(worst {miss.max():.4f})')
        # Against the exact width at this size: the source's width times the scale, and
        # spacingR, which the module scales first (FontTxiAtHeight), on its whole pixel.
        src_boxes = boxes(src_upper, src_lower, src_side)
        spacing = round(float(src_head.get('spacingR', '0')) * scale * 100)
        check(abs(float(head.get('spacingR', '0')) * 100 - spacing) < 1e-4,
              f'{label}: spacingR {head.get("spacingR")}, {spacing} px wanted')
        exact = np.array([(r - l) * scale + spacing for l, t, r, b in src_boxes])
        off = np.abs(counted.astype(np.float64) - exact)[used]
        check(bool((off <= 0.5 + 1e-6).all()), f'{label}: a width {off.max():.3f} px from its exact one')
        new_boxes = boxes(upper, lower, size)
        heights = {b - t for (l, t, r, b), u in zip(new_boxes, used) if u}
        check(len(heights) <= 1, f'{label}: cell heights {sorted(heights)}, the line step must be one')
        src_heights = {b - t for (l, t, r, b), u in zip(src_boxes, used) if u}
        if len(heights) == 1 and len(src_heights) == 1:
            want_h = cell_height(next(iter(src_heights)), scale)
            check(heights == {want_h}, f'{label}: cells {heights} tall, {want_h} wanted (rounded up)')
        seen = np.zeros((size + 2, size + 2), dtype=np.uint8)
        for l, t, r, b in set(nb for nb, u in zip(new_boxes, used) if u):
            seen[t:b + 2, l:r + 2] += 1
        check(seen.max() <= 1, f'{label}: two cells touch')
        # The ink where it was: mass, and its middle across.
        for code in range(len(upper)):
            if not used[code]:
                continue
            l, t, r, b = new_boxes[code]
            sl, st, sr, sb = src_boxes[code]
            a_new = new[t:b, l:r, 3]
            a_src = src[st:sb, sl:sr, 3]
            m_src = a_src.sum() * scale * scale
            if m_src < 255 * 4:       # too little ink to weigh (a space, a dot at a tiny size)
                continue
            # A glyph whose ink is wider than its rounded width is narrowed to fit, never cut:
            # its mass is the source's times the scale and that narrowing.
            columns = np.nonzero(a_src.sum(axis=0) > 0)[0]
            ink = (columns.max() + 1 - columns.min()) * scale
            narrowed = min(1.0, (r - l) / ink)
            m_src *= narrowed
            m_new = a_new.sum()
            if abs(m_new - m_src) > 0.03 * m_src + 255:
                check(False, f'{label}: place {code} ink {m_new / 255:.1f} against {m_src / 255:.1f}')
                break
            xs_new = (a_new.sum(axis=0) * (np.arange(r - l) + 0.5)).sum() / max(m_new, 1)
            xs_src = (a_src.sum(axis=0) * (np.arange(sr - sl) + 0.5)).sum() / max(a_src.sum(), 1)
            want = xs_src * scale + ((r - l) - (sr - sl) * scale) / 2
            # Centred, or moved by at most the half texel that keeps its ink inside.
            if abs(xs_new - want) > (0.6 if narrowed == 1.0 else 1.0):
                check(False, f'{label}: place {code} ink middle {xs_new:.2f}, {want:.2f} wanted')
                break
            ys_new = (a_new.sum(axis=1) * (np.arange(b - t) + 0.5)).sum() / max(m_new, 1)
            ys_src = (a_src.sum(axis=1) * (np.arange(sb - st) + 0.5)).sum() / max(a_src.sum(), 1)
            worst_y = max(worst_y, abs(ys_new - ys_src * scale))
            if abs(ys_new - ys_src * scale) > VERTICAL:
                check(False, f'{label}: place {code} ink {ys_new:.3f} down its cell, {ys_src * scale:.3f} wanted')
                break
    main_atlases = len(jobs)
    # Issue 147: drawn sizes at 3840x2160, and a +1e-4 fractional control.
    cases = [('fnt_d16x16b', 2160, 69, 0.66, 66, False), ('fnt_d16x16b', 2160, 70, 0.67, 67, False),
             ('fnt_credits', 2160, 69, 0.26222223, 118, False), ('fnt_d16x16b', 2160, None, 0.66, 67, True)]
    jobs, meta = [], []
    for name, lines, percent, sized, expected_px, control in cases:
        source = ATLASES / f'{name}.txi'
        head, upper, lower = read_txi(source)
        own, sized_f = np.float32(float(head['fontheight'])), np.float32(sized)
        src_h = next(iter({b - t for l, t, r, b in boxes(upper, lower, Image.open(ATLASES / f'{name}.tga').size[0]) if r > l}))
        drawn = np.float32(sized_f * np.float32(lines) / np.float32(480.0)) if name == 'fnt_credits' else sized_f
        if not control:
            check(abs(float(drawn) * 100 - expected_px) < 1e-4,
                  f'{name} {lines} lines {percent}%: drawn {float(drawn):.8f} px, {expected_px} wanted')
        scale_arg = (66.0 + 1e-4) / src_h if control else float(np.float32(drawn / own))
        metric_arg = float(np.float32(sized_f / drawn)) if name == 'fnt_credits' else 1.0
        label = 'control +1e-4' if control else f'{name} {lines} lines {percent}%'
        stem = out / ('control' if control else f'drawn-{name}-{lines}-{percent}')
        tin = stem.with_name(stem.name + '-in.txi')
        at_sized(source, sized_f, own, tin)
        jobs.append((ATLASES / f'{name}.tga', tin, f'{scale_arg:.17g}', f'{metric_arg:.17g}',
                     stem.with_suffix('.tga'), stem.with_suffix('.txi')))
        meta.append((label, expected_px, src_h * scale_arg, 66.0 * (1 + 1e-6) if control else expected_px + 1e-6))
    sides = run(exe, out, jobs)
    check(len(sides) == len(jobs), f'the harness answered for all {len(jobs)} drawn-size/control atlases')
    for job, (label, expected_px, raw, least_raw), size in zip(jobs, meta, sides):
        if size < 1:
            check(False, f'{label}: made')
            continue
        _, upper, lower = read_txi(job[5])
        used = np.array([u1 > u0 for (u0, _), (u1, _) in zip(upper, lower)])
        heights = {b - t for (l, t, r, b), u in zip(boxes(upper, lower, size), used) if u}
        check(heights == {expected_px}, f'{label}: cell heights {sorted(heights)}, {expected_px} wanted')
        check(raw > least_raw, f'{label}: raw height {raw:.8f} is not above {least_raw:.8f} (regression)')
    print(f'{main_atlases} atlases made; widths within {widest:.5f} px of whole pixels; '
          f'glyphs within {worst_y:.4f} texel of their place top to bottom')
    print(f'{len(cases)} drawn-size cases checked')
    print(f'{len(failures)} failure(s)')
    return 1 if failures else 0


if __name__ == '__main__':
    raise SystemExit(main())
