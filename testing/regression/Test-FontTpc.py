#!/usr/bin/env python3
"""KMRP's font atlas as a TPC (K1FontTpc.h); no game. Issue 133, 2026-12-08.

Where the player's Override has a font name as a .tpc (the Czech translation ships 14), the
module shows HD Font's or Original Font's atlas for that name as a .tpc too, as the game
prefers a .tpc to a .tga wherever each is: until then the translation's .tpc won the picture
and KMRP's .txi the letter places, and every screen drew garbage. The header's code is run on
files (font_tpc_harness.cpp) and the TPC read back here, independently:

  * the header: data size 0 (uncompressed), alpha-test 0, the TGA's width and height,
    encoding 4 (RGBA), one mip, the rest of the 128 bytes zero;
  * the pixels: every RGBA texel the TGA's (its BGRA turned round), rows bottom up, from a
    TGA stored bottom up (as assets/hd-original-fonts' are) and from one stored top down;
  * the TXI's text after the pixels, byte for byte, as a TPC carries its own;
  * a glyph read from the TPC with the TXI's corners, as the game reads a TPC, is the glyph
    read from the TGA (A, the Czech r with caron, the d with caron);
  * refused, with nothing made: a 24-bit TGA, a run-length TGA, a truncated one.

First the reading is checked against a TPC with its red and blue swapped and one with its rows
the wrong way: both must fail, so a check that passes everything is caught.
"""
from __future__ import annotations

import struct
import subprocess
import sys
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall        # noqa: E402

ATLASES = ROOT / 'assets/hd-original-fonts'
FONTS = ['dialogfont16x16', 'fnt_d16x16b', 'fnt_console', 'dialogfont32x32']
GLYPHS = [ord('A'), 0xF8, 0xEF]     # A; cp1250's r and d with caron


def harness(out: Path) -> Path:
    vc = vcvarsall()
    exe = out / 'font-tpc.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/font_tpc_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    return exe


def tga_rgba(data: bytes) -> np.ndarray:
    """The TGA's texels as RGBA, row 0 at the bottom."""
    width, height = struct.unpack_from('<HH', data, 12)
    start = 18 + data[0]
    bgra = np.frombuffer(data, np.uint8, width * height * 4, start).reshape(height, width, 4)
    rows = bgra[::-1] if data[17] & 0x20 else bgra
    return rows[..., [2, 1, 0, 3]]


def tpc_rgba(data: bytes) -> np.ndarray:
    width, height = struct.unpack_from('<HH', data, 8)
    return np.frombuffer(data, np.uint8, width * height * 4, 128).reshape(height, width, 4)


def corners(txi: bytes):
    lines = txi.decode('latin-1').splitlines()

    def block(key):
        for i, line in enumerate(lines):
            if line.strip().lower().startswith(key):
                n = int(line.split()[1])
                return [tuple(float(v) for v in lines[i + 1 + k].split()[:2]) for k in range(n)]
        raise ValueError(key)
    return block('upperleftcoords'), block('lowerrightcoords')


def glyph(bottom_up: np.ndarray, upper, lower, code: int) -> np.ndarray:
    """A glyph's cell as the game reads it: v counts up from the bottom row."""
    height, width = bottom_up.shape[:2]
    x0, x1 = round(upper[code][0] * width), round(lower[code][0] * width)
    y0, y1 = round(lower[code][1] * height), round(upper[code][1] * height)
    return bottom_up[y0:y1, x0:x1]


def problems(tga: bytes, txi: bytes, tpc: bytes) -> list[str]:
    found = []
    width, height = struct.unpack_from('<HH', tga, 12)
    if len(tpc) != 128 + width * height * 4 + len(txi):
        return [f'size {len(tpc)}, not {128 + width * height * 4 + len(txi)}']
    size, alpha, w, h, encoding, mips = struct.unpack_from('<IfHHBB', tpc, 0)
    if (size, alpha, w, h, encoding, mips) != (0, 0.0, width, height, 4, 1):
        found.append(f'header {(size, alpha, w, h, encoding, mips)}')
    if any(tpc[14:128]):
        found.append('header bytes 14 to 127 not zero')
    source, made = tga_rgba(tga), tpc_rgba(tpc)
    if not np.array_equal(source, made):
        found.append(f'{int((source != made).any(-1).sum())} texels differ')
    if tpc[128 + width * height * 4:] != txi:
        found.append('the TXI after the pixels is not the TXI')
    upper, lower = corners(txi)
    for code in GLYPHS:
        a, b = glyph(source, upper, lower, code), glyph(made, upper, lower, code)
        if a.size == 0 or not a[..., 3].any():
            found.append(f'glyph {code:#x} is empty in the TGA')
        elif not np.array_equal(a, b):
            found.append(f'glyph {code:#x} differs')
    return found


