"""The KMRP 1.6.1 press kit: fifteen 1920x1080 pages in releases/v1.6.1/press-kit, and the
Nexus Mods banner beside it.

The look is the 1.6 kit's, drawn by tools/build_release_kit_16.py's own builders (the night
sky, the red and orange smoke, KOTOR in polished silver, KMRP in gold, the version in cyan
metal, holo-blue titles, white footers); this file only sets 1.6.1 and adds three pages.

- **New in 1.6.1** (pages 02 to 04, tagged NEW IN 1.6.1): sound and display mode, and the
  languages page, whose flags are drawn here from their geometry; Saudi Arabia's, for Arabic,
  is its public-domain SVG from Wikimedia Commons (assets/branding/flags), drawn with resvg.
- **The 1.6 pages** (05 to 09) are drawn again by the 1.6 layouts, with frames taken anew at
  2560x1440 in the English game.
- **The 1.5 frames** (pages 11 to 13) come from build/controller-standalone/shots, as in the
  1.6 kit.

Every 1.6.1 frame was taken on 2026-12-09 in the test game with the English dialog.tlk and
is kept in build/kit161-shots, not tracked, as the 1.6 kit's frames were not.

    python tools/build_release_kit_161.py          every page and the banner
    python tools/build_release_kit_161.py 04       one page, by its name's start

Documentation standard: see docs/documentation-standard.md.
"""
import io
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter
import resvg_py

ROOT = Path(r"E:\KMRP - KOTOR Modern Restoration Patch")
sys.path.insert(0, str(ROOT / "tools"))
import build_release_kit_16 as kit  # noqa: E402
import build_nexus_banner_16 as banner  # noqa: E402

OUT = ROOT / "releases" / "v1.6.1" / "press-kit"
SHOTS = ROOT / "build" / "kit161-shots"          # the 2026-12-09 frames, 2560x1440
FLAGS = ROOT / "assets" / "branding" / "flags"   # flags too fine to draw here
W, H, P = kit.W, kit.H, kit.P

# 1.6.1 everywhere the 1.6 builders read a version.
kit.HEADER_VERSION = "1.6.1"
kit.NEW_TAG = "NEW IN 1.6.1"
kit.COVER_VERSION = "1.6.1"
kit.COVER_LINES = ("ROOM REVERB  \u00b7  HEADPHONES 3D  \u00b7  DISPLAY MODE  \u00b7  16 LANGUAGES",
                   "ORIGINAL XBOX CONTROLS  \u00b7  TEXT, HUD AND ICON SIZE  \u00b7  ANY RESOLUTION")
banner.VERSION = "1.6.1"
banner.LINES = ("ROOM REVERB  \u00b7  DISPLAY MODE  \u00b7  16 LANGUAGES",
                "ORIGINAL XBOX CONTROLS  \u00b7  TEXT, HUD AND ICON SIZE",
                "WINDOWS  \u00b7  LINUX  \u00b7  macOS")


def frame161(name):
    path = SHOTS / f"{name}.png"
    if not path.exists():
        raise SystemExit(f"Not found: {path}")
    return Image.open(path).convert("RGB")


# --- the languages page ---------------------------------------------------------------

def stripes(d, w, h, colours, vertical=False, weights=None):
    weights = weights or [1] * len(colours)
    total, at = sum(weights), 0.0
    for colour, wt in zip(colours, weights):
        span = (w if vertical else h) * wt / total
        box = [at, 0, at + span, h] if vertical else [0, at, w, at + span]
        d.rectangle([round(box[0]), round(box[1]), round(box[2]) - 1, round(box[3]) - 1], fill=colour)
        at += span


def union_jack(d, w, h):
    """The Union Flag on the 60 x 30 grid of its specification, stretched to the panel."""
    sx, sy = w / 60, h / 30
    blue, red, white = (1, 33, 105), (200, 16, 46), (255, 255, 255)
    d.rectangle([0, 0, w, h], fill=blue)

    def band(a, b, width, colour, side=0):
        """A band along a-b, `width` grid units wide; side 0 centred, else to one side."""
        (ax, ay), (bx, by) = a, b
        dx, dy = bx - ax, by - ay
        n = math.hypot(dx, dy)
        px, py = -dy / n, dx / n
        lo, hi = (-width / 2, width / 2) if side == 0 else ((0, width) if side > 0 else (-width, 0))
        pts = [(ax + px * lo, ay + py * lo), (bx + px * lo, by + py * lo),
               (bx + px * hi, by + py * hi), (ax + px * hi, ay + py * hi)]
        d.polygon([(x * sx, y * sy) for x, y in pts], fill=colour)

    centre = (30, 15)
    for corner in ((0, 0), (60, 0), (60, 30), (0, 30)):
        band(corner, centre, 6, white)
    # The red saltire is counterchanged: each arm on one side of its white diagonal, turning
    # the same way round the centre (the broad white uppermost at the hoist).
    for corner in ((0, 0), (60, 0), (60, 30), (0, 30)):
        band(centre, corner, 2, red, side=-1)
    d.rectangle([25 * sx, 0, 35 * sx, h], fill=white)
    d.rectangle([0, 10 * sy, w, 20 * sy], fill=white)
    d.rectangle([27 * sx, 0, 33 * sx, h], fill=red)
    d.rectangle([0, 12 * sy, w, 18 * sy], fill=red)


