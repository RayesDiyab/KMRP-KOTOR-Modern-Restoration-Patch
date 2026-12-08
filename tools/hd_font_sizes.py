"""The size every font style is drawn at, and HD Original's TXI at that size.

KMRP has two fonts: the game's own (the Original Font style, tools/build_original_fonts.py)
and KMRP Original HD (assets/hd-original-fonts). The module draws each style's font so
that it has the height worked out here, and the build gives the blend helper and the
sets the TXI the module writes for HD Original at the default text size
(shared_font_txi), so that captions are measured with the font the game shows.

FONT_SIZE_REFERENCE is each font's height in its TXI as baked at HD_BAKE_SCALE: the
number every style's size is reckoned from (K1RuntimeAssets.cpp, kFontSizeReference,
which Test-NativeAssetsBank.py holds to this table). Until 2026-12-06 it was read from
the TXI files of the old HD font (assets/hd-fonts, retired 2026-10-31), carried in the
art pack as kmrfhdNN.txi; the numbers are those files' `fontheight`, unchanged, so no
size moved when they became a table.

No Windows-only module is imported here: the Mac's build reads it too.
"""
from pathlib import Path
import re
import struct

import build_original_fonts
from build_scaled_fonts import FONT_RESREFS

ROOT = Path(__file__).resolve().parents[1]

# The size the HD styles are baked at, and the one the runtime's text sizes are reckoned
# from (K1RuntimeAssets.cpp, kHdBakeScale and kSizeReferenceScale).
HD_BAKE_SCALE = 6.0
SIZE_REFERENCE_SCALE = 3.0

# Each font's reference height, in FONT_RESREFS order (read from assets/hd-fonts/*.txi,
# `fontheight`, before that folder was deleted on 2026-12-06).
FONT_SIZE_REFERENCE = {
    'dialogfont10x10': 0.6, 'dialogfont10x10a': 0.6, 'dialogfont10x10b': 0.96,
    'dialogfont12x16': 0.72, 'dialogfont16x16': 0.96, 'dialogfont16x16a': 0.6,
    'dialogfont16x16b': 0.96, 'dialogfont32x32': 1.92, 'fnt_console': 0.96,
    'fnt_credits': 1.14, 'fnt_creditsa': 0.84, 'fnt_creditsb': 1.14,
    'fnt_d10x10b': 0.96, 'fnt_d16x16': 0.96, 'fnt_d16x16a': 0.84,
    'fnt_d16x16b': 0.96, 'fnt_dialog16x16': 0.84, 'fnt_galahad14': 1.02,
}
assert list(FONT_SIZE_REFERENCE) == list(FONT_RESREFS), 'FONT_SIZE_REFERENCE must follow FONT_RESREFS'

# HD Original's atlases. 17 are drawn from fonts and kept in assets/hd-original-fonts.
# fnt_galahad14 has no font to draw it from, so it is the game's own letters enlarged
# (build_original_fonts.enlarged). That is the game's art, so it is never committed:
# it is made from the game's files at every build, into build/ (the maintainer,
# 2026-10-19).
MADE_AT_BUILD = ('fnt_galahad14',)
ORIGINAL_FONTS = ROOT / 'build/native-runtime/original-fonts'
HD_ORIGINAL_MADE = ROOT / 'build/native-runtime/hd-original-fonts'


def make_hd_original(original_fonts=ORIGINAL_FONTS):
    for name in MADE_AT_BUILD:
        build_original_fonts.enlarged(original_fonts, name, HD_ORIGINAL_MADE, HD_BAKE_SCALE)


def hd_original(name, extension):
    """Where HD Original's atlas or TXI for `name` is; made first if it is one of ours
    and missing."""
    if name not in MADE_AT_BUILD:
        return ROOT / 'assets/hd-original-fonts' / (name + extension)
    path = HD_ORIGINAL_MADE / (name + extension)
    if not path.is_file():
        make_hd_original()
    return path


# HD Original's TXI for a game whose text is in another code page than Windows-1252 (issue
# 122, 2026-12-06): the same atlas, its 256 places pointed at the code page's letters
# (tools/build_hd_original_atlases.py writes assets/hd-original-fonts/cpNNNN). In the art
# pack under these prefixes, kmrf50xx.txi and so on (kmrf, as every font of the pack is named,
# so the module and kmrp_pack treat them as fonts); the module picks one by the game's code page
# (K1RuntimeAssets.cpp, kCodePageFonts and GameCodePage), the atlas staying kmrfhoxx.tga.
CODE_PAGE_PREFIX = {'cp1250': 'kmrf50', 'cp1251': 'kmrf51', 'cp1253': 'kmrf53',
                    'cp1254': 'kmrf54', 'cp1257': 'kmrf57'}


def hd_original_code_page(name, encoding):
    """HD Original's TXI for `name` in `encoding`. fnt_galahad14 is the game's own letters
    (MADE_AT_BUILD), which hold Windows-1252 alone: its TXI is the same in every code page."""
    if name in MADE_AT_BUILD:
        return hd_original(name, '.txi')
    return ROOT / 'assets/hd-original-fonts' / encoding / (name + '.txi')


def fontheight(text):
    return float(re.search(r'(?im)^fontheight\s+([\d.]+)', text)[1])


def shared_font_txi(name, height):
    """The TXI the module writes for the default style, HD Original, at the default
    size, which the blend helper measures captions with: K1RuntimeAssets.cpp
    ApplyTextPreferences (the height from the reference table, FontTargetHeight; the
    dimensions scaled to it, FontTxiAtHeight; the atlas fitted to it, FitAtlas), in
    the same single precision. Since 2026-12-08 the module makes each cell again on
    whole pixels instead (K1AtlasAtSize.h), each glyph within half a pixel of the width
    measured here; this stays the whole-atlas fit on purpose, as the module's
    ReferenceTxi does, so every set is the same file."""
    f32 = lambda v: struct.unpack('<f', struct.pack('<f', v))[0]
    reference = f32(f32(f32(FONT_SIZE_REFERENCE[name]) * SIZE_REFERENCE_SCALE) / HD_BAKE_SCALE)
    scale_micros = (max(720, int(height)) * 1000000 + 360) // 720
    numerator, denominator = int(f32(reference * 100.0) + 0.5) * scale_micros, 3000000
    rounded, remainder = divmod(numerator, denominator)
    if remainder * 2 > denominator or (remainder * 2 == denominator and rounded & 1):
        rounded += 1
    target = f32(f32(rounded) / f32(100.0))
    text = hd_original(name, '.txi').read_text()
    own = f32(fontheight(text))
    factor = target / own
    # Its width from the TGA header alone: the atlas is 16 MB (64 MB for dialogfont32x32),
    # and only bytes 12 and 13 are wanted (handoff item 195, 2026-12-08).
    with hd_original(name, '.tga').open('rb') as atlas:
        header = atlas.read(18)
    width = header[12] | header[13] << 8
    fitted = int(f32(width * f32(target / own)) + 0.5)
    keys = {'fontheight', 'baselineheight', 'texturewidth', 'spacingR', 'spacingB'}
    out = []
    for line in text.splitlines():
        p = line.split()
        if len(p) == 2 and p[0] in keys:
            value = (target if p[0] == 'fontheight' else fitted / 100.0 if p[0] == 'texturewidth'
                     else float(p[1]) * factor)
            line = f'{p[0]} {value:.6f}'
        out.append(line)
    return ('\n'.join(out) + '\n').encode('ascii')
