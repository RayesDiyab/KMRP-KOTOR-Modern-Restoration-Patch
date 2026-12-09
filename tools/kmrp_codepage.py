"""Which code page a game's text is in, read from its dialog.tlk (issue 122, 2026-12-06).

KOTOR draws text byte by byte: each byte is a place in a font's 256-place atlas, and a
translation's dialog.tlk is in the single-byte code page of its language. KMRP Original HD
has a TXI for each code page it draws (tools/build_hd_original_atlases.py), so the module
has to know which one the game's text is in. dialog.tlk says only a language number, and
fan translations (Russian, Czech, Hungarian, Turkish, Greek) keep the English one, 0. So
the text says it:

* Languages 1 to 4 (French, German, Italian, Spanish) are Windows-1252, and language 5
  (Polish, the one official translation outside it) is Windows-1250.
* Language 128 and above (Korean, Chinese, Japanese) is a two-byte code page: none of
  KMRP's. The module then leaves the game its own fonts.
* Otherwise each code page reads the text's bytes from 0x80 up. A letter of a language
  that code page is for scores 1, any other letter -1, anything else 0, and a capital
  right after a small letter, either of them from 0x80 up, -2: Greek's accented small
  letters are Cyrillic capitals in Windows-1251, so Greek text read as Russian is full of
  them, and Spanish's "¿Qué" is a small ż and a capital in Windows-1250. A Cyrillic or Greek letter
  next to an ASCII letter scores -2 more: those scripts' words are all their own letters,
  while every byte from 0xC0 up is one of their letters, so a Latin word's accented letter
  reads as one of them in the middle of an ASCII word. The highest score wins; ties go in
  the order of ORDER. Too few letters, or no score above 0, is Windows-1252.
* Turkish written with í for ı (EXPECTED, _TR_STAND_INS) ties with Windows-1257: its
  ç ğ ı ö ş ü and their capitals are Baltic letters there (ē š ķ ö ž ü), every one. Turkish
  comes first in ORDER, and only text of those letters alone ties: each Baltic language
  writes letters Turkish reads as no letter of its own, often (Lithuanian ą č ę ė į ų,
  Latvian č ģ ļ ņ, Estonian ä õ), and Turkish with ı in its own place (0xFD) is ż in
  Windows-1257, no Baltic letter.

This file is the reference. The module's copy is src/controller-native/K1CodePage.h, whose
letter table this file writes (--write) and testing/regression/Test-CodePage.py holds to
it, with both run on the same texts. No Windows-only module is imported here.
"""
from __future__ import annotations

import argparse
import re
import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / 'src/controller-native/K1CodePage.h'

# The order ties go in: the most widely used first.
ORDER = (1252, 1254, 1250, 1257, 1251, 1253)

# The letters of the languages each code page is for. Windows-1252: French, German, Italian
# and Spanish, the game's own translations (not õ ã å ø ð ý þ š ž, which those never use and
# other code pages' letters read as).
_FR = 'àâäæçéèêëîïôœùûüÿ'
_DE = 'äöüß'
_IT = 'àèéìíîòóùú'
_ES = 'áéíñóúü'
_TR = 'çğıöşüâîû'
_PL = 'ąćęłńóśźż'
_CZ = 'áčďéěíňóřšťúůýž'
_SK = 'äĺľôŕ'
_HU = 'áéíóöőúüű'
_HR = 'čćđšž'
_RO = 'ăâîşţ'
_LT = 'ąčęėįšųūž'
_LV = 'āčēģīķļņšūž'
_ET = 'äöõüšž'


def _both(letters: str) -> set[str]:
    return set(letters) | {c.upper() for c in letters if len(c.upper()) == 1}


# Turkish translations made for the game's own fonts, which have no dotless i, write ı as í
# and İ as Í, and ship fonts that draw them there (2026-12-09: the one a player sent on Deadly
# Stream, read until that day as Windows-1257, its ç ğ ı ş being ē š ķ ž there). Turkish has
# no í of its own, so í and Í are Turkish letters here, and HD Font's Windows-1254 TXI draws ı
# and İ in their places (tools/build_hd_original_atlases.py, STAND_INS).
_TR_STAND_INS = 'íÍ'

EXPECTED = {
    1252: _both(_FR + _DE + _IT + _ES) - {'ẞ'},
    1254: _both(_TR) | {'İ'} | set(_TR_STAND_INS),
    1250: _both(_PL + _CZ + _SK + _HU + _HR + _RO),
    1257: _both(_LT + _LV + _ET),
    1251: None,     # every Cyrillic letter
    1253: None,     # every Greek letter
}
SCRIPT = {1251: 'CYRILLIC', 1253: 'GREEK'}     # their words are their own letters alone

# Classes in the table: 0 not a letter, 1 a small letter of the code page's languages,
# 2 a capital of them, 3 any other small letter, 4 any other capital.
NONE, SMALL, CAPITAL, OTHER_SMALL, OTHER_CAPITAL = range(5)
MIN_LETTERS = 50
# A code page other than Windows-1252 is taken only when its score is at least nine tenths of
# the letters (2026-12-08, issue 129's audit). Every translation read scores more than 99 in
# a hundred; a table of pictures standing for letters, as an Arabic translation's pre-shaped
# glyphs, scored 73 and was read as Cyrillic. Below the floor the game shows its own fonts.
SURE_TENTHS = 9