def greece(d, w, h):
    blue, white = (13, 94, 175), (255, 255, 255)
    stripes(d, w, h, [blue, white] * 4 + [blue])
    s = h * 5 / 9
    d.rectangle([0, 0, s, s], fill=blue)
    t = h / 9
    d.rectangle([0, 2 * t, s, 3 * t], fill=white)
    d.rectangle([2 * t, 0, 3 * t, s], fill=white)


def turkey(img, w, h):
    """The crescent and star at the proportions of Turkey's flag law, height A."""
    red = (227, 10, 23)
    a = h
    big = 4
    hi = Image.new("RGB", (w * big, h * big), red)
    d = ImageDraw.Draw(hi)
    k = big
    cx, cy, r = 0.5 * a, a / 2, 0.25 * a                    # outer circle
    d.ellipse([(cx - r) * k, (cy - r) * k, (cx + r) * k, (cy + r) * k], fill=(255, 255, 255))
    ix, ir = cx + a / 16, 0.2 * a                             # inner circle
    d.ellipse([(ix - ir) * k, (cy - ir) * k, (ix + ir) * k, (cy + ir) * k], fill=red)
    sr = a / 8                                               # the star's circle
    sx = ix - ir + a / 3 + sr
    pts = []
    for i in range(10):
        ang = math.pi + i * math.pi / 5                      # one point toward the hoist
        rad = sr if i % 2 == 0 else sr * 0.382
        pts.append(((sx + rad * math.cos(ang)) * k, (cy + rad * math.sin(ang)) * k))
    d.polygon(pts, fill=(255, 255, 255))
    img.paste(hi.resize((w, h), Image.LANCZOS))


def czechia(d, w, h):
    stripes(d, w, h, [(255, 255, 255), (215, 20, 26)])
    d.polygon([(0, 0), (w / 2, h / 2), (0, h)], fill=(17, 69, 126))


def svg_flag(name, w, h):
    """A flag from its SVG, rendered large and smoothed down like the drawn ones."""
    big = 4
    png = resvg_py.svg_to_bytes(svg_path=str(FLAGS / name), width=w * big, height=h * big)
    return Image.open(io.BytesIO(bytes(png))).convert("RGB").resize((w, h), Image.LANCZOS)


def flag_image(code, w, h):
    if code == "ar":
        # Saudi Arabia's flag (the Shura Council's design, public domain): the Shahada and
        # the sword are calligraphy, not geometry, so they come from the published SVG.
        return svg_flag("saudi-arabia.svg", w, h)
    big = 4                                                  # drawn large, then smoothed down
    img = Image.new("RGB", (w * big, h * big))
    d = ImageDraw.Draw(img)
    W2, H2 = img.size
    if code == "en":
        union_jack(d, W2, H2)
    elif code == "fr":
        stripes(d, W2, H2, [(0, 85, 164), (255, 255, 255), (239, 65, 53)], vertical=True)
    elif code == "de":
        stripes(d, W2, H2, [(0, 0, 0), (221, 0, 0), (255, 206, 0)])
    elif code == "it":
        stripes(d, W2, H2, [(0, 146, 70), (255, 255, 255), (206, 43, 55)], vertical=True)
    elif code == "es":
        stripes(d, W2, H2, [(170, 21, 27), (241, 191, 0), (170, 21, 27)], weights=[1, 2, 1])
    elif code == "pl":
        stripes(d, W2, H2, [(255, 255, 255), (220, 20, 60)])
    elif code == "ru":
        stripes(d, W2, H2, [(255, 255, 255), (0, 57, 166), (213, 43, 30)])
    elif code == "cs":
        czechia(d, W2, H2)
    elif code == "hu":
        stripes(d, W2, H2, [(206, 41, 57), (255, 255, 255), (71, 112, 80)])
    elif code == "uk":
        stripes(d, W2, H2, [(0, 87, 183), (255, 215, 0)])
    elif code == "el":
        greece(d, W2, H2)
    elif code == "tr":
        img = Image.new("RGB", (w, h))
        turkey(img, w, h)
        return img
    elif code == "lt":
        stripes(d, W2, H2, [(253, 185, 19), (0, 106, 68), (193, 39, 45)])
    elif code == "lv":
        stripes(d, W2, H2, [(158, 48, 57), (255, 255, 255), (158, 48, 57)], weights=[2, 1, 2])
    elif code == "et":
        stripes(d, W2, H2, [(0, 114, 206), (0, 0, 0), (255, 255, 255)])
    else:
        raise ValueError(code)
    return img.resize((w, h), Image.LANCZOS)


