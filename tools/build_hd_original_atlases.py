#!/usr/bin/env python3
"""HD Original's atlases rendered from the KMRP Original HD fonts.

The (New) Original HD Font's 17 atlases (assets/hd-original-fonts) are drawn from the
11 OTF files in fonts/otf, KMRP's own fonts under the SIL Open Font License 1.1
(fonts/README.md). Until 2026-10-22 they were rendered from Bank Gothic Medium and
Helvetica by tools/build_hd_original_fonts.py; the fonts in fonts/otf were redrawn from
those atlases as straight lines, corners and arcs, so no other foundry's file is needed
any more. That tool, the OTF tracer tools/build_hd_original_otf.py and the old HD font's
tools were deleted on 2026-12-06; the few parts this one used are below.

Each atlas keeps its TXI exactly: the same cells, positions, sizes, spacing and
baseline. Every cell whose character the font has is rendered again with exact area
coverage (each pixel the fraction of it inside the outline), its letter standing on the
baseline the stock font sets (as the fonts were measured); the rest keep their pixels.
fnt_console, the HUD's font, gets its black ring (outlined()).

Usage:
    python tools/build_hd_original_atlases.py            write assets/hd-original-fonts
    python tools/build_hd_original_atlases.py --check    compare only, write nothing
"""

from __future__ import annotations

import argparse
import math
import re
import sys
import unicodedata
from pathlib import Path

import numpy as np
from fontTools.pens.recordingPen import RecordingPen
from fontTools.ttLib import TTFont
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
# The fonts and their redraw tools: in the KOTOR-KMRP Font Converter repository since 2026-11-08.
from font_converter_checkout import font_converter_root  # noqa: E402
FONT_REPO = font_converter_root()
sys.path.insert(0, str(FONT_REPO / "fonts" / "tools"))
from build_scaled_fonts import FONT_RESREFS, write_tga  # noqa: E402
import area  # noqa: E402  (fonts/tools/area.py: exact area coverage)

ATLASES = ROOT / "assets/hd-original-fonts"
FONTS = FONT_REPO / "fonts/otf"
ORIGINALS = ROOT / "build/native-runtime/original-fonts"
# HD Original is drawn at six times the original fonts' size (hd_font_sizes.HD_BAKE_SCALE).
SCALE = 6.0

# What each file in fonts/otf is for in the game: the text it draws, and the game's fonts
# that hold the same letters (each atlas below is drawn from its file).
USES = {
    "Menu": ("Screen titles and menu buttons", "dialogfont16x16, dialogfont16x16b"),
    "MenuSmall": ("Option lists and small labels in menus", "dialogfont10x10, dialogfont10x10a, dialogfont16x16a"),
    "MenuSmallB": ("Tabs and small bold labels in menus", "dialogfont10x10b"),
    "MenuMedium": ("Save and load lists, mid-size menu text", "dialogfont12x16"),
    "MenuLarge": ("The largest headings", "dialogfont32x32"),
    "Dialogue": ("What people say in conversations, and subtitles", "fnt_d16x16, fnt_d10x10b"),
    "Descriptions": ("Your reply choices, and item, skill and power descriptions", "fnt_d16x16b"),
    "Light": ("The journal and other longer reading", "fnt_d16x16a, fnt_creditsa, fnt_dialog16x16"),
    "Console": ("The HUD: credits, level and XP numbers in play", "fnt_console"),
    "Credits": ("Job titles in the end credits", "fnt_credits"),
    "CreditsBold": ("Names in the end credits", "fnt_creditsb"),
}

# Fonts the original draws with a black outline round every letter, and its width in the
# original's pixels. Measured from the stock atlases: fnt_console's white strokes, two
# pixels wide, stand in a one-pixel black ring that fills the corners too (black, alpha
# 204 to 255); 70% of its ink is that ring. No other text font has one. HD Original had
# none until 2026-10-21, when a player pointed out the HUD's numbers need it to read
# over any map (the maintainer agreed).
OUTLINED = {"fnt_console": 1.0}

# The code page the game's text is in: the character each slot holds.
SLOT_ENCODING = "cp1252"


def slot_character(index: int) -> str | None:
    """The character slot `index` holds, or None for a control code or a byte the
    code page leaves undefined (0x81, 0x8D, 0x8F, 0x90, 0x9D): blank cells. The
    soft hyphen (0xAD) is a character here: the stock atlases draw it as a hyphen."""
    try:
        character = bytes([index]).decode(SLOT_ENCODING) if index < 256 else None
    except UnicodeDecodeError:
        return None
    if character is None or unicodedata.category(character) == "Cc":
        return None
    return character


