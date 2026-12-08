# In-game text size and font: native Windows contract

Reference, 2026-10-17; font styles updated 2026-10-18. Follows the
[documentation standard](documentation-standard.md).
This describes the current source, locally built resource bank and the limited
separate-game checks below. It does not describe a released installer. The earlier font-timing investigation
is [Override font metrics before first layout](../reverse-engineering/override-font-metrics.md);
the historical font mechanism is in [font scaling](font-scaling.md).

**Evidence boundary:** source inspection, clean-executable byte reads and native
mock tests support the implementation described below. After the opening-crash
correction, the user confirmed the page opens and size increases work. Read-only
inspection verified the live eight-control panel and 50% initial slider state.
The user subsequently confirmed Default works in the two-style build. The user subsequently confirmed that the four grouped sliders, finer adjustments
and Link Text Sizes work in the separate test game. Three-style switching,
screenshots, controller operation and arbitrary GUI/skin compatibility remain
unverified by that check.

A separate test copy subsequently started successfully at 1080p. Read-only
inspection of its native texture registry found three loaded font objects,
`fnt_console`, `dialogfont16x16b` and `fnt_d16x16b`, each with a 24-pixel font
height, matching the 50% default at that size. This verifies startup/loaded
metrics only; it does not establish the new page's rendered result or interaction.

On 2026-10-18 the second font choice became **(New) Original HD Font**, the default,
in place of Original Sharpened, and New HD was renamed **(Old) HD Font** (section 5).
**On 2026-10-31 the maintainer removed the old HD font:** the page offers **Original
Font** and **HD Font** (HD Original, the default) only; a saved old-HD choice reads as
HD Font, and the art pack no longer carries the old font's atlases (section 4).
That change is verified by source, native mock tests and the bank test; its font is
described, with its measurements, in [HD original font](hd-original-font.md). It had
not been seen in game when this was written.

## Build and address convention

The native ABI sample below was read on 2026-10-17 from clean editable CD K1 1.03,
4,042,752 bytes, SHA-256
`761F9466F456A83909036BAEBB5C43167D722387BE66E54617BA20A8C49E9886`.
Addresses are preferred **VA**. For this clean input, **FILE = VA - 0x400000**.
The appended-section convention **FILE = VA - 0x492000** belongs to older patched
reference executables; it must not be used for these clean native sites. No new
PE section is introduced by this settings page. Steam runtime execution of the
page and font hook has not been verified by these measurements.

The inspected three-style `build/native-runtime/native-assets.bin` is 111,305,877 bytes,
SHA-256 `6e74fc081da3c46b53a26f0d969b5b45e3243709aa2c7918960e4de5d8aceb45`,
with 67 groups and 3,158 stored objects (header read plus full-file SHA-256).
The former two-style bank was 110,973,461 bytes and 3,147 objects, SHA-256
`de2ac5e84fb1cec395d11f337093456acf4d5779a731e2b8b270b28fef3c7e9d`.
Adding the original artwork increased the bank by 332,416 bytes, once for all sizes.
This identifies the local resource artifact; it is not an identity for a released
module. Its build and test logs are ignored local outputs.

## 1. What the native page does

[K1TextOptions.cpp](../src/controller-native/K1TextOptions.cpp) runs from the
existing `KmrpCoreGuiWorkK1` GUI frame in
[K1NativeJoystick.cpp](../src/controller-native/K1NativeJoystick.cpp).
[K1RuntimeLayout.cpp](../src/controller-native/K1RuntimeLayout.cpp) supplies the
registered live panels and controls, and notifies the page when a panel dies.

The entry is a native button labeled **Text Size and Font** above **Advanced** in
Graphics Options. It is constructed with the native button constructor and
`0x00418D80` using the actual loaded Advanced control as its prototype. It copies
the native visibility, enable and mouse-focus policy, inherits the same column,
width and height, and follows later geometry/focus-policy changes. It requires the
expected graphics-panel and button vtables; an arbitrary replacement class is not
accepted merely because its tag matches.

For Advanced rectangle `(left, top, width, height)`, the entry rectangle is:

```text
(left, top - height - max(2, height / 3), width, height)
```

Integer division is used. For height 30 the gap is 10 and the new top is
`advanced.top - 40`; for height 6 the gap is 2 and the new top is
`advanced.top - 8`. This is inherited native geometry, not a resolution table.
It does not establish that every possible skin leaves that space free.

The custom native panel loads the current `optgraphics` resource as a template.
It binds twenty controls: title, four size labels, four sliders, Link Text Sizes,
two font choices (three until 2026-10-31), help label, four preview labels, Defaults and Back. Templates come from `LBL_TITLE`, `LBL_GAMMA`,
`SLI_GAMMA`, `CB_SHADOWS`, `BTN_DEFAULT`, and `BTN_BACK`; geometry also comes
from `LB_DESC` and `BTN_ADVANCED`. The previews pass the unsuffixed bases `dialogfont16x16`, `fnt_d16x16`,
`dialogfont10x10` and `fnt_console` to `SetBaseFont`; the engine selects the
`a`/`b` atlas suffix where applicable.
No additional `.gui` is embedded, and this feature does not rewrite `.gui` files
on disk. Compatibility with third-party graphics layouts is conditional on the
expected live tags/classes/templates and usable geometry; universal compatibility
is unverified.

| Control | Source behavior |
| --- | --- |
| Four text-size sliders | 25% through 100%, in 1-point steps; 76 positions, native maximum index 75 |
| Link Text Sizes | On by default; moving any slider matches all four; re-enabling matches the last changed slider |
| Initial/default size | 50%, exactly the previous actual KMRP size |
| Font choices | `Original Font`, `HD Font`, top to bottom; exactly one selected. Until 2026-10-31 three: `Original Font`, `(New) Original HD Font`, `(Old) HD Font` |
| Link Text Sizes | Since 2026-10-19 above the four sliders; the page opens on it, and right or left from it reaches the font chosen |
| With a pad | Y is Default and B is Close wherever the focus is; the two buttons wear the pad's glyph and are never its focus (`K1OptionsPad.h`). Left and right on a slider move it |
| Defaults | All four groups 50%, Link Text Sizes on, HD Font |
| Previews | One native text sample from each font group |
| Right-hand column | The font choices and previews run from a 32nd of `LB_DESC`'s width in from its left to as far inside the frame's right line as they are from its left one; the frame ends short of the list's scrollbar strip (since 2026-10-19; until then they ran past the frame at 1440x1080) |
| Back / native B event | Requests native panel close; previous parent focus is restored if still alive |

The [policy](../src/controller-native/K1TextOptionsPolicy.h) clamps requested sizes
to integer percentages in 25..100 without five-point rounding. Slider index
`i` maps to `25 + i`. Thus the percentage is relative to the 50% baseline:
25% is half the previous actual size and 100% is twice it.

### Shared font groups and native slider behavior

The groups follow actual font resource names, as requested by the user. They
cannot separate screen uses that share an atlas. The current generated 1920x1080
GUI pack was inspected for explicit `FONT` fields, excluding `mipc` variants:
730 references use `dialogfont16x16`, 45 use `fnt_d16x16`, 423 use `fnt_console`
(often in empty or art-only controls), and one uses `dialogfont10x10`.
These counts describe that generated pack, not every possible mod.

| Slider label | Font families | Shared uses from those GUI fields |
| --- | --- | --- |
| Menus & Replies | `dialogfont12x16`, `dialogfont16x16`, `dialogfont32x32`, `fnt_galahad14` and fallback | Menu-family text; the label overclaims replies, which used the body family in the live sample |
| Subtitles & Body | `fnt_d*`, `fnt_credits*` | Spoken dialogue/subtitles, live dialogue replies, descriptions, journal and credits |
| Small Text | `dialogfont10x10*` | Small entry text; native low-resolution variants also use this family |
| HUD Text | `fnt_console` | HUD/console-family labels |

Correction from the [text-layout inventory](text-layout-inventory.md), 2026-10-17:
the earlier table claimed dialogue replies as a verified menu-font use. The
generated `dialog.gui` reply prototype explicitly names `fnt_d16x16`, a body
font. The later read-only dialogue capture confirmed four native reply labels use
`fnt_d16x16b`. The UI label remains unchanged during this audit. This is a verified
wording defect, not a change to grouping. Likewise, these are resource-family
groups rather than exclusive screen roles: the captured HUD overflow candidate
uses `dialogfont10x10b`, belonging to Small Text rather than HUD Text. See
[the native coverage reference](native-text-coverage.md) for capture identities
and the boundary between observed controls and untested cases.

