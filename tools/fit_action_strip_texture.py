#!/usr/bin/env python3
"""Centre lbl_mimidbot.tga's four shapes on the HUD's four action slots.

LBL_MOULDING3 stretches this 384x192 texture over its whole extent, and the texture
draws one dark capsule behind each action slot (BTN_ACTION0..3). Like the boxes
behind the menu buttons (build_menubg_texture.py), the shapes are only right where
they follow the slots as the screen shows them.

The module places the mouse and keyboard HUD at every size from the 3440x1440 HUD
(K1PcHud.cpp, K1PcHudLayout.inc from SOURCE), scaled about its corner by the screen's
height and by the HUD Size page, so LBL_MOULDING3 and the slots keep SOURCE's
proportions everywhere: four 74 px slots 94 px apart on a 356 px strip. The art came
with gaps of 30, 24 and 30 texture pixels, made for the game's own spacing, so its
shapes sat off SOURCE's evenly spaced slots by -1.7, +1.6, -0.6 and +2.7 px at
3440x1440 and 50%, about twice that with the HUD at 4K and a larger size (issue 128).

This moves each shape, whole and unchanged, to the column that centres it on its
slot, to the nearest texture pixel (0.46 px at 3440x1440). It never redraws the art,
so a second run changes nothing; `--check` fails while any shape is more than half
a texture pixel off its slot.

    python tools/fit_action_strip_texture.py            rewrites TEXTURE in place
    python tools/fit_action_strip_texture.py --check    fails if TEXTURE is not centred

Documentation standard: see `docs/documentation-standard.md`.
"""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

from pykotor.resource.formats.gff import read_gff

ROOT = Path(__file__).resolve().parents[1]
# The HUD the run-time table is read from (build_pc_hud.SOURCE).
SOURCE = ROOT / "assets" / "override-3440x1440" / "mipc210x7.gui"
TEXTURE = ROOT / "assets" / "override-3440x1440" / "lbl_mimidbot.tga"
STRIP_TAG = "LBL_MOULDING3"
SLOT_TAGS = ("BTN_ACTION0", "BTN_ACTION1", "BTN_ACTION2", "BTN_ACTION3")
HEADER = 18


def slot_centres(path: Path) -> list[float]:
    """Each slot's centre as a share of LBL_MOULDING3's width, left to right."""
    controls = read_gff(path).root.get_list("CONTROLS")
    extents = {}
    for control in controls:
        tag = control.get_string("TAG")
        if tag == STRIP_TAG or tag in SLOT_TAGS:
            extent = control.get_struct("EXTENT")
            extents[tag] = (extent.get_int32("LEFT"), extent.get_int32("WIDTH"))
    missing = [tag for tag in (STRIP_TAG, *SLOT_TAGS) if tag not in extents]
    if missing:
        raise ValueError(f"{path}: no {', '.join(missing)}")
    origin, span = extents[STRIP_TAG]
    return sorted((left + width / 2 - origin) / span for left, width in (extents[t] for t in SLOT_TAGS))


def read_tga(data: bytes) -> tuple[int, int, bytes]:
    """(width, height, pixels) of an uncompressed 32-bit TGA with no ID or colour map."""
    id_length, map_type, kind, _, _, _, _, _, width, height, bits, _ = struct.unpack_from("<BBBHHBHHHHBB", data, 0)
    if (id_length, map_type, kind, bits) != (0, 0, 2, 32):
        raise ValueError("not an uncompressed 32-bit TGA without an ID or colour map")
    return width, height, data[HEADER:HEADER + width * height * 4]


def shapes(width: int, height: int, pixels: bytes) -> list[tuple[int, int]]:
    """The runs of columns with any alpha: [first, last + 1) each."""
    used = [any(pixels[(y * width + x) * 4 + 3] for y in range(height)) for x in range(width)]
    runs, start = [], None
    for x, on in enumerate(used + [False]):
        if on and start is None:
            start = x
        elif not on and start is not None:
            runs.append((start, x))
            start = None
    return runs


def shifts(data: bytes) -> list[int]:
    """How many texture pixels each shape must move to sit centred on its slot."""
    width, height, pixels = read_tga(data)
    found = shapes(width, height, pixels)
    centres = slot_centres(SOURCE)
    if len(found) != len(centres):
        raise ValueError(f"{TEXTURE.name}: {len(found)} shapes for {len(centres)} slots")
    return [round(share * width - (first + last) / 2) for (first, last), share in zip(found, centres)]


def fitted(data: bytes) -> bytes:
    width, height, pixels = read_tga(data)
    moved = bytearray(len(pixels))     # transparent black, as the gaps already are
    found = shapes(width, height, pixels)
    for (first, last), shift in zip(found, shifts(data)):
        if first + shift < 0 or last + shift > width:
            raise ValueError(f"a shape would leave the texture: columns {first}..{last - 1} by {shift}")
        for y in range(height):
            row = y * width * 4
            moved[row + (first + shift) * 4:row + (last + shift) * 4] = pixels[row + first * 4:row + last * 4]
    placed = shapes(width, height, bytes(moved))
    if len(placed) != len(found):
        raise ValueError("two shapes would touch")
    end = HEADER + width * height * 4
    return data[:HEADER] + bytes(moved) + data[end:]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true", help=f"fail if {TEXTURE.name} is not centred on {SOURCE.name}'s slots")
    args = parser.parse_args()

    data = TEXTURE.read_bytes()
    moves = shifts(data)
    if args.check:
        current = not any(moves)
        print(f"{TEXTURE.name}: {'centred on the slots' if current else f'NOT centred on {SOURCE.name} (moves {moves})'}")
        return 0 if current else 1
    if not any(moves):
        print(f"{TEXTURE.name}: already centred on {SOURCE.name}'s slots")
        return 0
    TEXTURE.write_bytes(fitted(data))
    print(f"Wrote {TEXTURE}: shapes moved by {moves} texture pixels, centred on {SOURCE.name}'s slots")
    return 0


if __name__ == "__main__":
    sys.exit(main())
