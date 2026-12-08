#!/usr/bin/env python3
"""Make Bastila's blade yellow in her party selection picture, `po_pbastila3.tga` (issue 134).

**What the picture is.** The party selection screen's "3D" preview (`LBL_3D`) is not a model.
When a companion's portrait gets focus, the engine sets `LBL_3D`'s fill to a fixed picture
named after the companion's portrait plus `3` (`po_pbastila3`), or plus `3e` when her
alignment is below 50 and that file exists. Nothing in the picture comes from her equipment,
so the blade's colour is the same whatever she carries. The original game's `po_pbastila3`
shows no drawn blade at all (Bastila standing on blue; `po_pbastila3e` on red). KMRP's 1024x768
replacement in `assets/override-3440x1440/` showed a green double blade, the green light it
throws on her right sleeve, the hilt and her boot, and a green pool of light on the floor.
Bastila's blade in the game is yellow, so the picture's is too.

**How.** Only the green light is changed; everything else keeps its bytes (the TGA header,
footer and alpha are copied as they are).

- **The blade, the hilt and her sleeve: the light is taken out and put back yellow.** A
  blade's glow is light added on top of what is behind it, and the green picture keeps that
  look: around the core the dark blue wall still shows through the glow (an edge pixel is
  (20, 122, 56), its blue from the wall). So the change is made in linear light, on the green
  the light added and nothing else: that green is `e = G - (R + B) / 2` (above 0 only where
  green leads; the wall, the floor and her skin are at or below it; `G - max(R, B)` was tried
  and left a teal line at the glow's outer edge, where the light had also dimmed the wall's
  blue), and each pixel becomes `P - e * (0, 1, 0) + e * k * YELLOW`. Red and blue, which
  carry the wall, the cloth and the core's white, are kept, so the glow stays light over the
  wall and fades into it as the green did. YELLOW = (1, 0.7, 0) in linear light, (255, 218,
  0) in sRGB, has the luminance of the green it replaces (0.2126 + 0.7 x 0.7152 = 0.713
  against 0.7152), so at k = 1 a pixel keeps its brightness. k is 1 for the pale pixels
  beside the core (HSV saturation 0.23 to 0.28 in green), so the core keeps the green's
  brightness and width, and GAIN, 1.3, for the strongly coloured glow (saturation from 0.7;
  0.84 to 0.92 in green), so the yellow glow is brighter than the green's, as asked.
  Three earlier versions, rejected by the maintainer in the game, turned each pixel's hue
  instead: that made the pale pixels beside the core read as white, widening the core, and
  set the wall's blue in the glow to 0, so the glow became a solid yellow band ("With the new
  lightsaber yellow color, it's like a block", against the green's "neon", "a bit
  transparent" glow).
  Where: the strongly green pixels (hue 95 to 150 degrees, saturation above 0.3, value above
  0.35) below the background's own lamps (rows 0 to 39, left alone), grown by 14 pixels, and
  the box of her right sleeve (tan cloth the blade lights green; her other sleeve is plain
  tan).
- **The floor light and the boot it lights:** a green ellipse blended over the lavender floor,
  whose blue is above its green, so `e` above misses most of it. There the green each pixel
  holds is measured as G - R (the lavender floor, the grey boot and the skin are at or below
  0) and swapped for yellow: `P' = P + (G - R) * (95, 6, -38) / 67`, which turns the ellipse's
  centre, (105, 172, 153), into (200, 178, 115).
- Left alone: the background's lamps (rows 0 to 39) and the cyan ring's lights (bright, hue
  165 to 210), which the green measure above would otherwise take as partly green.

Result, measured on the output: 26,936 pixels changed, all inside x 200 to 966, y 132 to 682
(top down); none of the ring's 1,906 bright pixels nor the lamps. Across the upper blade at
x 850 (relative luminance, green then yellow): beside the core 0.878 and 0.879, 0.690 and
0.689; the glow 0.363 and 0.468, (15, 188, 50) now (209, 181, 50); the glow's edge (20, 122,
56) now (132, 117, 56), the wall's blue kept.

Run once, on the green original (its SHA-256 is checked):

    python tools/recolor_bastila_saber.py assets/override-3440x1440/po_pbastila3.tga

writes the file in place. `--preview OUT.png` also writes the result as a PNG; `--gain` tries
another GAIN.
"""
from __future__ import annotations

import argparse
import hashlib
import sys
from pathlib import Path

import numpy as np
from scipy import ndimage

GREEN_ORIGINAL = "36394E511B678A87B4DE374D033FC07454716E05944E785B1BD41233BC459D3C"

YELLOW = np.array([1.0, 0.7, 0.0])  # linear light, the luminance of pure green
GAIN = 1.3             # the yellow light's strength against the green's, in the glow
GLOW_SAT_FROM = 0.3    # HSV saturation of the pale pixels beside the core (0.23 to 0.28)
GLOW_SAT_SPAN = 0.4    # the glow (0.84 to 0.92) takes the full GAIN from 0.7 up
GROW = 14              # pixels of glow taken in around the strong blade pixels
CEILING_ROWS = 40      # the background's own lamps at the top (rows, top down)
SLEEVE_BOX = (515, 195, 605, 280)   # x0, y0, x1, y1, top down
FLOOR_BOX = (195, 500, 500, 690)    # the floor light and the boot it lights
FLOOR_SWAP = np.array([95.0, 6.0, -38.0]) / 67.0


