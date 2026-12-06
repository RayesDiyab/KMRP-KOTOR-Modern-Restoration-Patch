#!/usr/bin/env python3
"""Draw lbl_mileftbot.tga, the boxes behind the HUD's eight top-right buttons.

LBL_MENUBG stretches this 1024x128 texture over its whole extent, and the texture
draws one black box under each of the eight buttons (BTN_EQU/INV/CHAR/ABI/MSG/JOU/
MAP/OPT). The boxes are only right where they follow the buttons as the screen
shows them.

Since 2026-10-18 the module places the mouse and keyboard HUD itself at every size
(K1PcHud.cpp), from a table of KMRP's HUD at 3440x1440 (K1PcHudLayout.inc, which
tools/build_pc_hud.py writes from SOURCE below). The button row is scaled by the
screen's height about its corner, and the HUD Size page scales it about the same
corner, so LBL_MENUBG and the buttons keep SOURCE's proportions at every size:
eight 64 px buttons 75 px apart, 4 px in from each end of a 597 px strip. One
texture drawn from SOURCE is therefore right everywhere, and the build ships it
once with the common files.

Until 2026-11-16 the build drew one per resolution from that resolution's own
mipc28x6.gui, which the placing above no longer follows. Every 4:3 set's buttons
overlap there by 1 to 3 px (as in the game's own 800x600 file), so those sets drew
one solid bar, which showed between the placed buttons (measured at 1600x1200: 97.6%
of the texture opaque, alpha 0 only in the two end margins). The widescreen sets
drew boxes narrower than the placed buttons (about 8% at 1920x1080).

Output: a 1024x128 RGBA TGA (image type 2, descriptor 0x08) with a TGA 2.0 footer,
pure black boxes (0,0,0,255), fully transparent gaps (0,0,0,0), a 1 px antialiased
edge on each box side (alpha 236), full texture height.

    python tools/build_menubg_texture.py            writes OUTPUT
    python tools/build_menubg_texture.py --check    fails if OUTPUT is not current
"""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

from pykotor.resource.formats.gff import read_gff

from fix_hud_menubg import BUTTON_TAGS


ROOT = Path(__file__).resolve().parents[1]
# The HUD the run-time table is read from (build_pc_hud.SOURCE).
SOURCE = ROOT / "assets" / "override-3440x1440" / "mipc210x7.gui"
OUTPUT = ROOT / "assets" / "override-3440x1440" / "lbl_mileftbot.tga"

TEXTURE_SIZE = (1024, 128)
EDGE_ALPHA = 236

# Written directly rather than via an imaging library so the build has no
# third-party image dependency. Pixels are BGRA, but every pixel here is pure
# black with a varying alpha, so channel order is moot; the boxes span the full
# texture height, so row order is moot as well.
TGA_FOOTER = b"\x00" * 8 + b"TRUEVISION-XFILE." + b"\x00"


def geometry_from_gui(path: Path) -> tuple[int, list[tuple[int, int]]]:
    """Return (menubg_span, [(rel_left, rel_right), ...]) from a mipc*.gui file."""
    gui = read_gff(path)
    controls = gui.root.get_list("CONTROLS")
    if controls is None:
        raise ValueError(f"{path}: no root CONTROLS list")

    buttons: list[tuple[int, int]] = []
    menubg: tuple[int, int] | None = None
    for control in controls:
        tag = control.get_string("TAG")
        extent = control.get_struct("EXTENT")
        if tag in BUTTON_TAGS:
            buttons.append((extent.get_int32("LEFT"), extent.get_int32("WIDTH")))
        elif tag == "LBL_MENUBG":
            menubg = (extent.get_int32("LEFT"), extent.get_int32("WIDTH"))

    if len(buttons) != len(BUTTON_TAGS):
        raise ValueError(f"{path}: found {len(buttons)} of {len(BUTTON_TAGS)} button controls")
    if menubg is None:
        raise ValueError(f"{path}: no LBL_MENUBG control")

    origin, span = menubg
    boxes = sorted((left - origin, left - origin + width) for left, width in buttons)
    if boxes[0][0] < 0 or boxes[-1][1] > span:
        raise ValueError(f"{path}: buttons fall outside LBL_MENUBG (run fix_hud_menubg first)")
    for (_, right), (left, _) in zip(boxes, boxes[1:]):
        if left <= right:
            raise ValueError(f"{path}: buttons touch or overlap, so the boxes would be one bar")
    return span, boxes


def build_tga(span: int, boxes: list[tuple[int, int]]) -> bytes:
    width, height = TEXTURE_SIZE
    scale = width / span

    # Alpha per column; every row is identical because the boxes are full height.
    alpha_row = bytearray(width)
    for rel_left, rel_right in boxes:
        start = max(0, int(round(rel_left * scale)))
        end = min(width, int(round(rel_right * scale)))
        for x in range(start, end):
            # 1px antialiased edge on each side, matching the stock asset.
            alpha_row[x] = EDGE_ALPHA if x in (start, end - 1) else 255

    row = bytearray(width * 4)
    for x in range(width):
        row[x * 4 + 3] = alpha_row[x]  # B, G, R stay 0 (pure black)

    header = struct.pack(
        "<BBBHHBHHHHBB",
        0,  # id length
        0,  # colour map type
        2,  # image type: uncompressed true-colour
        0, 0, 0,  # colour map spec
        0, 0,  # x/y origin
        width, height,
        32,  # bits per pixel
        0x08,  # descriptor: 8 alpha bits
    )
    return header + bytes(row) * height + TGA_FOOTER


def expected_texture() -> bytes:
    """The texture as SOURCE's buttons draw it."""
    return build_tga(*geometry_from_gui(SOURCE))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true", help=f"fail if {OUTPUT.name} is not drawn from {SOURCE.name}")
    args = parser.parse_args()

    made = expected_texture()
    if args.check:
        current = OUTPUT.is_file() and OUTPUT.read_bytes() == made
        print(f"{OUTPUT.name}: {'current' if current else 'NOT drawn from ' + SOURCE.name}")
        return 0 if current else 1
    OUTPUT.write_bytes(made)
    span, boxes = geometry_from_gui(SOURCE)
    print(f"Wrote {OUTPUT} ({TEXTURE_SIZE[0]}x{TEXTURE_SIZE[1]} RGBA) from {SOURCE.name}: "
          f"LBL_MENUBG span {span}, boxes {boxes}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
