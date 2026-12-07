# Font and dialogue-layout scaling

**Deleted 2026-12-06:** the old HD font's atlases and TXI files (`assets/hd-fonts`), its sources (`assets/fonts`: Old Republic, Arimo, `KOTOR_UI_Open.ttf` and the FontForge files) and the tools that made them (`build_font_from_ttf.py`, `build_font_scale_sets.py`, `build_kotor_font.py`, `export_glyph_templates.py`, `build_hd_fonts.py`), with the superseded HD Original tools `build_hd_original_fonts.py` and `build_hd_original_otf.py`. The sections below about them are the record; the files are in git history (`git show 4384efc:<path>`). KMRP has two fonts: the game's own (the Original Font style) and KMRP Original HD ([HD original font](hd-original-font.md)). Every style's size is still reckoned from the old font's `fontheight` values, now a table (`tools/hd_font_sizes.py`, `kFontSizeReference` in `K1RuntimeAssets.cpp`), and a resolution's set carries only KMRP Original HD's 18 TXI files at its size, which its layouts are measured with.

**Current native runtime, 2026-10-17:** the shipped resource bank now stores
one shared atlas set per font style: HD, sharpened original PC, and original PC
artwork at its original dimensions. The engine
scales their metrics; it does not rasterize fonts or load per-resolution atlas
sets. **Updated 2026-10-18:** the sharpened set is replaced by **HD Original**,
the original fonts redrawn ([HD original font](hd-original-font.md)), now the
default; the HD style is now called Old HD. Both HD sets are baked at 6x and fitted
to the drawn size at runtime ([The shared atlas is minified
again](#the-shared-atlas-is-minified-again)). Graphics Options exposes a native Text Size and Font page, with the old
actual size labeled 50%. Four sliders group shared font families, in 1%
increments, with Link Text Sizes on by default. Offline resource archives retain their historical
per-resolution fonts for audit/build comparison. See
[in-game text options](ingame-text-options.md) for runtime ownership, saved
preferences, verification and the untested visual boundary. The historical
atlas-baking sections below describe the previous shipped resource strategy.

**HD atlases re-baked, 2026-10-18 (uncommitted at the time of writing):** the
converter now reads each atlas slot as a Windows-1252 byte, leaves control codes
blank and keeps every glyph inside its own cell. All 18 atlases in
`assets/hd-fonts` were baked again with it. See
[What each slot holds](#what-each-slot-holds-and-the-2026-10-18-re-bake) for the
defects, the measurements and what is still unseen in game, and
[The shared atlas is minified again](#the-shared-atlas-is-minified-again) for why
the HD style can still look uneven at 1080p and 1440p.

> **Documentation standard.** This document follows
> [`docs/documentation-standard.md`](documentation-standard.md). Read it before editing
> this file, and check the result still meets it — measured claims only, every
> site tabulated, rejected alternatives and corrections kept visible, and
> anything untested labelled as untested.


## What this is

KOTOR renders UI and dialogue text at a fixed pixel size regardless of
resolution, so it is unreadably small at 3440x1440 and above. This is a
separate workstream from the map/marker patch (`universal-resolution-math.md`).
It **is** now fully integrated into KMRP — see "Integration
status" below for the gold snapshot and hash constants involved.

Full technical detail (addresses, struct layout, byte sequences):
`reverse-engineering/font.md`. Investigation log:
`reverse-engineering/experiments/005-font-scale-investigation.md`.
Machine-readable patch specs: `reverse-engineering/patch-records/font_patch/*.json`.

## What it does

Four independent executable-side fixes, each its own standalone build script,
chained by running one against the previous script's output. **Note that fix 1
is now inert**: text sizing moved to the font atlases' own TXI metrics, so the
`.kfs` font-metric constant is permanently 1.0 and only its list-row constant
(fix 2) still does anything.

1. **Font scale** (`tools/build_font_scale_wrapper.py --scale N`). Hooks
   `CAurFont::TextOutA` and `CAurGUIStringInternal::Draw` and multiplies the
   five relevant `CAurFontInfo` fields (height, baseline, texture width,
   horizontal/vertical spacing) by `N` the first time each distinct font
   object is drawn, using a 64-slot dedup table to avoid re-scaling an
   already-scaled font on every subsequent frame. Adds a new `.kfs` PE
   section.
2. **List-row height** (bundled into the same `.kfs` section by the same
   script). Fixes a single shared list-row-setup routine
   (`0x00417992`) used by the save/load list, journal quest list, and the
   graphics resolution popup — without it, bigger text overlaps between
   rows. It has its own float, the second of the two at the start of `.kfs`
   (FILE `0x3DD004`), which the patcher writes per resolution as
   `max(1, height / 720)` -- 1.0 at 800x600, 2.0 at 3440x1440, 12.0 at
   15360x8640, read back from the installer's output on 2026-09-24. The first
   float, the font hooks' (FILE `0x3DD000`), is 1.0 in gold and in every output.
   *Reach (checked 2026-12-07):* the routine is `CSWGuiButton::SetStyle`
   (`0x00417970`), which twelve control classes use and `CSWGuiButton::CopyStyle`
   (`0x00418D80`) reaches, so every button styled through it is made taller by
   the float, not only list rows. The Map screen's markers and notes are sized
   again afterwards (`SetExtent` at `0x00694743` and `0x006949A8`). Which other
   classes keep the taller height has not been listed.
   *Corrected 2026-09-24:* this item said the row height used the same constant
   as the font hooks, true only before text sizing moved to the atlases.
3. **Dialogue letterbox** (`tools/build_letterbox_scale_wrapper.py`, no
   scale parameter — this is a resolution-geometry fix, not a text-size
   one). Vanilla sizes the dialogue letterbox bars from screen *width*,
   which produces an undersized bar at ultrawide independent of font size;
   this replaces that at 9 call sites with a height-derived formula. Adds a
   new `.klb` PE section.

4. **Word-wrap forward progress**
   (`tools/build_wrap_progress_fix.py`). The line-breaker restarts an
   unbreakable line at the position it began at, looping forever and
   exhausting memory — any enlarged font hits this via narrow, space-less
   labels. A 16-byte **in-place** replacement at `0x0045A5E0`; adds no PE
   section. Full analysis in `reverse-engineering/font-atlases.md`.

A fifth, separate fix touches a `.gui` **data** file rather than the
executable: `computer.gui`'s terminal-screen controls were shifted left of
the terminal prop's actual on-screen position (unrelated to font size — a
pre-existing gap in the gold GUI correction pass). Fixed by hand in a KOTOR
GUI editor and registered in `GOLD_GEOMETRY_TEMPLATES`
(`tools/prepare_universal_resources.py`) so the same proportional-transfer
mechanism that already carries the gold GUI corrections to all 49
resolutions now also carries this one.

## Building the patcher

Since 2026-10-01 `build_kmrp.ps1` reads no gold snapshot: the engine recipe is
assembled from source by the same emitters the gold builders use
([Windows engine source](windows-engine-source.md)), and since 2026-09-29 the fixes
are applied in memory by KMRP's module rather than written into `swkotor.exe`. The
gold chain below is the historical reference the recipe was measured against, and
what `kmrp-reference.exe --apply` still reproduces. (Until 2026-10-08 this section said the build
script defaults to the current gold, v24.)

```powershell
.\build_kmrp.ps1
```

To add a *new* executable fix now, add its sites and emitter to the source recipe
(`src/engine/windows-sites.json`, `tools/build_windows_engine.py`). Historically it
was rolled into the gold by running its build script against the current gold and
updating both hash constants (see "Integration status"):

```powershell
python tools\build_wrap_progress_fix.py OLD_GOLD.exe NEW_GOLD.exe
```

Gold lineage (most recent last):

| Stage | SHA-256 | What it adds |
| --- | --- | --- |
| Gold (pristine) | `D8F0EEBF470660FFBB0DBE9D6953774B937F73F92260FA2D3427189D8B7F6ADE` | map/marker patch only |
| Candidate 001 | `DEE9CF8F2A7A3837F59D1781E57045AA93CEF6A3258EA9CE9CDE041F410712F1` | + font scale (2.0x) |
| Candidate 002 | `B4C49441FEA3EF7E2239BD4C2B3FD522D8B3C00C8950D200F40527547CA3E1B5` | + list-row height |
| Candidate 003 | `CDE41D99FA2DA70C294893A4FF47EAB9A4EAE848303695C18410B3846401170C` | + dialogue letterbox |
| `swkotor_gold_v5_rows175.exe` | `3BB2F07A336C5A65C71992FCB341C2E7BFA00566EDD45E86C973E676A30222D6` | + resolution-aware list-row curve |
| `swkotor_gold_v6_wrapfix.exe` | `171D084E8F58AB40B778D97A3378B1A54E24F10EA02D2053A6A78B913318A7B8` | + word-wrap forward progress |
| `swkotor_gold_v8_stackcount.exe` | `879DBCBEAAF6ACEB22E7D95BB8D1566DA955D65B2F3AC07F8D3E08D450308AED` | + wrap guard vs LINE start, short-string guards NOPed |
| `swkotor_gold_v9_listbox.exe` | `4BC5AC6826D60A5BC02095F7D35E06D086AF743B05F35D7AA9288FDCB0D32EB7` | + listbox row-growth fix (`build_listbox_growth_fix.py`) |
| `swkotor_gold_v10_stacklabel.exe` | `8F338C0DC903989A50FA644E8EAD1E1D8F7AF395631B1289F7F311CA0AEB8AD2` | + scalable stack-count label arithmetic in `.ksc` |
| `swkotor_gold_v11_listpad.exe` | `485924D364A8A419B61076CAACD2AAC0F0115E8ECD2D27AEA29D0656FA0AAC2D` | + horizontal-only listbox padding |
| `swkotor_gold_v12_gutterside.exe` | `3556664D46BE5203923C7C1CF3752445254CBA61479619A96774DA5019758A0C` | + gutter follows the scrollbar side in both builders |
| `swkotor_gold_v13_leadingnl.exe` | `145F46FE85AF5934D6EE55C3D6BD5E54354762B5AFF3078C3875BC054EDE9C90` | + leading-newline removal when GUI text is assigned |
| `swkotor_gold_v14_minimap.exe` | `1F1684A5DC8BC440B2C8FF0194873315EDD39DE1C1039CB2E73861A4B3732504` | + HUD minimap zoom (`.kmz`) and fog-grid zoom (`.kfg`) |
| `swkotor_gold_v15_popup.exe` | `79356D1A92637C1B5C619B530FDA742A622A330E19AD628DBA19464202425048` | + message-popup caps and icon rect (in-place, adds no section) |
| `swkotor_gold_v18_markers.exe` | `0AA1A76D0A98F84D16CD7F5B9C183501B9CA06E8C92E063223DEC6C46C9E47AE` | + area map marker sizes and centring, all 14 sites (in-place) |
| `swkotor_gold_v19_areafog.exe` | `D4D4B793F333732D31FBD6D1C66778D527CD15D0DE20894DAC25E88132943A1E` | + area map fog grid stepped by the live surface size (in-place) |
| `swkotor_gold_v20_hittest.exe` | `ACD521B80E48B4D5A0CA043187C2D21BA1745E299D7FDD5CBA7514D525A24713` | + area map hit test centred on the overlay, not the canvas (in-place) |
| `swkotor_gold_v21_mapnotes.exe` | `9ACE45023EAB9063803136E6C312E5E87DD85E07E33CCB5525C04DCA38C478DC` | + optional map-note lookup and correction data in `.kmn` |
| **`swkotor_gold_v22_laa.exe`** | `7863BCE3BDDAC279B6A14FEB2412D38572CF94D22D6E0D8EC869D491B7EFCDE8` | + `IMAGE_FILE_LARGE_ADDRESS_AWARE` at PE file offset `0x926` |
| `swkotor_gold_v23_movies.exe` | `29BE3C23F53D53F521D98329F996248864834FB3873819DF63CCF1803C65A7E8` | + both full-screen movie display-mode pairs |
| **`swkotor_gold_v24_movieaspect.exe`** | `9DD81A75F4888FD67242B682BEE0AB4392EA8923CDF4A020CA3EDD2464C05E0A` | + aspect-fit Bink scaling (`.kmv`), replacing width-only scaling |

`Override/computer.gui` on the live install is also already the corrected
version (also copied into `assets/override-3440x1440/computer.gui`).

## Integration status — all shipped (superseded the old "not integrated" warning)

Every executable hook in this document **is** now part of the Universal
Patcher's gold delta. The gold reference continued through the listbox,
stack-label, gutter, and leading-newline investigations:

| snapshot | sections | contains |
| --- | --- | --- |
| `swkotor_gold_final_D8F0EEBF.exe` | `.kui` | map/marker only — **obsolete, do not build against it** |
| `swkotor_gold_v5_rows175.exe` | `.kui .klb .kfs` | + letterbox, font scale, list-row |
| `swkotor_gold_v6_wrapfix.exe` | `.kui .klb .kfs` | + word-wrap fix (in-place, adds no section) |
| `swkotor_gold_v9_listbox.exe` | `.kui .klb .kfs .kwl` | + stack-count guards, + listbox row-growth fix |
| `swkotor_gold_v10_stacklabel.exe` | `.kui .klb .kfs .kwl .ksc` | + unbounded stack-label geometry |
| `swkotor_gold_v11_listpad.exe` | previous + in-place edits | + horizontal-only listbox padding |
| `swkotor_gold_v12_gutterside.exe` | previous + `.kgs` | + scrollbar-side-aware gutter |
| `swkotor_gold_v13_leadingnl.exe` | previous + `.ktn` | + leading-newline removal |
| `swkotor_gold_v14_minimap.exe` | previous + `.kmz` `.kfg` | + minimap content zoom, + fog grid matched to it |
| `swkotor_gold_v15_popup.exe` | previous + in-place edits | + message-popup auto-fit caps and icon rect |
| `swkotor_gold_v18_markers.exe` | previous + in-place edits | + map marker sizes and centring |
| `swkotor_gold_v19_areafog.exe` | previous + in-place edits | + area map fog grid spans the whole map surface |
| `swkotor_gold_v20_hittest.exe` | previous + in-place edits | + map clicks land where you point |
| `swkotor_gold_v21_mapnotes.exe` | previous + `.kmn` | + optional map-note corrections |
| **`swkotor_gold_v22_laa.exe`** | previous + one PE-header bit | + Large Address Aware / 4 GB support |
| `swkotor_gold_v23_movies.exe` | previous + four in-place operands | + selected-resolution full-screen movie mode |
| **`swkotor_gold_v24_movieaspect.exe`** | previous + `.kmv` | + aspect-fit Bink scaling |

Current gold: `swkotor_gold_v24_movieaspect.exe`, 4,087,808 bytes,
`9DD81A75F4888FD67242B682BEE0AB4392EA8923CDF4A020CA3EDD2464C05E0A`.
*Corrected 2026-10-01:* `build_kmrp.ps1` no longer reads that file;
[the Windows engine recipe](windows-engine-source.md) builds from source. Still confirm any
future gold change by matching `GoldPatch.TargetHash` in
`src/patcher/KmrpPatcher.cs` against the file on disk. (*Corrected 2026-09-24:*
this said v23, and the table stopped there.)

The gold's identity is recorded in three places: `TargetHash` and `TargetLength`
in `KmrpPatcher.cs` and `EXPECTED_GOLD_SHA256` in `tools/generate_gold_delta.py`.
(Until 2026-10-01 there was a fourth, `-GoldExe` in `build_kmrp.ps1`, and the build
failed unless all four agreed; that argument is gone.) The guard in
`generate_gold_delta.py` is deliberate: it is what catches a stale or unexpected
gold, and it did.

A live install's `swkotor.exe` never matches the gold. Since 2026-09-29 it is the
player's own file, unchanged on Steam and with only the 4 GB flag set on GOG's and
the editable build. A `kmrp-reference.exe --apply` output, and an install made before that day, is
`gold + ResolutionPatch`: the per-resolution constants written on top.

**Font sizing no longer uses the runtime `--scale` constant.** It rides on the
atlases' TXI metrics per resolution, via `font_scale_for(height) =
max(1.0, height/720)` in `prepare_universal_resources.py`, mirrored by
`ResolutionPatch.ScaleForHeight` in `KmrpPatcher.cs` for list-row
heights. The `.kfs` section's font-metric constant is permanently 1.0; its
list-row constant is still live. **Both copies of that formula must change
together.**

**Override font timing, 2026-10-17:** replacement fonts are now sized at the
native TXI loader's common return, before the first measurement, rather than in
a later GUI frame. This retains their artwork and fixes the cold-load wrap-size
mismatch; see [Override font metrics](../reverse-engineering/override-font-metrics.md).

### Regenerating the font assets

Baking the atlases is a manual step, not run by the build. Two kinds:

- **The per-resolution sets** that ship, one per scale, from
  `tools/build_font_scale_sets.py` into the gitignored `build/fonts` (24
  folders on 2026-09-24; the 12.0 one is empty, see *The one resolution that
  still resamples* below). `build_kmrp.ps1` passes that folder to the resource
  build when it exists and warns when it does not:

  ```powershell
  python tools\build_font_scale_sets.py build-inputs\swpc_tex_gui.erf build\fonts
  ```

- **The shared bake** in `assets/hd-fonts`, committed, which ships only
  where no set exists (15360x8640). Baked at 6.0 since 2026-10-18 (3.0 and
  2.526316 before; `HD_FONT_BAKE_SCALE` in `prepare_universal_resources.py` and
  `kHdBakeScale` in `K1RuntimeAssets.cpp` say the same):

  ```powershell
  python tools\build_font_from_ttf.py assets\fonts\OldRepublic.ttf   build-inputs\swpc_tex_gui.erf assets\hd-fonts --fonts <the 15 Old Republic resrefs> --scale 6.0
  python tools\build_font_from_ttf.py assets\fonts\Arimo-Medium.ttf build-inputs\swpc_tex_gui.erf assets\hd-fonts --fonts fnt_d16x16b fnt_d16x16 fnt_d10x10b --scale 5.052632
  ```

(The texture pack now lives in `build-inputs/`; these commands used to point
at `..\TexturePacks\`.)

*Corrected 2026-10-18:* the two items above say the per-resolution sets ship and
the shared 3.0 bake ships only at 15360x8640. That describes the installer before
the native runtime. Since 2026-10-17 the module's resource bank holds no
per-resolution font set: `tools/build_native_assets.py` stores the 18 pairs in
`assets/hd-fonts` as the HD style (`kmrfhd00` to `kmrfhd17`, read from that
folder directly) and the runtime uses that one bake at every screen size. The
sets in `build/fonts` still feed the offline per-resolution archives, whose font
files the bank skips ([in-game text options](ingame-text-options.md), section 3).
So the second command is now the one that decides what players see in the HD
style (Old HD since 2026-10-18; the default style, HD Original, is baked by
`tools/build_hd_original_fonts.py`, [HD original font](hd-original-font.md)).

The Old Republic resrefs are the ones `OLD_REPUBLIC_RESREFS` in
`tools/build_font_scale_sets.py` lists. *Corrected 2026-10-18:* until then the list was
17 and the first command baked `fnt_d16x16` and `fnt_d10x10b` too, from the texture
pack's TXI, which describes another packing: they came out as 10 pixel Old Republic
fonts. Read repaired (`stock_txi` in `tools/build_original_fonts.py`, the repair the
Original Font style already used) they are `fnt_d16x16b`'s own art, so they are now
baked with it ([font atlases](../reverse-engineering/font-atlases.md)). Their sizes on
screen changed with it: the runtime's reference height for them is now
`fnt_d16x16b`'s (0.32 at 1440 lines and 50% text, from 0.20), in every style.

Note the two DIFFERENT scales. `fnt_d16x16b`'s `5.052632` is `6.0 x 16/19`
(`2.526316 = 3.0 x 16/19` at the old 3x),
cancelling vanilla's 19px-vs-16px size difference so descriptions and menus
match. **Baking it at plain 6.0 silently restores that mismatch.**

Rendered letter spacing is fixed at bake time, in the glyph cell widths. The
`spacingR` metric is drawn after every glyph but hardly counted when lines are
broken, so KMRP's sets carry `spacingR 0`
(`reverse-engineering/font-atlases.md`, corrected 2026-10-05) and there is no
spacing table to regenerate. To adjust how tightly letters sit, change the
padding/advance logic in `build_font_from_ttf.py` and re-bake.

### What each slot holds, and the 2026-10-18 re-bake

An atlas has one slot per byte of text: `numchars` is 256 in 13 of the 18 HD
atlases, 255 in `dialogfont32x32`, `fnt_creditsa`, `fnt_d16x16a` and
`fnt_dialog16x16`, and 127 in `fnt_console` (read from the TXIs in
`assets/hd-fonts`). The game's text is Windows-1252, and the stock atlases draw
that code page's characters in slots 0x80 to 0x9F: the euro sign, single and
double low quotes, f with hook, ellipsis, dagger and double dagger, circumflex,
per mille, S and s with caron, both single angle quotes, OE and oe, Z and z with
caron, the four curly quotes, bullet, en dash, em dash, small tilde, trade mark
and Y with diaeresis. Translations use the whole range.

**Two converter defects, both fixed on 2026-10-18 (uncommitted at the time of
writing).** Both were in every HD atlas baked before that day, including the
per-resolution sets in `build/fonts`, which use the same converter.

1. **Slots were read as Unicode code points.** `build_font_from_ttf.py` drew
   slot N as `chr(N)`. In Unicode, 0x80 to 0x9F are C1 control codes, so all 32
   of those slots held the face's missing-glyph box instead of the character the
   stock atlas draws there. Measured by drawing slots 0x80 to 0xFF of the stock
   and the HD `dialogfont16x16` side by side; the Windows-1252 decode of every
   slot was then checked against the stock art.
2. **Control codes were drawn, and spilled into the next cell.** Slots 0x00 to
   0x1F and 0x7F were rendered too, as the missing-glyph box. A cell's width
   there is the stock atlas's width for the slot, scaled: 1 px for every control
   code in `fnt_console`, 21 to 57 px in the other atlases (read from the
   re-baked TXIs, which keep those widths). The whole atlas was one drawing
   surface, so a box wider than its cell ran into the cells beside it. Measured by counting
   pixels with alpha above 16 inside each cell that should be blank, in the live
   atlases taken from the game's cache:

   | atlas | cell | box ink that did not belong there |
   | --- | --- | --- |
   | `fnt_console` | 0x20 (space) | 136 px |
   | `dialogfont32x32` | 0x20 (space) | 118 px |
   | `dialogfont32x32` | 0xA0 (no-break space) | ink present (count not recorded) |

   In game this was two vertical lines after "HUD:" on the Text Size page, seen
   at 1920x1080 and at 3440x1440. `fnt_console` is the HUD Text family's font.

**What the converter does now** (`tools/build_font_from_ttf.py`):

| slot | `slot_character()` returns | drawn | cell width |
| --- | --- | --- | --- |
| 0x00 to 0x1F, 0x7F | nothing (Unicode category `Cc`) | blank | the stock atlas's own width for that slot, scaled |
| 0x81, 0x8D, 0x8F, 0x90, 0x9D | nothing (undefined in Windows-1252, decode fails) | blank | the stock width, scaled |
| 0x80 to 0x9F, the other 27 | the Windows-1252 character | yes | the face's advance, widened to its ink |
| 0xA0 | no-break space | no ink | the face's own no-break space; a face without one gets its space's |
| 0xAD | soft hyphen | yes, as the face draws it | the face's advance |
| every other slot | the Windows-1252 character, which is the same code point as before | yes | unchanged |

- `SLOT_ENCODING = "cp1252"` names the code page in one place.
- The soft hyphen is kept as a character on purpose: the stock atlases draw it
  as a hyphen. In the re-baked TXIs its width equals the hyphen's (8, 13 and
  26 px in `dialogfont10x10`, `dialogfont16x16` and `dialogfont32x32`).
- Each glyph is drawn into an image the size of its own cell and pasted into the
  atlas, so no ink can reach another cell whatever the face draws.
- **Coverage is enforced.** If the face has no glyph for a character a slot
  holds, the build stops with an error that lists every missing slot rather than
  shipping a box. The requirement, from the maintainer: the HD font shows
  everything the original shows.
- Blank cells keep a non-zero width. The word-wrap crash recorded in
  [font-atlases.md](../reverse-engineering/font-atlases.md) is why no slot may
  have zero advance; the stock widths are the fallback, as before.

**Coverage of the two shipped faces.** Read with fontTools from each face's
`cmap` on 2026-10-18: `assets/fonts/OldRepublic.ttf` and
`assets/fonts/Arimo-Medium.ttf` each map all 218 characters that Windows-1252
defines outside the control codes, the no-break space and the soft hyphen
included. (The fix was first checked as "all 217 printable characters": that
check left out the no-break space, 0xA0, on purpose. Neither face lacks any of
the 218.) So the space-width fallback for 0xA0 is not used by either shipped
face; it is there for another face.

**The re-bake.** All 18 atlases, with the two commands under *Regenerating the
font assets* above: Old Republic at 3.0 for the 17 menu resrefs, Arimo Medium at
2.526316 for `fnt_d16x16b`. Measured by comparing the old and new
`assets/hd-fonts` cell by cell, pixel for pixel:

| what | result |
| --- | --- |
| slots 0x00 to 0x1F and 0x7F | changed: box removed, cell blank |
| slots 0x80 to 0x9F | changed: the Windows-1252 character, or blank for the five undefined bytes |
| slot 0xA0 | changed: now a space's width (20 px in `dialogfont16x16`), was the stock placeholder box's width |
| slot 0xAD | changed: the face's soft hyphen |
| slot 0x20 | changed in `fnt_console` and `dialogfont32x32` only: the spilled ink is gone |
| every other glyph | pixel identical |
| TXI metric headers (first 12 lines) | unchanged in all 18; checked again for this note against `HEAD` |
| `fnt_console.txi` | byte identical; with 127 slots it has none from 0x7F up, so only its pixels changed |

After rebuilding the bank, `Test-NativeAssetsBank.py`,
`Test-OverrideFontMetrics.py` and `Test-TextOptions.py` pass.

**Untested in game.** The rebuilt module is installed in the separate test game
but was not launched after the fix. That the vertical lines are gone, and that
the 0x80 to 0x9F characters now draw, has not been seen on screen. The
per-resolution sets in `build/fonts` on the maintainer's machine were written
between 2026-09-20 and 2026-09-30 (file times of all 1,440 files), before the
fix, so they carry both defects until
`tools/build_font_scale_sets.py` is run again (they feed only the offline
archives, see the correction above).

## Why the text looks pixelated above 720p (issue #16)

**In play, 2026-09-25:** with the per-resolution atlases, the maintainer
reported the text right at 3440x1440, the second reporter's resolution.
1080p, the first reporter's, has not been checked in play.

Two players reported aliased, pixelated text — one at 1920x1080, one at
3440x1440 — which ruled out any single scale factor being at fault. The cause is
structural, and it is in this document's own design rather than in the
rasteriser.

**The rasterisation is not the problem.** The shipped atlases are antialiased:
`dialogfont16x16.tga` is 1024x1024 with 256 distinct alpha values and 2.30% of
its texels at intermediate alpha, `dialogfont10x10.tga` 5.54%. A hard-edged
atlas would show two alpha values, not 256.

**Before the fix below, one atlas served every resolution, and it was correct
at exactly one of them.** The `.tga` files were not in the per-resolution
archives at all — they shipped once in `override-common.zip`. Only the `.txi`
travelled per resolution, and it differed in exactly three fields (the
2026-09-24 installer has no atlas in `override-common.zip` and 18 in every
resolution archive):

| Resolution | `fontheight` | `texturewidth` | declares the atlas as | true atlas |
| --- | --- | --- | --- | --- |
| 1024x576, 1280x720 | 0.16 | 3.41333 | 341 px | 1024 px |
| 1920x1080 | 0.24 | 5.12 | 512 px | 1024 px |
| 2560x1440, 3440x1440 | 0.32 | 6.82667 | 683 px | 1024 px |
| **3840x2160** | 0.48 | **10.24** | **1024 px** | **1024 px** |
| 7680x4320 | 0.96 | 20.48 | 2048 px | 1024 px |

Every glyph coordinate is **identical at every resolution**. `texturewidth * 100`
is what turns normalised coordinates into texels, and it equals the atlas's real
width at 3840x2160 and nowhere else. `assets/hd-fonts` was baked at `--scale 3.0`,
so **2160p is the one resolution that renders one texel per pixel**. Everything
below it minifies the same atlas; everything above magnifies it.

And the minification is unfiltered. Every font `.txi` carries:

```text
mipmap 0
filter 0
```

So shrinking is point-sampled: texels are dropped rather than blended, which
throws away the antialiasing the atlas does have. 1080p drops every other texel
(2:1); 1440p is worse because 1.5:1 drops them unevenly, which is what makes
strokes look ragged rather than merely soft. That is why the two reports came
from 1080p and 1440p ultrawide while the developer's own testing nearer 3x
looked crisp.

### The fix: one atlas set per scale

The typeface does not change. `OldRepublic.ttf` still renders the 17 menu
resrefs and Arimo Medium still renders `fnt_d16x16b`; these are the same faces,
baked more than once.

`tools/build_font_scale_sets.py` bakes a complete set at every scale the
shipped resolutions ask for, keeping Arimo's 2.526316/3.0 ratio so the two faces
stay the same size on screen. `prepare_universal_resources.py` takes
`--font-scale-sets` and, for a resolution whose scale has a set, ships those
atlases **in that resolution's own archive** and writes their metrics with a
factor of exactly 1.0. `texturewidth * 100` is then the atlas's real width, so
the engine draws one texel per pixel and nothing is resampled — neither the
point-sampled minification that made 1080p and 1440p ragged, nor the
magnification above 2160p.

`testing/regression/Test-FontAtlasScale.py` asserts that invariant directly, per
font and per resolution, rather than trusting the build to have picked the right
set.

**Atlases now ship only in the per-resolution archives**, never in
`override-common.zip`. The first attempt left the shared 3.0 bake there for the
one resolution with no set of its own, and the installer refused the build
outright: *"Two interface archives disagree about dialogfont10x10.tga."* That
guard is right — a file present in both archives with different contents has no
defined winner — so a resolution without a matched set now carries its own copy
of the shared bake instead.

**What it costs.** The first estimate here projected from texture area and said
108 MB. That was wrong by about six times: the art is thin strokes on mostly
empty textures, so stored size grows with roughly `scale^1.3`. Measured, as
deflate-compressed bytes:

| scale | raw | stored | | scale | raw | stored |
| --- | --- | --- | --- | --- | --- | --- |
| 1.0 | 9.9 MB | 219 KB | | 2.5 | 42.2 MB | 611 KB |
| 1.5 | 18.2 MB | 354 KB | | 3.0 | 66.2 MB | 770 KB |
| 2.0 | 27.2 MB | 453 KB | | 4.0 | 84.2 MB | 1018 KB |
| 2.22 | 36.2 MB | 536 KB | | 6.4 | 264.2 MB | 1901 KB |

23 sets total 15.2 MB stored, from 1.4 GB raw. The cache lives in `build/fonts`,
which is gitignored; the build passes it when it exists and warns loudly when it
does not, because silently falling back is exactly the defect being fixed.

**The one resolution that still resamples.** 15360x8640 asks for scale 12.0, and
`dialogfont32x32` at that scale needs an atlas past what the baker can produce,
so that resolution alone keeps the shared 3.0 atlas. It is listed as a known
fallback in the regression rather than hidden.

On 2026-10-01, regenerating the current 41 requested scales on Ubuntu baked
40 sets and then failed at scale 12 because the underlying baker accepts only
0.5 through 8.0. The cache builder now reports that known fallback and skips its
bake, so the documented command succeeds. The scale-12 resolution still uses
the shared atlas; no claim of native scale-12 rendering is added.

**Rejected on the way.** Replacing Old Republic with a trace of the game's own
32px master (`tools/build_kotor_font.py`) was built and measured — the trace
reproduces the vanilla letterforms, and against the master Old Republic runs
0.934x width-for-height, 1.039x stroke density, and within 1.5% on advances for
letters and digits. It was rejected on looks. So was a hybrid keeping Old
Republic's letters and substituting vanilla punctuation. Neither ships; the
shipped face is unchanged.

**Compared and not taken, 2026-10-18.** The maintainer compared Bank Gothic
Medium and Helvetica Roman as replacements and kept Old Republic and Arimo
Medium. Two reasons: both candidates are commercial fonts, and each lacks three
of the Windows-1252 characters the atlases hold, which the converter's coverage
check now refuses (see
[What each slot holds](#what-each-slot-holds-and-the-2026-10-18-re-bake)). Read
with fontTools from each face's `cmap`: Bank Gothic Medium lacks the soft hyphen
(0xAD), ð (0xF0) and þ (0xFE); Helvetica Roman lacks € (0x80), Ž (0x8E) and ž
(0x9E). The candidate font files are not in the repository.

### The shared atlas is minified again

Since 2026-10-17 the native runtime ships **one** atlas per font and style, the
HD one baked at 3x (6x since 2026-10-18, see the end of this section), and changes
only TXI sizes per screen height and text size:
`ApplyTextPreferences` and `FontTargetHeight` in
[K1RuntimeAssets.cpp](../src/controller-native/K1RuntimeAssets.cpp) rewrite
`fontheight`, `baselineheight`, `texturewidth`, `spacingR` and `spacingB`; glyph
coordinates and pixels stay as baked. That brings back the situation the
per-scale sets above were built to remove. The font TXIs still say `mipmap 0`
and `filter 0` (read from `assets/hd-fonts`), so the shrink is point sampled, as
in the issue #16 analysis above: texels are dropped and strokes come out uneven.

Computed from `FontTargetHeight` with the HD `fontheight` 0.48 (the table in
[in-game text options](ingame-text-options.md), section 3), at the default 50%
text size:

| screen | drawn `fontheight` | drawn size against the atlas |
| --- | --- | --- |
| 1920x1080 | 0.24 | 1/2 |
| 2560x1440, 3440x1440 | 0.32 | 2/3 |
| 3840x2160 | 0.48 | 1/1 |

At 100% text size 1080p draws 1/1 and 1440p magnifies by 4/3. These ratios are
arithmetic from the source; no frame of the native runtime was captured to
measure them.

Options, none built:

- **Mipmaps** would smooth the shrink, but soften the text, and a mipmap level
  averages neighbouring texels, so glyphs would need more padding than
  `GLYPH_PADDING = 4` to keep neighbours out. They do nothing for magnification.
- **An atlas baked at the drawn size** is the sharpest, which is what the
  per-scale sets in `build/fonts` are. With the size sliders the drawn size is
  no longer one value per resolution, so this would need a set per drawn size
  or a nearest-set choice (not designed).

**Built 2026-10-18, at the maintainer's choice ("4K at 100% text"):** both HD
sets are baked at 6x, the size 100% text is drawn at on a 2160-line screen, and
the runtime fits each atlas to the size it is drawn at (`FitAtlas` in
[K1RuntimeAssets.cpp](../src/controller-native/K1RuntimeAssets.cpp): each new texel
the area average of the 6x texels it covers), setting `texturewidth` to the fitted
width. The atlas is then drawn one texel to one pixel at every screen and text
size, so the point sampling above has nothing left to drop. The sizes text is
drawn at did not change: the reference height is Old HD's `fontheight` times 3/6
([in-game text options](ingame-text-options.md), section 3), and
`Test-TextOptions.py` still finds all 1,188 previous default heights. Not yet
checked in game at the time of writing.

**Open, not investigated (reported 2026-10-18):** the Original Sharpened style
draws `fnt_console` text smeared. Not measured; the cause is unknown. The style
was replaced by HD Original the same day, so this is closed without a cause.

## Validation status

- **Play-tested on a CLEAN install at 3440x1440** through the gold-v13
  workstream:
  a fresh retail game patched end-to-end, all screens confirmed working.
  Specifically re-verified after the listbox growth fix, because it touches code
  shared by every list: **save/load, journal, inventory and messages unchanged**,
  and Powers/Feats rows now stable across repeated tab clicks.
- **Play-tested and confirmed at 3440x1440**: the word-wrap crash fix (Inventory
  opens on the item that previously crashed the game), crisp menu and dialogue
  text, matched description/menu sizes, dialogue subtitles and reply lists,
  message log, skills and inventory panels; the description-box gutter; and
  scaled rows/icons on the inventory, abilities, store and powers/feats lists.
- **Play-tested at 3440x1440 (earlier gold)**: font scale, list-row height,
  dialogue letterbox, `computer.gui` positioning — see
  `reverse-engineering/experiments/005-font-scale-investigation.md`.
- **Verified by measurement against the shipped archives**, not assumed:
  - Every embedded resource appears **byte-verbatim** in the built `.exe`.
    That was measured before 2026-09-25. Since then the per-resolution
    archives are embedded as one pool, so they no longer appear verbatim;
    `Test-InstalledOverride.ps1` compared what the installer wrote with them
    until 2026-10-04, and since then `Test-NativeAssetsBank.py` checks the
    module's bank against them.
  - Each of the 18 atlases was matched back to the typeface it was rendered
    from by extracting glyphs and diffing against candidate renders —
    17 → Old Republic, `fnt_d16x16b` → Arimo Medium, all zero-pixel exact.
  - **0 of 94** glyphs clipped at their cell edge in either font, on either
    side — including glyphs whose ink starts left of the pen origin.
  - (Removed: an earlier gap/ink "letter spacing" figure here was produced by a
    simulation of the spacing between glyphs, not from the game. See
    `reverse-engineering/font-atlases.md` for what `spacingR` does.)
  - Description and menu text render at identical heights at 1080p, 1440p,
    3440x1440 and 2160p.
  - Per-resolution scale: 720p 1.00x, 1080p 1.50x, 1440p 2.00x, 2160p 3.00x.

**Reusable check when touching fonts:** rasterise the TTF at the atlas's own
glyph height and diff every glyph against the atlas. Zero difference means the
shipped bitmaps really came from the font you think. Two separate bugs (the
left-side-bearing shift and the clipped ink) were caught only because this
check returned "not exact" and that was chased rather than shrugged at.
- **Item stack-count numbers**: fixed — the label is built in the inventory
  row's `SetRect`, bottom-right-aligned inside the icon box, and now scales
  with it. See `reverse-engineering/font-atlases.md`.
- **Not checked at all**: resolutions other than the spot-checks above;
  `computercamera.gui`'s positioning.
- **The 2026-10-18 re-bake** (Windows-1252 slots, blank control codes, per-cell
  drawing): checked by per-cell pixel comparison and the three regressions named
  in [What each slot holds](#what-each-slot-holds-and-the-2026-10-18-re-bake);
  **not yet seen in game**. The "18 atlases matched back to the typeface" check
  above was made before it and was not repeated.