def hue_sat_val(rgb):
    """HSV of sRGB 0..1: hue in degrees, saturation and value 0..1."""
    r, g, b = (rgb[..., i] for i in range(3))
    mx = rgb.max(-1)
    d = mx - rgb.min(-1)
    h = np.zeros_like(mx)
    nz = d > 0
    rm = nz & (mx == r)
    gm = nz & (mx == g) & ~rm
    bm = nz & ~rm & ~gm
    h[rm] = (60 * ((g[rm] - b[rm]) / d[rm])) % 360
    h[gm] = 60 * ((b[gm] - r[gm]) / d[gm]) + 120
    h[bm] = 60 * ((r[bm] - g[bm]) / d[bm]) + 240
    s = np.where(mx > 0, d / np.where(mx > 0, mx, 1), 0)
    return h, s, mx


def srgb_to_linear(c):
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def linear_to_srgb(c):
    c = np.clip(c, 0, 1)
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - 0.055)


def box(shape, rect):
    m = np.zeros(shape, bool)
    x0, y0, x1, y1 = rect
    m[y0:y1, x0:x1] = True
    return m


def recolor(rgba, gain=GAIN):
    """The picture (top-down RGBA, uint8) with the green light made yellow."""
    rgb = rgba[..., :3].astype(float) / 255
    h, s, v = hue_sat_val(rgb)
    height, width = h.shape
    rows = np.arange(height)[:, None] + np.zeros((1, width), int)

    floor = box(h.shape, FLOOR_BOX)
    strong = (h >= 95) & (h <= 150) & (s > 0.3) & (v > 0.35) & (rows >= CEILING_ROWS)
    blade = ndimage.binary_dilation(strong, iterations=GROW) & (rows >= CEILING_ROWS)
    # The cyan ring on the platform behind her is light of its own, bright (value above 0.5,
    # hue 165 to 210); the blade's teal edge, where its green meets the wall, is dark (0.28).
    ring = (h >= 165) & (h <= 210) & (v > 0.5)
    lit_by_blade = (blade | box(h.shape, SLEEVE_BOX)) & ~floor & ~ring

    lin = srgb_to_linear(rgb)
    excess = np.clip(lin[..., 1] - (lin[..., 0] + lin[..., 2]) / 2, 0, None)
    # Brighter only where the green was strongly coloured (the glow), never beside the core.
    strength = 1 + (gain - 1) * np.clip((s - GLOW_SAT_FROM) / GLOW_SAT_SPAN, 0, 1)
    swapped = lin + excess[..., None] * (strength[..., None] * YELLOW - np.array([0.0, 1.0, 0.0]))
    out = np.where(lit_by_blade[..., None], linear_to_srgb(swapped), rgb)
    changed = lit_by_blade & (excess > 0)

    green = np.clip(rgb[..., 1] - rgb[..., 0], 0, None) * 255
    lit_floor = floor & (green > 0)
    out = np.where(lit_floor[..., None], (rgb * 255 + green[..., None] * FLOOR_SWAP) / 255, out)
    changed |= lit_floor

    result = rgba.copy()
    moved = np.clip(np.round(out * 255), 0, 255).astype(np.uint8)
    result[..., :3] = np.where(changed[..., None], moved, rgba[..., :3])
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("tga", type=Path)
    parser.add_argument("--preview", type=Path)
    parser.add_argument("--gain", type=float, default=GAIN)
    args = parser.parse_args()

    raw = bytearray(args.tga.read_bytes())
    digest = hashlib.sha256(raw).hexdigest().upper()
    if digest != GREEN_ORIGINAL:
        print(f"{args.tga}: SHA-256 {digest} is not the green original; nothing written")
        return 1
    if raw[2] != 2 or raw[16] != 32:
        print("an uncompressed 32-bit TGA was expected")
        return 1
    width = raw[12] | raw[13] << 8
    height = raw[14] | raw[15] << 8
    top_down = bool(raw[17] & 0x20)
    start = 18 + raw[0]
    size = width * height * 4
    bgra = np.frombuffer(bytes(raw[start:start + size]), np.uint8).reshape(height, width, 4)
    rgba = bgra[..., [2, 1, 0, 3]]
    if not top_down:
        rgba = rgba[::-1]

    result = recolor(rgba, args.gain)
    changed = (result[..., :3] != rgba[..., :3]).any(-1)
    ys, xs = np.nonzero(changed)
    print(f"{int(changed.sum())} pixels changed, x {xs.min()} to {xs.max()}, y {ys.min()} to {ys.max()}")

    stored = result if top_down else result[::-1]
    raw[start:start + size] = np.ascontiguousarray(stored[..., [2, 1, 0, 3]]).tobytes()
    args.tga.write_bytes(raw)
    print(f"{args.tga}: SHA-256 {hashlib.sha256(raw).hexdigest().upper()}")
    if args.preview:
        from PIL import Image
        Image.fromarray(result[..., :3]).save(args.preview)
    return 0


if __name__ == "__main__":
    sys.exit(main())