LANGUAGES = (("en", "ENGLISH"), ("fr", "FRENCH"), ("de", "GERMAN"), ("it", "ITALIAN"), ("es", "SPANISH"),
             ("pl", "POLISH"), ("ru", "RUSSIAN"), ("cs", "CZECH"), ("hu", "HUNGARIAN"), ("uk", "UKRAINIAN"),
             ("el", "GREEK"), ("tr", "TURKISH"), ("lt", "LITHUANIAN"), ("lv", "LATVIAN"), ("et", "ESTONIAN"),
             ("ar", "ARABIC"))
ROWS = (6, 5, 5)                                         # flags per row, each row centred


def panel(canvas, flag, x, y):
    """A flag as the kit shows a KMRP frame: a holo edge and glow, and a polished sheen,
    lit from above like the metal lettering."""
    w, h = flag.size
    halo = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    ImageDraw.Draw(halo).rounded_rectangle([x - 5, y - 5, x + w + 5, y + h + 5], radius=10, fill=P["Holo"] + (95,))
    canvas.alpha_composite(halo.filter(ImageFilter.GaussianBlur(14)))
    arr = np.asarray(flag).astype(np.float32)
    t = np.linspace(0, 1, h, dtype=np.float32)[:, None, None]
    # a soft sky reflection on the upper half and a little shade at the foot
    gain = np.interp(t, [0.0, 0.45, 0.55, 1.0], [1.16, 1.04, 0.96, 0.84])
    lit = arr * gain + (255 - arr) * np.clip(0.18 - t * 0.5, 0, 1)
    face = Image.fromarray(np.clip(lit, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, w - 1, h - 1], radius=8, fill=255)
    face.putalpha(mask)
    canvas.alpha_composite(face, (x, y))
    ImageDraw.Draw(canvas).rounded_rectangle([x - 2, y - 2, x + w + 1, y + h + 1], radius=9,
                                             outline=P["Holo"] + (255,), width=2)