def character(page: int, byte: int) -> str | None:
    try:
        return bytes([byte]).decode(f'cp{page}')
    except UnicodeDecodeError:
        return None


def letter_class(page: int, byte: int) -> int:
    ch = character(page, byte)
    if ch is None:
        return NONE
    category = unicodedata.category(ch)
    if category not in ('Ll', 'Lu'):
        return NONE
    expected = EXPECTED[page]
    if expected is None:
        ours = unicodedata.name(ch, '').startswith(SCRIPT[page])
    else:
        ours = ch in expected
    small = category == 'Ll'
    return (SMALL if small else CAPITAL) if ours else (OTHER_SMALL if small else OTHER_CAPITAL)


def classes(page: int) -> list[int]:
    """The class of each byte 0 to 255. ASCII's letters are no code page's own (they are
    every one's) but their case counts: a small one followed by a capital."""
    out = []
    for byte in range(256):
        if byte < 0x80:
            out.append(OTHER_SMALL if 'a' <= chr(byte) <= 'z' else OTHER_CAPITAL if 'A' <= chr(byte) <= 'Z' else NONE)
        else:
            out.append(letter_class(page, byte))
    return out


TABLE = {page: classes(page) for page in ORDER}


def ascii_letter(byte: int) -> bool:
    return 'a' <= chr(byte) <= 'z' or 'A' <= chr(byte) <= 'Z'


def scores(text: bytes) -> tuple[dict[int, int], int]:
    """Each code page's score over `text`, and how many bytes from 0x80 up are a letter in
    any of them."""
    out = {page: 0 for page in ORDER}
    letters = 0
    previous = 0
    for byte in text:
        # A script's letter and an ASCII letter side by side, either way round.
        mixed = (byte if ascii_letter(previous) else previous if ascii_letter(byte) else 0)
        if mixed >= 0x80:
            for page in SCRIPT:
                if TABLE[page][mixed] in (SMALL, CAPITAL):
                    out[page] -= 2
        # A capital right after a small letter, one of the two from 0x80 up (Spanish's ¿ is
        # ż in Windows-1250, and "¿Qué" a small letter and a capital).
        if byte >= 0x80 or previous >= 0x80:
            for page in ORDER:
                if TABLE[page][byte] in (CAPITAL, OTHER_CAPITAL) and TABLE[page][previous] in (SMALL, OTHER_SMALL):
                    out[page] -= 2
        if byte >= 0x80:
            any_letter = False
            for page in ORDER:
                c = TABLE[page][byte]
                if c == NONE:
                    continue
                any_letter = True
                out[page] += 1 if c in (SMALL, CAPITAL) else -1
            letters += any_letter
        previous = byte
    return out, letters


def detect(tlk: bytes) -> int:
    """The code page of a dialog.tlk: 1250, 1251, 1252, 1253, 1254 or 1257; 0 for a
    language KMRP has no font for (two-byte code pages), or for text no code page reads
    surely (SURE_TENTHS)."""
    if len(tlk) < 20 or tlk[:8] != b'TLK V3.0':
        return 1252
    language = int.from_bytes(tlk[8:12], 'little')
    offset = int.from_bytes(tlk[16:20], 'little')
    if 1 <= language <= 4:
        return 1252
    if language == 5:
        return 1250
    if language >= 128:
        return 0
    found, letters = scores(tlk[offset:])
    best = max(ORDER, key=lambda page: (found[page], -ORDER.index(page)))
    if letters < MIN_LETTERS or found[best] <= 0:
        return 1252
    if best != 1252 and found[best] * 10 < letters * SURE_TENTHS:
        return 0
    return best


def table_text() -> str:
    """The table block of K1CodePage.h."""
    lines = ['// Written by tools/kmrp_codepage.py --write: each byte\'s class, 0 to 255, per code page.',
             'constexpr int kPages[] = {' + ', '.join(str(p) for p in ORDER) + '};',
             'constexpr bool kOwnWords[] = {' + ', '.join('true' if p in SCRIPT else 'false' for p in ORDER) + '};',
             'constexpr const char* kClasses[] = {']
    for page in ORDER:
        digits = ''.join(str(c) for c in TABLE[page])
        lines.append(f'    // {page}')
        lines += [f'    "{digits[i:i + 64]}"' for i in range(0, 256, 64)]
        lines[-1] += ','
    lines.append('};')
    return '\n'.join(lines) + '\n'


BLOCK = re.compile(r'// Written by tools/kmrp_codepage\.py --write.*?\n\};\n', re.S)


def header_current() -> bool:
    match = BLOCK.search(HEADER.read_text(encoding='utf-8'))
    return bool(match) and match[0] == table_text()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--write', action='store_true', help="write the table into K1CodePage.h")
    parser.add_argument('tlk', nargs='*', help='dialog.tlk files to read')
    args = parser.parse_args()
    if args.write:
        text = HEADER.read_text(encoding='utf-8')
        if not BLOCK.search(text):
            print('K1CodePage.h has no table block', file=sys.stderr)
            return 1
        HEADER.write_text(BLOCK.sub(lambda _: table_text(), text), encoding='utf-8', newline='\n')
        print('written', HEADER)
    for path in args.tlk:
        data = Path(path).read_bytes()
        found, letters = scores(data[int.from_bytes(data[16:20], 'little'):]) if len(data) >= 20 else ({}, 0)
        print(f'{path}: {detect(data)} (language {int.from_bytes(data[8:12], "little")}, {letters} letters, {found})')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
