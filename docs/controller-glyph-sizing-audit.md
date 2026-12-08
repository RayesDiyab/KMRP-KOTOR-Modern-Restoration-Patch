# Controller glyph sizing audit (issue 131)

> **Lab record**, 2026-12-08. What the code did before issue 131's single sizing rule,
> read from the sources at commit `36424d9`. The rule itself, once built, is described
> in [`controller-glyph-sizing.md`](controller-glyph-sizing.md). Held to
> [`documentation-standard.md`](documentation-standard.md).

## The rule asked for

The maintainer's rule (issue 131, 2026-12-07, and 2026-12-08):

- A controller glyph is **80% as tall as the element it belongs to**, with **10% clear
  above and 10% below**, centred top to bottom on that element.
- Its width comes from its own proportions and is never stretched apart from its height.
- The element is the one the glyph belongs to, as laid out now: a **button**'s fill
  area, or **one line of text**. For text over several lines, such as a dialogue reply
  that wraps, the glyph is sized from **one line** (the last), not from the whole block.
- Never from the screen resolution, a fixed pixel size or a table per resolution.
- One sizing place in the code, or, where that is not possible, every place using the
  same share.

*Later the same day:* after seeing the dialogue A at 80% in the game, the maintainer made
it 100% of its line, the one exception (the reference, section 1). This record is
otherwise as it was when the audit was done.

## How this was measured

Every site below was found by reading the sources at `36424d9`: the Windows run-time
patch (`src/controller-native`), the build tools (`tools/`), the installers' drawers
(`src/patcher/GuiBlend.cs`, `macos/tools/kmrp-guiblend.c`, `macos/tools/kmrp-guiadapt.c`)
and the Mac run-time patch (`macos/patches`). Two read-only searches covered the files
not read by hand. The key formulas were then checked in the code (the commands are in
the section "Spot checks"). No game was run for this record.

"Share" is the glyph's visible height divided by its element's height.

## Findings in short

1. **No two kinds of glyph share a rule.** There are about 50 sizing sites, using shares
   from 0.56 to 1.075 of their element.
2. **Drawn pictures carry an empty rim.** Every picture made from one glyph (the
   confirmation A, the dialogue A, the remapping pictures, the Controller Layout
   rows, the combat and HUD cues) fills only 0.86 of its square
   (`SQUARE_GLYPH_FILL`, `tools/build_controller_prompt_textures.py:846`, kept at run
   time by `K1ComposeScene`, `K1XboxControls.cpp:1804`). So the label's size is not the
   glyph's size, and every site has compensated with its own factor.
3. **Button badges are nearly right but decided in three steps.** The build places
   the glyph inside its texture (`badge_placement`, 0.58 or 0.80 of the control, or
   the fill area less one pixel). The table `K1ControllerBadgeShapes.inc` records that
   box: 93 of 144 rows are 80% tall with 10% above. At run time `K1UniformBadge` fits
   the texture to the button and raises it to at least three quarters of the fill
   height, then `K1DrawnBadge` sizes the glyph from the box's **width**, so the box
   height is only nominal.
4. **The dialogue A is sized from the wrong line.** It is 1.25 times the
   **shortest reply row** (`K1ControllerLayout.cpp:421`), not the line it stands on,
   and is centred five eighths down the last line. With the 0.86 rim the glyph is about
   1.075 of a row.
5. **Five sites scale with the screen**: the swoop A (`128 x H / 480`), the Pazaak side
   deck's LT and RT (`18 x panel height / 480`), the Xbox HUD's queue cue (`22 x H /
   480`), and the Controller Layout's footer and diagram glyphs (design units times
   `max(1, H / 720)`).
6. **Fixed pixel sizes**: the combat message's B falls back to 22 px.
7. **Several sites use the whole text block**: the options pages centre on the middle
   of all caption lines (`LettersMiddle`), and the combat message centres on its row.