def read_txi(path: Path):
    """A font TXI's header values and its cells (upper-left x, y, lower-right x, y)."""
    text = path.read_text(encoding="latin-1").replace("\r", "")
    lines = [l.split() for l in text.splitlines() if l.strip()]
    head = {l[0]: float(l[1]) for l in lines if len(l) == 2 and re.match(r"[-\d.]+$", l[1])}
    up = next(i for i, l in enumerate(lines) if l[0] == "upperleftcoords")
    lo = next(i for i, l in enumerate(lines) if l[0] == "lowerrightcoords")
    n = int(head["numchars"])
    cells = [tuple(map(float, lines[up + 1 + c][:2])) + tuple(map(float, lines[lo + 1 + c][:2])) for c in range(n)]
    return head, cells


def stock_baseline(originals: Path, resref: str) -> int:
    """Where the original font's letters stand, in its own pixels from the top of a
    cell: the bottom of H's ink. Read from KMRP's Original Font copy (kmrfogNN, written
    by tools/build_original_fonts.py); the ink is the bright, opaque part of the cell
    (the originals keep a dark outline in alpha)."""
    index = FONT_RESREFS.index(resref)
    image = Image.open(originals / f"kmrfog{index:02d}.tga").convert("RGBA")
    head, cells = read_txi(originals / f"kmrfog{index:02d}.txi")
    x0, y0, x1, y1 = cells[ord("H")]
    W, H = image.size
    cell = image.crop((round(x0 * W), round((1 - y0) * H), round(x1 * W), round((1 - y1) * H)))
    lum = cell.convert("RGB").convert("L")
    mask = Image.eval(cell.getchannel("A"), lambda v: 255 if v > 127 else 0)
    ink = Image.eval(Image.composite(lum, Image.new("L", cell.size, 0), mask),
                     lambda v: 255 if v > 127 else 0)
    return ink.getbbox()[3]


def outlined(cells, positions, atlas_size, radius, report) -> Image.Image:
    """The atlas with each letter in a black ring `radius` pixels wide: white letters over
    their outline, the outline the letter's coverage spread by a disc with a soft edge.
    Kept inside each letter's own cell, like the original's; how often the ring reaches
    the cell's edge is reported as "outline_clipped"."""
    letters = np.zeros((atlas_size, atlas_size), dtype=np.float64)
    ring = np.zeros((atlas_size, atlas_size), dtype=np.float64)
    reach = int(math.ceil(radius + 1))
    offsets = [(dx, dy, min(1.0, max(0.0, radius + 0.5 - math.hypot(dx, dy))))
               for dy in range(-reach, reach + 1) for dx in range(-reach, reach + 1)]
    offsets = [o for o in offsets if o[2] > 0]
    clipped = 0
    for (x, y), cell in zip(positions, cells):
        cov = np.asarray(cell, dtype=np.float64) / 255.0
        h, w = cov.shape
        if not cov.any():
            continue
        spread = np.zeros_like(cov)
        for dx, dy, weight in offsets:
            shifted = np.zeros_like(cov)
            sx0, sx1 = max(0, dx), min(w, w + dx)
            sy0, sy1 = max(0, dy), min(h, h + dy)
            shifted[sy0:sy1, sx0:sx1] = cov[sy0 - dy:sy1 - dy, sx0 - dx:sx1 - dx]
            np.maximum(spread, shifted * weight, out=spread)
        ink = cov > 0.02
        if ink[:, :reach].any() or ink[:, -reach:].any() or ink[:reach].any() or ink[-reach:].any():
            clipped += 1
        letters[y:y + h, x:x + w] = cov
        ring[y:y + h, x:x + w] = spread
    alpha = letters + ring * (1.0 - letters)
    white = np.divide(letters, alpha, out=np.zeros_like(alpha), where=alpha > 0)
    rgba = np.zeros((atlas_size, atlas_size, 4), dtype=np.uint8)
    rgba[..., 0] = rgba[..., 1] = rgba[..., 2] = np.round(white * 255).astype(np.uint8)
    rgba[..., 3] = np.round(alpha * 255).astype(np.uint8)
    report["outline"] = f"{radius:.1f} px"
    report["outline_clipped"] = clipped
    return Image.fromarray(rgba, "RGBA")


