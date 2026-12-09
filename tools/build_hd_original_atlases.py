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

# The other code pages a KOTOR edition's text can be in (issue 122, 2026-12-06): Central
# European (Polish, Czech, Hungarian...), Cyrillic, Greek, Turkish and Baltic. The game reads
# its text a byte at a time, and each byte is a place in the font's 256, so a game in one of
# these needs the places filled in its code page. Every atlas holds every letter once: the
# Windows-1252 cells where they always were, the letters beyond them in cells below (each
# as wide as its advance, as every cell is). Each code page then has its own TXI
# (CODE_PAGE_DIR/cpNNNN/<resref>.txi) pointing its 256 places at those cells; the atlas is
# the same for all. The module picks the TXI for the game's code page
# (K1RuntimeAssets.cpp, ApplyTextPreferences).
CODE_PAGES = ("cp1250", "cp1251", "cp1253", "cp1254", "cp1257")
CODE_PAGE_DIR = ATLASES

# Places a code page's TXI draws another letter in than the code page has there (2026-12-09).
# Turkish translations made for the game's own fonts, which have no dotless i, write ı as í
# (0xED) and İ as Í (0xCD), and ship fonts that draw ı and İ there: the one a player sent on
# Deadly Stream does, 113,893 of its 276,540 letters from 0x80 up being 0xED and none 0xFD.
# Turkish has no í, so Windows-1254's TXI draws ı and İ in both pairs of places
# (tools/kmrp_codepage.py reads í and Í as Turkish letters to match).
STAND_INS = {"cp1254": {0xED: "ı", 0xCD: "İ"}}


def slot_character(index: int, encoding: str = SLOT_ENCODING) -> str | None:
    """The character slot `index` holds, or None for a control code or a byte the
    code page leaves undefined (0x81, 0x8D, 0x8F, 0x90, 0x9D in Windows-1252): blank cells.
    The soft hyphen (0xAD) is a character here: the stock atlases draw it as a hyphen.
    A STAND_INS place holds the letter it stands in for."""
    if index in STAND_INS.get(encoding, {}):
        return STAND_INS[encoding][index]
    try:
        character = bytes([index]).decode(encoding) if index < 256 else None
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


def next_power_of_two(n: int) -> int:
    p = 1
    while p < n:
        p *= 2
    return p


def pixel_boxes(cells, size):
    """A TXI's cells in the atlas's pixels: left, top, right, bottom (top down)."""
    return [(round(x0 * size), round((1 - y0) * size), round(x1 * size), round((1 - y1) * size))
            for x0, y0, x1, y1 in cells]


def letters_beyond(numchars: int, cmap) -> list[str]:
    """The characters some code page puts in a place that the TXI's own places (Windows-1252,
    `numchars` of them) do not hold, and the font has: the cells added below."""
    have = {slot_character(c) for c in range(numchars)} - {None}
    wanted = set()
    for encoding in (SLOT_ENCODING,) + CODE_PAGES:
        for c in range(256):
            ch = slot_character(c, encoding)
            if ch is not None and ch not in have and ord(ch) in cmap:
                wanted.add(ch)
    return sorted(wanted)


def added_cells(boxes, numchars, chars, widths, cell_h):
    """Cells for `chars` ({character: width}) in rows below the TXI's own, as those are laid
    out: from the left edge, the same gap between cells and between rows. The rows are as
    wide as the atlas the TXI's cells need (a power of two); when the new rows do not fit
    below, the atlas doubles and the rows are laid out again at its width. Returns the cells
    and the atlas's side. The same TXI and font give the same cells, so a second run draws
    the atlas it wrote."""
    own = [b for b in boxes[:numchars] if b[2] > b[0] and b[3] > b[1]]
    gaps = [boxes[c][0] - boxes[c - 1][2] for c in range(1, numchars)
            if boxes[c][1] == boxes[c - 1][1] and boxes[c][0] > boxes[c - 1][2]]
    gap = max(set(gaps), key=gaps.count) if gaps else 4
    tops = sorted({b[1] for b in own})
    pitch = min(b - a for a, b in zip(tops, tops[1:])) if len(tops) > 1 else cell_h + gap
    side = next_power_of_two(max(max(b[2] for b in own), max(b[3] for b in own)))
    while True:
        x, y, out = 0, tops[-1] + pitch, {}
        for ch in chars:
            w = widths[ch]
            if x + w > side:
                x, y = 0, y + pitch
            out[ch] = (x, y, x + w, y + cell_h)
            x += w + gap
        if not out or y + cell_h <= side:
            return out, side
        side *= 2