8. **The Mac mirrors the Windows rules** (the three-quarter minimum, the dialogue 1.25
   and five eighths, the confirmation square), but draws nothing at run time: it uses
   the textures made at build time.

## Every site, Windows run time

Paths are under `src/controller-native/`. "Rim 0.86" means the picture is a single
glyph drawn at 0.86 of its label (finding 2).

| # | Where | Serves | Sized from | Formula | Vertical | Share now |
| --- | --- | --- | --- | --- | --- | --- |
| W1 | `K1XboxControls.cpp:2916` `K1UniformBadge` | every caption badge on a button | button fill area and the texture's made size | largest fit both ways; height at least 3/4 of the fill | - | varies |
| W2 | `K1XboxControls.cpp:2964` `ShowK1BadgeOverlay` | every caption badge on a button | W1's label | label from W1, glyph from W3 | button middle, then the caption letters' middle | about 0.80 of the label |
| W3 | `K1XboxControls.cpp:2476` `K1DrawnBadge` | under W2 and W8 | the shape row's box **width** | width = boxWidth x label width; height from the glyph's proportions | box middle | nominal 0.80 to 0.96 |
| W4 | `K1XboxControls.cpp:3470` `ShowK1BackedBadge` | Level Up, Auto Level Up | button height x 28/40 or 28/52 | label = that, at least 8 | button middle | 0.70 and 0.54 of the button |
| W5 | `K1XboxControls.cpp:3630` `SetK1ControllerPromptFill`, fallback | a badge whose label failed | the whole texture stretched over the fill | as baked at build time | as baked | 0.56 to 0.96 |
| W6 | `K1XboxControls.cpp:2532` `KmrpGlyphPictureK1` | a glyph beside a title | the height it is given | height = rect height | rect middle | 1.0 of its rect |
| W7 | `K1XboxControls.cpp:1804` `K1ComposeScene` | every drawn picture | the scene's box | glyph fitted to its box | box middle | 0.86 for single glyphs |
| W8 | `K1XboxControls.cpp:2507` `KmrpBadgeGlyphK1` | KMRP's option pages (Default, Close) | as W3 | as W3 | as W3 | as W3 |
| W9 | `K1ControllerLayout.cpp:208` `updateConfirmBadges` | confirmation boxes' A | button height | square, side = button height | button top | 0.86 |
| W10 | `K1ControllerLayout.cpp:386` `updateDialogBadges` | dialogue reply A | **shortest reply row** | side = row + row/4 | 5/8 down the last line | about 1.075 of a row |
| W11 | `K1ControllerLayout.cpp:527` `updateSummaryBadge` | Journal pop-up A | OK's height | square, side = OK height | OK top | 0.86 |
| W12 | `K1ControllerLayout.cpp:1005` `layoutTable` | remapping table pictures | row height | pic = row x 4/5 | row middle | 0.69 |
| W13 | `K1ControllerLayout.cpp:886` `layoutDrawing` | Controller Layout diagram rows | the layout file's 30 units | not resized | row line | about 0.92 x 0.86 of a line |
| W14 | `K1ControllerLayout.cpp:1123` `layoutRemap` | remapping footer, listen prompt, unsaved box | the file's `GLYPH_BACK` (28 of 40 units) | square from the file | offset 6 of 40 | 0.60 of the button |
| W15 | `K1OptionsPad.h:167` `KmrpOptionsPad::Update` | Text and HUD pages: Save X, tabs | fill area | side = fill x 0.9375 / 0.86, at most button - 2 | caption letters' middle (all lines) | 0.9375 |
| W16 | `K1OptionsPad.h:188` same, badge path | Text and HUD pages: Default Y, Close B | W1's rule, copied | via W8 | letters' middle | as W3 |
| W17 | `K1NativeJoystick.cpp:5926` `SetupTriggerGlyphK1` | Pazaak side deck LT, RT | **panel height / 480** | height = 18 units | strip middle | fixed units |
| W18 | `K1NativeJoystick.cpp:4048` `PlaceCueByReferenceK1` | every bound cue | the layout file's rect x min(sx, sy) | square from the file | centre kept | from the file |
| W19 | `K1NativeJoystick.cpp:4182` `BindOneCueK1`, `LBL_KMRPSWAP` | Abilities sub-tab swap cue | its own rect | x 1.2 | old middle | rim 0.86 |
| W20 | `K1NativeJoystick.cpp:4186` same, `LBL_KMRPR3` | party cue on four screens | the file (W18) | unchanged | portrait middle | 0.9 x 0.86 of the portrait |
| W21 | `K1NativeJoystick.cpp:4244` same, `LBL_KMRPLT`, `RT` | in-game menu tab strip | tab height | side = tab x 1.15 | 43/80 down the tab | arrow art, not one glyph |
| W22 | `K1PcHudLayout.h:182` `CombatCueRect` | PC HUD Y and B | Disengage's height (for Y too) | side = 0.8 x height, at least 8 | own button middle | 0.69 |
| W23 | `K1XboxHud.cpp:1088` `ApplyXbox`, `kQueueCue` | Xbox HUD queue Y | **screen height / 480** | 22 units, then HUD Size | fixed place | rim 0.86 |
| W24 | `K1XboxHud.cpp:490` `CombatMessage` | "COMBAT MODE engaged. (B) to disengage." | one line | side = line x 11/8, else **22 px** | row middle | 1.18 of a line |
| W25 | `K1XboxHud.cpp:1751` `PauseNotice` | pause notice LB | one line | side = line x 11/8 | text centred on the glyph | 1.18 of a line |
| W26 | `K1XboxControls.cpp:2266` `KmrpDrawnPictureK1` | swoop race A | **screen height** | `clamp(128 x H / 480, 128, 1024)` on a 3D model | the model's UVs | - |
| W27 | `K1StatusSummary.cpp:60`, `K1TextLayout.cpp:477`, `K1NativeJoystick.cpp:5177` | room left for a badge | line height or button height | assume a badge as wide as its button is tall | - | depends on W9 to W11 |
| W28 | `K1ControllerPreload.cpp:128` | preloading pictures | the layout files' sizes | warms the sizes the screens will ask for | - | must follow any change |

