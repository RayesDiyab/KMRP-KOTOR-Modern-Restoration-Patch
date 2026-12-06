#!/usr/bin/env python3
"""The HUD font's (fnt_console) letters beyond ASCII, for every code page a KOTOR edition
can use (KMRP issue 122, 2026-12-06): Windows-1252's accented letters and signs, the
Central European, Turkish and Baltic letters, Cyrillic, Greek and the capital sharp s.

The original fnt_console holds ASCII only. These are written as hud_font_geometry.py
writes the ASCII letters: exact shapes on the original's 8 by 16 pixel grid, with its pen
(STEM wide, BAR tall), its corner radius R and its rows (capitals 3 to 12, small letters
5 to 12, descenders to 15).

  * A mark stands over a capital in rows 0 to 2 and over a small letter in rows 2 to 4,
    where the original's i has its dot, a row clear of the letter either way. Marks
    below (cedilla, ogonek, comma) hang in rows 12 to 15.
  * An accented letter is its base letter and its mark (ı, the dotless i, under the
    small i's marks), so every Á stands exactly as its A.
  * Cyrillic and Greek letters of a Latin letter's shape are that letter; the others are
    drawn with the same strokes (Б from E's top bar and B's lower bowl, Я from R turned
    round, Ш from three stems, ...). The small Cyrillic letters are mostly small
    capitals, as Cyrillic writes them; the small Greek letters have their own shapes.
"""

from __future__ import annotations

import math
import unicodedata