def render(resref: str, key: str):
    """The atlas `resref` drawn from KMRP-OriginalHD-<key>.otf with every letter of every
    code page (CODE_PAGES): its RGBA pixels, its side, each place's cell in the TXI's own
    code page (Windows-1252, 256 places), the added cells, and per redrawn Windows-1252
    cell how far the new letter's coverage is from the old one's."""
    head, cells = read_txi(ATLASES / f"{resref}.txi")
    # The game's own places only: the TXI this writes has 256, the places past the stock
    # font's (fnt_console's 127, the 255 of dialogfont32x32 and the Light fonts) being
    # added cells. Taken as the font's own, a second run laid the added rows out again
    # below them: the rows moved and fnt_console doubled to 4096 (2026-12-06).
    stock, _ = read_txi(ORIGINALS / f"kmrfog{FONT_RESREFS.index(resref):02d}.txi")
    cells = cells[:int(stock["numchars"])]
    old = np.asarray(Image.open(ATLASES / f"{resref}.tga").convert("RGBA"))
    H, W = old.shape[:2]
    letters_old = old[..., :3].astype(np.float64).mean(2) / 255 * (old[..., 3] / 255.0)
    font = TTFont(FONTS / f"KMRP-OriginalHD-{key}.otf")
    cmap, glyphs = font.getBestCmap(), font.getGlyphSet()
    hmtx, upm = font["hmtx"].metrics, font["head"].unitsPerEm
    cell_h = round(head["fontheight"] * 100)
    upp = upm / cell_h                                  # font units per atlas pixel
    baseline = round(stock_baseline(ORIGINALS, resref) * SCALE)
    numchars = len(cells)
    boxes = pixel_boxes(cells, W)
    ring = round(OUTLINED.get(resref, 0.0) * SCALE)     # fnt_console's cells are wider by its ring
    chars = letters_beyond(numchars, cmap)
    widths = {ch: round(hmtx[cmap[ord(ch)]][0] / upp) + ring for ch in chars}
    added, side = added_cells(boxes, numchars, chars, widths, cell_h)
    side = max(side, W)
    letters = np.zeros((side, side), dtype=np.float64)
    letters[:H, :W] = letters_old
    cell_images, positions, diffs = [], [], []

    def draw(ch, box, compare):
        l, t, r, b = box
        g = cmap.get(ord(ch)) if ch not in (None, " ", " ") else None
        if g is not None:
            rp = RecordingPen()
            glyphs[g].draw(rp)
            polys = polygons(rp.value, 0.25 * upp / 10)
            if polys:
                cov = area.coverage(polys, 0, baseline * upp, r - l, b - t, 1 / upp)
                if compare:
                    was = letters_old[t:b, l:r]
                    ink = (was > 0.02) | (cov > 0.02)
                    if ink.any():
                        diffs.append((ch, float(np.abs(cov - was)[ink].mean())))
                letters[t:b, l:r] = cov
        cell_images.append(Image.fromarray(np.round(letters[t:b, l:r] * 255).astype(np.uint8), "L"))
        positions.append((l, t))

    for c, box in enumerate(boxes):
        if box[2] > box[0] and box[3] > box[1]:
            draw(slot_character(c), box, True)
    for ch, box in added.items():
        draw(ch, box, False)
    if resref in OUTLINED:
        report = {}
        rgba = np.asarray(outlined(cell_images, positions, side, OUTLINED[resref] * SCALE, report))
    else:
        rgba = np.zeros((side, side, 4), dtype=np.uint8)
        rgba[..., :3] = 255
        rgba[..., 3] = np.round(letters * 255).astype(np.uint8)
    # Windows-1252's 256 places: fnt_console's TXI has 127 (ASCII), its other places the
    # added cells; a control code or undefined byte the blank cell of place 0.
    blank = boxes[0]
    own = list(boxes) + [added.get(slot_character(c), blank) for c in range(numchars, 256)]
    return rgba, side, own, added, diffs


def code_page_boxes(own, added, encoding):
    """The 256 places' cells for a game whose text is in `encoding`: a letter Windows-1252
    holds in its own cell, any other in its added cell; a control code or undefined byte
    the blank cell of place 0 (or its Windows-1252 cell, where that is one too)."""
    where = {}
    for c in range(256):
        ch = slot_character(c)
        if ch is not None:
            where.setdefault(ch, c)
    out = []
    for c in range(256):
        ch = slot_character(c, encoding)
        if ch is None:
            out.append(own[c] if slot_character(c) is None else own[0])
        elif ch in where:
            out.append(own[where[ch]])
        else:
            out.append(added.get(ch, own[0]))
    return out


def txi_text(original: str, boxes, side: int) -> str:
    """A TXI with the original's header lines (numchars and texturewidth set to these
    cells and this atlas) and these cells, in the same format."""
    lines = original.replace("\r", "").split("\n")
    up = next(i for i, l in enumerate(lines) if l.split()[:1] == ["upperleftcoords"])
    out = []
    for line in lines[:up]:
        word = line.split()[:1]
        if word == ["numchars"]:
            line = f"numchars {len(boxes)}"
        elif word == ["texturewidth"]:
            line = f"texturewidth {side / 100:.6f}"
        out.append(line)
    out.append(f"upperleftcoords {len(boxes)}")
    out += [f"{l / side:.6f} {1 - t / side:.6f} 0" for l, t, r, b in boxes]
    out.append(f"lowerrightcoords {len(boxes)}")
    out += [f"{r / side:.6f} {1 - b / side:.6f} 0" for l, t, r, b in boxes]
    return "\n".join(out) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="compare only, write nothing")
    args = parser.parse_args()
    total = []
    for key, (_, games) in USES.items():
        for resref in (s.strip() for s in games.split(",")):
            rgba, side, own, added, diffs = render(resref, key)
            mean = float(np.mean([d for _, d in diffs])) if diffs else 0.0
            worst = max(diffs, key=lambda d: d[1]) if diffs else ("-", 0.0)
            total.append(mean)
            print(f"{resref:18} from {key:12} {len(diffs):3} letters, mean change {mean * 100:5.2f}% "
                  f"(most: {worst[0]!r} {worst[1] * 100:.1f}%); {len(added)} added, atlas {side}")
            if args.check:
                continue
            original = (ATLASES / f"{resref}.txi").read_text(encoding="latin-1")
            write_tga(ATLASES / f"{resref}.tga", side, side, rgba.tobytes())
            (ATLASES / f"{resref}.txi").write_bytes(txi_text(original, own, side).encode("latin-1"))
            for encoding in CODE_PAGES:
                folder = CODE_PAGE_DIR / encoding
                folder.mkdir(exist_ok=True)
                boxes = code_page_boxes(own, added, encoding)
                (folder / f"{resref}.txi").write_bytes(txi_text(original, boxes, side).encode("latin-1"))
    print(f"{len(total)} atlases, mean change {np.mean(total) * 100:.2f}%" + ("" if args.check else ", written"))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