## Every site, build time and the installers

| # | Where | Serves | Formula | Share |
| --- | --- | --- | --- | --- |
| B1 | `tools/build_controller_prompt_textures.py:675` `BADGE_RADIUS`, `BADGE_RADIUS_SHORT` | every caption badge texture | radius 0.29 x h, or 0.40 x h under 60 px | 0.58 or 0.80 |
| B2 | same, `:737` `badge_placement` | badges inside corner art | radius at most fill/2 - 0.5 | fill less 1 px: 0.90 to 0.964 |
| B3 | same, `:846` `SQUARE_GLYPH_FILL` | every single-glyph picture | 0.86 of the square | 0.86 |
| B4 | `tools/build_controller_layout.py:152`, `:184` | Controller Layout glyphs, `GLYPH_BACK` | 30 units; Back 40 - 12 | 0.92 of a line; 0.60 of Back |
| B5 | `tools/build_controller_assets.py:96` | swoop A tile | 84 x 94 tile, 0.86 inside | - |
| B6 | `tools/build_tab_arrows.py:29` | tab arrows | flat side 0.76, edge 0.03 | - |
| B7 | `tools/prepare_universal_resources.py:549`, `:648`, `:685`, `:753` | R3, tab, swap and combat cues in the layout files | 0.9 of the portrait; the tab's height; the tallest sub-tab; 0.8 of `BTN_CLEARALL` | various |
| B8 | `src/patcher/GuiBlend.cs:1193` `DrawBadge`; `macos/tools/kmrp-guiblend.c:264` `draw_badge` | badge textures for sizes without a ready set | ports of B1 and B2 | as B1, B2 |
| B9 | `src/patcher/ControllerPromptGenerator.cs:49` | horizontal re-centring | radius 0.29 x h only | **already differs from B1** |
| B10 | `macos/tools/kmrp-guiadapt.c:1221`, `:1282`, `:1360` | Live Adaptive Layout's cues | copies of B7 | as B7 |