Suffix variants stay in the same group. Override fonts are grouped by their
original resource name and keep their artwork and glyphs. Each preview uses one
representative family; this does not exhaust every font in that group.

The native input handler was read from the clean executable identified above.
It subtracts or adds one position and calls the native position setter. Generated
Graphics, Mouse and Sound templates all have maximum 100: brightness, sensitivity
and the four volume sliders. The new text controls retain the same native input
behavior, with 75 intervals representing 25..100%, so one position means
one percentage point. The previous source used 15 intervals and mapped each
position to five percentage points; that mapping caused the reported jumps.

Correction, 2026-10-18: this paragraph said the text sliders also keep the native
**drag**. They did until that day, and dragged with the mouse they stopped at 99%:
the native mouse move (VA `0x00419250`) takes `maximum * (x - left) / width`, rounded
down, from the pointer, while the layout (VA `0x00418F20`) draws the thumb's left
edge at `left + (width - thumb width) * value / maximum`, so the pointer on a thumb
drawn at the end of the track gives 74 of 75. Only a drag carried past the track
reached 100%. Keys and the pad (the decrement and increment below) were not affected.
Each text slider now gets KMRP's copy of the native slider table (VA `0x0073E9D0`,
40 entries) with the mouse move (entry 4) replaced and the left button down (entry 6)
wrapped, so the thumb stays where it was taken and the value is the one it is drawn at,
to the nearest step ([K1SliderGrip.h](../src/controller-native/K1SliderGrip.h)). The
HUD Size page shares it; the measurement, the disassembly and the checks are in
[HUD Size: dragging a slider](hud-size-options.md#dragging-a-slider-with-the-mouse).
These sites are unchanged in the clean executable identified above.

| Native observation, unchanged engine code | VA | FILE | Measured instruction / value |
| --- | --- | --- | --- |
| Decrement slider | 0x0041AE50 | 0x0001AE50 | `dec eax`, current position read from control +0x74 |
| Increment slider | 0x0041AE62 | 0x0001AE62 | `inc eax`, compared against maximum at +0x70 |
| Apply position | 0x0041AE68 | 0x0001AE68 | Calls 0x00417EE0, which clamps to 0..maximum |

Four label/track pairs divide the space from the live brightness label to the
Advanced/Default boundary. Link Text Sizes follows the fourth slider. Font choices
and four previews use the existing description column. Geometry tests cover the
66 generated sizes and four transformed fixtures. A metric-based caption-width
check at 800x600/100% required shortening the body label: `Dialogue & Subtitles`
would occupy 328 pixels in either original style against 300 available. The
chosen `Subtitles & Body` label measures 280 pixels in those styles (224.7 in HD)
and fits that width. This is an advance-width estimate,
not a screenshot or a guarantee for arbitrary replacement fonts.

Changes are queued by callbacks and applied at the next GUI frame. A style change
first materializes the chosen resources. Failure restores the previous preference
and reports it on the page. Font reload retains native texture/font objects;
a style change resets/reloads image state, while a size change reloads metrics.
`KmrpReflowTextK1` recursively resets registered panels' fonts and reapplies each
control's existing extent so native strings re-wrap. Whether every live control
class redraws correctly is not established by the mock tests.

### The Icon Size slider (issue 80, 2026-10-31)

At the maintainer's request the page also sizes the feat, Force power and skill icons the
Abilities screen, the level-up screens and character creation show in their lists.

| | |
| --- | --- |
| Where | the left column's fifth pair, under HUD Text: "Feat & Skill Icons: N%" and its slider; on the right, under the text previews, one feat (`i_flurry01`), one Force power (`ip_push`) and one skill (`isk_stealth`) icon at the size the lists draw them, stretched to it. Five pairs fit with each slider as far under its caption as Brightness's is, except where they do not (1024x576 and some others), where the slider comes up to just under its caption, and at 1400x1050 and 1680x1050 the caption's box gives up one pixel (`pairOffset`, `captionHeight`) |
| Scale | 25% the game's own 32 px icon, 50% (the default) the size KMRP has always made, 100% three times that; straight lines between (`macos/tools/kmrp-iconsize.h`, the one copy). At 1440 lines: 32, 64, 128 at 75%, 192 px |
| Icons | drawn by the engine at the size, from the icon files there are (KMRP's 50% ones, a mod's, the game's): nothing is made per size. Each row class's `SetExtent` (vtable slot +04) is wrapped (`InstallIconRows`, `K1RuntimeLayout.cpp`, as `K1OffscreenFrame.cpp` swaps an import): `CSWGuiInGameSkillEntry` (`0x00755ED0`, `0x006AB8E0`) gets its icon border (`+0x29C`) drawn at its box's size (fill flags `+0x14+0x1C`, bit 2) in a centred square of the slider's size; `CSWGuiAbilityChain` (`0x007578A8`, `0x006CCE30`) gets each cell's icon (`+0x5C + n * 0x128 + 0x74`) set to `SetScaled(0)` (`0x004159C0`: 0 the box's size, 1, the game's, its own size centred; `CSWGuiImage::SetExtent`, `0x00415B70`) in the same square. The square's side is the icon's own texture width (`GetWidth`, the chart icon's image at `+0x24`, the skill icon border's fill at `+0x70`) at the slider's size (`kmrp_icon_drawn`): what the game draws today is 50%, so KMRP's icons, a mod's and the game's all keep their size at the default; the game's ability icons are 32 px (148 feats, 52 powers, all 8 skills) and 64 px (28 feats, 71 powers), and KMRP draws them at 64 and 96 px at 1440 lines. A skill row the game does not place (no wider than its icon square) is left alone. Read from the game's code (the fill styles: `CSWGuiBorder::Draw`, 0 tiled, 1 centred, 2 stretched). Until the slider leaves its default in a session nothing is changed |
| Rows | the feat and power chart rows (`0x006CD8D9`, `0x006CDB79`) and the Skills tab's rows (`0x006AB8EF`, `0x006ACB20`, also the skill icon square's side), which the engine recipe writes as 50 x scale, grow where the icons outgrow them: a chart row to its largest icon (a 64 px original's) plus 4, a skill row to the icon times 42/32. At the default and below they are as before, and a step that changes no row rewrites nothing. `FieldValue` (`K1RuntimeEngine.cpp`), rewritten without a change of size by `KmrpRuntimeEngineRefreshK1`; rows already made take the new height as they are added (`KmrpListAddRowsK1`). At 1440 lines and 100%: chart rows 292, skill rows 252 |
| Applied | at once, as a text size: a step writes four row heights |
| Saved | `[KMRP Text] IconSize`, 25 to 100, default 50; Default sets it back to 50 |
| Pad | the left column's loop: the link, the four text sliders, the icon slider; left and right move a slider |

**Corrected the same day, by an audit before the first test:** the icons' size came from a
formula for 32 px originals, so the 99 icons with 64 px originals (most Force powers) would
have shrunk from 96 to 64 px at 1440 lines once the slider moved, and the chart rows were
sized for 32 px icons; the skill wrapper also acted after the game's early return; and
between 25% and 50%, where no row changes, every step suspended the game's threads to
rewrite the rows. All four fixed as above; the scale is now computed once, in single
precision as the icon tool and the engine recipe compute it (`kmrp_icon_scale`), for the
rows, the icons and the preview alike.

**Corrected earlier the same day.** The first build made the icon files at every step (the game's
texture pack read, some 300 files resized, a folder registered, the textures reloaded):
the game stalled at each 1% and the slider could not be dragged, and its slider stood in
the right-hand column (the maintainer, 2026-10-31). Both replaced by the above.

Tested: `Test-TextOptions` (the 70 measured Graphics Options layouts: five pairs in the
left column, none overlapping, above Default; the icons inside the frame under the text
previews with no caption; the caption, size and save at once), `Test-ModCompatibility` part
"icon size" (the rows at every height from 480 to 8640 unchanged at the default, never
shorter, 292 and 252 at 1440 and 100%; an icon drawn 64 and one drawn 96 px at 1440 lines at 32/64/192 and 64/96/288 px for 25, 50 and 100%), the module builds. **Not seen in the game**: in
particular how the stretched icons look and whether a chart row three icons wide at 100%
stays inside its list (its width, 242 at `0x006CD8D1`, is not scaled).

## 2. Native ABI calls and memory changes

These are **sample native calls used by the source**, not new detour sites or a
complete engine ABI specification. Their clean bytes were read directly and
disassembled with Capstone. Methods use the source's x86 `__thiscall` declarations
(ECX is the object); allocation/deallocation use `__cdecl`.

| Purpose in this source | VA | FILE | Measured entry bytes | Treatment |
| --- | --- | --- | --- | --- |
| Panel construction | 0x0040B570 | 0x0000B570 | `6A FF 68 9E 47 71 00` | Called; unchanged |
| Append panel control | 0x0040B9A0 | 0x0000B9A0 | `53 8B 5C 24 08 56` | Called; unchanged |
| Button construction | 0x0041C0F0 | 0x0001C0F0 | `6A FF 68 31 53 71 00` | Called; unchanged |
| Initialize from button prototype | 0x00418D80 | 0x00018D80 | `8B 44 24 08 8B 11` | Called; unchanged |
| Slider maximum | 0x00417EC0 | 0x00017EC0 | `8B 44 24 04 39 41 70` | Called with 75; unchanged |
| Slider position | 0x00417EE0 | 0x00017EE0 | `8B 44 24 04 85 C0` | Called with 0..75; unchanged |
| Add native event callback | 0x0041AB20 | 0x0001AB20 | `53 56 8B 71 3C` | Called; unchanged |
| Set panel focus | 0x0040A630 | 0x0000A630 | `56 8B 74 24 08` | Called; unchanged |
| Existing early font-timing detour | 0x00422CC1 | 0x00022CC1 | `8B 8C 24 14 20 00 00` | 7-byte guarded KPM detour; original instruction replayed |

```text
00418D80 mov eax,[esp+8]         ; native prototype argument read
00418D84 mov edx,[ecx]           ; destination object's vtable
00417EC0 mov eax,[esp+4]         ; requested slider maximum
00417EC4 cmp [ecx+70],eax        ; native slider maximum field
00422CC1 mov ecx,[esp+2014]      ; replayed loader epilogue instruction
00422CC8 pop edi                ; texture owner still in EDI at hook entry
```

The settings page adds **zero native hook sites** beyond the earlier font-timing
hook already specified in
[kotor1-native-runtime.hooks.toml](../src/controller-native/kotor1-native-runtime.hooks.toml).
It uses existing frame/layout notifications, native callbacks and an allocated
panel-local vtable. That table copies 27 base-panel slots from VA `0x0073E010`,
then replaces slots 0 (destructor), 15 (input) and 21 (B action). The loaded
graphics/button vtable checks are VA `0x007586F8` / `0x0073E658`. Since 2026-10-18
each of the four sliders also points at a module-owned copy of the native slider
table, VA `0x0073E9D0`, 40 slots, with slot 4 (mouse move, `0x00419250`) replaced and
slot 6 (left button down, `0x004191D0`) wrapped; a slider whose table is not
`0x0073E9D0` is left alone. That is an in-memory pointer, not a hook site
([HUD Size: dragging a slider](hud-size-options.md#dragging-a-slider-with-the-mouse)).

| In-memory state | Source treatment |
| --- | --- |
| Panel +0x20/+0x24 | Native control array/count; IDs equal appended array indices, including holes |
| Control +0x04 | Extent set through native virtual SetExtent |
| Control +0x44 | Inherit native entry policy; modal close requests set native close-state bits |
| Control +0x50 | Unique control ID |
| Control +0x5C/+0x60/+0x64/+0x68 | Native up/left/down/right neighbors |
| Slider +0x74 | Native position sampled each frame |
| Panel +0x1C | Previous native focus recorded/restored while parent remains registered |

Destruction removes a modal from its manager, clears native focus and array
references, destroys owned controls, and clears retained pointers. Parent
removal queues the modal's close. The entry is removed/destroyed when its parent
is destroyed. These ownership paths are covered with mocked ABI functions.

A two-frame release guard prevents the initiating confirm press from immediately
acting on the new page and prevents reopening after close. While waiting for the opening press to end, held mouse left,
Return and Space reset the counter. If `kmrp-controller.dll` is loaded, the page
optionally resolves its read-only `KmrpControllerConfirmHeldK1` export; a held
controller confirm also resets the counter. Missing controller support is allowed.
This query does not dispatch input or add a controller hook. Native B input
closes directly; the Back button and other guarded callbacks require two observed
released GUI frames after opening. Once armed, the guard stays armed for later
clicks/confirm presses until the next open/close transition. The controller query
and actual input timing still require a game play-test.

## 3. Font resources, metrics and preserved Override ownership

[build_native_assets.py](../tools/build_native_assets.py) skips all 36 named
font `.tga`/`.txi` files from the offline resolution/common archives. It stores
18 font pairs for each of three styles in the common group under private names:

| Names | Style (`FontStyle`) | Source |
| --- | --- | --- |
| `kmrfog00..17` | Original Font (2) | the game's own atlases, [build_original_fonts.py](../tools/build_original_fonts.py) |
| `kmrfho00..17` | HD Font (1), the default; "(New) Original HD Font" until 2026-10-31 | `assets/hd-original-fonts`, [build_hd_original_atlases.py](../tools/build_hd_original_atlases.py) (`build_hd_original_fonts.py` until 2026-10-22) |
| `kmrf50`, `kmrf51`, `kmrf53`, `kmrf54`, `kmrf57` `00..17` (`.txi` only) | HD Font in a game whose text is in Windows-1250, 1251, 1253, 1254 or 1257, since 2026-12-06 (issue 122, `ASSETS_VERSION` 12): the same `kmrfhoNN.tga` atlases, each TXI pointing that code page's 256 places at its letters. The module reads the code page from `dialog.tlk` (`K1CodePage.h`) and the TXI with `StyleTxiPrefix` | `assets/hd-original-fonts/cpNNNN`, [hd_font_sizes.py](../tools/hd_font_sizes.py) `CODE_PAGE_PREFIX`; [hd-original-font.md](hd-original-font.md), "Every code page" |
| `kmrfhd00..17` | gone since 2026-12-06 (`ASSETS_VERSION` 11): the old HD font (0), from 2026-10-31 its `.txi` files only, every style's size reference (`FontSizes`); the references are now a table in the module, `kFontSizeReference`, the same numbers as `tools/hd_font_sizes.py` (`Test-NativeAssetsBank.py` holds the two equal), and the font's files are deleted. Its atlases left the pack on 2026-10-31 (`ASSETS_VERSION` 9, 591 KB smaller) | `assets/hd-fonts` and `build_font_from_ttf.py`, both deleted 2026-12-06 |

**The bank has no per-resolution font atlas sets.** Historical offline archives
still contain their previous fonts for comparison. The runtime uses one shared
source per font/style at every size. Until 2026-10-18 the second set was
`kmrfpc00..17`, "Original Sharpened": each original atlas enlarged four times with
Lanczos and a steepness-7 coverage curve (after `jryantomes/kmdlswap` commit
`31bd877`). HD Original took its place and its number (section 5).

Both HD sets are baked at six times the original fonts' size, the size 100% text
is drawn at on a 2160-line screen (3x until 2026-10-18). Until 2026-12-08 the runtime
fitted each HD atlas whole to the size it is drawn at (`FitAtlas` in
[K1RuntimeAssets.cpp](../src/controller-native/K1RuntimeAssets.cpp): each new texel
the area average of the 6x texels it covers, alpha only for white atlases) and set
`texturewidth` to the fitted width, so the atlas was drawn one texel to one pixel at
every text size. Since 2026-12-08 each cell is made again by itself on whole pixels
(below, and section 5, "Correction: letters off their line, lines past their row").
Until 2026-12-08 Original Font kept its atlas and only its TXI dimensions changed; since
then its cells are made again at the drawn size like HD Font's.

**Since 2026-12-06 an HD atlas is packed before it is fitted** (`KmrpAtlasCompact::Compact`
in `K1AtlasCompact.h`, removed 2026-12-08, called from `CachedFont`).
Since issue 122 an atlas holds the letters of six code pages and a game uses one, so the
cells the game's TXI uses are copied into the least square, a multiple of 4 pixels a side,
that holds them. Every coordinate span becomes the old one times the old side over the new,
and `texturewidth` the fitted width over 100 times the new side over the old, rounded up to
six decimals: so `texturewidth` no longer equals the fitted atlas's width over 100, while
every width and every step between lines stays (to 0.00024 px). The packed atlas must be a
square, because the engine scales the step between lines by `texturewidth` too; the first,
oblong version laid the Options description's lines over each other (section 5,
"Correction: the Options description's lines overlapped"). At the bake size the 17 atlases
take 110 to 115 MB by code page instead of 320 MB (KMRP 1.6.0: 236 MB).

**Since 2026-12-08 every glyph is on whole pixels** (`KmrpAtlasAtSize::Build` in
[K1AtlasAtSize.h](../src/controller-native/K1AtlasAtSize.h), called from `CachedFont` and
`OverrideFontFitted`, for every style; it replaces both the packing and `FitAtlas`). Each
cell the code page's TXI uses is resampled by itself to its drawn size, each new texel the
average of the old ones it covers whether the cell shrinks (HD Font, Modded Font) or grows
(Original Font, 1.68 times at 1440 lines), its width rounded to the nearest
whole texel, its height up to one, the glyph centred across the rounding with its top kept
(a letter tight to its cell, as fnt_galahad14's are, is moved inside the rounded width, or
narrowed to it, so no ink is cut). The cells go into a square a power of two a side, 2
texels apart, every corner a whole texel over that power, which a float holds exactly;
`texturewidth` is the side over 100 times the credits' extra scale, rounded up to a
millionth and a millionth over, so no width comes out a float step under its whole number;
`spacingR` is rounded to whole pixels. The square stays square for the line step (above).
Its cost: a power-of-two square holds 2.35 times the texels of the packed square by the
median (0.72 to 4.75 times, 148 pairs measured in the test game's cache). Cached names
carry a `w` (`kmrfho04-w3E051EB8`, `ovrw-...`), because the cache folder is named after the
asset pack, which a build of the module alone keeps. Saving a new text size remakes
Original Font's atlases as well (`FitFonts` in K1TextOptions.cpp left Original Font out
until then). The build's caption measure (`shared_font_txi`, `ReferenceTxi`) still takes
the whole-atlas fit, on purpose: a set stays the same file, and each glyph drawn is within
half a pixel of the width measured. Checked against the new widths on 2026-12-08 (the
blend helper run on all 66 sets with both, and every Controller Layout caption's box
against its new width): the helper writes 57 of the sets' `kmrplayout.gui` differently,
boxes up to 8 px wider or narrower, but no caption the build sized for one line overflows
its box (781 of 858; the tightest keeps 8 px, "Previous target / Prev tab" at 1360x768,
15.2 px before), and the 77 sized for two lines need at most 1.76 box widths. The module
measures the remappable rows' captions again in the live font as the screen opens
(K1ControllerLayout.cpp, `layoutDrawing`).

A change of size on the page shows at once through the metrics alone, which stretches the atlas
fitted to the size before, and is a fair preview. Fitting all eighteen takes over a second the
first time at a size, so it is left to **Save** (below). Before 2026-11-01 nothing fitted them: HD
Font stayed stretched until a restart or a change of font (the maintainer saw it that day; a
change of font at the new size was sharp). For a few hours that day they were fitted 400 ms after
a slider stopped, until the maintainer asked for the Save button instead.

### Save (since 2026-11-01)

The maintainer's design: nothing is made or written until Save, and closing without it warns.

| Thing | What it does |
| --- | --- |
| The page's controls | Show a change at once. Nothing goes to `swkotor.ini`, and no atlas is fitted |
| Save, between Default and Close | Greyed, caption and frame, and does nothing, unless the page differs from what is saved: sizes, the link, the font or the icon size. X on a pad, whose glyph shows only then. Its caption stands on Default's line: the art under the page's middle put it 3 px higher (`KmrpTextLayoutCaptionLikeK1`) |
| Pressing it | Says "Saving..." for a frame, as the work holds the frame up; fits the atlases if HD Font's sizes changed; writes `swkotor.ini`; goes grey |
| A font chosen | Fitted and shown at once, as fonts cannot be compared otherwise, and kept only by Save. So this one thing is made before Save |
| Close with changes | The game's own message box, "You have unsaved changes.", **Save** focused, which A presses, and **Don't Save**, which B presses. Its two buttons are one width, half a line wider than the longer caption at each end, and centred. The focus is by the box's `m_bForceOk` (`+0x980`): left alone it moves the mouse onto Cancel, and the hover takes the focus |
| Save in the box | Saves, then closes. If saving fails the page stays open and says so |
| Don't Save | Everything back as saved, then closes. No fitting, unless a font was tried |
| A failed fit | The text stays as it is, the page stays unsaved and says so, and it is not tried again until Save is pressed |

The box is made once and kept for the game's life, as the game keeps its own: the controller patch
holds on to a confirm box it has seen (`confirmBadges`, `K1ControllerLayout.cpp`) and cannot tell
one that was freed. Its address details were read from the game (`CSWGuiMessageBox`, `0x00626DF0`,
`SetAllowCancel` `0x00627130`, `SetMessage` `0x006271A0`, which frees its by-value string).
Test-TextOptions drives all of this on the shipped file against mocks; what the real box and the
dimmed button look like needs the game. The HUD Size page keeps saving at once.

The Old HD source in `assets/hd-fonts` was re-baked on 2026-10-18 (uncommitted at the time of writing),
after the converter was found to draw the face's missing-glyph box in slots 0x80
to 0x9F and in every control-code slot; the latter put two vertical lines after
"HUD:" on this page. See
[font scaling](font-scaling.md#what-each-slot-holds-and-the-2026-10-18-re-bake).
The bank identity in "Build and address convention" predates the re-bake, so a
bank built since has different HD font objects and a different hash; the new
hash was not read for this note, and the fix has not yet been seen in game.
[build_original_fonts.py](../tools/build_original_fonts.py) copies the original-PC
art at build time from all 18 resources in the supplied GUI texture pack (and
deletes `kmrfpc` files a previous build left). Original Font preserves their RGBA
pixels and original atlas dimensions, then uses the engine to scale them. The HD
Original builder reads these copies. There is no runtime rasterizer, glyph
synthesis or font installation.

Two resource names, `fnt_d10x10b` and `fnt_d16x16`, receive a grid metadata repair.
Both measured raw resources are identical and share the **single accepted hash**
`9e0c0819c16b2a1bb6170e5973ffc4e58740eaaf741d2a3a5fbb8e70e728375b`.
For these two names any other hash is rejected, as are unexpected 512x512 source
atlas dimensions. The repair uses existing 32x19 cells, 16 columns and 256 glyph
entries, derives advances from alpha bounds, and keeps a positive blank advance.
It does not invent glyph pixels. This guard is not a general repair for unknown
font packs, nor a hash check on every other font resource. Since 2026-10-18 the Old
HD baker reads the same repaired TXI (`stock_txi`) and bakes the two as
`fnt_d16x16b`'s twins; it had baked them from the broken one as 10 pixel fonts
([font atlases](../reverse-engineering/font-atlases.md)).

[K1RuntimeAssets.cpp](../src/controller-native/K1RuntimeAssets.cpp) uses Old HD's
metrics as the baseline for all three styles. H is Old HD's `fontheight` times 3/6
(`kSizeReferenceScale / kHdBakeScale`, in single precision): the 3x height the text
sizes were defined at, so the 6x re-bake changed no size. For H and screen height h:

```text
p = lround(H * 100)
s = floor((max(720, h) * 1000000 + 360) / 720)
baseline = round_half_even(p * s / 3000000) / 100
target = baseline * sizePercent / 50
```

The six-decimal scale and half-even pixel rounding preserve the former baker's
results, including the 1050p rounding case. `fontheight`, `baselineheight`,
`texturewidth`, `spacingR` and `spacingB` are scaled together. Glyph UVs stay
unchanged when size changes. Example for `fnt_d16x16b`, Old HD `fontheight` 0.96,
so H=0.48:

| Screen height | 25% target | 50% baseline | 100% target |
| --- | --- | --- | --- |
| 600 or 720 | 0.08 | 0.16 | 0.32 |
| 1050 | 0.115 | 0.23 | 0.46 |
| 1080 | 0.12 | 0.24 | 0.48 |
| 1200 | 0.135 | 0.27 | 0.54 |
| 1440 | 0.16 | 0.32 | 0.64 |
| 2160 | 0.24 | 0.48 | 0.96 |

Resources are materialized in KMRP's private cache. Override's font files are never
rewritten or deleted.

### Modded Font: the fonts in Override (2026-11-08)

The maintainer's design, after the KMRP Font Converter's Georgia was seen on this page in
the game: "make override be a third option that appears and is auto selected Modded Font",
"only auto select when its in Override", and a choice made later saved "so it doesnt change
on restart".

| Thing | What it does |
| --- | --- |
| The choice | **Modded Font**, a third row under HD Font, `FontStyle` 3 (`K1TextOptionsPolicy.h`). Shown only while `Override` has a file of one of the 18 font names (`.tga`, `.tpc` or `.txi`), as the game listed it at the start (`KmrpRuntimeOverrideFontSetK1`, `ListOverrideFonts`) |
| Chosen by itself | At the start, when those fonts differ from the set saved in `[KMRP Text] ModdedFonts` (a number of their names, sizes and write times, `OverrideFontSet`): `FontStyle=3` and the new set are written at once (`Initialize`) |
| A choice made since | Saved with the set (`Save` writes `ModdedFonts` too), so Original Font or HD Font stays across starts until the fonts in `Override` change |
| No font in Override | The row is not there; a saved 3 is read as HD Font and left in the file, for when the fonts come back |
| Default | HD Font, as before |
| What it shows | Each name `Override` has as a `.tga` with its `.txi` and no `.tpc`: fitted to its drawn size when larger (below), else copied as it is. A name with a `.tpc` there, or only part of a pair, is left out of KMRP's fonts folder, so the game reads it from `Override`. KMRP's HD Font for the names `Override` lacks |
| Original Font, HD Font | KMRP's own for all 18 names, `Override`'s or not: KMRP's fonts folder is searched before `Override`. Until 2026-11-08 every font `Override` had was left to it whatever the choice. Where `Override` has the name as a `.tpc` at the start, KMRP's font is linked as a `.tpc` too (since 2026-12-08, issue 133; below) |

**Correction, 2026-12-08: "A `.tpc` in `Override` still wins".** Until that day the row above
ended with those words, written as if the `.tpc` won the whole font. It won only the picture:
the game prefers a `.tpc` to a `.tga` wherever each is, but takes the loose `.txi` from the
folder searched first, KMRP's. So the translation's atlas was drawn with KMRP's letter
places, and every screen showed garbage. Seen with the Czech translation (issue 133), which
puts 14 of the 18 names in `Override` as `.tpc` files: in HD Font the main menu and the
conversations were unreadable. Moving the 14 aside made HD Font draw all the Czech
correctly. Now `ListOverrideFonts` records which names `Override` has as a `.tpc`
(`overrideTpcAtStart`). For those names, `CachedFontTpc` makes KMRP's atlas into a `.tpc` in
the cache, beside the `.tga` it is made from (`K1FontTpc.h`): uncompressed RGBA, one mip,
rows bottom up, the TXI appended as a TPC carries its own. It is linked under the name, with
the `.txi`. The game then finds KMRP's `.tpc` first and draws it with KMRP's letter places.
Seen on 2026-12-08 in a scratch copy of the GOG game with the Czech translation, at
3440x1440:
- HD Font draws the Czech menu and Crattis's first line correctly, pixel for pixel as with
  the 14 `.tpc` files moved out of `Override`. The run's fonts folder
  holds the 14 names as `.tpc` and the other 4 as `.tga`.
- Original Font, which has no Windows-1250 letters of its own and so leaves the game's
  fonts, shows the translation's fonts as before.
- Modded Font shows the translation's fonts as before.

`Test-FontTpc` (quick group) checks the conversion against four HD atlases with their
Windows-1250 TXIs and a coloured one, stored both ways up. Not seen in play: a change of
text size while such a `.tpc` is in use, which makes the font again by the same code.

The game lists a folder once, when it is given one (`RegisterFolder`), so the names in
KMRP's fonts folder are fixed then (`fontListed`): a change of style later only changes
what each name links to. So a name left to `Override` at the start (Modded Font with a
`.tpc` there) stays with it until the next start, under any choice.

**An Override font larger than it is drawn is fitted like KMRP's own** (`OverrideFontFitted`
in [K1RuntimeAssets.cpp](../src/controller-native/K1RuntimeAssets.cpp)). An uncompressed
32-bit `.tga` whose `.txi` `fontheight` is above the drawn size is read and fitted to it
(`FitAtlas`, `FontTxiAtHeight`, `texturewidth` set to the fitted width; since 2026-12-08
`KmrpAtlasAtSize::Build`, every glyph on whole pixels, section 3) into
`fonts\ovr-<name>-<id>-<size>` in the cache (`ovrw-` since 2026-12-08). `<id>` is FNV-1a over both files' sizes and
last-write times, so a changed file is a new copy and an unchanged one is made once. The
mod's files are only read; one shown as it is is copied, not hard-linked, as a link's
attributes are the file's. A change of text size on the page fits them again, as HD Font's
are (`FitFonts`). Why: the KMRP Font Converter writes six-times atlases, 2 to 3 times larger
than they are drawn at 1080 and 1440 lines, with `mipmap 0`, and all seventeen are 273 MB
uncompressed in a 32-bit game; until this the game loaded them whole and shrank them at every
draw.

**Tested:** `Test-OverrideFontMetrics.py` runs the fitting and the listing on the real code
(1024 to 410 texels at a factor of 0.4, coverage kept to 0.2%, UV lines unchanged, made once,
the mod's files unchanged, each case left to `Override` refused, the pairs KMRP can show, a
new set number for a changed file). `Test-TextOptions.py` checks the row on half of its 70
layouts (third, under HD Font, the previews under it, the pad round the three) and the saved
choice: chosen by itself for a new set, kept across starts once another is saved, chosen
again for another set, read as HD Font with none. `ApplyTextPreferences` itself needs the art
pack and is not run by a test. **Not seen in the game.**

The loaded native metrics of the rest can still follow the size preference: the early `0x00422CC1` callback receives the
texture in EDI after loose/embedded metadata parsing and before first layout.
It scales CAurFontInfo fields +0x04 through +0x14, then assigns exact target
fontheight to make repeated notification idempotent. It preserves UVs, pointers,
glyph texture bytes and source files; null/unknown/invalid cases return unchanged.
See the earlier timing reference for the complete hook proof and guards.

## 4. Saved preferences and limits

The game executable's directory determines `swkotor.ini`; preferences are separate
from the patch's install options:

```ini
[KMRP Text]
Size=50
MenuSize=50
BodySize=50
SmallSize=50
HudSize=50
LinkSizes=1
FontStyle=1
OriginalFont=1
```

`FontStyle=1` selects HD Font and `2` Original Font. Since 2026-10-31 `0`, the old HD font,
and any other value read as HD Font (`Style`, K1TextOptionsPolicy.h), and the legacy
`OriginalFont` is always written `1`. Before: `FontStyle=0` selected (Old) HD, `1` (New) Original HD, and `2` Original. Until
2026-10-18, `1` was Original Sharpened and `0` was called New HD; the numbers were
kept, so a saved choice keeps its slot. If `FontStyle` is missing, the legacy
`OriginalFont=0` maps to Old HD, and any other value, or no key, to HD Original. The
legacy key is still written (`0` for Old HD, `1` otherwise). Missing settings use
50% and HD Original; invalid style IDs use HD Original. (Until 2026-10-18 the default
was New HD. The page is new in 1.6, so no released version has saved a style.) `Size` is retained for older builds. Missing group keys inherit it. The four
group keys are clamped to 25..100 without five-point rounding. `LinkSizes` defaults
to 1; when loading linked settings, all groups match MenuSize. During the session,
re-linking matches the most recently changed group. Its anchor is not persisted. Save uses the Windows profile API
after applying a change. A failed save leaves the session updated and displays a
writability message. A failed style application restores the old selection.
These paths are implemented; real INI-permission failure presentation is untested.

Large text is allowed within the fixed native screen geometry. The source does
not promise that every label, list, translated string or modded skin fits at
100%. Each preview demonstrates only one representative font. English captions are
literal source strings, not new talk-table localization entries. Changes to
Override during a running session are outside the existing resource-listing
contract; see the runtime resource implementation.

## 5. Verification and rejected alternatives

The current implementation's integration checks report:

| Check | Coverage and result | What it does not establish |
| --- | --- | --- |
| `Test-TextOptions.py` + production-source native mock harness | 70 fixtures: 66 generated Graphics layouts plus four transformed layouts; cloned geometry/focus, IDs, navigation links, 20 controls, default captions, independent/linked changes, all 76 percentage positions, precise saved values, actions, style failure rollback, held-confirm reopen guard and cleanup pass | Native engine ABI execution, rendering, real controller navigation or arbitrary skins. The slider table swap: the harness has no engine table to copy, so the call is compiled out under `KMRP_TEXT_OPTIONS_TEST` |
| `Test-HudOptions.py` (the shared drag, `DragValue` in `K1SliderGrip.h`) | Maxima 75, 100 and 10, every travel from twice the maximum to 3000 px: both ends, every step, and the value of every drawn thumb position given back. Passed 2026-10-18 | The engine calls in the replaced entries; a drag on this page in the game |
| Previous default metrics comparison | All 1,188 heights (66 sizes x 18 fonts) equal the historical archive values | Visual identity of every string/layout |
| Original atlas comparison | Alpha pixels of 16 non-repaired resources exactly match the local upstream comparison fixture | RGB equality, the two intentionally repaired metadata grids, or runtime appearance |
| `Test-OverrideFontMetrics.py` | 11,880 original/translation-font cases, including 2,376 mixed-group cases; first use, reload, round trip, no compounded scaling, UV/pointer/texture preservation and invalid guards pass | New page execution in the game |
| `Test-NativeAssetsBank.py` | Current bank log: all 3,158 objects decompress to their keys; six sample sets reproduce 4,835 omitted files exactly; all checks pass | Every omitted file regenerated for all 66 sizes unless run with `--all` |

The inspected fixture files contain 70 GUI rows and 1,188 metric rows; the bank
identity/counts above were independently read from the built file. Test assertions
are reproducible from the scripts below. The limited live observations and
failures are recorded in the corrections below. Mocked native calls are not a
substitute for a game screenshot or mouse/keyboard/controller play-test.

Deliberately rejected approaches are a fixed-resolution replacement Graphics GUI,
a per-resolution atlas bank for this feature, and runtime font rasterization.
The implemented page inherits native templates and geometry; the bank shares art
and adjusts native metrics. Moving Override scaling to a later GUI frame was
previously rejected because first layout could cache old line breaks before the
metrics changed; the early loader hook fixes that timing.

### Correction: opening-page crash, 2026-10-17

The first separate-game play-test crashed while opening Text Size and Font.
Windows event 1000 and the saved minidump identify an access violation reading
address `0x24` at VA `0x0045A321`: the line breaker had a null font-info pointer
in EDI. The stack contains `SetBaseFont` returning at `0x00415DE7`, KMRP's
`MakeScreen` call at module RVA `0x26F57`, and the requested name
`fnt_d16x16bb`. The loaded KMRP module for that crash was SHA-256
`69894bc4cb31c50e46dffdb22960d1b2a2bcfe229b24b3ede627e5527e92b36f`.

The preview incorrectly supplied `fnt_d16x16b` as a **base** font name.
`SetBaseFont` calls `ResetFont`, which asks `GetUpdatedFontName` to append the
native resolution/font-option suffix. The resulting atlas did not exist. This
was a preview-name bug before slider/style interaction; it is not evidence of a
fault in dynamic scaling. The correction supplies `fnt_d16x16` and lets the
engine choose a valid variant.

| Measured native site | VA | FILE | Observation |
| --- | --- | --- | --- |
| SetBaseFont | 0x00415DD0 | 0x00015DD0 | Saves the supplied base, then calls ResetFont at 0x00415DE2 |
| ResetFont suffix selection | 0x00415D85 | 0x00015D85 | Calls GetUpdatedFontName with a copy of the base |
| Normal large-width suffix | 0x0040B3D8 | 0x0000B3D8 | Writes `b` after the supplied name, then a null byte |
| Font-info dereference | 0x0045A321 | 0x0005A321 | Reads `[edi+0x24]`; crash dump EDI was zero |

The previous mock's SetBaseFont was a no-op and could not catch this error.
Its replacement checks the unsuffixed argument on both page creations in all
70 fixtures and models both suffix outcomes. The new assertion failed against
the crashing source and passes with the correction. This is regression coverage
for the measured cause, not a replacement for repeating the real page test.
The corrected build was installed only to the separate test copy. The user then
confirmed the page opens. Read-only process inspection found a live custom panel
with eight controls, slider index 5 of maximum 15 (50%), and valid
`fnt_d16x16b` font info at 24 pixels. The installed module for this retest is
SHA-256 `9c3e64accf5a3377e27daac07eb9ac73f59e14c0e45f8ee27bf90a64f048e49f`.
This verifies opening and initial native state; slider/style interaction and
rendered appearance remain pending.

### Correction: toggle and Default blocked by their own press

After the preview correction, the user reported that size changes work, while
font toggle and Default do not. The guard was resetting `releasedFrames` to zero
on every held confirm, including a subsequent button press. `Toggle`, `Defaults`
and `Back` then rejected that press because `Armed()` was false.

The guard now latches after the opening press has ended and two released GUI
frames have been observed. Subsequent presses may run their callbacks while
held. Opening/destruction resets the counter, preserving protection against
click-through and reopening from held confirm. Native B still closes directly.
The new regression models held opening confirm, release, and fresh held presses:
it fails on the previous source at the toggle assertion and passes on the
corrected source across all 70 fixtures, including Default and held-close
reopen checks. The earlier mock tests invoked button callbacks while confirm
was released, so they did not cover this sequence. The corrected module, SHA-256
`b28ef093e980e355524f4fdca718e071591ab028c5f380ab287adde81bd82bec`,
was installed only to the separate test copy. Real button retest is pending.

### Correction: solid glyph rectangles after changing style

The next separate-game check reached the font-toggle callback (`OriginalFont=1`
and size 70 were saved), but the user screenshot showed solid colored rectangles
in place of glyphs. Read-only inspection of all three loaded font objects found
valid metrics (33.6 pixels, matching 24 * 70 / 50) and decoded CPU images, but no
GPU texture array or primary GL ID. Field +0xE8 also contained `0xFFFFFFFF`,
but that value alone is not evidence of a missing GPU texture (see correction below).
The failing module was SHA-256
`b28ef093e980e355524f4fdca718e071591ab028c5f380ab287adde81bd82bec`.

| Observed member, relative to each native texture | Value after failed switch | Meaning established from native disassembly |
| --- | --- | --- |
| +0x44 | Non-null CPU image pointer | ConstructImage decoded pixels |
| +0xE0 | 1 | CPU image constructed |
| +0x40 | null | No allocated GL texture-ID array |
| +0x58 | 0 | No primary GL texture ID |
| +0xE8 | 0xFFFFFFFF | Meaning not established; working font objects also have this value |

Correction to the initial live reading: +0xE8 was initially described as a
last-bound GL ID. A later running-game snapshot found valid non-null +0x40 arrays
and +0x58 IDs 35/29/28 while +0xE8 remained `0xFFFFFFFF`. That interpretation
was unsupported and is rejected. The failed upload is established by the missing
+0x40 arrays and zero +0x58 IDs, not by +0xE8. The mock now checks those measured
GPU fields only.

The previous reload stopped at `ConstructImage`. That method constructs CPU
pixels; it does not complete the GPU upload. The correction enqueues each loaded,
recognized GUI font into the engine's ordinary refresh queue, then drains it once
before reflow. Size-only changes still reload only metrics.

| Native operation | VA | FILE | Use / measured call chain |
| --- | --- | --- | --- |
| Refresh-list append | 0x0046BD10 | 0x0006BD10 | Thiscall on the list at VA 0x007A4770 with the texture argument; same idiom as native texture creation |
| AurTextureBuildAndStoreAll | 0x004217F0 | 0x000217F0 | Cdecl, no arguments; drains the list, updates texture-ID registry and maximum ID |
| BuildAndStoreTexture | 0x004216A0 | 0x000216A0 | Called for each queued texture; constructs CPU pixels if needed |
| Store image | 0x00420970 | 0x00020970 | Called from 0x004216EC; allocates IDs and uploads the image |

The texture registry may also contain non-font metadata at +0x38 (observed for
`NormCubeMap`), so the reload now filters the 18 canonical GUI font resource names
through the runtime asset module's existing name list. It no longer treats every
non-null metadata pointer as a font.

The extended native mock distinguishes CPU decode from GPU upload, invalidates
IDs on reset, and requires a valid texture after style switch. It fails on the
previous source and passes all 70 fixtures with the queued build. A non-font
metadata fixture verifies it is excluded. The early-metric regression still
passes all 9,504 original/translation cases. Corrected GPU upload in the running
game remains pending its separate retest.

### Correction: the Options description's lines overlapped (packed atlases, 2026-12-06)

The first version of the atlas packing (section 3) passed every file test and still broke
the game's text spacing. It was seen in the KPM test game
(`build/party-roster-kpm-check/game`) at 3440x1440, Windows-1252, 100% text, with module
SHA-256 `ce39123c56bca13fe2819feeb768a0301a31aadf4c48d87b02502516d582bb32`, never
committed or released.

**Where.** Main menu, Options: the box on the right (`LB_DESC` in `optionsmain.gui`, at
1780,280, 1386 by 850 at this size), which lists what the highlighted button holds. For
Gameplay that is eight lines: Combat Difficulty, Auto Level Up, Mouse Look, Autosave,
Reverse Mini-Game Y Axis, Combat Movement, Mouse Settings, Key Mapping.

**What.** The eight lines stood 16 px apart instead of 32, each laid half over the next.
The letters were the same size and shape. The same build without packing (commit
`741f372`, the same art pack, module `c3ec84953226bc55ae184e52fd5e6f9e41db517748930eb72b20fc1d9beee9b1`)
showed them 32 px apart. Both screenshots were taken the same way after the font cache was
emptied, so each build fitted its own fonts.

**Which font.** `optionsmain.gui` names fnt_d16x16 for the box's rows, but the letters
drawn are fnt_d16x16b's, the descriptions font: on screen, from the C of "Combat" to the o
is 20 px against a 32 px line, 0.625; in the fitted TXIs the C's width over the line step
is 0.632 in fnt_d16x16b and 0.684 in fnt_d16x16. Why the box draws fnt_d16x16b and not the
font its file names was not looked into.

**Why.** The engine's text Draw (`0x0045A850`) moves from one line to the next by the
line's first character's `(upper left v - lower right v) x texturewidth`, times the
string's scale and 100 (`0x0045AA88` to `0x0045AAA8`). It never takes the texture's height
or `fontheight` for this, so it assumes an atlas as tall as `texturewidth` says it is wide.
The first packing chose the smallest atlas whose sides were each the old side over a power
of two, and so could be oblong. It made fnt_d16x16b half as wide as tall at every fitted
size, halved `texturewidth` so the widths stayed, and left the v spans as they were, which
halved the step: 32 to 16 px on screen. At the smallest size in KMRP's cache from that run,
for example, 287 by 287 became 144 by 288, `texturewidth` 2.87 became 1.435, and the step
15.98 became 7.99 (at scale 1), read from the fitted files. Of the 18 fonts, 8 went twice as
wide as tall, which doubles the step (fnt_d16x16: 15.98 to 31.95), and 3 twice as tall,
which halves it. Only the Options screen was looked at before the fix.

**How the file tests missed it.** `Test-AtlasCompact.py` checked pixels, gaps and widths,
because `reverse-engineering/font-atlases.md` (format fact 2) said the engine reads
`texturewidth` only for widths. That was wrong, and fact 2 now records the step.

**The fix.** The packed atlas is always a square (`K1AtlasCompact.h`), so every span,
across or down, grows by the same factor that `texturewidth` shrinks by, and both the
widths and the step stay. `Test-AtlasCompact.py` now checks every glyph's line step at
every size besides its width (the most any moves: 0.00021 px). With the fixed module
(SHA-256 `e14efb04a5fc63831fc1825356bda550c9083a611d56ead6cbbc96f876dc9035`), seen in the
same test game the same day, the eight lines stand on the same rows as without packing
(286 to 535, 32 px apart, none moved) and their letters' edges within 1 px; on the main
menu the same. Some centred captions stand 1 px higher (the Gameplay button, the Options
title, two main menu buttons); probably the caption centring, which reads the letters' ink
from the atlas at texel resolution, but not measured. The squares also take less memory
than the oblong version did, 110 to 115 MB at the bake size by code page against 136 MB,
because their sides are any multiple of 4, not only the old side over a power of two.

**Not checked.** Other screens and lists, other code pages, other text sizes and
resolutions, the Mac.

### Correction: letters off their line, lines past their row (2026-12-08)

**What was seen.** The maintainer, from 800x600 captures of the conversation reply list
taken for issue 131: letters not on one horizontal line, the space between them uneven,
"not the case in the HD font in 1.6"; and reply lines cut off at the row's right edge
("who woul", "wh"), which KMRP had been thought to prevent.

**Why.** Both came from fitting the whole atlas (`FitAtlas`, section 3). The font builder's
rows are 100 px apart (96 px cells, a 4 px gap), so scaled by 1/6 at 800x600 they began
16.667 texels apart, each a third of a texel off the last.

* *Off the line.* Each glyph is drawn from its own corner in the atlas, so corners a
  different fraction of a texel off land a pixel apart: e one pixel below n, their rows at
  66.667 and 83.333 texels. KMRP 1.6.0 had every lower-case letter in one row of the atlas,
  so they shared one fraction; the packing of 2026-12-06 spread them over several rows.
* *Past the row.* A glyph's width came out a fraction (8.408 px for fnt_d16x16b's a). The
  line breaker (`0x0045A2F0`) adds each width truncated to a whole pixel,
  `trunc((u span x texturewidth + spacingR) x scale x 100 + 0.25)` (`0x0045A552` to
  `0x0045A56D`), but Draw (`0x0045A850`) advances the pen by the untruncated float
  (`0x0045AF6F`). So the breaker filled lines the draw made wider: 694, 700 and 712 px in
  a 688 px reply row, cut at the row's edge. KMRP 1.5 baked every size on whole pixels, so
  neither fault showed then.

**The fix.** Every glyph on whole pixels (section 3, "Since 2026-12-08"), so the breaker's
truncation takes nothing away and every corner is a whole texel.

**Checked.** `Test-AtlasAtSize.py` (quick group) makes 1,053 atlases (17 fonts in six code
pages at nine scales, fnt_galahad14, and Original Font's 18 at seven scales from 0.84 to
2.53 times) through the module's own code and holds each to a
power-of-two square, whole-texel corners, whole widths (within 0.00003 px measured; within
half a pixel of the exact width), whole `spacingR`, one cell height (rounded up), no
touching cells, the ink's mass within 3% and its middle where it was; it first proves that
the whole-atlas fit fails the width and corner checks. In the test game at 800x600 with a
Russian `dialog.tlk` (module SHA-256
`254377F41BB294F9A09AC719AE372946A43722ADD7532E66736E6F5628BC1FF8`): a five-line reply
fixture wraps inside its rows, "would", "who" and "from" whole and on the next line where
they do not fit, the lines' ink ending at x 736, 746, 725, 681 and 410 against the row's
edge at 751; the first line's letters all stand on row 512 (one descender at 514), where
before e and n stood a row apart; the character creation screen draws Cyrillic sharp.
At 3440x1440 (module `95A0AFF0D1FD70D9172C160F098F54A5EF9BC51E47C4BF6FEC31DA1DC55BDBEB`):
the replies wrap inside the row, the longest line's ink ending at x 3248; round letters (O,
e, o, s) end a pixel row below n, l and H, as they do in the HD atlas itself (2 texels
lower at the bake size, the typeface's overshoot).

**Original Font, the same day.** It had the same fault: modelled from its TXIs, a
100-character line drawn up to 47 px wider than the breaker measured at 1080 lines and 34 px
at 600 (under 6 px at 1440); seen at 800x600, "woul" and "wh" cut at the row's edge. Its
cells are now made the same way (above). Seen with the English `dialog.tlk`: at 800x600 the
fixture wraps whole words inside the row, ink ending at x 736, 747 and 725 against 751; at
3440x1440 the letters are as sharp as the card drew the enlarged atlas. Growing by linear
blending was tried first and rejected: seen at 3440x1440 it blurred the letters, and it
lost up to 12% of the ink of a letter touching its cell's side (Test-AtlasAtSize). With
area averaging t, u, s and a end a pixel row below n at 3440x1440: the game's atlas gives
them a faint row (alpha 67 of 255) under the line that n does not have, which the card's
sharper sampling dropped.

**Not checked.** Other screens and text sizes in game, the Mac (handoff item 187). Found
while looking and left as it was: in fonts 1.1, Cyrillic Л is drawn wider and у with a
wider right side than the original font's.

### Three mutually exclusive native font choices

At the user's request, the cycling button is replaced with three native round
options rows. From top to bottom: Original Font, Original Sharpened Font, New HD
Font. Their column, width, row height and starting position come from the live
resolution button; the gap is `max(2, rowHeight / 3)`. Help starts below the rows.

Each row uses the current Graphics `CB_SHADOWS` template and the native options
checkbox constructor. Its automatic toggle event is set to -1, so clicking the
selected row cannot clear it. Callbacks explicitly choose a style and the group
sets exactly one selected flag. Native up/down navigation joins all three rows
to the slider and Defaults/Back. Default still selects 50% and New HD.

| Native operation / member | VA or offset | FILE, where applicable | Measured contract |
| --- | --- | --- | --- |
| Options checkbox constructor | 0x006E00D0 | 0x002E00D0 | Calls toggle constructor then assigns vtable 0x00758258 |
| Options checkbox object | size 0x2B4 | N/A | Address database size; constructor chain and native member offsets corroborate |
| SetSelected | 0x00685540 | 0x00285540 | Thiscall, 4-byte argument; changes bit 0 of control +0x1C8 |
| Automatic toggle event | control +0x1C4 | N/A | HandleInputEvent at 0x0041ADBD compares this to the incoming event before flipping bit 0 |

The 70 native mock fixtures cover all three choices, re-selecting the current
choice without reload, exactly-one selection, row geometry, Default, rollback,
held presses and legacy/new preference round trips. Pixel comparison against the
supplied game pack verifies all 18 Original Font RGBA atlases at their original
dimensions. The shared bank now contains all three styles without resolution
copies; font sizing still changes native metrics only. Both original-art styles
retain the guarded two-resource metadata repair described above.

The three-choice module installed to the separate test copy is SHA-256
`d67d8f3e98257245ebbd7207b687006947e2ecd2064cd74a7165cd00096593a6`.
Its real selection/rendering check is pending. The earlier two-style build's
Default was reported working by the user; that does not establish this new
selector's runtime behavior.

### HD Original replaces Original Sharpened, as the default, 2026-10-18

At the maintainer's direction the second choice is now **(New) Original HD Font**,
the default, and New HD is **(Old) HD Font**; Original Font is unchanged. The
labels are the maintainer's wording. HD Original is the original fonts redrawn from
vector faces at their measured sizes, spacing and weight
([HD original font](hd-original-font.md)); Original Sharpened was the original
atlases enlarged, which stays soft at large sizes. The style numbers in
`swkotor.ini` were kept (section 4). "(New) Original HD Font" is 22 characters, one
fewer than "Original Sharpened Font", which the same row held.

The native mock harness now starts each fixture at HD Original, checks both new
captions, and selects Old HD where it used to select HD Original, so each click it
makes still changes the style (selecting the current style rebuilds nothing). It
also checks the migration of `OriginalFont=0`, `OriginalFont=1` and no key.
`Test-TextOptions.py` checks that all 18 HD Original fonts keep the original's
glyph count, cell height, baseline and every ASCII cell width at six times, in
place of its comparison of the sharpened atlases with the upstream script's.
`Test-NativeAssetsBank.py` checks the three named sets. Rendering in game, and the
row's fit at 100% text, were not yet checked.

### Four grouped sliders: separate-game check, 2026-10-17

The user reported that fine adjustments and turning Link Text Sizes off and on
work, then left the page open. Read-only process inspection at 1920x1080 found
20 controls, four sliders each at index25/maximum75 (50%), Link selected, and
exactly one font option selected (New HD). Four representative font objects were
loaded: `fnt_console`, `dialogfont16x16b`, `dialogfont10x10b`, `fnt_d16x16b`.
Each had 24-pixel metrics, non-null GPU arrays at +0x40 and nonzero GL IDs at +0x58.
This snapshot establishes current live state; the reported interactions are user
observations, not a captured transition trace or a controller test.

The installer rebuilt from this source is 129,066,496 bytes, SHA-256
`a02bc9f611cbc0f4f1a2cd5ae112bf8340bff397372dba3e2887ed878984d79f`.
The final `Test-InstallerPatch.ps1` run passed install, option preservation,
High FPS and restore cases. The core package's DLL was read back and equals the
installed test DLL. This proves packaging identity, not additional game behavior.

The single-file test module is 111,874,560 bytes, SHA-256
`f0dc43b4e06b9295eeb4ee959e859d8a016a80708f968a7b3477087f3c59f319`.
The prior `d67d8f3e...` module was copied aside before replacement. The separate
game executable was unchanged. This was installed only into the isolated test
copy, not the Steam installation. Tests of switching all three styles, other
resolutions/skins and translations in game remain separate checks.

## 6. What is deliberately not changed

The settings page adds no executable on-disk writes, hook sites, `.gui` resource,
installer resolution choice, or dependency on the controller patch. It retains
the actual previous font size at 50%. Override font files and glyph resources
remain owned by the player/mod that supplied them. Native engine control
construction, events, focus and wrapping remain the mechanisms used by this page;
since 2026-10-18 the sliders' mouse drag is KMRP's, and their keys and pad stepping
stay native. Sliders on other pages (brightness, sensitivity, volumes) keep the
native drag.
Other scaling subsystems and macOS behavior are outside this implementation.

## 7. Verifying by hand

From the repository root with the documented Python dependencies and MSVC x86
build environment, build resources/module through the normal project workflow,
then run:

```powershell
python testing/regression/Test-TextOptions.py
python testing/regression/Test-HudOptions.py
python testing/regression/Test-OverrideFontMetrics.py
python testing/regression/Test-NativeAssetsBank.py
python .github/scripts/check_links.py
```

`Test-TextOptions.py` also compares every HD Original TXI with its original's
(glyph count, cell height, baseline, ASCII cell widths at six times); a font rebuilt
with different rules fails there. (Until 2026-10-18 it compared the sharpened
atlases with a local upstream fixture, and passed with zero comparisons when the
fixture was absent.) The native bank test defaults to six sample sets; use `--all`
for all-set reconstruction.
These tests build ignored test artifacts and do not install or launch the game.

For clean-byte verification, check the executable length/hash above, read each
ABI sample at its FILE offset, and disassemble the loader span
FILE `0x22AF0..0x22CDB`. Confirm the seven guarded bytes at FILE `0x22CC1`, texture
ownership in EDI, and replay before return. Read the bank's little-endian counts
at offset 8 (67 groups, 3,158 objects for the identified artifact) and hash the
entire bank. Inspect common-group `kmrfog`/`kmrfho` names (and `kmrfhd` before 2026-12-06) and absence of original
font names in every resolution group; the bank regression checks that contract.

The remaining manual check requires an explicitly installed test build: open
Graphics Options, inspect the new entry and page, use all four sliders, turn Link Text Sizes off and on, and use all three styles,
restore defaults, reopen, reload resolution, and restart to check persistence.
Check that a fresh `swkotor.ini` starts on (New) Original HD Font, and that its
row's caption fits at 100% text.
Repeat with mouse/keyboard and controller, held confirm through close, modified
Graphics skins and representative Override fonts. Capture screenshots at named
resolutions and record the module/bank hashes. Until those observations exist,
live rendering and universal GUI/controller claims remain unverified.