def add_international(G) -> None:
    """Add the letters to hud_font_geometry's GLYPHS (G is that module)."""
    glyph, stroke, rect, poly, band, cut = G.glyph, G.stroke, G.rect, G.poly, G.band, G.cut
    R, SLANT, THIN, GL = G.R, G.SLANT, G.THIN, G.GLYPHS
    P = (1.6, 1)           # the narrower pen of letters with three strokes across or a mark

    def same(ch, src):
        GL[ch] = list(GL[src])

    def mirrored(parts):
        return [(s, [(8 - x, y) for x, y in pts]) for s, pts in parts]

    def moved(parts, dx=0.0, dy=0.0):
        return [(s, [(x + dx, y + dy) for x, y in pts]) for s, pts in parts]

    # ---- marks: (top, bottom) rows of a mark over a capital and over a small letter ----
    CAP, LOW = (0.0, 2.0), (2.0, 4.0)

    def mark(name, zone, cx=4.0):
        t, b = zone
        dx = cx - 4.0
        m = {
            "acute": stroke([(5.3, t + 0.5), (3.7, b - 0.5)], pen=P),
            "grave": stroke([(2.7, t + 0.5), (4.3, b - 0.5)], pen=P),
            "circumflex": stroke([(2.2, b - 0.5), (4, t + 0.5), (5.8, b - 0.5)], [0, 0.2, 0], pen=(1.4, 1)),
            "caron": stroke([(2.2, t + 0.5), (4, b - 0.5), (5.8, t + 0.5)], [0, 0.2, 0], pen=(1.4, 1)),
            "dieresis": rect(1, t, 3, b) + rect(5, t, 7, b),
            "macron": rect(2, b - 1, 6, b),
            "breve": stroke([(2.5, t + 0.2), (2.5, b - 0.5), (5.5, b - 0.5), (5.5, t + 0.2)], [0, 0.6, 0.6, 0], pen=THIN),
            "dot": rect(3, t, 5, b),
            "ring": stroke([(2.5, t + 0.5), (5.5, t + 0.5), (5.5, b + 0.1), (2.5, b + 0.1)], 0.6, pen=THIN, closed=True),
            "tilde": _wave(1.5, 6.5, (t + b) / 2, 0.55),
            "dblacute": stroke([(3.9, t + 0.5), (2.7, b - 0.5)], pen=(1.2, 1)) + stroke([(6.3, t + 0.5), (5.1, b - 0.5)], pen=(1.2, 1)),
            "tonos": stroke([(4.6, t + 0.4), (3.9, b - 0.4)], pen=P),
            "dialytikatonos": rect(1, t + 0.5, 2.5, b) + rect(5.5, t + 0.5, 7, b) + stroke([(4.5, t + 0.2), (3.8, b - 0.3)], pen=(1.3, 1)),
            "turnedcomma": stroke([(3.6, t + 0.4), (4.5, b - 0.3)], pen=P),
        }[name]
        return moved(m, dx)

    def _below(name, cx=4.0):
        return {
            "cedilla": stroke([(cx, 11.8), (cx, 13.1), (cx + 1.4, 13.1), (cx + 1.4, 14.5), (cx - 1.2, 14.5)],
                              [0, 0, 0.5, 0.5, 0], pen=THIN),
            "ogonek": stroke([(cx, 11.8), (cx - 1, 13.1), (cx - 1, 14.2), (cx + 0.9, 14.5)], [0, 0.6, 0.6, 0], pen=THIN),
            "comma": stroke([(cx + 0.5, 12.9), (cx - 0.4, 14.6)], pen=P),
        }[name]

    def _wave(x0, x1, yc, amp):
        top, bottom = [], []
        for k in range(41):
            x = x0 + (x1 - x0) * k / 40
            y = yc + amp * math.sin((x - x0) / (x1 - x0) * 2 * math.pi + math.pi)
            top.append((x, y - 0.5))
            bottom.append((x, y + 0.5))
        return [("+", top + bottom[::-1])]

    # The bases a mark goes on: ı under the small i's marks.
    glyph("ı", GL["i"][1:])                                    # ı: the small i less its dot
    tall_small = set("bdfhklt")                                    # small letters as tall as capitals

    COMBINING = {"́": "acute", "̀": "grave", "̂": "circumflex", "̌": "caron",
                 "̈": "dieresis", "̄": "macron", "̆": "breve", "̇": "dot",
                 "̊": "ring", "̃": "tilde", "̋": "dblacute"}
    BELOW = {"̧": "cedilla", "̨": "ogonek"}
    # where a mark below hangs: the letter's foot (the ogonek), its middle (cedilla, comma)
    OGONEK_AT = {"A": 6, "a": 6, "E": 5.5, "e": 5.5, "I": 4.5, "i": 5, "U": 5.5, "u": 6.5}
    MIDDLE = {"t": 3.5, "T": 4, "N": 4.5}
    COMMA_BELOW = set("ĢĶķĻļŅņŖŗ")

    def compose(ch):
        if ch in GL:
            return
        parts = unicodedata.normalize("NFD", ch)
        base, marks = parts[0], parts[1:]
        if ch in COMMA_BELOW:
            base, marks = parts[0], ""
            GL[ch] = list(GL[base]) + _below("comma", MIDDLE.get(base, 4))
            return
        if base in ("i", "і") and marks:          # i and Cyrillic і: the marks replace the dot
            base = "ı"
        if base not in GL or not marks:
            return
        out = list(GL[base])
        for m in marks:
            if m in BELOW:
                name = BELOW[m]
                cx = OGONEK_AT.get(parts[0], 6) if name == "ogonek" else MIDDLE.get(parts[0], 4)
                out += _below(name, cx)
            elif m in COMBINING:
                zone = CAP if (parts[0].isupper() or parts[0] in tall_small) else LOW
                out += mark(COMBINING[m], zone)
            else:
                return
        GL[ch] = out

    # ---- Latin letters that are not a letter and a mark ----
    glyph("Æ", stroke([(1.5, 11.5), (1.5, 5.2), (3.2, 3.5), (7.3, 3.5)], [0, 1.1, 0.6, 0], pen=SLANT),
          stroke([(4.6, 3.5), (4.6, 11.5), (7.3, 11.5)], pen=SLANT), stroke([(1.5, 8.5), (6.6, 8.5)]))      # Æ
    glyph("æ", stroke([(1.5, 5.5), (4.5, 5.5), (4.5, 11.5)], [0, 1, 0], pen=SLANT),
          stroke([(4.5, 8.5), (1.5, 8.5), (1.5, 11.5), (7.2, 11.5)], [0, 1, 1, 0], pen=SLANT),
          stroke([(4.5, 8.5), (7.2, 8.5), (7.2, 6.5), (6.2, 5.5), (4.5, 5.5)], [0, 0, 0.6, 0.6, 0], pen=SLANT))  # æ
    glyph("Œ", stroke([(7.3, 3.5), (2.4, 3.5), (1.4, 4.8), (1.4, 10.2), (2.4, 11.5), (7.3, 11.5)],
                           [0, 0, 0.9, 0.9, 0, 0], pen=SLANT), stroke([(4.6, 3.5), (4.6, 11.5)], pen=SLANT),
          stroke([(4.6, 7.5), (6.7, 7.5)]))                                                           # Œ
    glyph("œ", stroke([(4.5, 5.5), (1.5, 5.5), (1.5, 11.5), (4.5, 11.5)], [0, 1, 1, 0], pen=SLANT),
          stroke([(4.5, 5.5), (4.5, 11.5)], pen=SLANT),
          stroke([(4.5, 8.5), (7.2, 8.5), (7.2, 5.5), (4.5, 5.5)], [0, 0, 1, 0], pen=SLANT),
          stroke([(4.5, 11.5), (7.2, 11.5)], pen=SLANT))                                            # œ
    glyph("Ø", GL["O"], band(5.6, 2.2, 1.4, 12.8, w=1))                                       # Ø
    glyph("ø", GL["o"], band(5.6, 4.4, 1.4, 12.6, w=1))                                       # ø
    glyph("ß", stroke([(2, 11.5), (2, 5), (3.2, 3.5), (5.4, 3.5), (6, 4.3), (6, 6.4), (4.2, 7.5)],
                           [0, 1, 0.5, 0.6, 0, 0, 0]),
          stroke([(4.2, 7.5), (6, 8.5), (6, 11.5), (3.6, 11.5)], [0, 0.8, 0.8, 0]))               # ß
    glyph("ẞ", stroke([(2, 11.5), (2, 4.6), (3.1, 3.5), (6, 3.5), (6, 4.3), (4, 7.4)], [0, 1, 0.6, 0, 0, 0]),
          stroke([(4, 7.4), (5.4, 7.6), (6.2, 8.6), (6.2, 10.6), (5.3, 11.5), (3.4, 11.5)], [0, 0.6, 0.4, 0.4, 0.6, 0]))  # ẞ
    glyph("Þ", stroke([(2, 3.5), (2, 11.5)]), stroke([(2, 5.5), (6, 5.5), (6, 9.5), (2, 9.5)], [0, R, R, 0]))  # Þ
    glyph("þ", stroke([(2, 3.5), (2, 14.5)]), stroke([(2, 5.5), (6, 5.5), (6, 11.5), (2, 11.5)], [0, R, R, 0]))  # þ
    glyph("Ð", GL["D"], stroke([(0.6, 7.5), (3.6, 7.5)]))                                   # Ð
    same("Đ", "Ð")                                                                     # Đ
    glyph("ð", stroke([(2, 6.5), (6, 6.5), (6, 11.5), (2, 11.5)], R, closed=True),
          stroke([(3.4, 3.3), (6, 5.3), (6, 7)], [0, 0.8, 0]), stroke([(3.6, 5.2), (6.2, 3.8)], pen=THIN))  # ð
    glyph("đ", GL["d"], stroke([(3.8, 4.5), (7.8, 4.5)]))                                     # đ
    glyph("Ł", GL["L"], stroke([(0.5, 9.2), (3.8, 6.6)], pen=(1.2, 1)))  # Ł
    glyph("ł", GL["l"], stroke([(2.2, 8.8), (5.8, 6.4)], pen=(1.2, 1)))                       # ł
    glyph("ƒ", stroke([(6.5, 3.5), (5, 3.5), (4, 4.5), (4, 13.5), (3, 14.5), (1.5, 14.5)], [0, 0.8, 0.8, 0.8, 0.8, 0]),
          stroke([(2, 7.5), (6, 7.5)]))                                                         # ƒ
    # the caron after a stem, a short stroke beside the letter's top; d's stem stands at
    # the cell's right edge, so ď has its caron over it, in the capitals' mark rows
    glyph("ď", GL["d"], mark("caron", CAP))                                                   # ď
    glyph("ľ", GL["l"], stroke([(6.7, 3.2), (6.2, 5.2)], pen=(1.2, 1)))                       # ľ
    glyph("ť", GL["t"], stroke([(5.7, 2.4), (5.2, 4.3)], pen=(1.2, 1)))                       # ť
    glyph("Ľ", GL["L"], stroke([(4.9, 3.2), (4.4, 5.2)], pen=(1.2, 1)))                       # Ľ
    glyph("İ", GL["I"], mark("dot", CAP))                                                     # İ
    glyph("ģ", GL["g"], mark("turnedcomma", LOW))                                             # ģ

    # ---- Cyrillic ----
    for cyr, lat in zip("АВЕЅІЈКМНОРСТХаеорсхуѕіј", "ABESIJKMHOPCTXaeopcxysij"):
        same(cyr, lat)
    X5 = 5.5                                                   # a small letter's top bar centre
    glyph("Б", stroke([(6, 3.5), (2, 3.5), (2, 11.5)]), stroke([(2, 7.5), (6, 7.5), (6, 11.5), (2, 11.5)], [0, R, R, 0]))
    glyph("б", stroke([(6, 3.5), (3, 3.5), (2, 4.5), (2, 11.5)], [0, 0.8, 0.8, 0]),
          stroke([(2, 7.5), (6, 7.5), (6, 11.5), (2, 11.5)], [0, R, R, 0]))
    glyph("в", stroke([(2, X5), (2, 11.5)]), stroke([(2, X5), (5.6, X5), (5.6, 8.5), (2, 8.5)], [0, 1, 1, 0]),
          stroke([(2, 8.5), (6, 8.5), (6, 11.5), (2, 11.5)], [0, 1, 1, 0]))
    glyph("Г", stroke([(6, 3.5), (2, 3.5), (2, 11.5)]))
    glyph("г", stroke([(6, X5), (2, X5), (2, 11.5)]))
    glyph("Ґ", stroke([(6, 1.8), (6, 3.5), (2, 3.5), (2, 11.5)]))
    glyph("ґ", stroke([(6, 4), (6, X5), (2, X5), (2, 11.5)]))
    for ch, top in (("Д", 3.5), ("д", X5)):
        glyph(ch, stroke([(2.7, 11.5), (3.2, top), (6.2, top), (6.2, 11.5)], pen=SLANT),
              rect(0.6, 11, 7.8, 12), rect(0.6, 11, 1.6, 14), rect(6.8, 11, 7.8, 14))
    for ch, top in (("Ж", 3.5), ("ж", X5)):
        mid = (top + 11.5) / 2
        arm = stroke([(7.4, top), (7.4, top + 0.8), (4.7, mid), (7.4, 11.5 - 0.8), (7.4, 11.5)], [0, 0.6, 0.3, 0.6, 0], pen=(1.2, 1))
        glyph(ch, arm, mirrored(arm), stroke([(4, top), (4, 11.5)], pen=(1.4, 1)))
    same("З", "3")
    glyph("з", stroke([(2, 6.5), (2, X5), (6, X5), (6, 8.5), (3.6, 8.5)], [0, R, R, R, 0]),
          stroke([(3.6, 8.5), (6, 8.5), (6, 11.5), (2, 11.5), (2, 10.5)], [0, R, R, R, 0]))
    for ch, top in (("И", 3.5), ("и", X5)):
        glyph(ch, stroke([(2, top), (2, 11.5)], pen=SLANT), stroke([(7, top), (7, 11.5)], pen=SLANT),
              stroke([(2, 11.5), (7, top)], pen=SLANT))
    glyph("к", stroke([(2, X5), (2, 11.5)]), GL["k"][len(stroke([(2, 3.5), (2, 11.5)])):])
    for ch, top in (("Л", 3.5), ("л", X5)):
        glyph(ch, stroke([(0.9, 11.5), (2, 11.5), (2.8, 10.6), (2.8, top), (6, top), (6, 11.5)], [0, 0.5, 0.5, 0, 0, 0]))
    glyph("м", stroke([(2, X5), (2, 11.5)], pen=SLANT), stroke([(7, X5), (7, 11.5)], pen=SLANT),
          stroke([(2, X5), (4.5, 9.6)], pen=SLANT), stroke([(7, X5), (4.5, 9.6)], pen=SLANT))
    glyph("н", stroke([(2, X5), (2, 11.5)]), stroke([(6, X5), (6, 11.5)]), stroke([(2, 8.5), (6, 8.5)]))
    glyph("П", stroke([(2, 11.5), (2, 3.5), (6, 3.5), (6, 11.5)]))
    glyph("п", stroke([(2, 11.5), (2, X5), (6, X5), (6, 11.5)]))
    glyph("т", stroke([(2, X5), (6, X5)]), stroke([(4, X5), (4, 11.5)]))
    glyph("У", stroke([(2, 3.5), (2, 7.5), (6, 7.5)], [0, R, 0]),
          stroke([(6, 3.5), (6, 9.5), (4.5, 11.2), (3, 11.5), (2, 11.5)], [0, 0.6, 0.6, 0.4, 0]))
    glyph("Ф", stroke([(1, 5.5), (7, 5.5), (7, 9.5), (1, 9.5)], R, pen=P, closed=True), stroke([(4, 3.5), (4, 11.5)], pen=P))
    glyph("ф", stroke([(1, 6.5), (7, 6.5), (7, 10.5), (1, 10.5)], R, pen=P, closed=True), stroke([(4, 3.5), (4, 14.5)], pen=P))
    for ch, top in (("Ц", 3.5), ("ц", X5)):
        glyph(ch, stroke([(2, top), (2, 11.5), (6, 11.5)]), stroke([(6, top), (6, 11.5)]), rect(6, 11, 7.6, 14))
    for ch, top in (("Ч", 3.5), ("ч", X5)):
        glyph(ch, stroke([(2, top), (2, (top + 11.5) / 2), (6, (top + 11.5) / 2)], [0, R, 0]), stroke([(6, top), (6, 11.5)]))
    for ch, top in (("Ш", 3.5), ("ш", X5)):
        glyph(ch, stroke([(1.8, top), (1.8, 11.5), (7.1, 11.5), (7.1, top)], pen=SLANT),
              stroke([(4.45, top), (4.45, 11.5)], pen=SLANT))
        glyph({"Ш": "Щ", "ш": "щ"}[ch], GL[ch], rect(6.6, 11, 8, 14))
    for ch, top in (("Ъ", 3.5), ("ъ", X5)):
        mid = 7.5 if top < 5 else 8.5
        glyph(ch, stroke([(0.8, top), (2.6, top), (2.6, 11.5)], pen=SLANT),
              stroke([(2.6, mid), (6.6, mid), (6.6, 11.5), (2.6, 11.5)], [0, R, R, 0], pen=SLANT))
    for ch, top in (("Ы", 3.5), ("ы", X5)):
        mid = 7.5 if top < 5 else 8.5
        glyph(ch, stroke([(1.6, top), (1.6, 11.5)], pen=SLANT),
              stroke([(1.6, mid), (4.6, mid), (4.6, 11.5), (1.6, 11.5)], [0, 1, 1, 0], pen=SLANT),
              stroke([(7.1, top), (7.1, 11.5)], pen=SLANT))
    for ch, top in (("Ь", 3.5), ("ь", X5)):
        mid = 7.5 if top < 5 else 8.5
        glyph(ch, stroke([(2, top), (2, 11.5)]), stroke([(2, mid), (6, mid), (6, 11.5), (2, 11.5)], [0, R, R, 0]))
    glyph("Э", stroke([(2, 5.5), (2, 3.5), (6, 3.5), (6, 11.5), (2, 11.5), (2, 9.5)], [0, R, R, R, R, 0]),
          stroke([(3, 7.5), (6, 7.5)]))
    glyph("э", stroke([(2, 6.5), (2, X5), (6, X5), (6, 11.5), (2, 11.5), (2, 10.5)], [0, R, R, R, R, 0]),
          stroke([(3, 8.5), (6, 8.5)]))
    glyph("Є", GL["C"], stroke([(2, 7.5), (5, 7.5)]))
    glyph("є", GL["c"], stroke([(2, 8.5), (5, 8.5)]))
    for ch, top in (("Ю", 3.5), ("ю", X5)):
        mid = (top + 11.5) / 2
        glyph(ch, stroke([(1.4, top), (1.4, 11.5)], pen=P), stroke([(1.4, mid), (3.6, mid)]),
              stroke([(3.8, top), (7.2, top), (7.2, 11.5), (3.8, 11.5)], 1.0, pen=P, closed=True))
    glyph("Я", stroke([(6, 11.5), (6, 3.5), (2, 3.5), (2, 7.5), (6, 7.5)], [0, 0, R, R, 0]),
          stroke([(4, 7.5), (2, 9.5), (2, 11.5)], [0, 0.6, 0]))
    glyph("я", stroke([(6, 11.5), (6, X5), (2, X5), (2, 8.5), (6, 8.5)], [0, 0, R, R, 0]),
          stroke([(4, 8.5), (2, 10), (2, 11.5)], [0, 0.6, 0]))
    glyph("Ћ", stroke([(0.8, 3.5), (5.5, 3.5)]), stroke([(2.5, 3.5), (2.5, 11.5)]),
          stroke([(2.5, 7), (6, 7), (6, 11.5)], [0, R, 0]))
    glyph("Ђ", stroke([(0.8, 3.5), (5.5, 3.5)]), stroke([(2.5, 3.5), (2.5, 11.5)]),
          stroke([(2.5, 7), (6, 7), (6, 12.5), (5, 13.5), (4, 13.5)], [0, R, 0.6, 0.4, 0]))
    glyph("ћ", stroke([(0.8, 4.5), (4.5, 4.5)]), stroke([(2, 3.5), (2, 11.5)]), stroke([(2, 6.5), (6, 6.5), (6, 11.5)], [0, R, 0]))
    glyph("ђ", stroke([(0.8, 4.5), (4.5, 4.5)]), stroke([(2, 3.5), (2, 11.5)]),
          stroke([(2, 6.5), (6, 6.5), (6, 12.5), (5, 13.5), (4, 13.5)], [0, R, 0.6, 0.4, 0]))
    for ch, top in (("Љ", 3.5), ("љ", X5)):
        mid = 7.5 if top < 5 else 8.5
        glyph(ch, stroke([(0.4, 11.5), (1, 11.5), (1.6, 10.6), (1.6, top), (4.4, top), (4.4, 11.5)],
                         [0, 0.4, 0.4, 0, 0, 0], pen=(1.4, 1)),
              stroke([(4.4, mid), (7.2, mid), (7.2, 11.5), (4.4, 11.5)], [0, 1, 1, 0], pen=(1.4, 1)))
    for ch, top in (("Њ", 3.5), ("њ", X5)):
        mid = 7.5 if top < 5 else 8.5
        glyph(ch, stroke([(1.4, top), (1.4, 11.5)], pen=(1.4, 1)), stroke([(4.4, top), (4.4, 11.5)], pen=(1.4, 1)),
              stroke([(1.4, mid), (4.4, mid)]),
              stroke([(4.4, mid), (7.2, mid), (7.2, 11.5), (4.4, 11.5)], [0, 1, 1, 0], pen=(1.4, 1)))
    for ch, top in (("Џ", 3.5), ("џ", X5)):
        glyph(ch, stroke([(2, top), (2, 11.5), (6, 11.5), (6, top)]), rect(3, 11, 5, 14))

    # ---- Greek ----
    for grk, lat in zip("ΑΒΕΖΗΙΚΜΝΟΡΤΥΧον", "ABEZHIKMNOPTYXov"):
        same(grk, lat)
    same("Γ", "Г")
    same("κ", "к")                                     # κ: the small capital, as к
    same("Π", "П")
    same("Φ", "Ф")
    glyph("Δ", stroke([(1.2, 11.5), (4, 3.5), (6.8, 11.5)], [0, 0.4, 0], pen=P), stroke([(1, 11.5), (7, 11.5)]))
    glyph("Θ", GL["O"], stroke([(3, 7.5), (5, 7.5)]))
    glyph("Λ", stroke([(1.2, 11.5), (4, 3.5), (6.8, 11.5)], [0, 0.4, 0], pen=P))
    glyph("Ξ", stroke([(1.5, 3.5), (6.5, 3.5)]), stroke([(2.5, 7.5), (5.5, 7.5)]), stroke([(1.5, 11.5), (6.5, 11.5)]))
    glyph("Σ", stroke([(6.5, 3.5), (1.5, 3.5), (1.5, 4.2), (4.3, 7.5), (1.5, 10.8), (1.5, 11.5), (6.5, 11.5)],
                      [0, 0, 0.4, 0.3, 0.4, 0, 0], pen=P))
    glyph("Ψ", stroke([(1.6, 3.5), (1.6, 6.5), (2.6, 7.5), (5.4, 7.5), (6.4, 6.5), (6.4, 3.5)], [0, 0.6, 0, 0, 0.6, 0], pen=P),
          stroke([(4, 3.5), (4, 11.5)], pen=P))
    glyph("Ω", stroke([(0.8, 11.5), (2.6, 11.5), (2.6, 10.5), (1.6, 9), (1.6, 4.6), (2.6, 3.5), (5.4, 3.5), (6.4, 4.6),
                       (6.4, 9), (5.4, 10.5), (5.4, 11.5), (7.2, 11.5)], [0, 0, 0.5, 0.6, 1, 1, 1, 1, 0.6, 0.5, 0, 0], pen=P))
    glyph("α", stroke([(6, X5), (2, X5), (2, 11.5), (6, 11.5)], [0, R, R, 0]), stroke([(6, X5), (6, 10.5), (7, 11.5)], [0, 0.6, 0]))
    glyph("β", stroke([(2, 14.5), (2, 5), (3.2, 3.5), (5.4, 3.5), (6, 4.5), (6, 6.4), (4.2, 7.5)], [0, 1, 0.5, 0.6, 0, 0, 0]),
          stroke([(4.2, 7.5), (6, 8.5), (6, 11.5), (2, 11.5)], [0, 0.8, 0.8, 0]))
    glyph("γ", stroke([(1.6, X5), (1.6, 6.5), (4, 10.5), (6.4, 6.5), (6.4, X5)], [0, 0.6, 0.4, 0.6, 0], pen=P),
          stroke([(4, 10.5), (4, 14.5)], pen=P))
    glyph("δ", GL["o"], stroke([(4.5, X5), (2.4, 4.5), (2.4, 3.5), (6, 3.5)], [0, 0.6, 0, 0], pen=P))
    glyph("ε", stroke([(6, X5), (2, X5), (2, 11.5), (6, 11.5)], [0, R, R, 0]), stroke([(2, 8.5), (5, 8.5)]))
    glyph("ζ", stroke([(2, 3.5), (6, 3.5), (6, 4.2), (2, 9), (2, 11.5), (5.5, 11.5), (5.5, 13.5), (4.5, 14)],
                      [0, 0, 0.5, 0.6, 0.6, 0.6, 0.5, 0], pen=P))
    glyph("η", stroke([(2, X5), (2, 11.5)]), stroke([(2, X5), (6, X5), (6, 14.5)], [0, R, 0]))
    glyph("θ", stroke([(2, 3.5), (6, 3.5), (6, 11.5), (2, 11.5)], R, closed=True), stroke([(2, 7.5), (6, 7.5)]))
    glyph("ι", stroke([(3.5, X5), (3.5, 10.5), (4.5, 11.5), (6, 11.5)], [0, 0, 0.8, 0]))
    glyph("λ", stroke([(1.6, 3.5), (2.8, 3.5), (6.4, 11.5)], [0, 0.6, 0], pen=P), stroke([(4.2, 7.4), (1.6, 11.5)], pen=P))
    glyph("μ", stroke([(2, X5), (2, 14.5)]), stroke([(2, 11.5), (5, 11.5), (6, 10.5)], [0, 0.8, 0]), stroke([(6, X5), (6, 11.5)]))
    glyph("ξ", GL["ζ"], stroke([(3, 7.5), (6, 7.5)]))
    glyph("π", stroke([(1, X5), (7, X5)]), stroke([(2.5, X5), (2.5, 11.5)]), stroke([(5.5, X5), (5.5, 10.5), (6.5, 11.5)], [0, 0.6, 0]))
    glyph("ρ", stroke([(2, X5), (6, X5), (6, 11.5), (2, 11.5)], R, closed=True), stroke([(2, 8), (2, 14.5)]))
    glyph("σ", stroke([(7, X5), (2, X5), (2, 11.5), (6, 11.5), (6, 6.2)], [0, R, R, R, 0]))
    glyph("ς", stroke([(6, X5), (2, X5), (2, 10), (5, 11.5), (5, 13.5), (4, 14)], [0, R, 0.8, 0.5, 0.4, 0]))
    glyph("τ", stroke([(1.5, X5), (6.5, X5)]), stroke([(4, X5), (4, 10.5), (5, 11.5), (6, 11.5)], [0, 0, 0.8, 0]))
    glyph("υ", stroke([(2, X5), (2, 11.5), (6, 11.5), (6, X5)], [0, R, R, 0]))
    glyph("φ", stroke([(1, X5), (7, X5), (7, 11.5), (1, 11.5)], R, pen=P, closed=True), stroke([(4, 3.5), (4, 14.5)], pen=P))
    glyph("χ", stroke([(1.8, X5), (6.2, 14.5)], pen=P), stroke([(6.2, X5), (1.8, 14.5)], pen=P))
    glyph("ψ", stroke([(1.4, X5), (1.4, 10), (2.4, 11.5), (5.6, 11.5), (6.6, 10), (6.6, X5)], [0, 0.6, 0, 0, 0.6, 0], pen=(1.4, 1)),
          stroke([(4, 3.5), (4, 14.5)], pen=(1.4, 1)))
    glyph("ω", stroke([(1.4, X5), (1.4, 10.5), (2.4, 11.5), (3.4, 11.5), (4, 10), (4.6, 11.5), (5.6, 11.5), (6.6, 10.5), (6.6, X5)],
                      [0, 0.6, 0.4, 0.3, 0, 0.3, 0.4, 0.6, 0], pen=(1.4, 1)))
    # the tonos stands before a capital (in the corner left of its top), over a small letter
    for ch in "ΆΈΉΊΌΎΏ":
        base = unicodedata.normalize("NFD", ch)[0]
        glyph(ch, GL[base], stroke([(1.2, 0.6), (0.6, 2.6)], pen=(1.2, 1)))
    for ch in "άέήίόύώ":
        base = unicodedata.normalize("NFD", ch)[0]
        glyph(ch, GL[base], mark("tonos", LOW))
    glyph("ϊ", GL["ι"], mark("dieresis", LOW))
    glyph("ϋ", GL["υ"], mark("dieresis", LOW))
    glyph("ΐ", GL["ι"], mark("dialytikatonos", LOW))
    glyph("ΰ", GL["υ"], mark("dialytikatonos", LOW))
    glyph("Ϊ", GL["I"], mark("dieresis", CAP))
    glyph("Ϋ", GL["Y"], mark("dieresis", CAP))

    # ---- spacing marks and signs ----
    glyph("΄", mark("tonos", LOW))                                    # ΄
    glyph("΅", mark("dialytikatonos", LOW))                           # ΅
    glyph("ˇ", mark("caron", LOW))
    glyph("˘", mark("breve", LOW))
    glyph("˙", mark("dot", LOW))
    glyph("˝", mark("dblacute", LOW))
    glyph("˛", _below("ogonek", 4.5))
    glyph("´", mark("acute", LOW))
    glyph("¨", mark("dieresis", LOW))
    glyph("¯", mark("macron", LOW))
    glyph("¸", _below("cedilla"))
    glyph("ˆ", mark("circumflex", LOW))
    glyph("˜", mark("tilde", LOW))
    glyph("°", stroke([(2.5, 3.5), (5.5, 3.5), (5.5, 6.5), (2.5, 6.5)], 1.0, pen=THIN, closed=True))   # °
    glyph("№", stroke([(0.9, 3.5), (0.9, 11.5)], pen=(1.2, 1)), stroke([(4.1, 3.5), (4.1, 11.5)], pen=(1.2, 1)),
          stroke([(0.9, 3.5), (4.1, 11.5)], pen=(1.2, 1)),
          stroke([(5.3, 4), (7.4, 4), (7.4, 7), (5.3, 7)], 0.6, pen=THIN, closed=True), rect(4.8, 8.5, 7.9, 9.5))  # №
    glyph("―", rect(0, 8, 8, 9))                                      # ―
    glyph("–", rect(1, 8, 7, 9))                                      # –
    glyph("—", rect(0, 8, 8, 9))                                      # —
    glyph("­", GL["-"])                                               # soft hyphen
    glyph("‘", stroke([(3.8, 3.4), (4.6, 5.6)], pen=P))               # ‘
    glyph("’", stroke([(4.6, 3.4), (3.8, 5.6)], pen=P))               # ’
    glyph("‚", stroke([(4.6, 10.4), (3.8, 12.6)], pen=P))             # ‚
    glyph("“", stroke([(2.4, 3.4), (3.2, 5.6)], pen=P), stroke([(5.4, 3.4), (6.2, 5.6)], pen=P))  # “
    glyph("”", stroke([(3.2, 3.4), (2.4, 5.6)], pen=P), stroke([(6.2, 3.4), (5.4, 5.6)], pen=P))  # ”
    glyph("„", stroke([(3.2, 10.4), (2.4, 12.6)], pen=P), stroke([(6.2, 10.4), (5.4, 12.6)], pen=P))  # „
    glyph("…", rect(0.5, 10, 2, 12) + rect(3.25, 10, 4.75, 12) + rect(6, 10, 7.5, 12))   # …
    glyph("•", stroke([(3, 7), (5, 7), (5, 9), (3, 9)], 0.8, pen=(2, 2), closed=True))           # •
    glyph("·", rect(3, 7, 5, 9))                                      # ·
    glyph("«", band(3.8, 5.5, 1, 8.5, w=1.3) + band(1, 8.5, 3.8, 11.5, w=1.3)
          + band(7, 5.5, 4.2, 8.5, w=1.3) + band(4.2, 8.5, 7, 11.5, w=1.3))                                # «
    glyph("»", mirrored(GL["«"]))                                # »
    glyph("‹", band(5.3, 5.5, 2.5, 8.5, w=1.4) + band(2.5, 8.5, 5.3, 11.5, w=1.4))                  # ‹
    glyph("›", mirrored(GL["‹"]))                                # ›
    glyph("¡", moved([(s, [(x, 15 - y) for x, y in p]) for s, p in GL["!"]], dy=0))                 # ¡
    glyph("¿", [(s, [(8 - x, 15 - y) for x, y in p]) for s, p in GL["?"]])                          # ¿
    glyph("×", stroke([(2, 6), (6, 11)], pen=(1.4, 1)), stroke([(6, 6), (2, 11)], pen=(1.4, 1)))   # ×
    glyph("÷", rect(1, 8, 7, 9), rect(3, 5.5, 5, 7), rect(3, 10, 5, 11.5))                         # ÷
    glyph("±", rect(3.5, 4.5, 4.5, 10), rect(1, 6.5, 7, 7.5), rect(1, 11, 7, 12))                  # ±
    glyph("¬", stroke([(1, 7.5), (6.5, 7.5), (6.5, 10)]))                                           # ¬
    glyph("¦", rect(3, 3, 5, 7), rect(3, 9, 5, 14))                                                 # ¦
    glyph("§", stroke([(6, 4.5), (6, 3.5), (2, 3.5), (2, 6.5), (6, 8.5), (6, 11.5), (2, 11.5), (2, 10.5)],
                           [0, R, R, 0.8, 0.8, R, R, 0], pen=(1.6, 1)),
          stroke([(2, 6.5), (2, 8.5)], pen=(1.6, 1)), stroke([(6, 6.5), (6, 8.5)], pen=(1.6, 1)))       # §
    glyph("¶", stroke([(3.5, 3.5), (6.5, 3.5), (6.5, 13)], pen=(1.4, 1)), rect(3.6, 3, 4.6, 13),
          stroke([(3.5, 3.5), (1.5, 3.5), (1.5, 7.5), (3.5, 7.5)], [0, 1, 1, 0], pen=(2, 1)))          # ¶
    glyph("©", G.ring(0.5, 3, 7.5, 12, ro=2.4, ri=1.6, stem=1),
          stroke([(5.2, 6), (3, 6), (3, 9), (5.2, 9)], [0, 0.6, 0.6, 0], pen=THIN))                     # ©
    glyph("®", G.ring(0.5, 3, 7.5, 12, ro=2.4, ri=1.6, stem=1),
          stroke([(3, 10), (3, 5.5), (5, 5.5), (5, 7.5), (3, 7.5)], [0, 0, 0.5, 0.5, 0], pen=THIN),
          stroke([(4, 7.5), (5, 10)], pen=THIN))                                                        # ®
    glyph("™", rect(0.3, 3, 3.3, 4), rect(1.3, 3, 2.3, 7.5),
          stroke([(4, 7.5), (4, 3.5), (5.6, 5.6), (7.2, 3.5), (7.2, 7.5)], pen=(1, 1)))                 # ™
    glyph("µ", GL["μ"])                                                                             # µ
    glyph("ª", stroke([(3, 3.5), (5.5, 3.5), (5.5, 7.5), (2.5, 7.5), (2.5, 5.5), (5.5, 5.5)], [0, 0.6, 0, 0.6, 0.6, 0], pen=THIN),
          rect(2, 8.5, 6, 9.5))                                                                          # ª
    glyph("º", stroke([(2.5, 3.5), (5.5, 3.5), (5.5, 7.5), (2.5, 7.5)], 0.8, pen=THIN, closed=True), rect(2, 8.5, 6, 9.5))  # º
    for sup, src in (("¹", "1"), ("²", "2"), ("³", "3")):
        glyph(sup, [(s, [(2 + (x - 2) * 0.5, 1.5 + y * 0.5) for x, y in p]) for s, p in GL[src]])
    for ch, (a, b) in (("¼", ("1", "4")), ("½", ("1", "2")), ("¾", ("3", "4"))):
        glyph(ch, [(s, [(0.3 + x * 0.45, 0.6 + y * 0.5) for x, y in p]) for s, p in GL[a]],
              [(s, [(4 + x * 0.45, 6.2 + y * 0.5) for x, y in p]) for s, p in GL[b]],
              band(6.4, 3, 1.6, 13, w=0.9))
    glyph("¢", GL["c"], rect(3.5, 4, 4.5, 13))                                                   # ¢
    glyph("£", stroke([(6.5, 4.5), (6.5, 3.5), (4, 3.5), (3, 4.5), (3, 11.5)], [0, 0, 0.8, 0.8, 0], pen=(1.8, 1)),
          stroke([(1, 7.5), (5, 7.5)]), stroke([(1, 11.5), (7, 11.5)]))                                 # £
    glyph("¥", stroke([(1.6, 3.5), (1.6, 4.6), (4, 7.6), (6.4, 4.6), (6.4, 3.5)], [0, 0.6, 0.4, 0.6, 0], pen=P),
          stroke([(4, 7.6), (4, 11.5)]), stroke([(1.5, 8.5), (6.5, 8.5)]), stroke([(1.5, 10), (6.5, 10)]))  # ¥
    glyph("€", stroke([(6.5, 4.5), (6.5, 3.5), (3, 3.5), (2.2, 4.5), (2.2, 10.5), (3, 11.5), (6.5, 11.5), (6.5, 10.5)],
                           [0, R, 0.8, 0.8, 0.8, 0.8, R, 0], pen=(1.8, 1)),
          stroke([(0.5, 6.5), (5, 6.5)]), stroke([(0.5, 8.5), (5, 8.5)]))                               # €
    glyph("¤", G.ring(2, 5, 6, 10, ro=1.2, ri=0.4, stem=1),
          stroke([(1.2, 4.2), (2.4, 5.4)], pen=THIN), stroke([(6.8, 4.2), (5.6, 5.4)], pen=THIN),
          stroke([(1.2, 10.8), (2.4, 9.6)], pen=THIN), stroke([(6.8, 10.8), (5.6, 9.6)], pen=THIN))     # ¤
    glyph("†", rect(3.5, 3, 4.5, 13), rect(1.5, 5, 6.5, 6))                                       # †
    glyph("‡", rect(3.5, 3, 4.5, 13), rect(1.5, 5, 6.5, 6), rect(1.5, 10, 6.5, 11))               # ‡
    glyph("‰", stroke([(1, 3.5), (3, 3.5), (3, 5.5), (1, 5.5)], 0.6, pen=THIN, closed=True),
          stroke([(2.6, 9.5), (4.4, 9.5), (4.4, 11.5), (2.6, 11.5)], 0.6, pen=THIN, closed=True),
          stroke([(5.6, 9.5), (7.4, 9.5), (7.4, 11.5), (5.6, 11.5)], 0.6, pen=THIN, closed=True),
          band(5.5, 3, 1.5, 9, w=1))                                                                     # ‰

    # ---- every accented letter of the code pages: its base letter and mark ----
    for code in list(range(0x00C0, 0x0180)) + [0x1E9E] + list(range(0x0386, 0x03D0)) + list(range(0x0400, 0x0460)):
        ch = chr(code)
        if ch.isalpha():
            compose(ch)
