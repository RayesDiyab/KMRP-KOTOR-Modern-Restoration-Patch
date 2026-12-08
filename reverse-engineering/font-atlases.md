# Font Atlas System Reference

> **Documentation standard.** This document follows
> [`docs/documentation-standard.md`](../docs/documentation-standard.md). Read it before editing
> this file, and check the result still meets it — measured claims only, every
> site tabulated, rejected alternatives and corrections kept visible, and
> anything untested labelled as untested.


**Deleted 2026-12-06:** the old HD font's atlases and TXI files (`assets/hd-fonts`), its sources (`assets/fonts`: Old Republic, Arimo, `KOTOR_UI_Open.ttf` and the FontForge files) and the tools that made them (`build_font_from_ttf.py`, `build_font_scale_sets.py`, `build_kotor_font.py`, `export_glyph_templates.py`, `build_hd_fonts.py`), with the superseded HD Original tools `build_hd_original_fonts.py` and `build_hd_original_otf.py`. The sections below about them are the record; the files are in git history (`git show 4384efc:<path>`). KMRP has two fonts: the game's own (the Original Font style) and KMRP Original HD ([HD original font](../docs/hd-original-font.md)). Every style's size is still reckoned from the old font's `fontheight` values, now a table (`tools/hd_font_sizes.py`, `kFontSizeReference` in `K1RuntimeAssets.cpp`), and a resolution's set carries only KMRP Original HD's 18 TXI files at its size, which its layouts are measured with.

Covers the HD font work that followed the TXI-metric font-scaling fix in
`font.md`: what the 18 font atlases in `TexturePacks/swpc_tex_gui.erf` are,
how the format actually works (established by measurement, not
documentation — none exists), and which screen each resref renders. Written
so this doesn't need re-discovering next session.

> **How the atlases reach the game now (note of 2026-10-08, read from the
> source).** This document was written while KMRP's installer put the rendered
> atlases and their `.txi` files into `Override`, from `override-common.zip` and
> one `gui-<res>.zip` per resolution, and wrote the stack-count operands into
> `swkotor.exe`. Neither is so any more:
>
> - *No file goes to `Override` since 2026-10-04.* The module of `KMRP.kpatch`
>   carries every size's set in its bank, writes the set for the size the game
>   runs at into a folder of its own and registers that folder with the game's
>   resource manager (`src/controller-native/K1RuntimeAssets.cpp`,
>   [runtime-resolution-preview.md](runtime-resolution-preview.md)). Finding 7
>   below, on a `.txi` beside a packed `.tpc`, is an engine fact and applies to
>   that folder as it did to `Override`.
> - *A size changed in the game swaps the font set.* A texture's TXI is parsed
>   once, so the module reads every font's TXI again after a mode switch
>   (`ReloadFontMetrics` in `K1RuntimeResolution.cpp`, the engine's own load at
>   `0x00422AF0`). Since 2026-12-06 each load is given a fresh metrics object, so a
>   font with no `.txi` at the new size keeps its old metrics instead of freed ones
>   ([crash audit](../docs/crash-audit-2026-12.md), C-07).
> - *The stack-count operands are written in memory*, for the size the game runs
>   at, by the same module (`FieldValue` in `K1RuntimeEngine.cpp`);
>   `StackCountSites` makes them only for the installer's `--apply` output, and
>   the `.ksc` file offsets below are that output's.
>
> The list of what "the patcher carries" under *Decision taken* is the installer
> of that time; today it carries the two `.kpatch` files, and the atlases are
> in the bank inside KMRP's module. That no `.ttf` or `.otf` is among the bank's
> objects was not checked again for this note.

## The 18 font resrefs

All live in `TexturePacks/swpc_tex_gui.erf` (`FONT_RESREFS` in
`tools/build_scaled_fonts.py` is the canonical list). Confirmed exhaustive:
searched every `TXI`-type and `TPC`-type resource across the whole
installation (chitin + all ERFs) for the `numchars` marker that identifies a
font atlas — no others exist anywhere in the game.

| Resref | Stock atlas | Stock glyph height | Notes |
| --- | --- | --- | --- |
| `dialogfont10x10` | 256x256 | 10px | |
| `dialogfont10x10a` | 256x256 | 10px | |
| `dialogfont10x10b` | 256x256 | 16px | |
| `dialogfont12x16` | 256x256 | 12px | |
| `dialogfont16x16` | 256x256 | 16px | **Hardcoded engine default** — see below |
| `dialogfont16x16a` | 256x256 | 10px | |
| `dialogfont16x16b` | 256x256 | 16px | |
| `dialogfont32x32` | 512x512 | 32px | **Not used by the PC game** (searched 2026-10-19, below). Its letters are coloured blue in the atlas itself; every other menu atlas is white |
| `fnt_console` | 128x128 | 16px | Hardcoded string ref (debug console, unconfirmed) |
| `fnt_credits` | 512x512 | 19px | Hardcoded string ref (credits screen, confirmed prior session via `"fnt_credits"` @ 0x0068FB16) |
| `fnt_creditsa` | 256x256 | 14px | |
| `fnt_creditsb` | 512x512 | 19px | |
| `fnt_d10x10b` | 512x512 | 10px | |
| `fnt_d16x16` | 512x512 | 10px | Hardcoded string ref (usage unconfirmed — NOT Latin-shaped when rendered, see below) |
| `fnt_d16x16a` | 256x256 | 14px | |
| `fnt_d16x16b` | 512x512 | 19px | |
| `fnt_dialog16x16` | 256x256 | 14px | Name suggests dialogue family; grouped with `dialogfont16x16` pending confirmation |
| `fnt_galahad14` | 256x256 | 17px | **Not** the dialogue font — see "wrong turns" below. Uses a **packed, non-grid layout** (see Format facts) |

`fnt_galahad14` is legacy Aurora-engine naming; the real "Galahad" typeface is
a calligraphic serif, nothing like what's actually in the atlas. The resref
name is not a reliable guide to a font's role or style.

**`dialogfont32x32` is never named, so never drawn** (searched 2026-10-19, static
only). A font is loaded by name, from a layout file's `FONT` field or a name in the
executable. Searched, each against `dialogfont16x16` as a known positive:

| Where | Naming `dialogfont16x16` | Naming `dialogfont32x32` |
| --- | ---: | ---: |
| `swkotor.exe` (1.03, and the Steam build) | 1 string, at file `0x33E3DC` | 0 |
| `data/gui.bif` (every vanilla layout) | 345 | 0 |
| every other `data/*.bif`, `modules/*`, `rims/*`, `patch.erf`, `dialog.tlk` | 0 | 0 |
| KMRP's layouts, all 134 resolution and common archives (10,956 `.gui`) | 10,164 | 0 |
| the controller module's 17 `.gui` | | 0 |

The executable's only font names are `dialogfont16x16`, `fnt_console`, `fnt_d16x16`
and `fnt_credits`; it holds no `32x32` and no `%dx%d`, so it does not build the name
either. The one hit in the game's files is the atlas itself, in
`TexturePacks/swpc_tex_gui.erf`. So the atlas's own blue colour, which the HD styles'
white letters do not have, shows only if a mod's layout names this font. A run-time
check (the texture loaded after visiting every screen) was not done. Why the atlas
ships is not known.

## Format facts (established by measurement)

1. **The engine renders one texel per pixel.** Glyph width on screen is the
   glyph's texel count (`(lowerright.u - upperleft.u) * texturewidth * 100`);
   glyph height is `fontheight * 100`, independent of the atlas. Confirmed by
   building an atlas 4x larger with the ORIGINAL `texturewidth` still declared:
   text came out badly horizontally stretched (measured ~2.9:1 aspect against
   a true 0.73 aspect — exactly the 4x factor). **A larger atlas therefore
   makes text physically bigger, not sharper** — there is no way to
   supersample. The only way to add sharpness is to render the outlines at
   the exact target size.
