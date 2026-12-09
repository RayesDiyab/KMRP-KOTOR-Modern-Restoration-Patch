# Controller glyph sizing: the one rule and where it applies (issue 131)

> **Reference**, 2026-12-08; a button's element made its whole rectangle on 2026-12-09.
> What the Windows run-time patch does now to size the
> controller glyphs (the pad's button pictures: A, B, X, Y, LB, the sticks and so on).
> What the code did before, site by site, is the lab record
> [`controller-glyph-sizing-audit.md`](controller-glyph-sizing-audit.md). Held to
> [`documentation-standard.md`](documentation-standard.md).

Measured in the KPM test game (`build/party-roster-kpm-check/game`) at 3440x1440 full
screen and in an 800x600 window, English and Russian talk tables, on the modules named
under "The build this describes". Only Windows is covered. The Mac is a handoff item
(below). What was not seen in play is marked as such.

## The build this describes

| File | SHA-256 | Built from |
| --- | --- | --- |
| `patches\kmrp-controller.dll` | `3E734EAA85C3350A312C1263E1A1337C0AAC5C2C1A8048CC19E69512C67D11EF` | `36424d9` plus the issue 131 changes, the dialogue A at 100% included |
| `patches\kmrp.dll` | `95A0AFF0D1FD70D9172C160F098F54A5EF9BC51E47C4BF6FEC31DA1DC55BDBEB` | the same, with the whole-pixel fonts ([`ingame-text-options.md`](ingame-text-options.md) section 5) |

| `patches\kmrp-assets.pack` | `D9D697F70DBD1BF4A1AA8E009C00D5735FA98565E0D67BB5C950AB3127CD5B2F` | unchanged by issue 131 |

The 80% measurements in section 3 were taken on the modules before these two
(`kmrp-controller.dll` `0AE6DE70...`, `kmrp.dll` `7021DD1D...`); the dialogue A at 100% on
these. The rows dated 2026-12-09, a button's glyph from its whole rectangle, on
`kmrp-controller.dll` `97088C90...` and `kmrp.dll` `4B61E800...`, built from `9b5a2ff` with
that change, against `368CB8DB...` and `54BF249D...` (`ab0c0fc`) for the fill area.

No byte of `swkotor.exe` is involved. The sizes are computed in the modules at run time.

## 1. The rule

The maintainer's rule (issue 131, 2026-12-07 and 2026-12-08):

- A glyph is **80% as tall as the element it belongs to**, with 10% clear above and 10%
  below, on the element's middle line.
- Its width follows from its own proportions. Width and height never change apart.
- The element is what the glyph belongs to as laid out now: a **button**'s whole
  rectangle, whatever lines its caption has, with the glyph on the middle of the caption's
  letters (the maintainer, 2026-12-09: "make all buttons centered vertically on the text";
  "Size should be 80% of the buttons whole vertical height"), or, for a conversation
  reply, **one line of text**: a reply that wraps gives its glyph the height of one line,
  and the glyph stands on the last line. A three-line reply gets the same glyph as a
  one-line reply. From 2026-12-08 to 2026-12-09 a button whose caption wrapped also gave
  its glyph one line's height, on its last line.
- The glyph is never made smaller to fit. Where a button has too little room beside its
  caption, a centred caption moves into the room on its other side, and then the glyph
  moves outward over the button's border (since 2026-12-09; before, it shrank).
- **One exception: the A after a conversation reply is 100% of that line**, not 80%
  (the maintainer, 2026-12-08, after seeing it at 80%: "in dialog, can you make the
  glyph size 100%, not 80%?"). Its element is still the reply's last line and it is
  still centred on that line's letters; only the share changes (`kDialogueTenths`).
- Never the screen's resolution, a pixel size or a table per resolution.

It lives in one header, `src/controller-native/K1GlyphSize.h`:

```cpp
constexpr int kTenths = 8;                       // the glyph's share, in tenths
constexpr int kDialogueTenths = 10;              // the conversation reply's A only
inline int Height(int element, int tenths = kTenths)   // (element * tenths + 5) / 10, at least 1
inline KmrpRect Fit(int left, int top, int height,
                    long long glyphWidth, long long glyphHeight, int maxWidth = 0,
                    int tenths = kTenths)
    // h = Height(height, tenths); w = round(h * glyphWidth / glyphHeight)
    // if maxWidth > 0 and w > maxWidth: w = maxWidth, h follows (proportions kept)
    // top += (height - h) / 2                   // middle line, the odd pixel below
constexpr int kSquarePictureFill = 86;           // the 0.86 rim of a square picture
inline int SquarePictureSide(int element)        // (Height(element) * 100 + 43) / 86
```

What `Height` gives:

| Element (px) | 16 | 20 | 25 | 31 | 40 | 41 | 52 | 70 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Glyph height (px) | 13 | 16 | 20 | 25 | 32 | 33 | 42 | 56 |

The drawn glyph fills its box: `tools/controller_glyphs.py` draws the Xbox A, B, X and
Y with ink from row 2 to row 97 of a 100-pixel box (96%), LB and RT edge to edge. So the
box `Fit` gives is the glyph's visible size, within two pixels in a hundred.

### How a glyph is drawn to that size

`KmrpGlyphFitK1(picture, element, maxWidth, rect, out)` (exported by
`kmrp-controller.dll`, `K1XboxControls.cpp`) finds the picture's glyph, sizes it with
`Fit`, and draws it at exactly that box as a `kmzg...` texture with no rim
(`K1BadgeTexture`). KMRP's own option pages reach the same function through
`GetProcAddress` (`K1OptionsPad.h`, `Api::fitGlyph`), so the two modules cannot drift
apart. `KmrpGlyphFitK1` is `KmrpGlyphFitShareK1` with `kTenths`; the dialogue A calls
`KmrpGlyphFitShareK1` with `kDialogueTenths` (inside `kmrp-controller.dll`, not
exported).

`ShowK1BadgeOverlay` (the badge on every game button with a caption) sizes through
`KmrpGlyphSize::Fit` too, and `K1BackedWidthNeeded` reserves room with the same call.

## 2. Where it applies

Paths are under `src/controller-native/`. The W numbers are the audit's.

| Audit | Where | What | Element |
| --- | --- | --- | --- |
| W1 to W3, W8 | `K1XboxControls.cpp` `ShowK1BadgeOverlay` | every caption badge on a game button | the button's whole rectangle (until 2026-12-09 its fill area, and one caption line when the caption wrapped); on the middle of the caption's letters, the whole block's |
| W4 | same, through `ShowK1BackedBadge` | Level Up, Auto Level Up | the button's own height (one line when its caption wrapped, until 2026-12-09) |
| W9 | `K1ControllerLayout.cpp` `updateConfirmBadges` (`fitA`) | confirmation boxes' A | the button |
| W10 | same, `updateDialogBadges` | dialogue reply A | **the reply's last line**, placed after its last letter; **100%** of it, the one exception |
| W11 | same, `updateSummaryBadge` | Journal pop-up A | OK |
| W12 | same, `layoutTable` (`fitPicture`) | remapping table pictures | the row |
| W14 | same, `layoutRemap` (`fitPicture`) | remapping footer, listen prompt, unsaved box | the button |
| W15, W16 | `K1OptionsPad.h` `Update` | Text and HUD pages: Save, Default, Close, tabs | the button's whole rectangle (until 2026-12-09 its fill area) |
| W17 | `K1NativeJoystick.cpp` Pazaak side deck | LT and RT beside the title | the title's line |
| W24 | `K1XboxHud.cpp` `CombatMessage` | "(B) to disengage" | one line, square picture (`SquarePictureSide`) |
| W25 | `K1XboxHud.cpp` `PauseNotice` | pause notice LB | one line, square picture |

## 3. Measured in the game

| Where | Size | Element | Share | How |
| --- | --- | --- | --- | --- |
| Dialogue reply A, 3440x1440, Russian | 20 px | letters 25 px tall | 0.80 of the letters | rows of green and yellow pixels in a frame grab |
| Dialogue reply A, 800x600 window, one, two and three lines | 11 px each time | after the last line | same on every reply | a test conversation (`kmrtml.dlg`, below) |
| The same on the modules before issue 131 | 15 px | reaching 3 px below the letters | | the same frame, old modules |
| Dialogue reply A at 100%, 3440x1440, test conversation | 28 px (22 px at 80%) | a line of about 28 px | 1.27 times the 80% A; centre 1260.5, letters' ink centre 1262 in both | green rows including the soft rim, the same method for both frames |
| Dialogue reply A at 100%, 800x600 window, two-line reply | 14 px (11 px at 80%) | after the last line | centre 540.5, the 80% A's 540 | the same |
| XP pop-up's A beside OK, 3440x1440 | about 32.5 px | OK's frame 43 px outside to outside | 0.76 of the drawn frame | 8x zoom of the frame grab; the frame is drawn about a pixel outside the button's rectangle |
| HUD Size page's Y and B, 1920x1080 window | 38 px (28 px from the fill area) | frame 50 px | 0.76 (0.56) of the drawn frame | the glyph's coloured pixels, rim included, against the frame's blue rows (scratch `glyphmeasure.py`), 2026-12-09 |
| Graphics Options footer's Y and B, 1920x1080 window | 48 px (39 px) | frame 63 px | 0.76 (0.62) | the same |
| HUD Size page's Y and B, 3440x1440 | 51 px (41 px) | frame 66 px | 0.77 (0.62) | the same |
| Graphics Options footer's Y and B, 3440x1440 | 63 px (54 px) | frame 84 px | 0.75 (0.64) | the same |
| Options list's A (Graphics row), 3440x1440 | 84 px of green, the dark rim outside it (74 px) | frame about 120 px | 0.70 (0.62) of the green alone | the green pixels only |

The last five rows (2026-12-09) compare the glyph sized from the button's whole rectangle
with the same glyph sized from the fill area, in brackets. Every share is against
the drawn frame, which stands a pixel or two outside the button's rectangle, so 0.75 to 0.77
of the frame is about 0.80 of the rectangle: going from each fill-area size back through
0.80, the HUD Size page's buttons are about 48 px at 1920x1080 and 64 px at 3440x1440. The
Mac measured the HUD Size page at 1512x982 with the same change (handoff item 186): 26 px
from the fill, 36 px from the rectangle, on 45 px buttons. 1512x982 is not a mode this
Windows test PC's display offers, so KMRP falls back to the desktop's size there; 1920x1080
is the nearest, and its buttons are the Mac's scaled by the screens' heights (45 to 50, 26
to 28).

Frames were grabbed with ffmpeg `ddagrab`. The A/B sheets the maintainer chose from are
kept outside the repository (`build/issue131-ab/`, ignored).

## 4. Rejected, and why

Two choices were built both ways behind a temporary switch (`KMRP_GLYPH_TRIAL`, removed
after the choice) and shown to the maintainer in the game on 2026-12-08:

- **The HUD cues at 80%** (the LT and RT tab arrows, the Abilities swap cue, the R3 party
  cue, the PC HUD's combat cues). It made the arrows about a fifth smaller and the swap
  cue's X 31 px against 40 px. The maintainer kept the cues as they were: "For the tab
  arrows and swap queue, like the hot queues, I want as they are now, and for the rest we
  do the 80% rule."
- **A wrapped caption by the whole button** instead of one line. No button caption
  wrapped anywhere tried (3440x1440 and 800x600, English and Russian), so the two looked
  the same. One line was kept, which is the rule as asked: a glyph is as big as one line
  of its text. **Reversed on 2026-12-09** by the maintainer's rule above: every button's
  glyph is 80% of the whole button, on the middle of its caption's letters. Conversation
  replies keep one line.
- **Shrinking a glyph that has too little room in its button** (the behaviour until
  2026-12-09). It broke the 80% rule on the game's small buttons; the glyph now moves
  outward instead (section 1).

## 5. What is deliberately not changed

| Audit | What | Why |
| --- | --- | --- |
| W18 to W22 | the cues bound to HUD parts: R3 party cue, swap cue (1.2 x its file size), LT and RT (1.15 x the tab), PC HUD combat Y and B | the maintainer's choice above |
| W23 | the Xbox HUD queue Y | a HUD cue, same choice |
| W13 | the Controller Layout diagram rows | already 0.92 x 0.86 = 0.79 of a line, within one percent; each row reads its spacing back from its own label, so resizing it would drift a little on every frame |
| W26 | the swoop race A | drawn on a 3D model's texture, not a GUI element |
| B1 to B10 | the build-time and installer textures | the game shows the glyphs drawn at run time; those textures are only the fallback art. `SQUARE_GLYPH_FILL` stays 0.86 for the square pictures, which is why `SquarePictureSide` exists |
| W5 | the fallback when a glyph cannot be drawn | shows the old texture as baked, as before |

## 6. Limits

- A glyph wider than its button (LB on Pazaak's Flip, the Journal's sort) is held to
  the button's width and its height follows (`maxWidth`). Test-BadgeShape counts 432
  such areas of 5886.
- A square picture's glyph (`SquarePictureSide`) is exactly 80% only for a glyph as
  tall as it is wide or taller. A wide one, LB or Start, comes out shorter.
- Measured on 2026-12-09 at 1280x960 in the unchanged Steam game with the controller patch
  alone: every badge on the main menu, Gameplay, Attributes, Skills, Feats, the
  granted-feats box and Add Feat is 80% of its button and within half a pixel of its
  caption letters' middle (the glyph's ink rows against the caption's yellow rows).
- **Untested in play:** a wrapped button caption (none was found), the R3 party cue
  (no save at hand shows it), the Pazaak title glyphs, the pause notice and the combat
  message. These were checked by reading the code and by `Test-BadgeShape.py`.

## 7. The Mac

Until 2026-12-08 the Mac drew no glyph at run time: it showed the textures made at build
time, placed by code that mirrored the old Windows rules (audit, M1 to M9). Since then it
draws them at run time by this header (`kmrp-controller/pictures.cpp`, item 186 of
[`macos-handoff-1.6-to-1.6.1.md`](macos-handoff-1.6-to-1.6.1.md)). The Mac sized the caption
badges and the Text and HUD pages' glyphs from the button's whole rectangle first, after the
maintainer saw them at 80% of the fill there; Windows followed on 2026-12-09 (section 3).

## 8. Verifying by hand

```
python testing/regression/Test-BadgeShape.py            # the rule over every shape row and scale
python testing/regression/Test-BadgeShape.py --broken   # must FAIL: the rule set to 7 tenths
grep -n "kTenths" src/controller-native/K1GlyphSize.h   # 8, and kDialogueTenths 10
grep -n "KmrpGlyphSize::Fit\|KmrpGlyphFitK1" src/controller-native/*.cpp src/controller-native/*.h
```

In the game, a wrapped reply is easiest to get from a test conversation: a `.dlg` with
replies of one, two and three lines in the test game's `Override`, set as one
creature's `Conversation` in a copy of a save (made with PyKotor). In an 800x600
window the two- and three-line replies wrap, and the A after each must be the same
size as after the one-line reply, as tall as one line (14 px there).
