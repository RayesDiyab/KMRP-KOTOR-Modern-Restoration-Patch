"""The KMRP 1.6 banner for the Nexus Mods page: 1300x372, in the 1.6 press kit's look.

Drawn with tools/build_release_kit_16.py's own pieces: its night sky with the red and
orange smoke, the KOTOR crest lockup in polished silver, KMRP in shiny gold, 1.6 in cyan
metal with its glow, MODERN RESTORATION PATCH in holo blue and white feature lines.
The crest stands on the left, the words on the right.

    python tools/build_nexus_banner_16.py

Writes releases/v1.6.0/nexusmods-banner-1300x372.png.

Documentation standard: see docs/documentation-standard.md.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(r"E:\KMRP - KOTOR Modern Restoration Patch")
sys.path.insert(0, str(ROOT / "tools"))
import build_release_kit_16 as kit  # noqa: E402

BW, BH = 1300, 372
OUT = ROOT / "releases" / "v1.6.0" / "nexusmods-banner-1300x372.png"


def sky():
    """The kit's sky at the banner's size: its functions read the module's W and H."""
    saved = kit.W, kit.H
    kit.W, kit.H = BW, BH
    try:
        return kit.dusk(grid=False)
    finally:
        kit.W, kit.H = saved


def lockup_at(height):
    art = Image.open(ROOT / kit.cover.LOCKUP).convert("RGBA")
    art = art.crop(art.getbbox())
    art = art.resize((int(art.width * height / art.height), height), Image.LANCZOS)
    art = kit.polish_silver(art)
    # brand.png's dark haze (alpha up to about 25) is cut off at the picture's edges, which
    # shows as a faint box on the lighter sky here; fade it out over the outer 40 pixels.
    # Only the haze is faded (alpha under 40); the letters near the edge keep theirs.
    w, h = art.size
    edge = 40
    ramp_x = np.clip(np.minimum(np.arange(w), w - 1 - np.arange(w)) / edge, 0, 1)
    ramp_y = np.clip(np.minimum(np.arange(h), h - 1 - np.arange(h)) / edge, 0, 1)
    feather = np.minimum(ramp_y[:, None], ramp_x[None, :])
    px = np.asarray(art).astype(np.float32)
    haze = px[..., 3] < 40
    px[..., 3] = np.where(haze, px[..., 3] * feather, px[..., 3])
    return Image.fromarray(px.astype(np.uint8), "RGBA")


# The version and the three lines; tools/build_release_kit_161.py sets them for 1.6.1.
VERSION = "1.6"
LINES = ("ORIGINAL XBOX CONTROLS  \u00b7  PAZAAK  \u00b7  SWOOP RACING",
         "TEXT, HUD AND ICON SIZE  \u00b7  LIVE ADAPTIVE LAYOUT",
         "WINDOWS  \u00b7  LINUX  \u00b7  macOS")


def build():
    canvas = sky()
    P, cover = kit.P, kit.cover

    # The crest and KOTOR, left, with the faint cool halo the cover gives the silver.
    art = lockup_at(262)
    ax, ay = 56, (BH - art.height) // 2
    px = np.asarray(art).astype(np.float32)
    grey = ((px[..., :3].max(axis=2) - px[..., :3].min(axis=2)) < 40) & (px[..., 3] > 128)
    rows = grey.sum(axis=1) > grey.shape[1] * 0.06
    # The halo is blurred on a canvas-sized layer, not the art's own size, so it fades out
    # instead of stopping at the art's edges as a faint box.
    shape = Image.new("L", canvas.size, 0)
    shape.paste(Image.fromarray(((grey & rows[:, None]) * 255).astype(np.uint8), "L"), (ax, ay))
    halo = shape.filter(ImageFilter.GaussianBlur(10)).point(lambda v: int(v * 0.22))
    glow = Image.new("RGBA", canvas.size, (220, 236, 255, 0))
    glow.putalpha(halo)
    canvas.alpha_composite(glow)
    canvas.alpha_composite(art, (ax, ay))

    # KMRP in gold and 1.6 in cyan metal, right of the crest.
    right_l, right_r = ax + art.width + 48, BW - 48
    centre = (right_l + right_r) / 2
    cap = 74
    word = kit.shiny_gold(cover.metal_text("KMRP", cap, kit.DEFAULT_FONT))
    num = cover.metal_text(VERSION, cap, kit.DEFAULT_FONT)
    word, num = word.crop(word.getbbox()), num.crop(num.getbbox())
    gap = 30
    total = word.width + gap + num.width
    top = 52
    base = top + max(word.height, num.height)
    x0 = int(centre - total / 2)
    kit.gold_pop(canvas, word, (x0, base - word.height), sparkles=False)
    blade, (bx, by) = kit.saber(num)
    canvas.alpha_composite(blade, (x0 + word.width + gap - bx, base - num.height - by))

    draw = ImageDraw.Draw(canvas)
    sub = kit.font(kit.DEFAULT_FONT, 23)
    sy = base + 50
    kit.tracked(draw, sy, "MODERN RESTORATION PATCH", sub, P["Holo"] + (255,), sub.size * 0.42, centre=centre)
    draw.line([(right_l + 20, sy + 20), (right_r - 20, sy + 20)], fill=P["Rule"] + (255,), width=2)

    face = kit.font(kit.BOLD, 16)
    lines = tuple((line, face.size * (0.3 if i == len(LINES) - 1 else 0.2)) for i, line in enumerate(LINES))
    fy = sy + 56
    step = int(face.size * 1.7)
    shade = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    sd = ImageDraw.Draw(shade)
    for i, (line, track) in enumerate(lines):
        kit.tracked(sd, fy + i * step + 2, line, face, (2, 4, 12, 210), track, centre=centre)
    canvas.alpha_composite(shade.filter(ImageFilter.GaussianBlur(2)))
    draw = ImageDraw.Draw(canvas)
    for i, (line, track) in enumerate(lines):
        colour = P["BronzeHi"] if i == len(lines) - 1 else P["Text"]
        kit.tracked(draw, fy + i * step, line, face, colour + (255,), track, centre=centre)
    return canvas


def main():
    img = build().convert("RGB")
    assert img.size == (BW, BH), img.size
    img.save(OUT)
    print(OUT, img.size)


if __name__ == "__main__":
    main()