## Every site, Mac run time

Paths are under `macos/patches/`. The Mac uses the same rules as Windows:

| # | Where | Mirrors |
| --- | --- | --- |
| M1 | `kmrp-controller/overlays.cpp:181` `UniformBadge` | W1, with the 3/4 minimum |
| M2 | `kmrp-controller/overlays.cpp:581` `ShowBacked` | W4 |
| M3 | `kmrp-controller/layout.cpp:383`, `:587` | W9, W11 |
| M4 | `kmrp-controller/layout.cpp:496` | W10 (1.25 of the shortest row, 5/8) |
| M5 | `kmrp-assets/options_pad.h:99` | W15 |
| M6 | `kmrp-controller/cues.cpp:172`, `:194`, `:240` | W18, W19, W21 |
| M7 | `kmrp-controller/layout.cpp:1153`, `:1305` | W12, W14 |
| M8 | `kmrp-controller/xbox_hud.cpp:487`, `:1384` | W24, W25 |
| M9 | `kmrp-controller/pazaak.cpp:1041` | W17 |

## Docs that state the old rules

`docs/controller-prompt-specification.md` (5/8; 0.40 and 0.29),
`reverse-engineering/custom-gui-controls.md` (R3 at 90%; the dialogue A "one text line
high", which the code had already left for 1.25), `docs/windows-changes-from-macos.md`
(the 3/4 minimum; a line and three eighths), `docs/controller-standalone.md` (fit and
inset; cue placement; 1.15 of a tab), `docs/controller-xbox-hud.md` (line + 3/8),
`docs/live-adaptive-layout.md`, `docs/windows-handoff-2026-10-09.md`.

## Spot checks

Each formula quoted in the findings was read again in the code before this record was
written, for example:

```
grep -n "kPcCombatCueScale" src/controller-native/K1PcHudLayout.inc     -> 0.8
grep -n "lineHeight \* 3 / 8" src/controller-native/K1XboxHud.cpp      -> :493, :1757
grep -n "rowH \* 4 / 5" src/controller-native/K1ControllerLayout.cpp    -> :1006
grep -n "18.0f \* u" src/controller-native/K1NativeJoystick.cpp         -> :6127
grep -n "SQUARE_GLYPH_FILL" tools/build_controller_prompt_textures.py   -> 0.86 at :846
```

The share of each `K1ControllerBadgeShapes.inc` row was counted from its `boxHeight`:
93 rows at 0.80, 18 at 0.9375, 13 at 0.90, 13 at 0.94 to 0.96, 3 at 0.909, 2 at 0.917,
and 2 at 0.556 (LB on Pazaak's Flip and the Journal's sort, limited by their width).

## Is one sizing place possible?

On Windows, yes. Every glyph shown in the game on Windows is drawn at run time from
its vector outline (issue 68), so the run-time patch can give every glyph its box from
one function and draw the glyph to exactly that box, with no rim. The build-time
shares then matter only for the fallback art that `--carry-drawn` keeps.

On the Mac, no, not without the Mac drawing glyphs at run time: it shows the textures
made at build time. There the same share has to be written into those textures and
into the Mac's own placing code (a Mac handoff item).

## What was decided (added 2026-12-08)

Built as one rule on Windows. After real A/B screenshots the maintainer kept the HUD cues
(W18 to W23) at their old sizes and put everything else on the rule; W13 already met it
within one percent and W26 is a 3D texture. The result, measured, is
[`controller-glyph-sizing.md`](controller-glyph-sizing.md); the Mac's part is item 186 of
[`macos-handoff-1.6-to-1.6.1.md`](macos-handoff-1.6-to-1.6.1.md).