2. **`texturewidth * 100` equals the atlas's pixel width in all 18 stock
   fonts — but deliberately scaling it away from that is exactly how text is
   made bigger.** Advance width is `(lowerright.u - upperleft.u) *
   texturewidth * 100`, so multiplying `texturewidth` and `fontheight` by the
   same factor scales the text uniformly. The shipped build does this on every
   font (e.g. a 256px atlas declaring 4.48 at 1.75x) and it renders correctly.
   What actually corrupts text is **coordinates that describe a different
   atlas than the one shipped** — either stock coordinates against an HD atlas
   (see the packaging bug in fact 7) or a vertically mirrored atlas (fact 6).
   Do not "fix" a texturewidth/atlas-size mismatch by forcing them equal; that
   just removes the scaling. KMRP relies on this a second way since 2026-12-06:
   a packed HD atlas (`K1AtlasCompact.h`, until 2026-12-08; since then
   `K1AtlasAtSize.h`, fact 2a) is a smaller square, its spans as
   many times longer as its side is shorter and `texturewidth` as many times
   smaller, so the image shrinks and the products stay. **`texturewidth` scales
   the step between lines too**, not only widths: the text Draw (`0x0045A850`)
   moves down from one line to the next by the line's first character's
   `(upperleft.v - lowerright.v) * texturewidth`, times the string's scale and
   100 (`0x0045AA88` to `0x0045AAA8`), never by the texture's height. So an
   atlas whose height over its width differs from what `texturewidth` assumes
   spaces its lines wrongly: an atlas packed half as wide as tall, with
   `texturewidth` halved to keep the widths, laid the Options screen's
   description lines (`LB_DESC`, fnt_d16x16b) 16 px apart instead of 32 at
   3440x1440 (seen in game, 2026-12-06; the account is in
   `docs/ingame-text-options.md`, "Correction: the Options description's lines
   overlapped"). Keep u and v spans in the
   same proportion to `texturewidth`. The engine reads each coordinate with
   `sscanf("%f")` into a float (`0x00463570`), so a width or step is the
   difference of two floats: written in six decimals, a coordinate is up to half
   a millionth off, a thousandth of a pixel at a 2000-pixel fitted atlas; KMRP
   writes packed corners with nine decimals (twelve since 2026-12-08).
2a. **The line breaker counts whole pixels; Draw does not.** The breaker
   (`0x0045A2F0`) adds each glyph's width as
   `trunc(((u span x texturewidth + spacingR) x scale x 100) + 0.25)`
   (`0x0045A552` to `0x0045A56D`); Draw (`0x0045A850`) moves its pen by the same
   width untruncated (`0x0045AF6F`). An atlas whose widths are fractions of a
   pixel is therefore drawn wider than the breaker measured, and a full line
   runs past its box: 694, 700 and 712 px in a 688 px reply row at 800x600,
   with the whole atlas fitted by 1/6 (KMRP until 2026-12-08). The stock
   atlases and KMRP 1.5's baked sets have whole widths. Since 2026-12-08 KMRP
   makes every cell again at its drawn size on whole pixels
   (`K1AtlasAtSize.h`): widths whole, corners whole texels in a power-of-two
   square, which a float holds exactly, so a letter is also drawn from a whole
   pixel and every letter of a line stands on the same row (a corner a third of
   a texel off put e a pixel below n). Original Font, whose TXI alone was scaled
   until the same day, had fractional widths too (lines cut at 800x600) and is
   made the same way since, its cells grown by area average.

3. **Glyphs are NOT laid out on a uniform grid.** Most fonts use fixed square
   cells, but `fnt_galahad14` packs glyphs proportionally — 154 distinct `u`
   positions across only 8 `v` rows (19px apart, 17px boxes), no fixed column
   pitch at all. This is why an early column-count heuristic produced
   nonsense for it ("17px glyphs in 8px cells"). `tools/build_font_from_ttf.py`
   always packs its own output proportionally (assigns each glyph its actual
   rendered width, no grid assumption), which works for every font
   uniformly and wastes no atlas space.
4. **Vanilla small-caps vs true lowercase.** Measuring ink-height ratio
   (lowercase / uppercase) and descender presence: `dialogfont16x16` (and
   most of the 18) render "the quick brown fox" as pure capitals — genuinely
   small-caps in the shipped art, ratio ~0.75-0.83, zero descender pixels.
   This contradicts the look of actual gameplay dialogue (confirmed true
   lowercase with descenders from a user-supplied vanilla screenshot) — an
   unresolved discrepancy between the atlas art and how the game visually
   reads; not yet explained. Do not use "does this stock atlas have
   lowercase" as a proxy for "is this the dialogue font" — see next section.
5. **Zero *packed* `.gui` files specify an explicit `FONT` field.** Checked all
   84 packed GUI resources' controls recursively — none. Font selection for a
   control lacking `FONT` happens via a hardcoded engine default (confirmed for
   one case, see below). **The `.gui` files this project actually ships are a
   different story**: the high-resolution-menus files (and our Override copies)
   *do* carry `FONT` fields — `inventory.gui` names `dialogfont16x16` on its
   item rows and `fnt_d16x16` on `LB_DESCRIPTION`'s `PROTOITEM`. Treat a
   `FONT` field as a strong hint, **not** proof: live debugging showed the
   inventory description control resolving to `fnt_d16x16b`'s metrics
   (fontheight 0.19 / baseline 0.15) despite the GFF naming `fnt_d16x16`, so
   some substitution happens between the declared name and the loaded resource
   that is still not understood. Confirm with a live read before acting on it.
6. **A decoded TPC's first row is the image's BOTTOM.** `write_tga` reverses
   whatever it is handed (the game's TGA is bottom-up), so **its input must be
   top-down**. PIL images are top-down and work directly; passing
   `bytes(mipmap.data)` from a TPC straight through mirrors the atlas
   vertically and every glyph lookup lands on the wrong row, rendering all
   text as Aurebesh-looking gibberish. `export_fonts` flips TPC rows before
   writing. **Verify orientation by rendering, not by reasoning** — an
   "ink inside the glyph rectangles" heuristic returned 5,592 vs 5,999 for the
   two orientations (7% apart, i.e. noise) and pointed the wrong way. Print
   glyph `'A'` as ASCII art instead; only the correct combination forms a
   legible letter. See "Verifying an atlas" below.
7. **A standalone `.txi` in Override does NOT override a packed `.tpc`.** With
   the artwork still inside the `.tpc`, the engine keeps that file's embedded
   metrics and the loose `.txi` is ignored — text simply never changes size.
   The unmodified `.tga` must ship beside it for the override to win.
   (`build_scaled_fonts.export_fonts` documented the opposite for a long time,
   claiming "confirmed in game"; that claim was false and cost a full build
   cycle where every menu stayed vanilla-sized.)
8. **Glyph padding must survive downscaling.** The HD atlas is rasterised at
   the top of the scale range and filtered *down* at every smaller resolution;
   bilinear sampling reaches past a glyph's own rectangle. At 1px padding it
   pulled in the ascenders of the row below, appearing in game as stray dots
   under the text. `GLYPH_PADDING` is 4.
9. **A slot is a byte of the game's text, in Windows-1252.** The stock atlases
   draw that code page's characters in slots 0x80 to 0x9F (euro sign, curly
   quotes, ellipsis, en and em dash, OE, S and Z with caron, trade mark and the
   rest), not Unicode's C1 control codes. Measured on 2026-10-18 by drawing slots
   0x80 to 0xFF of the stock and the HD `dialogfont16x16` side by side and
   checking the Windows-1252 decode of every slot against the stock art. Slot
   counts differ: `numchars` is 256 in 13 atlases, 255 in four and 127 in
   `fnt_console` (read from the TXIs in `assets/hd-fonts`). Until that day
   `build_font_from_ttf.py` read slot N as `chr(N)`, so every HD atlas held the
   face's missing-glyph box in 0x80 to 0x9F; the defects, the fix and the re-bake
   are in [font-scaling.md](../docs/font-scaling.md#what-each-slot-holds-and-the-2026-10-18-re-bake).

## Which resref renders which screen

**Confirmed via disassembly + GFF dump**, not guessed: `dialog.gui`'s
`LBL_MESSAGE` control (the conversation subtitle bar) has fields
`CONTROLTYPE, ID, Obj_Locked, Obj_Parent, TAG, Obj_ParentID, EXTENT, BORDER,
TEXT` — no `FONT` field. Two code sites (`0x00416099`, `0x004170CE` in
`swkotornopatch.exe`) push the literal string `"dialogfont16x16"`
immediately after a GFF field read whose neighbouring string constants are
`FONT`/`STRREF`/`TEXT` — i.e. this is the engine's fallback font, used
whenever a control's `FONT` field is absent. **`dialogfont16x16` is
confirmed as (at minimum) the dialogue subtitle font.**

**Wrong turns already made, so they aren't repeated:**
- `fnt_galahad14` was initially assumed to be the dialogue font because it
  measured with a subtle true-lowercase signal (+2px descender on 'g') where
  every other font measured zero. Playtest disproved this: reassigning
  `fnt_galahad14` to a different typeface had no visible effect on the
  dialogue subtitle, which still rendered in whatever the OTHER 17 fonts
  were set to. The descender measurement was likely a one-glyph artifact,
  not evidence the font is actually used for body text.
- Assuming `dialogfont16x16` was used ONLY for dialogue was also wrong.
  Reassigning the full `dialogfont*` + `fnt_dialog16x16` family to one
  typeface and everything else to another (`fnt_galahad14`, credits,
  console, `fnt_d16x16` family) still left MANY non-dialogue screens
  (options menu list items, skills list items, inventory item names)
  rendering in the "dialogue" typeface, AND the skill/item description
  panel rendering in the "everything else" typeface — the reverse of what
  was intended. **So `dialogfont16x16` (or a sibling) is also the fallback
  for many generic list/menu labels, not exclusively conversation text** —
  consistent with it being a single engine-wide "no FONT field" default
  rather than a dialogue-specific assignment.

**CONFIRMED, sourced from a working third-party mod** rather than our own
diagnostic (the diagnostic screenshots showed none of our 4 placeholder
typefaces rendering, before it could return a result — superseded by this
better source): Deadly Stream's ["Larger Text Fonts for
KOTOR"](https://deadlystream.com/files/file/1891-larger-text-fonts-for-kotor/)
(by SovietShipGirl/Xela) ships pre-sized replacements for exactly three
resrefs, organised into three named categories per its own README ("Dialogue
is used for dialogue, Menu is used for the menus, and Names are used for
names"):

| Category | Resref(s) | Confirmed role |
| --- | --- | --- |
| Dialogue + Description | `fnt_d16x16b` | Conversation subtitle bar AND item/skill/power description panels — **the one resref that should get a true-lowercase readable typeface.** Verified directly: rendered the mod's own shipped `fnt_d16x16b.tga` (from its "VeryBig" tier) and got clean, correctly-spaced genuine lowercase ("the quick brown fox jumps") — this is a real different typeface in the mod, not small-caps. |
| Menu | `dialogfont16x16`, `dialogfont16x16b` | Main menu, options, skills/powers/feats list items, inventory item names — i.e. most generic UI labels. **Confirmed NOT dialogue-specific**, despite the name — this is what made earlier "assign the whole dialogfont* family to a readable font" attempts fail (menus and inventory came out in the wrong typeface as a direct result). |
| Names | `dialogfont10x10b` | NPC name label shown when targeting/selecting an NPC. |

The mod also ships two resrefs that are **not real base-game resources** —
confirmed absent from the exhaustive whole-installation `numchars` search
above, and absent as hardcoded ASCII strings in the executable:
`savefont16x16b` (paired with a resized `saveload_p.gui`, for the save/load
list specifically) and `pfont16x16b` ("VeryBig" tier only, paired with
`skillinfo_p.gui`). Their own `_p.gui` files carry no explicit `FONT` field
either (checked directly) — so the author almost certainly found ALL of
these mappings empirically (renaming files and testing in-game), the same
way our own diagnostic test was attempting to, just faster. **These two are
speculative extras from that mod, not confirmed necessary for this
project** — not yet replicated here, since `dialogfont16x16b` (Menu) already
covers save/load and skill info adequately without them.

The remaining 14 resrefs are untouched by that mod entirely (no folder
references them), consistent with them being low-visibility (`fnt_console`
debug, `fnt_credits*` credits screen) or genuinely rare in normal play. They
default to the Menu-style authentic typeface.

**Current build** (fully wired into `prepare_universal_resources.py`): all 18
resrefs ship as HD atlases, baked once per resolution scale by
`tools/build_font_scale_sets.py` (into the gitignored `build/fonts`) and shipped
in each resolution's own archive, so every resolution draws one texel per pixel
(issue #16; `docs/font-scaling.md`). The table below is the shared bake in
`assets/hd-fonts`, from `tools/build_font_from_ttf.py`, which now ships only at
15360x8640; the per-resolution sets keep the same two typefaces and the same
Arimo-to-Old-Republic ratio at every scale. *Corrected 2026-09-24:* this
paragraph described the shared bake as what ships everywhere.

| resref | typeface | bake scale |
| --- | --- | --- |
| `fnt_d16x16b` — descriptions + dialogue subtitles | **Arimo Medium** (Apache; Google's metric-compatible Arial substitute) | **2.526316** |
| the other 17 — menus, item names, buttons | **Old Republic** | 3.0 |

*Updated 2026-10-18:* the shared bake is now 6.0 (5.052632 for Arimo), and
`fnt_d16x16` and `fnt_d10x10b` moved to Arimo. Their stock atlas is `fnt_d16x16b`'s
own art (the same 512x512 alpha, read 2026-10-18) under a TXI that describes another
packing; `tools/build_original_fonts.py` repairs that TXI (`repair_grid`, 19 pixel
cells, baseline 15) for the Original Font style, but `build_font_from_ttf.py` read
the texture pack's TXI and baked the two as 10 pixel Old Republic fonts. It now reads
the repaired one (`stock_txi`), and the two are baked as `fnt_d16x16b`'s twins: every
drawn character the same as `fnt_d16x16b`'s, only ten blank slots' widths differ (the
repair's own advances). So: Old Republic for 15 resrefs at 6.0; Arimo Medium for
`fnt_d16x16b`, `fnt_d16x16` and `fnt_d10x10b` at 5.052632.

> ⚠️ **`fnt_d16x16b`'s bake scale is deliberately not 3.0.** Vanilla sizes it
> at 19px against the menu fonts' 16px, so it rendered 19% larger than
> everything around it. `3.0 × 16/19 = 2.526316` cancels that: both bake to
> 48px and render at identical heights at every resolution. **Re-baking it
> with plain `--scale 3.0` silently restores the mismatch.**

Arimo was chosen after testing the vanilla dialogue atlas against Nimbus Sans,
Arial, Montserrat and Chakra Petch — the vanilla face is Helvetica/Arial-like
(genuine lowercase with a real descender, unlike the small-caps menu atlases),
and Arimo ships static weights, so unlike a variable font there is no instance
to pin wrong. `assets/fonts/` also keeps Arimo-SemiBold (one step heavier) and
`KOTOR_UI_Open.ttf` (the licensing fallback).

Both are TrueType, i.e. **vector outlines with no resolution of their own** —
there is nothing to "upscale" and no tracing involved. They were first
rasterised once at the top of the resolution curve and scaled *down* per
resolution, which left only 2160p at the native baked size; since issue #16 they
are rasterised at each resolution's own scale instead. No stock bitmap
artwork ships any more.

`assets/fonts/KOTOR_UI_Open.ttf` — our own trace of the game's 32px master — is
**kept in the repo but no longer shipped**. It reproduces the vanilla
letterforms exactly, so it remains the fallback if Old Republic ever has to be
dropped for licensing (see below), and the section on building it stays below
for that reason.

## SOLVED — Inventory crash: engine word-wrap has no forward-progress guarantee

Enlarging any font that a **narrow, space-less** label uses crashed Inventory.
Earlier hypotheses in this file blamed listbox `PROTOITEM` row heights and were
**wrong**; so were "atlas size" and "size increase independent of packing",
each tested and disproven. The real cause was found by attaching to a running
game with a *conditional* breakpoint that fires only once the state is already
corrupt (`0x0045A69E`, condition `[esi+2C]>3E8` — the line array far past any
legitimate count), which freezes the bug mid-act instead of letting it die.

**The defect** is at `0x0045A5E0`, inside the line-breaker `0x0045A2F0`. When a
line overflows and contains no space to break on, it backs the cursor up one
character and restarts the line there, guarded only against the start of the
whole *string*:

```
0045A5E0  mov eax,[esi+14]   ; start of the STRING
0045A5E3  dec ebx
0045A5E4  cmp ebx,eax
0045A5EA  je  0045A834       ; bails only at the string start
```

Wrong reference point. The failure is an **oscillation**: a line starts at P,
accumulation advances to P+1, `w(P)+w(P+1) >= maxWidth` ends the line, no space
was seen, so the hard-break path subtracts the last character and `dec ebx`
lands back exactly on P — restart at P, forever, appending an entry each pass.
It terminates only if P is the string's first byte. Each append grows two
arrays by doubling until the allocator fails; the grow helper at `0x005E03C0`
never checks its result, so the game dies writing through NULL. Observed live:
33.5 million entries, a 268MB request, then the crash.

**Why any enlargement triggers it — vanilla's margin is ONE pixel.** The
crashing control was not the description box (718x250) but the item
**stack-count label**, measured live at **21px wide**, whose text is a bare
number and so never contains a space:

| | stock | 1.25x |
| --- | --- | --- |
| widest digit | 10px | 11px |
| **widest two-digit pair** | **20px** | **22px** |
| control width | 21px | 21px |
| digit pairs overflowing | **0/100** | **55/100** |

`"159"`: stock `5+9 = 19` fits; enlarged `5+9 = 22` does not. **This is not
fixable from the font side** — do not chase it in the generator again.

**The fix**: `tools/build_wrap_progress_fix.py`, an in-place, exactly-16-byte
replacement — no new PE section, no trampoline. It compares against the current
*line's* start (`[esp+18]`) instead of the string's, and snaps the cursor to
`lineStart+1` when a line would make no progress, so the line start rises
monotonically and the loop always terminates:

```
4B            dec ebx
3B 5C 24 18   cmp ebx,[esp+18]    ; the current LINE's start
89 4C 24 10   mov [esp+10],ecx    ; original side effect, preserved
77 05         ja  +5
8B 5C 24 18   mov ebx,[esp+18]
43            inc ebx             ; -> lineStart + 1
```

Deliberately *not* the engine's own bail at `0x0045A834`, which zeroes both
entry counts and makes `Draw` render nothing. `eax` (loaded by the original,
unused here) is dead — `0x0045A5F0` immediately overwrites it. Playtest
confirmed: Inventory opens, descriptions render enlarged.

**A cautionary note on the first attempt.** An earlier patch tried to clamp the
*requested* capacity in the grow helper to 4096. That was actively dangerous:
the copy loop's bound is the *old* count (~33M), which the clamp did not touch,
turning a clean NULL dereference into a 33-million-element write into a
4096-element buffer. The game then crashed at the loading screen. **When
patching a grow/copy helper, clamp the copy bound and the capacity together or
not at all.**

**Fixed — the stack-count label is built in the inventory row's `SetRect`.**
It appears in no `.gui` file because it is constructed at `0x006B5270`, right
after the icon, and is geometrically locked to it:

```
006B531F  call 0x5E5790          ; strlen of the count text
006B5326  cmp eax, 2             ; one or two digits?
006B532E  mov [esp+2C], 0x13     ; height = 19
006B5337  and ecx, 0x15          ; width = 21   (<= 2 digits)
006B533A  add ecx, 0x15          ;      or 42   (3+ digits)
006B5343  sub edx, eax           ; left += iconSize - width   (right-aligned)
006B534F  add eax, 0x25          ; top  += 37                 (bottom-aligned)
```

`37 + 19 = 56`, the vanilla icon size — the label sits in the bottom-right
corner of the icon box. Scaling the icon to 112 without scaling this left a
21x19 label in the corner of a box twice the size, and with an enlarged font
(the widest two-digit pair needs 22px in a 21px box) the digits had nowhere to
go. That is the whole bug; it was never a font-generator problem.

| what | file offset | operand | vanilla |
| --- | --- | --- | --- |
| label height | `0x002B5332` | imm32 | 19 |
| width, 1-2 digits | `0x002B5339` | **imm8** | 21 |
| width, 3+ digits | `0x002B533C` | **imm8** | 21 |
| top offset | `0x002B5351` | **imm8** | 37 |

### Why it needed a trampoline

Three of the four operands were **imm8** (`83 /r ib`), sign-extended, so nothing
above 127 could be encoded. Clamping kept them legal but broke the geometry at
the top end: at 7680x4320 the icon is 336px while the top offset would stop at
127, floating the label partway up the icon instead of sitting in its corner.
The imm32 forms (`81 /r id`, `05 id`) are three bytes longer each and there is
no slack to grow into.

`tools/build_stack_count_fix.py` therefore relocates the whole 32-byte run at
`0x006B5336`-`0x006B5355` into a `.ksc` stub, instruction-for-instruction, with
imm32 operands:

```
006B5336  jmp 0x00871000          ; + 27 nops
...
00871000  dec ecx
00871001  and ecx, imm32          ; width, 1-2 digits
00871007  add ecx, imm32          ; width, 3+ digits
0087100D  mov eax, ecx
0087100F  mov ecx, [esp+20]
00871013  sub edx, eax
00871015  mov [esp+28], eax
00871019  mov eax, [esp+24]
0087101D  add ecx, edx
0087101F  add eax, imm32          ; top offset
00871024  mov [esp+20], ecx
00871028  jmp 0x006B5356
```

`jmp` preserves `esp`, so the stub's `[esp+NN]` references remain valid. Gold
v10 adds the `.ksc` section.

| what | file offset | operand | vanilla |
| --- | --- | --- | --- |
| label height | `0x002B5332` | imm32, in place | 19 |
| width, 1-2 digits | `0x003DF003` | imm32, `.ksc` | 21 |
| width, 3+ digits | `0x003DF009` | imm32, `.ksc` | 21 |
| top offset | `0x003DF020` | imm32, `.ksc` | 37 |

`StackCountSites` in `KmrpPatcher.cs` scales all four with no clamp:
114/126/222 at 7680x4320, and it still decodes correctly at 15360x8640
(228/252/444).

## Verifying an atlas

Never trust reasoning about orientation or coordinates — render a glyph and
look at it. Read the `.tga`, remember the file is bottom-up so
`rows = [...][::-1]` gives `rows[0]` = top, then for character `c`:

```
x0,x1 = UL[c].u * W,        LR[c].u * W
y0,y1 = (1 - UL[c].v) * H,  (1 - LR[c].v) * H
```

and print `'#'` where alpha > 110. If it does not look like the letter, the
atlas or the coordinates are wrong. This single check would have caught both
the mirrored-atlas bug and the clobbered-metrics bug immediately.

## Tooling

- `tools/build_scaled_fonts.py` — exports stock atlases (optionally
  unmodified art, metrics-only) with the five TXI metric fields multiplied
  by a scale factor. `raw_txi()` recovers the TXI as the trailing
  printable-ASCII block of the TPC resource, since pykotor's own TXI parser
  silently drops fields it doesn't model (e.g. `compresstexture`) and
  reorders others — diffing against pykotor's own re-parse of the original
  hid this for a long time; always diff against the raw bytes.
- `tools/build_font_from_ttf.py` — renders a genuinely new atlas from a
  TrueType font at a given render scale. An open reimplementation of the old
  closed "KOTOR Font Tool (NWN Font Maker)" written against the measured
  format above, not against that tool. Two rules it enforces, both learned the
  hard way: every one of the 256 slots gets a **non-zero** advance (falling
  back to the stock atlas's own width for characters the TrueType face has no
  advance for — stock fonts have no zero-width slot anywhere, narrowest 4px);
  glyphs are padded by 4px so downscale filtering cannot pull in the row below;
  and **the cell is widened to contain ink that escapes on either side**. In
  this format a glyph's cell width *is* its advance — there is no side bearing
  to overhang into — so anything outside is sliced off. Typefaces spill both
  ways: `f w y V` overhang right, and `j w ( Y` start **left of the pen
  origin**. Both are handled, the left case by nudging the glyph right as well
  as widening. Verified 0/94 clipped for both shipped fonts.
  Since 2026-10-18 it also: decodes each slot as Windows-1252
  (`SLOT_ENCODING`, `slot_character()`, Format fact 9); leaves control codes
  (0x00 to 0x1F, 0x7F) and the five bytes Windows-1252 leaves undefined (0x81,
  0x8D, 0x8F, 0x90, 0x9D) as blank cells at the stock width; draws the soft
  hyphen (0xAD), which the stock atlases draw as a hyphen; gives 0xA0 its space's
  width when the face has no no-break space of its own; draws each glyph into an
  image the size of its own cell and pastes it, so no ink reaches another cell;
  and stops with an error listing every slot whose character the face lacks.
  Before that, control codes were drawn as the face's missing-glyph box, which
  spilled into neighbouring cells (136 px of box ink in `fnt_console`'s space
  cell, 118 px in `dialogfont32x32`'s, counted in the live atlases from the
  game's cache). Details in
  [font-scaling.md](../docs/font-scaling.md#what-each-slot-holds-and-the-2026-10-18-re-bake).
- **Bake high, scale down.** `assets/hd-fonts` is rendered at `--scale 2.75`,
  the top of the resolution curve (52px glyphs in 1024x1024, 4MB), and
  `prepare_universal_resources.py` divides by `HD_FONT_BAKE_SCALE` so every
  resolution scales it *down*. The engine draws one texel per pixel, so an
  atlas stretched past the size it was rasterised at is simply blurry — this
  keeps 2160p pixel-exact and everything below crisp. It also replaced a
  2048x2048/16MB atlas that held 19px glyphs. **If the bake scale changes,
  `HD_FONT_BAKE_SCALE` must change with it** or the enlargement is applied
  twice.
  *Corrected 2026-10-18:* the bake scale is 3.0, not 2.75: `HD_FONT_BAKE_SCALE
  = 3.0` in `tools/prepare_universal_resources.py` and the commands in
  `docs/font-scaling.md`. `dialogfont16x16` is 48 px glyphs in 1024x1024 (its
  TXI: `fontheight 0.48`, `texturewidth 10.24`). Since 2026-10-17 the native
  runtime draws this one bake at every screen size and scales only its metrics,
  so below 2160p at the default size it is minified again; see "The shared
  atlas is minified again" in `docs/font-scaling.md`.
- `tools/build_wrap_progress_fix.py` — the 16-byte in-place engine fix for the
  word-wrap crash described above.
- `tools/build_hd_fonts.py` — superseded. AI-upscales the stock bitmaps
  (Lanczos + smoothstep edge correction); rejected by the user as visibly
  soft/blobby compared to true vector rendering. Kept for reference only.

## Recreating the KOTOR UI typeface (`tools/build_kotor_font.py`)

Shipping vanilla artwork keeps the authentic letterforms but leaves menus
visibly blocky: `dialogfont16x16` rasterises at **16px** and gets stretched to
20px at 1080p, 28px at 1440p, 44px at 2160p. Bitmaps cannot be sharpened after
the fact, so the letterforms had to become outlines.

**The master is `dialogfont32x32`** — the same typeface at **32px** (512 atlas,
255 chars), double the resolution of the atlas the menus actually use. Check
every resref's `fontheight` before assuming the size in front of you is the
best the game ships; this one is easy to miss.

The trace exploits the design being geometric. Each glyph's filled pixels are
converted to their exact boundary polygon — every pixel contributes the edges
facing an empty neighbour, chained into closed loops — then collinear points
are dropped and Douglas-Peucker at **0.34px** removes the staircase along
diagonals and curves while leaving straight runs exactly where they were.
Edges are emitted counter-clockwise around each filled pixel in font
coordinates, so outer contours come out CCW and enclosed counters CW: already
TrueType's non-zero winding, with no orientation fixing afterwards.
`unitsPerEm` is 1024 with ascent + descent equal to exactly one em (split taken
from the master's own `baselineheight`), so rendering at N pixels yields an N
pixel glyph box — what `build_font_from_ttf.py` assumes when picking a point
size.

**Verified pixel-identical to the vanilla master**: rendering the TTF at 32pt
and diffing against the 32px atlas row by row reproduces C, S and A exactly.
95 printable-ASCII glyphs, 131 contours. Output:
`assets/fonts/KOTOR_UI_Open.ttf`.

Requires `fonttools`, `numpy` and Pillow. Like `build_font_from_ttf.py` this is
a **manual asset step whose output is committed** — do not add it to the build
pipeline, which must stay pure-stdlib (see the PIL/PowerShell gotcha in
`docs/font-scaling.md`).

## Labels authored in `dialogfont10x10` render as `dialogfont16x16`

**Measured in game, 2026-09-24, 3440x1440, not yet explained.** The Controller
Layout screen's captions were authored with `FONT = dialogfont10x10`. In a
screenshot they measured 1.38-1.41x the width `measure_label()` gives for that
font, and 0.88x the width it gives for `dialogfont16x16` -- the same 0.88 that
vanilla `dialogfont16x16` button text on the Gameplay screen measured. Title,
heading and captions all rendered at one size. The installed
`dialogfont10x10.txi` is the one KMRP ships (`fontheight 0.2`, `texturewidth
5.12`, atlas cells 20px), so this is not a packaging mismatch.

**A second label, the same way (2026-09-25).** The HUD's combat-mode message
is authored in `dialogfont10x10` too. With the 1.40 width factor that
calibration gives, its visible line should be 480 px, and the screenshot
showed 478. It also draws in 32 px lines, `dialogfont16x16`'s `fontheight
0.32`: two lines did not fit its 50 px box.

Consequences until the mechanism is found: size any KMRP-authored text as
`dialogfont16x16`, and treat `measure_label()` as reading 16x16 about 12% wide.
The 1.406 ratio is also 1440/1024, a coincidence not yet ruled out; only one
resolution was measured.

## `spacingR` is drawn, and a whole-pixel set must not carry it

**Corrected 2026-10-05.** This section said that `spacingR` was a wrap margin
the renderer never read. It is read by both passes, and on KMRP's own font sets
only the renderer's use of it has any effect.

| site | what it does with `spacingR` |
|---|---|
| line breaker `0x0045A2F0`, the sum at `0x0045A552` to `0x0045A56D` | trunc((u width x `texturewidth` + `spacingR`) x scale x 100 + 0.25) a glyph |
| `Draw` `0x0045A850`, the pen at `0x0045AF6F` to `0x0045AFBC` | the glyph's width plus `spacingR`, not truncated |

`0x0045A806`, which this section called "`Draw`, advancing the pen", is the
breaker seeding a new line with its first glyph. It is not in `Draw`.

Every set under `build/fonts` is baked at its own scale and its glyphs are whole
pixels wide (all 720 atlases, the largest distance from a whole number 0.004).
With a width n and half a pixel of `spacingR` the breaker counts trunc(n + 0.75),
which is n: nothing. `Draw` adds it to every glyph. So the margin widened every
drawn line and no measured one, and a line fitted to its box ran over the box's
right edge by about 3%.

Measured at 1920x1080 in the speech box (`fnt_d16x16b`, the scratch copy,
2026-10-05), the same line in the same run, `spacingR` changed in the game's
memory:

| `spacingR` | width the breaker stored | width drawn |
|---|---|---|
| 0.005 | 763 | 786 |
| 0 | 763 | 762 |

The stored width is exactly the sum of the atlas's advances (764 with the
leading glyph's rounding). The game's own fonts have `spacingR 0`.

So `prepare_universal_resources.py` writes `spacingR 0` for a set baked at its
own scale (`LETTER_SPACING_PX`), which is every set a release ships.

### Where the half pixel came from

From the atlases scaled down from one 3.0 bake. Their glyph widths were
fractions, the breaker truncated each one, and its lines came out short of the
drawn ones: 203 against 208, 106 against 109, 1202 against 1238, read out of the
description listbox at 3440x1440. Half a pixel of `spacingR` raised the measure
there and long descriptions stopped being clipped ("fixed and width is
unchanged", from play). That path remains in the build for a resolution without
a set of its own and keeps the half pixel (`SCALED_SET_LETTER_SPACING_PX`); no
shipped resolution takes it.

Rendered letter spacing otherwise comes from the glyph cell widths in the atlas
UV rects, fixed at bake time by `build_font_from_ttf.py`.

> **Superseded earlier:** `tools/measure_letter_spacing.py` and
> `assets/letter-spacing.json` tuned `spacingR` per font and scale to correct a
> gap/ink ratio. Both files are deleted. The cramped-text complaint that
> motivated them was fixed by the atlas rebuild: correct left-side bearings,
> `GLYPH_PADDING = 4`, and the guaranteed non-zero advance.

### Hand-refining the font (the intended finishing step)

Automated tracing rounds the steps convincingly but cannot invent the curve the
original designer would have drawn — it only approximates what the pixels
imply. `assets/fonts/KOTOR_UI_Open.ttf` is therefore a **starting point meant to
be hand-refined and committed in that refined state**.

> **Re-running `build_kotor_font.py` overwrites that file and destroys any hand
> editing.** To regenerate only the automated base, write it somewhere else:
> `python tools/build_kotor_font.py ERF /tmp/base.ttf`.

Nothing downstream re-derives the font — `build_font_from_ttf.py` reads whatever
TTF it is pointed at — so a hand-edited file flows into the atlases with no code
changes. Workflow:

1. Open `assets/fonts/KOTOR_UI_Open.ttf` in FontForge (free; Glyphr Studio is a
   browser-based alternative).
2. `tools/export_glyph_templates.py` writes one PNG per glyph to
   `assets/fonts/glyph-templates/`, each exactly one em tall with the glyph
   already positioned on its baseline and advance, plus a contact sheet. In
   FontForge: open a glyph, `File > Import`, select the PNG, choose **as
   background**, then draw over it and remove the background when finished.
   Because the template is pre-positioned, a drawing traced over it lands on the
   correct baseline and advance with no further nudging.
3. Export the TTF back over `assets/fonts/KOTOR_UI_Open.ttf`.
4. Rebuild — `build_font_from_ttf.py` bakes the atlases from it automatically.

Drawing the letterforms rather than tracing them also produces original artwork,
which materially weakens the provenance concern discussed under Licensing.

## Licensing note

The shipped build embeds two typefaces: **Arimo Medium** (Apache 2.0) for
`fnt_d16x16b`, and **Old Republic** for the other 17 resrefs. Full attribution
in `THIRD_PARTY_NOTICES.md`.

**Old Republic is marked "free for personal use only"** (dafont, by Trollax
Kinora), and its author notes it is "a reproduction of the font from the Lucas
Arts game, Knights of the Old Republic II ... made ... from screens of the
game", adding that because it is "designed after the intellectual property of
someone else it will never be released as anything other than for personal
use." A permission request was sent and is not expected to be answered — the
rights in question are not the author's to grant.

**Decision taken: ship it in the patcher, and remove it if Lucasfilm objects.**
The reasoning, recorded so it is not re-argued:

- **No font file is distributed.** Verified across every embedded archive: the
  patcher carries the gold delta, `override-common.zip`, 49 `gui-*.zip`,
  `resolutions.tsv` and a license text — zero `.ttf`/`.otf`. The TTFs under
  `assets/fonts/` are build-time inputs only; users receive **rendered TGA
  atlases**. Bundling is therefore not redistribution of font software.
- The residual question is the LucasArts IP, which the atlases inherit
  regardless of which typeface rendered them — **`KOTOR_UI_Open.ttf` is not a
  cleaner alternative**, being traced from KOTOR 1's own atlas. It is a
  *typographic* fallback, not a licensing one.
- The patcher already requires owning the game, and ships modified game assets
  throughout, as KOTOR mods generally do.

If it ever has to go, swapping the 17 menu resrefs to `KOTOR_UI_Open.ttf` is a
one-line change to the `--fonts` invocation. For a genuinely clean public
release the route is generating the atlases from the user's own installed game
files at patch time, so nothing derived is redistributed — not designed or
costed.

**Provenance, and the decision taken.** KOTOR UI Open's outlines are traced
from BioWare's shipped bitmaps. Typeface *designs* are generally not
copyrightable in the US (font *software* is, and design rights do exist in some
other jurisdictions), but a trace is still derived from their artwork.

**Decided: the TTF ships only inside the patcher and will not be released
standalone.** That keeps it in the same position as the `assets/override-*`
artwork this project already redistributes — it only reaches people who already
own the game. `assets/fonts/KOTOR_UI_Open.ttf` is a build input, not a
deliverable. If that ever changes, the standalone question reopens and the
honest answer is that the outlines would need redrawing rather than tracing.

**Correction, 2026-09-20: it IS used by the shipped build.** The paragraph below
said the opposite and was wrong. Re-run of this document's own reusable check —
rasterise the candidate at the atlas's glyph height and diff every texel —
against `assets/hd-fonts/dialogfont16x16.tga`:

| Candidate rendered at 48px into 1024x1024 | Texels differing from the shipped atlas |
| --- | --- |
| `assets/fonts/OldRepublic.ttf` | **0 of 1,048,576** |
| `assets/fonts/KOTOR_UI_Open.ttf` | 83,293 (7.94%), largest delta 255 |

`THIRD_PARTY_NOTICES.md` and `font-scaling.md` were right; this file was stale.
The consequence is not cosmetic: it means the shipped atlases are rendered from
a personal-use-only face, so **the TTF cannot be embedded in the installer** to
generate atlases at patch time, which is otherwise the cheapest fix for the
magnification problem in issue #16. See the options recorded in
[`../docs/font-scaling.md`](../docs/font-scaling.md).

"Old Republic" (dafont, by Trollax Kinora) is **"free for personal use only"**.
The claim that followed here — that it is not used by the shipped build — has
been struck as wrong. It renders the 17 menu resrefs today, and that is what
blocks public distribution of the font itself without the author's permission.
Other SIL-OFL
candidates fetched and rendered for comparison: Rajdhani, Exo 2. "SF Old
Republic" (1001 Free Fonts) was suggested as a possible closer match but was
never fetched or verified.

Redistributing the extracted vanilla atlases is the same class of act as the
existing `assets/override-*` art this project already ships; it is noted here
only so the decision is explicit rather than accidental.

## Inventory item rows are engine-built, not PROTOITEM clones

The inventory list does not size its rows from the GUI file. Established by
play-test at 3440x1440 -- every one of these left the list at exactly 15 rows in
an 868px box (~57.9px pitch):

| changed | result |
| --- | --- |
| `LB_ITEMS.PROTOITEM.EXTENT.HEIGHT` 100 -> 200 | nothing |
| `LB_ITEMS.PROTOITEM.BORDER.INNEROFFSET` 10 -> 40 | nothing |
| `LB_ITEMS.PROTOITEM.BORDER.DIMENSION` 14 -> 40 | thick frames, row text vanished, **pitch unchanged** |
| `.kfs` row-scale float 2.0 -> 3.0 | **save/load rows grew, inventory untouched** |
| `dialogfont16x16` fontheight x2 (atlas shipped) | nothing, anywhere on screen |

The last two are the informative ones. The `.kfs` hook at `0x00417992` really is
only the *generic* composite row path. And `dialogfont16x16` is what
`inventory.gui` declares as `LB_ITEMS`'s PROTOITEM font, yet changing it does
nothing -- so the engine substitutes its own.

### The row class

Traced statically from the `LB_ITEMS` tag string (`0x00751A14`):

| what | where |
| --- | --- |
| inventory panel binds `LB_ITEMS` | `0x006B36B5`, stored at panel `+0x564` (`LB_DESCRIPTION` -> `+0x844`) |
| panel's row-object array / count / capacity | `+0x1DC0` / `+0x1DC4` / `+0x1DC8` |
| row allocation + construction | `0x006B4502` (`new`) then ctor `0x006B7EE0` |
| row class vtable | `0x007568F8` |
| row layout, vtable `+0xA0` | `0x006B4DB0` |
| row sub-structs | `+0x80` border, `+0xF4` hilight, `+0x16C`, `+0x1DC` icon frame (fill `lbl_hex_3`) |

`0x006B4DB0` receives the protoitem's border/hilight/text sub-objects
(`proto+0x6C`, `+0xE0`, `+0x154`, fetched via the listbox's vtable `+0x58`) and a
computed **width** of `panel[+0x7F8] - 2*panel[+0x824]` -- and **no height**. It
copies those sub-structs and installs `lbl_hex_3` as the icon frame; it contains
no size arithmetic at all. So both the row height and the icon rect are set
somewhere else, most likely when the listbox positions its children.

> **SOLVED** — see `inventory-item-rows.md`. Rows and icons size from three
> hardcoded `56`s at file offsets `0x002B527F`, `0x002B4FA9` and `0x002B55E3`;
> all three are now scaled per resolution by KMRP. The
> breakpoint route (row ctor `0x006B7EE0`, layout `0x006B4DB0`) is what found
> them, and the method is written up there.