def top_down(tga: bytes) -> bytes:
    """The same picture stored top down."""
    width, height = struct.unpack_from('<HH', tga, 12)
    start = 18 + tga[0]
    rows = np.frombuffer(tga, np.uint8, width * height * 4, start).reshape(height, width, 4)
    head = bytearray(tga[:start])
    head[17] |= 0x20
    return bytes(head) + rows[::-1].tobytes() + tga[start + width * height * 4:]


def main() -> int:
    out = ROOT / 'build/font-tpc-check'
    out.mkdir(parents=True, exist_ok=True)
    failures = []

    def check(ok: bool, what: str) -> None:
        print(('PASS ' if ok else 'FAIL ') + what)
        if not ok:
            failures.append(what)

    exe = harness(out)
    jobs = []
    for font in FONTS:
        tga = (ATLASES / f'{font}.tga').read_bytes()
        txi = (ATLASES / 'cp1250' / f'{font}.txi').read_bytes()
        for name, data in ((f'{font}-bottom-up', tga), (f'{font}-top-down', top_down(tga))):
            (out / f'{name}.tga').write_bytes(data)
            (out / f'{name}.txi').write_bytes(txi)
            jobs.append((name, data, txi, True))
    # A coloured atlas, every texel a different colour: the fonts are white, so red and blue
    # turned round would pass on them unseen.
    rng = np.random.default_rng(133)
    colour = rng.integers(1, 256, (256, 256, 4), dtype=np.uint8)
    head = bytearray(18); head[2] = 2; head[12:16] = struct.pack('<HH', 256, 256); head[16] = 32; head[17] = 8
    coloured = bytes(head) + colour.tobytes()
    txi = (ATLASES / 'cp1250' / 'fnt_console.txi').read_bytes()
    for name, data in (('coloured-bottom-up', coloured), ('coloured-top-down', top_down(coloured))):
        (out / f'{name}.tga').write_bytes(data)
        (out / f'{name}.txi').write_bytes(txi)
        jobs.insert(0, (name, data, txi, True))
    base = (ATLASES / 'fnt_console.tga').read_bytes()
    width, height = struct.unpack_from('<HH', base, 12)
    rgb = bytearray(base[:18]); rgb[16] = 24
    rgb += bytes(width * height * 3)
    rle = bytearray(base); rle[2] = 10
    for name, data in (('refuse-24-bit', bytes(rgb)), ('refuse-run-length', bytes(rle)),
                       ('refuse-truncated', base[:len(base) // 2])):
        (out / f'{name}.tga').write_bytes(data)
        (out / f'{name}.txi').write_bytes(txi)
        jobs.append((name, data, txi, False))

    args = []
    for name, _, _, _ in jobs:
        args += [str(out / f'{name}.tga'), str(out / f'{name}.txi'), str(out / f'{name}.tpc')]
    result = subprocess.run([str(exe)] + args, capture_output=True, text=True, check=True)
    made = result.stdout.split()
    check(len(made) == len(jobs), f'the harness answered for all {len(jobs)} files')

    # The reading must catch a TPC with its channels or rows wrong.
    first = jobs[0]
    good = (out / f'{first[0]}.tpc').read_bytes()
    pixels = tpc_rgba(good)
    swapped = good[:128] + pixels[..., [2, 1, 0, 3]].tobytes() + good[128 + pixels.size:]
    flipped = good[:128] + pixels[::-1].tobytes() + good[128 + pixels.size:]
    check(not problems(first[1], first[2], good), f'{first[0]}: the reading passes the module\'s TPC')
    check(bool(problems(first[1], first[2], swapped)), 'the reading catches red and blue swapped')
    check(bool(problems(first[1], first[2], flipped)), 'the reading catches the rows the wrong way')

    for (name, tga, txi, wanted), answer in zip(jobs, made):
        tpc = (out / f'{name}.tpc').read_bytes()
        if not wanted:
            check(answer == '0' and not tpc, f'{name}: refused, nothing made')
            continue
        found = problems(tga, txi, tpc) if answer == '1' else ['refused']
        check(not found, f'{name}: ' + ('; '.join(found) if found else 'header, pixels, TXI and glyphs right'))

    print(f'{len(failures)} failed' if failures else 'all passed')
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