def build_languages():
    canvas = kit.page_ground()
    kit.header(canvas, "LANGUAGES")
    cap, top = 58, 176
    for row, (words, gold) in enumerate((("INTERNATIONAL", False), ("LOCALIZATION SUPPORT", True))):
        image = kit.cover.metal_text(words, cap, kit.DEFAULT_FONT)
        if gold:
            image = kit.shiny_gold(image)
        image = image.crop(image.getbbox())
        kit.gold_pop(canvas, image, ((W - image.width) // 2, top + row * int(cap * 1.45)), sparkles=False) if gold \
            else canvas.alpha_composite(image, ((W - image.width) // 2, top + row * int(cap * 1.45)))
    fw, fh, gx = 204, 136, 84
    y0, step = 382, fh + 74
    label = kit.font(kit.BOLD, 21)
    assert sum(ROWS) == len(LANGUAGES)
    places = []
    for r, count in enumerate(ROWS):
        x0 = (W - (count * fw + (count - 1) * gx)) // 2
        places += [(x0 + c * (fw + gx), y0 + r * step) for c in range(count)]
    for (code, name), (x, y) in zip(LANGUAGES, places):
        panel(canvas, flag_image(code, fw, fh), x, y)
        draw = ImageDraw.Draw(canvas)
        kit.tracked(draw, y + fh + 40, name, label, P["Text"] + (255,), 4, centre=x + fw / 2)
    kit.footer(canvas, "KMRP's HD font has every letter of these languages. Translations work with KMRP. "
                       "Arabic translation: download in the description.")
    return canvas


# --- the pages -------------------------------------------------------------------------

PAGES = (
    ("01-cover", kit.build_cover),
    ("02-sound", lambda: kit.card_with_picture(
        "SOUND", "ROOM REVERB", "ON ANY SOUND DEVICE", (
            "EAX room sound, no sound card needed",
            "KMRP Reverb: each room sounds its own size",
            "Headphones 3D: sound all around you",
            "F8 switches the reverb in the game",
        ), frame161("sndadv-reverb"), "ADVANCED SOUND OPTIONS  2560x1440",
        "EAX On, KMRP Reverb and Headphones 3D Auto are the defaults.")),
    ("03-display-mode", lambda: kit.card_with_picture(
        "DISPLAY MODE", "FULLSCREEN,", "BORDERLESS OR WINDOWED", (
            "A new row in Advanced Graphics Options",
            "Fullscreen, Borderless Window or Windowed",
            "Borderless: quicker Alt-Tab",
            "Changed when you press OK",
        ), frame161("gfxadv-mode"), "ADVANCED GRAPHICS OPTIONS  2560x1440",
        "Play KOTOR full screen, in a borderless window or in a window.")),
    ("04-languages", build_languages),
    ("05-controller-xbox-controls", lambda: kit.card_with_picture(
        "CONTROLLER", "THE ORIGINAL", "XBOX CONTROLS", (
            "LB pauses, RB switches party member",
            "The triggers change target",
            "X queues, Y flourishes, B disengages",
            "Start opens the menus where you left them",
            "Every button can be remapped",
        ), frame161("k161-remap"), "CONTROLLER LAYOUT: REMAPPING  2560x1440",
        "PlayStation, Steam Deck and other controllers show their own button icons in the game too.",
        new=False)),
    ("06-controller-layout", lambda: kit.solo_page(
        "CONTROLLER LAYOUT", frame161("k161-layout"), "CONTROLLER LAYOUT  2560x1440",
        "Every button of the Xbox layout at a glance, drawn for your pad. Remap changes them.", new=False)),
    ("07-pazaak", lambda: kit.three_page(
        "PAZAAK WITH A PAD", frame161("k161-table"), frame161("k161-sidedeck"), frame161("k161-wager"),
        ("THE TABLE  2560x1440", "SIDE DECK", "THE WAGER"),
        "X plays the card you picked, LB flips it, A ends the turn and Y stands, as on the Xbox.", new=False)),
    ("08-swoop-racing", lambda: kit.solo_page(
        "SWOOP RACING WITH A PAD", frame161("k161-swoop"), "KMRP 1.6.1  2560x1440",
        "Swoop racing and the gun turret, played with a controller.", new=False)),
    ("09-text-hud-icon-size", lambda: kit.three_page(
        "TEXT, HUD AND ICON SIZE", frame161("k161-textsize"), frame161("k161-hud-kb"), frame161("k161-hud-pad"),
        ("TEXT SIZE AND FONT  2560x1440", "HUD SIZE: MOUSE & KEYBOARD", "HUD SIZE: CONTROLLER"),
        "Text, font, feat and skill icons, and every part of both HUDs, sized in the game's own options.",
        new=False)),
    ("10-live-adaptive-layout", lambda: kit.card_page(
        "LIVE ADAPTIVE LAYOUT", "EVERY SCREEN", "LAID OUT LIVE", (
            "The game's menus are laid out as it runs, for your screen's shape",
            "Every layout file the game uses, a mod's as well as the game's",
            "A GUI mod keeps its own design and is fitted like the rest",
            "Controller prompts added to any screen, KMRP's or a mod's",
        ), "Menus made for your screen while the game runs.", new=False)),
    ("11-inventory-1080p", lambda: kit.pair_page(
        "WIDESCREEN: INVENTORY", "v960-inventory", "k1080-inventory", "1280x960", "KMRP 1.5  1920x1080",
        "Rows, icons and text sized for the screen. Nothing cut off.")),
    ("12-inventory-ultrawide", lambda: kit.wide_page(
        "INVENTORY, ULTRAWIDE", "v1200-inventory", "k1440-inventory", "1600x1200", "KMRP 1.5  3440x1440",
        "21:9 has its own layout: not stretched, not letterboxed.")),
    ("13-4k", lambda: kit.solo_old_page(
        "4K", "k2160-game", "KMRP 1.5  3840x2160",
        "On a 4K television the display and its text are made for 3840x2160.")),
    ("14-installing", lambda: kit.card_page(
        "INSTALLING", "ONE INSTALLER,", "READY AT ONCE", (
            "Every resolution made before the game first starts",
            "Upgrade keeps your settings",
            "Apply New Settings changes only what you changed",
            "Headless Mode: install from the command line, for modpacks",
            "Restore Original undoes every change",
        ), "", new=False)),
    ("15-platforms", lambda: kit.card_page(
        "PLATFORMS", "WINDOWS, LINUX", "AND macOS", (
            "Windows: the Steam, GOG and disc games, translated games too",
            "Linux and Steam Deck: a native installer for the game under Proton",
            "macOS: its own installer for the Steam and Mac App Store games",
        ), "", new=False)),
)


def main():
    only = sys.argv[1] if len(sys.argv) > 1 else ""
    OUT.mkdir(parents=True, exist_ok=True)
    for name, fn in PAGES:
        if only and not name.startswith(only):
            continue
        img = fn().convert("RGB")
        assert img.size == (W, H), img.size
        path = OUT / f"{name}.png"
        img.save(path)
        print(path, img.size)
    if not only or only == "banner":
        art = banner.build().convert("RGB")
        for path in (OUT.parent / "nexusmods-banner-1300x372.png", OUT / "nexusmods-banner-1300x372.png"):
            art.save(path)
            print(path, art.size)


if __name__ == "__main__":
    main()