def polygons(recording, step):
    """Closed polygons of an outline, its curves cut into pieces about `step` long."""
    out, cur, last = [], [], None
    for op, args in recording:
        if op == "moveTo":
            last = np.array(args[0], float)
            cur = [last]
        elif op == "lineTo":
            last = np.array(args[0], float)
            cur.append(last)
        elif op == "curveTo":
            c1, c2, p = (np.array(a, float) for a in args)
            est = np.linalg.norm(c1 - last) + np.linalg.norm(c2 - c1) + np.linalg.norm(p - c2)
            n = max(2, int(math.ceil(est / step)))
            t = (np.arange(1, n + 1) / n)[:, None]
            u = 1 - t
            cur.extend(u ** 3 * last + 3 * u * u * t * c1 + 3 * u * t * t * c2 + t ** 3 * p)
            last = p
        elif op in ("closePath", "endPath"):
            if len(cur) > 2:
                out.append(np.array(cur))
            cur = []
    return out


def render(resref: str, key: str):
    """The atlas `resref` drawn from KMRP-OriginalHD-<key>.otf: its RGBA pixels and,
    per rendered cell, how far the new letter's coverage is from the old one's."""
    head, cells = read_txi(ATLASES / f"{resref}.txi")
    old = np.asarray(Image.open(ATLASES / f"{resref}.tga").convert("RGBA"))
    H, W = old.shape[:2]
    letters_old = old[..., :3].astype(np.float64).mean(2) / 255 * (old[..., 3] / 255.0)
    font = TTFont(FONTS / f"KMRP-OriginalHD-{key}.otf")
    cmap, glyphs = font.getBestCmap(), font.getGlyphSet()
    cell_h = round(head["fontheight"] * 100)
    upp = font["head"].unitsPerEm / cell_h              # font units per atlas pixel
    baseline = round(stock_baseline(ORIGINALS, resref) * SCALE)
    letters = letters_old.copy()
    cell_images, positions, diffs = [], [], []
    for c, (x0, y0, x1, y1) in enumerate(cells):
        l, t, r, b = round(x0 * W), round((1 - y0) * H), round(x1 * W), round((1 - y1) * H)
        if r <= l or b <= t:
            continue
        ch = slot_character(c)
        g = cmap.get(ord(ch)) if ch not in (None, " ") else None
        if g is not None:
            rp = RecordingPen()
            glyphs[g].draw(rp)
            polys = polygons(rp.value, 0.25 * upp / 10)
            if polys:
                cov = area.coverage(polys, 0, baseline * upp, r - l, b - t, 1 / upp)
                was = letters_old[t:b, l:r]
                ink = (was > 0.02) | (cov > 0.02)
                if ink.any():
                    diffs.append((ch, float(np.abs(cov - was)[ink].mean())))
                letters[t:b, l:r] = cov
        cell_images.append(Image.fromarray(np.round(letters[t:b, l:r] * 255).astype(np.uint8), "L"))
        positions.append((l, t))
    if resref in OUTLINED:
        report = {}
        rgba = np.asarray(outlined(cell_images, positions, W, OUTLINED[resref] * SCALE, report))
    else:
        rgba = np.zeros((H, W, 4), dtype=np.uint8)
        rgba[..., :3] = 255
        rgba[..., 3] = np.round(letters * 255).astype(np.uint8)
    return rgba, diffs


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="compare only, write nothing")
    args = parser.parse_args()
    total = []
    for key, (_, games) in USES.items():
        for resref in (s.strip() for s in games.split(",")):
            rgba, diffs = render(resref, key)
            mean = float(np.mean([d for _, d in diffs])) if diffs else 0.0
            worst = max(diffs, key=lambda d: d[1]) if diffs else ("-", 0.0)
            total.append(mean)
            print(f"{resref:18} from {key:12} {len(diffs):3} letters, mean change {mean * 100:5.2f}% "
                  f"(most: {worst[0]!r} {worst[1] * 100:.1f}%)")
            if not args.check:
                h, w = rgba.shape[:2]
                write_tga(ATLASES / f"{resref}.tga", w, h, rgba.tobytes())
    print(f"{len(total)} atlases, mean change {np.mean(total) * 100:.2f}%" + ("" if args.check else ", written"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
