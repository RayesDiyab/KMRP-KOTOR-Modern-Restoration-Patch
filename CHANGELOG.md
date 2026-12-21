# Changelog

> **Documentation standard.** This document follows
> [`docs/documentation-standard.md`](docs/documentation-standard.md). Read it before editing
> this file, and check the result still meets it — measured claims only, every
> site tabulated, rejected alternatives and corrections kept visible, and
> anything untested labelled as untested.


All notable changes to KMRP are recorded here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

> **On the entries below.** This project was not git-tagged during its first
> week, so the versions here are reconstructed from the `PatchVersion` constant
> in `src/patcher/KmrpPatcher.cs` and the commit that introduced each
> one. **Dates are the date that constant changed, not a release date.** Where a
> version's gold snapshot is recorded in the build script it is named; for
> 2.0.0–2.5.0 the build script's default still pointed at an older snapshot than
> the documentation describes, so no gold snapshot is claimed for those. Going
> forward, tag releases so this stops being reconstruction. **2.10.0 is where
> that starts:** it is the first tagged version. The entries below it, 2.7.0 back
> to 2.0.0, are reconstructed; it and everything above it are not. (Until
> 2026-09-24 this said "every entry above it is reconstructed". Newest entries
> are at the top, so that had the direction backwards.)
>
> **Public names.** 2.10.0 is **KMRP 1.0**, and [1.5.0] is **KMRP 1.5**, released
> on 2026-10-09 for Windows and for macOS; [1.5.1] is its hotfix of 2026-10-12, for
> Windows and Linux with Proton; [1.6.0] is **KMRP 1.6**, released on 2026-11-13 for
> Windows, Linux (a native AppImage, and the Windows installer under Proton) and
> macOS. The headings up to 2.10.0 keep the
> internal `PatchVersion` numbers, because the 2.0.0 hash record uses them; from
> 1.5.0 on a heading is the public version, which is what the installer reports. The 1.0 release is tagged `v1.0.0` since 2026-09-25,
> on the same commit. Until then its tag was `v2.10.0`, which remains as a
> plain tag; it moved because the installer's update check reads release tags
> as versions (see [1.5.0]). (Until that day this note also gave the tag
> as a reason to keep the internal numbers.)

## Everything the patch changes in the executable

The version entries below are a running record of *changes*, so they describe
each fix at the moment it landed and never in one place. This section is the
other view: **the complete set of differences between an unmodified
`swkotor.exe` and a patched one, in plain language**, so it can be read without
knowing the project's history.

It is kept honest by
[`reverse-engineering/binary-inventory.md`](reverse-engineering/binary-inventory.md),
which lists every byte position the installer changes -- the 721 where gold
differs from the clean executable and the 21 more it writes over values gold
leaves vanilla -- and refuses to pass if any run of them has no technical
write-up. If something appears there and not here, this section is out of date.

*Updated 2026-10-09:* with the two rows at the top of the table below, the installer
(`7FF9DAE4…`) changes **833** byte positions, measured at 66 resolutions; the figures in
the next paragraph are the measurement of 2026-09-24 and are kept as they were written.

**The size of it.** KMRP's installer changes 742 byte positions inside the
original 4,042,752-byte executable, at one resolution or another — 0.018% — and
appends eleven new 4KB sections holding the code and data the original has no
room for, so every patched executable is 4,087,808 bytes. Nothing else in the
file moves. Measured on 2026-09-24 by running the installer (`ECA3DE4B…`) at all
48 resolutions.

**Where they are made.** Until 2026-09-29 the installer wrote them into
`swkotor.exe`. Since then it writes none of them to the file: the same bytes are
applied in memory each time the game starts, by KMRP's module under KOTOR Patch
Manager's runtime, from `kmrp-kpm.dat`, with the eleven sections at an address
of the module's choosing and every reference to them moved to match
([docs/kpm-edition.md](docs/kpm-edition.md)). On the editable build the file
gets only the large-address flag; Steam's is not changed at all. The table
below is unchanged: it describes the game that runs. `--apply` still writes the
whole patched image to a new file, and it is what the in-memory result is proved
against.

*Corrected 2026-09-24:* this section said 702 positions and ten sections, the
count before gold v24 added the movie aspect fit, and before the installer's
own output rather than gold was counted. It also lacked five of the rows below:
the movie aspect fit, the list gutter, the blank first line, the HUD minimap's
zoom and fog, and two of the resolution fields.

| What you see in game | What changes in the executable |
| --- | --- |
| A long message in a popup makes a wide box at a high resolution, not a tall, narrow one | The popup's widening loop adds 40 per pass as a signed byte. Its 27 bytes at `0x006256FC` are rewritten with one 32-bit step that follows the screen's height |
| A shop's stack counts sit in their icons' lower right corner, as the inventory's do | The store row's count label (49 bytes at `0x006C2704`) is rewritten by the inventory's rule: its width and height follow the screen, and its top is the icon less its height |
| **Text is legible at modern resolutions** instead of tiny. | Text size is carried on the font atlases' own metrics rather than scaled at runtime, because scaling it at runtime changed the size one frame *after* the engine had already measured and centred the text, which visibly shifted the first screen of each session. The executable keeps a scale constant for list rows, which are built after nothing has measured them and so have no such ordering problem. |
| **List rows grow with the text**, so save/load and dialogue entries stop overlapping. | A hook rewrites each row's height as the row is constructed. Rows never shrink below vanilla, so short screens are untouched. |
| **Inventory, Abilities and Store rows and icons are sized to match.** | Three separate hardcoded 56s decide the icon box, the text offset and the row height, none of them reachable from any `.gui` file. That is why editing the interface files alone never moved them. |
| **Item stack counts are visible again.** | Two guards blanked any string of one or two characters that did not fit its box, and the enlarged font made the fixed 21px stack label too narrow to pass them, so two-digit counts silently vanished. Both guards are removed, together with a fix to the line-breaking loop that they were the only thing protecting against. |
| **The game no longer crashes** on items with long descriptions. | The line-breaker's only guard compared against the start of the whole string rather than the start of the current line, so a line that could not break looped until memory ran out. |
| **Lists keep their gaps where they belong.** | Each list's `PADDING` byte did six jobs at once -- left and right inset, the first row's top, the row pitch and two fit tests -- so a gutter beside the text also spread the rows apart and pushed the list down. It is now a horizontal gutter only, on the scrollbar's side, in both of the engine's list-rect builders. |
| **Descriptions no longer open with a blank line.** | The game builds a description by prefixing a newline to each property line, so an item whose description starts with properties began with an empty line. Leading newlines are stripped as the text is set. |
| **Dialogue gets proper letterboxing** at any aspect ratio. | The bars are derived from screen height rather than assumed. |
| **The area map fills its frame**, at every resolution. | The map picture is drawn on its own canvas, separate from both the window and the marker overlay, and sized so its content fits the frame; the `LBL_Map` control crops whatever overhangs, as it always did. |
| **Fog of war covers the whole map** instead of stopping 242px short on the right. | The fog grid was stepped by a fixed constant while the map was drawn at a different width, so the last strip was never covered by any tile. Two instructions now read the live rectangle instead of that constant. |
| **Clicking a map marker hits the marker.** | The hit test recentred the map's canvas inside the window, but the control that positions it is placed by the overlay, and the canvas overhangs it. Clicks landed 141px to the right; eleven bytes were replaced with eleven, and it was measured live before and after. |
| **Map markers keep their size as the map grows**, and stay on their subject. | Note, party and player-arrow rectangles were built from the original hardcoded sizes while everything around them scaled. |
| **250 map notes point at the right place.** | Optional. A table keyed on each note's shipped world position substitutes a corrected one. It needs no hook of its own, because the code KMRP already redirects receives that position as its own argument. The corrections are Derslok's measurements, used with permission. |
| **The HUD minimap stays zoomed in on you**, however large it is drawn. | Vanilla sizes the minimap's map picture for a 120-pixel viewport, so an enlarged viewport showed a zoomed-out map. The picture is scaled by `viewport / 120` about the centre -- only when the viewport is square and the source is the map atlas, so nothing else that shares the draw is touched -- and the fog grid is scaled to match, or explored ground re-fogged as it left the middle. |
| **The HUD minimap is unaffected by the map work.** | The full map and the HUD minimap share one constructor. The minimap's call to it is wrapped, and the wrapper puts that one instance back to retail values — so the map screen can be resized without dragging the minimap with it. |
| **The process can use more than 2 GB of virtual address space on 64-bit Windows.** | The PE header's standard `IMAGE_FILE_LARGE_ADDRESS_AWARE` bit is enabled. No allocator or code path is changed. |
| **Full-screen movies stay in the selected display mode.** | KOTOR has two independent 640x480 mode pairs around Bink playback even though the renderer itself scales from the live client rectangle. Both pairs are rewritten per resolution, avoiding the forced legacy-mode transition. |
| **Movies keep their shape** instead of being cropped. | Retail scaled every movie by the screen width alone, so a 640x480 logo became 3440x2580 on a 3440x1440 screen and lost 1140 rows. The scale is now the smaller of the width and height ratios, in a small appended routine. The bars this leaves beside a narrow movie are painted black by KMRP's runtime, which installs on every patch since 2026-09-28; until then it came only with the optional controller component, and without it they showed whatever was on screen. |
| **Tutorial and confirmation popups fit their text** instead of clipping it. | The shared popup sizes itself from constants that never accounted for larger text. |
| **Interface elements sit where they should** at your resolution, not at 640x480. | Two shared helpers recentre almost every non-HUD screen using the resolution the interface was designed for. The patcher writes your actual resolution into them at install time, which is also why the reference build in this repository has one author's monitor baked in and the shipped executable never does. Two more width and height pairs get the same treatment: a centring subtraction that assumed 640 pixels, and a mode comparison against 800x600. |
| **The correct interface artwork is chosen for your screen.** | A chain of width comparisons picks a resource set; the first is redirected to your width and the later ones are disabled so they cannot win instead. |
| **Nothing else.** | The remaining changes are the PE header's own bookkeeping — the section count, the code and image sizes, a zeroed checksum, and the eleven new section headers. One casualty is worth naming: a leftover `Hellspawn Reborn` signature string sitting in the header's unused padding is overwritten by the fifth section header. Nothing reads it. |

**What is *not* changed in the executable**, though the patch installs it:
interface layout files, font atlases and icon artwork all ship as ordinary
`Override` files, and the bundled *K1 Modern Driver Compatibility* patches its
own process in memory at startup without writing to `swkotor.exe` at all.
KMRP's runtime is the same: its hooks are applied in memory from
`patch_config.toml`. It installs on every patch and always carries three memory
fixes from the KOTOR Patch Manager project, the movie bars, mouse confinement
and the status summary's layout, and since 2026-11-11 the filter that keeps input
on after the startup movies (no hook of its own: it is installed from the movie
bars' window hook, [movie-activation.md](reverse-engineering/movie-activation.md));
the controller's own hooks join them when
controller support is on. Since 2026-09-29 that runtime is KOTOR Patch
Manager's own, built from the submodule and loaded through KPM's `binkw32.dll`
proxy, and it applies the executable changes above as well.

## [Unreleased]

### Whole-pixel font heights at text sizes on Windows (issues 141, 147)

Windows port of the macOS fix for
[issue #141](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/issues/141),
and the candidate for
[issue #147](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/issues/147)
(verified in play on Linux/Proton Experimental at 2560x1440, Windows 4K not verified). `SizedAt`
in `src/controller-native/K1RuntimeAssets.cpp` calls the shared
`KmrpAtlasAtSize::SizedOnWholePixels` in `FontSizes` and
`KmrpFontMetricsLoadedK1`, as `macos/patches/kmrp-assets/fonts.cpp` does. The shared
`K1AtlasAtSize::Build` allows `1e-6 * cellHeight` for float rounding so an exact whole
height is not a texel more (4K 69%/70% fnt_d16x16b 67/68 -> 66/67); fractional cells
still round up. Updated `override_font_metrics_harness.cpp`,
`Test-OverrideFontMetrics.py`, `Test-AtlasAtSize.py`. Portable checks passed. Not built or run on
Windows. Seen working in play on Linux/Proton Experimental at 2560x1440. Windows 4K not verified.

### Letters' bottom row lost at text sizes between the whole ones (macOS)

Issue [#141](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/issues/141):
with Subtitles & Body above 50%, the dialogue's letters lost their bottom row of pixels. The
maintainer, at 60% on the Mac (2026-12-10): o, c, e and d flat at the foot, g's tail drawn
normally.

**Why.** A font's height at a text size was its 50% height times the size, a fraction: 22 px
times 1.2 is 26.4 for the subtitles' font at 60%. The atlas maker (`K1AtlasAtSize.h`) makes
every cell a whole number of texels high, rounded up (27), and the game's text draw
(`0x1001bcb04` on the Mac) maps a glyph's whole cell onto a quad `fontheight` high (26.4 px).
27 rows in 26.4 pixels lose one. Where it falls on a line's pixels decides which: on a letter
that stands on the line it was the foot; a descender went on below it.

| Size (subtitles' font) | Height before | Cell | Now |
| --- | --- | --- | --- |
| 50% | 22 | 22 | 22, as before |
| 55% | 24.2 | 25 | 24 |
| 60% | 26.4 | 27 | 26 |
| 100% | 44 | 44 | 44, as before |

**The fix.** A font's height at a text size is put on the nearest whole pixel as drawn
(`KmrpAtlasAtSize::SizedOnWholePixels` in `K1AtlasAtSize.h`), at both places it is worked
out: `FontSizes` and the metrics hook `KmrpFontMetricsLoaded`
(`macos/patches/kmrp-assets/fonts.cpp`, `SizedAt`), so the hook finds the cached font already
at it. Cell and quad are then the same height, one texel to one pixel. Text moves by at most
half a pixel from the size it had. The cache's font names hold the size, so new files are
made at the first start; the old ones stay unused.

**Tested** (2026-12-10, Steam game, 1512x982, Endar Spire's first conversation): at 60% the
cached TXI says `fontheight 0.260000` for the subtitles' font and `0.230000` for
`fnt_d16x16b`. The letter o had 14 rows of ink in the atlas and 13 on screen before, and
13 in both now. At 55% every letter of the first subtitle line is one row taller on
screen than before. At 60% the subtitles still break in two lines, and the replies and
the world are unchanged. Not looked at: other sizes, other screens, the menus' and HUD's
sizes, Original Font and an override's font, the credits.

**Windows** has the same sum in `K1RuntimeAssets.cpp` (`FontSizes`,
`KmrpFontMetricsLoadedK1`), not changed and not looked at in the game:
[item 27](docs/windows-changes-from-macos.md).

*Updated 2026-12-21:* ported to Windows and the shared cell-height rounding fixed (entry above).

### HD Font in Turkish translations that write ı as í

Reported on Deadly Stream on 2026-12-09 (colakson): with HD Font, a Turkish translation's
ç, ı, ğ and ş were other letters ("ÊKKKŽ" for "Çıkış" on the main menu, whose font
draws small letters as capitals). The maintainer
downloaded the translation (`Kotor_TR_Yama`: `dialog.tlk`, its own fonts in `Override`); it
was read, never run.

**Why.** The translation was made for the game's own fonts, which have no dotless i, so it
writes ı as í (0xED) and İ as Í (0xCD), and its fonts draw ı and İ there. Its other letters
are Windows-1254's. Of its 276,540 letters from 0x80 up, 113,893 are 0xED and none is 0xFD,
Windows-1254's ı. KMRP's code page reader (`tools/kmrp_codepage.py`, `K1CodePage.h`)
counted í as no Turkish letter, and every letter of that text is a Baltic one in
Windows-1257 (ç ğ ı ş read as ē š ķ ž), so it chose Windows-1257: 272,890 points against
Turkish's 30,322. HD Font then drew the Baltic letters.

**The fix.**

| Where | Before | Now |
| --- | --- | --- |
| `tools/kmrp_codepage.py` `EXPECTED[1254]`, and the table it writes into `src/controller-native/K1CodePage.h` | í and Í no Turkish letters | Turkish letters (`_TR_STAND_INS`). The translation scores 272,890 for Turkish and for Baltic alike, and Turkish comes first in `ORDER` |
| `tools/build_hd_original_atlases.py` `STAND_INS`, and the 17 TXIs in `assets/hd-original-fonts/cp1254` | places 0xED and 0xCD drew í and Í | they draw ı and İ, the cells of 0xFD and 0xDD; nothing else in any TXI or atlas changed |
| `tools/build_native_assets.py` `ASSETS_VERSION`, `build_native_runtime.cmd` | 12 | 13, so a build makes the art pack again |

Turkish has no í of its own, so a Turkish text in the standard code page draws as before.
Why a tie with Windows-1257 can only be Turkish: each Baltic language writes letters that
Windows-1254 reads as no Turkish letter, often (Lithuanian ą č ę ė į ų, Latvian č ģ ļ ņ,
Estonian ä õ), so a Baltic text scores below Windows-1257; and Turkish with ı in its own
place reads as ż in Windows-1257, no Baltic letter.

**Tested** (2026-12-09):

- `Test-CodePage.py`: a new sample, its Turkish sentences with ı as í and İ as Í, is read
  as Windows-1254 by the reference and by the module's copy; every other sample as before;
  each Windows-1254 TXI's places 0xED and 0xCD are those of 0xFD and 0xDD. With `--game`
  on the translation's folder, the module's copy reads its `dialog.tlk` as 1254.
- The translation's own lines, its bytes drawn cell by cell from the new TXIs of
  `dialogfont16x16` and `fnt_d16x16b`: "Seçenekler", "Çıkış", "Şartlandırma", "Güç İtmesi",
  "Işın Kılıcı", "Bağışıklık", each letter right.
- `build_hd_original_atlases.py` run on the unchanged tool first wrote every file as
  committed, so the 68 changed lines (four in each TXI) are the fix alone.
- In the game: a scratch copy of the Steam game with KMRP 1.6.1, the translation's
  `dialog.tlk` and its fonts in `Override`, and this build's module (`kmrp-native.dll`
  SHA-256 `2D747E18...`) and art pack (`423C5254...`) in `patches`, at 3440x1440. With
  HD Font the log says "the game's text is in Windows-1254" and the main menu reads
  "Seçenekler" and "Çıkış". With Modded Font, which the module chose by itself on the
  first start because `Override` had fonts it had not seen, the translation's own fonts
  drew them right too. With HD Font, Carth's conversation on the Ebon Hawk (a save copy,
  A pressed with him targeted): "Evet? Aklına ne geldi?", "Bu yer hakkında bir şeyler
  biliyor musun?" and "Neyse, boş ver.", each letter right. No other screen was seen.
- `Test-NativeAssetsBank.py` and `Test-AtlasAtSize.py` pass, and the CI group (37 tests).

**Found and left as it was:** an Estonian sample in Windows-1257 is read as Windows-1250,
whose Hungarian, Croatian and Romanian letters hold all of Estonian's (ä ö õ ü š ž as ä ö ő
ü đ ţ). No Estonian translation of the game is known; not added to the test.

**The Mac** shares the reader and the TXIs: item 205 of the
[Mac handoff](docs/macos-handoff-1.6-to-1.6.1.md).

### Controller patch (`kmrp-controller`): glyphs on their text, the Controller Layout at 800x600 and with Scaled Kotor, Key Mapping's tabs

Found by playing the standalone controller patch (`KOTOR 1 Native Controller Mod + Xbox
HUD`) through every main-menu screen in the unchanged Steam game (`swkotor.exe` SHA-256
`34E6D971...4C88`, 4,395,008 bytes) with KOTOR Patch Manager 0.8.2 on 2026-12-09. KMRP's
own module (`kmrp-native.dll`) is not changed: it compiles no controller source
(`build_native_runtime.cmd`), and the one shared header touched while testing,
`K1GuiControls.h`, was put back.

**Badges on the game's buttons** (`K1XboxControls.cpp` `ShowK1BadgeOverlay`,
`K1GlyphSize.h`; the rule in [`docs/controller-glyph-sizing.md`](docs/controller-glyph-sizing.md)):

| Before | Now |
| --- | --- |
| A caption the engine broke into lines gave its glyph one line's height, on its last line (since 2026-12-08) | 80% of the button's whole height whatever its lines, on the middle of the whole block's letters (the maintainer, 2026-12-09) |
| Where the art's own place (baked for a smaller glyph) put the 80% glyph on its caption, it stood there: Y on "Recommended", A on "Controller Layout", X on "Add Feat" at 1280x960 | it stands beside the caption instead |
| Kept inside a button with too little room, the glyph shrank | it keeps its size and moves outward over the button's border; a centred caption first moves into the room on its other side |
| A quarter of the fill's height between glyph and caption: 2 px on the 23 px "Controller Layout" button | a quarter of the glyph's height or of the fill's, whichever is more |

Measured at 1280x960 in the unchanged game: every badge on the main menu, Gameplay,
Attributes, Skills, Feats, the granted-feats box and Add Feat is 80% of its button and
within half a pixel of its caption letters' middle.

**The Controller Layout screen** (`K1ControllerLayout.cpp`,
[`docs/controller-layout.md`](docs/controller-layout.md)):

- Every glyph is on the middle of its caption's letters: the drawing's rows (both lines'
  middle where a caption is stacked), the remapping table's rows with their dots and
  padlocks, and the footer's buttons. The file had them a pixel or two above.
- At 800x600, in the game's own interface: "Next target / Next tab" and "Camera / Click:
  Free look" ran past the board's edges, and now stand on two lines, one piece over the
  other; "Last menu / Close menu" ran onto RT's glyph, and is now broken over two lines
  where moving it is not enough; the lower hairline (`DECO_05`, at 568 in the file) lay
  inside the footer's row of buttons (534 to 574) and the help line was drawn over them,
  and both now stand above the buttons; the help line wrapped with one line's height, so
  only its last line showed, and it now grows to the lines it needs (at most three), the
  table making room; the margin readouts (`DECO_06` to `DECO_09`) step aside where a
  footer button covers them.
- With Scaled Kotor 1.4.15 (J and Vriff) at 1920x1080 the captions, the table and the
  footer stood where 800x600 had them while the drawing was scaled: Scaled Kotor lays a
  menu out anew in its detour at `CSWGuiPanel::StopLoadFromLayout` (VA `0x0040B8F0`),
  after the screen took its places. The places are now taken again once that has run
  (`takeFileRects`). Its font then broke caption words inside boxes exactly as wide as
  the measured text ("Pau-se", "Intera-ct"), though they fit when drawn; caption boxes
  now have room to spare on the side their text is not aligned to (`placeCaption`), so
  the text stands where it did.

**Key Mapping**: LB and RB step through its Movement, Game and Mini Games tabs
(`K1NativeJoystick.cpp`). The game's tabs never take the focus (their constructor,
`0x006EDC90`, clears flag 4 on each between `0x006EDFBE` and `0x006EE016`), so the pad
could not reach Game or Mini Games. The pad clicks the next tab as a mouse would; no wrap.

**The patch's options** in KOTOR Patch Manager name the files where they are since
2026-10-20: `KMRP\controller.ini` and `KMRP\logs` (`tools/build_controller_kpatch.py`).

**Tested in play**, each with the fixed module (SHA-256 `6C909851...E2F2`):

| Game | Resolution | Screens |
| --- | --- | --- |
| Unchanged Steam game, the controller patch alone | 1280x960 windowed | every main-menu screen, Options and its pages, Key Mapping, Controller Layout (view and remapping), character creation |
| The same with Scaled Kotor 1.4.15 | 1920x1080 windowed | main menu, Options, Gameplay, Key Mapping, Controller Layout (view and remapping), character creation, the first conversation, the Xbox HUD, the Journal pop-up |
| KMRP 1.6.1 with this module in place of its controller | 3440x1440 windowed | the same screens as with Scaled Kotor |

With KMRP 1.6.1 the main menu's badges are the same as with 1.6.1's own controller to the
pixel. The Controller Layout differs in two places: "Solo mode" and "Last menu / Close
menu" no longer run into each other, and the help line is drawn at the captions' size on
two lines where 1.6.1 fitted it smaller on one.

**Not tested:** saving a remap, other resolutions, the Mac. Under Scaled Kotor the
conversation reply's A stands against the reply's last letter (Scaled Kotor draws its font
wider than KMRP measures it); not changed.

## [1.6.1] -- 2026-12-09

**Released** on 2026-12-09 for Windows, Linux and macOS.

**The released files.** Three installers, for the `v1.6.1` release, Windows, Linux and macOS;
`PatchVersion` is `1.6.1`. Windows' and Linux's were built on 2026-12-09 from `faa0f52`, which
adds the right stick's description scroll (issue 136) and SDL 3.4.22 to `9db7548`, the commit
that sets this version, and report 1.6.1 (`--version`; the AppImage's `--help`). The first
builds, from `9db7548` (Windows `A5F26E6A...D185`, AppImage `B1250F70...3F93`), were not
released. The Linux zip holds the AppImage alone. The macOS disk image was built on 2026-12-09
from `d8f4e99` with SDL 3.4.22 (macOS handoff item 204; issue 136 never affected the Mac); its
first build, with SDL 3.4.16 (`DF643430...357A`), was not released. It holds `KMRP
Installer.app` 1.6.1, whose 41 files listed in `SHA256SUMS` all match.

**Rebuilt** on 2026-12-09, Windows' and Linux's installers, from `ee67b42`: still 1.6.1
(`--version`; the AppImage's `--help`), with the controller patch's fixes (`5acbea5`) and HD Font
in Turkish translations that write ı as í (`ee67b42`), both under [Unreleased] above. The
builds from `faa0f52` that were released first: Windows `EE11F28B...BE26`, AppImage
`60EB3A6E...363C`, zip `44AE2A4A...EE55`, `KMRP.kpatch` `6D20341F...EFA4`, the controller
patch `501F2070...CC5B`. The table gives the rebuilt files; the macOS disk image is unchanged.

| File | Size | SHA-256 |
| --- | --- | --- |
| `KMRP-Windows-1.6.1.exe` | 68,095,488 bytes | `776E481138AFDDD4B33C394F925B489625E49E63E44DB05204862082A023D0A4` |
| `KMRP-Linux-1.6.1-x86_64.AppImage` | 74,828,280 bytes | `97006866D29155FEEA7E96C228FFB720ECE5FC95FFE040979D28F6679E160FDF` |
| `KMRP-Linux-1.6.1-x86_64.zip` | 74,346,311 bytes | `274D81C7A59DEB7E97E23D63F54FAF9A6E31C4C7A7F01A693A4DD6ED0E33875E` |
| `KMRP-macOS-1.6.1.dmg` | 59,919,668 bytes | `2411C5BE17D788583DC934DF4F59E998F5C6CCA41511FD2D66D839267B524182` |
| `KMRP.kpatch`, inside the Windows installer | 659,706 bytes | `CE517DCB404C0AD0E6EFC7A6BB6C873ECC1A75471A94636BBFC922115A58CB5D` |
| `KOTOR 1 Native Controller Mod + Xbox HUD.kpatch`, inside it | 2,580,940 bytes | `5C12C183A99308F734CE4DD3D93E424B56879DC4C74A9FF5F8C9B50EAD039EE6` |

**Before it, 1.6.1-beta.1, a Linux-only beta for issue 102.** `PatchVersion` was `1.6.1-beta.1`
(`AssemblyVersion` and `AssemblyFileVersion` 1.6.1.0). Only the AppImage was released, as a
GitHub pre-release tagged `v1.6.1-beta.1`. The Windows installer's update check
asks GitHub's "latest release", which never answers with a pre-release, and its tag reader
rejects a tag with a suffix, so no 1.6.0 player is offered the beta. A build whose own version
has a suffix is offered nothing (`UpdateCheck.IsNewer` does not read it); the AppImage has no
update check in any case.

### Added

- **Which KOTOR Patch Manager patches go with KMRP, in the README and in KPM itself
  (2026-12-09).** The README's new **KPM Integration** section has two short tables: every
  Windows KOTOR 1 patch in KPM's catalog (`760e923`, cloned again that day, unchanged since the
  2026-12-07 matrix), which Linux and the Steam Deck share, and the 10 for Aspyr's Mac game.
  KMRP's `.kpatch` description, which KPM's app shows, now ends "Not with:" and the eight
  catalog patches KMRP contains or conflicts with, plus the three to leave off with High FPS
  Fixes or K1 Modern Driver Compatibility; the controller patch's ends "Not with: Expanded
  Keyboard Control". Every patch so named is in that manifest's `conflicts`, as before. The
  Mac's rows were read, not measured, and its own `.kpatch` is handoff item 203.
- **Headless Mode guide** ([docs/headless-install-guide.md](docs/headless-install-guide.md)):
  the command-line install in a page, three steps, the options, the exit codes and a modpack
  script, beside the full reference. The README's section is now **Headless Mode**, and the
  links at the top name it and KPM Integration.

- **The Microsoft Store (Xbox) edition is recognised and named (2026-12-08).** The Store's
  KOTOR, installed by the Xbox app (package `Xbox360BackwardCompatibil.PrimaryStarWarsKotOR4C41`,
  Title ID `058A0844`), is not the PC game: it is the original Xbox game in Microsoft's Xbox 360
  emulator, with no `swkotor.exe`, its code translated into a DLL and its data in a signed
  package, so none of KMRP's patches can apply to it. Until now the installers said only "No
  swkotor.exe here". `StoreEdition` (`src/patcher/InstallCore.cs`, shared by both installers)
  reads the package's own description, `MicrosoftGame.config` or `appxmanifest.xml`, in the
  folder chosen, a folder up to four above it, or its `Content` folder, and reads nothing else
  there:
  - **Windows window.** Step 2 says it is the Store edition and that KMRP needs the Steam or GOG
    game, and step 4 that KMRP cannot patch it. When no PC game is found at start, a Store
    install in `XboxGames` on a fixed drive is shown in step 1, so the player sees why. Browse
    now accepts a file it cannot open (`ValidateNames` off): the dialog refused the Store
    edition's `Emu.exe`, which the Xbox app's protection keeps from being read whatever its ACL
    says, before step 2 could name it (found by the maintainer, 2026-12-08).
  - **Step 2 in two lines, "unsupported" in red and bold** (the maintainer, on seeing the
    first build: the one-line message ran under the step's badge and was cut). Both windows'
    step rows take a two-line subtitle, the title moving up to keep the three lines centred,
    and a word drawn bold in the error colour (`UnsupportedText`, shared). An unsupported
    `swkotor.exe` gets the same treatment, since its one line (125 characters) ran under the
    badge too. A subtitle now stops before a control laid over the row's right (Browse, a
    step's state) with an ellipsis, rather than running underneath it. On Windows the
    emphasised line is drawn with GDI: GDI+ draws a long grid-fitted ClearType run wider
    than it measures it, which closed or opened the space around the word. Checked by
    rendering the rows at 100% and 75%; the Linux window's is not yet seen.
  - **The footer's "Open Log" no longer cut to "Open L".** The link had a fixed 240 px,
    too narrow once the version became `v1.6.1-beta.1`; it is now as wide as its text.
  - **Command line.** `--game-dir` or `--exe` in it exits 3, `unsupported-executable`, with the
    same reason, where it exited 5, "swkotor.exe was not found"
    ([`docs/headless-installer.md`](docs/headless-installer.md) section 7).
  - **Linux AppImage.** Step 2 and `inspect`, `install` and `restore` say the same, for a
    Windows drive mounted on Linux.
  - Tested by `testing/regression/Test-StoreEdition.py` (`quick` group and CI): descriptions in
    the real one's shape, each of the three marks alone, another Store game, an oversized file
    and an empty folder not taken for it, and the command line's exit codes. Also checked
    read-only against a real Store install (version 2611.823.503.0). Not yet seen in either
    window.
- **(macOS) Room reverb and Headphones 3D, with Windows' settings** (2026-12-08 to 2026-12-09;
  [`docs/macos-reverb.md`](docs/macos-reverb.md)). The Mac has no EAX, so KMRP uses Apple's own
  OpenAL room reverb (`ALC_EXT_ASA`), which the game's sound already goes through, and Apple's
  HRTF. Options, Sound gets **Advanced Options** (the game's own `optsoundadv` page, which the
  Mac never opened): **EAX** On/Off, and under it while on **Environmental Reverb**
  Standard/KMRP and **Headphones 3D** Off/Auto/On, on by default as on Windows (On, KMRP, Auto),
  in the same `swkotor.ini` keys; F8 (fn+F8) switches KMRP and Standard in the game with a notice.
  No installer tile. Apple's reverb is fitted to what Windows measures
  (`macos/tools/kmrp-asa-reverb.h`, `kmrp-asa-targets.h`): recorded through Apple's OpenAL in
  46 cases, the decay is within 4% of its targets in all, the mids within 0.7 dB and the lows
  within 0.6 dB of Windows (90th percentile); the broadband level reads 1.5 dB over Windows at
  the median and the early decay 6 to 11% longer. Differences from Windows: a new preset cuts a
  ringing tail, so a doorway blend moves only the level and EQ; Headphones 3D works on any
  stereo output, so On is always offered. Seen in the Steam game at 1512x982: the page and each
  row, EAX Off, OK, Cancel and Default, F8 and its notice, Headphones 3D On; with a scripted pad,
  Up and Down, Left and Right stepping every row (the controller patch hands Left and Right to a
  value button that has its own, as Windows does), and X dropping the changes. In the App Store
  game: the page, a pad's Left on a row, and the reverb starting. Not seen: Auto with headphones
  plugged in. *Corrected the same day:* only the resume of a paused sound was hooked, so
  footsteps and nearly every other sound had no send and KMRP and Standard sounded alike; the
  sound's start (`SampleOpenAL::Play`) is hooked now, and the maintainer heard it working in the
  Dantooine Enclave. *Also corrected 2026-12-09:* the room measurements' tables, lock and queue
  were C++ globals, made at load in no set order and destroyed at quit while the detached
  measuring thread could still use them; they are made on first use and kept now
  (`Test-MacAssets.py`, which found it, counts the module's three constructors).
- **(macOS) 1.6.1's changes on the Mac** (2026-12-08; every item with its state in
  [`docs/macos-handoff-1.6-to-1.6.1.md`](docs/macos-handoff-1.6-to-1.6.1.md), items 145 to 202).
  Ported, built and run through `Test-MacAssets` and the Mac suite, all passing, and checked in
  the Steam game at 1512x982 with a pad:
  - **dialogF.tlk Support**, a seventh tile in Advanced Settings, on by default
    (`--no-female-talk-table`): the talk table's gender is kept at the player's, at character
    creation and from a loaded save, by six hooks of the Mac's own (`kmrp-layout/talk_table.cpp`);
    the level-up Attributes step reads "Points Remaining" from the talk table's line 210. Seen
    with test talk tables made from the English one, not with a translation.
  - **Every controller picture drawn at the size it is shown** (`kmrp-controller/pictures.cpp`,
    from `kmrp-glyphs.bin`): badges, cues, the Controller Layout (its 68 pictures drawn in the
    background before it opens), the Xbox-style HUD's frames, Pazaak's LT and RT, the swoop
    prompt (not seen in play); each glyph at 80% of its button's whole rectangle (not of the
    fill inside its border) or of one line, the dialogue A at 100% of its line: on the HUD Size
    page 36 pixels on 45-pixel buttons. The sets and the controller's bank no longer carry the
    build-time pictures (the bank 1,130 files, 8.3 MB, to 3 files, 2.9 MB).
  - **Live Adaptive Layout complete:** the sets without the 73 screens the module lays out, and
    the controller's 16 cued screens made at run time on the file the game would load, a mod's
    included.
  - **Fonts:** KMRP Original HD in every translation's letters (the code page from the game's
    `dialog.tlk`), every glyph on whole pixels, a font linked as a `.tpc` where the override has
    one, and the font metrics read again after a change of resolution.
  - **Windows' fixes of December:** B dimmed while Back is disabled, RB not changing the
    character during a level-up, Pazaak's End Turn and Stand by the pad, the credits at the
    game's size, the minimap's arrow, mines joined to the grenades and Stealth or a mine from the
    target's row not an attack (these two built, not seen in play), the list fit tests' padding
    (17 sites; FTD's message box fit made to agree, `third_party/kpm-patches/SOURCE.md`), the
    granted popup, texture references given back, and the crash audit's C-02, C-07 and C-08.
  - **The pointer after a change of resolution in the Mac App Store's game:** the rectangle
    the pointer is held in kept the old size, so after a change from 1512x982 to 3024x1964 only
    the top-left quarter of the screen could be clicked. KMRP now gives it the new size
    (`kmrp-assets/resolution.cpp`, `RefreshMouseClip`); seen 3024x1964 to 2560x1600 and back.
  - **Build:** the parts compiled in parallel and `make -j` (about four times faster).
- **The female talk table, `dialogf.tlk`, on the original executables (issue 129).** The Polish
  translation and Allard's Russian one have a second talk table for the lines that change with
  the player's sex, and replaced `swkotor.exe` with the European build 514081 to read it, which
  KMRP and KOTOR Patch Manager cannot patch. KMRP's module now gives the CD 1.03, GOG and Steam
  executables that build's rule (`src/controller-native/K1TalkTableGender.cpp`,
  [`docs/translated-executables.md`](docs/translated-executables.md)):
  - **What the game had.** Build 514077 already opens `dialogf.tlk` and reads it when the talk
    table's gender byte (`+0x3C`) is 1, but sets that byte on each fetch, almost always to
    male, so a female player saw male lines.
  - **What KMRP does.** Eight new hooks. Four `simple` hooks NOP the per-fetch writes
    (`0x0041E566`, `0x0041E944`, `0x005EE3BE`, `0x0062E197`). Four detours set the byte from
    the player: the player's stats loading (`0x005AFF3C`), a character picked at character
    creation (`0x006DBA14`), that choice cleared (`0x006F07DF`), and female again after a line
    missing from `dialogf.tlk` falls back to male (`0x0041E305`). A change empties the GUI
    string cache, as the European build does. Without a `dialogf.tlk` the game reads
    `dialog.tlk` either way, so English games are unchanged.
  - **A `dialogf.tlk` that does not belong with `dialog.tlk`** (another language, or more lines
    than it) is named in the install log with what to do, as a verify leaves the translation's
    female table beside the English one (`KpmEditionOperations.TalkTableMismatch`,
    `Test-TranslatedExecutable.py`).
  - **The Abilities step's "Points Remaining"** in the translation's words: Allard's executable
    translated that one string of the executable, which the original keeps in English. A ninth
    hook (`0x006F83AF`, `K1TranslatedLabels.cpp`) gives the label the talk table's line 210,
    the same phrase, when the table is a translation's.
  - **dialogF.tlk Support**, a new Advanced Settings tile, on by default, beside Debug Logs:
    the eight talk table hooks are the patch option `female-talk-table`, installed only with
    it on. Off, every player gets the male lines, as on the original executable. Restore
    Defaults turns it on; the AppImage has the same tile.
  - Verified in play on GOG's executable with the Polish tables: female and male saves,
    character creation and cancelling it, a cut-short `dialogf.tlk`. On 2026-12-08, installed
    from the command line, GOG's executable with Allard's Russian tables: the Russian menus,
    "Осталось очков" on the Abilities step, and Trask's first line (StrRef 10314) with the
    female forms for a new female character and the male forms for a male one. Not seen in
    play: Steam's executable with a translation. `Test-TalkTableGender.py` checks the hooks,
    their bytes in the CD 1.03 and GOG files, and the recognised hashes.
- **KMRP on the European build 514081: Allard's Russian translation 1.72, KGMP 1.1 and the
  Polish translation (issue 129).** All three replace `swkotor.exe` with that build, which
  KOTOR Patch Manager does not know; players can now keep it and install KMRP directly
  ([`docs/build-514081.md`](docs/build-514081.md)):
  - **One implementation.** Every game address KMRP uses is written for build 514077. The build
    translates them through a committed map, `src/engine/514081-map.json` (529 addresses, 173
    proved hook sites and engine runs), made from both executables by
    `tools/build_514081_map.py`, and compiles both modules a second time with
    `KMRP_BUILD_514081` (`tools/kmrp_514081.py`, `build_native_runtime.cmd`,
    `build_controller_standalone.cmd`). The hooks and the engine recipe are translated the same
    way. An address the map lacks stops the build.
  - **Left out on 514081:** the eight talk table hooks (514081 keeps the player's gender
    itself), and the patches others made for 514077: High FPS Fixes, Marked Empty Containers
    and Modern Driver Compatibility. The log names what it skipped.
  - **The installer** knows the two files by SHA-256, with and without the 4 GB flag
    (`GameExecutable.European`, `.Russian`), names them on its second step, and installs the
    514081 modules and hooks with KMRP's own copy of KOTOR Patch Manager's runtime. No
    `.kpatch` goes to KOTOR Patch Manager's folder and no `kpm_install_state.json` is
    written, as its app cannot manage this build; a game it already manages is refused,
    with no change made. Restore, settings changes and the 4 GB flag work as on 514077.
  - **Verified** on scratch games with Allard's 1.72 and with KGMP 1.1 Full: installed, both
    modules' 90 engine runs applied, menus, the Load screen and a loaded save with the Xbox
    HUD at 3440x1440, then uninstalled with every KGMP file as it was. On 2026-12-08, from
    the command line: the Polish translation on the European executable and Allard's 1.72,
    each with a new female and a new male character to Trask's first line (the female and
    male forms), the translated "Points Remaining", and, on the European executable, a save
    loaded as female and as male (the game's gender byte 1 and 0); each restored afterwards.
    `Test-Build514081.py` (new, in CI) checks the map against the sources, hooks and engine
    recipe, and with the two executables at hand each translated site's bytes in them.
- **A command line for unattended installs: `detect`, `install`, `verify`, `uninstall`.**
  Modpacks (KGMP, KOTORganizer) and scripts can install KMRP without the window, with the
  same installer file ([`docs/headless-installer.md`](docs/headless-installer.md)):
  - **The window's own operations.** `install` runs what Install, Upgrade, Repair and Apply
    New Settings run, `uninstall` what Restore Original runs. Every refusal is now made in one
    place, `KpmEditionOperations.CheckInstall`, which the install, the dry run and `detect`
    share, and is tagged with its kind where it is thrown (`Failure`), its message unchanged.
    The executable is recognised by `GameExecutable` alone, as before; no hash was added.
  - **Options.** Presets (`recommended`, the shipped defaults and the default; `saved`, this
    PC's Advanced Settings; `installed`, the install's own), every Advanced Setting by its
    manifest key (`--controller off`, `--high-fps auto`), `--resolution`, a strict JSON
    config file (schema version 1), `--dry-run`, `--force`. Settings hold for the run only:
    the player's settings file is never written. A feature left out on build 514081 and
    asked for explicitly is refused.
  - **For scripts.** `--json` writes one ASCII JSON document on stdout and the messages on
    stderr; exit codes tell success (0), installation error (1), invalid arguments (2),
    unsupported executable (3), conflict (4), missing prerequisite (5), verification failed
    (6) and incomplete rollback (7) apart. An install that is already there with the same
    settings changes nothing; `uninstall` with nothing installed exits 0. Messages show the
    user profile as `%USERPROFILE%`.
  - **A window program on the console.** The installer stays a GUI-subsystem program, so a
    double-click opens no console; on the command line it attaches to the caller's console or
    writes to the redirected handles. Batch files wait for it; PowerShell does when it is
    piped (`| Out-Host`, `| ConvertFrom-Json`), as the document says.
  - `Test-HeadlessInstaller.ps1` (`full` group, run alone) checks it end to end on throwaway
    games whose paths have spaces and letters outside ASCII: argument and config errors, each
    command, idempotency, a rolled-back failure, refusals, verify, exact restoration, the KPM
    route, talk tables and mods untouched, and the same folder from the window's operation and
    the command line. `KMRP_TEST_KPM_SETTINGS` points KOTOR Patch Manager's settings at a
    test's own file. Windows only: the AppImage and the Mac app have no command line.
  - **Tried by hand on 2026-12-08** beyond the test: three translated games installed,
    played and uninstalled from it (the two entries above); Steam's executable from Windows
    PowerShell 5.1 (`detect`, a dry run, `install` with the executable left as Steam's,
    `verify`, `uninstall` and the folder as before); `install` refused with exit 4 while the
    game ran from the folder and while another installer was installing there. `--help` ends
    with the guide's address on GitHub, since a player has the installer and not this
    repository.
- **Display Mode: Fullscreen, Borderless Window or Windowed (issue 95).** A new arrow row on
  Advanced Graphics Options, between Anisotropy and Frame Buffer Effects, laid out like the
  Anti-aliasing row (the maintainer's design, 2026-12-07). Fullscreen is the default. The
  choice is made when OK is pressed, through the game's own mode switch, as a new resolution
  is; Cancel forgets it, and Default leaves it, as it leaves the resolution. The row's
  description says what each mode does.
  - **What the game had.** No such option in any menu. A windowed game needs two
    `swkotor.ini` keys, `AllowWindowedMode=1` (read once at start, into `0x007A3A30`) and
    `FullScreen=0`, and its window always has a title bar (`mov esi, 0x02CF0000` at
    `0x0044DC0C`). The mode switch (`SetVideoMode`, `0x005F1830`) made a window only when the
    size was smaller than the desktop's in both directions, so at the desktop's own size it
    went full screen anyway.
  - **What KMRP does** (`src/controller-native/K1DisplayMode.cpp`). The mode is kept in the
    game's two keys and one of KMRP's, `[KMRP Display] Borderless=1`; without KMRP that file is
    the game's framed window. The style operand at `0x0044DC0D` is written at run time for the
    mode: `0x90000000` (`WS_POPUP | WS_VISIBLE`) for Borderless, the bytes KOTOR Patch Manager's
    Borderless Fullscreen writes into the executable, which a Steam copy cannot take. It is
    written only over the game's style or KMRP's own; another patch's is left and logged. A
    new `simple` hook at `0x005F1956` (`75 49` to `EB 49`) skips the desktop-size test. In
    Borderless every mode switch takes the desktop's size; Windowed keeps the size chosen in
    Graphics Options. The row is the Anisotropy row's three buttons cloned, laid out again
    every frame from the screen's own rectangles, with the three check boxes moved down one
    row. A game with KPM's Borderless Fullscreen already written into its executable, and no
    `[KMRP Display]` key yet, starts as Borderless Window, so it is not lost
    ([`docs/kpm-compatibility.md`](docs/kpm-compatibility.md), section 3.2).
  - **Correction, the same day: the game's current mode index is stale.** The first version
    switched with the mode index the game keeps (`+0x1A0` of `CClientExoAppInternal`). That
    index is the 640x480 mode the start-up movies use, so the first switch put the display at
    640x480 and the main menu was gone after going back to Fullscreen. The mode is now looked
    up from the `swkotor.ini` size and refresh rate (the desktop's in Borderless).
  - **Controller patch:** Left and Right on a focused button that has its own left and right
    events (`0x2F`, `0x30`) now go to that button, so the pad steps the new row. A general
    rule, not a check for this row.
  - **Seen in game** on 2026-12-07 (GOG 1.03 with KPM, 3440x1440): Fullscreen to Borderless
    (window style `0x94000000` at (0,0), 3440x1440), to Windowed (`0x16CF0000`, title bar
    with minimise, maximise and close), back to Fullscreen with the menu in place; Windowed
    at 2560x1440; a start in each mode; keyboard Left on the row. **Not checked yet:**
    Alt-Tab in each mode, the pad on the row, a Steam copy, and a display smaller than the
    game's size. At the desktop's own size a Windowed game's frame does not fit: Windows
    shortens the client to 3440x1421 and the bottom edge is under the taskbar.
- **Headphones 3D (HRTF), and EAX as one On/Off switch on Advanced Sound Options (issue 117).**
  Built on 2026-12-07 at the maintainer's request; tested without sound, not yet heard.
  - **EAX: On or Off.** The EAX row no longer steps through EAX 1, 2 and 3: On always uses the
    fullest, EAX 3 (a saved 1 or 2 is raised to 3), Off turns it off. While it is on, two rows
    appear directly under it, **Environmental Reverb: Standard or KMRP** (the Reverb row,
    renamed) and **Headphones 3D: Off, Auto or On**. While it is off both are hidden, the screen
    is the game's own again with no gap, and their choices are kept for when EAX is on again,
    also after a restart. Mouse, keyboard and pad reach and step the rows; the Cancel button
    forgets a change; Default sets EAX on, KMRP and Auto. The pad's B is the game's Back on
    this screen and keeps a change, the game's own EAX row included (event `0x2E`); only a
    click on Cancel discards. The three descriptions are short, in the game's own "ON:" and
    "OFF:" manner (the maintainer: "much shorter, similar in how kotor describes things").
    The rows' values sit between their arrows: at 800x600, KMRP's smallest size, "Environmental
    Reverb: KMRP" ran into its left arrow, and now wraps onto two lines between them there.
  - **Headphones 3D** (Auto by default, kept in `swkotor.ini` as `[KMRP Sound] Headphones3D`).
    EAX and HRTF work together: Environmental Reverb is the room a sound rings in, HRTF the
    direction it comes from, filtering each 3D sound as a head and ears would so that on
    headphones it can be heard in front, behind, above or below. Auto leaves the choice to
    OpenAL Soft (HRTF when Windows reports headphones, or when the player's own `alsoft.ini`
    asks) and keeps the output's layout. **On is for headphones:** it asks OpenAL Soft for
    stereo with HRTF (`ALC_SOFT_output_mode`, `ALC_STEREO_HRTF_SOFT`), even when Windows or
    headset software reports virtual surround. Off turns HRTF off and keeps the output's layout,
    so real 5.1 and 7.1 speakers are unchanged by Auto and Off.
  - **Why On asks for stereo.** In the first try On was not given: on the maintainer's Corsair
    HS80, a program named `swkotor.exe` (and only one so named) is given a 7.1 output, and HRTF
    needs stereo. Measured with a silent probe under both names: with the stereo request On
    gives stereo HRTF there, and Auto and Off give 7.1 back.
  - **Only choices that work are offered.** When KMRP's sound device opens, and when Windows'
    default output changes, a second device is opened silently on the output with On's request
    and closed again: if stereo HRTF can be made, Off, Auto and On are offered; if not, Off and
    Auto; with no HRTF at all the row is greyed; without KMRP's OpenAL Soft in use it is not
    shown. A saved On that the output cannot take runs as Auto and stays saved as On. A change
    applies at once (`alcResetDeviceSOFT`), keeping every sound playing and the room's EAX
    reverb; what OpenAL Soft really did is read back, written to `KMRP\logs\kmrp-kpm.log` and
    shown in the description ("Right now: ..."). The same request goes with every reopen of the
    device. Without `alcResetDeviceSOFT` the choice waits for the next start; a failed reset
    puts the device back as it was. Windows' speaker settings, the headset software and the
    player's `alsoft.ini` are never written. Music and menu sounds are not changed.
  - **Tests:** `Test-HrtfPolicy.py` (91 checks: the policy on a fake OpenAL with stereo, 7.1 and
    refusing outputs, every capability and failure path) and `Test-HrtfOpenAL.py` (the real
    OpenAL Soft 1.25.2 on its null output, stereo and 5.1: the probe, each change while a sound
    plays with EAX, a reopen). Windows only. Details:
    [`docs/eax-openal-soft.md`](docs/eax-openal-soft.md), section 11.
  - **Seen in game, not heard** (2026-12-07, GOG 1.03 with KPM, 3440x1440, Corsair HS80, with
    scripted input while the maintainer was away): Off, Auto and On offered;
    On gives stereo HRTF and Auto and Off give 7.1 back, each applied by a reset with no
    reopen; EAX Off hides both rows with no gap and On brings them back with their choices;
    the pad, the mouse on the arrows and the keyboard step the rows; the Cancel button
    discards; Default gives On, KMRP and Auto; Force Software greys the rows; with EAX off at
    start On is still offered, the description says it is not in use, and OK opens the
    device with stereo HRTF; Reverb Standard and KMRP saved; a save loaded with sound on both
    channels and no OpenAL Soft warning. Turning EAX off and on before OK makes the game
    reopen its 3D sound, as it always has on a changed EAX row. **Not checked yet:** how it
    sounds, and any output other than the HS80.
- **EAX on by default, KMRP Reverb and a Reverb row (issue 117).** Built on 2026-12-07 at the
  maintainer's request; not yet tried in the game. EAX through OpenAL Soft is now on unless
  `configs\kmrp.ini` says `openal-eax=0`, and the installer writes OpenAL Soft 1.25.2's
  `soft_oal.dll` and its licence (LGPL, with the BSD-style notice of the PFFFT code inside it)
  into `KMRP\` (pinned by `tools/prepare_openal.ps1`; a copy the player put there is kept). The
  first start sets EAX to 3 once. Advanced Sound Options has a new row under EAX, **Standard
  Reverb** or **KMRP Reverb** (the default), greyed unless KMRP's EAX works and is chosen; the
  description box says what each does, and in the game F8 switches between the two, a small
  box at the top of the screen saying which is now on; the EAX text now says that KMRP replaces Creative
  Labs' EAX sound cards with OpenAL Soft. Standard Reverb is the game's own: a few ready-made
  kinds, so a small hallway and a big hall sound alike. KMRP Reverb works each indoor room's
  reverb out from the room: its floor, height and surfaces give the decay time (Sabine's
  formula), the room's size and its first reflections, and how loud the reverb is (a small
  bare room rings louder and shorter, a big or soft one quieter and longer, as the reverberant
  sound in a real room is 4/A of the source's; in the middle room of the game the reverb is
  as loud as the sound itself, where the game's own presets kept it 12 to 16 dB under, too
  quiet to hear under the music). Three lessons from Gears of War 4's simulated acoustics: the
  reverb in the 200 ms after a sound is held 6 dB under it (a small room's short reverb made
  every footstep sound doubled), sounds nearer than their full-volume distance get less reverb,
  as in a real room, and the reverb fades to a new room's over half a second instead of
  jumping. Each surface absorbs by its material
  (the walkmesh's for floors, the texture's name or the floor's for walls: metal, stone, rock,
  wood, carpet, cloth, glass, water, plants and more), and doorways into other rooms let sound
  out. The things in the room soften it by their size and material: placeables (by
  `placeables.2da`'s label, then their textures) counted once when the area is entered, as they
  do not move, and creatures (by hit radius squared), the one thing that moves, once a second.
  Every room and placeable model of the game is measured beforehand into a map the module
  reads directly (`macos/tools/kmrp-reverb-map.h`, made by `tools/build_reverb_map.py`, all
  1,283 rooms of the layouts and 221 models; `Test-ReverbMap.py` catches a stale or incomplete
  map); only what a mod replaces is measured in the game, on the area's first frame. Outdoor rooms and rooms the game plays dry keep the game's sound. At
  doorways the rooms blend: within 4 m of a doorway the room across it is mixed in, half and
  half at the doorway, both its reverb and the game's background sound (the area's ambience,
  which the game set to each room's own volume as the player stepped in, so wind or a hum
  could stop at once). The map now holds every room's doorways (2,998) and the room across
  each. New hooks at `0x005EE8C9` (`KmrpReverbRoomK1`) and `0x005EE8D8` (`KmrpAmbientScaleK1`,
  which makes the game's ambience call itself, with the blend); `Test-DoorwayBlend.py` checks
  the weights on the Dantooine Enclave's doorways. In the first try every footstep was silent:
  OpenAL Soft stopped each one as it started, as it does when its sound device has gone away
  (the reverb values were tested and are not the cause). When a sound now stops the moment it
  is played, KMRP checks the device and, if it is gone, opens it again on Windows' default
  output, keeping every sound and the room's reverb. In the second try the game crashed on
  every quit (`0x40000015` in `soft_oal.dll`): KMRP left OpenAL Soft's device open, Windows
  stopped its threads at exit with one still waiting, and OpenAL Soft's own clean-up check
  then stopped the game. KMRP now deletes its sounds and closes the device when the game closes
  its 3D sound. The blended ambience was heard to cut off without a fade: the game applies its
  eased ambience volume only on frames where the wanted volume did not change, so a value
  changed every frame while walking stayed silent, then jumped; it is now sent at most every
  150 ms. Doorways that only one of their two rooms has (115) now count from both sides.
  Checked against OpenAL Soft's own guidance: the 3D sound now follows a change of Windows'
  default output, a sound's load is no longer failed by an earlier call's error, EAX is tried
  once at start (if a player's own OpenAL Soft settings break it, the game keeps its own sound),
  and each frame's changes reach the mixer together.
  Details:
  [`docs/eax-openal-soft.md`](docs/eax-openal-soft.md), section 9.
- **EAX without DSOAL (issue 117), first built as an experiment.** Until the entry above, off
  by default and not offered by the installer. `src/controller-native/K1Miles3D.cpp` takes the game's 26
  Miles 3D calls. With `[Sound] miles-trace=1` in `configs\kmrp.ini` it writes them to
  `KMRP\logs\kmrp-miles.log` and changes nothing. With `[Sound] openal-eax=1` the game is
  offered three EAX providers of KMRP's (named as `SoundProvider.2da` rows 1 to 3), which play
  the game's voices through OpenAL Soft (`KMRP\soft_oal.dll`, placed by hand) and send each
  room's EAX settings in one call. Measured in the GOG test game with EAX=3: the game took
  KMRP's EAX 3 provider, every sound load and EAX call succeeded, and OpenAL Soft's own
  recording of a Dantooine walk rang 610 ms after the last step against 60 ms with its reverb
  turned down. Heard working by the maintainer on 2026-12-07, in the same test game on
  Dantooine on Corsair HS80 headphones; not yet compared with DSOAL. A small and a big
  hallway sound alike because the game gives them the same room type. The plan and the results are in
  [`docs/eax-openal-soft.md`](docs/eax-openal-soft.md), sections 7 and 8.
- **Which KOTOR Patch Manager patches go with KMRP (issue 127).**
  [`docs/kpm-compatibility.md`](docs/kpm-compatibility.md) lists every patch in KPM's
  catalog (release 0.8.2) against everything KMRP's installer can put in, measured by the new
  `tools/kpm_compat_matrix.py`: every hook of every patch against KMRP's 123 spans, the
  controller patch's 40 and the three bundled patches'. Every overlap is a declared conflict;
  none is left undeclared. Read from the patches, two pairs KPM does not stop: High FPS
  Fixes and Post-Combat Movement Fix fix the same post-combat lock in neighbouring code (High
  FPS lists the patch's old ids as conflicts, not `post-combat-movement-fix-v1`), and KPM's
  catalog has a newer Marked Empty Containers under the same id and version as the one KMRP
  bundles. Borderless Fullscreen was played beside KMRP on 2026-12-07 and works (issue 95);
  KPM writes it into `swkotor.exe`, so not on Steam. The README's KPM section links the
  document.
- **KMRP Original HD in every KOTOR translation's letters (issue 122).** A game whose text
  is Polish, Czech, Hungarian, Russian, Ukrainian, Greek, Turkish or Baltic now shows its
  letters in KMRP's HD font. Until now every KMRP font held Windows-1252 alone, so such a
  game showed wrong letters (Polish Ł as £, ą as ¹) or none.
  - **The fonts:** KMRP Original HD 1.1 (in the KOTOR-KMRP Font Converter repository) has
    every letter of Windows-1250, 1251, 1253, 1254 and 1257, and ẞ, in all 11 faces. The
    HUD font (fnt_console) gets them too, drawn on its 8 by 16 grid
    (`tools/hud_font_international.py`), with every Windows-1252 letter and sign it lacked:
    until now it held ASCII alone, so an accented name or a curly apostrophe on the HUD
    was a blank.
  - **The atlases:** each keeps its Windows-1252 cells where they were, and the other code
    pages' letters go in rows below (`tools/build_hd_original_atlases.py`). Seven atlases grow
    from 1024 to 2048 a side to hold them. Each code page has its own TXI, the same atlas's
    256 places pointed at its letters (`assets/hd-original-fonts/cpNNNN`), carried in the pack
    as `kmrf50` to `kmrf57` (pack version 12).
  - **Memory:** a game uses one code page, so before an atlas is fitted to the drawn size
    the module packs the cells that code page's TXI uses into a smaller square atlas
    (`K1AtlasCompact.h`, called from `CachedFont`): the least square, a multiple of 4
    pixels a side, that holds the cells in rows with the builder's 4-pixel gap. Every span
    is the old one times the old side over the new, and `texturewidth` is the fitted
    atlas's width over 100 times the new side over the old, rounded up. At the bake size the
    17 atlases take 110 to 115 MB by code page (112 MB in Windows-1252), where unpacked they
    take 320 MB; KMRP 1.6.0 (Windows-1252 alone) took 236 MB. Unpacked, the seven grown
    atlases' fitted copies were four times the pixels of 1.6.0's: about 84 MB more at 100%
    text on a 2160-line screen. In the test game at 3440x1440 the cache's 175 fitted fonts
    take 62 MB, against 169 MB unpacked.
    - **Why a square:** the engine takes `texturewidth` for the atlas's height too. Its
      text Draw (0x0045A850) steps from one line to the next by the line's first
      character's v span times `texturewidth` (0x0045AA88 to 0x0045AAA8). A first version
      packed into oblong atlases. In game (3440x1440), on the Options screen, the box on the
      right that lists the highlighted button's entries (`LB_DESC`; for Gameplay, Combat
      Difficulty to Key Mapping) drew its eight lines 16 px apart instead of 32, each half
      over the next: its font, fnt_d16x16b, had been packed half as wide as tall, which
      halved `texturewidth` and so the step. Seen and fixed the same day; the full account
      is in [in-game text options](docs/ingame-text-options.md), "Correction: the Options
      description's lines overlapped".
    - **Widths and line steps:** the engine reads each coordinate into a float, so the
      corners are written with nine decimals, chosen as the floats whose spans are the
      least at or above the scaled old ones. Every width before truncation and every line
      step moves by at most 0.00024 px. A truncated width differs only at a whole-pixel
      tie: in Windows-1252, 5 glyph and size pairs across the 17 atlases at 105 sizes; 2 to
      7 in the other code pages. Taking the nearest float instead left 64 in Windows-1252
      (ç in dialogfont32x32 measured 24.000000 before and 23.999994 after, so one pixel
      narrower). Power-of-two squares would keep every width to the bit but take 248 MB in
      Windows-1252, more than 1.6.0, and were dropped.
    - **Seen in game** (2026-12-06, the KPM test game at 3440x1440, Windows-1252), against
      the same build without packing: on the main menu and the Options screen every text
      line stands on the same rows and the letters match. Some centred captions (the
      Gameplay button, the Options title, two main menu buttons) stand 1 px higher. This is
      probably the caption centring, which reads the letters' ink from the atlas at texel
      resolution; it was not measured. Other code pages and other screens are not yet seen
      in game.
    - `Test-AtlasCompact` (new, quick group) checks, for all 17 atlases in all six code
      pages: a square a multiple of 4 a side, every cell's pixels, the gaps, the widths,
      the line steps and the sizes.
  - **Which code page:** the module reads the game's `dialog.tlk` once a run
    (`K1CodePage.h`, reference `tools/kmrp_codepage.py`). Its language number settles
    French, German, Italian, Spanish (Windows-1252) and Polish (Windows-1250). Fan
    translations keep the English number, so their text is read: each code page scores the
    letters it gives the text, and the one whose letters read as words wins. The log says
    which ("the game's text is in Windows-1251").
  - **When KMRP has no font for it:** Original Font in any code page but Windows-1252 (it is
    the English game's letters), and any style in a Korean, Chinese or Japanese game, leave
    the game its own fonts, the translation's.
  - **Tested:** `Test-CodePage` (new) reads 25 texts in 20 languages, and the Steam game's
    `dialog.tlk`, with the module's code and the reference: all read right.
    `Test-NativeAssetsBank` checks the code page TXIs in the pack, the module's prefixes and
    the build script's pack version. Every code page's TXI sets Polish, Czech, Hungarian,
    Russian, Ukrainian, Serbian, Greek, Turkish and Baltic sample text correctly from the
    atlases. **Not yet seen in a translated game.**
- **No wide gap after `]`, `‹` or `‘` in conversations and subtitles (HD Font).** The game's
  conversation fonts (fnt_d16x16, fnt_d10x10b) give those three a 32 px cell with the mark
  at its left and the rest empty, a slip in the game's atlas (the reply font has 6, 5 and 4
  px), and KMRP's HD Font copied it, so an opening quote stood far from its word:
  `‘ Hello’`. They now have the width of `[`, `›` and `’`, in the fonts (KMRP Original HD
  1.1's Dialogue face) and in the HD atlases' cells, every code page's TXI with them. The
  letters are drawn as before. Original Font keeps the game's own widths.
  - `tools/build_hd_original_atlases.py` now counts only the original font's own places
    as its cells: run a second time it took the added places of fnt_console (from 128) and
    the 255-place fonts (place 255) for the game's own, moved the added rows down and made
    fnt_console 4096 a side. Run twice now, it writes the same files.
  - **Tested:** `Test-TextOptions` (HD widths still six times the original's, `]` in those
    two fonts as wide as `[`), `Test-NativeAssetsBank`, `Test-OverrideFontMetrics`,
    `Test-FontInfo`. **Not yet seen in game.**
- **A crash record in `KMRP\logs`.** When the game crashes, KMRP's module now writes
  `kmrp-crash.log` and a minidump, `kmrp-crash-YYYYMMDD-HHMMSS.dmp`, the newest three
  kept. Both are always written, whatever `debug-logs` says.
  - The record gives the exception and where it happened, as module+offset. An address in
    KMRP's engine block is also given as its address in the standalone `swkotor.exe`.
  - It also gives the crashing thread, its start and its windows, the registers and code
    bytes, the return addresses a scan of its stack finds, and every module loaded, with
    its link stamp.
  - **Why:** a player's logs, sent for crashes in cinematics and at a terminal on
    2026-11-15, showed when the game ended but not why, so the cause had to be asked for
    again from Event Viewer.
  - **How it works:** `SetUnhandledExceptionFilter`, set first thing in `DllMain`. It is
    put back in first place at every movie window if a later module took it, and the
    filter it replaced is called afterwards, so Windows' own report is unchanged. The
    record is written by a thread of its own. A crash with the loader lock held gets the
    text alone, because a minidump there hangs the game: found by the new test, which
    killed it after 120 s.
  - **Source:** `src/controller-native/K1CrashRecord.cpp`; reference
    [`docs/crash-record.md`](docs/crash-record.md).
  - **Tested:** `testing/regression/Test-CrashRecord.py` crashes a test program eight
    ways (null read and write, a second thread, a stack overflow, another module's filter,
    KMRP's engine block, a call to 0, the loader lock held). Each record was checked, and
    each minidump's exception stream against it. The module builds with it. **Not yet
    seen in a game crash.**

### Changed

- **SDL 3.4.22 for the controller (3.4.16 before).** The newest stable SDL release (2026-12-01)
  reads non-Xbox pads on Windows and Linux, and on the Mac from its next build. Its changes
  since 3.4.16 that touch a pad: Steam Controllers have a gamepad type of their own, which KMRP
  never reaches because it tells a Steam Controller apart by its vendor first; Switch
  controllers' calibration falls back to defaults; rumble no longer waits on reads; no hint
  KMRP sets and no function it loads changed. `tools/prepare_sdl3.ps1` and `macos/build.sh` pin
  the new archives by SHA-256. The Windows controller module was built with it and the ci group
  passed; a non-Xbox pad in game and the Mac build are not checked yet (Mac handoff item 204).
- **Less work in the module, the installer, the art helpers and the build (the Mac's
  optimization list, items 192 to 199).** Each item is written up, with what was measured and
  what the list had wrong, in
  [`docs/windows-handoff-2026-12-08.md`](docs/windows-handoff-2026-12-08.md).
  - The caption ink and three other loops ask Windows whether memory is readable once a
    region, not once a letter (`ReadableSpanK1`, `K1EngineMemory.h`).
  - The HUD and controller preloads, and the swoop prompt out of a race, return before any
    work when there is none.
  - One installer refresh hashes `swkotor.exe` once instead of 7 to 9 times (`FileReadMemo`,
    `InstallCore.cs`), on Windows and Linux: *measured* 127 ms to 28 ms. The memo lives for
    one refresh only, so a change made outside the installer is still seen.
  - `kmrp-abilityicons.c`, `kmrp-gameart.c` and the controller preload read the texture pack's
    lists once and then only the textures they need (`macos/tools/kmrp-erf.h`), never the whole
    111 MB pack, which on Windows is read inside the game's 32-bit process. The same files byte
    for byte; *measured* 1.7 times faster.
  - The build unpacks SDL and OpenAL Soft only when they changed and keeps the reference tool
    and the blend table while their inputs are unchanged. A build with nothing changed takes
    10 s. The resource tools no longer read a whole font atlas for its width or write the
    glyph bank twice; all 2,888 resource files compared are the same bytes.
  - **Seen in the game** (2026-12-08, a test copy at 3440 x 1440): badges against their
    captions on the menus, the Options page, the galaxy map and Pazaak; the Abilities icons;
    the swoop race's gear meter showing the pad's A; the installer window's refresh. The art
    the install made again matched the art made before, file by file. Not reached: leaving a
    swoop race.

- **Every controller glyph sized by one rule (issue 131).** A glyph is 80% as tall as the
  element it belongs to, 10% clear above and below, its width from its own proportions. The
  element is a button, or one line of text: a dialogue reply that wraps gets the same A as a
  one-line reply, after its last line. One header holds the rule (`K1GlyphSize.h`) and one
  export draws the glyph at that size (`KmrpGlyphFitK1`), which KMRP's option pages call too.
  [`docs/controller-glyph-sizing.md`](docs/controller-glyph-sizing.md); the audit of the about
  50 earlier rules is [`docs/controller-glyph-sizing-audit.md`](docs/controller-glyph-sizing-audit.md).
  - **The one exception: the conversation reply's A is 100% of its line**, at the
    maintainer's request after seeing it at 80%. It is still sized from the last line and
    centred on its letters.
  - **Measured:** the reply A is 14 px after one, two and three lines in an 800x600 window
    (15 px before issue 131, hanging below the line; 11 px at 80%); 28 px at 3440x1440
    (22 px at 80%).
  - **A button's glyph is 80% of the whole button** (2026-12-09), not of the fill inside its
    border: the caption badges on the game's buttons and the Text and HUD pages' Y, X and B
    (`ShowK1BadgeOverlay`, `K1OptionsPad.h`), as on the Mac since 2026-12-08. Measured
    against the drawn frame: the HUD Size page's Y and B 28 to 38 px on 50 px buttons at
    1920x1080, 41 to 51 px on 66 px at 3440x1440; Graphics Options' footer 39 to 48 px and
    54 to 63 px. Where a button has no corner art its fill is its rectangle, so its glyph
    keeps its size: the main menu's A, 33 and 34 px on two rows at 1920x1080.
  - **Kept as they were, by choice:** the HUD cues (tab arrows, swap cue, R3, combat cues,
    the queue Y). The maintainer compared them at 80% in the game and kept them.
  - **Removed:** `K1UniformBadge` (the three-quarter floor), `K1DrawnBadge` and the export
    `KmrpBadgeGlyphK1`. `Test-BadgeShape.py` now checks the rule over every shape row and
    scale, and fails when the rule is set to 7 tenths.
  - **Untested in play:** a wrapped button caption (none found), the R3 cue, the Pazaak
    title glyphs. The Mac is item 186 of the handoff.

- **The old HD font is deleted; KMRP has two fonts, the game's own and KMRP Original HD.**
  The old HD font (from Old Republic and Arimo) has not been shown since 2026-10-31, but its
  files still decided two things. Both now come from the font the game shows.
  - **Text size, unchanged.** Every style's size was reckoned from the old font's TXI files,
    which the art pack carried as `kmrfhdNN.txi`. Their 18 `fontheight` values are now a
    table, the same numbers: `FONT_SIZE_REFERENCE` in the new `tools/hd_font_sizes.py` and
    `kFontSizeReference` in `K1RuntimeAssets.cpp`. The pack no longer carries them (pack
    version 11).
  - **What the build measures captions with.** Each resolution's set carried the old font,
    baked per size (`build/fonts`) or rescaled. A set now carries the 18 TXI files the module
    writes for KMRP Original HD at that size and no atlas. The Controller Layout screen's
    captions, the Container's width and the prompt list are measured with them. KMRP
    Original HD's letters are wider than the old font's, so some of those layouts change.
    For example, at 4096x3072 the Container is widened so "Switch To Give Item" fits the
    font the game shows. `Test-GuiAudit` measures with these files too, and its baseline was
    written again. The new and larger findings come from measuring with the font the game
    shows; most are text the module sizes at run time, or sizes of 7680 and wider.
  - **Deleted:** `assets/hd-fonts`, `assets/fonts` (Old Republic, Arimo, `KOTOR_UI_Open.ttf`,
    the FontForge files and glyph templates), `build_font_from_ttf.py`,
    `build_font_scale_sets.py`, `build_kotor_font.py`, `export_glyph_templates.py`,
    `build_hd_fonts.py`, and the superseded HD Original tools `build_hd_original_fonts.py`
    and `build_hd_original_otf.py`. `build_hd_original_atlases.py` keeps the few parts it
    used, and its output is unchanged. `build_kmrp.ps1` no longer takes `-HdFonts`.
    `Test-FontAtlasScale.py` is retired: no set carries an atlas.
  - **The remapping screen's "?"** is an outline in
    `assets/controller-glyphs/remap-question-mark.json`, taken from `KOTOR_UI_Open.ttf`; the
    controller patch draws it byte for byte as before.
  - **Docs:** README, CONTRIBUTING, THIRD_PARTY_NOTICES (the Old Republic question is
    closed), `font-scaling.md`, `font-atlases.md`, `hd-original-font.md`,
    `ingame-text-options.md`, `features-technical.md`; Mac handoff item 150.
  - **Tested:** the build, the quick group, `Test-NativeAssetsBank` (the two tables equal),
    `Test-OverrideFontMetrics`, `Test-TextOptions` (all 1,188 default font heights
    retained), `Test-ControllerPromptAssets`, `Test-GeneratedGuiGeometry`,
    `Test-GuiBlendHelper`, `Test-HudOptions`, `Test-ProtonResourceCompatibility` and
    `Test-GuiAudit` (its TXI reader now skips blank lines, which the build's
    `fnt_galahad14.txi` has). **Not yet seen in game:** check the Container's buttons at
    4096x3072 and the Controller Layout screen's captions.

- **The art pack no longer carries the seven HUD files the game never loads.** Each
  resolution's index in `kmrp-assets.pack` now names four files: `mipc28x6.gui`,
  `mipc210x7.gui`, KMRP's Controller Layout screen and the prompt list. Until now it also
  named `mi8x6`, `mipc8x6`, `mipc10x7`, `mipc12x9`, `mipc16x12`, `mipc212x9` and
  `mipc216x12`.
  - **Why:** KMRP's HUD selector (constructor at `0x0068C4E2`) loads only `mipc210x7`
    (at 3440 wide) and `mipc28x6` (everywhere else). The other names are absent from
    `swkotor.exe` or reached only through comparisons KMRP zeroes, so those files were
    never read.
  - **How:** `UNLOADED_HUD` in `tools/build_native_assets.py` leaves them out of the pack
    (pack version 10, so the pack is rebuilt). `kUnloadedHud` in `K1RuntimeAssets.cpp`
    deletes the blend helper's copies of them when a size's set is made. A mod's own copy in
    Override is handled as before.
  - **Docs:** the README, `live-adaptive-layout.md`, `features-technical.md`,
    `universal-resolution-math.md` and `mod-file-inventory.md` were brought up to date. The
    same pass corrected every Windows document and comment that still said KMRP ships GUI
    files: since 2026-10-30, Live Adaptive Layout lays out the menus at run time from the
    game's or a mod's own file.
  - **Tested:** `Test-NativeAssetsBank` checks that the module's list matches the builder's,
    and that each loaded HUD file is left to the helper in most sizes (45 of 66 each, on the
    build of 2026-12-06). The built pack was read back: 66 sizes, four files each. **Not yet
    seen in game.**

- **The controller module fills only the joystick the engine asks for.** Its joystick
  buffer routine (`NativeJoystickBufferK1`, at `0x005E30F6`) now reads the device the engine
  asks for (`esp+148`, the routine's first argument) and gives the pad's state to device 0
  alone. Until now any device asked for got it. **No change in play:** the engine never
  makes a DirectInput joystick, so it only ever asks for device 0. With two virtual pads
  plugged in (2026-12-06, the KPM test game), the old and the new build behave the same, and
  the new build's log counts no call for another device (`buf=N/0`).

- **The minimap constructor's wrapper is out of the engine recipe.** The run at
  `0x0062B39B` wrapped a call to the map panel's constructor that the game makes only while
  the flag at `0x007A2370` is 0; it is 1 in the executable and nothing writes it, so the wrapper never ran; it
  also returned with ESI changed. The recipe is now 92 runs of 855 bytes, 31 relocations and
  361 instructions, and `.kui` 301 bytes ([`docs/windows-engine-source.md`](docs/windows-engine-source.md)).
- **The controller drift check reads the export lists the modules link.** The tracked
  `src/controller-native/exports.def` is the original project's list, kept for the upstream
  diff; the modules link lists made from their hook tables at build time.
  `tools/check_controller_drift.py` now checks that every name in those is defined by a
  source.

### Fixed

- **The right stick scrolls descriptions on Inventory and the Journal (Windows and
  Linux, issue 136).** It found the screen's panel by looking for one with a control the pad
  can focus, and on those two screens the only such control is the list, which counts only
  while the D-pad's own navigation looks for it. So no panel was found and nothing was sent:
  `dsc=` in the joystick log stayed 0, while Equipment, whose slots are buttons, scrolled. The
  stick now looks the panel up the way the D-pad does, with lists counted, as the Mac port
  always has. Checked in the test game: Inventory's description scrolled to its last line
  (17 scrolls in two seconds, 0 before); the Journal now receives the scroll too, but no quest
  in the test save was long enough to see it move. Played in the maintainer's Steam game. The
  description still moves one line at a time, as it did in 1.5.1.
- **The build kept nothing of its module step again (since 2026-12-07).**
  `tools/prepare_openal.ps1` rewrote OpenAL Soft's licence in `build/deps` on every build, the
  same text with a new time, and the module step counts that folder by size and time. So every
  build since issue 117's commit made the runtime, both modules and the art pack again. The
  licence is now written only when its text changes, and `Test-BuildCache` finds the step kept
  when nothing changed.
- **A 2DA table could be written with bytes missing.** `kmrp-2da.h` skipped an append that
  found no memory and still returned the table. Now it returns none, and `kmrp-gameart.c` and
  the run-time merge already answer that (the merge uses the mod's table as it is). Follows
  from the code; no such failure was seen.
- **The modules are the same bytes from build to build again (since `bb285a9`, 2026-12-06).**
  With symbols on, the link updated the last build's PDB instead of writing a new one, and each
  update raised its age, which is part of the module's debug identity: `kmrp.dll` and
  `kmrp-controller.dll` built twice from the same sources differed in their stamps and debug
  record, so a rebuilt module looked new to every hash that tracks it. Both module builds now
  delete the old PDB first, and the C helpers are compiled with `/Brepro` too. Two builds in a
  row: both modules, their maps and both `.kpatch` files the same bytes; `Test-BuildCache` 25 of
  25.
- **The link check failed on one PC over notes git does not carry.** `check_links.py` read
  every Markdown file on disk, git-ignored ones too, and a local report's table text (a call
  through a vtable slot, written as an index and then an argument in brackets, which reads as
  a link) failed the quick group there and never on CI. It now checks the files git
  tracks and new ones not ignored; a new page with a broken link is still caught.

- **HD Font and Original Font no longer draw garbage over a translation's fonts (issue 133).**
  The Czech translation puts 14 of the game's 18 font names in `Override` as `.tpc` files. The
  game prefers a `.tpc` to a `.tga` wherever each is, so with HD Font its pictures won. But
  the loose `.txi`, the letter places, came from KMRP's fonts folder, which is searched
  first. Every menu and conversation then showed pieces of the wrong letters. Original Font
  in Windows-1252 links its fonts the same way, so it would have done the same over any
  `.tpc` font in `Override`. That follows from the code; it was not seen.
  - **The fix.** Where `Override` has a font name as a `.tpc` at the start, the module now
    links KMRP's font under that name as a `.tpc` too (`src/controller-native/K1FontTpc.h`,
    `CachedFontTpc` in `K1RuntimeAssets.cpp`): the cached atlas, uncompressed RGBA, with its
    TXI appended.
  - **Seen on 2026-12-08** in a scratch copy of the GOG game with the Czech translation, at
    3440x1440:
    - HD Font draws the Czech main menu and Crattis's first line correctly, pixel for pixel
      as HD Font draws them with the 14 `.tpc` files moved out of `Override`.
    - Original Font, which leaves the game's own fonts in Windows-1250, shows the
      translation's fonts as before.
    - Modded Font, chosen by itself at the first start, shows the translation's fonts as
      before.
  - **Checks.** `Test-FontTpc` (quick group) checks the header, every texel, the appended
    TXI, and glyphs read through the TXI's corners. Its own checks fail on a TPC with red and
    blue swapped or its rows flipped.
  - **Not seen in play:** a change of text size with such a `.tpc` in use, and the Mac. The
    account is in [`docs/ingame-text-options.md`](docs/ingame-text-options.md), "Modded Font:
    the fonts in Override", whose row "A `.tpc` in `Override` still wins" was wrong and is
    corrected there.
- **Bastila's blade is yellow in her party selection picture (issue 134).** Reported on Nexus
  Mods: the party selection preview showed her with a green double blade. The preview is not
  a model of her: the engine shows a fixed picture named after her portrait plus `3`
  (`po_pbastila3`, or `po_pbastila3e` when her alignment is below 50 and that file exists), so
  it shows the same blade whatever she carries. The original game's picture draws no blade;
  KMRP's 1024x768 replacement drew it green, with green light on her sleeve, her boot and
  the floor. All of it is yellow now, her blade's colour in the game. The green light was
  taken out and put back as yellow light, so the glow still shows the wall behind it and
  fades into it as the green did (an earlier try that turned each pixel's hue made it a
  solid band). The white core keeps the green's brightness and width; the yellow glow is a
  little brighter than the green's was, as the maintainer asked. Nothing else in the picture
  changed (26,936 pixels, alpha untouched; the cyan ring behind her and the lamps kept). Made
  by `tools/recolor_bastila_saber.py` from the green original;
  `assets/override-3440x1440/po_pbastila3.tga` is now `E154E21C...` (was `36394E51...`). Seen
  in the game at 3440x1440 on the party selection screen. The dark
  side picture, `po_pbastila3e`, is still the game's own (red, no blade).
- **Letters stand on one line, evenly spaced, and lines no longer run past their row, in
  HD Font and Original Font.** Seen by the maintainer on 2026-12-08 in 800x600 captures of
  the reply list: letters a pixel higher or lower than their neighbours, uneven gaps, and
  replies cut off at the row's right edge. Both came from scaling each HD atlas whole to its
  drawn size: its cells' corners fell between texels, a different fraction for each row of
  the atlas (e one pixel below n), and each glyph's width came out a fraction of a pixel,
  which the engine's line breaker truncates (`0x0045A2F0`) and its Draw does not
  (`0x0045A850`), so full lines were drawn 6 to 24 px wider than the 688 px row they were
  broken for. Original Font, whose TXI alone was scaled, had the same fractional widths and
  cut "would" and "who" off the same rows. The module now makes each cell again at its
  drawn size on whole pixels, in a power-of-two square, each new texel the average of the
  old ones it covers, shrinking or growing (`src/controller-native/K1AtlasAtSize.h`, which
  replaces `K1AtlasCompact.h` and `FitAtlas`): for HD Original in every code page, for
  Original Font, and for Modded Font from Override; saving a new text size remakes Original
  Font's too (`FitFonts`). Cached fonts are made again once (new names). `Test-AtlasAtSize`
  (quick group, replacing `Test-AtlasCompact`) checks 1,053 atlases, Original Font's grown
  to 2.53 times among them; `Test-OverrideFontMetrics` and `Test-TextOptions` follow the
  change. Seen in the test game: at 800x600 and 3440x1440 the five-line reply fixture wraps
  inside its rows in both fonts, its letters on whole pixels; Original Font at 3440x1440 is
  as sharp as the card drew it (linear growing, tried first, blurred it). The build's
  caption measure keeps the whole-atlas widths: with the new ones no Controller Layout
  caption sized for one line overflows in any of the 66 sets (the tightest keeps 8 px).
  Not checked: the Mac. The account is in
  [`docs/ingame-text-options.md`](docs/ingame-text-options.md), section 5, "Correction:
  letters off their line, lines past their row".
- **Restore Original leaves no Modern Driver Compatibility files behind.** K1DC writes
  `K1DriverCompat.ini` and `logs\K1DriverCompat.log` beside the game while it runs, and a
  restore left both, the only files of a played game it kept (found on 2026-12-08 on a GOG
  game). An install with KMRP's own runtime now records each of them, and `logs`, that is not
  there yet (a `k1dc` row in `KMRP\kpm.manifest`); a reinstall keeps them and their rows, so
  edited settings survive it, and Restore Original or a failed install's rollback removes
  them, and `logs` once empty. A copy that was there before KMRP is the player's and stays.
  Older installs have no such rows, so their restore still leaves the two files.
  `Test-InstallerPatch.ps1` cases 8 and 9 check both kinds; seen on the GOG game too.
- **The sound code audited before 1.6.1 (issue 117).** Every part of the EAX, KMRP Reverb
  and Headphones 3D code was read again on 2026-12-07; the findings, the fixes and what is
  still untested are in [`docs/audio-audit-1.6.1.md`](docs/audio-audit-1.6.1.md). What
  changed:
  - **Rooms measured right.** A room model's parts were placed but never turned, so in 631 of
    1,219 room models some walls and ceilings were measured where they are not; and a room's
    height was the median of every surface facing down above its floor, so outer shells and
    upper storeys counted (the Star Forge's `m45aa_04a` came out 77.8 m high). Parts are now
    turned, and the ceiling is the first surface over each square metre of floor. The map
    was made again: 693 closed rooms (718 before), median decay 1.27 s (1.41), the Enclave's
    tall halls 3.8 to 4.2 s (4.7). "Riverbed" textures are rock, not cloth.
  - **The doorway blend at corners.** Where a third room's doorway is near (the Enclave's
    02g, 02f and 04a), that room's share no longer falls from 0.40 to nothing in one step.
  - **A mixed room's values stay inside EAX's limits.** A blend of three or four rooms could
    land a hair past a limit, and OpenAL Soft then refused the whole room.
  - **A WAV KMRP cannot play is silent**, never the voice's previous sound; mono WAVs saved
    as WAVE_FORMAT_EXTENSIBLE (as some mods have) now play; a corrupt size can no longer
    hang the sound; data that is not a whole number of samples is cut, not refused.
  - **Advanced Sound.** Default with EAX Off now shows Headphones 3D and sets it to Auto. F8
    with the screen open changes the Reverb row too. A change to a row hidden by EAX Off is
    not kept. Choosing Auto where On was saved but cannot be had is kept. A mistyped
    `Reverb` value reads as KMRP, the default. F8 says "EAX is not available" when KMRP's
    EAX cannot work. The new rows' arrows keep the focus in their own row.
  - **Smaller things.** "Takes effect when the game starts again" no longer stays after the
    change took effect; a failed device reopen keeps the old output's description; with
    every output gone, one log line instead of one a second; the room line in
    `kmrp-kpm.log` no longer repeats with every creature count; a failed worker start or
    allocation can no longer throw into the game. `soft_oal.dll`'s own libraries come only
    from `KMRP\` and the system folder. The installed licence file says what it covers and
    where the source is. A download with a wrong hash is deleted.
  - **Checked:** 30 of 30 CI tests, two of them new (`Test-WavImage`, `Test-RoomModel`, whose
    synthetic rooms fail 8 checks on the old code). A second, independent read of the change
    found four more defects, fixed: one of them the new Headphones 3D rule saving Auto over
    a saved On when the output changed with the screen open. In the test game: Default, F8 with the
    screen open, a mistyped value and a hidden change, at 3440x1440 and 1920x1080. **Not
    heard:** nobody has listened to the new map or the corner blend yet.
- **EAX in a game Kotor Patch Manager already manages (issue 117).** KMRP's installer wrote
  OpenAL Soft (`KMRP\soft_oal.dll` and its licence) only when it installed its own engine, so
  in a game KPM manages the game found no EAX 3 sound and fell back to Off. Both routes now
  write it; a `soft_oal.dll` the player put there is still kept, and Restore still removes
  only what KMRP wrote. A room measure that is not a finite positive number (a mod's broken
  geometry) now leaves that room the game's own reverb, and a doorway pull whose weight is not
  finite is left out of the blend, instead of sending values OpenAL Soft refuses. Five new tests run the code the module runs, not copies of it: the reverb rows
  against every EAX limit and the game's 24 rows byte for byte, the Advanced Sound states,
  the WAV voices on the real OpenAL Soft, the installer with and without a player's own
  `soft_oal.dll`, and the measuring thread's queue. Details in
  [`docs/audio-audit-1.6.1.md`](docs/audio-audit-1.6.1.md), **Follow-up**.
- **The rooms' hum no longer swells under KMRP Reverb (issue 117).** Three of the game's room
  types (Living Room, Carpeted Hallway, Padded Cell) keep almost nothing but the lows in their
  reverb, so making their reverb as loud as chosen raised their lows about 12 dB past it, and
  every room's lows 1 to 4.5 dB; and a far sound's reverb did not fade with its distance, so every
  looping hum in an area reached the reverb nearly whole. Each room type's lows are now held to
  the level chosen (a low shelf measured on OpenAL Soft itself, `tools/measure_reverb_rows.py`),
  and beyond a sound's minimum distance its reverb falls with it. Standard Reverb is unchanged.
  Measured, not heard yet: in `m02af_01a` the lows of the reverb fell 15 dB, and a sound 16 m away
  now sends 12 dB less to it.
- **KMRP Reverb has every room from the first moment (issue 117).** A room's first reverb could
  count its placeables as absorbing nothing, because `placeables.2da` was read only when the first
  room was worked out, on the measuring thread; its next figures, up to a second later, had them.
  The table and any placeable model a mod adds are now read from the main menu, and whatever is
  still missing when a room needs it is read there and then. The map also lacked the 314 rooms
  whose files give nothing to measure (no walkmesh, or none of it walkable), so their doorways
  were read in the game as the player came near; it now holds all 1,283 rooms of the game's
  layouts, those with a zeroed shape that keeps the game's reverb, and the map's maker stops if
  a layout's room is missing. A mod's rooms are measured together on the area's first frame,
  about 4 ms each. Nothing changes in what is heard once the figures are in; Standard Reverb is
  unchanged.
- **The debug menus' panel on the screen.** `assets/override-3440x1440/debug.gui`, loaded only
  by the developers' debug menus (Create Item, and the powers, feats and skills one), had a
  root of (790, 300, 3440, 840): stretched to the screen's width, it passed the right edge,
  and `CSWGuiPanel::Draw` (`0x0040B760`) skips such a panel. It now has the game's own shape,
  the 640x480 file scaled 3 times and placed in the centred 4:3 area like the other gold
  screens: root (1063, 300, 1320, 840), list (15, 75, 1290, 750), its scroll bar
  (15, 75, 30, 750), build label (15, 15, 1290, 60). `Test-LiveLayout.py` no longer leaves
  the file out of its "root fits the screen" check, and `macos/tools/kmrp-livelayout-table.h`
  was made again. Not seen in play: the menus need the game's debug mode.
- **A crash with the Xbox-style HUD while the pad is on a target's actions.** A player's game
  crashed five times on 2026-11-26 at `0x00685840` (`CSWGuiMainInterfaceAction::IsActive`).
  To keep the target's name in the name bar, the HUD set the target menu's named slot
  (+0x1AEB) to -1 and called `SetTarget` (`0x00685CB0`). That routine reads the slot's
  buttons before it checks that the slot is not negative, so it read memory before the menu,
  and that player's PC had nothing mapped there. The HUD now names the focused slot and sets
  that slot's list count to 0 for the one call. This is in 1.6.0 and 1.6.1 (since `1e10257`,
  2026-10-05); the workaround there is `[Hud] Style=PC` in `KMRP\controller.ini`. The Mac copy
  is changed the same way, not built there (handoff item 156).
- **Eight more crash risks of the same kind, found by reading all the native code
  ([`docs/crash-audit-2026-12.md`](docs/crash-audit-2026-12.md)).** None has been seen in a
  crash; each was traced in the source and the engine.
  - The D-pad on the Abilities screen with an empty Powers or Feats list: the game's list
    routine (`0x006CDD80`) never checks for empty, so the press is now spent.
  - The pad's state block is made in the same input call that announces the pad, not a frame
    later.
  - The background thread no longer remakes a size's folder that the game is already reading.
  - Out of memory while making a size or a font is logged and refused, no longer an exception
    through the game.
  - A badge is no longer filed into a screen that loading a save has destroyed.
  - After a resolution change, the font reload can no longer free the glyph data that the
    game's fonts still use. **The same after a change of Text Size or font** (2026-12-06): the
    text options page reloads every font's TXI the same way (`ReloadFonts`,
    `K1TextOptions.cpp`), a second copy the audit missed, found while checking the Mac for
    the same risks. In game (2026-12-06) Original Font crashed on a Text Size step with the old code and
    with the first version of this fix, and a second version left all text blank.
    The engine's TXI load takes one of two paths. A texture just reset (a change of font)
    looks its TXI up again; parsing that in place could free the fonts' object or overrun a
    coordinate list that shrinks. A texture not reset (a change of size alone) parses the
    TXI it stored at its first load into the object as it is, crashes on a null one, and
    cannot read coordinates at all. Both sites now go through one routine,
    `K1FontInfoReload.h`: a reset texture's load gets a fresh object, swapped in only when it
    read glyphs, so a font whose `.txi` is missing or has no glyphs keeps its metrics; a
    texture not reset is not loaded, only has its measures scaled by KMRP's hook, as the
    load would have done, and keeps its glyphs. Seen in game: HD and Original Font, size
    steps up and down and font switches, text right at every step. `Test-TextOptions`
    models both paths and fails on each earlier version.
  - Rumble makes no engine call on the character during load screens and fades.
  - The controller patch's first unpack is locked against the movie thread.

  **Tested:** both modules compile, and the 39 quick tests pass (the engine's delete is now
  named once, in `K1EngineAddresses.h`, as `Test-EngineAddresses` asks). **Not yet seen in
  game.**
- **X confirms the party selection, as on the Xbox (issue 111).** A adds or removes the
  focused member and X presses OK from any focus. Until now OK was A, and only while OK held
  the focus. The panel is a new `K1_OK_BUTTONS` row (`BTN_DONE`, `+0x28B0`), and its badge is
  X (`kmrpx_ptyok`, was `kmrpa_ptyok`, shown always rather than on focus;
  `K1ControllerBadgeShapes.inc` regenerated). This follows issue 49's decision, the original
  Xbox controls everywhere. The Mac's controller patch has the old badge (handoff item 154).
  **Tested:** `Test-ControllerPromptAssets`, `Test-ControllerKpatch` and `Test-BadgeShape`.
  **Not yet seen in game.**
- **A controller badge is dimmed while the game has its button disabled (issue 110).**
  Level-up's first screen disables Back (`CSWGuiLevelUpPanel::OnPanelAdded`, `0x006EE6C0`),
  and the game has never allowed backing out there, with a mouse either. But its B badge was
  drawn at full brightness, promising a way back that does not exist. Every frame, a badge on
  a label of its own now takes the shade Pazaak's badges already used (0.4) while its button's
  enabled bit, the one `CSWGuiControl::SetEnabled` (`0x004176A0`) writes, is clear
  (`SyncK1BadgeOverlays`, `K1XboxControls.cpp`). This applies to every screen, not only
  level-up. **Tested:** the controller module builds. **Not yet seen in game:** level up with
  a pad: B is dim on the first screen and bright from the second; Pazaak's Play and Flip dim
  as before; badges on enabled buttons are unchanged.
- **Mines can be chosen in combat on the Xbox-style HUD (issue 113).** The third place
  shows the target's grenades while it offers any and the character's mines otherwise, so in a
  fight the mines could not be reached. The mines are now joined to the end of the grenade
  list, as the medical items and the other items are joined (`KmrpXboxHudListsK1`,
  `K1XboxHud.cpp`). The Xbox manual's fourth icon is "for offensive items like grenades", and
  mines are offensive items. A joined mine keeps its own routine and object, and the game's
  target menu (`UseAction`, `0x00689610`) calls the chosen entry's routine on that object with
  the character, so it is laid as from the personal row. **Tested:** the controller module
  builds. **Not yet seen in game:** in a fight with grenades and mines, the third place lists
  the grenades and then the mines, and a mine is laid.
- **The PC HUD's queued combat actions are in the game's order again (issue 125).** The next
  action stood furthest from the current one and the last nearest. In KMRP's 3440x1440 HUD,
  `mipc210x7.gui`, `LBL_QUEUE1` was at 1616 and `LBL_QUEUE3` at 1680; the game's own
  `mipc28x6.gui` steps left from the current action (418, 386, 368, 350). The two left edges
  are swapped in place in `assets/override-3440x1440/mipc210x7.gui`, and the module's table,
  `K1PcHudLayout.inc`, is generated again from it (`tools/build_pc_hud.py`), so it holds at
  every size. **Tested:** `Test-HudOptions` now checks the order; it fails on the old table.
  **Not yet seen in game:** queue three actions; the next one stands beside the current one.
- **Fixes from the December 2026 code audit** (`docs/audit-2026-12-findings.md`, F-01 to
  F-17). Each was rechecked against the current source before it was changed, and every other
  place with the same pattern was searched for.
  - **Steam start:** the in-memory applier also waits while a paused thread will *return*
    into a run it is about to write, not only while it is inside one (F-02). It reads each
    paused thread's stack for return addresses into the runs, checked as following a call.
    `Test-ApplierThreads.py` parks a real thread in a function called from a stand-in run.
  - **Start-up under the loader lock:** the removal of old cache folders in `%TEMP%` moved
    out of `DllMain` to a background thread (F-01, partly; the rest is listed in the tracker).
  - **Crash record:** a filter that replaced KMRP's and was then replaced again is no longer
    skipped; every replaced filter is called once, newest first (F-13). `Test-CrashRecord.py`
    has a `chained` case with three filters.
  - **Size checks done in 64 bits:** the pack's TGA filter (F-16) and the font atlas fit, which
    now also refuses an atlas wider or taller than 65,535 px or larger than 64 MB.
  - **Four 64 KB path buffers on the stack** of a function the controller module calls every
    frame are now heap strings (F-12).
  - **SDL loaded all or none:** a `kmrp-sdl3.dll` missing a function leaves no pointer into it
    after it is freed (F-14; it was unreachable). The Mac copy has the same change, item 149
    of the Mac handoff.
  - **Symbols:** both modules are built with `/Z7` and linked with `/DEBUG`, `/OPT:REF`,
    `/OPT:ICF` and `/PDBALTPATH`, so the DLLs stay reproducible; the build copies their PDBs
    and maps to `dist\symbols\<version>\` (F-06, PDB part).
  - **Build tools found in one place:** `tools/find_vcvars.cmd` (`KMRP_VCVARS`, then this
    PC's Build Tools, then `vswhere`) replaces the path written into two module builds, four
    test scripts, `toolchain_identity.cmd`, the KPM runtime build, the Linux installer script
    and 30 Python tests (`tools/vcvars.py`).
  - **Tests in CI:** `run_regression.py --group ci` runs the 25 tests that need only the
    source and a compiler, and a new `windows-tests` job runs it (F-07). The runner had no row
    for `Test-CrashRecord` and stopped at once; it now lists it, `Test-LinuxDisplay` and
    `Test-ApplierThreads` (F-17). `runtime_relayout_harness.cpp` checks that a second change
    to the same size lands where the first did (F-04).
  - **Docs:** the controller module's README describes the folder as it is (F-09); its old
    module hash history moved to `docs/history/controller-module-hashes.md`.
  - **Not yet seen in game:** the Steam start, the cache sweep and the PDB build.

- **A solid black bar behind the HUD's top-right buttons at 4:3 sizes.** `lbl_mileftbot.tga`
  draws a box behind each of the eight menu buttons (Equipment to Options), with gaps
  between them. At every 4:3 size it drew one solid bar instead, which showed black between
  the buttons.
  - **Cause:** the build drew this texture for each size from that size's own HUD file,
    `mipc28x6.gui`. Since 2026-10-18 the module places the buttons itself, from the
    3440x1440 HUD scaled to the screen (`K1PcHud.cpp`, with HUD Size), and no longer where
    that file puts them. In every 4:3 file the buttons overlap by 1 to 3 px, as in the
    game's own 800x600 file, so the boxes joined into one bar. At 1600x1200 the texture was
    97.6% opaque, with alpha 0 only in its two end margins, while the placed buttons are
    53 px wide with 9 px gaps. At widescreen sizes the boxes had gaps but were too narrow:
    about 8% at 1920x1080.
  - **Fix:** one texture for every size, drawn from the same 3440x1440 HUD the module's
    table comes from (`assets/override-3440x1440/mipc210x7.gui`): eight 64 px boxes 75 px
    apart on a 597 px strip. It ships once with the common files. The build stops if the
    committed copy is not drawn from that HUD, and `Test-HudOptions.py` checks it with
    `tools/build_menubg_texture.py --check`. The copy committed until now dated from the
    first commit and did not match that HUD either.
  - **Also:** `gui-blend.bin` is version 7. It no longer carries the HUD's buttons, and the
    blend helper (`macos/tools/kmrp-guiblend.c`, which the module and the Mac use) and the
    installer's `GuiBlend.cs` no longer draw this texture for a size.
  - **Tested:** the full build passes (10:50). Its `override-common.zip` holds the new
    texture, byte for byte the one drawn from the HUD, and none of the 66 size archives has
    its own. The texture is transparent in 146 of its 1024 columns, where 1600x1200's was in
    16. `Test-HudOptions.py`, `Test-GuiBlendHelper.py` (helper against the Python blend at 24
    sizes, 45 anchors rebuilt byte for byte, `GuiBlend.cs` against the helper at 369 sizes)
    and `Test-NativeAssetsBank.py` pass. That last test's share of set files left to the
    helper is now "more than half" instead of "more than 60%": the shared texture took 62
    left-out files from the sets, 61% before and 58% after. **Not yet seen in game.**
  - **Issue 128 (2026-12-07):** a player at 3840x2160 saw each box beside its button
    rather than behind it. The fix above is the answer: with 1.6's per-size texture placed
    at their HUD (4K, HUD Size about 65%), the boxes drift from 8 to 10 px left at the first
    buttons to 6 to 10 px right at the last, which is the drift in their screenshot. With
    the shared texture, the KPM test game at 3440x1440 and HUD Size 97% (the same pixel
    size as 4K at 65%: buttons 116 px wide, 145.6 px apart) shows the black 3 px past each
    frame on both sides of every button.

- **The shapes behind the four action slots now sit centred on them (issue 128).**
  `lbl_mimidbot.tga`, which `LBL_MOULDING3` stretches behind `BTN_ACTION0` to `3`, draws
  one dark capsule per slot. Its art had gaps of 30, 24 and 30 texture pixels, made for the
  game's own spacing; the module places the slots evenly (74 px wide, 94 px apart on a
  356 px strip, from the same 3440x1440 HUD), so the shapes sat off their slots by -1.7,
  +1.6, -0.6 and +2.7 px at 3440x1440 and 50%, about twice that at 4K with a larger HUD.
  - **Fix:** `tools/fit_action_strip_texture.py` moves each shape, whole and unchanged
    (byte for byte, checked), to centre it on its slot, to the nearest texture pixel
    (moves 1, -2, 0 and -3 of 384). `Test-HudOptions.py` runs it with `--check`, and the
    build stops if the committed copy is not centred (`prepare_universal_resources.py`).
  - **Tested in game:** the KPM test game at 3440x1440, HUD Size 97%, the texture put in
    its Override for the run. Before, the black reached 2 to 5 px past slot 4's right edge;
    after, none, and the columns just outside slot 1's left, slot 2's right and slot 4's
    right edges are as bright as the open background beside them. Not yet in a build.

- **Linux AppImage on a Steam Deck: "This display reports no resolution KMRP can use"
  (issue 102).** The Deck's panel is a portrait 800x1280 that SteamOS turns to 1280x800; the
  kernel's mode list, and xrandr's on X11, name only 800x1280, so that was the one size
  offered, and KMRP covers no portrait shape. `LinuxDisplay` now reads every mode taller than
  it is wide as its landscape size, in both sources, so a Deck offers and starts at 1280x800
  in desktop mode and in game mode. Ordinary monitors are unchanged. Measured with the new
  `testing/regression/Test-LinuxDisplay.py` on eight recorded displays: 1.6.0 fails the four
  Deck cases, the beta passes all eight. The Deck recordings are built from its known panel,
  not read off a real Deck; not yet tested on one. The "Steam Deck" case recorded for issue 72
  had a landscape panel, which is why this passed before (correction in
  `docs/linux-appimage-installer.md`).

| File | Bytes | SHA-256 |
| --- | --- | --- |
| `KMRP-Linux-1.6.1-beta.1-x86_64.AppImage` | 70,195,704 | `B172C17BD51AA75ED84C24688A674342AE40632B2CA1B79E87126148CD329D7D` |

Built 2026-11-14 from `2497b9d` with these changes uncommitted.

- **Controller: X is Assemble on the workbench (issue 104).** With a pad, upgrades could be
  put into an item's slots but never applied: A added them, B cancelled them, and only the
  mouse reached Assemble. The game marks `BTN_ASSEMBLE` as one the D-pad never lands on
  (`CSWGuiUpgrade`'s constructor, `0x006C6B60`), and the screen's own handler
  (`0x006C6A80`) answers only B (`0x28`, `0x2E`: close the upgrade list, else cancel) and
  the description scroll (`0x39`, `0x3A`), so the pad's A always went to the focused slot or
  upgrade (read from the game's code: the constructor and the handler named
  above). X now presses Assemble wherever the focus is, as it presses
  OK on Advanced Graphics (`K1_OK_BUTTONS` in `K1NativeJoystick.cpp`: panel `0x00757298`,
  button `+0x2AA0`), and Assemble's badge is X (`kmrpx_upgasm`, was `kmrpa_upgasm`, a
  button A never reached). Assemble's click runs `OnAssemble` (`0x006C6190`), which finishes
  the upgrade and closes the screen. `K1_UPGRADE_PANEL_VTABLE` moved to
  `K1EngineAddresses.h`, now that two files name it. The same change is made in the Mac's
  controller patch (`kOkButtons` in `macos/patches/kmrp-controller/gui.cpp`, `CSWGuiUpgrade`
  `+0x3638`; `prompts.cpp`), not built or run there (Mac handoff item 145).
  `Test-ControllerKpatch.py`, `Test-ControllerPromptAssets.py`, `Test-EngineAddresses.py` and
  `Test-ButtonRemap.py` pass on a full build. **Seen working in the game by the maintainer,
  2026-11-14, at 3440x1440** (Windows, the controller module swapped into the Steam game):
  X assembled a lightsaber and its badge said X. Not in 1.6.1-beta.1, which was built before
  it.
- **The workbench's lightsaber description sat against its frame.** Found in the same play
  test: on the upgrade screen for a lightsaber the description's text started about 3 to 7
  px right of and 3 to 5 px below the frame's inner edge, against about 15 and 22 px on the
  item list before it (measured on the maintainer's screenshots, at 3440x1440). On both
  screens the text starts about 4 px right of and 20 px below its list box's corner; the
  difference was the box. The item list's `LB_DESCRIPTION` (1778, 212) sits about 10 px right
  of and 11 px below its frame's inner edge, but the lightsaber screen's `LB_DESC_LS` sat at
  (1768, 198), level with its frame `LBL_DESCBG_LS` (1758, 198, the `lbl_wupgradeb1` art). In
  the gold `assets/override-3440x1440/upgrade.gui` it is now 1780, 216, 1375 x 996 (was 1768,
  198, 1387 x 1014): the item list's inset, its right and bottom edges where they were; four
  bytes of the file changed. `macos/tools/kmrp-livelayout-table.h`, regenerated by
  `tools/build_live_layout.py`, changes in that one row, so every size follows. The other
  upgrade screen's `LB_DESC` (1791, 217 in `LBL_DESCBG` at 1758, 195) already sits further in
  than the item list's and is left as it is. `Test-LiveLayout.py`, `Test-ControllerKpatch.py`,
  `Test-ControllerPromptAssets.py` and `Test-KpatchSource.py` pass on a full build. **Not seen
  in the game.**
- **Equipment: the item list's rows grew on every slot change until only "None" was left
  (issue 106, reported on a Steam Deck).** It happens with the menu Text Size above 50%. The
  equipment screen refills its list on every slot change with the same row objects, and has
  the list give each row back its saved extent first (`CSWGuiListBox::AddControls` with
  restore extents on, `0x006B985A` in the GOG executable; `ClearControls` and `AddControls`
  read from the game's code). That saved extent held the height
  `K1TextRows.cpp` had given the row. A row that had left the list was forgotten, so it came
  back with the grown height as its authored one, and the room for the larger icon
  (`IconMinimum`) was added on top again: at 65% the rows went 109, 134, 159 px and on from a
  native 84, one icon difference per visit. `K1TextRows.cpp` now keeps a row's state after it
  leaves its list, until it comes back or is destroyed, and treats a saved height it gave the
  row itself as its own, so a returning row keeps its native baseline. The same change is made
  in the Mac's `macos/patches/kmrp-layout/text_rows.cpp`, not built or run there (Mac handoff
  item 146). `NativeTextRowsHarness.cpp` gains the equipment refill, with and without the
  restore, at 65% and back at 50%; it fails on the old code and passes now.
  `Test-TextRows.py` and `Test-TextLayoutRows.py` pass, and the native runtime module builds.
  **Not seen in the game.** *Since 2026-12-07* the other screens that refill a list with the
  same rows are checked too: the inventory's filters, the store's sale and purchase lists,
  the skills tab and the level-up charts. The harness runs each, with and without the
  restore, ten times at 65% and back at 50%; all keep their heights, and the inventory case
  fails when the fix is taken out. The table of callers is in
  [`docs/1.6.1-issue-fixes.md`](docs/1.6.1-issue-fixes.md), issue 106. *Seen in game on
  2026-12-07* at 65% and 3440x1440: the inventory's six filters cycled, the store's lists
  switched eleven times, the abilities tab's skills, feats and powers cycled twice, and the
  level-up power chart opened four times; every row kept its height and place.

- **The credits at the game's own size and place (issue 103).** KMRP drew the credits
  twice the game's size, at the top of the screen, and the blocks that scroll ran faster
  than the game's. Measured on the Movies tab's credits, KMRP at 3440x1440 against the
  unmodded game in a 960-line window, as shares of the screen's height:

  | | Unmodded game | KMRP before | KMRP now |
  | --- | --- | --- | --- |
  | Line pitch | 0.0396 (38 px at 960) | 0.0792 (114 px at 1440) | 0.0396 |
  | "- BIOWARE -" (a block shown still) | 0.485 | at the top | 0.486 |
  | A still block's last line | 0.625 | at the top | 0.625 |
  | A scrolling block | starts below the list, 0.104 a second | starts at the top, 0.156 a second | starts below the list, 0.093 a second |

  Three causes, three changes:
  - **Font size.** The game draws a credits font at its `fontheight` times 100 times the
    screen's height over 480 (`fnt_credits` and `fnt_creditsb` 0.19, `fnt_creditsa` 0.14).
    KMRP sized the three like every other font. Their size is now taken as at 720 lines and
    drawn at the screen's height over 480 (`K1RuntimeAssets.cpp`, `FontSizes`).
  - **The row.** The credits list has one row, a label the engine keeps as tall as the list:
    it centres a still block in it, and puts a row's height of empty lines before a block
    that scrolls. KMRP's row adapter sized that row to its text (66 px for "- BIOWARE -"),
    so the still block stood at the top and the padding shrank to a few lines. The adapter
    now leaves the credits' list alone (`K1TextRows.cpp`, `CreditsList`).
  - **The padding.** KMRP's executable strips the newlines a GUI text begins with (the text
    setter at `0x00415E0D`), for item descriptions that open with a blank line, and that
    stripped the scrolling blocks' padding too. A new hook (`0x0068F53B`,
    `KmrpCreditsTextK1`) puts a space before a credits text that starts with a newline, so
    the number of lines is the same and nothing is stripped.

  **Seen in game** (2026-12-06, the KPM test game at 3440x1440): the measures in the table's
  last column, still blocks still, as in the game. The scrolling speed (0.093 against 0.104)
  was not explained. The list's width is still the live layout's, wider than the game's
  4:3 column; the lines are centred, so the text stands where the game's does.
- **The minimap's arrow on the Xbox-style HUD (issue 66).** The engine centres the party
  leader's arrow (`LBL_ARROW`) in the map once, in the HUD's constructor, and never again,
  so on the Xbox-style HUD, whose map is moved and resized, the arrow kept the PC layout's
  size and place. The HUD now sizes the arrow and centres it, and gives the PC layout its
  own back. **Seen in game** (2026-12-06, the KPM test game, HUD Size default), read from
  memory, at the share used then (48 of 270): at 3440x1440 the map's window is 270x270 and
  the arrow 48x48 at (111, 111); at 1280x720 the window is 135x135 and the arrow 24x24 at
  (55, 55). The map's picture is magnified to the window at both (the window over 120), so
  the 720p minimap enlarged twice matches the 1440p one: the same rooms, the arrow the same
  size among them. Other HUD Sizes were not looked at.
- **The map arrow and markers at the game's proportions (issue 66).** At the maintainer's
  request (2026-12-06), "the same map to arrow and points ratio as vanilla":
  - The minimap's arrow, on both HUDs, is the game's share of the map's window, 32 of 120
    (`LBL_ARROW` in `LBL_MAPVIEW` in every one of the game's HUD files). KMRP's layout
    kept the 3440x1440 file's 48 of 270, two thirds of that. At 3440x1440 the arrow is now
    72 px in the 270 px window, at 1280x720 36 in 135.
  - The Map screen's markers (the notes, the party and the player's arrow) are the game's
    share of the map's height: the map is half the screen's height tall, so the factor is
    (H // 2) / 256, where it was max(1, H / 720), 0.71 of that share. At 3440x1440 the
    arrow is 90 px (was 64), the selected note 56 (40), the other notes 39 (28), the party
    45 (32); at 1280x720 45, 28, 20 and 22, where they were the game's own sizes.
  - The map's picture keeps its width of half the screen's, so on screens wider than 16:9
    it is wider than the game's 440:256 shape (1.39 times at 21:9). The maintainer chose to
    keep that the same day ("no one complained").
  - **Seen in game** (2026-12-06, the KPM test game reset and installed with this build's
    installer, Xbox-style HUD, HUD Size default), read from memory and screenshots: at
    3440x1440 the minimap's window 270 px and the arrow 72 px at (99, 99); at 1280x720 135
    and 36 at (49, 49), 32/120 of it at both. On the Map screen every note and the arrow on
    its room; the selected note's ring 48 px at 3440x1440 (34 before) and 24 at 1280x720 (18
    before), 0.0686 of the map's height at both.

  This factor is close to one tried and dropped in 1.5 as "too large" (3.36 at 3440x1440,
  from the map's width). That one followed the stretched width; this one follows the
  height, which keeps the game's look in the map's height.
- **RB during a level-up changed the character under it (issue 112).** The pad's
  previous and next character worked on any shown screen that has them, wherever it stood.
  During a level-up the Character screen stays shown behind the level-up panels, so RB
  changed the character in the middle of the level-up, and the choices were then refused
  or given to someone else. The module now asks only the screen in front, by the engine's
  own rule (`CSWGuiManager::IsPanelOnTop`, `0x0040ADF0`: the last modal panel that is not
  fading, and only with none, the last such panel of the whole list), or the tab's screen
  when the in-game menu's tab strip is in front. **Seen in game** (2026-12-06, the KPM test
  game, Xbox controls): RB on the Character screen still changes the character (Aaryn Sora
  to Bastila), and with Script Selection open over the Character screen (X) RB changes
  nothing (Bastila before and after). The level-up itself was not reached (no level was
  pending in the test save), and the old build was not tried the same way. Whether this is
  what the reporter met is not known.
- **A on Pazaak's End Turn or Stand did nothing at random (issue 118).** The pad pressed a
  table button by calling its handler with the button. Given a button, `HandleContinue`
  and `HandleStand` return at once unless its `+0x4C` is set, and `+0x4C` is the value of
  the button's last input event: only a mouse click writes it, and the table is made in
  memory that is not cleared, so with the pad alone the press worked or not by chance. The
  handler is now given no control, as the game's own calls give it. A button counts as
  enabled by bit `0x08` (what `SetEnabled` writes); `0x20` only means the mouse ignores it.
  `pazaak_actions_harness.cpp` gains the case; `Test-PazaakActions.py` fails on the old code
  and passes on the new. *Seen in game on 2026-12-07*, with the pad alone: A End Turn
  and Y Stand each worked on the first press.
- **Stealth or a mine from the target's row started a fight (Xbox-style HUD).** Stealth,
  and the mines joined after the target's grenades (issue 113), are used through the target
  menu's use routine (`0x00689610`). With a hostile targeted out of combat, that routine
  marks the use as an attack, shows "COMBAT MODE engaged" and attacks the target after the
  entry's own routine, so the Stealth ended at once. Two new hooks in that routine
  (`0x006896E9`, `0x0068979B`) give a joined entry the target kind "none" for those tests
  and put the kind back after it. The target's own grenades are used as before. **Not seen
  in game** (it needs a hostile in sight out of combat).
- **A change of resolution after a change of Text Size or font drew text with the old size's
  glyph places.** After KMRP's own reload for a change of Text Size or font, a font's
  texture kept its TXI-loaded flag set, because no picture load followed to clear it. A
  change of resolution after that only rescaled the old metrics, and the new size's atlas
  was drawn with the old size's coordinates. The resolution reload now clears the flag
  before it loads (`K1RuntimeResolution.cpp`). **Not seen in game.**
- **Lists, their scroll bars and the message popup agree on when a list is too tall.**
  KMRP's executable changes (gold v11) made the list layout (`OrganizeControls`,
  `0x0041B339`, `0x0041B3AE`) call a list too tall by its item height alone, where the game
  adds the padding. Nine other copies of the game's test kept the padding: the list's own
  `IsOversized` (`0x0041A290`) and `Draw` (`0x0041A47D`), the message popup's sizing
  (`FixMessageLabel`, `0x00625667`, `0x006256A0`, `0x00625739`, `0x006257BD`), and the
  description boxes of the in-game options, the store and the quick-or-custom panel
  (`SetDescription`, `0x006AB0D9`, `0x006C0742`, `0x006F0964`), which decide whether a scroll
  bar shows. A list could be laid out as fitting while its scroll bar or the popup's size
  said it did not. All nine now take the item height alone (`src/engine/windows-sites.json`,
  75 records), and so does KMRP's own popup fit (`K1PopupFit.cpp`), which also fits the
  message to its text plus the padding. No branch lands inside the changed bytes (checked on
  the clean executable). `Test-WindowsEngineSource.py` passes. *Seen in game on
  2026-12-07* at 3440x1440: seven short popups fit their text, and the in-game options,
  store and inventory descriptions show the list's own scroll bar as before (drawn full when
  the text fits). A popup long enough to scroll was not reached.
- **A texture reference leaked on every look at a picture's size.** Reading a picture's size
  (the Pazaak card strip, the class-selection art, the Pazaak setup picture, and drawn
  captions' pictures in `K1TextLayout.cpp`) asked the game for a new texture reference
  (`0x00423A60`, 0x18 bytes each) and never gave it back, some of them every frame. They are
  released now through the game's own `AurTextureRelease` (`0x00420D70`), by
  `K1CaptionInk::TextureRef`.
- **One click sound for a pad press.** A on a screen's default button, on OK, Cancel or
  Pazaak's Play, and stepping a row of choices played the button's own click (the game's
  button plays it for a press) and a second one from KMRP (three for Pazaak's Play). KMRP's
  extra sounds are removed. Recorded from the game's sound output on 2026-12-07: one click
  for A and B on menus and for OK, Cancel, Pazaak's Wager and Play. The previous module
  recorded the same for these, as the copies started in the same frame; it differed only
  for Play pressed while disabled (next entry).
- **A pad press no longer presses a button the game has disabled.** KMRP read bit `0x20` of a
  control's flags as "disabled"; that bit only makes the mouse pass over it. The game's
  disabled state is bit `0x08` cleared (`SetEnabled`), so A could press Pazaak's Play before
  ten cards were chosen and bring up "choose your cards", which a mouse cannot. A press now
  needs the control visible and enabled, and not passed over by the mouse.
  `Test-PazaakActions.py` gains the disabled card. *Seen in game on 2026-12-07*: with no
  cards and with nine, A on Play does nothing; with ten it asks to confirm. The previous
  module brought up the ten-cards message.
- **Free look's exit by the left stick asks what the game asks.** KMRP left free look when
  the input class was 4; the game's own exit (`0x00621859`) tests the camera's mode byte
  (`+0x6D`) for 5. KMRP now sends the exit only when that byte is 5. *Seen in game on
  2026-12-07*: R3 enters free look (the byte reads 5), R3 and a left-stick push both leave
  it (3), and LT and RT still cycle targets.
- **Rumble: a blank `RumbleCutOff` is 10 m.** `LookUpRumble` ignored whether the 2DA had a
  value, so a blank cutoff read as 0, and in Enhanced mode such a pattern played at full
  strength at any distance. A cutoff not found is now the game's default, 10 m, as on the Mac.
- **A controller cue whose control ID was taken replaced that control.** Binding a cue label
  into a panel's control list (`InitControl`, `0x0040B930`) writes over whatever holds that
  index. A taken index is now given back to its control and the label deleted, and a label
  whose tag is not in the layout is deleted too, where it leaked.
- **Drawn button fills inset like the game's border.** With a border's `DIMENSION` 0 and a
  corner image, the game insets by the corner image's own size; KMRP inset by 0, so a drawn
  fill was the corners' width too large on each side. `K1ButtonFillInset` now takes the
  corner's width. Pazaak's Add Card (an activated button) and a toggle button now get their
  exact-size pictures too, where they fell back to the stretched one. *Seen in game on
  2026-12-07*: the Add Card badge shows, and the party-selection portraits and focus frame
  look as before.
- **The HUD's tallest description measured its string's buffer, not its text.**
  `TallestDescription` (`K1XboxHud.cpp`) read a CExoString's buffer size as its length; it
  now stops at the text's end.
- **The 500 ms controller diagnostic polls only with debug logs on.** It read two analog
  events with the consuming `PollInput` every half second whatever the setting; harmless,
  but the diagnostic was useless without the log.
- **No tooltip anywhere: the party portraits, the HUD's menu buttons and the rest (issue
  119).** The game draws a panel only while it fits the screen: `CSWGuiPanel::Draw`
  (`0x0040B760`) skips one whose right or bottom edge passes the screen's. At any size not in
  the game's own list the tooltip panel is `tooltip6x4.gui`, and KMRP's 3440x1440 copy of it
  (`assets/override-3440x1440/tooltip6x4.gui`, the gold file Live Adaptive Layout carries to
  every size) had a 2560x1600 root where the other four tooltip files have 3440x1440. So the
  panel was 160 px taller than a 1440 screen, and at other sizes the same ratio made it too
  tall too (at 960x720 it was 714x800). The root is now 3440x1440, the table is made again,
  and `Test-LiveLayout.py` stops on any gold root that does not fit 3440x1440 (only this one
  did). *Seen in game on 2026-12-07* at 3440x1440: the leader's portrait shows its tooltip
  (name, Vitality, Force, Level and the XP needed), and the Options button at the screen's
  right edge shows its own. Before the fix the game marked both tooltips shown and drew
  nothing.
- **A crash at character creation's feats step on the Mac (issue 124).** The Mac's frame code
  for the "granted" popup read the popup from the frame's GUI manager at `+0x128`, which held
  `0x0000103500000000` there, and the vtable read through it crashed. It now reads the popup
  its own fill remembered, checks the memory is readable, and forgets it when the popup's list
  is destroyed. Windows already kept the filled popup; it now forgets it too when the list is
  destroyed (`KmrpGrantedPopupForgetK1`), so a popup freed at the end of character creation is
  never read again. The Mac change is built only on the Mac (macOS handoff item 176); the
  Windows module was seen to start and run.
- **The Mac App Store game crashed before the main menu (issue 108).** The music fix's first
  hook passes the game's `DOS2MacPath` to its module as a constant, `const:0x100022696`, an
  address of the Steam game. `macos/tools/appstore/make_runtime.py`, which moves every hook
  to the App Store's `KOTOR_Exe`, moved the hook's address but copied its parameters as they
  were, so the module called that Steam address in the App Store game and crashed in
  `PreferLooseMp3` while the first music loaded. A constant that is an address of the game is
  now moved through the same map; small numbers stay. The tool also stops on a hook whose
  parameters read the stack frame (`rbp-0x440`) when the App Store's instruction there uses
  another frame slot, which its instruction-shape check could not see. Only this one hook
  passes an address. Not built: the App Store package is made on the Mac (macOS handoff
  item 178).
## [1.6.0] -- 2026-11-13

**The released files.** Three installers, published on the `v1.6.0` release:

| File | Bytes | SHA-256 | Built from |
| --- | --- | --- | --- |
| `KMRP-Windows-1.6.0.exe` | 59,700,224 | `C96EC1201BA37CE428DD174080A5DACE3A9985A3AB80BF04B4939DB39A1820C5` | `7011d6a` (build stamp 2026-11-13T20:47:29+02:00) |
| `KMRP-Linux-1.6.0-x86_64.AppImage` | 70,199,800 | `76AB2ED6FBBD82D8943542F4BF8D812EDEB33ABABD3C9171EA41F93E43D9AF3F` | `7011d6a` (the same build stamp; it embeds the Windows installer's payload) |
| `KMRP-macOS-1.6.0.dmg` | 76,280,999 | `B2AD134AA944FAD8E6A29AC3E2EA25C13FB2853EC7DCFEC7586D5EE36866106D` | `ba6a0a5` (made 2026-11-13 21:09) |

Inside them, checked on 2026-11-13: the Windows installer's patches (from its
`--export-kpm-patches`) are KMRP 1.6.0, whose `kmrp-native.dll` is the `304CA80C…` build of
929,792 bytes named in the entry on the startup movies below, the KOTOR 1 Native Controller Mod + Xbox HUD
1.0.0 (`A6A75486…`, 2,562,366 bytes, 38 hooks), K1 Modern Driver Compatibility 2.0.1, High
FPS Fixes 1.0.1 and K1 Marked Empty Containers 1.0.0. The disk image holds `KMRP
Installer.app` 1.6.0 (macOS 10.13 or later) with KMRP for macOS 1.6.0, the controller patch
for macOS 1.6.0 and the five KotOR Patch Manager patches of the first entry; its 41 files
listed in `SHA256SUMS` all match. The AppImage holds the Linux installer with the same
build stamp as the Windows one.

**On "not seen in the game" below.** Each entry says what had been seen in play on the
day it was written, and those statements are kept as written. Some were seen later and
say so in an update inside the entry; the others have not been recorded as seen since.

- **(macOS) Five more of KotOR Patch Manager's Mac patches** (2026-11-13, the maintainer: "all five";
  `macos/third_party/kpm-patches/SOURCE.md`). Taken from KotOR Patch Manager's master (`60e0407`,
  2026-11-11): FTD's Stray Bug Fixes of 2026-11-09, which brings back the menus' hover and click
  sounds the Mac played only once (Aspyr's OpenAL wrapper did not restart a finished sound) and
  stops a crash in Dantooine's Ebon Hawk vision and Carth's conversation (a creature removed from
  its area with a move still queued); FTD's Widescreen Patch of 2026-11-09 (the menus' background
  picture placed again; the menus were compared with the build before, the same to 0.2% of their
  pixels, the main menu's moving smoke); and, new to KMRP, K1 Shader Fixes 0.2 (FTD, J, Synchro,
  Vriff: fog, grass fog, reflections, overbright lightmaps, particle textures and bump mapping as
  Aspyr's port lost them; all five of its fixes on, as the KotOR Patch Manager KMRP builds with has
  no hook conditions), the MP3 Playback Fix 1.1.0 (Synchro, FTD, Vriff, Lane: loose `.mp3` music,
  as music mods ship it) and Anti-Crash Prophylactics 0.9 (crashes and hangs from flawed mod
  models). Each is installed with FTD's two, requires nothing and overlaps no hook of KMRP's. KMRP's
  own change to them: K1 Shader Fixes' id is `k1-shader-fixes`, as KotOR Patch Manager's rule for
  an id has it (FTD's `k1_shader_fixes` has an underscore). K1 Shader Fixes is left out for the Mac
  App Store's game: most of its hooks write code into gaps of Steam's `KOTOR_Exe` that the App
  Store's file has nothing to match with. FTD's Mac build of K1 Marked Empty Containers is not
  taken: KMRP has its own port of it. Seen in the Steam game, all 204 hooks applied, the menus,
  Dantooine and Manaan with no crash; the sounds themselves not heard (the test hears nothing).

- **(macOS) Modded Font, Apply New Settings, and the installer's icons as vectors** (2026-11-13).
  The Mac's port of three Windows changes of 2026-11-04 to 2026-11-10. *Modded Font* (Mac
  handoff item 143): fonts a mod puts in the game's override are fitted to the size they are
  drawn at, from the mod's files into KMRP's cache, as KMRP's own HD fonts are, and are a third
  choice on the Text Size and Font page, chosen by itself when the fonts there are new
  (`[KMRP Text] ModdedFonts`); Original Font and HD Font show KMRP's own over the override's.
  Since the shared policy header of 2026-11-08 the Mac's page had carried a third checkbox with no
  caption or handler. *Apply New Settings*: `kmrp-mac.sh apply-settings` and its button beside
  Restore Original change only what the settings own (the controller and High FPS patches' modules,
  the hook list, `[Patch Options]`, KotOR Patch Manager's state and folder), and install again where
  another build is installed. *The step icons* are drawn from `src/patcher/icons/*.svg` on whole
  pixels, as on Windows and Linux. Item 144 (input after the startup movies) was checked on the
  Mac: nothing to port. Seen in the Steam game and the window, and tested by Test-MacInstaller;
  `macos/PORT-1.6.md` and `macos/README.md` say what was seen. The Mac build now needs the
  KOTOR-KMRP Font Converter repository beside this one, as the controller art step imports its
  font tools.

- **(Windows, Linux) New in 1.6: keyboard and mouse no longer lost after the startup movies** (2026-11-11, the
  maintainer's request; seen by the maintainer in vanilla and in KMRP). Sometimes, after the
  startup movies, the game took no keyboard or mouse input until it was minimised and brought
  back. Each movie plays in a window of the movie thread, and that window's `WM_ACTIVATEAPP`
  handler (`0x00405255`) takes any deactivation, including activation passing to the game's own
  render window, as the player leaving: it cancels the movie and records it (`[player+0x1C]`). At
  the end of the list the worker forwards that to the render window as a posted
  `WM_ACTIVATEAPP(0, 0)` (`0x00405CCB`). Taken from the queue after the render window has the
  foreground again, it runs `DeactivateRenderWindow` (`0x00401D90`), which switches input off
  while the game is in front, and nothing switches it on again until the foreground changes. In
  full screen the same message also minimises the game (`0x004029DB`; read from the code, not
  seen). Now a `WH_GETMESSAGE` hook on the game's thread turns that one message into `WM_NULL`
  when the render window is the foreground window and not minimised
  (`K1MovieActivation.cpp`, installed from `NativeMovieWindowOpenK1`). A player who really leaves
  during a movie is not in front, so the message goes through and the game deactivates as
  before. No byte of the executable and no hook table entry is added; the controller patch's
  module gets none of it. With debug logs on, each drop is a line in `KMRP\logs\kmrp-kpm.log`.
  Read from the CD and GOG 1.03 executables (the same bytes at every site). The race and the same filter were
  measured in KCRP, the maintainer's other project, on GOG 1.03: `SetActive(0)` from
  `DeactivateRenderWindow` with focus and foreground both the render window, and with the filter,
  input kept on fresh starts. **Built, not run in the game:** `build_native_runtime.cmd` builds
  `kmrp-native.dll` with it (`304CA80C…`, 929,792 bytes; the map lists the filter, and
  `NativeMovieWindowOpenK1` ends in a jump to it), and `Test-KpatchSource.py` passes. Whether it
  drops the message in KMRP's build, in a window and in full screen, with KMRP's Alt-Tab return,
  is untested. Deliberately not changed: the cancelled startup movie is still cut and kept, as in
  vanilla. See [movie-activation.md](reverse-engineering/movie-activation.md).

- **Apply New Settings: a changed setting without installing again** (2026-11-10, the
  maintainer's request). Over an install of the same build, changing something in
  Advanced Settings and going back to the main page now shows **Restore Original** and
  **Apply New Settings** side by side, where Upgrade appears over an older build, and step 4
  says "Settings changed" and lists them. Apply New Settings changes only what the settings
  own (`KpmEditionOperations.ApplySettings`, `KpmEdition.cs`): the controller patch, High FPS
  Fixes, Marked Empty Containers or K1DC put in or taken out (module, `.kpatch` in KOTOR
  Patch Manager's folder), `patch_config.toml`, the `[Patch Options]` sections and
  `kpm_install_state.json` written again, and for High FPS Fix the frame-rate keys of
  `swkotor.ini`. The runtime, the proxy, the art pack and the art already made stay. To know
  what changed, an install now records its settings in a `settings` row of
  `KMRP\kpm.manifest`, which earlier installers skip. An install made before has none; its
  settings are then read from what it installed (the patches `patch_config.toml` loads, the
  `[Patch Options]` of `configs\kmrp.ini`). Without that, the maintainer's game, installed
  earlier the same day, showed Restore Original alone. Where the quick change cannot be made
  (a game KOTOR Patch Manager manages or has changed, a file changed since install, a module
  in `patches\` that is not this installer's, K1DC as its Windows 7 and 8 build or the
  player's own copy), the whole install is made instead and the log says why. The module
  check is there because builds of one commit share a build date, so the window can take
  another build for this one, and a hook table naming a function the installed module lacks
  loses its hooks. A change stopped halfway leaves the manifest marked
  incomplete, so the window offers Repair. `--apply-settings <swkotor.exe>` does the same
  from the command line. The Linux installer's window has no such button yet. See
  [patcher-ui-build.md](docs/patcher-ui-build.md).

- **(Windows, Linux) New in 1.6: back from Alt-Tab in full screen without rebuilding the game's window**
  (issue [#96](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/issues/96),
  2026-11-10, the maintainer's choice of the two ways offered). Inspired by J's Alt Tab
  Patch for KOTOR Patch Manager (MIT) and adjusted to work with KMRP: the idea of skipping
  the rebuild is J's, the code is KMRP's own, it keeps the game's brightness restore, and it
  runs on Steam, which J's patch does not support. Credited here and in the README, not in
  the installer (the maintainer, 2026-11-10). Two players of 1.5.1 reported
  that KOTOR freezes on a return from Alt-Tab, and that a window avoids it. The game, on
  coming back in full screen, puts its brightness and display mode back (the renderer's
  `+0x1C`, `0x0044D900`) and then always asks the main loop to rebuild everything:
  `ReInitAurora`, a new window, OpenGL context and input, every texture loaded again
  (`mov [0x007A3A2C], 2` at `0x00402A66`). In a window it does not. Now, where the display
  is back at the game's size, KMRP keeps the window and its context and lets the game go on
  as it does in a window (interrupted movies started again, drawing resumed): a detour at
  `0x00402A66` (`KmrpFullscreenReturnK1`, `K1RuntimeResolution.cpp`) and `75 05` to
  `90 90` at `0x00402ACF`. The game has two windows and both are told of the return; the first version kept only the render window and let the outer window ask for the rebuild, so the maintainer's first tests (one recorded) still showed the picture, about 0.9 s of black, then the game. A trace found it; a guessed third hook on the window's `WM_SIZE` (`0x00402868`) was tried, never ran, and was taken out. With both windows kept: five returns at 3440x1440, no rebuild, no black (the maintainer, 2026-11-10). Where it is not, or with `rebuild=1` in `[Alt-Tab]` of
  `configs\kmrp.ini`, the game rebuilds as before, and `KMRP\logs\kmrp-kpm.log` says why.
  KMRP's patch now lists KOTOR Patch Manager's Alt Tab Patch (`alt-tab-patch-v1`) as a
  conflict: it hooks the same sites, and it drops the `+0x1C` call, so the picture would
  come back at the desktop's brightness (read from the code). See
  [alt-tab-fullscreen.md](reverse-engineering/alt-tab-fullscreen.md). **Not run in the
  game:** whether the return works on a real driver (picture, brightness, mouse, a movie
  interrupted by Alt-Tab), and whether the reported freeze is in the rebuild at all, are
  untested.

- **Moved: the KMRP Font Converter and the KMRP Original HD fonts to their own repository,
  KOTOR-KMRP Font Converter** (2026-11-08, at the maintainer's request; [KOTOR-KMRP-Font-Converter](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter)). `font-converter/`, `fonts/` (the 11 OTF
  files, the collection, their OFL, README, redraw tools and release kit) and
  `testing/regression/Test-FontConverter.py` (now `tests/`) left this repository, their six
  commits of history with them, as KMSE did on 2026-10-24. **KMRP still ships its HD Font:**
  the 17 atlases drawn from those fonts stay in `assets/hd-original-fonts`, and no build reads
  the fonts. Drawing the atlases again (`tools/build_hd_original_atlases.py`) and the glyph
  vectors' outline tools (`tools/build_controller_glyph_vectors.py`) find the fonts through
  `tools/font_converter_checkout.py`: `KMRP_FONT_CONVERTER`, or the repository cloned next to
  this one. **Checked:** `build_hd_original_atlases.py --check` with `fonts/` gone from here:
  17 atlases, mean change 0.03% (0.01% to 0.04% recorded before the move), so the same fonts
  draw the same atlases; the glyph vectors tool's imports resolve; in the new repository the
  converter builds to the same SHA-256 as here (`30643C4A...`) and `Test-FontConverter.py`
  passes. Links to the moved docs point at the new repository on GitHub.
- **(Windows, Linux) KMRP Font Converter 1.0.0, made ready for release** (2026-11-08, after its audit,
  [release-audit-2026-11-08.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/font-converter/docs/release-audit-2026-11-08.md); to be
  released with KMRP 1.6.0 and KMSE the same day, the maintainer). A **Version** box beside
  Convert makes the fonts for KMRP or for the **original game**, at the game's own font sizes
  (a sixth of KMRP's, equal to the game's TXI values), the small letters drawn by Windows with
  each font's hinting so they are crisp; with Original Game chosen the logo reads KOTOR. No
  pop-up at the start (the "needs KMRP" pop-up and its Deadly Stream and GitHub buttons are
  gone), and Convert turns green when done instead of a Done pop-up. Text at KMSE's sizes
  (steps 1, 1.2, 1.32) drawn at the screen's own pixels. Conversion is all or nothing: every
  font is made in a work folder first and moved into place only when all are made and none of
  the files to replace is read-only; a `.tpc` set aside earlier is kept (the next is `-2`);
  closing the window during a conversion stops it with nothing written. Refused: a font
  without A to Z, a letter or set needing an atlas over 4096, a WOFF that claims more than a
  font can be. The program is split from one 1,848-line file into nine by job; one version
  number (`Program.Version`); a deterministic build with Visual Studio's C# compiler;
  `build.ps1 -Release` makes the zip with the readme, GPL, OFL and notices. Corrected: the
  root `THIRD_PARTY_NOTICES.md` said no font file is redistributed; the converter carries two
  of KMRP's OFL fonts. **Checked:** `Test-FontConverter.py` (new; now `tests/` in its own repository): seven
  kinds of font file for both versions, four refusals, the `.tpc`, read-only and close cases,
  all passed; screenshots at 1600x900 in both themes and all three text sizes. **Seen in a
  vanilla game** (the GOG 1.03 exe, no KMRP): Georgia made for the original game on the main
  menu, Load Game, the inventory, the journal, a conversation and its replies, at the game's
  own size ([font-converter.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/font-converter/docs/font-converter.md)). The KMRP version as
  built here is not yet seen in the game; not run under Proton.
  Its first entry below (2026-10-21) gives `dist\KMRP Font Converter.exe` at 727,552 bytes; the
  file is `font-converter\dist\KMRP Font Converter.exe`, 1,113,088 bytes at 1.0.0.
- **Added: Modded Font, the fonts in Override as a third choice** (2026-11-08, at the
  maintainer's request, [ingame-text-options.md](docs/ingame-text-options.md) section 3). The
  Text Size and Font page shows **Modded Font** under HD Font while the game's `Override` has
  one of the 18 font names, and chooses it by itself when the fonts there are new (not the set
  saved in `[KMRP Text] ModdedFonts`). A choice made since is saved with that set, so it stays
  across starts until the fonts in `Override` change; with none there the row is gone and a
  saved Modded Font reads as HD Font. Original Font and HD Font now show KMRP's own fonts over
  `Override`'s (until now every font in `Override` won whatever the choice), except a `.tpc`
  there, which the game prefers wherever it is. Modded Font shows each font `Override` has as a
  `.tga` and `.txi`, fitted to its size as below, KMRP's HD Font for the names it lacks, and
  leaves any other (a `.tpc`) to `Override`. `FontStyle` 3, `K1TextOptionsPolicy.h`;
  `ApplyTextPreferences`, `OverrideFontSet` in `K1RuntimeAssets.cpp`; `Initialize`, `Save` and
  the row in `K1TextOptions.cpp`. **Checked:** `Test-TextOptions.py` (the row on half its 70
  layouts, the pad round three, the saved choice through new, kept, changed and removed fonts),
  `Test-OverrideFontMetrics.py` (the listing and the pairs KMRP can show),
  `Test-PartyRosterGui.py`, `Test-NativeAssetsBank.py` and `Test-FontInfo.py` pass; the module
  builds. The linking itself needs the art pack and has no test. **Not seen in the game.**
- **Changed: a font from Override is fitted to the size it is drawn at** (2026-11-08,
  [ingame-text-options.md](docs/ingame-text-options.md) section 3). KMRP fits its own HD fonts'
  six-times atlases to the size in use, but a font in `Override`, such as the KMRP Font
  Converter's, only had its metrics scaled: the game loaded the whole atlas and shrank it 2 to 3
  times at every draw at 1080 and 1440 lines, with no mipmaps, and the converter's seventeen are
  273 MB uncompressed. Now one that `Override` has as an uncompressed 32-bit `.tga` with its
  `.txi`, larger than drawn, is fitted the same way from the mod's files (`OverrideFontFitted` in
  `K1RuntimeAssets.cpp`), made once per size and file in the cache, and shown in KMRP's fonts
  folder; the mod's files are only read. A `.tpc`, a font with no `.txi` and one at or below the
  drawn size are left to `Override` as before. A change of text size fits them again
  (`FitFonts`). Since the same day this is what the Modded Font choice above shows. **Checked:** `Test-OverrideFontMetrics.py` runs the new code on a
  KMRP HD atlas as a mod's font (1024 to 410 texels at 0.4, coverage within 0.2%, UVs unchanged,
  made once, the mod's files unchanged, the five cases left to `Override` refused) and its 11,880
  metrics cases; `Test-TextOptions.py`, `Test-NativeAssetsBank.py` and `Test-FontInfo.py` pass; the
  module builds. The Font Converter's output was audited the same day and needs no change
  ([font-converter.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/font-converter/docs/font-converter.md) section 4). **Not seen in the game.**
- **(Windows) Changed: the Windows installer is built under its release name** (2026-11-04). `build_kmrp.ps1`
  writes `dist\KMRP-Windows-<version>.exe`, now `KMRP-Windows-1.6.0.exe`, the name the release assets
  have had since 1.5.0, where it wrote `KMRP - KOTOR Modern Restoration Patch.exe` for renaming by
  hand. The version is `PatchVersion` in `src\patcher\InstallCore.cs`, changed there by hand as
  before, and is read in one place, `tools\kmrp_version.ps1`, by the Windows build, the Linux build
  (whose AppImage was already named this way) and the six tests that start the installer, which
  had the old name written into each. `-OutputName` still names a variant build. **Checked:** the
  helper returns `1.6.0` and the new path; every edited script parses; a test's default path
  resolves from another working folder.
- **(Linux) Added: the offscreen frame under Proton** (2026-11-04, issue 93). Since 2026-10-30 the game draws
  each frame into a buffer of KMRP's and the window gets only finished frames, but under Wine and
  Proton it never ran: it takes over six opengl32 functions with the Windows hot-patch form, which
  Proton's `opengl32.dll` does not have, so the game drew straight into the window. There KMRP now
  takes the same six where they are called from: the import slots of the game and of every module in
  its folder that still hold opengl32's own, and those modules' `GetProcAddress`, which answers with
  KMRP's six for opengl32. That is how K1DC is reached: it imports no GL and finds opengl32 through
  the game's `glEnable` slot (its `gl_loader.rs`), and it later puts its own functions in the game's
  `wglMakeCurrent`, `glDrawBuffer` and `SwapBuffers` slots, which call what they held. The slots are
  taken from KMRP's start and once more at the game's first `wglMakeCurrent`, for a patch loaded
  later; a slot already changed by anything else is left, and if the game's own slots for the copies
  and `wglGetProcAddress` cannot be taken, every slot taken is put back and the game draws to the
  window, as before. Windows keeps the hot patches, unchanged; `import-slots=1` in `[Offscreen]` of
  `configs\kmrp.ini` takes the Proton path there, to test it, and `window-drawn=1` still turns the
  frame off. **Checked:** `Test-OffscreenFrame.py` runs the real code on its own program's import
  slots (14 new checks: what is taken, what `GetProcAddress` answers, nothing taken twice, everything
  put back when the program's own slot is someone else's). **Seen on Windows with `import-slots=1`**
  (2026-11-04, the test copy, RTX 3080, 3440x1440, K1DC 2.0.1, brightness 80): 12 slots in 6 modules
  taken at the start and 8 more in 8 modules at the first `wglMakeCurrent`; the frame on with 8
  samples, 2533 binds of the window redirected and 3096 reads resolved in 1200 swaps, which are
  K1DC's, reaching KMRP through the new path; with anti-aliasing 0 the same, nothing to resolve. The
  menu and a save on the Ebon Hawk were whole and bright, and the GL error log held only K1DC's own
  two startup errors, as without the switch. **Seen under Proton** (2026-11-04, SteamOS, Proton
  11.0-100, RTX 3080, 3440x1440 at 120 Hz, K1DC 2.0.1, brightness 57, anti-aliasing 0, the build of
  2026-11-04T12:44:51+02:00, `patches\kmrp.dll` `201708E9…`, `debug-logs=2`; this entry said "Not
  seen under Proton" until then): `under Wine or Proton: opengl32 is reached at the import slots`; 12
  slots in 6 modules at the start and 8 in 8 at the first `wglMakeCurrent`, the counts of the Windows
  run; the frame on at 3440x1440 with 0 samples; in 4200 swaps (about a minute) 9541 binds of the
  window redirected, none in the first 600, then about three a swap, and 0 reads resolved, as there
  is nothing to resolve without anti-aliasing. The menu, a loaded save and the brightness were right,
  with nothing black or flickering (the maintainer). **Not as on Windows:** one burst of 32 `GL error
  0x502` at a single second, 13 s after the frame came on, then none: 4 `State(s) are invalid: vertex
  program`, 28 `Calling glActiveTexture from the current immediate mode state is invalid`. Their
  caller is not known: under Proton the debug callback's stack holds only Wine's own frames
  (`ntdll.dll+48319`), and the naming runs only while the frame is on, so whether they come without
  it is not known either. **With anti-aliasing 8** (a second start the same day, AA changed in the
  game): the frame was made again with `on, 3440x1440, 8 samples`, and in the next 2400 swaps 9301
  binds of the window were redirected and 9172 reads resolved, about five of each a swap, so the
  resolve runs under Proton; the picture was right, edges smoothed, nothing black or flickering (the
  maintainer). The same burst came again, once: 30 errors at one second, 8 s after the 8-sample frame
  came on (26 `glActiveTexture`, 4 `vertex program`). At the menu no bind of the window was
  redirected in 9600 swaps: the game binds it only in play. **Not seen under Proton:** anti-aliasing
  4, a movie, Alt-Tab, a change of resolution, a Steam Deck.

- **(Windows, Linux) Changed: the GL error log names the caller under Proton, and can run without the frame**
  (2026-11-04, for the burst above, which has to be traced before it can be fixed). Three changes,
  all at `debug-logs=2` only, in `K1OffscreenFrame.cpp`:
  - Each `GL error` line now also gives the swap and what KMRP's frame was doing (`making its
    buffer`, `copying its buffer to the window`, `resolving a read of its buffer`, `in the
    SwapBuffers the slot held`, or `not in KMRP's frame`). After `on the stack` it gives the first
    eight return addresses on the thread's stack that point just past a call in a module of the
    game's folder. Under Proton the stack walk sees only Wine's frames; these addresses are still
    on the stack above them. The modules are listed when error naming starts, never inside the
    driver's callback.
  - `window-drawn=1` in `[Offscreen]` with `debug-logs=2` takes the same functions but never
    makes the buffer, so errors are named without the frame too: the way to tell whether an error
    comes from it.
  - **Fixed in passing:** the frame's log lines were written through a 300-byte `sprintf_s`
    buffer, and a longer line ends the process through the C runtime's invalid-parameter handler,
    with no crash dump. The longer error lines did exactly that at the first error. Lines are now
    cut at 1024 characters instead.

  **Checked on Windows** (`import-slots=1`, RTX 3080, K1DC 2.0.1): K1DC's two startup errors came out
  as `swap 0, not in KMRP's frame`, and the stack reading named the same callers as the walk
  (`k1-modern-driver-compatibility.dll+26C9B`, `+23E25`, `swkotor.exe+321C8`). With
  `window-drawn=1` the same two came with no buffer made, so they are K1DC's own.
  `Test-OffscreenFrame.py` now runs the callback and a 1500-character line.

  **Run under Proton, and what the burst is** (2026-11-04, SteamOS, the same PC, anti-aliasing 8,
  `debug-logs=2`, two starts). With the frame on, every error line said `not in KMRP's frame`. With
  `window-drawn=1` the same burst came with no buffer made (34 lines). **It is not KMRP's, and it is
  left as it is.** By the callers on the stack, named from KPM's address database:
  - **26 to 28 `glActiveTexture` errors are the 2003 engine's own.** `GLRender::RenderAccumulationBlur`
    (0x433970 for the ATI path, which K1DC's emulation selects, and 0x433DA0 for NV) draws its
    quad with two `glActiveTextureARB` calls inside `glBegin`/`glEnd` (0x433C03 and 0x433C55; NV
    0x433F83 and 0x433FD5), which OpenGL forbids. The return addresses logged, `swkotor.exe+433C0E`
    and `+433C60`, are just past them. They are harmless: the driver ignores them, and each
    `glMultiTexCoord2fARB` after them names its texture unit, so the picture is unchanged, as seen.
    Linux's NVIDIA driver reports them; Windows' does not. They could be patched out (four
    push-and-call pairs), which would only quiet the log, so they were not (the maintainer:
    "leave it").
  - **4 `vertex program` errors come at the same second.** Their stack values land in
    `Part::GetMinimumSphere`, which draws nothing, so they are likely stale; the likeliest source is
    K1DC's emulation of the ATI fragment shader the same pass enables. Not traced further.
  - **`Copy is invalid when anti-aliasing is enabled on the current read buffer`** came only with the
    frame off: `GLRender::FrameBufferModificationPixelShaders` copying from the multisampled window.
    With the frame on, KMRP resolves that read first, so it does not come.

- **(Linux) Changed: the Linux installer makes KMRP's interface ahead, as Windows does** (2026-11-03, reported
  from SteamOS: "on linux its instant but it takes longer to launch the game"). The Windows installer
  makes every display size's art at install; the Linux installer skipped that step, as it cannot load
  the 32-bit `kmrp.dll`, so the game made it at its first start. It now runs `kmrp-prepare.exe`, a small
  32-bit Windows program carried inside the AppImage, with the Proton the game last ran with
  (`proton run`, from `compatdata/32370/config_info`), in the game's own prefix, where the game reads
  the cache. Anything missing, the prefix, that Proton or Steam's folder, leaves the art to the game as
  before, and the installer says why. **Checked:** the worker on Windows made 19 sizes in 17 s with four
  workers into a scratch cache (546 MB); in WSL a real install against a stand-in `proton` script found
  the Proton, passed the module and game as Wine paths with six workers, and read the progress.
  **Run on SteamOS** by the maintainer (2026-11-03): it worked, but showed a console and no progress,
  fixed in the next entry. **Not run:** under Gamescope or on a Steam Deck. Under Gamescope the sizes the
  prefix reports at install may not be the game's; a size not made then is made when first used.

- **(Linux) Fixed: the Linux installer's art step is silent and shows its progress** (2026-11-03, seen on
  SteamOS: "during the artwork step a terminal opens and you can see the work being done under
  proton", while the installer's bar stood still and then jumped to the end). `kmrp-prepare.exe` was
  a console program, and Proton gave it a console window of its own, which also took the progress
  lines meant for the installer. It is now linked as a windowed program and starts its workers with
  no window, and each worker writes its lines to a file of its own (`share-N.txt` in a folder the
  installer names), which the installer reads four times a second; Proton's own output is ignored.
  The counting is the Windows installer's, now one class both use (`src/patcher/ArtProgress.cs`), so
  the bar, "N of M resolutions ready…" and the time left read the same on both. **Checked:** on
  Windows, the new worker reports each size as it is made (19 sizes, about 15 s, four workers, three
  runs); in WSL against a stand-in `proton` that writes its progress over three seconds, the
  installer showed 22, 47, 73 and 99% a second apart. **Not seen:** under a real Proton.
- **(Linux) Fixed: the Linux installer's icons were broken and jagged; the step icons are now vectors**
  (2026-11-04, seen on SteamOS: the step icons "not good quality", against the same icons sharp on
  Windows and the Mac). The icon art is 256 px (the settings gear 2000) and was stretched as a brush
  into a box of about 36; Skia, sampling a few source pixels per screen pixel, dropped parts of the
  thin lines (the monitor lost its top edge, the shield and tools broke up). Two changes in
  `src/installer-linux/MainWindow.cs`:
  - **The four step icons are drawn from vectors** (`Ui.Vector`): `src/patcher/icons/folder.svg`,
    `shield.svg`, `monitor.svg` and `tools.svg`, drawn over the 2000-pixel masters in
    `assets/branding/ui-icons` and embedded by `KmrpLinux.csproj` as `Kmrp.vector.*`. Folder,
    shield and monitor are line centres and widths measured from the masters; the tools are their
    outline traced with potrace 1.16. Rendered at 2000 px against the masters, the ink overlaps
    98.3% (folder), 94.7% (shield), 97.6% (monitor) and 99.2% (tools). Each line's width is rounded
    to whole screen pixels and its centre put on a pixel's centre or edge, so straight lines cover
    whole pixels at any size. The art's own extent fills the icon box, not the masters' empty
    margin, so the icons are about 1.6 times as large inside the same 64 px circles (asked for
    on 2026-11-04).
  - **The gear and the status badges stay bitmaps**, now pre-scaled once to their size on the
    screen by averaging every source pixel under each screen pixel (`Ui.Mask`), as Windows'
    `DrawIconMask` caches a HighQualityBicubic copy. The size is the screen's, not the design
    grid's: the window's Viewbox scales the 1980-wide grid to the window (0.87 at 1718 px).

  **Checked:** the window rendered from a `dotnet build` on SteamOS (`KMRP_RENDER_PNG`, 1710 px wide,
  scale 1): the folder's lines are two whole pixels, the shield's and monitor's one, with no
  half-lit neighbours on the straight lines; the gear and badge are whole. **Not checked:** a
  published AppImage, a display scale above 1. Windows and the Mac are unchanged (they draw the
  PNGs).

  **Windows draws them the same way since 2026-11-04** (the maintainer: "should be standard now on
  windows and linux and mac"). `build_kmrp.ps1` embeds the four SVGs as `Kmrp.vector.*`, and
  `UiTheme.DrawIconArt` draws them through `UiTheme.DrawVectorIcon` (`src/patcher/KmrpPatcher.cs`),
  the Linux reader and pixel rules in GDI+, with the PNGs left as the fallback. The SVGs are read
  with regular expressions, as the Windows build references no XML library. **Checked:** the
  installer's window captured at 1633x923 on the maintainer's PC: the four icons fill their circles
  as on Linux, with straight lines on whole pixels. **The Mac** still draws the PNGs; what it needs
  is in `docs/macos-handoff-1.5-to-1.6.md`.
- **(Windows, Linux) Fixed: a worker of the art step could give up its share on a new build's first install**
  (2026-11-03, Windows and Linux). Every worker made the build's cache folder if it was not there,
  and gave up when making it failed; started together, one could find the folder missing, lose the
  race to make it, and fail, leaving its sizes to the game. Found when the Proton worker's third of
  four made nothing in a fresh cache. The module now makes the folder first and gives up only when it
  is still not there (`K1RuntimeAssets.cpp`, `Initialize`). The Mac's copy already allowed for this.
  **Checked:** three runs of four workers on a fresh cache each made all 19 sizes;
  `Test-AssetPrepare.py` passed.

- **(macOS) KMRP 1.6 ported to the Mac** (2026-11-03, issue 81). Every item of
  `docs/macos-handoff-1.5-to-1.6.md`, with its state and how it was seen, is in
  [`macos/PORT-1.6.md`](macos/PORT-1.6.md). In short: the art pack, `kmrp-assets.pack`, beside the
  module (measured: pack 64.6 MB, `KMRP-macOS.kpatch` 100.5 to 0.35 MB, the disk image 114.8 to
  76.2 MB), with every size the display offers made at install by `bin/kmrp-prepare` (23 sizes in 7 to
  8 s on a 14" MacBook Pro (M5), a 3.9 GB cache; the first frame then at 4.7 s after launch, 7.5 s with
  an empty cache; not for the Mac App Store's game, whose cache is in its container); Live Adaptive
  Layout and the shared asset fixes in the module, the Text Size and Font and HUD Size pages, text
  fitted to its box, the original Xbox controls, the Controller Layout with remapping, the Xbox HUD's
  six places, Pazaak with the pad, K1 Marked Empty Containers, and the controller's settings in
  `KMRP/controller.ini`. FTD's two patches are built from a copy of his latest (2026-11-02) in
  `macos/third_party/kpm-patches` (its `SOURCE.md` says from which commits and why), which brings his
  newest Stray Bug Fixes: no crash at a change of module from a freed key table, none from Caps Lock
  with no party leader, and a double-click on a script row confirms again. The package builds from the repository alone;
  until now it needed `--kpm` and a KotOR Patch Manager clone beside the repository. Three reviewers
  audited the change against the Mac executable, its decompile and Windows' code; eleven findings, one
  high (the map-note correction hook had lost its `rbx` parameter), were fixed the same day, and so
  were two low ones left at first: a drawn picture no longer adds the controller's folder to the
  game's search again (it is listed anew in place), and the rumble hook, from before this port, takes
  its exit, so the engine's own queue code no longer runs after every rumble. **Playtested** (2026-11-03) from the final package installed as a
  player gets it: a new game through Trask's conversation, and a save on Manaan through every in-game
  screen at 50% and 100% text, the option pages, a remap, a change of resolution, the galaxy map and a
  hand of Pazaak (both opened by a test-only trigger), and a footlocker marked empty, with a scripted
  pad and the keyboard in the Steam game, and a save loaded in the Mac App Store's game. No run
  crashed. Not with a physical pad (rumble, a pad switched off and on, SDL's device list unseen); a
  fight, the swoop race and the turret were not reached.

- **(Windows, Linux) Fixed: the mouse no longer turns the camera while the pad is in use** (2026-11-03, reported from
  SteamOS with a DualSense through Steam Input). Under Proton A, B and Y turned the camera a little at
  each press, and so did leaving a menu with Start; LB did not. The right stick stayed under its
  deadzone and the game stayed on the pad, so neither was the cause, and moving the real pointer to
  the right edge turned the camera that way. Each frame the pad is the device in use and the right
  stick is at rest, KMRP now stores no turn after `UpdateCamera`, the call the engine makes itself
  when input is suppressed (`RotateCamera(0, 0)`, `0x006039CA`). Touching the mouse or keyboard
  still hands the camera back at once. **Played under Proton** (SteamOS, Proton 11.0-100, RTX 3080,
  DualSense through Steam Input, the "Gamepad With Camera Controls" layout): the nudge is gone, and
  pad and keyboard with mouse both worked, as reported by the maintainer. That run used 1.6.0's own
  `kmrp-controller.dll` with this change patched in (`9988C4D9...`). The source builds with MSVC and
  the quick tests passed on it (39, 2026-11-03). It has not been played on Windows, AMD, Intel or a
  Steam Deck.

- **(Linux) Fixed: under Proton the offscreen frame's log blamed "something else"** (2026-11-03). The frame
  hot-patches six opengl32 functions, which needs an `8B FF` entry. None of the six in Proton 11.0-100's
  `opengl32.dll` has one (read from the file), so the frame has never run there and the game draws to
  the window, while the log said the functions were "already changed by something else". Under Wine
  and Proton it now says `no entry KMRP can patch under Wine or Proton`, on all four lines. Only the
  log text changes: the game still draws to the window there. Builds with MSVC, and
  `Test-OffscreenFrame.py` passed on it in the quick tests (2026-11-03). The new line has not been
  seen in a Proton log.

- **(Windows, Linux) Fixed: the driver refused the game's draw buffer calls on every frame's way through KMRP's
  offscreen frame** (2026-11-02). The game asks for the back or front buffer, which a framebuffer
  object does not have, and each request raised `INVALID_OPERATION`, which then showed up in K1DC's log
  against its glow and soft shadow passes. These requests now mean KMRP's buffer. Nothing was seen
  wrong on screen before or after.

- **(Windows, Linux) Added: GL errors named in the log at `debug-logs=2`** (2026-11-02): the driver's own message
  and the modules and offsets that called it, in `kmrp-kpm.log`.

- **Added: a saved display mode the display no longer has is replaced at start** (issue 92, 2026-11-02).
  When `swkotor.ini`'s width, height and refresh rate are a mode the display still has, nothing is
  touched, however low. When they are not, KMRP takes the largest size it has a layout for at that
  size's highest allowed rate, 60 Hz without High FPS Fix, and corrects those keys alone, so the next
  start is right too. V-Sync and everything else stay. Under Wine, Proton and Gamescope a size the
  display does not list is left, so intentional supersampling keeps working; a rate it lacks is
  corrected. With no list of modes nothing changes. The choice is written to `kmrp-kpm.log`.

- **Fixed: on the Pazaak table the pad's badges covered the first letters** (2026-11-02). Where the four
  captions do not fit on one line beside their badges, as at 800x600, the row uses the game's own
  smaller font, `dialogfont10x10`, which is drawn for that size, and is scaled further only if it is
  still too wide. Where they fit, as at 3440x1440, nothing changes. Back to the mouse, the row's
  font comes back.

- **(Windows, Linux) Fixed: a black screen at any brightness but the default, with anti-aliasing on** (2026-11-02).
  KMRP's offscreen frame reads its multisampled buffer through a resolved copy, by redirecting
  opengl32's copy functions. K1DC asks `wglGetProcAddress` first even for core functions and NVIDIA
  answers with the driver's own, past that redirection, so K1DC's brightness pass copied the buffer
  unresolved, was refused (`gl error site=brightness`) and drew a blank texture. One step of the
  slider blacked the screen, in menus and in play. The same request now gets KMRP's functions. Seen on
  an RTX 3080: the slider gives the same readings at AA 8 as at AA 0 across its range, and the error is
  gone.

- **Fixed: the pad's badge sat on the first letter of the Container's "Switch To Give Item"** (2026-11-02).
  At a large Text Size the panel widened for the caption and half a line each side, and the badge
  stands left of the centred caption. It now leaves one and a half lines each side.

- **Changed: the Xbox HUD's pause notice goes under the target's name bar when it has no room beside
  it** (2026-11-02). At 800x600 and 1280x720 the one line left of the minimap ran over the name bar.
  Where it would, it now stands under the bar at the bar's drawn width, in two centred lines. Where it
  fits, as at 1024x768 and 3440x1440, it stays where it was.

- **Added: descriptions for HUD Size, Text Size and Font, and Advanced Options** (2026-11-02). In
  Graphics Options these rows left the box showing the last row's words, usually Grass. Advanced
  Options does the same in the unpatched game, seen with every patch off, so KMRP did not cause it;
  its two buttons had copied the gap. Each row now says what it opens. English only, as the other
  text KMRP adds. Beside KMRP's module: with the controller patch alone the game's own behaviour stays.

- **(Windows, Linux) Fixed: at a low resolution the pad lost the menus to a mouse nobody touched** (2026-11-02). The
  engine puts the pointer back at the screen's centre and the pad's parking puts it at the top. At
  800x600 that jump is 284 pixels, under the 300 that counts as placed, so it read as a hand on the
  mouse: about 70 ms after every pad press the game went back to keyboard and mouse, the pointer
  came down onto New Game, and its hover took the focus back, so A opened New Game whatever was lit.
  A jump between those two places no longer counts. Measured on the running game, controller patch
  alone at 800x600: five taps moved the focus five times, with no change of device.
- **Fixed: Pazaak's side deck on the game's own layout** (2026-11-02). The pad's screen widens the
  cards and the middle column for KMRP's wider panel. On the game's 640 units the third column of
  cards lay 93 units over the captions. With no room, the cards now keep the layout's spacing and
  the middle column takes the space left. KMRP + controller at 3440x1440 is unchanged.

- **Fixed: A on an action slot did nothing (PAD-3)** (2026-11-02). The change of 2026-11-01 that sent
  each press through the control's own input call sent A to the slot's frame, which holds the focus,
  but the game registers that event on the slot's icon alone. So from that commit A and X on a slot
  had no effect at all, in any build since. Never in a release. A now goes to the icon. Measured on
  the running game with the virtual pad, in the game's pause: one action per press on the feats,
  Force power, grenade, own power and defensive item slots, and Y takes them off one at a time. A
  slot's action queues only once, so PAD-3's double activation is ruled out for those slots. Up and
  Down straight after A cycle the slot (PAD-2): Critical Strike, Flurry and back.
  `testing/controller/trial_action_slots.py`, Test-ActionSlotEvent.

- **Fixed: the A that skips a movie is no longer sent to the screen after it (PAD-9)** (2026-11-02).
  The maintainer saw one A on the intro movie also press New Game, sometimes. The game does not poll
  input during a movie, so a press KMRP used for the skip and still held when the movie ended went
  out again as a fresh press, close to the moment the main menu appeared. Measured on the running
  game with the virtual pad, 40 trials each: sent again in 25 before, in 0 after. What is down at
  the first poll after a movie now stays out of the game until it is let go. New Game itself was not
  seen to open in those trials, so the maintainer's exact case still wants a look.

- **(Windows, Linux) Removed: engine patches that did nothing (audit E-1, E-2)** (2026-11-01). Two stubs at the entry
  of the game's text drawing multiplied each font's metrics by 1.0, on every text draw path, and one
  patched float had no reader left. KMRP now changes three fewer places in the game, and no page of
  its engine code is writable any more. Nothing shown changes.

- **(Windows, Linux) Changed: one home for what the modules shared (audit S-8)** (2026-11-02). The engine addresses
  more than one file names are in `K1EngineAddresses.h`, what files call of each other in headers
  the definitions include, the engine's font record is read in `K1FontInfo.h`, and each C tool
  includes `kmrp-embedded.h`. A changed signature now stops the build instead of going wrong in the
  game. Three new tests hold this. Nothing shown changes.

- **New: a Save button on the Text Size and Font page, and HD Font sharp at a new size**
  (2026-11-01). Moving a Text Size slider stretched the atlas fitted to the size before, and the
  text stayed a little soft until the game restarted or the font was changed. Sliders still show a
  change at once, as a preview, but nothing is made or saved until **Save**, between Default and
  Close: greyed until something changed, "Saving..." while it fits the fonts, then greyed again; X
  on a pad. Closing with unsaved changes asks first, Save or Don't Save, and Don't Save puts
  everything back. A font chosen is still shown at once, and kept only by Save.

- **Fixed: the motors stop as a movie starts (audit PAD-7)** (2026-11-01). The game stops updating
  rumble during a movie and XInput holds what it was last told, so a movie begun during a rumble
  could run with the pad shaking. Not yet seen on a pad.

- **(Windows, Linux) Faster: the controller patch's picture lookups (audit THR-5, GFX-07)** (2026-11-01). Each picture
  border, each frame, walked three lists that only grew, one of them only to trigger a load. They
  are hash tables now, and the list by border is one map with a row per picture drawn. One border
  went from 4.6 to 14.9 microseconds, growing through a session, to 0.26 at any length of session;
  at 60 borders that is up to 0.9 ms a frame back. Nothing shown changes.

- **Fixed: the Container after a change of size (audit GUI-4)** (2026-11-01). Its buttons and list
  came out wider than its panel, and a further change added to that: the width KMRP gives the panel
  for a long button label was taken for something the engine had added, kept and scaled. The change
  of size now takes that width off, and the fit starts again from the new size's file.
  Test-RuntimeRelayout is new and runs a change of size on the shipped layout code, with no game; it
  also covers GUI-3, an odd layout file costing only its own panel.

- **Fixed: six hints have their wording (approved decision 6, audit TST-04)** (2026-11-01). Travel
  and Cancel on the galaxy map, OK and Cancel naming a save, and Add card and Play setting up
  Pazaak had no wording in the prompt table, so they baked a width of 0. Beside KMRP this changes
  nothing, as the badge is placed from the caption the game shows. With the controller patch alone
  three badges move: Cancel on the galaxy map and OK and Cancel naming a save. Each STRREF was read
  from the button's own file and from `dialog.tlk`. The test's exception list for the six is gone.

- **Fixed: a mod's already-scaled screen stays as its author made it (approved decision 5, audit
  GUI-8)** (2026-11-01). The rule said such a file, at its own size, was left exactly as its author
  left it, and it was not: KMRP's gutters, centred rows, Journal fit, row heights, popup and map box
  all still ran on it. Now nothing of KMRP's layout does, and only its cues, which add controls of
  their own, go on. Test-ModCompatibility gives such files gutters of their own, which must survive,
  and fails without the fix. A game's own file and a mod's file at another size are unchanged.

- **`vendor/` is retired (approved decision 7)** (2026-11-01). The name said the code was someone
  else's and untouched, and it had been neither for a long time. `K1XboxControls.cpp` moves up
  beside the rest, and what was left of `K1XboxControlsXInput` after the keystroke path is
  `K1InputDevice`, 81 lines from 745: which device the player is on. Both files keep the credit to
  Saul0097 and J in their first lines, and `THIRD_PARTY_NOTICES.md` keeps the licence, the
  permissions and the measured table, with the old names beside the new. The file table in
  `kmrp_controller.py` keeps them classed as before. The move alone left the controller module's
  code the same: 174 bytes differ, its build hash and a 12 byte shift in where globals are placed,
  as the new names change the link's order. `IsControllerGeneratedKeyK1` could only say false, as
  nothing wrote its table, so that always-true test went with it.

- **(Windows, Linux) Removed: `--apply` from the installer (approved decisions 2 and 3)** (2026-11-01). No install
  has written a whole patched executable since 2026-09-29, and 778 lines of the installer existed
  only for this switch. Deleting them outright would have lost what checks the module's size values,
  the 4 GB flag's inputs and the binary inventory, so `ResolutionPatch` and `WindowsEnginePatch` move
  to `testing/reference` and build as `build/kmrp/kmrp-reference.exe`, which takes the same
  arguments and ships nowhere. Test-EngineFields, Test-LargeAddressAware, Test-MovieResolution and
  Test-WindowsEngineSource pass against it, with Test-EngineFields' baseline unchanged. The
  installer is 53 KB smaller. The F9 toggle went with the keystroke path, so the document that
  still offered it is corrected, and nothing replaces it.

- **(Windows) Testing: 12 tests side by side, what touches the player's settings alone, a status for every
  finding** (2026-11-01). `run_regression.py` runs 12 at a time, the quick group in 58 s against 71.
  Going wider did harm at first: two tests that move the player's real KPM settings aside took the
  file from each other and left it in a work folder, from which it was put back unchanged. Such
  tests run alone now, and the runner reads their sources and stops if one is listed to run in
  parallel. `build_kmrp.ps1 -Test` runs the quick group after a build. The status of every audit
  finding is in `docs/cleanup-audit-1.6-disposition.md`, and what only a game can check, with its
  steps, in `docs/gameplay-checklist-1.6.md`.

- **(Windows, Linux) Removed: the keystroke path (approved decision 1, audit S-2, S-9)** (2026-11-01). The first
  controller path turned the pad into synthetic key presses. Nothing has called it since the native
  path replaced it, and the linker already left it out. 72 functions and 167 constants and variables
  go, 2,811 lines of the two `vendor/` files, with the seven hook rows and 16 exports that named them,
  `testing/controller/select_controller_path.py` and `tools/audit_controller_prompt_coverage.py`. Git
  keeps the design, which a comment of 2026-09-06 asked to keep. Proof: `kmrp-native.dll` is byte
  for byte the same. `kmrp-controller.dll` differs from before by 112 bytes of code, as
  `CycleAction`, `UpdateActionBarControls`, `FindK1DescriptionListbox` and `MouseIsBeingUsedK1` each
  have one caller left and are inlined: all four are still there. Removing the constants after
  that changed no byte. All 43 remaining hook rows parse the same, and every hook table the installer
  writes is byte for byte the same. Keyboard and mouse are unaffected: no code they run was removed.

- **(Windows, Linux) Fixed: a kill while backing up `swkotor.ini` no longer blocks every later install (audit
  INS-03)** (2026-11-01). The backup was written before its hash, so a kill between the two left a
  backup with no hash, and each later install refused it. The hash goes first and the backup in one
  step, so a stop leaves no backup or a whole one. Found by Test-InstallerPatch case 17 at 250 ms on
  its fourth full run, which is why its stops are not relied on alone: case 17b sets that state up.

- **(Windows) Testing: the GUI audit measures what Windows loads and can fail (audit TST-02); the build cache
  counts what a step reaches (S-10)** (2026-11-01). Test-GuiAudit exited 1 on every run from
  2026-10-02, so it could not fail, and it measured set copies of 73 screens Windows now lays out at
  run time. It now measures the layout helper's output for those, at all 672 sizes, and holds its
  1,317 groups in `gui-audit-baseline.json`: a new group, or one more than a pixel worse, fails it.
  The count rose from 1,269 because the files are different, not because anything got worse. Each
  group carries what is known of it: 574 HUD files not loaded at that size, 436 the scaling model's
  heuristic, 33 blend output Windows does not load, 16 upper bounds, 4 acceptable, 11 real but
  cosmetic, and 243 still unreviewed. Any change in `tools/` made the 15 minute resource step run
  again: each cached step now counts only the tools it reaches, 63 or 64 of the 128.

- **(Windows, Linux) Fixed: the art cache and two installs, a stall in the size check, a stale saber (audit THR-4,
  THR-8, GUI-10, PAD-8)** (2026-11-01). The game's validator asks about every display mode on its
  own thread, and waited on the build lock while a size was being made, 7 to 9.5 s each, even for an
  answer it already had: the answers have a lock of their own now. Every game on a PC shares one art
  cache, with one folder a size, so two installs rebuilt it at each other's every start, and could
  delete a set a running game was reading: a set's folder is named for what it was made from too.
  Existing caches are made once again. A saber left marked on is forgotten at a load, as an item's
  id means another item after one. The log's "Override's font" also named KMRP's own fonts.
  Test-AssetPrepare case 11 and Test-RumbleMixer cover the last two's mechanics. THR-4 has no test
  of its own: it needs two threads and a game's timing.

- **Fixed: the HUD Size page's pictures are preloaded with KMRP alone, and a held button survives
  an input rebuild (audit THR-1, PAD-6)** (2026-11-01). The preload ran from the movie site, which
  has no GL context, so with KMRP alone nothing was ever loaded and the page's first opening took
  about 400 ms, and beside the controller patch it could reach the engine's Bind on the movie
  thread. It now runs from KMRP's own GUI frame, two pictures a frame, and needs a context. The
  export `KmrpMovieFrameK1` and the controller's call to it are gone. Separately, an input rebuild
  cleared the record of held buttons: a held button read as a new press, and its release was
  never seen, which could swallow the next one. Neither has a test, as both need the game: both
  are on the gameplay checklist.

- **Fixed: Icon Size owns the skill icon, and one odd layout no longer stops a size change (audit
  GUI-2, GUI-3)** (2026-11-01). Two rules sized a skill row's icon, Text Size and the Icon Size
  slider, and each undid the other, so with the slider moved in a session or Text Size above 50%
  skill icons followed whichever ran last. The slider owns that icon now (approved decision 4), in
  the box the row gives it; a game that never moves the slider runs as before. A size change
  stopped at the first layout it could not read, half done, and asked again every frame reading
  the file each time: the odd panel or control now keeps its place and the rest go on, with a line
  in the log. Test-TextRows has a skill row, which fails without the fix. GUI-3 has no test: it needs
  the game's panels. Neither is seen in a game: both are on the gameplay checklist.

- **Fixed: a failed art helper is tried again (audit GUI-5)** (2026-11-01). Each helper reads the
  106 MB texture pack whole, which a game short of memory can fail, and the set was sealed
  without its icons or tutorial art for good. The set is still used, but is left unsealed for the
  next two starts, and a third failure seals it, as that is the files and not the moment, and
  every start would otherwise rebuild it. A missing game file is no failure. Test-AssetPrepare
  case 10.

- **(Windows) Testing: the rumble mixer, the live controller suite and two baseline failures (audit
  TST-07, coverage list)** (2026-11-01). Test-RumbleMixer runs the shipped mixer: the evaluator,
  the maximum per motor, modes, merging, keys, held loops, a full table and the saber hum's
  pulse, 32 checks. Which events start which pattern comes from engine hooks and stays untested.
  Every live script in `testing/controller` named a folder gone since 2026-10-20 and looked for
  logs in the game's root: they now use `live_game.py`, with `KMRP_TEST_GAME` to choose the game,
  and Test-LiveSuitePaths holds that. The scripts themselves have not been run again: they
  need a game and a pad. Test-GuiAudit's `--game` stopped on two creature templates pykotor cannot
  read, `b2test.utc` and `bst21.utc` in the Sleheyron mod's `sle_m30aa.mod`, not the base game: they
  are now listed and cost the name corpus two entries. Test-ControllerPreload failed to compile
  after the path helpers changed, and has its include.

- **(Windows, Linux) The offscreen frame says when a driver refuses it, and can be turned off (audit GFX-04,
  GFX-05)** (2026-11-01). Nothing checked the copy to the window, and a multisampled copy has
  run only on NVIDIA, so a driver refusing it would have left a black screen with no way out. The
  first copy of each buffer is now checked with `glGetError`, errors the game left being cleared
  first, and a refusal puts the game back on the window. `window-drawn=1` under `[Offscreen]` in
  `configs\kmrp.ini`, which the installer leaves alone, keeps the frame out altogether. A frame the
  game did not draw into KMRP's buffer, as when something else is bound at the swap, is no longer
  shown from it. Test-OffscreenFrame walks the shipped file through swaps, binds, reads, a new size,
  anti-aliasing and every refusal against a stand-in driver, 38 checks. It says what the module
  asks of a driver, not what a real one does: AMD, Intel and Proton are on the gameplay checklist.

- **(Windows, Linux) Fixed: a kill can no longer leave an install with no record (audit INS-03 again)**
  (2026-11-01). The kill test found what the first fix missed: `File.Replace` moves the old file
  aside before the new one is in, so a kill in that instant left no manifest, the runtime
  unrecorded and the next run calling it KPM's. The same step could leave a player with no
  `swkotor.ini`. Both now rename in one step (`FileGuard.MoveOver`, `MoveFileEx` on Windows, a
  rename on Linux). It keeps neither the target's permissions nor its attributes, so it is used
  for KMRP's own writes only, and Replace stays for `swkotor.exe`. The running-game check treated
  any sharing violation as the game, so a virus scanner reading `swkotor.exe` could refuse an
  install: it now tries for as long as `FileGuard` does, about two seconds, which is also how long
  a real refusal takes. The next run removes the `swkotor.ini.kotor-ui-new-*.tmp` a stopped write
  leaves. Test-InstallerPatch case 17 kills at fifteen moments and prints the installer's reason
  when one fails. The failure that led to the check's change was seen once and not reproduced by
  hand, so the scanner is the likely cause, not a proven one.

- **Fixed: a file taken out of the art cache is made again** (2026-11-01). A finished set's
  marker held only its build's text, so a file removed afterwards, by a virus scanner say, was
  never made again and the game went without it. The marker now also records the folder's files
  and bytes, so a file gone or cut short remakes that set. Size and count are read, not contents:
  a file changed at the same size is not noticed. A cache from before this is made once again.
  Test-AssetPrepare had only tried healthy packs. It now also tries a pack cut short, with its
  header or identity damaged, and with wrong bytes in its stored data, a set left without its
  marker, a file gone from a finished set, and a cache that cannot be made: nothing crashes,
  and no set is marked complete with wrong files. The missing-file case failed before this.
  Not in a game.

- **(Windows) Build: the native modules are cached too** (2026-11-01). The step that builds KPM's runtime,
  both modules and their patches took 80 to 140 s of every build, even when only the installer's
  C# had changed. It is now skipped when nothing it depends on has changed, and an unchanged or
  C#-only build takes 17 s instead of about 90 s. Its fingerprint holds the contents of every
  native source, header, build script and hook table, so every compiler and linker flag; the
  tools that generate source and step 2's engine output; SDL3, `third_party`, the art, fonts and
  texture pack; the toolchain (`tools/toolchain_identity.cmd`: MSVC and SDK versions, include
  and library paths, `CL`, `_CL_`, `LINK`, `_LINK_`, and the hashes of `cl`, `link` and the
  compiler's DLLs); and the Python version and every package. The stamp also holds a hash of
  the step's outputs, so a module deleted, swapped or damaged at the same size and time is
  rebuilt, and it is removed before the work starts, so a failed run leaves none. `-FreshModules`
  forces the step. Test-BuildCache (`--group build`, 28 minutes) changes each of these and runs
  a build: a C# change skips native compilation and leaves the module unwritten, and a shared
  header, a build script, the sites that generate `NativeEngine.generated.h`, the hook table,
  the `CL` variable, a deleted module and a damaged one each run it. With the step's folders
  moved aside, a clean build makes all 12 outputs byte for byte as the cached build had them,
  and the cached installer carries the clean patches. The clean build is of this step only:
  the interface resources and fonts came from their own cache. A Python tool is counted but
  not changed by the test, as `tools\` also invalidates the resources, half an hour of work.

- **(Windows) Testing: a pad badge keeps its shape, checked again (audit TST-03)** (2026-11-01). The GUI
  audit stopped looking at badges when the run-time rule replaced fixed art, which is what took
  its count from 1,651 to 1,269: a lost check, no fix. Test-BadgeShape compiles `K1UniformBadge`
  and `K1BadgeKeepsShape` from the source and asks them about all 144 rows at 5,454 areas: even
  and one-way scales, a whole scale a pixel or three out, and both borders' insets. The first
  version passed with the 2 per cent rule of before 2026-10-09 put back, so the near-shape areas
  were added, and it now fails that rule. `check_controller_drift` passes for the first time
  since the baseline: it read one of the two files that name badges.

- **(Windows) Testing: the size rules run from today's code (audit TST-05, TST-06, F11)** (2026-11-01).
  `FieldValue` had no test: the values checked were its C# twin's, and only `--apply` reaches
  those. It moved unchanged to `K1EngineFields.h`, and Test-EngineFields compiles that with the
  module's flags and compares all 59 fields at 69 sizes with the executable `--apply` writes,
  4,071 values. Ten differ by one, at five sizes, each an exact tie in base × height ÷ 720:
  the module takes the even number as its rule says and the C# twin falls low, so the game is
  right and nothing changes. The values are held in `engine-fields-baseline.json` for when
  `--apply` goes (approved decision 3). Test-ResolutionGate loads today's `kmrp-native.dll`
  and asks the hook the game's validator calls about 85 sizes. It replaces
  Test-RuntimeResolution, which read a DLL from 2026-10-04 and expected 32767x32767 to pass.
  With it the first preview module is gone: `build_runtime_preview.cmd`, its hooks table,
  `tools/build_runtime_kpatch.py`, Test-RuntimeKpatch, the preview's branches in
  `K1RuntimeResolution.cpp` and its second `NativeFreeSaveBufferK1`. The trace keeps its name,
  `kmrp-native-preview.log`, as older installs have one to move. `kmrp-native-preview` stays in
  the two lists of retired KPM patch ids. A display reporting a size KMRP has no layout for
  cannot be set up on a PC, so that half of the gate is checked in the source.

- **(Windows, Linux) Fixed: the installer checks before it starts and says what it could not do (audit
  INS-05 to INS-10)** (2026-11-01). Install and Restore Original now refuse, with a plain
  message and nothing changed, while KOTOR runs from the folder (Windows: `swkotor.exe`
  will not open for writing, confirmed against a running copy of `ping.exe`; Linux: any
  process named `swkotor.exe`, not tried under Proton), while another KMRP installer works
  on the folder (a lock per folder), and where this account may not write. A damaged
  `KMRP\kpm.manifest` stops both too: it read as empty, so a restore removed nothing,
  deleted the manifest and reported success. A restore no longer stops half way over a
  side record it cannot use, and no longer reports success when `binkw32.dll` or the
  `swkotor.ini` backup was missing: KMRP is removed, the installer shows an error naming
  what was not put back, and the proxy goes all the same, since left behind the next
  install would take it for the game's. The window's status now reads the files as well as
  the manifest: after Steam's file check it said "Patched successfully" with KMRP no longer
  loading. It says "Repair needed" for an unfinished install, the game's own `binkw32.dll`
  back or a recorded file missing, and the Upgrade button becomes Repair, the same install.
  A file that is there but different is not counted, as KPM's Apply rewrites them; an
  install KPM took over is left to KPM. K1DC's record may name files beside the game and
  nothing else, every restore delete goes through `FileGuard.Delete`, a restore of the old
  standalone's Override that stopped part way can run again, and the Linux installer
  empties the art cache in the Proton prefix (compiled, not run on Linux). Linux has no DPI
  step to undo, as it never sets one. Test-InstallerPatch cases 18 to 21 are new, with a
  test-only `--needs-repair`. A damaged manifest has no automatic way back: the message
  says to put the game's files back and delete it.

- **(Windows, Linux) Fixed: an install that stops or fails leaves nothing it cannot undo (audit INS-02,
  INS-03, INS-04)** (2026-11-01). The manifest was written last, so an install killed
  part way left a runtime nothing recorded, possibly with `binkw32.dll` renamed, and the
  next run took that for KOTOR Patch Manager's. The manifest now goes first, with an
  `incomplete` row, and each row is in it before the change it names (`InstallJournal`).
  Every file KMRP writes goes through a temporary file, a length check and a rename, so a
  full disk leaves no part of a file; the two leftovers a kill can still leave
  (`*.kmrp-new`, and Windows' own `kpm.manifest~RF*.TMP`, which the test found) are removed
  by the next run. The rollback tries every step whatever happened to the one before,
  keeps the manifest when one fails, and says so: both installers said "no incomplete
  changes were left behind" whatever had happened. Windows-only: the installers share
  this code, the Mac's records first already. Separately, a restore or reinstall after
  KPM took the runtime over left the art pack behind unrecorded, and every later install
  refused to write over it; the pack is KMRP's in every branch now. And a Restore Original
  of an install from before the manifest's `ini` rows (this cycle's INS-01) left the keys
  KMRP had set, where its comment said they would go back: an empty list was not treated as
  no list. Test-InstallerPatch cases 13 to 17 are new. Case 17 kills the installer at eight
  moments, then installs and restores; the old code fails 17 checks across the five cases,
  and takes a stopped install for KPM's. Not tried on a real full disk.

- **Safety fixes from the audit** (2026-11-01). A mod's `.gui` holding a structure that reaches
  itself overflowed the stack (GUI-1): the clone now stops at KMRP's GFF editor's limits of
  depth 12 and 4,096 structures, and Test-ModCompatibility's fixture crashes the old code with
  `0xC00000FD`. An allocation failing on a background thread no longer ends the game (THR-3).
  The pointer check reaches the top of a large-address game's space, as objects can live above
  2 GB on CD and GOG (MEM-01). A dead HUD's pointer no longer stays for the next interaction
  (MEM-02). A very long game folder fails a path politely instead of ending the process
  (MEM-03): `KmrpAppendPath` replaces `wcscat_s`, whose overflow calls the C runtime's handler.
  The applier puts back a run whose read-back differed (MEM-05), and a hot patch's real pointer
  is set before its jump goes live (GFX-02). Not seen in a game.

- **(Windows, Linux) Fixed: a failed preparation stops instead of repeating (audit THR-2), and the controller's
  folder works for any user name** (2026-11-01). KMRP's and the controller's resource hooks run
  on every resource lookup and only stopped on success, so a full disk, a folder that could
  not be named to the game, or a missing pack repeated the whole preparation each time, which
  could hang the start. Each now tries once per size and logs the failure once, the unpack
  and each picture remember theirs, and `K1ResourceFolder.h` is the one way both modules give a
  folder to the game, which brings KMRP's fix of 2026-10-30 for a user name outside the code
  page to the controller. Test-ResourceFolder asks the real Windows calls about a real folder.
  Not reproduced on a machine with such a user name.

- **Fixed in code, awaiting a pad in a fight: Y, B, action cycling and X (issues 88, 90; audit
  PAD-1, PAD-2), the action bar under a bark bubble (issue 87, PAD-4), and a D-pad press in a
  menu moving the action bar later (PAD-5)** (2026-11-01). KMRP called the HUD's click
  handlers directly. They exit when the control's `+0x4C` is 0, a field only
  `CSWGuiControl::HandleInputEvent` writes and no constructor sets, so Y and B worked or did
  nothing for the life of the HUD, and D-pad cycling and X stopped after A's release set it
  to 0. Each press now goes through the control's own input call with the event the game
  registered for it, as the Mac port always has: 0x27 for a button or a slot's activate, 0x1F4
  and 0x1F5 for a slot's previous and next action. A bark bubble no longer counts as a screen
  above the HUD: it takes no input, and while one showed the D-pad was dropped, A attacked and
  B disengaged. Test-HudPress holds the engine facts against the executable. A press
  sets the field where a stale 0 used to refuse, which is the point; A on a slot behaves as
  before, and whether it activates twice (PAD-3) is still to be measured.

- **(Windows, Linux) Fixed: an upgrade keeps your settings (audit INS-01), and installing over KMRP 1.0
  works again (INS-11)** (2026-11-01). An install over KMRP restored its first backup of
  `swkotor.ini` whole, so every upgrade lost the game's sound, gameplay and graphics
  options, KMRP's Text, Icon and HUD sizes, and a resolution chosen in the game. An upgrade
  now leaves the file as it is, keeps a size KMRP can run at, and changes the frame-rate
  keys only when High FPS Fix was switched. Restore Original goes key by key: the manifest's
  `ini` rows record what the install set, a key that no longer holds that value stays,
  `[KMRP ...]` sections go, and if nothing else changed the backup's own bytes are written
  (Test-InstallerPatch case 4 still asserts file for file; case 12 is new). A new install's
  backup comes from the file as it is then, so a restore can no longer bring back settings
  from an older install. Separately, since 2026-10-20 installing over a 1.0 install was
  refused: the folder move took its licence into `KMRP\` before the old restore could remove
  it, and the install then refused the file as not its own. The stale manifest path in
  Test-ReinstallOverOlderBuild hid this until the audit's first full run. Tested on throwaway
  game folders; not yet seen on a real upgrade.

- **(Windows, Linux) The native sources' repeated helpers are one copy each (issue 82, F2, F4, F6)**
  (2026-11-01, [`docs/cleanup-audit-1.6-findings.md`](docs/cleanup-audit-1.6-findings.md)).
  One readable-memory check where there were four, one field helper where there were 13
  under four names, one engine routine helper where the plain copies were four. Two of the
  checks looked at one memory region only and now follow a range into the next, the only
  difference in behaviour. The controller's state dump uses `snprintf`: `wsprintfA` stops at
  1,024 bytes, and the line could reach 1,484 with every field at its widest (the longest
  seen is 700). `check_controller_drift.py`'s warning of an overrun was wrong: it had read
  another function's buffer. The controller's resource hook is
  `ControllerPrepareResourcesK1`, no longer KMRP's name for its own. Built, 22 regression
  tests run (the three that failed before fail the same). Seen in the maintainer's game: "it
  works correctly" (what was checked not stated).

- **(Windows, Linux) Fixed: the Party Roster Limit 32 mod's empty portraits are repaired with KMRP alone
  (issue 82, F5)** (2026-11-01,
  [`docs/cleanup-1.6/F5-party-portraits-with-kmrp-alone.md`](docs/cleanup-1.6/F5-party-portraits-with-kmrp-alone.md)).
  KMRP fills the portraits that mod leaves empty on its party selection page, and gives the
  page buttons OK's focus rule. Both need the page's five buttons known by their IDs, and
  until now only the controller patch found them, so without it neither fix ran. KMRP now
  takes them from its own records of the panel's controls (the binder and destructor hooks it
  already has), with no new hook. The controller patch keeps its own copy, so it works
  without KMRP; with both, the second pass changes nothing. Tested with the roster harness's
  fake page, the full build and the layout tests. **Not seen in a game, and not with the mod
  installed.**

- **(Windows, Linux) KMRP's module no longer carries the controller code (issue 82, F1)** (2026-11-01,
  [`docs/cleanup-1.6/F1-kmrp-without-controller-code.md`](docs/cleanup-1.6/F1-kmrp-without-controller-code.md)).
  `kmrp.dll` compiled the whole controller code base, `K1NativeJoystick.cpp` and
  `vendor/K1XboxControls.cpp` among it, for a handful of its own functions, and carried about
  20 KB of the controller's data. Those functions are now in `K1CoreFrames.cpp` (KMRP's frame,
  movie, save and mipmap work) and six files both modules share (`K1EngineMemory.h`,
  `K1GuiControls.h`, `K1MovieWindow`, `K1CursorConfinement`, `K1StatusSummary`,
  `K1PartyPortraits`); `K1NativeJoystick.cpp` and `K1ControllerLayout.cpp` are the controller's
  alone. Dead code removed: `CoreGuiFrameK1`, `CoreMovieFrameK1` and their two hook table
  entries (no patch hooked them since 2026-10-05), the always-false controller option, and two
  counters nothing raised. No behaviour change: both modules export what they did, `kmrp.dll`
  is 19,968 bytes smaller, and the code was compared function by function (118 of 124 in
  `kmrp.dll` identical, every other difference explained in the report). Tested: the full
  build, 16 regression tests. **Not seen in a game.**

- **(Windows, Linux) K1 Modern Driver Compatibility 2.0.1 as its KOTOR Patch Manager patch: on Linux too,
  and on Windows 7 and 8 with its author's build for them (issue 44)** (2026-10-31,
  [`docs/third-party-driver-compat.md`](docs/third-party-driver-compat.md)). Until now the
  installer wrote K1DC's standalone `dinput8.dll` and `.asi` beside the game. Under Proton
  Wine uses its own `dinput8.dll`, so that build loaded only with a launch option an
  installer cannot set, and the Linux installer left K1DC out ("Windows only"). Windows 7
  had none at all: the build imports functions it lacks. Now:
  - **Windows 10 or later, and Linux through Proton:** Synchro's `.kpatch` is a fifth
    bundled patch beside KMRP's (`KpmEdition.cs`, as High FPS Fixes is): its module in
    `patches\`, its 28 hooks with their parameters in `patch_config.toml`, loaded by KOTOR
    Patch Manager's proxy with no Wine override, his documented route under Proton. The
    patch needs KPM 0.7.2's hook parameters; KMRP's runtime, built from the KPM submodule,
    is byte for byte KPM 0.8.0's runtime source, so nothing in it changed.
  - **Windows 7 and 8:** his 2.0.1 build for them (`-standalone-win7`), beside the game,
    since Windows loads a `dinput8.dll` there by itself (`DriverCompatStandalone`,
    `InstallCore.cs`). The PC is asked for the four functions the `.kpatch`'s module needs,
    as before; the tile stays on, noted "Windows 7 and 8 build", instead of disabled.
  - **An older install's standalone files** are removed by the next install or restore, on
    both systems; a standalone K1DC of the player's own means KMRP installs neither, and
    says so (the two would change the same places).
  - The Linux installer's tile is on by default, like Windows'.

  Vendored unchanged from his 2.0.1 release (2026-10-25), in
  `third_party/Included/k1-modern-driver-compatibility-2.0.1 by Synchro`; 2.0.1's hooks are
  2.0.0's, byte for byte, so the overlap checks hold. Tested: both installers build,
  `Test-DriverCompatImports.py` (the module's imports, the Windows 7 build importing nothing
  Windows 7 lacks, the route), `Test-ProtonResourceCompatibility.py`, `Test-KpatchSource.py`,
  `Test-RuntimeKpatch.py`, `Test-ControllerKpatch.py`, and `Test-InstallerPatch.ps1` with
  cases 8 (over an older standalone install) and 9 (Windows 7 faked) rewritten, 115 checks
  passed. **Not seen in a game, not run on Windows 7 or 8 or under Proton.**

- **Fixed: with a controller, the mouse cursor could stay visible at the top of the screen
  (issue 85)** (2026-10-31). When the pad takes over, KMRP parks the cursor at the top
  centre and sets its own reason in KOTOR's mouse-hide mask. KOTOR's HideMouse hides the
  Windows cursor only if Windows says it is showing at that moment, and with no mouse
  plugged in (a handheld booted into Steam, the Xbox app's virtual keyboard) it may not be.
  When Steam Input's virtual mouse brought a pointer back, it stood at the park spot, and
  KMRP saw its reason still set and never hid it again. Now, while the pad is in use, KMRP
  looks four times a second, not every frame: a Windows cursor over KOTOR's own window
  with KOTOR in front, or KOTOR's drawn cursor made again, is hidden again through the same
  engine call, at most three tries in a row that change nothing, so a pointer it cannot
  hide (the Steam overlay's) is left alone. Mouse and keyboard take the cursor back as
  before. Each re-hide is written to `kmrp-controller-events.log` with debug logs on.
  Tested: both modules build. **Not seen in the game, and not on a setup without a mouse.**

- **(Windows, Linux) Fixed: Restore Original with the game still running stopped with a stack trace (issue
  75)** (2026-10-31). The driver compatibility patch's restore deleted `dinput8.dll`
  directly, and while KOTOR runs Windows keeps that file locked: the player saw .NET's
  "Access to the path is denied" and its stack trace, three times in a row in the issue's
  log. The delete now goes through `FileGuard.Delete` (`InstallCore.cs`): it clears the
  read-only flag, tries again for about four seconds, then says plainly which file is in
  use and what to close. Install and restore share that one message (`KpmEdition.cs`
  too). Tested with a held, read-only `dinput8.dll`: the plain message after 1.9 s, removed
  once released; both installers build. **Not seen with the real game running.**

- **An Icon Size slider for feat, Force power and skill icons (issue 80)** (2026-10-31,
  [`docs/ingame-text-options.md`](docs/ingame-text-options.md)). On the Text Size and Font
  page, with a preview of a feat, a power and a skill icon beside it. 25% is the game's own
  icon, 50% (the default) KMRP's size until now, 100% three times that (192 px at 1440
  lines). The list rows grow where the icons outgrow them; at the default nothing changes.
  The engine draws the icons at the size (KMRP, a mod's or the game's files alike), so the
  slider moves as smoothly as the text sliders; the first build made icon files at every
  step and stalled the game. Tested with the page's 70 measured layouts and the rows at
  every height. **Not seen in the game.**

- **Two fonts: Original Font and HD Font** (2026-10-31,
  [`docs/ingame-text-options.md`](docs/ingame-text-options.md)). At the maintainer's request
  the old HD font is gone from the Text Size and Font page, which offers **Original Font**
  and **HD Font** (until now "(New) Original HD Font", still the default). A saved choice of
  the old HD font reads as HD Font. Its atlases are left out of the art pack (591 KB
  smaller, `ASSETS_VERSION` 9); its TXI files stay, as every style's size reference. Tested:
  `Test-TextOptions`, `Test-OverrideFontMetrics`, `Test-NativeAssetsBank`, the module
  builds. **Not seen in the game.**

- **A mod's copy of a file KMRP changes keeps both the mod's changes and KMRP's, by its
  format (issue 79)** (2026-10-31, [`docs/mod-file-inventory.md`](docs/mod-file-inventory.md)).
  Until now a file a mod put in `Override` won whole over KMRP's copy of it, so KMRP's change
  was lost: the tutorial popup's sharp icons with a mod's `tutorial.2da`, the enlarged feat
  and power icons with a mod's icon (K1CP's 14 weapon feat icons stood small in KMRP's
  rows), the swoop race fix with a mod's model. Now the run time makes each of KMRP's
  generated files again from the mod's copy, by its format, never by its name:
  - **any 2DA** is merged three ways against vanilla (`macos/tools/kmrp-2da.h`,
    `kmrp-merge.c`): KMRP's cells only where the mod left vanilla's, the mod's value where
    both changed one (logged as a conflict), rows found by their name and never by their
    number, the mod's rows, order, numbers, columns, format and `DEFAULT:` kept;
  - **a picture** KMRP makes from a game picture is made the same way from the mod's
    (`KmrpDeriveImage`); **a model** gets KMRP's change only where the part it changes is
    still the game's (`KmrpSwoopHudModel`);
  - **a layout**: a control the mod moved keeps the move on KMRP's calibrated place
    (`K(vanilla) + round(R(mod) - R(vanilla))`; it used to lose KMRP's calibration), a
    line-up the mod made stays one, and a file already scaled for another resolution is no
    longer refused: exactly as made at its own size, converted from its canvas elsewhere,
    with KMRP's calibration once where a control was only scaled from the game's.
  What a mod's file switches off is logged by name as `[KMRP] compatibility:` lines. The
  tools record what each generated file is made from in the set (`kmrp_derive.txt`), so
  cached sets are made once more (stamp `art 3`). Tested on files (new
  `Test-ModCompatibility.py`, several table schemas under names no KMRP code knows, every
  picture format, the model, the layouts, every input byte for byte unchanged), and the
  existing layout, game art and icon tests: see the inventory. **Not tested in the game,
  and not with a real community mod's files.** The Mac does not run it yet.

- **(Windows) Windows Auto HDR and RTX HDR stay on with KMRP (issue 73), and menus no longer flash on
  NVIDIA's layered path (issue 14)** (2026-10-30). KOTOR is an OpenGL game, and NVIDIA's
  "Prefer layered on DXGI Swapchain" present method is the only way Auto HDR or RTX HDR
  reaches it. That path showed frames the game had not finished drawing: the white flash.
  So since 2026-09-19 KMRP set the game to "Prefer native", which also switched off HDR
  for players who had chosen layered for it. Now KMRP draws each frame offscreen and shows
  it only when finished, always, as one of its engine changes (`K1OffscreenFrame.cpp`), so
  the layered path is clean. KMRP no longer touches NVIDIA's setting at all: the module's
  own check and the installer's are removed (`K1RuntimeNvidia.cpp` deleted). An install
  finds the "Prefer native" an earlier KMRP install or module wrote, by its record
  `KMRP\nvidia.manifest`, and removes it while it is still KMRP's. Seen in the
  maintainer's game on the layered path: "it works perfectly", "the smoothest this game
  has ever played". Not seen with HDR on, since that display has none, nor on AMD or
  Intel. The NVIDIA self-test (`Test-NvidiaPresentMethod.ps1`) is rewritten for the
  removal and passes all six cases on the maintainer's PC.

- **The controller patch on its own gives a GUI mod's screens its button prompts**
  (2026-10-30, Controller Live Adaptive Layout). The controller patch used to carry 16 of the
  game's layout files with its prompts added (the party, swap-tabs, LT and RT cues, the
  Controller Layout entry, the travelling A, the combat cues), and these took the place of a
  mod's file for the same screen. Now it adds the prompts while the game starts to whichever
  file the game would load, a mod's or the game's own, and carries only its Controller
  Layout screen. Beside KMRP nothing changes: KMRP's screens carry the prompts already.
  The result matches the old files field for field. Started in a scratch game without
  input: a mod's Equipment screen kept its own layout and gained the RB cue. Not yet looked
  at in the game.

- **The sets no longer carry the screens Live Adaptive Layout makes** (2026-10-30). Each of
  the 66 resolution sets held its own copy of the 73 screens that are now laid out while the
  game runs, which the run-time file always covered. KMRP's art pack now leaves them out
  (52.1 MB to 50.9 MB) and the size's folder in KMRP's cache holds none. The 32-slot party
  roster is built from the screen laid out for the size instead of the set's copy. A
  screen that cannot be laid out shows the game's own, with a line in the log. Tests pass;
  installed in the Steam game, not yet seen there.

- **KMRP works for a Windows user name in any script** (2026-10-30). KMRP's cache lives
  under the user's profile, and until now KMRP passed its paths in the system's code page:
  with a user name that page cannot write (a Cyrillic or Chinese name on a Windows set to
  a Western language), no screen was laid out, no per-size set made and no KMRP folder
  given to the game, without a word. KMRP's helpers now take every path in Unicode, and
  the folders given to the game use Windows' short names. Checked with a folder named in
  Cyrillic and Chinese on the test PC; not yet tried on such a Windows profile.

- **Live Adaptive Layout covers every layout file the game uses** (2026-10-30). The
  message popup (Exit Game, Solo Mode, overwrite and delete save), the area map and the
  conversation box are now laid out at run time from the game's file or a mod's, with
  KMRP's popup sizing, map picture rectangle and the controller's A labels made as the
  build makes them. That brings the shared path to 73 of 85 layout files. Of the rest, the
  HUD is placed by its own table, the status summary by code each time it opens, eight
  files are never loaded by the game, and one is KMRP's own Controller Layout screen.
  Seen in the Steam game at 3440x1440: "All look right".

- **The galaxy map's planets are where the game puts them again** (2026-10-30). Since
  2026-10-28 Live Adaptive Layout wrote the galaxy map after KMRP had placed its planets
  where the game's own layout has them (issue 67), so they stood in High Resolution Menus'
  arrangement again (Korriban right of the core, Tatooine below it). KMRP now lays the
  screen out first and places the planets on the result.

- **The main menu uses Live Adaptive Layout** (2026-10-30): its five files, a mod's
  included, then KMRP's buttons on the bars of their art as before, bringing the shared
  path to 70 of 85 layout files. Some square controls (the main menu's logo among them, 18
  in all, chosen where it matches the original high-resolution layouts better) now keep
  their centre as a share of the screen's width, which put the logo within a few pixels of
  KMRP's sets at the largest sizes, where it had been up to 9 px off. Both changes seen in
  the Steam game at 3440x1440: "Both look right".

- **The HUD's combat cues follow the HUD and reach a mod's HUD** (2026-10-30). The Y and B
  badges beside Clear and Disengage are now placed beside the buttons wherever the HUD
  table puts them, so they follow the Disengage part at any HUD Size; before, they kept
  the default size's place. A widescreen mod's `mipc*.gui` in Override is now given the
  two badges KMRP's own files carry. The HUD files are recorded in the layout inventory:
  the two the game loads with KMRP are placed at run time by the HUD's table, and seven
  are never loaded. Seen in the Steam game at 3440x1440 with KMRP's own HUD (2026-10-30,
  "Combat Q works"); a mod's HUD file has not been tried in the game.

- **The tooltips use Live Adaptive Layout** (2026-10-30): the five tooltip files, one
  per base size, laid out by the shared rules and gold alone, a mod's file included,
  bringing coverage to 65 of 85 layout files. The remaining main menu, HUD and
  confirmation files were measured the same day: each needs a step of its own first
  (`docs/live-adaptive-layout.md`, coverage inventory). Seen in the Steam game at
  3440x1440 on the HUD's hover tooltips: "it works".

- **The pause notice and party selection use Live Adaptive Layout** (2026-10-30),
  bringing coverage to 60 of 85 layout files. Both are made by the shared rules and
  gold alone, a mod's file included. The pause notice is still placed under the menu
  row by the module, which reads its margins from the laid-out file. Party selection
  is left to the 32-slot roster's own layout while that is active. `dialog.gui`,
  `map.gui` and `statussummary.gui` were audited and stay on the sets for now: the
  dialog needs KMRP's added control and has no upstream sets, the map's rectangle is
  computed per size, and the status summary has no set to compare against. Seen in the
  Steam game at 3440x1440: "looks good".

- **(Windows, Linux) Screens with KMRP's art open without the CPU mipmap stall** (2026-10-30). With
  K1 Modern Driver Compatibility installed, the game believed it ran on a 2003 ATI driver
  and built every uncompressed texture's mipmaps on the CPU each time it loaded: the
  workbench took about 0.9 s to open (912 and 893 ms measured), nearly all of it in
  `gluBuild2DMipmaps` for its two 768x768 pictures. KMRP now tells the game hardware
  mipmaps are available when the driver has them and the ATI extension is only K1DC's
  emulation. The workbench then opened in under 100 ms both times, in the Steam game at
  3440x1440 on NVIDIA. Not tested on AMD or Intel, or side by side for K1DC's effects.
  A workaround: reported to K1DC's author the same day, and to be removed once K1DC fixes
  it. Details and removal steps: `docs/third-party-driver-compat.md`, section 5.

- **(Windows, Linux) Level 2 debug logs time slow frames** (2026-10-30). With `debug-logs=2`,
  `KMRP\logs\kmrp-frame-timing.log` lists every GUI frame that comes 100 ms or more after
  the one before, the screens built in it and KMRP's own time in them, and a summary of
  where the game's main thread was during it: a thread suspends it every 2 ms and reads
  where it is (no debugger; pausing the Steam game from x32dbg killed it).

- **Nine more screens use Live Adaptive Layout** (2026-10-30), the ones whose lists
  the build fits to their rows: the Terminal, the Container, Feats, the Journal,
  Powers, Script Selection, the granted skill popup, the Store and the workbench's
  item list, bringing coverage to 58 of 85 layout files. Their row steps now run on
  whichever file the game would load, a mod's included: lists made as tall as whole
  rows, the Journal's six quest rows, Script Selection's rows centred in their art's
  frame, and the Container widened so "Switch To Give Item" and its badge fit, from
  the caption width the size's prompt manifest carries. All nine pass against the
  66 resolution sets (3440x1440 identical) and 2,430 C/Python layouts. Not yet seen
  in the game.

- **Gameplay and Feedback Options use Live Adaptive Layout** (2026-10-29),
  bringing coverage to 49 screens. Gameplay clones its Controller Layout entry
  from the live Keymapping button and retains custom styling and column spacing.
  Feedback scales its checkbox row template with the shared row scale, retaining
  a mod's template dimensions. Existing entries are preserved and unsupported
  template/list geometry skips only the added step. All 49 screens pass against
  66 resolution sets, 13,226 C/Python layouts, 49 refused hires files and 72 mod
  cases; both module builds and package checks pass. In-game verification is pending.

- **Abilities and the menu tab strip use Live Adaptive Layout** (2026-10-29),
  bringing the total to 47 screens. Abilities carries its list row fitting,
  party-switch cue and sub-tab swap cue into the live layout; the tab strip
  places LT/RT cues from the resulting tab rectangles. Mouse/keyboard and
  controller modes share the geometry. Existing mod cues are preserved, and
  missing or blocked cue placements are omitted. All 66 resolution sets,
  12,686 C/Python layouts, 47 refused hires files, 36 cue-mod cases and both
  module/package checks pass. In-game verification is pending.

- **3D preview rendering has first preload priority** (2026-10-29). The six
  class-selection previews and the main-menu preview get one initial native
  render with color output disabled before their first visible draw. The hidden
  pass uses zero local/global animation delta and temporarily disables framebuffer
  effects, restoring the original draw buffer, effects and time before display.
  Optional GUI texture uploads wait for these previews. File preparation still
  runs on the controller worker; graphics work runs on the GUI thread. Verified
  in the Steam game at 3440x1440: the maintainer reported "it looks correct now",
  and logs confirm hidden initialization before the first visible draw on both
  class-screen openings and the main menu. Other sizes remain not play-tested.

- **(Windows, Linux) Level 2 class-model diagnostics** (2026-10-29): record the native texture
  build queue, texture count, lock state and changed/unuploaded texture IDs
  before and after the first four class-selection draws. The existing GUI log
  records visible model controls but cannot establish texture readiness. This
  diagnostic records the reported black models on the first New Game opening;
  the underlying cold-render cause remains unidentified. It delegates the native draw
  once and does not overwrite another patch's Draw handler. After the first
  test found no pending uploads on either opening, it also records each model
  scene's render count and light state. Snapshots are buffered until draw four
  to reduce file I/O during the initial frames.

- **Controller GUI preloading shares the controller picture worker** (2026-10-29).
  Movie frames submit class-selection footer preparation and controller GUI scene
  dependencies; file reads, decoding and drawing run on the existing background
  worker. Skipped movies and resolution changes use the same queue. KMRP's HUD
  texture requests can join it through an optional export; the controller works
  alone using the game's normal GUI sources. Engine texture upload and resource
  registration stay on the GUI thread. Standalone controller HUD sizing now
  ignores leftover KMRP size settings, keeping the standard size; HUD and text
  sizing belong to KMRP. Production worker tests cover standalone and combined
  source paths, deduplication, resize and the HUD sizing boundary. In-game preload
  timing and appearance remain untested.

- **Class selection uses Live Adaptive Layout** (2026-10-29), bringing the total
  to 45 screens. Both mouse/keyboard and controller modes use the live geometry.
  The enlarged class option and model preview keep their fixed frame margins;
  the game's old class-button border art is cleared where the source still uses
  it, while a mod's replacement art is preserved. The existing controller Select
  and Cancel treatment reads the resulting live rectangles. Geometry matches the
  66 prebuilt layouts within the existing rounding tolerance, exactly at
  3440x1440. The full 45-screen regression passes 12,146 C/Python comparisons,
  and the core module build and package checks pass. In-game verification of
  this migration is pending.

- **Pazaak gameplay has four action areas with the controller** (2026-10-29).
  Play Hand Card (X), Flip Hand Card (LB), End Turn (A) and Stand (Y) share one
  row, with the right action strip and red backing mirrored onto the left. The
  new pair use the game's localized captions and native press flash. Controller
  focus starts on the leftmost hand slot and moves through all four slots,
  including empty ones; playing preserves the consumed slot. A playable
  nonflippable card disables only Flip, and an empty slot disables both actions,
  with gray captions and dimmed badges. The PC flip controls and legends draw
  only for mouse input. Native turn restrictions remain in effect. Verified by
  the maintainer in the Steam game at 3440x1440: "works flawlessly". Production
  mock tests cover 4,092 card/mode/turn cases plus focus, drawing and color
  transitions; package checks pass. Other sizes and controller families are not
  play-tested. The corrections and native behavior are recorded in the
  [controller layout reference](docs/controller-live-adaptive-layout.md#pazaak-gameplay-action-strip-2026-10-29).

- **Pazaak's side deck screen with the pad, drawn as the Xbox drew it** (2026-10-29, the
  maintainer: "lets actually recreate the xbox screen with geometry", the layout then chosen
  from previews the same day). The Xbox game's own pazaaksetup.gui and its picture
  lbl_pazaak01 were measured (the maintainer's copy; nothing of it is in the repository):
  a left panel under the available cards, a middle column (a box with a curved arrow and
  "Y Add card", the Available Cards bar coming out of the left panel, the Chosen Cards bar
  opening into the right frame, a box with a second arrow, the Play bar) and a right frame
  with a slot under each chosen card. With the pad in use the screen is now that, drawn at
  the panel's size around the cards where KMRP's layout puts them: the left panel 25% wider
  than the Xbox's with its three columns spread to fill it, the right frame's two columns
  spaced so the three gaps across it are equal, the middle column centred and 25% wider
  with what stands in it at the Xbox's size, the same dark margin round every outline and
  the same gap between the column's parts, the lower box square at its foot and the Play
  bar square at its top as in the art. The picture is drawn over the Pazaak table (the
  gameplay screen's lbl_pazaak, whichever the game loads), each part a colour at an opacity
  fitted to the Xbox art over its own table (the backdrop black at 0.80, the panels 0.86 to
  1.0), so the table shows through as on the Xbox; the cards stay solid. Add Card (the
  screen's own hidden switch button, Y) and Play (A) are hints in their boxes, glyph and
  caption centred together; LT and RT stand beside the list titles with the Xbox's cyan
  arrows. Y moves the focused card and LT and RT switch lists as the game already did; A
  presses Play (the screen has no A of its own; a remap, now allowed on this screen in the
  mini-game input class). With the mouse the screen is as the game has it.
  `UpdatePazaakSetupPadK1`, `SetupLayoutForK1` and `SetupPictureK1` in
  `K1NativeJoystick.cpp`; `K1_PAZAAK_SETUP_PROMPTS` and `KmrpGlyphPictureK1` in
  `vendor/K1XboxControls.cpp`. Seen in the game, after these fixes from the maintainer's
  play tests the same night: the cards' columns found within half a card (the layout's
  own differ by a pixel, BTN_AVAIL00 at 52 and BTN_AVAIL01 at 53, and taken one by one they
  scattered the cards); Add Card bound from the layout as the game binds Play
  (`InitControl` 0x0040B930 with BTN_YTEXT, as 0x00681E64 binds BTN_ATEXT; the PC game binds
  BTN_YTEXT only on the table's screen, so the switch was never loaded nor drawn, its text
  settings unset, as a dump of the two buttons showed), its caption set with `SetStrRef`
  0x00415E50 and given the list titles' blue (`SetColor` 0x00414E10, every frame, the game
  setting its own on each focus change); Add Card and Play centred on the column; the table
  picture referenced once in the world so the screen's picture is made as it opens (the first
  game of a session showed the table alone before the layout came in behind the wager box);
  and nothing changed until that picture is made, so the screen changes in one step.
- **Saving with the pad: the name popup stays up** (2026-10-28, the maintainer: "whenever
  saving a new save, or overwriting a new one the moment the enter name popup shows up it
  closes the menu and doesn't save"). The pad's A reaches the game as a press and a
  release, and `CSWGuiManager::HandleInputEvent` (0x0040C8E0) hands each to whatever
  screen is in front at that moment. The press on Save opened the name popup, and the
  release then reached the popup, whose handler (0x006CB040) takes A without looking at
  the value: it confirmed the empty name at once, and `WriteGame` closed the menu. The
  mouse never does this: its button-up goes only to the control that took the capture at
  the button-down (`SetCapture` 0x0040A1C0, `HandleLMouseUp` 0x0040A170), and a screen
  opening in between clears the capture. The pad now has the same rule, at the manager
  (`GuardReleaseTargetK1`, `K1NativeJoystick.cpp`, the maintainer's choice of "the
  cleanest way"): the screen in front at a press is kept, and its release is made the
  inert 0x41 when another screen is in front by then. It replaced character creation's
  name-entry guard on 0x006FA220 (`GuardNameConfirmK1`, 2026-09-25), which covered the
  same fault on that one screen, so the controller patch still has 38 hooks. Seen working
  in the game. The popup then showed no glyphs ("the popup has no glyphs now"): it was a
  screen the prompt code did not know, and as the top modal it blanked the save screen's
  badges behind it too. It now shows A on OK and B on Cancel, never focused, since its
  handler answers both whatever holds focus (`K1_SAVE_NAME_PROMPTS`, `kmrpa_svnmok`,
  `kmrpb_svnmcncl`; OK and Cancel bound at +0x68 and +0x22C, vtable 0x007576D0).
- **The galaxy map with the pad** (2026-10-28, the maintainer: "the cycling through the
  planets with controller is wrong, and also the button glyphs need to be added and the
  buttons need to be non focusable", and "two planets get highlighted"). The map's own
  dispatcher (0x00695980) took Left and Up for the previous planet and Right and Down for
  the next in planets.2da's order, which jumps about the map, while the panel's base
  handler moved the focus over the planets and onto Travel and Cancel, so a second planet
  was lit beside the selected one. KMRP now owns the directions there
  (`NavigateGalaxyMapK1` in `K1NativeJoystick.cpp`): Left and Right go to the next planet
  across the screen, Up and Down to the next one up or down, round at the ends, among the
  planets the game lets the player pick, selected as the game's own two routines do it
  (the old button unselected, `SetSelectedPlanet` 0x00563B60, the new button selected,
  `DisplayPlanet` 0x006933A0), and the focus stays on that planet. Travel shows A and
  Cancel B (`kmrpa_galtravel`, `kmrpb_galback`, bound at +0x1F24 and +0x20E8 by the panel's
  constructor), never focused: the dispatcher answers A and B whatever holds focus. The map
  left `K1_NATIVE_DIRECTION_PANELS` and joined `K1_OWN_CONFIRM_DISPATCHERS`. The planets
  were seen right in the game; the glyphs were not there at first ("no glyphs are there, on
  the buttons"), because the prompt painter only looks at the screens `IsK1MenuPanel`
  knows, and the map was not one of them.
- **Character creation with the pad** (2026-10-28, the maintainer's play test of a new game):
  * Square is Cancel on the custom and quick step lists, pressed wherever the focus is and
    never focused ("please add square for cancel (it should not be focusable)"): its badge
    `kmrpx_custcncl` / `kmrpx_quikcncl`, shown always, where it was an A shown only while
    the D-pad was on it; `K1_CANCEL_BUTTONS` and `PressCancelK1` in `K1NativeJoystick.cpp`,
    sharing one lookup (`ListedButtonK1`) with Advanced Graphics' X for OK.
  * Attributes and Skills keep the D-pad on their rows: Down from the last row no longer
    reaches OK, nor Left and Right the bottom row ("make it not focusable as well, just the
    buttons work when pressing them"); A on a row is OK, Y Recommended and B Cancel, as
    before. Up and Down go round the list, the last row to the first and back ("make the
    list bottom go to top when pressing down and reverse") (`NavigatePointsScreenK1`).
  * Class selection shows Select (A) beside Cancel (B) with the pad in use ("can we split
    the button here and have one for select with x ... only in controller mode ... make
    the gaps between the art arrows and the gab between the buttons equal"). The capsule
    and the arrows are the screen's own picture (`lbl_cg_clsssel`), so the controller patch
    measures them in it from Cancel's middle and draws a copy with two capsules, each its
    old rounded ends and a column of its middle, every gap equal (26 or 27 texture columns
    at 3440x1440, as the arrows' were); Select is a button made like Cancel with the game's
    "Select" (string 236) and an A badge (`kmrpa_clssel`), kept off the focus.
    `ClassSelectArtK1`, `UpdateClassSelectPadK1` in `K1NativeJoystick.cpp`. With the mouse
    the screen is as the game has it. On each capsule the glyph and its word are centred
    together, the word moved over by half the glyph and its gap (`KmrpBadgeCentreK1`): with
    the word centred and the glyph beside it, the pair stood left of the capsule's middle
    (the maintainer saw it, "horizontally"). The first build crashed as the screen opened:
    Select's word went to the button's text box (+0x154) instead of its text parameters
    (+0x16C), which the game's SetText (0x00415E00) takes, and the game wrote it into its
    own read-only data (the crash dump of 2026-10-28).
- **No lag opening HUD Size and HUD Text; their Y, X and B as large as the settings
  screens'** (2026-10-28, the maintainer: "there is lag when entering hud text or hud size
  and the glyphs there are too small"). From the controller patch's log of that game:
  * Opening HUD Size drew 11 Xbox-style HUD frames at 1290x72 on the game's thread, 31 to
    141 ms each, 0.7 s in all. The page makes each preview piece from Graphics' `LBL_GAMMA`
    (1290x72 at 3440x1440) and places only the shown style's pieces (`UpdatePreview`), so
    the other style's, hidden, kept that size and the controller's sweep drew them at it.
    Each piece now takes its place in the preview as it is made (`AddShown`,
    `K1HudOptions.cpp`), so they are drawn at the preview's size, before they are shown.
  * Every picture drawn on the game's thread listed the drawn-picture folder anew, most of
    its cost: a 44x44 badge took 31 to 109 ms, a 60x60 picture drawn without the listing 0
    to 16. The sweep now writes every picture of the frame, lists the folder once and then
    sets their fills, before the frame is drawn (`g_k1DeferListing`, `K1FinishSweep`,
    `vendor/K1XboxControls.cpp`).
  * The pages' badges were labels the caption's line and three eighths tall: 44 px at
    3440x1440, a 38 px glyph beside Graphics Options' 67. They are now sized so their glyph
    is as tall as a settings screen's badge on a button of that size: the area the
    button's border fills times 0.9375 (`kmrpy_optgfxdef`), over the 0.86 of its square a
    glyph label's picture fills (`K1OptionsPad.h`).
  * `Test-HudOptions.py`, `Test-TextOptions.py`, `Test-NativeTextLayout.py`,
    `Test-ControllerKpatch.py` and `Test-PartyRosterGui.py` pass. Modules `kmrp.dll`
    `974F2A05...` and `kmrp-controller.dll` `F2BBB141...` swapped into the maintainer's
    game with the art pack they were built with (`360EB88E...`).
  * Seen that day: both pages flashed as they opened, and HUD Size still paused on every
    opening, though by then its log showed no picture drawn on a second visit. The pages
    set their pictures by name, which since the controller patch draws them is no texture:
    each piece showed as a missing texture for the first frame, and the engine looked each
    one up in vain at every opening. The controller patch now exports
    `KmrpSetPictureK1` (a picture set as its drawing for the border's size) and
    `KmrpPictureBatchK1` (a batch listed once), which the pages use through `K1OptionsPad.h`,
    falling back to the engine's own by name without the patch. HUD Size sets its preview's
    pictures in one batch once the preview is laid out (`SetPreviewPictures`), each drawn
    once, at its final size; both pages set their badges in a batch. Modules `kmrp.dll`
    `A1C04269...` and `kmrp-controller.dll` `73D69798...` swapped in.
  * HUD Size's first frame then took 363 to 427 ms at every opening: the images the page
    set were released as it closed, so their textures were loaded again. The page keeps
    one image of each for the session (`KeepImage`), and the mouse and keyboard HUD's
    textures are loaded two a frame while the intro movies play (`KmrpPreloadHudPagesK1`,
    called from KMRP's movie frame or, with the controller patch holding that hook, through
    `KmrpMovieFrameK1`). Seen right: "only on first opening".
  * The first opening still waited about 200 ms ("pictures 200" in the opening log, 14 on
    later ones): the controller patch drew the Xbox-style HUD preview's 16 pieces then, at
    the preview's sizes, which come from Graphics Options' layout and so cannot be known
    while the movies play. While Graphics Options is up, KMRP now works out each of those
    pictures and its size with the page's own code (`PreviewPieces`, `PreviewArea`,
    `SizedOnScreen`, shared with the page) and the controller patch draws them on its
    background thread (`KmrpQueuePictureK1`, `K1QueueSceneTexture`, the thread that draws
    the Controller Layout ahead); a picture not finished when the page opens is drawn then
    as before. `kmrp.dll` `B7787883...`, `kmrp-controller.dll` `7E3E1AF3...`. Seen: the
    first opening's pictures took 48 ms against 194 ("there were no delays"); the rest is
    the engine loading the drawn pictures as textures as the page is first shown.
  * The day's diagnostic logging (the opening's timing, slow prompt frames, the badge
    placements and caption ink readings, the preview's queue) taken out again once each
    question was answered. Final `kmrp.dll` `5D324F23...`, `kmrp-controller.dll`
    `44687A62...` (both from one full build), art pack `CF75A220...`.
  * Then the pages' Y and B stood a few pixels left of Graphics Options' own (the
    maintainer's screenshots at 3440x1440: Default's at about 504 against 511, Close's at
    1393 against 1398). Their Default and Close are copies of Graphics' buttons with the same
    captions, so their glyphs now take the settings badges' own boxes,
    `kmrpy_optgfxdef` and `kmrpb_optgfx`, read from the controller patch's table
    (`K1ControllerBadgeShapes.inc`, included by `K1OptionsPad.h`); the HUD page's X, which
    has no counterpart, stays beside its caption. `kmrp.dll` `D4EF8EA1...`; not yet seen in
    the game.
  * That box was where the build drew the glyph, beside a caption of the game's own size;
    the controller patch places Graphics' badges beside the caption as it is on screen, so
    at 3440x1440 the pages' Y and B stood far left of their captions (the maintainer: "in
    advanced settings tab its correct copy it from there"). They now keep the badge's
    height and line and stand beside the caption as the controller patch's do: the glyph's
    right a quarter of the area's height from the caption, then 5 px further right, where
    the maintainer still saw them off (tried 2, 8 and 4 px first). `kmrp.dll` `266025AB...`.
  * Then the pages' Default and Close copy Graphics Options' badges exactly (the
    maintainer: "can Text size and font copy the buttons layout for Graphics options
    Default and close buttons?"; Close's glyph still stood about 3 px right of Graphics').
    The badge's label is placed as `ShowK1BadgeOverlay` places it, step for step (the
    badge sized as `K1UniformBadge` sizes it, beside the caption's font width,
    `K1CaptionInk::CaptionWidth`, where the engine's ideal width it used before is found
    in steps of ten), and the controller patch turns it into the glyph's box and drawing
    with the code Graphics Options uses (`KmrpBadgeGlyphK1`, around `K1DrawnBadge`). The
    5 px offset is gone. `kmrp.dll` `5162D648...`, `kmrp-controller.dll` `64C650BE...`.
  * Still 3 px off in play: both modules' logs showed KMRP's pages could not read the
    font (its letters' middle -1, so the button's middle) and KMRP had not moved those
    captions onto their letters either (their drawn top still the layout's 1227). A font
    whose texture was not loaded yet when its text was first placed bound nothing
    ("the texture bound nothing", dialogfont10x10b), and the failure was kept for the
    session. The engine's `Bind` (0x004214B0) binds nothing while textures are locked
    or the texture is still the null placeholder. Fonts are now read where the game
    uploads them: a new hook at 0x004216F1 in `CAurTextureBasic::BuildAndStoreTexture`,
    just after `glImage` (`KmrpTextureUploadedK1`, `CMP [EBX+0x20],-1.0f`, 7 bytes, the
    same in the CD and GOG builds), reads each font's letters once per load from its
    OpenGL name (+0x58), and a picture a caption's art waits for. Read from elsewhere (the
    controller patch, which has no such hook), a texture is read only once uploaded, from
    that name, never through `Bind`; one not uploaded yet is not recorded as failed (a
    quarter-second retry, tried first, was dropped: the maintainer, "Instead of retry
    shouldn't hook the correct spot in the chain once?"). A new hook, so the game's
    `patch_config.toml` gains its row. `kmrp.dll` `1309875E...`, `kmrp-controller.dll`
    `1BA1971F...` (both still log the badge placements); not yet seen in the game.
- Controller glyphs beside a caption stand on the middle of its letters, top to bottom,
  not of its line or button (the maintainer saw them high on the Map screen's two left
  rows, 2026-10-28: "make the glyphs be centered to the vertical middle of the button
  text", "make it in the code linked to the button text"). Where the letters stand in
  the line is read from the font's own picture, once a font on the game's thread (the
  font is the texture: its Bind, then OpenGL's read of it), each character's inked rows
  mapped through its cell's texture coordinates as `CAurGUIStringInternal::Draw`
  (0x0045A850) maps them onto the line; the lines are placed in the text's rectangle by
  its alignment as Draw places them. So it follows any font, a mod's too, and the
  caption's own characters. Shared by the controller patch's badges
  (`ShowK1BadgeOverlay`) and KMRP's pages (`K1OptionsPad.h`), in the new
  `src/controller-native/K1CaptionInk.h`; a font that cannot be read keeps the line's
  middle. The first build kept the glyph's label inside its button, and as the label is
  the button's height that undid every move (its log: the menu font's capitals from 290
  to 883 thousandths of the line, so the letters' middle 587, and each badge back at its
  button's top); it also read the font again for each caption, as each text holds its own
  reference to the font, so a font is now known by its information. `kmrp.dll`
  `0F368A10...`, `kmrp-controller.dll` `81CEDBBD...`; seen right by the maintainer.
- Every text centred top to bottom in its box is drawn with its letters' middle on the
  box's middle, not its lines', on every screen (the maintainer, 2026-10-28, of captions
  sitting low on their buttons' art: "on all screens please, every single one"). The
  letters are low in a line: in the menu font the capitals run from 29% to 88% of it,
  so a centred caption stood about 3 px below a 39 px button's middle at 3440x1440. At
  each draw (`KmrpTextStringDrawK1`, `CentreLetters` in `K1TextLayout.cpp`) the string's
  top (+0x08, which `CAurGUIStringInternal::Draw` places the lines from when the
  alignment at +0x46 has 0x10) is moved up by the letters' distance below the line's
  middle, read from the font's picture (`K1CaptionInk.h`, the same reading as the
  glyphs); kept while the layout leaves it, worked out again when the layout writes
  another, given back when the text stops being centred; its height is not touched. The
  controller's glyphs follow the letters there. A controller patch without KMRP leaves
  the captions where the game draws them. `kmrp.dll` `87EC1A84...`,
  `kmrp-controller.dll` `659FC270...`; seen in the game.
- A caption whose control has no art of its own goes on the middle of the box the art
  behind it draws (the maintainer: "still not centered on the art"): KMRP reads the
  picture behind the control (an earlier label's stretched fill that holds it, else the
  panel's), finds the box from the control's middle row out to the lines that bound it,
  a thin rim line included, and draws the letters on its middle (`ArtCaptions`,
  `BarMiddle` in `K1TextLayout.cpp`; the picture read as the font is,
  `K1CaptionInk::ReadTexture`). A wide bright band ends a box where it starts; a box
  under half or over half again the control's height is ignored. The controller's
  glyphs now follow the string's own drawn top (`K1CaptionSignature` places a glyph again
  when it moves), with no test for KMRP's module. `kmrp.dll` `02403A03...`,
  `kmrp-controller.dll` `95B9DA41...`; the maintainer found the screens "fairly okay".
  Then the bottom row's captions looked about 2 px low on every tab (the maintainer, of
  Inventory's Use Item: "it should be centered", "read it from the art directly"). Read
  from the art, they were on its box: the tray's rims at texture rows 1228 and 1303, the
  middle at 1271, where the letters stood. Two changes, chosen that day:
  * The rim beyond each edge is the first row the light rises to and then falls from,
    not the brightest row within reach: on the 84 px bottom row the reach held the
    screen's frame line above the tray, so its top rim was missed and its bottom one
    taken. The box runs from rim to rim through their middles, both sides alike (here the
    same 1271; the Map's Party Selection a pixel lower, 1248).
  * A caption's letters are centred on the average of each letter's own middle
    (`K1CaptionInk::Middle`; letters and digits, punctuation only where there is nothing
    else), not on the middle of all their rows together, which the few full capitals set:
    the menu font's capitals run from 29% to 88% of the line and its small capitals, most
    of a caption, from 40% to 87%. Every centred caption rises about 1 to 1.6 px at
    3440x1440 on every screen, and the controller's glyphs with it, since the controller,
    KMRP's captions and KMRP's pages share the function. `kmrp.dll` `5B672F24...`,
    `kmrp-controller.dll` `83AD8161...`.
  * Then a pixel more up ("maybe include 2 more pixels from the top border of the art"):
    a box found in the art takes two more of the art's rows at its top
    (`kArtTopBorder`), so its middle is a row higher. Captions on buttons with art of
    their own are not moved by it. `kmrp.dll` `2A030AC6...`; seen: "its pixel perfect now".
  The move was made at the caption's draw only, so a glyph placed when a screen first
  came up stood where the caption had been and moved a frame later ("as if it gets drawn
  twice once with a pixel too high up then normal"; hiding it for that frame was
  refused: "it needs to still be there when I swap tabs"). It is now also made where
  the caption is placed, in the rebuild `CSWGuiText::SetExtent` (0x00416280) ends with
  (`KmrpTextStringWrapK1`), and as soon as the art box is found, so whoever sets a
  caption's rectangle reads its final place back. `kmrp.dll` `90CCE8F6...`.
- The in-game menu's Close and the button beside it have the Character screen's own
  rectangles on every screen and at every size (the maintainer, 2026-10-28: "make all of
  these have the same exact location and size ... so when I scroll through the tabs,
  the close is all the same"). The game's files agree (Close 393,410 146x28, its
  neighbour 247,410); the high-resolution sets did not: at 3440x1440 Equip's Close was
  2117 779 wide, Inventory's 2122 774 wide, Script Selection's and Party Selection's
  2118, against Character's 2112,1230 785x84, and Inventory's Use Item 1333 770 wide
  and Equip's 775 wide against 1328 785 wide. `tools/menu_bottom_row.py` sets them from
  each size's own `character.gui` as built (in `prepare_universal_resources.py`, after the
  steps that adjust layouts), and the gold files carry it (four files, six controls), so
  Live Adaptive Layout's table has it too. Journal's, Messages' and Map's wide buttons are
  not the neighbour and keep theirs. The neighbour ends where Close starts: Character's
  own pair overlapped by a pixel (Scripts to 2113, Close from 2112), which on Party
  Selection made Done and Back overlap and KMRP's 16-slot roster refuse the layout; so
  Scripts is now 784 wide at 3440x1440 and every neighbour with it. The roster's check
  that a layout is a scaled copy of the game's (`CheckFit`, `K1PartyRosterGui.cpp`) now
  allows a pixel per 1440 rows instead of one pixel at every size: at 15360x8640 Done is
  Character's 3500 wide where one scale for Done and Accept gives 3503. `kmrp.dll`
  `6DCFD9BA...`, art pack `CF75A220...`; not yet seen in the game.

- **Live Adaptive Layout: Inventory, Equipment and Character** (2026-10-28, after the
  options screens; [docs/live-adaptive-layout.md](docs/live-adaptive-layout.md)). The three
  screens GUI mods change most are laid out at run time too, from a mod's file or the
  game's own, with two of the build's steps repeated at run time:
  * Equipment's item list made as tall as whole rows (`fit_list_to_rows`, ROW_LISTS; 336
    to 313 px at 1024x576);
  * the R3 cue by the party portraits (`add_party_switch_cue`), which the controller
    patch's R3 prompt is drawn on, now that KMRP's layouts carry it beside that patch. The C
    adds the control by appending to the file's GFF sections, nothing already in it moved.
  * Gold's text alignments are carried too (Character's `LBL_LEVEL`, 12 to 10, at every
    size), and a field's rule is chosen up to a constant factor, so `LBL_LEVEL`, half as
    wide as stretching makes it, is no longer 296 px at every size. The options screens'
    table is unchanged by that.
  * Then 30 more screens, the ones KMRP's build gives no step of its own (the maintainer,
    2026-10-28: "Ok lets start"): character creation (`abchrgen`, `maincg`, `name`,
    `portcust`, `skchrgen`, `custpnl`, `qorcpnl`, `quickpnl`, `leveluppnl`), `saveload`,
    `savename`, `messages`, `questitem`, `galaxymap`, `areatransition`, `barkbubble`,
    `computercamera`, `maininterface`, Pazaak's three, the workbench's `upgrade` and
    `upgradesel`, and `loadscreen`, `splashscreen`, `titlemovie`, `credits`, `fade`,
    `debug`, `ntscpat`. Gold's border fill style is carried where it changed one, as its
    alignment is (Pazaak's `BTN_PLRSIDE1`). `classsel` waits for a rule of its own (its
    class buttons are upstream's width-plus-margin); `dialog`, `pause`, `partyselection`
    and `statussummary` for a check against the module's own run-time placing. 44
    screens, 235,752 fields, 94.58% exact, 3440x1440 identical; C equal to Python in
    11,876 layouts. `kmrp.dll` `6D8B0DF4...`; not yet seen in the game.
  * `Test-LiveLayout.py`: 14 screens, 71,544 fields, 94.47% exact, 5.35% a pixel off, 123
    further: 49 scroll-bar values the engine replaces, 57 on screens from 3008 px wide (the
    portraits' second button and the cue, 2 to 5 px), Key Mapping's 8, 9 single fields at
    15360x8640; every other field the set's at every size (checked at 3440x1440 only until
    now); C equal to Python in every field in 3,780 layouts, the cue's included.
  * Module `kmrp.dll` `ACA3146F...` (759,296 bytes) swapped into the maintainer's game, the
    previous one in `KMRP\backups\kmrp.dll.before-live-layout-2-2026-10-28`. Not yet seen
    in the game.

- **X is OK on Advanced Graphics and Advanced Sound** (2026-10-28, the maintainer's
  request). A toggles the focused box there (V-Sync, Soft Shadows, Frame Buffer Effects,
  Force Software), and OK's badge was A as well, so confirming from a box meant moving to
  OK first. X now presses OK wherever the focus is, as Y presses Default (`PressOkK1` and
  `K1_OK_BUTTONS` in `K1NativeJoystick.cpp`, the remap table's new row), and the badges
  are `kmrpx_optgfxadv` and `kmrpx_optsndadv` (`build_controller_prompt_textures.py`,
  `K1XboxControls.cpp`, `K1ControllerBadgeShapes.inc` regenerated: the same areas, glyph
  X). `Test-ControllerKpatch.py` passes; `Test-ControllerPromptAssets.py` needs KMRP's sets
  built again, since their prompt manifests still name the A badges. Modules swapped into
  the maintainer's Steam game the same day (`kmrp.dll` `C131A070...`, `kmrp-controller.dll`
  `719C062E...`; the previous ones in `KMRP\backups\*.before-x-ok-2026-10-28`), and seen
  working there with the correction below. The Mac:
  [handoff item 103](docs/macos-handoff-1.5-to-1.6.md).
  * **V-Sync and Frame Buffer Effects chosen with the pad were not saved** (the maintainer,
    the same day: with the mouse they were). The pad's A reaches a focused check box as a
    press and a release. `CSWGuiButtonToggle::HandleInputEvent` (0x0041ADB0) ticks the box
    on the press only, but the button's handlers run on both (0x00418750 stores the value
    at `+0x4C` and calls them either way), and `OnVSync` (0x006DDB60) and `OnFrameBuffer`
    (0x006DDB10) flip their setting on every call, where `OnSoftShadows` (0x006DDB30) and
    Force Software's handler (0x006DFC50) test `+0x4C` first. So the box showed ticked and
    the setting was flipped back. The echo guard on `CSWGuiPanel::HandleInputEvent`
    (`GuardPanelEchoK1`) now makes a release of 0x27 handed to a focused check box inert.
    Modules `kmrp.dll` `CD8E1904...`, `kmrp-controller.dll` `96E0E017...` swapped in
    (previous ones `*.before-toggle-release-2026-10-28`). **Seen in the game** by the
    maintainer the same day at 3440x1440: V-Sync and Frame Buffer Effects chosen with A and
    confirmed with X are kept ("all works good").
  * EAX on Advanced Sound: Left and Right press its arrows (`K1_CYCLE_ROWS`, the offsets
    checked against the panel's binds: `BTN_EAXRIGHT` +0x4E0, `BTN_EAXLEFT` +0x6A4) with a
    press, as Texture Quality's, which work. The game's own `OnEAXRight` (0x006DFBF0) raises
    the level only up to `min(3, CExoSound::GetBestEAXAvailable)` (0x005D6460), the best EAX
    level the sound device reported at start; without an EAX device that is 0 and the row
    cannot be raised by the mouse either. `EnableEAXControls` (0x006DDF40) also disables it
    while Force Software is on. In the maintainer's game the + does nothing with the mouse
    either (2026-10-28), so the row is capped by the game and nothing is changed.

- **(Windows) `Test-OverrideFontMetrics.py` links again** (2026-10-28). Since the art pack
  (`b5cbd6a`, 2026-10-19) `K1RuntimeAssets.cpp` calls `KmrpPack::ReadHeader`, `ReadIndex`,
  `Unpack`, `Unfilter` and `IdentityText` (`K1AssetPack.cpp`), which its harness neither
  compiled nor stubbed, so the test stopped at the link (LNK2019, five symbols) and had not
  run since. The harness stubs them as `party_roster_runtime_harness.cpp` does, in place of
  its stub of `KmrpXpressDecode`, which the module no longer calls there: the font
  callback takes its metrics from the test's fixture, never from the pack. It passes: 11,880
  font cases and the loader's checks. Its pass recorded in `docs/font-scaling.md` on
  2026-10-18 was before the pack, and true then.

- **Live Adaptive Layout: the options screens laid out at run time, from a mod's file or
  the game's own** (2026-10-28; [docs/live-adaptive-layout.md](docs/live-adaptive-layout.md)).
  * A GUI mod's options screen in `Override` used to take the place of KMRP's whole file,
    laid out for 640x480. Now the module lays out the file the game would load, the
    player's when it is laid out for the game's size and else the game's own (from
    `chitin.key`), for the size in use, into the folder searched before the set and
    `Override`. Eleven screens: `optionsmain`, `optionsingame`, `optautopause`,
    `optgraphics`, `optgraphicsadv`, `optmouse`, `optsound`, `optsoundadv`,
    `optkeymapping`, `optkeyentry`, `optresolution`. A mod's file laid out for another
    size is left to the game, as before.
  * The method, measured first, read-only: High Resolution Menus' hand-made sets follow a
    few rules on each control's value in the game's file (scale with the height, stretch
    with the width, keep a square's shape, keep a row template). One rule per field
    reproduces 92.1% of the fields of its 48 sets exactly in every set, 99.0% of the
    values. KMRP's corrections are the gold 3440x1440 file's, carried to each size as a
    ratio against the rule, applied only where the file has the game's own extent: a
    control a mod moved keeps the mod's place, and one the game does not have gets a
    default rule told from its shape.
  * `tools/build_live_layout.py` makes the table (`macos/tools/kmrp-livelayout-table.h`:
    rule numbers and gold's values, nothing of the game's) and holds the layout in Python;
    `KmrpLiveLayout` in `macos/tools/kmrp-guiadapt.c` is the same in C, for the Windows
    module (`AdaptLiveLayoutK1`) and the Mac; the list gutters (`PADDING`) are the build's.
  * `testing/regression/Test-LiveLayout.py`: against KMRP's 66 sets the 11 screens' 35,640
    `EXTENT` fields are 95.13% exact, 4.85% a pixel off (the maintainer accepted the
    rounding pixel, 2026-10-28) and 9 two or three pixels off, listed in the document;
    3440x1440 identical but for colours' last decimals; C equal to Python in 2,970
    layouts, mods' files included; a file laid out for 1920x1080 refused.
  * Found on the way: the engine re-places a list's scroll bar from the list's own extent
    as it loads (`CSWGuiListBox::Load`, 0x0041D5B0, then `SetExtent`, 0x0041BF80), so the
    wrong scroll-bar extents High Resolution Menus gives about 12 lists never show.
  * Module `BD9742A5...` (744,448 bytes) installed in the maintainer's Steam game the same
    day, the previous one (`876BAF04...`) in `KMRP\backups`. **Seen in the game** by the
    maintainer the same day at 3440x1440, the options screens from the main menu and the
    pause menu: "works perfectly". Other sizes and a mod's file in `Override` are verified
    by the test only.

- **The Xbox HUD's frames drawn at the size they are shown; the controller patch carries no
  texture** (2026-10-28). Phases 4 and 5 of 5.
  * The 17 frames of `tools/build_xbox_hud_art.py` and the name bar's six slices are
    outlines now (`outlines()`, from the same numbers: each region between two curves
    followed at a sixteenth of a pixel, each widened polygon by shapely, each paint an item
    at its opacity). Drawn at the size of today's drawings they differ by 0.01 to 0.65 of
    255 on average. They are scenes that fill their boxes, as the HUD stretches its frames
    over their controls.
  * Module: the sweep reads progress bars too (`CSWGuiProgressBar`, vtable 0x0073E7A0, its
    border's parameters at +0x7C and its progress's at +0xF0: the health and Force bars),
    and sweeps the GUI manager and the in-game interface's every frame; the manager the
    menu lookup gave is none in play with no menu up. The HUD's `SetFill` compares the
    name a fill stands for (`KmrpLogicalFillK1`), so that it does not set its frame again
    over the drawing every frame. A drawn texture's TXI adds `clamp 3`, which the frames
    had, so the description box's two ends meet without a seam.
  * Phase 5: the patch carries 17 layout files, the glyph bank and SDL, and no texture;
    `Test-ControllerKpatch.py` fails if one is carried. The controller patch is 2.61 MB.
  * The Mac's controller assets (`macos/tools/make_controller_assets.py`) carry every
    drawn picture (`CARRY_DRAWN`), since the Mac's module does not draw them: since
    phase 1 the shared `make()` had been leaving them out for it.
  * Not yet seen in the game.
  * Corrections the same night, seen in the game by the maintainer:
    - The target's name bar, the target's slots and the leader's portrait frame were
      white. They are inside the in-game interface's target menu and party members,
      whose controls are in no panel's list; the sweep now reads the interface
      (`CSWGuiMainInterface`, 0xC8CC bytes) for the vtables of labels, buttons and
      progress bars.
    - Empty places of the row, the first slot's frame, the map's frame and a two-line
      name's bar slices were white: the HUD draws those by stamping one spare label at
      several sizes in a frame. Each stamp now asks for its picture at its size
      (`KmrpStampPictureK1`).
    - A picture set by name flashed white until the next frame's sweep (focus moving, a
      target turning hostile, a slot appearing). Whatever sets a picture by name now gets
      the drawing of it at the size its border fills, drawn there and then
      (`KmrpDrawnFillK1`: the control found from the border's place in a label, button,
      toggle or progress bar, told by its vtable). The HUD, the Controller Layout and the
      remapping screen, the badges' paint and the cues all set pictures through it; the
      remapping screen had set its symbols again every frame by the bare name. The pause
      box's test for its own picture compares the picture a fill stands for.
    - After a cutscene and as combat ended the game left its focus on a target slot with
      nothing in it, which this layout hides: no slot looked selected, the first place
      was not lit, and right went left from the hidden slot's place. The HUD lets go of
      such a focus, so the first place is the selection.
    - Debug level 2 also logs each picture set by name, each fill the sweep replaces, and
      each panel's active control with its flags and border pictures.

- **The Controller Layout screen and the swoop prompt drawn at the size they are shown**
  (2026-10-27). Phase 3 of 5.
  * The diagram's controller is now Xelu's own outlines: frame 0 of the Xbox Series and
    PS5 layers of `Vector Source.fla`. The PNGs it was made from are those frames at twice
    the size, without the logo, the button letters, the small icons and the D-pad's
    arrows. The vector tool leaves out each outline that is not on the PNG's ink
    (`diagram()` in `build_controller_glyph_vectors.py`); drawn over the PNGs they differ
    by 2.3 and 1.7 of 255 in alpha. The board is three parts: the silhouette with its
    glow, the family's A, B, X and Y, and the leader lines over them
    (`controller_drawn_art.layout_diagram`). Drawn at 2048x1024 it differs from today's
    texture by 0.38 (Xbox) and 0.41 (PlayStation) of 255 on average.
  * The backdrop's ten pieces (`controller_layout_backdrop.py`) are drawn by an outline
    twin of their pen, `OutlinePen`, from the same calls. PIL replaces the pixels a shape
    covers instead of blending, so each shape is cut by every shape drawn after it, which
    also lets one colour be one item. Each piece is within 0.02 to 1.06 of 255 of today's.
  * The swoop race's prompt is a texture on the race HUD's 3D model, which the sweep does
    not see: the module draws it before loading it (`KmrpDrawnPictureK1`), at
    128 x screen height / 480 (384 at 1440 rows).
  * Module: a scene can have its glyphs fill their boxes (the backdrop and hairline,
    which the screen stretches) and a cap on its size. The full-screen backdrop, a
    gradient with no edge, is drawn at most 1024 px wide and stretched as before; at
    full size it would be a 20 MB file and a pause for nothing to see. `kmrp-glyphs.bin`
    scenes carry two more u32 per scene. The drawer reads up to 4096 items in a glyph,
    not 64 (C and C#; the illustrations have up to 61 after merging).
  * The controller patch is 2.58 MB instead of 5.3, the installer 61.0 MB instead of
    63.7.
  * The build: `build_controller_glyph_vectors.py` loads the font tools only where it
    fits pictures, so the build does not need scipy. scipy is now listed in
    `requirements.txt`, which the font tools always needed.
  * Tests: `Test-ControllerKpatch.py`, `Test-ControllerGlyphs.py`,
    `Test-NativeAssetsBank.py` and `Test-ControllerPromptAssets.py` pass.
  * Correction, the same night: the first build showed white boxes in place of every
    picture drawn at run time, phases 1 to 3 (seen by the maintainer). The hairline's
    gradient had 17 stops; the module reads at most 16, and it reads the bank in order
    and stops at the first glyph it cannot read, so it read 104 of 113 glyphs and none of
    the pictures (its log: "104 glyph outlines and 0 pictures read"). The Python drawer
    has no such limit, which is why the comparisons passed. The hairline has 13 stops
    now, and `controller_glyphs.pack` refuses any glyph the module would refuse, so the
    build fails instead.
  * Second correction: opening the Controller Layout then crashed the game (an access
    violation in `kmrp-controller.dll`, seen by the maintainer at 3440x1440). The C drawer
    (`macos/tools/kmrp-glyphs.c`) made a picture's whole 8x8 sample grid at once, about
    1.3 KB a pixel: nothing for a badge, about 2 GB for the board at about 1800x900, which
    the 32-bit game could not have, and the drawer did not check. It now draws four pixel
    rows at a time (`glyph_rows`), about 2 MB for the board, freed when the picture's file
    is written. A drawing over its 8 MB cache is written band by band and not kept, and
    one that runs out of memory draws nothing instead of crashing. The pixels are the
    same: `Test-ControllerGlyphs.py` compares a 950x615 drawing, which takes the banded
    path, with the Python drawer, byte for byte (925 drawings in all).
    **Correction (2026-10-28):** the two sizes above were estimates. The board was drawn
    at 1520x760 (the module's log), so the whole grid was 1.38 GiB, not "about 2 GB at
    about 1800x900"; and four rows of it are 7.5 MiB for that board, not "about 2 MB"
    (about 20 bytes a sample, 64 samples a pixel, computed). The cause and the fix are
    as written. The mechanism as a whole is described in
    [`docs/controller-live-adaptive-layout.md`](docs/controller-live-adaptive-layout.md).
  * Third correction: the Controller Layout's backdrop stayed white. It is the panel's
    own border (the layout file's root BORDER), not a control, and the sweep looked only
    at controls. The sweep now reads each panel's border too: `CSWGuiPanel::m_pBorder` at
    +0x5C, its parameters at +0x14, the panel's extent at +0x04
    (`CSWGuiPanel::StartLoadFromLayout`, 0x0040A680, read from the game's code).
  * The screen took about 2.5 s to open the first time each session at 3440x1440: the
    board 1.39 s, the gunnery station 0.49 s, the freighter 0.34 s (the maintainer's log).
    The drawing is 64 samples a pixel by the exact integer rules; filling each row only
    between its crossings was tried and measured no faster (1.15 s against 1.00 s for the
    board, slower for the backdrop), so it was not kept. Instead the pictures are drawn
    before the screen is opened (the maintainer: in the background as the game starts and
    right after the resolution changes, the change itself still instant). By events, not
    by time (the maintainer: a delay depends on each machine's processor and drive): when
    the size changes, the screens up are noted; once the game has laid them out again for
    the new size and they have held for a frame, and a whole frame has gone by in which the
    patch drew nothing (`KmrpPicturesSettledK1`), the module makes the screen as it is
    when opened, `kmrplayout` loaded and every control bound, never shown, reads each
    picture's size and takes the copy apart (`probeLayoutPictures`,
    `K1ControllerLayout.cpp`). As the game starts, from the first such frame with a screen
    up. `layout-predraw=0` in `configs\kmrp-controller.ini` turns it off. Its own thread
    draws each picture, the current controller's first, then the other three families,
    and writes the files (`K1BackgroundWorker`): it calls nothing of the engine's and
    draws without the drawer's kept drawings (`kmrp_glyph_draw_alone`). The game thread
    lists the folder anew once for what is finished. A picture the screen asks for before
    the thread has reached it is taken out of the queue and drawn at once; one being
    drawn is waited for, not drawn twice. Seen working by the maintainer: the Controller
    Layout opens at once after the game starts and after a change of resolution.

- **A on the Resolution screen no longer closes Graphics Options too** (2026-10-28).
  After a resolution was chosen with the pad, the game showed Options, the pad's focus
  moved unseen (up seemed to do nothing), and a small badge stood where Screen
  Resolution's had been, until the screen was left and opened again (the maintainer).
  The cause, read in the 1.03 executable: the screen's own A (`CSWGuiOptionsResolution::HandleInputEvent`,
  0x006E0CF0, event 0x27) plays the sound and calls `OnResolutionChosen(0)`
  (0x006DF690), which sets the mode and pops the top modal panel, the Resolution screen;
  then it passes the same 0x27 on to its focused control, and every resolution row and OK
  has `OnResolutionChosen` as its own 0x27 handler (the screen's constructor), with
  `m_n4c` set from the press (`CSWGuiControl::HandleInputEvent`, 0x00418750), so it ran a
  second time and popped Graphics Options without the flags its own Close sets. The
  manager's modal stack then had Options on top, which the badges painted, while
  Graphics stayed first in the panel list, which the pad's navigation walks. The
  controller patch's hook on that screen (`ResolveResolutionConfirmK1`) now confirms
  once itself (the sound at 0x0040A140, then `OnResolutionChosen(0)`, `ret 4`, as the
  screen's own call at 0x006E0F1E) and turns the event into one nothing there answers. A
  mouse click on OK reaches only the button and is unchanged. Found with debug level 2,
  which now also writes the screens up whenever they change (each panel, and every
  control of the one the pad navigates, with its rectangle), each move the pad makes,
  and each badge as painted with its label's rectangle (`KmrpOptions.h`). A bisect of the
  controller module back to 2026-10-20 had shown the same fault in every build: it is
  the engine's own screen, not a recent change. Seen fixed by the maintainer.
  * With it, the badges follow a screen laid out again for another size: KMRP's runtime
    layout moves the controls of the screens up in place when the new size is observed,
    and the badges, labels of this patch's in no layout file, kept the old size's places
    until something the badge update watches changed. The panel's own size is now one of
    those things (`UpdateK1ControllerPrompts`, `K1BadgesLaidOutAgain`).

- **The tab strip's LT and RT arrows and the remapping screen's symbols drawn at the size
  they are shown** (2026-10-27). Phase 2 of 5. Until now these were PIL drawings at
  128x128 (`build_tab_arrows.py`, `_remap_marks` in `build_controller_layout.py`).
  `tools/controller_drawn_art.py` builds them as outlines from the same numbers: the
  arrow, its frame and its letters (strokes widened with round ends), the orange ring
  with the font's own "?", the padlock, the yellow dot. A soft glow is a stack of thin
  rings around its shape, each as opaque as a Gaussian blur is at that distance from a
  straight edge, 0.5 x erfc(d / (sigma x sqrt 2)). Drawn by the module's drawer at 128 px
  they differ from the PIL pictures by 0.6 to 3.2 of 255 on average per channel. The
  arrows are in `kmrp-glyphs.bin` per family as `TAB_LEFT` and `TAB_RIGHT`, the symbols
  once for every family under `-/`; the build records them as scenes like phase 1's
  pictures (`register_scene`), so the module's sweep draws them with no code change.
  `kmrp-glyphs.bin` grows from 4.90 to 4.96 MB; 131 drawn pictures in all. The
  controller module's build script now runs the build's own Python (`KMRP_PYTHON`, set
  by `build_kmrp.ps1`), because under vcvars `python` named an interpreter without
  shapely and the build stopped. Tests: `Test-ControllerKpatch.py` passes. Not yet seen
  in the game.

- **The controller's other pictures drawn at the size they are shown too** (2026-10-27,
  the maintainer: "everything needs to be run time drawn"). Phase 1 of 5: every picture
  made from a single glyph, which until now were 128x128 textures (256x128 for the
  swap-tabs phrase) stretched over their controls. The combat cues B and Y, the A that
  follows the focus on a Yes or No box, the party cue, the swap-tabs cue, the pause RT,
  and the Controller Layout and remapping screens' button pictures: 120 in all, four
  families. The build records what each shows, its glyph and box (`SCENES` in
  `build_controller_prompt_textures.py`, `scenes_for` in `build_controller_assets.py`),
  in `kmrp-glyphs.bin`. Every frame the controller patch goes over the controls of the
  panels up (`K1SweepRuntimePictures`) and gives each one showing such a picture that
  picture drawn at the size its border fills, keeping each glyph's proportions, once per
  size. A drawn picture's name starts `kmz`, which no code renames for the pad's family,
  and the code that sets a cue's picture by name each frame compares the name it stands
  for (`KmrpLogicalFillK1`), so the two do not undo each other. Seen working by the
  maintainer with a DualSense. The patch no longer carries the 992 pictures it now draws
  (the badges and these): 5.3 MB instead of 8.7, the installer 63.7 MB instead of 66.7.
  They are still made, into `build/controller-standalone/made`, for the badge table and
  the tests, and `build_controller_assets.py --carry-drawn` carries them again, as the
  module's fallback wherever drawing fails (the maintainer: keep the fallback in the
  repository in case they are wanted back). Without them a badge whose label cannot be
  placed shows nothing, where it showed the soft texture. Still to come: the LT and RT
  arrows and the remapping symbols as outlines, the Controller Layout's diagram and
  backdrop, the Xbox-style HUD's frames.

- **Controller buttons drawn at the size they are shown** (2026-10-27; issue 68, the second
  half). The controller patch's badge textures are made for the game's own 640x480 buttons,
  512x64 texels, and the engine stretched them over each badge's label, shrinking them with
  its mipmaps wherever the label was smaller: on the Steam Deck's 1280x800 about two
  texels to a pixel across and one and a half down, and the Map screen's badges looked
  soft (the maintainer, 1280x800, after the outlines of the first half). The patch now
  draws each badge's glyph from its outlines (`kmrp-glyphs.bin`, 930 KB, in the patch)
  with the build's own drawer, moved into `macos/tools/kmrp-glyphs.c` for it, at exactly
  the pixel size of the glyph's box on the label, writes it into its own folder with a TXI
  that turns mipmaps off, lists the folder anew for the engine, and shows it on a label of
  that box: one texel per pixel, at any resolution and on any interface, a size drawn
  once per session. The badge table (`K1ControllerBadgeShapes.inc`) names each badge's
  glyph and its exact box, as the build placed it (`badge_placement`, `glyph_box` in
  `build_controller_prompt_textures.py`). Where drawing fails the stretched texture is
  shown, as before. Seen crisp at 1280x800 by the maintainer with a DualSense.

- **(Windows, Linux) Fixed: Restore Original left KOTOR Patch Manager's runtime behind, and the next install
  stopped** (2026-10-27, seen on the maintainer's Steam game). A restore that finds the
  runtime KMRP installed changed takes it for KOTOR Patch Manager's, and leaves it for KPM;
  unless KPM holds only KMRP's patches, when it removes the runtime as KPM would. Two
  faults: a module changed in `patches\` counted as KPM's Apply (here two modules swapped
  in by hand for a test), and the check that KPM holds only KMRP's patches took only
  modules, so with KMRP's art pack in `patches\` (since 2026-10-19) it never held. The
  runtime stayed, and the next install refused: "Left the existing
  patches\kmrp-assets.pack alone; KMRP was not installed". Now a changed module or art
  pack alone is not a takeover (KPM's Apply rewrites the runtime, its config or its state,
  which still count), and the art pack counts as KMRP's (`KpmEdition.cs`). Restore and
  install seen working on the same game after its leftovers were moved aside.

- **Only the controller patch draws controller buttons** (2026-10-27, the maintainer:
  "the only thing that should write the controller glyphs is the controller mod part of
  it, not KMRP itself, because they are separate"). Each of KMRP's 66 resolution sets
  still carried its own copy of every controller picture, left over from before
  controller support became a patch of its own on 2026-10-05: 872 badge and cue textures
  in the 3440x1440 set alone, about 109 MB before compression, and the Controller Layout
  screen's art. On Windows they are gone from KMRP's sets
  (`prepare_universal_resources.py` makes them only with `--controller-art`); the
  controller patch draws and serves its own, as it does without KMRP. KMRP's layouts keep
  the controls the controller patch places its pictures on, and the prompt list
  (`kmrp_prompts.txt`), whose caption widths the installers' Container fit reads. A blend
  table made from sets without badges carries no glyphs, and `GuiBlend.cs` and
  `kmrp-guiblend.c` then write the prompt list and draw nothing. The Mac's build keeps the
  art (`macos/build.sh` passes `--controller-art`): its controller is KMRP's own (Mac
  handoff item 99). **Not yet seen in game.**

- **Controller buttons drawn sharp at every size** (2026-10-27; issue 68, reported on the
  Steam Deck). Every controller picture KMRP shows, 21 for each of the four pad families
  (the face buttons, shoulders and triggers, Start and Back, the D-pad and its directions,
  the sticks and the swap-tabs phrase), is now drawn from its outlines at the size the
  button gives it. Before, Xelu's 100 px pictures were shrunk into each badge with
  Lanczos, which turned them soft at the 18 to 40 px most buttons use. The outlines come
  from Xelu's own vector source (CC0), the Steam Deck's letters from Raleway ExtraBold
  (SIL OFL 1.1) as in that source, its shoulder digits from the PS5's (the source's digit
  face is commercial and is not used), and eight pictures the vector file lacks or draws
  differently from the PNGs KMRP showed were redrawn as lines and arcs from those PNGs,
  within 0.5 to 1.6 of 255. The look is unchanged; the maintainer approved every picture
  on a sheet beside the old ones. Each face button's letter is now centred on its disc,
  measured from the drawn pixels (Xelu's own were up to 2 px of 81 off). The data is
  `assets/controller-glyphs/glyphs.json`, made by `tools/build_controller_glyph_vectors.py`;
  `tools/controller_glyphs.py` draws it with integer arithmetic only, and the Windows
  installer (`GuiBlend.cs`) and the Mac's `kmrp-guiblend.c` draw it by the same rules for
  a size the build has no set for, through blend table version 6. `Test-ControllerGlyphs.py`
  requires the C drawer to equal the Python one on 924 drawings and every letter to be
  centred within a quarter pixel at 400 px. **Not yet seen in game.**

- **Fixed: a Bluetooth DualSense switched off by Steam's idle timer was never seen
  again** (2026-10-27; issue 71, and issue 54 before it). SDL, which reads PlayStation,
  Switch and Steam pads, was started on the game's movie thread by the first pad read
  (the intro movies), and it hears about a pad coming back only through a window
  message handled on the thread that started it; that thread waits between movies. It
  is now started on the game's main thread before the first movie. Reproduced and
  checked on the maintainer's Steam game with `debug-logs=2`: Windows reported the pad
  removed and back both times; before, SDL listed no pad after it came back; after, the
  pad was read again 0.3 seconds after Windows reported it. The level-2 log now also
  shows what Windows reports about HID devices and the threads involved
  ([controller-sdl-backend.md](docs/controller-sdl-backend.md)). **Not yet confirmed by
  the reporter.**

- **(Windows) Windows compatibility mode is turned off when KMRP patches** (2026-10-27; issue 39).
  With compatibility mode on for `swkotor.exe` (Properties, Compatibility), the game drew
  a black square over most of the screen after patching; the reporter turned it off by
  hand and it was gone. The installer now takes the Windows version modes, reduced colour
  and 640x480 out of the setting it already edits for high DPI, keeping every other flag,
  and Restore Original puts the old setting back exactly. A mode set for all users cannot
  be changed without administrator rights: the installer says where to turn it off.
  `Test-DpiCompatibility.ps1` gained two cases (26 checks pass); its recovery record path
  is now `KMRP\dpi.manifest`. **Not yet seen in the game.**
- **(Windows) The build reuses what has not changed** (2026-10-27). `build_kmrp.ps1` fingerprints what
  each slow step reads (the files' paths, sizes and times; a named file by its content; the
  tools and the Python and PyKotor versions) and skips the step while the fingerprint
  matches: the 66 resolutions' interface (843 seconds), the layout pool (91) and the
  module's art pack (about 180, which was deleted and made again on every build). The C++
  builds compile on every core (`/MP`). A build with nothing changed went from about 20
  minutes to 54 seconds; the module, the runtime and both patches are byte for byte the
  same as from a full build. `-FreshResources` regenerates the interface regardless.

- **(Windows) A full build in 11 minutes instead of 40** (2026-10-27, the same day). The 66
  resolutions are made side by side, one process each, as many as the machine has cores
  less two (`build_resolution` in `tools/prepare_universal_resources.py`): 321 seconds
  instead of 1,900 on the maintainer's 16-core PC, every file in the 66 archives the same
  as from the serial step. A Python file now counts toward a step's fingerprint by its
  code, docstrings and comments left out (`tools/source_fingerprint.py`), so rewording a
  comment in `tools\` no longer makes all 66 again; other files count as before. The set
  archives give every file the same fixed time, as the layout pool already did, so two
  builds from the same inputs make the same archives byte for byte (until now each file
  carried its temporary copy's time). A second build with nothing changed: 1 minute 18,
  both patches the same as the full build's.

- **KMRP's fonts kern** (2026-10-24; [fonts/README.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/fonts/README.md)). The ten
  proportional KMRP Original HD fonts (`fonts/otf`, the `.ttc` and the Font Converter's
  copies) carry pair kerning measured from their outlines (`fonts/tools/kern.py`, run by
  `finish.py`): a modder saw the small-caps a stand apart ("Aw areness", "G a m" in
  Gamesave), as it is a triangle and the fonts had no kerning. Advances, outlines and
  hints are unchanged; the game's atlases are drawn glyph by glyph and come out as before
  (`--check` 0.01% to 0.04%). Console stays without, being monospaced.
- **(Windows) The KMRP Save Editor moved to its own repository and is now the KOTOR Modern Gamesave
  Editor (KMSE)** (2026-10-24), named so nobody takes it to need KMRP. `save-editor/` and
  its build workflow left this repository for [its own](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor); its history went with it, and its changes from
  now on are in that repository's CHANGELOG. The entries about it below stay as the record
  of its time here. The crest's sigil is now committed (`assets/branding/sigil.png`), the
  default of `tools/build_brand_image.py`.
- **(macOS) The installer records the widescreen patch's GUI mode as "GUI files"** (2026-10-24;
  `macos/kmrp-mac.sh`, `options_write`). FTD's widescreen patch gets a "GUI mode" option in
  KotOR Patch Manager, "Standard" (its own layout of the vanilla menus) or "GUI files" (the
  layouts from .gui files, KMRP's), proposed on FTD's branch with the entry points KMRP uses
  put back (FTD516/Kotor-Patch-Manager, `patches/K1WidescreenPatch`; not merged). The
  installer writes `gui-mode=gui-files` to `MacOS/configs/k1widescreenpatch.ini`, also in the
  Mac App Store set, and uninstall takes it out as it does `kmrp.ini`. `kmrp.dylib` already
  asked the patch for that mode itself (`K1Widescreen_UseGuiFileLayouts`) and still does; the
  file is so that the manager shows the mode KMRP runs in and keeps it when it applies again.
  A widescreen patch without the option ignores the file. Tested on Steam's game, 1512x982:
  installed with the package built on that branch, the file was `[Patch Options]`,
  `gui-mode=gui-files` with CRLF, KMRP's log said "the widescreen patch uses the .gui layouts
  (1512x982)" and KMRP's menus showed; with the file changed to `gui-mode=standard` the log
  said the same and the main menu matched (563 of 1,484,784 pixels differ by more than 40,
  the animated fog). Uninstall left the game, its folder and `swkotor.ini` as before.
  `testing/regression/Test-MacInstaller.py` expects the file (0 problems). Not built or run:
  the Mac App Store set; not tested: an install for KPM followed by KPM's own Apply.
- **(Windows, Linux) Fixed: the tutorial popup's icon tiled again on Windows installs since 2026-10-19**
  (2026-10-23; reported by the maintainer in the Steam game with K1CP). Since the installer
  makes every screen size's set ahead (b5cbd6a), `macos/tools/kmrp-gameart.c` ran outside
  the game folder, and it found `chitin.key`'s BIFs by the last `/` in the key's path:
  Windows paths have `\`, so it read `.\data\2da.bif` from the installer's folder, could
  not read `tutorial.2da`, and made none of its 18 files (all or nothing, and silent). The
  game then tiled the original 64-pixel icon. It now takes either separator, as
  `kmrp-guiadapt.c` and `kmrp-swoophud.c` already did; a failure is written to the log;
  and each set's stamp carries "art 2", so sets made without the files are made again.
  Checked: run from outside the game folder it makes the same 18 files, byte for byte,
  as from inside it; `Test-GameArt.py` on the Steam game and `Test-NativeAssetsBank.py`
  pass. Installed in the maintainer's Steam game; **not yet seen in the game.**
- **The HD Original font is now KMRP's own, free under the SIL Open Font License 1.1**
  (2026-10-22; [fonts/README.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/fonts/README.md)). The 11 KMRP Original HD fonts in
  `fonts/otf` were redrawn from the HD atlases as straight lines, sharp corners and arcs:
  every diagonal one straight line where the earlier OTFs (traced with potrace) stepped,
  corners where two edges meet, the rings of © and ® exact circles or ovals, whichever the
  HD letter is. Measured against the HD atlases they were drawn from: 2.3 to 3.4 times
  closer than the traced OTFs (Menu 0.85% against 2.39% mean difference on the ink). They
  follow the OpenType recommendations for CFF fonts (1000 units per em, production glyph
  names, PostScript name, consistent vertical metrics, Windows-only names), are hinted,
  carry the licence and the credit in their name tables, and pass fontbakery's universal
  profile; Windows draws every character of every font. `fonts/KMRP-OriginalHD.ttc` holds
  all 11 with TrueType outlines in one file to install. The game's 17 HD Original atlases
  are now drawn from them ([build_hd_original_atlases.py](tools/build_hd_original_atlases.py);
  about 1% mean change of the letters, MenuSmall's underscore now a bar where the atlas
  cell cut it to a sliver), so no build needs Bank Gothic or Helvetica any more; the art
  pack's version is 7, which makes `build_native_runtime.cmd` build it again. The KMRP Save
  Editor carries the four it uses in `save-editor/fonts`, so it builds with them anywhere.
  **Not yet seen in the game.**
- **(Windows) The Font Converter's window is set in KMRP's own fonts, sharp** (2026-10-22;
  [font-converter.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/font-converter/docs/font-converter.md)). Its titles and text used
  Bahnschrift and Segoe UI drawn without grid fitting, soft beside the Save Editor; they
  are now KMRP Original HD Menu and Descriptions, carried in the program, drawn
  grid-fitted. Its example pictures are made again from the redrawn HD atlases.
- **(Windows) The Save Editor spawns creatures** (2026-10-22;
  [save-editor.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor.md), section 3b;
  [save-editor-format.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor-format.md), section 5.2). On the Map tab,
  a picked floor spot offers Spawn a Creature Here: a copy of someone in the area, or any
  creature the game has, enemy or friendly. A saved creature whose "spawn script fired" flag
  is 0 gets its spawn script run by the game itself on its first update, and ids come from
  the module's own counter, so no script engine is needed in the editor. Written and read
  back in copies of eight saves, and seen in KotOR 1 by the maintainer: a Gamorrean spawned
  on the Ebon Hawk stood there when the save loaded (KotOR 2 not yet tried). A spawned
  creature picked on the map can be removed again; the area's own creatures cannot be removed
  there. Backups now go
  beside the saves, in `Save Editor Backup` in the saves folder, and the editor says where
  after each save. The Equipped section is the game's equip screen: the portrait and the
  slots three across; a picked slot turns the inventory list into what fits it, each with
  Equip. The Map tab was laid out
  again around the map: it fills the panel, and the areas, the picked spot and the help
  moved to a narrow rail on the right with a switch between them. Revert and Save Changes
  moved to the top right beside the settings button; the bottom bar's backup folder went into
  Settings, so every tab is taller.
- **(Windows) Skip Ahead covers the whole of KotOR 1 and leaves the skipped areas played through**
  (2026-10-23; [save-editor.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor.md)). Every chapter from the
  Endar Spire to the Star Forge is mapped from the game's own scripts and dialogs; skipping to
  one plays every earlier chapter first, in order: quests, story values, star maps, items,
  credits, companions, the Jedi class the player picks, the cumulative XP of a full run. The
  areas a player can return to are written into the save as a played area is stored, one-time
  enemies gone, doors open, containers looted, first-visit flags set, so going back shows the
  chapter played. Checked by reading the written saves back; **only the Endar Spire has been
  seen in the game.**
- **(Windows) Skip Ahead leaves a save as a real run would, and pays nothing twice** (2026-10-23).
  The skipped chapters' quests are closed so their people do not offer them again, areas
  already visited are brought to the played state, and what the save already had (looted
  containers, killed enemies, finished quests, bought companions, held items) is not given
  again. KotOR 2 also gets influence, the masters' teachings, the prestige class and, as a
  choice, companions trained as Jedi without their conversations.
- **(Windows) Skip Ahead covers KotOR 2** (2026-10-23; [save-editor.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor.md)).
  Eleven chapters from Peragus to Malachor V and the Ebon Hawk, mapped from the game's files:
  quests, story values, the masters found, companions by gender and side, loot, credits for
  either side, and the XP of a full run by the game's own kill-XP rule read from
  swkotor2.exe. Not yet seen in the game; party influence and the masters' teachings are not
  applied yet.
- **(Windows) Skip Ahead pays the credits and asks light or dark** (2026-10-23). Each chapter now gives
  the credits its quests and conversations pay a full run, worked out per conversation for a
  light-side and a dark-side player, less the payments the main path needs, and moves the
  player's alignment that way. Where the story branches the confirmation asks for the side:
  the dark side kills slot 5 on Dantooine, brings slot 0 back at the Unknown World and loses
  slots 4, 5, 2 and 6, and plays the dark ending. Not yet seen in the game.
- **(Windows) The Save Editor travels anywhere and skips ahead in the story** (2026-10-23;
  [save-editor.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor.md)). The Map tab lists every area of the
  game by planet; Travel Here makes the game itself take the player there right after the
  save loads, an area never visited included, with its arrival scripts and the party, by an
  area-transition event queued in the save. Skip Ahead makes a chapter as if played: its
  quests, story values, items, the XP of a full run (kills by the engine's own rule, worked
  out enemy by enemy) and its loot, then the game's own route on, movies and all. Played by
  the maintainer from a new KotOR 1 save: the Endar Spire skip ended in the Taris apartment
  after the escape pod movie and the vision, at level 3 with a real run's items.
- **(Windows) The Save Editor's Story tab opens on a quest tracker** (2026-10-22;
  [save-editor.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor.md)): active, completed and not started
  quests on the left; the picked quest's journal entry and every stage as a timeline on the
  right, a click putting the quest at a stage; Finish Quest asks which ending (with its XP) in
  a pop-up. A number typed anywhere is taken when the box is left, as if Enter were pressed.
- **(Windows) Settings in the Save Editor and the Font Converter, and bigger text** (2026-10-22;
  [save-editor.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor.md),
  [font-converter.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/font-converter/docs/font-converter.md)). Both have the installer's
  gear at the top right; it opens a Settings pop-up with Text Size (Small, the old sizes;
  Medium, the new default; Large) and Appearance (Dark or Light). The Font Converter gained a
  light mode. The Save Editor's Settings also hold what KSE keeps in `kse.ini`: the KotOR and
  KotOR II folders in use, and the save folders added by hand, each removable. Its moon and
  sun button left the bottom right, so the lists and the editor are taller. Edges of
  buttons, fields and tiles in both were nearly invisible; they now stand at least 1.8:1
  against what they sit on (the Save Editor's about 3:1), measured in each document.
- **(Windows) The Save Editor has its own icon** (2026-10-22;
  [save-editor/assets/icon](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/assets/icon/README.md)): a holocron with a
  KOTOR-style datapad in front, in the holocron's obsidian and blue, with Aurebesh on the
  datapad's screen. It is the window's icon and the program file's (16 to 256 px); the
  header keeps the KMRP crest.
- **(Windows) New tool: the KMRP Save Editor, for KotOR 1 and KotOR 2** (2026-10-22;
  `save-editor`, [save-editor.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor.md),
  [save-editor-format.md](https://github.com/RayesDiyab/KMSE-KOTOR-Modern-Gamesave-Editor/blob/master/docs/save-editor-format.md)). A separate program, not part of
  the installer, for Windows, Linux and macOS (Rust and Slint), in the Font Converter's
  look with KMRP's own fonts, dark and light mode, and KotOR II in its own colours. It
  finds saves without setup (every Steam library, KotOR II's Steam Cloud folder, GOG and
  disc installs, VirtualStore, the Aspyr ports) and lists them like the game's Load screen.
  It edits the character (name, XP, a second class, alignment, attributes, look,
  position, healing), skills, feats and Force powers one at a time, credits, components,
  items, the party (recruited, selectable, influence, bringing a member from another save),
  global variables with a comparison against another save, doors, containers and stores,
  the journal, the galaxy map, Pazaak cards, the cheat mark and the save's name. It fixes
  what KSE players reported: one power removed removes one power, levels come through XP
  and the game's own level-up rather than a level box (KSE's Vitality bug), Max HP and FP
  are not offered because the game recomputes them. Every write copies the save to a
  backup folder first, writes only changed files and refuses while the game runs.
  **Checked**: all 14 saves on the maintainer's PC (10 KotOR 1, 4 KotOR 2) read, written
  and read back unchanged, and edited copies of each read back with every change; an
  edited KotOR 1 save and an edited KotOR 2 save loaded in the games with the changes on
  their character screens. **Not yet**: Linux and macOS builds, GOG and disc installs,
  phone and Switch saves; original Xbox saves are read only (re-signing not built).
  Later the same day, after the maintainer's first look: every feat and Force power is
  listed (not only after a search), in the game's groups with its icon, what the character
  has lit; items show their icons in the inventory and container lists, and the inventory
  and Add an Item have a tab per kind of item (two rows when narrow), with Add Item as a
  bar under the list; the read-only list of equipped items was removed; a back arrow at the top left returns to the saves;
  Choose Game Folder picks which install of a game is used; the other game's data is read
  in the background at start, so the first switch to KotOR II is instant (measured: the
  list is shown within 0.4 s of the click).
  Then everything KSE edits that the editor lacked (from KSE 3.3.7's own feature list,
  not its code): equipment for the player and party (an item taken off loses the effects
  it gave; a new one gets the module's next object id; droid parts only for droids), the
  active party ("With you", two at most, with the Load screen's party pictures), class
  levels up and down (a level down takes back that level's feats, powers, skill ranks and
  attribute point), changing and removing a class, current and most Health and Force,
  Min1HP ("Cannot die"), body, voice and gender on their own, names for party members,
  every portrait, quest stages from the game's journal, the area's creatures, time
  played, copying another save's inventory, and Refresh. **Checked in KotOR 1** on an
  edited copy of a Tatooine save: Jedi Guardian 10 to 11 with the XP following, Bastila
  and Canderous in the party, the new mask worn and the gloves off. On the Ebon Hawk the
  game stands every member around the ship whatever the party says (an area copy taken
  out there went missing, so the editor leaves the area alone). Not yet confirmed:
  whether a newly equipped item's bonuses apply after loading.
  Then a **Map tab and a Stuck? helper**, which KSE never had (`save-editor/src/map.rs`,
  `src/quests.rs`): the area drawn as the game's own map (the .are's calibration,
  NorthAxis included, from reverse-engineering/map-scaling.md), with every door, way out,
  container, thing to use, person and map note, and the player as the game's own arrow
  (`mm_barrow`) turned the way they face. Every marker is a round badge of the game's
  own art: a person's portrait, else the action icon the game shows for it (KotOR 2's
  walking figure for a way out; KotOR 1 has none, so its door cursor). The map zooms with
  + and - beside it or the mouse wheel, and is dragged when zoomed. The areas a way out leads to and the areas the
  save has been to are listed beside it. Clicking a marker or the floor offers Move Here:
  a spot is offered only on walkable floor (the rooms' walkmeshes, surfacemat.2da `walk`)
  with room around it, in front of a thing to use, on either side of a door. Moving into
  another visited area makes the save resume there, with the player given that module's
  object id and its carried items new ones (the first build kept the old ids and the game
  crashed loading it). Finish Quest: a quest's endings from global.jrl with the XP each
  gives (plot.2da `xp` times the stage's `XP_Percentage`), given to the player and the
  party pool. **Checked in KotOR 1**: a player moved within Tatooine stood in front of the
  door facing it; one moved from Tatooine into the Jedi Enclave loaded there by the exit
  with the party; the map arrow pointed as the game's did on a normal map (90 degrees) and
  a rotated one (NorthAxis 3, 180 degrees). Not in the game yet: KotOR 2 moves, Finish
  Quest. What a quest's scripts would also do (items, people, story switches) is not in a
  save; Compare with Another Save copies the switches.

- **Main menu: each button's caption in the middle of its bar** (2026-10-22;
  `KmrpMainMenuBars` in `macos/tools/kmrp-guiadapt.c`, renamed from `kmrp-galaxymap.c`;
  `AdaptMainMenuK1` in `src/controller-native/K1RuntimeAssets.cpp`). The maintainer: "make
  sure the main menu buttons are centered in the art; I feel like they arent vertically
  especially." The five bars of `lbl_mmenubut` are 25 rows apart in its 128 (rows 3 to 25,
  28 to 50, 53 to 75, 78 to 100, 103 to 124), and the sets' buttons 24 apart, so the
  captions drifted from 6 pixels low on New Game to 3 high on Options at 3440x1440. Each
  time a size's set is given to the game, the five main menu layouts are written again
  with every button on its bar's rows, by `LBL_MENUBG`'s rectangle, lifted by one row of
  the art because the engine draws a caption's letters below its button's middle. Only the
  buttons' top and height change; a main menu layout in Override is left to the game.
  **Measured on Steam at 3440x1440**, caption middle against bar middle: before 6, 3, 0,
  -3 and 5 pixels; on the bars exactly 2.5, 2.5, 2.5, 2.5 and 4.5; lifted -0.5, -0.5,
  -0.5, -0.5 and 1.5 (Quit's Q has a tail). Not looked at at other sizes.

- **Controller: the buttons a pad button presses are hints, never in the D-pad's way**
  (2026-10-22; `KmrpPadHintControlK1` in `src/controller-native/vendor/K1XboxControls.cpp`,
  `ControlIsNavigableK1` in `K1NativeJoystick.cpp`). The maintainer: "they should be
  non-focusable with a controller. They should be visual hints." On every screen with a
  glyph table (35 of the game's screens), a button whose glyph is always shown ("X
  Scripts", "B Close", "A Use Item", "Y Default", Pazaak's "A End Turn") works by its pad
  button whatever has the focus, so the D-pad no longer lands on it; the control's panel
  is read at `+0x34`. A glyph that travels with the focus (`FocusOnly`: the main menu's
  entries, Options' entries, Level Up's classes, character generation's choices, Party
  Selection's OK) marks what A presses, and those stay. KMRP's own pages (HUD Size, Text
  Size, Controller Layout) and Pazaak already worked this way. **Checked in the test game
  with a virtual pad**: Options (Down from Exit Game wraps to the top), Character (X still
  opens Scripts), Inventory and Graphics Options; the bottom buttons never took the
  focus. Not tried on the other screens. (Corrected the same day: the Scripts list does
  move with the D-pad; a test of three presses on its three wrapping entries had ended
  where it began.)

- **The galaxy map's planets where the game has them, and mods' destinations kept
  (issue 67)** (2026-10-22; `macos/tools/kmrp-guiadapt.c`, `AdaptGalaxyMapK1` in
  `src/controller-native/K1RuntimeAssets.cpp`;
  [mod-build-compatibility.md](docs/mod-build-compatibility.md)).
  - *The planets.* Every size's `galaxymap.gui` came from High Resolution Menus' sets,
    whose planets and Live slots were placed by hand in another arrangement than the
    game's (Tatooine below the core, Korriban right of it); the maintainer: the placement
    should be exactly the game's. Each time a size's set is given to the game, KMRP now
    writes the map again with every `LBL_Planet_*` and `LBL_Live*` label where the game's
    own 640x480 layout has it, read from the player's `chitin.key`, into the folder the
    game searches before the set and Override (the party roster's). Only those labels'
    rectangles change.
  - *The rule, measured.* The galaxy is drawn at the height of `3D_PlanetDisplay`, about
    its middle, the same scale both ways: the game's 640x480 map against KMRP's at
    1920x1200 on the maintainer's PC fitted 2.47 both ways with no offset (correlation
    0.973), against 528 / 214 = 2.47 from the two rectangles. A label's centre moves from
    the middle by its distance in the game's rectangle times (this rectangle's height /
    214), and its size by the same factor: 24-pixel planets are 71 at 3440x1440.
  - *Mods.* A mod that adds a destination by moving a Live slot ships the game's 640x480
    `galaxymap.gui` in Override, which KMRP had left to the game: the map drew 640x480 in
    the middle of the screen. Such a file now supplies the places instead, at any size.
    A `galaxymap.gui` of another size is left to the game, as before.
  - **Checked by the maintainer on Steam at 3440x1440**: the map against the vanilla game
    "matches perfectly"; with a test file in Override (Yavin moved beside Korriban, Live04
    beside Yavin's old place) the map stayed KMRP's, Yavin stood beside Korriban, and the
    log said so. Not yet with a real mod, and not run on the Mac, which does not call the
    helper yet. The unselected planets look larger against their labels than in the game
    (about 57% against 36%); not looked into.

- **Shops: the item list no longer runs off the screen (issue 61)** (2026-10-22;
  `src/controller-native/K1RuntimeLayout.cpp` and `macos/patches/kmrp-assets/layout.cpp`,
  `ListWider`). Reported on a MacBook Pro at 2336x1460: in some shops, at times, the rows of
  the buy list reached far past the right edge of the screen and the item names were not in
  view. When a shop's panel has loaded, KMRP widens its list by what its usual row's artwork
  needs (List rows, 2026-10-04), and took that row's height from the list's own row-height
  field. The game writes that field only once rows are organised (`OrganizeUnequal`,
  `0x00419F37` on Windows, its one writer; the list's constructor leaves it), so at load it
  held whatever the memory held, and a large value made the list, and its rows, as much
  wider. The height is now the one the shop's rows are built with, 56 at the size's scale.
  Windows read the same field and had not shown the fault. **Checked by the maintainer on
  Windows** (Steam, 3440x1440): the shop's rows inside their box and every name shown,
  opened several times. The Mac change is the same code and has not been built or run.

- **Controller: one place of the Xbox-style action row lit at a time (issue 56)**
  (2026-10-21; `src/controller-native/K1XboxHud.cpp`, `vendor/K1XboxControls.cpp`,
  `KmrpHeldActionSlotK1`). After a fight or a bash that gives experience, the status
  summary ("Experience Points Received") comes up and takes the pad's input. The row was
  drawn from the slot that has the input's focus, which is none while the summary is in
  front, so it lit its first place, while the engine went on lighting the slot it still
  held: two places looked selected, and the D-pad, which the summary has until its OK,
  seemed stuck. The row is now drawn from the slot the HUD holds whatever is in front.
  **Reproduced in the test game and checked by the maintainer with a DualSense**: one
  place lit while the summary is up; A closes it and the D-pad moves the focus again.
  `debug-logs=2` also writes the row's state to `kmrp-controller-events.log` whenever it
  changes.
- **Controller: the galaxy map's description follows the pad (issue 57)** (2026-10-21;
  `src/controller-native/K1NativeJoystick.cpp`, `K1_NATIVE_DIRECTION_PANELS`). The map
  moves between planets itself on Left, Up, Right and Down (`PrevPlanet` `0x00694CA0`,
  `NextPlanet` `0x00694BF0`, which also fill the description through `DisplayPlanet`),
  but KMRP's focus layer took the D-pad and only lit the planets' buttons, so the
  description kept the planet the map opened on. The map is now one of the screens that
  navigate themselves. **Checked in the test game with a virtual pad**: Dantooine,
  Tatooine, Kashyyyk and back, each with its own description, by D-pad and stick.
  A stick tilt held for 0.3 s once went two planets; 0.25 s and the D-pad went one.
- **Controller: the pad log says what SDL lists (issue 54)** (2026-10-21;
  `src/controller-native/K1ControllerBackend.cpp`). With `debug-logs=2`,
  `kmrp-controller-events.log` records the gamepads SDL lists each time the list changes
  and whether a pad that appears could be opened. Issue 54 (a DualSense on Bluetooth not
  seen again after it switched off) did not happen on the maintainer's DualSense, with
  or without Steam running: the pad came back under a new id and was opened each time.

- **Controller: free look looks up and down with the right stick (issue 45)** (2026-10-21;
  `src/controller-native/K1NativeJoystick.cpp`, `FeedNativeCameraK1`;
  [controller-native-path.md](docs/controller-native-path.md), "The camera"). Until now the
  right stick only turned free look left and right. The engine's free-look camera has a
  pitch rate that its own joystick and keyboard code set each frame (`0x0063FDB0`, read
  from the engine); the bridge now sets it from the right stick's Y as well, in free look
  only. **Checked in the test game with a virtual pad**: up looks up, down looks down,
  the view stays where it is left, and left and right turn it as before. Not played by
  hand; the engine's camera-invert option is not applied to it, as it is not to the turn.

- **Controller: the character no longer turns the wrong way or runs in circles
  (issue 46)** (2026-10-21; `src/controller-native/K1NativeJoystick.cpp`,
  `NativeJoystickSkipNormalizeK1`; [controller-native-path.md](docs/controller-native-path.md),
  "Deadzone"). The cause, read from the engine and checked against the maintainer's own
  reverse engineering of KOTOR: the turn rate is `150 + 1350 * (1 - speed / maximum)`,
  negative once the stick's vector is longer than 1.11, so the character turned away from
  the stick and kept turning. Issue 46's logs (1.5.1) show diagonals of 1.13 to 1.24; the
  buffer fix of 2026-10-15 below already keeps the stick within 1, and the hook that skips
  `Vector::Normalize` now scales anything longer back to 1 as well. **Reproduced and
  checked in the test game with a virtual pad**: a diagonal of 1.19 swung the facing 97,
  147, 55, 7 degrees away from the -172 asked for; with the guard it turned straight
  there. Not played by hand, and not tried with a Steam Controller or a DualSense. Also
  measured and ruled out the same day: the chase camera following the character, and the
  cursor at a screen edge (it turns the camera, but the pad parks it at once).

- **The HUD font's black outline is back** (2026-10-21, after a player's report: "This
  font could really benefit from keeping the black border"). The original `fnt_console`
  draws its white letters in a one-pixel black ring; the Original HD Font now does too,
  6 pixels at six times ([hd-original-font.md](docs/hd-original-font.md), "The HUD
  font's black outline"). The same day its letters were rebuilt from geometry on the
  original's own grid (`tools/hud_font_geometry.py`), because Helvetica Bold's 4 and l
  did not match the original's open 4 and slab-footed l, i, I and 1 (the maintainer):
  each letter one or two strokes of a pen the shape of the original's strokes, with true
  curves and straight diagonals, no stairs, and M, N, W, m, w drawn as ordinary
  letters ("The HUD font drawn from geometry"). Its cells are one original pixel wider
  on the right, so the outline is never cut, and its letter spacing that much less, so
  HUD text is exactly as long as before. The KMRP Font Converter gives a HUD font the
  same ring. Art pack rebuilt: 58,721,196 bytes, SHA-256
  `94CC21F2BA75176B23D38EDAC5FAAD8F23A664BD1DA21ED599000E9A1F167708`; the 9's tail is one
  straight stroke, g, j, p, q, y and _ end a pixel above the cell's foot so their outline
  fits under them, and the r's arm is an arch that grows out of its stem, as wide as the original's. **Not seen in the game.**
- **(Windows) KMRP Font Converter** (2026-10-21, at the maintainer's request: "a tool from kmrp
  that just converts otfs to game files easily. Independent from kmrp in architecture.
  But has the branding"). A separate program, `dist\KMRP Font Converter.exe` (727,552
  bytes, .NET Framework 4, one file), built by `font-converter\build.ps1`. Eleven
  tiles, one per distinct letter set of the game's 17 text fonts, in four groups; each
  shows its text in the Original HD Font until a font is picked (TTF, OTF, TTC/OTC,
  WOFF, WOFF2; a collection or variable font opens a picker), then lights orange, and
  green once converted; the Convert button then reads "Converted" until a font, a tile or
  the folder changes. Clear, left of Convert, sets every tile back. Convert writes the atlases at the Original HD Font's 6x size and
  metrics, into the game's Override when the game is found. A pop-up at every start says
  the fonts need KMRP, with DeadlyStream and GitHub Releases buttons carrying their marks
  in the installer's icon blue (`font-converter/logos.html`). Measured on the maintainer's PC: window in 0.2 s,
  17 atlases in 0.47 s. [font-converter.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/font-converter/docs/font-converter.md). **Not yet seen in the
  game, nor run under Proton.**
- **A round o in the Original HD Font, and the font as OTF files** (2026-10-21, at the
  maintainer's request: "this specific letter should be wider so its new width equals
  the already present height"). In the bold Helvetica fonts, the text fonts and the
  HUD's console font, the o and ò ó ô õ ö ø are as
  wide as they are tall, their sides as heavy as the other letters'
  (`tools/build_hd_original_fonts.py`, `RoundO`; [hd-original-font.md](docs/hd-original-font.md),
  "The body and light fonts' o"): the bold o was 49.99 x 53.53 pixels at six times and
  is 53.24 x 53.51, as round as the original's (8.51 x 8.59). The cells are unchanged.
  The three light fonts had it too for a few hours, their o cell widened from 36 to 44;
  the maintainer saw that o as too wide (its original is 5 by 6 pixels), and they are
  back as they were. The six atlases in `assets/hd-original-fonts`
  are rebuilt (the menu fonts' o, the fitted ring, is unchanged), and the art pack's
  version is 6 so the module build makes it again (`build_native_assets.py`,
  `build_native_runtime.cmd`). New: `tools/build_hd_original_otf.py` traces the 17
  atlases into OTF files in `build/fonts/KMRP-OriginalHD-OTF` ("KMRP Original HD
  Dialogue" and so on; `build/hd-original-otf` until 2026-10-21), one file for each of
  the 11 different fonts, with a README.txt of which file is for which text, and both in
  `build/fonts/KMRP-OriginalHD-OTF.zip`; letter shapes, widths and baseline the game's:
  the dialogue line from the OTF and from the atlas, at the atlas's size, differ by 1%
  of coverage on average over the ink. The HUD font's file has its letters only (the
  game's black ring is added by the KMRP Font Converter to the game file it writes), and
  every file's word space has its width in its charstring too, which browsers read (it
  was 0 there until 2026-10-21, and words ran together). They are made from the faces'
  letters and stay in `build/`, not committed;
  `fnt_galahad14` is game art and is not made. The pack and module are in the
  maintainer's Steam game; not seen in the game.
  The same day, from the maintainer's comparison picture: the small menu fonts drawn
  in whole pixels (`dialogfont10x10`, `10x10a`, `16x16a`) had a square o where the
  original's is round, because the corner test asked for 1.2 pixels off a 6 pixel o
  (now whole pixels). They now draw it as a box with round corners (superellipse
  exponent 3, the maintainer's choice of four), and no letter of those fonts is wider
  than the original's, so letters stand the original's 6 atlas pixels apart again (M
  and o were 0.6 apart; [hd-original-font.md](docs/hd-original-font.md)). The OTFs were
  not made again, at the maintainer's request.

- **Remapping in a table** (2026-10-21, the maintainer: "make it a table thats easier
  for the user to understand"; `src/controller-native/K1ControllerLayout.cpp`,
  `layoutTable`). The Controller Layout screen still opens on the drawing; Remap now
  swaps the drawing for a table, as the maintainer chose from mockups: one row per
  action (Interact, Disengage, Add to queue, Undo or flourish, Pause, Switch ally,
  Previous target, Next target, Flourish, Free look), its name and its button's
  picture, a dot after a button that is not the action's own; then, under a line, the
  five that stay (Move, Camera, Action bar, Menus, Solo mode), grey with a padlock; no
  column for menus. Giving an action a button takes it from the action that had it,
  whose row then shows an orange "?" until it gets another (`Mapping::Assign`, the rule
  the harness already tests); on the drawing that action used to wait in another
  button's row. Close or Discard brings the drawing back. The table is 34 controls made
  at run time from the layout file's own, sized from the room between the heading's
  hairline and the help line and from the names measured in the screen's font. Both
  modules build with no warning; `Test-ButtonRemap.py`, `Test-KpatchSource.py`,
  `Test-ControllerKpatch.py` and `Test-GeneratedGuiGeometry.py` pass. Both modules
  are in the maintainer's Steam game. **Not seen in the game.**
  After the maintainer's screenshot of the table the same day: Remap opens only while
  a pad answers (`KmrpPadPresentK1`, new in `K1NativeJoystick.cpp`, the flag the pad
  read sets); without one Remap is grey and the help line reads "Connect a controller
  to remap its buttons." in orange. And "(A) Change button", a hint between the
  hairline and the buttons, is a button now, first of four: (A) Change, (Y) Default,
  (X) Save, (B) Close, all one size, as wide as the longest label clear of its glyph
  and narrower than before so four fit; the view's three take the same size. Change
  does what A on the focused row does, and can be clicked. Built, the same tests pass,
  both modules in the Steam game; not seen.

- **A Default button on the Controller Layout screen as it opens** (2026-10-20, at the
  maintainer's request; `src/controller-native/K1ControllerLayout.cpp`). The view, before
  Remap, now has (Y) Default beside (X) Remap and (B) Back, three across as while
  remapping. It replaces a saved layout, so it asks first, in the box Unsaved Changes
  uses: "Default Layout", "Every action goes back to its Xbox button.", "Replace your
  saved layout?", (A) Default and (B) Cancel; Default saves the original Xbox layout as
  Save would. Default is greyed, and does nothing, while there is nothing to put back:
  in the view while the saved layout is the default, while remapping while the layout
  being changed is (until now remapping's Default was never greyed). The log gains
  `remap-default-ask` and `remap-default-saved`. Both modules build with no warning;
  `Test-ButtonRemap.py`, `Test-KpatchSource.py`, `Test-ControllerKpatch.py` and
  `Test-GeneratedGuiGeometry.py` pass. **Not seen in the game.**
  The maintainer also asked that the first install of 1.6 start on the classic
  layout and later installs keep what is saved. That needs no change and none was
  made: no release saved a layout (`v1.5.1` has no `[Controller Remap]`), a layout
  saved before 2026-10-19 has no `Layout=Xbox` and is not read, and Restore Original,
  Upgrade and the install leave a saved layout's `KMRP\controller.ini` alone
  ([controller-layout.md](docs/controller-layout.md), "The settings file"). Read from the code,
  not run.
  The maintainer's screenshot of the screen on 2026-10-21, at 3440x1440, showed Back's
  caption "Solo mode" drawn into Start's "Last menu / Close menu", which issue 49
  made longer (it was "Map / Close menu"). The screen now moves the two apart as it
  lays itself out, measured in its own font: Start's only as far as RT's glyph
  allows, Back's the rest ([controller-layout.md](docs/controller-layout.md),
  "Captions"). Built, the same tests pass; not seen in the game.
  The layout was checked the same day against issue 49's list, the Xbox manual's
  controls page (page 5, read from archive.org's text of the manual the issue links)
  and the Xbox tutorial lines in `dialog.tlk` (10283, 10291, 41874, 42430, 42461,
  42462, 42475): every button matches but one detail. The issue says X also
  flourishes outside combat; the build flourishes with Y when there is nothing to
  undo, and with L3. The manual names no flourish button at all, and the PC's
  keyboard has Flourish on its X key. The maintainer: "keep it as is".

- **(Windows, Linux) No screen-mode change after a movie** (2026-10-20, after `4a1cd73`). Not yet seen in
  the game. After every full-screen movie, the start-up movies and every story cutscene,
  the game rebuilt its renderer and set the display mode again (`ReInitAurora` at
  `0x00403F07`), because `RestoreResolutionFromMovie` compares the mode it saved with
  640x480 (`0x00403EA7`, `0x00403EB3`), which KMRP's size never is; `movies.md` had
  recorded it and left it for later. Two reports the same day fit it: a player's 240 Hz
  monitor lost its signal for half a second on quitting the game, until they added
  KOTOR Patch Manager's own Movie Patch (by J, which never rebuilds after a movie), and
  the maintainer's screen going black for a moment while playing. That pair now holds
  the game's size, like the other two, written per resolution, so after a movie the
  game only reactivates its window. The unpatched game left applying the anti-aliasing
  setting to that rebuild after the start-up movies, so the branch that skips it at
  start-up (`0x005F92A8`, `jne`) is now two NOPs and the setting is applied before the
  movies, as KPM's Movie Patch does too. Both are part of the movie display mode
  (feature 8), so `original-movie-mode=1` keeps the unpatched behaviour. The engine has
  87 guarded sites; `Test-WindowsEngineSource.py` passes at 69 resolutions and checks the
  new pair's values at each; K1DC's 28 hooks touch none of it. Also the same evening: a
  movie at least as wide or as tall as the screen, a replacement made for it, fills the
  screen again instead of the 16:9 area (`.kmv` 116 bytes).

- **(Windows, Linux) Movies: inside a 16:9 area, and drawn with GDI** (2026-10-20, issue 48). Not yet
  seen in the game, and not run on Windows 7 or with a Radeon.
  - *The 16:9 area* (the maintainer's choice: on 3440x1440 the 2.35:1 story movies filled
    the screen and looked zoomed in). The fit stub in `.kmv`
    (`tools/build_movie_aspect_fit.py`, 116 bytes, 81 until now) fits a movie smaller than
    the screen both ways to `min(client width, client height * 16 / 9)`, and the game still
    centres it from the client's edges. A movie at least as wide or as tall as the screen,
    a replacement made for it, still fills it (in `4a1cd73` it was drawn in the area too,
    2560x1071 for a 3440x1440 movie; the stub was 104 bytes):

    | screen | 640x272 story movie | 640x360 movie | 640x480 logo | a 3440x1440 replacement |
    | --- | --- | --- | --- | --- |
    | 3440x1440 | 2560x1088 (3388x1440 until now) | 2560x1440 | 1920x1440 | 3440x1440, unchanged |
    | 1920x1080 and narrower | unchanged (1920x816) | unchanged | unchanged | unchanged |

  - *GDI instead of DirectDraw:* the byte at `0x00405734`, in the `push 0x5D000000`
    before `BinkBufferOpen`, goes from `00` to `02`, Bink's DIB section, for everyone.
    Issue 48's startup movies were black with sound on Windows 7 with a Radeon; the most
    likely cause is Bink's DirectDraw output not being shown over the full-screen OpenGL
    window, and a DIB section is drawn with GDI. A new site in
    `src/engine/windows-sites.json`; the engine has 84 guarded sites and 457 proved
    instructions (83 and 443 before).
  - *A fallback for anyone it does not fix:* `original-movie-mode=1` in a section of its
    own, `[Movies]`, of `configs\kmrp.ini` (which an install keeps, where it rewrites
    `[Patch Options]`) leaves out the four operands that keep the game at its own size
    for a movie (`0x00403D6C`, `0x00403D78`, `0x005F5B3B`, `0x005F5B43`), so the screen
    switches to 640x480 for movies, as in the unpatched game, which plays them on the
    reporter's PC. For that the operands are a feature of their own, bit 8
    (`tools/build_windows_engine.py`, `K1KpmApplier.cpp`, `WindowsEnginePatch.cs`), and a
    change of resolution in the game leaves those four alone while it is on
    (`FieldInForce`, `K1RuntimeEngine.cpp`).
  - *Tests:* `Test-WindowsEngineSource.py` (69 resolutions, through the installer's own
    reader of the new bit), `Test-KpatchSource.py`.

- **KMRP's files in one folder, `KMRP`** (2026-10-20; the maintainer: "we shouldnt
  clutter the folder like this"). Everything of KMRP's own that was loose beside the game
  is in a folder of its own in the game folder:

  | until now (the game folder) | now |
  | --- | --- |
  | `KMRP.log` | `KMRP\logs\install.log` |
  | `kmrp-kpm.log` and the debug logs (`kmrp-controller*.log`, `kmrp-native-*.log`, `kmrp-layout-lifecycle.log`, `kmrp-confirm-focus.log`, `kmrp-rumble.log`) | `KMRP\logs\` |
  | `KMRP_KPM.manifest`, `KMRP_DriverCompat.manifest`, `KMRP_DPI.manifest`, `KMRP_NVIDIA.manifest` | `KMRP\kpm.manifest`, `KMRP\driver-compat.manifest`, `KMRP\dpi.manifest`, `KMRP\nvidia.manifest` |
  | `kmrp-controller.ini` (the remap, the HUD style, rumble) | `KMRP\controller.ini` |
  | `kmrp-kotor-patch-manager-LICENSE.txt` | `KMRP\kotor-patch-manager-LICENSE.txt` |
  | `swkotor.ini.kotor-ui-backup` and its `.sha256` | `KMRP\backups\swkotor.ini` and `swkotor.ini.sha256` |

  What the game or KOTOR Patch Manager loads from the game folder stays there: KPM's
  runtime and `patch_config.toml`, `patches\`, `configs\`, and K1DC's two files. An
  install or a restore first moves an earlier install's files into place
  (`KmrpFolder.Migrate`: a log is appended after the older lines; the manifest's rows
  follow), and the game moves an old `kmrp-controller.ini` itself the first time it reads
  it. A restore keeps the install log and the `swkotor.ini` backup, as before, and
  removes the folders it leaves empty. The old standalone installer's own backups
  (until 2026-09-29) stay where it wrote them, for its restore. *Tests:*
  `Test-InstallerPatch.ps1` case 1 checks nothing of KMRP's is loose beside the game, and
  a new case 11 installs over the old layout and restores; not yet run (it borrows the
  player's settings files for the run). Both modules and the installer build.

- **The controller uses the original Xbox game's layout** (2026-10-19, issue 49). The
  maintainer's decision: "It should be classic everywhere", with no second layout to
  choose. The Xbox's White and Black are LB and RB, as Xbox 360 and One backward
  compatibility placed them. Sources: the Xbox lines still in the PC `dialog.tlk`
  (10283, 10291, 39458, 41874, 42430, 42461, 42475, 42579 and others), original Xbox
  footage of the prologue and of Pazaak on Taris, the Xbox manual's page 5 and
  StrategyWiki's controls page. **Not yet seen in play:** both modules build with no
  warning and `Test-ButtonRemap.py` passes; nothing below has been pressed in the game.
  - *In the world* (every row can still be remapped on the Controller Layout screen):

    | button | until 2026-10-19 | now |
    | --- | --- | --- |
    | A | interact | interact (unchanged) |
    | X | disengage | add to queue: what A does, because every PC action is queued and the Xbox's "A acts at once" has no PC counterpart |
    | Y | undo the last queued action | the same, and with nothing to undo, flourish the weapons (the Xbox's Y outside combat; L3 still does too) |
    | B | let go of the action bar | the same, and with no slot to let go of, disengage, on both HUDs (it did so with the Xbox-style HUD only) |
    | LB | previous target | pause (White) |
    | RB | next target | switch ally (Black, the game's event 0x09) |
    | LT | switch ally | previous target (0x06, which is also the free-look exit: free look is now left with LT natively, and with R3 as before) |
    | RT | pause | next target (0x05) |
    | Start | the Map | the menu screen used last, read from `CGuiInGame+0x2C`, which `ShowSWInGameGui` (`0x0062C9B0`) writes at `0x0062CA57` and hiding the menu leaves; opened through that screen's own hotkey event, `0xD1` plus its index, and the Map when the field holds no screen. Start still closes the menu |

    The HUD's badge beside Disengage shows B (`kmrpb_cmbt`; it was X's, `kmrpx_cmbt`;
    the control keeps its tag, `LBL_KMRPX`), and the Xbox-style HUD's pause notice shows
    the button Pause is on, LB, in the standard drawing: there is no lighter LB like
    the RT made for that line (`kmr?rt_pause`), which is still built, because the Mac's
    patch shows it until it moves too.
  - *In menus:* RB is Black. On the four screens about a party member it shows the next
    one, as the Xbox Character screen's "(Black) Change Character" (until now R3 did,
    and R3 now does nothing in menus); its event, `0x2B`, is the Journal's sort, which
    was Back's (Back now sends nothing in menus). The party badge on those screens
    shows RB (`kmrprb_party`; it was `kmrpr3_party`, and the tag stays `LBL_KMRPR3`).
    The Journal is the game's own again: X quest items, Y active or completed, RB the
    sort. Until now KMRP moved active or completed to A and the sort to Y; the two rows
    are gone from `K1_BUTTON_REMAPS`, and the badges say Y and RB (`kmrpy_jrndone`,
    `kmrprb_jrnsort`). RB's computer-terminal scroll in conversations keeps working
    through a description of its own.
  - *Pazaak's table,* the Xbox's "(X) Play Hand Card, (White) Flip Hand Card, (A) End
    Turn, (Y) Stand", from `CSWGuiPazaakGame`'s constructor (`0x00680FBC` on):

    | button | does | through |
    | --- | --- | --- |
    | X | plays the focused hand card | the mouse's click, `0x0067EF80` (A's from 2026-10-11, issue 42) |
    | A | End Turn, `BTN_XTEXT` at `+0x6C4C` | its click, `HandleContinue` `0x0067EC20` |
    | Y | Stand, `BTN_YTEXT` at `+0x6E20` | its click, `HandleStand` `0x0067ED00` |
    | LB | flips the focused hand card | its flip button's click, `0x0067DDA0` (`BTN_FLIP0..3` at `+0x62BC`, `0x1C4` apart) |

    Each acts only while its button is on screen and enabled, and all four are taken
    whenever the table is in front, so the game's own A never reaches a hand card. The
    D-pad no longer lands on End Turn, Stand or the flip buttons, only on the hand.
    End Turn and Stand carry A and Y badges (`kmrpa_pzkend`, `kmrpy_pzkstand`; indices
    66 and 67 in all 50 of the menu pack's `pazaakgame.gui` files and the game's own).
    With the pad in use the flip legend's icon is LB, and "X Play Hand Card"
    (`dialog.tlk` 32330) stands on the row under it: two labels made at run time from
    the table's own `LBL_FLIPICON` and `LBL_FLIPLEGEND`, freed with the table, no
    layout file shipped. Where that line stands is a first guess. The side-deck screen
    is unchanged: its own Y and triggers are already the Xbox's.
  - *Remapping:* the saved keys follow the actions (`Interact`, `Disengage`,
    `AddToQueue`, `UndoAction`, `Pause`, `SwitchAlly`, `PreviousTarget`, `NextTarget`,
    `Flourish`, `FreeLook`), and every save writes `Layout=Xbox`, without which a
    layout is not read: one saved against the old defaults, since 2026-10-18, opens as
    the Xbox defaults. A save rewrites the whole section.
  - *Captions* on the Controller Layout screen: "Previous target / Prev tab", "Pause",
    "Next target / Next tab", "Switch ally / Menu action", "Last menu / Close menu",
    "Undo or flourish / Menu action", "Add to queue / Menu action", "Disengage / Back".
  - *Tests:* the remap harness names the new actions and checks every saved key is its
    own; the live tests (not run: they need the virtual pad and the game) expect Start
    to reopen the last screen and RB to send `0x2B`.

- **Marked Empty Containers** (2026-10-19, issue 43; ShaeMyName's K1 Marked Empty
  Containers, with the author's permission). Point at a container or a body with nothing
  left in it and its name ends in "(empty)". On by default, a tile in Advanced Settings.
  - *What KMRP carries:* KOTOR Patch Manager 0.7.1's own
    `K1MarkedEmptyContainers.kpatch`, unchanged (2,502 bytes, `8B1FEAA8...F51F09`), in
    `third_party/Included/K1MarkedEmptyContainers-1.0.0 by ShaeMyName` with KPM's MIT
    licence, the repository it is part of. Its hooks are identical to the source in
    KPM's repository, unchanged since it was added (`663bae4`, 2026-06-29).
  - *What it changes:* one replace hook at `0x00685E69` in
    `CSWGuiTargetActionMenu::UpdateNameLabel`, the call that shows the hovered object's
    name, and 141 bytes of code; no module.
  - *Checked against the 1.03 executable on 2026-10-19:*
    - every address it uses is what it says: `CSWCPlaceable`'s vtable,
      `CSWCObject::GetServerObject`, `CSWSPlaceable::GetItemCount` (its argument 0 counts
      every item), `CExoString::operator=` and `SetNameLabel`;
    - the stack is balanced (`ret 0`, `ret 4`, `ret 4`, `ret 4`, one push each);
    - every jump lands on an instruction;
    - its 5 bytes are the clean executable's.

    It overlaps none of 233 other sites: KMRP's patch and the controller patch with
    the engine recipe, K1DC 2.0.0's 28 sites and 9 import slots, and High FPS Fixes' 36
    hooks.
  - *How the installer installs it:* as High FPS Fixes, a further patch in
    `patch_config.toml`, but with `dll = ""`, as KPM's own `PatchApplicator` writes a
    patch without a module. Nothing goes into `patches\`, and its `.kpatch` goes into
    KPM's patch folder while the option is on. `tools/build_bundled_kpatch_config.py` now
    takes a patch without a module (a detour hook still needs one) and checks it at
    every build; `KpmEdition.cs` writes no module for it and the section without a DLL;
    `KmrpSettings.MarkedEmptyContainers`, `markedEmptyContainers` in settings.json,
    written only when off.
  - *Advanced Settings scrolls.* The seventh tile comes after High FPS Fix; Debug Logs
    moves to a third row. The tiles keep the size six had, two rows in view, and scroll
    (the maintainer's choice):
    - **the scrollbar** sits in the card's right margin and is drawn after KOTOR's
      list scrollbars: arrow boxes with cut corners at each end, a hairline rail, a
      framed thumb with a three-line grip, in the installer's blues;
    - **the controls:** arrows step a row and repeat while held, the rail pages, the
      thumb drags, the wheel works anywhere over the tiles (a message filter, since
      the tiles take no focus), and the scroll eases;
    - **the classes:** `ScrollContent` keeps its scroll through the window's rescaling
      (which places every control from its design bounds); `ScrollViewport` and
      `KotorScrollBar` hold the rest;
    - the page opens at its first row.
  - *Tests:* `Test-InstallerPatch.ps1` case 10 (on: the third patch in the config with
    its one hook and no DLL, nothing in `patches\`, the bundled `.kpatch` delivered,
    the folder as it was after a restore); the other cases now write it off.
  - *Not checked:*
    - " (empty)" is English in every game language;
    - the name is copied into a 256-byte buffer without a length check, which a name
      over 247 characters would overflow (the game's own names are far shorter);
    - KMRP's own code places the PC HUD under that label, fits its text and redraws it
      for the Xbox HUD, so a longer name there wants a look in play.

    **Not yet seen in play,** and the scrolling page not yet seen by the maintainer.

- **(Windows, Linux) Modern Driver Compatibility is left out where it would keep the game from
  starting** (2026-10-19, found while looking into issue 48; `DriverCompatOperations`
  in `src/patcher/KmrpPatcher.cs`). K1DC's two files import six functions Windows 7
  does not have: Ultimate ASI Loader 9.7.4, its `dinput8.dll`, linked with a 2025
  Microsoft toolset (linker 14.51), imports `CreateFile2` and
  `GetSystemTimePreciseAsFileTime`; the `.asi`, built with Rust, imports `WaitOnAddress`, `WakeByAddressAll`,
  `WakeByAddressSingle` and `ProcessPrng`, all four called by Rust's standard library,
  whose minimum is Windows 10 since Rust 1.78. Windows will not load a DLL whose imports it
  cannot find, and the game loads `dinput8.dll` as it starts, so a default install on
  Windows 7 (the option is on by default) would have kept the game from starting. The
  reporter of issue 41 met this with 1.0. The installer now asks the PC for each of the
  six, from the system folder only, and leaves K1DC out where one is missing, with a line
  in its log naming it; the Advanced Settings tile is then off, disabled and marked
  "Needs Windows 8" in amber, and the player's saved choice is kept for a PC that can run
  it. Asked of the PC rather than its version number, so Wine and Proton answer for
  themselves. `testing/regression/Test-DriverCompatImports.py` (new) reads the vendored
  files' import tables: the list is complete and holds nothing stale, the files are the
  ones it was read from (a new K1DC fails it until the list is read again), and the
  installer asks before it writes. `Test-InstallerPatch.ps1` case 9 fakes the missing
  function (`KMRP_TEST_MISSING_IMPORT`) and checks the install succeeds without K1DC.
  **Not run on Windows 7.**

- **(Windows, Linux) K1 Modern Driver Compatibility 2.0.0** (2026-10-19, at the maintainer's request;
  `third_party/Included/k1-modern-driver-compatibility-2.0.0 by Synchro`, `build_kmrp.ps1`,
  `DriverCompatOperations.Version` in `src/patcher/KmrpPatcher.cs`). The installer
  carries Synchro's 2.0.0 standalone build instead of 1.2.0: the glow back on NVIDIA
  cards (missing since 1.3.0), bump lighting on the Hutts' and the Rancor's bodies on
  every card, the lighting paths the game never drew for mods, and a smaller payload
  (the `.asi` 596,992 bytes instead of 1,536,631; `dinput8.dll` unchanged). Checked
  against everything KMRP writes in memory, with High FPS Fixes: none of its 28 sites (8
  in 1.2.0) or 9 run-time import slots collides, and every site holds the bytes it
  expects ([third-party-driver-compat.md](docs/third-party-driver-compat.md), section 4).
  Started beside KMRP and the controller patch on 2026-10-19, in the test game at 3440x1440,
  three runs of up to 48 s: all 28 sites installed and every import slot taken, the
  renderer set up again after the startup movies as the game does, and nothing in
  the log but one warning, a GL error in the soft-shadow pass at that rebuild. Nothing
  was looked at on screen, and it was not played further.

- **(Windows, Linux) An installer of 72 MiB instead of 126, and every resolution ready before the game
  starts** (2026-10-19; `tools/kmrp_pack.py`, `tools/build_native_assets.py`,
  `src/controller-native/K1AssetPack.cpp` and `.h`, `K1RuntimeAssets.cpp` and `.h`,
  `K1RuntimeEngine.cpp`, `KmrpOptions.h`, `K1TextOptions.cpp`, `build_native_runtime.cmd`,
  `third_party/lzma-sdk`, `src/patcher/KpmEdition.cs`, `KmrpPatcher.cs`, `build_kmrp.ps1`,
  tests). KMRP's art was a bank inside the module (XPRESS, 108.8 MB of a 113 MB
  `kmrp.dll`), and the installer carried it in `KMRP.kpatch`. It is now a file of its
  own, the art pack `kmrp-assets.pack`, 55.9 MiB: LZMA (the LZMA SDK's decoder in the
  module, public domain), each image first through a filter that is undone exactly
  (TGA: green taken from blue and red, then the MED predictor; DXT in a TPC: endpoints
  and indices regrouped), the small files of each size compressed together. Measured
  against XPRESS on samples: images 48% instead of 59% with LZMA alone, DXT 59% instead
  of 62%, a size's small files 3.5 MiB together against 6.9 MiB one stream a file. The
  module is 0.7 MB, `KMRP.kpatch` 394 KB, the installer 76.6 MB (from 125.6 MiB; 75.7 MB with K1 Modern Driver Compatibility 2.0.0, below, whose payload is smaller). The installer writes the pack into the game's `patches` folder, which KPM
  leaves alone but for its modules, so KPM can still switch the patch off and on; the
  patch alone, without the installer, runs without KMRP's interface and says so in
  `kmrp-kpm.log` (the maintainer's choice for the smaller installer). Then the installer
  makes the common files and every size the display offers that KMRP covers, with the
  fonts in use at each height, before the game first starts (the maintainer: "let's
  actually create all the supported resolutions ... smoother user experience comes
  priority"), so no size is made in the game. It is a 32-bit program now, to load the
  module: copies of it, started with `--prepare-art`, each load the module with
  `KMRP_PREPARE` set, so its `DllMain` leaves them alone, and call `KmrpPrepareAssets`
  with a share of the sizes; the blend helper keeps its state in globals, so each worker
  is a process. Half the processor's threads, at most six. Measured on the maintainer's
  PC, the 19 sizes of a 3440x1440 display and the common files, the game on a hard disk:

  | Cache (`%LOCALAPPDATA%`) on | 1 worker | 2 | 4 | 6 | 8 |
  | --- | --- | --- | --- | --- | --- |
  | NVMe SSD | 83 s | | 33 s | 25 s | 24 s |
  | hard disk | 167 s | 122 s | 94 s | | 98 s |

  While the art is made the installer's button says "7 of 19 resolutions ready…", and
  from the moment an install or upgrade starts the time left is shown under the
  button, at its right ("37 s left"), counting down a second at a time and never going
  up: first from the pace measured for the kind of drive the cache is on, with a margin
  so it starts high, then from each worker's own (the maintainer's design; `InstallClock`,
  [patcher-ui-build.md](docs/patcher-ui-build.md)). Tried with a simulated install before
  it was built in: the first version, counting the resolutions of all workers together,
  said "almost done" for the whole last round and jumped up at the start of every round;
  the second followed each worker but let the count rise when a hard disk proved slower
  (25 s to 58 s). The third, built in, never rises: it holds instead, rarely, since it
  starts above the truth. The bar gives the art 22 to 99%,
  since it is nearly all of the time.
  A set is made with less reading than before: for a listed size the blend helper runs
  first and the pack's files go in over its output, so only the files left to the helper
  are held against the index, and nothing is read back after writing (the bytes were
  checked when unpacked): 178 s became 167 s with one worker on the hard disk, the
  common files 13 s became 5 s. The game itself now makes any size the display offers
  that is missing, in the background (until now the five largest), and its notes of what
  it made are written to `kmrp-kpm.log` only with debug logs on. Restore Original
  removes the pack and the cache; an install over KMRP keeps the cache. The installer
  reads HKEY_LOCAL_MACHINE in both of its views, which a 32-bit program otherwise sees
  only the 32-bit one of. Tests: `Test-NativeAssetsBank.py` reads the pack with the
  module's own decoder, every stored file against its SHA-256; `Test-AssetPrepare.py`
  (new) the preparation, alone, again and with three workers, and without the pack;
  `Test-InstallerPatch.ps1` the pack and the cache in an install and a restore. Not yet
  seen in play.

- **Starts and resolution changes in about a second and a half** (2026-10-19;
  `src/controller-native/K1RuntimeAssets.cpp`, `K1RuntimeAssets.h`, `K1RuntimeLayout.cpp`,
  `testing/regression/party_roster_runtime_harness.cpp`). KMRP unpacked and checked its
  files into a new folder in `%TEMP%` at every start, and again at every change of
  resolution: measured on the maintainer's PC, 14.0 s of KMRP's own work at a start at
  3440x1440 and 7.0 to 9.5 s at a change of size, 2.9 s of each change going to files that
  are the same at every size. Now it keeps them, as the Mac has since 2026-10-08, in
  `%LOCALAPPDATA%\KMRP\cache\<build>\`: the common files unpacked once a build, each
  size's layouts and art made once and kept, the fonts kept at each size they have been
  drawn at. The game is shown those folders as they are when the player's Override has
  none of their files, else folders of links without Override's files (Override always
  comes first). On the first start the five largest sizes the display offers are made in
  the background. Measured in the test game: the first start of a build 13.6 s, every
  later start 35 ms, a change between prepared sizes 35 ms of KMRP's work and about
  1.6 s in all (the rest is the game re-creating its window and reloading its textures).
  A size's layouts are now made with the fonts at the default text size, as the build
  makes them, so they no longer depend on the text size (the maintainer: "these should be
  independent"); until then they were measured with the text size in use, and a set's
  helper-made files differed from the build's. Disk: about 350 MiB for the common files
  and about 116 MiB a size, most of it the controller badges of four pad families. Seen
  in the test game by the maintainer, 3440x1440 and 2560x1440: "It looks right".

- **(Windows, Linux) Installer: builds are dated, and an older KMRP offers Upgrade** (2026-10-19;
  `build_kmrp.ps1`, `src/patcher/KpmEdition.cs`, `src/patcher/KmrpPatcher.cs`,
  `testing/regression/Test-InstallerPatch.ps1`, `Test-ReinstallOverOlderBuild.ps1`;
  `docs/patcher-ui-build.md`, `docs/kpm-edition.md`). The installer could not tell an
  older install from a newer one: it never compared versions, and the version had not
  been raised since 1.5.1. Each build now carries the time its commit was made, in
  CEST, read from git, so everyone who builds a commit gets the same date and every
  later commit a later one; the install records it in `KMRP_KPM.manifest`. With an
  older KMRP installed (or one from before builds were dated), the window shows
  **Restore Original** and **Upgrade** side by side at one size, the settings button
  unchanged on their right. Upgrade installs with the settings chosen now: a patch
  turned off since (the controller patch, High FPS Fixes) is removed, one turned on is
  added, and the options follow. The same build or a newer one keeps Restore Original
  alone; `--in-place` refuses a newer install, changing nothing. Installer tests pass,
  including the new cases (settings changed both ways, a newer install refused, an
  undated install upgraded). The two buttons were seen in the window over the Steam
  install, nothing clicked; an upgrade through the window is **not yet run**.

- **Xbox-style HUD: the name bar grows with a long name** (2026-10-19;
  `src/controller-native/K1XboxHud.cpp`, `tools/build_xbox_hud_art.py`;
  `docs/controller-xbox-hud.md`). At 1440x1080 "Training Computer" wrapped to a second
  line that ran over the health bar, inside a frame one line tall (the maintainer's
  capture). A name taller than its row, on two lines or one at a large text size, now
  makes the frame taller by the difference; the health bar and the speech box under the
  bar move down with it. Stretching the whole frame would have thickened its lines and
  moved the line above the health bar into the name, so the frame is drawn in three
  slices cut from the same drawing: its top, a plain middle (rows 21 to 38 of 64 are
  identical; the builder checks this) stretched over the extra height, and its bottom.
  A name that fits its row keeps the whole frame. The speech box now also moves down
  with the combat strip, as the name bar always has. **Corrected the same day:** the
  first build showed a dark line across the frame's sides at both joins (the
  maintainer's capture): the engine samples GUI textures with wrap, so a slice's edge
  row was mixed with its own clear opposite edge. The hook now draws all three slices
  and tells each texture to clamp right after drawing it, as it does for the party
  bars; the frame label has no art meanwhile. Controller tests pass; the joins after the
  correction are **not yet seen in the game**.
- **Text Size and Font: the right-hand column inside its frame** (2026-10-19;
  `src/controller-native/K1TextOptions.cpp`,
  `testing/regression/text_options_harness.cpp`). At 1440x1080 "(New) Original HD
  Font", "Subtitles and descriptions" and "Small text preview" ran past the box's right
  line (the maintainer's capture). The column ended a 32nd of the description list's
  width short of the list's right edge, but the frame the player sees ends short of the
  list's scrollbar strip. It now ends inside the frame, as far from its right line as it
  starts from its left one, using the frame's edges the HUD Size page measured (23/86 of
  the scrollbar's width left of the list, 13/86 short of the strip). Longer captions and
  previews wrap or are fitted inside it. The harness now gives its list a scrollbar and
  checks the gap on both sides. **Not yet seen in the game.**

- **Text too long for its box keeps the largest size that fits** (2026-10-19;
  `src/controller-native/K1TextFitPolicy.h`,
  `testing/regression/text_fit_policy_harness.cpp`). At 1440x1080 a conversation line
  too long for the bottom bar at the chosen size was sometimes drawn on one tiny line,
  the next one big again (the maintainer's captures). The size search halved the size
  until the text fitted and searched only below that, but the game's line breaker
  rounds each letter's width down while the fit measures the drawn width, so a line can
  overrun at one size and fit at a smaller one. With the 2.25 `fnt_d16x16` metrics and a
  1368x150 box the old search drew such a line at 0.46 of the chosen size where 1.34
  fits in three lines. The search now walks down from the chosen size in steps of 1/128
  to the first size that fits and refines there; in simulation it lands within 3% of
  the largest fitting size found by a 20,000-step scan. Applies to every fitted text
  (labels, buttons, titles, subtitles). Mock tests pass; **not yet seen in the game**.

- **Text Size and HUD Size pages with a pad** (2026-10-19;
  `src/controller-native/K1TextOptions.cpp`, `K1HudOptions.cpp`, `K1OptionsPad.h`,
  `K1NativeJoystick.cpp`, `vendor/K1XboxControls.cpp`, `tools/build_controller_kpatch.py`;
  `docs/ingame-text-options.md`, `docs/hud-size-options.md`). Text Size and Font: "Link
  Text Sizes" is above the sliders and the page opens on it; right from it reaches the
  font chosen, without passing every slider. HUD Size: two tabs under the title, "Mouse
  & Keyboard" and "Controller"; between Default and Close a button naming the other tab;
  "Link HUD Sizes" above the sliders, each slider shorter and beside its caption; the
  preview alone on the right. On both pages Y is Default, B Close and (HUD Size) X the
  other tab wherever the focus is; those buttons show the pad's glyph and are never the
  pad's focus. On Graphics Options the "Text Size and Font" and "HUD Size" buttons show
  the A while focused, as Advanced Options does. Native mock tests pass; **not yet seen
  in the game**.

- **Controller: from the pad to the mouse at once** (2026-10-19;
  `src/controller-native/vendor/K1XboxControls.cpp`, `K1ControllerBackend.cpp`). Moving
  the mouse after using the pad took up to a second and a half to change the game over:
  every pointer movement was passed over while any pad had been held in the last 1.5
  seconds. That wait was for pads that move the pointer by themselves (a Steam
  Controller, a Steam Deck, or a translator presenting a pad as one, measured with
  PadForge on 2026-10-11), and now applies only to them, and only while one is held.
  With any other pad the mouse takes over at once. Not yet seen in the game.

- **HUD Size: the largest size is twice the normal one** (2026-10-19;
  `src/controller-native/K1HudOptionsPolicy.h`). 100% on the HUD Size sliders now draws
  a part at twice its normal size, not two and a half times; 50% is still the normal
  size. Not yet seen in the game.

- **HUD Size sliders with a pad** (2026-10-19; `src/controller-native/K1HudOptions.cpp`).
  Left and right on a slider moved it one step and then took the focus to the HUD
  choice beside it; they now move the slider as on the Text Size page. Not yet seen in
  the game.

- **The action description grows with the text size** (2026-10-18;
  `src/controller-native/K1TextLayout.cpp`, `K1XboxHud.cpp`;
  `docs/controller-xbox-hud.md`). With mouse and keyboard, the action's name in the
  bottom right corner stayed the same size at any text size: the module measured it
  at the original size and squeezed larger text into that box. It is now measured at
  the size chosen, and the game sizes its box and background to it. With a pad, the
  Xbox-style HUD's action box grows with the text size too, and is as tall as the
  longest action name seen this session, so it keeps one height while you scroll
  through them and never gets smaller; it grows only when an action with a longer name
  appears. The name stands in its middle. Native mock tests pass; **not yet seen
  in the game**.

- **HD Original font, the new default** (2026-10-18; issue #52;
  `tools/build_hd_original_fonts.py`, `assets/hd-original-fonts`,
  `src/controller-native/K1TextOptions.cpp`, `K1TextOptionsPolicy.h`,
  `K1RuntimeAssets.cpp`, `tools/build_native_assets.py`; `docs/hd-original-font.md`).
  The game's own fonts redrawn sharp: the menus from Bank Gothic Medium, the body,
  HUD and light text from Helvetica, each letter at the original's size, spacing and
  weight, so a line is exactly as long as the original's. Measured from the original
  atlases to a fraction of a pixel (their edges are anti-aliased; counted in whole
  pixels the small capitals had come out 5% short). The menu O and o are the
  original's own ring, a little wider than tall, fitted to its pixels; the ß is a
  plain sans ß (Arimo's) fitted to the original's. Every character of the original's
  256 is there, for translations. The Text Size and Font page now offers Original
  Font, **(New) Original HD Font** (selected by default) and **(Old) HD Font** (the
  former New HD); it replaces Original Sharpened, which kept its number in
  `swkotor.ini`. Both HD fonts are baked at six times the original's size and fitted
  to the size they are drawn at, so they stay sharp up to 100% text on a 4K screen;
  the sizes text is drawn at are unchanged. fnt_galahad14 has no vector face and is
  the game's own letters enlarged, so it is not committed: the bank build makes it from
  the game's files every time (`build_original_fonts.enlarged`; the maintainer,
  2026-10-19). Native mock tests, the font and bank regression tests pass; **not yet
  seen in the game**.

- **(Old) HD Font: fnt_d16x16 and fnt_d10x10b repaired** (2026-10-18;
  `tools/build_original_fonts.py`, `tools/build_font_from_ttf.py`,
  `tools/build_font_scale_sets.py`, `assets/hd-fonts`). The game's own description of
  these two fonts belongs to another layout; the Original Font style has used a
  repaired one since 2026-10-17, but the HD baker read the broken one and drew them as
  small 10 pixel fonts. Their art is the body font's (`fnt_d16x16b`), so they are now
  baked as its twins, in `assets/hd-fonts` and in every resolution's font set, and are
  sized as it is in every style. The layouts name `fnt_d16x16`, for which the engine
  draws `fnt_d16x16b` (read live in the inventory), and none names `fnt_d10x10`, so
  little or nothing on screen is expected to change; not checked in the game.

- **Controller remapping on the Controller Layout screen** (2026-10-18;
  `src/controller-native/K1ButtonRemapPolicy.h`, `K1ButtonRemap.cpp`,
  `K1ControllerLayout.cpp`, `K1NativeJoystick.cpp`, `K1XboxHud.cpp`,
  `tools/build_controller_layout.py`; `docs/controller-layout.md`). The screen opens
  as a view of the layout, with (X) Remap and (B) Back, so nothing is changed by
  accident. Remap makes the rows editable: A on a row, then the new button. The face
  buttons, both bumpers, both triggers and each stick's click can be given to any
  action; moving, the camera, the D-pad, Start and Back stay where they are (grey, with
  a padlock). A button is never swapped: the action that had it is left without one,
  waiting with an orange "?", and (X) Save works only once every action has a button.
  (Y) Default puts the default back; (B) Close returns to the view, asking "Unsaved
  Changes" with (A) Discard and (B) Cancel when something is not saved. Waiting for a
  button, Back (View), Escape or the box's Cancel button cancels. Menus keep every
  button where it is; only what a button does in the world follows the remap, decided
  when it is pressed and kept until it is let go. The HUD's button prompts (Undo,
  Disengage or Release Bar, the pause notice's trigger) show the button now used.
  Saved in `kmrp-controller.ini`, `[Controller Remap]`. `testing/regression/Test-ButtonRemap.py`
  covers the rules. **Seen in the test game at 3440x1440 and 1920x1080 with mouse and
  keyboard (scripted input): the view, Remap, the prompt, Escape, Cancel, Close, the
  unsaved popup, Discard and Save. Not tested: everything with a pad (choosing buttons,
  the D-pad, X, Y, B and Back on the screen), the remap in play and the prompts
  following it; this machine has no virtual pad.**

- **HUD Size and Text Size sliders reach 100% with the mouse** (2026-10-18;
  `src/controller-native/K1SliderGrip.h`; `docs/hud-size-options.md`). Dragged with
  the mouse, a slider stopped at 99%: the game's drag (`0x00419250`) takes its value
  from the pointer across the whole slider, rounded down, while it draws the thumb
  short of the end by the thumb's width (`0x00418F20`), so the thumb at the end of the
  track was one step short, and only a drag carried past the track gave the maximum.
  KMRP's sliders now have their own copy of the slider's table with its drag replaced:
  the thumb stays where it was taken under the pointer and the value is the one it is
  drawn at, to the nearest step. Keys and the pad were not affected and are unchanged.
  Measured by reading the slider's value during drags in the test game at 1920x1080:
  99% before; 100% at the end, 0% at the start, kept after the button is let go, after.

- **HUD Size preview: Disengage in its frame** (2026-10-18;
  `src/controller-native/K1HudOptions.cpp`, `tools/build_pc_hud.py`;
  `docs/hud-size-options.md`). The preview drew Disengage as a dark box with the word
  at its left. It now draws what the game shows with the combat queue (all made visible
  together by `ShowActionQueue`, `0x006874C0`): the black backing, the blue frame round
  the queue and the Disengage box, the red ring round the action under way, and the word
  Disengage centred in its box, as the game's file aligns it. Checked on request: the
  Disengage group keeps vanilla's proportions exactly, at twice the 1024x768 layout;
  only the red ring's art is about 6.5% shorter than vanilla's. **Seen at 1920x1080.**

- **HD font: every character of the original, and no stray lines** (2026-10-18;
  `tools/build_font_from_ttf.py`, `assets/hd-fonts`; `docs/font-scaling.md`). The New
  HD Font showed a box for the euro sign, the curly quotes, the ellipsis, the dashes,
  the trade mark sign and Œ, Š, Ž, œ, š, ž, Ÿ: the font builder read each of the font's
  256 places as a Unicode character, but the game's text is Windows-1252, whose
  characters the original fonts hold in places 0x80 to 0x9F. And the invisible control
  characters were drawn as boxes wider than their places, spilling into the next one:
  two vertical lines after every space in the HUD's font (`fnt_console`) and in
  `dialogfont32x32`, seen on the Text Size page at 1920x1080 and 3440x1440. The builder
  now reads the places as Windows-1252, leaves control characters blank, keeps each
  letter inside its own place, and stops with an error if the font lacks a character
  the original holds, since translations use the whole range. All 18 HD fonts rebuilt:
  compared place by place with the old ones, only those places changed. **Not yet seen
  in the game after the rebuild.** The fonts themselves are unchanged (Old Republic and
  Arimo Medium); Bank Gothic Medium and Helvetica Roman were compared and not taken.

- **HUD Size: each part of each HUD larger or smaller, and the mouse and keyboard HUD
  placed by KMRP** (2026-10-18; `src/controller-native/K1HudOptions.cpp`, `K1PcHud.cpp`,
  `K1PcHudLayout.h`, `K1XboxHud.cpp`, `tools/build_pc_hud.py`; `docs/hud-size-options.md`).
  Graphics Options has a HUD Size button above Text Size and Font. Its page has a slider
  for each part, the mouse and keyboard HUD's (menu buttons, minimap, action bar,
  portraits, attack buttons, Disengage) and the controller HUD's (action menu, party
  switch, minimap, top left bar, Disengage) kept apart, 25% to 100% with 50% today's size
  and 100% two and a half times it (twice since 2026-10-19); Link HUD Sizes; and a preview of the chosen HUD on a
  slate backdrop. Each part grows about its corner and stops at the screen's edge. To make
  that possible on any HUD file, KMRP now places the mouse and keyboard HUD itself, from a
  table of its shipped 3440x1440 HUD (all 108 rectangles compared with the file the game
  loads), as the Xbox-style HUD has been placed since 2026-10-05: another widescreen mod's
  HUD layout gives the controls and their art, and the places are KMRP's. With the
  controls it sets the numbers the engine goes on using (the map's window, the
  description's edge, the target menu's width, gaps and limits, the portraits' homes, the
  area a target's circle may stand in). The target's buttons stay centred under its name
  at any size. The controller patch reads the sizes from `swkotor.ini` itself; the two
  modules tell each other who has the HUD (`KmrpXboxHudOwnsK1`) and the mouse and
  keyboard HUD's minimap size (`KmrpHudAppliedSizeK1`). No new hooks. **Seen in the test
  game at 3440x1440 (scripted input, the maintainer reviewing the screenshots: "Looks
  great") for the mouse and keyboard HUD at 25%, 50% and 100%; the live Xbox-style HUD at
  other sizes, other screen sizes and another mod's HUD file not seen.** The minimap zooms
  with its window only from 121 pixels up (KMRP's executable change); below that it shows
  less of the area.

- **Controller, the Xbox-style HUD: the action row is the Xbox manual's six places**
  (2026-10-18; issues #55 and #50; `src/controller-native/K1XboxHud.cpp`,
  `KmrpXboxHudListsK1`; `docs/controller-xbox-hud.md`, "The six places"). With an enemy
  targeted, the character's own Force powers (Heal, Burst of Speed) could not be chosen
  with the pad: they shared the feats' place, which showed the enemy's feats. Stealth was
  among those powers too, so it was also out of reach with an enemy targeted. The row now
  follows the manual (page 8): default action, feats and skills (Stealth after the
  target's feats, or alone with no target), offensive Force powers, grenades or mines,
  the character's own Force powers, then medpacs and the other usable items together.
  One hook, in `CSWGuiTargetActionMenu::PopulateMenus` (`0x0068947A`, after the lists
  are filled and before any slot is shown), reshapes the lists the game has just made;
  each entry keeps its own routine, so it acts as from its own slot. It replaces
  Stealth's hook at the routine's entry (`0x00689410`), so the controller patch still has
  38 hooks; every stolen byte checked against the clean executable. A place with nothing
  to show is a dim frame, as on the Xbox. Only while the Xbox layout is shown; with
  mouse or keyboard every list, slot and the Stealth toggle are the game's own. A first
  version the same day joined the character's own powers to the target's Force place
  instead; it left the fifth place empty and was replaced before any release. **Played by
  the maintainer on 2026-10-18 in the test game (controller module SHA-256
  `129C91DE...`): "works".**

- **Text that fits its space at any text size** (2026-10-17): a larger text size
  no longer pushes words out of their boxes. Each piece of the game's text is
  fitted on its own, at the moment the engine wraps and draws it; the shared
  fonts and the sizes chosen in Text Size and Font never change.
  - **Fixed boxes** (titles, buttons, the combat banner, short HUD messages):
    the text is drawn at the chosen size if it fits, otherwise at the largest
    size that does, found by the engine's own wrapping. Centred and
    right-aligned lines keep their last letter inside the box.
  - **List rows** (inventory, store, upgrade, dialogue replies): rows grow with
    their text and shrink back, and the list's scrolling, selection and click
    areas follow. An item's stack count is a box the size of its digits at the
    chosen size, its lower right corner at (52, 54) of the 56 px hex art in
    proportion to the icon, inside the hex's arrow tips instead of past them
    (placed with the maintainer in play, 2026-10-18); at most half the icon
    each way, the digits shrinking to fit beyond that. The game's inventory,
    store and workbench rows size their frame and text box to the item icon,
    whatever height the row has (`0x006B5270`, `0x006C2650`), as skill and
    power rows do (`0x006AB8E0`); those parts are stretched to the row, or a
    two-line name would still lose its first line (seen in play at 1920x1080:
    row 103, text box 76, two lines). Save/load rows and option toggles are
    handled as buttons.
  - **Item, skill and power icons** grow with the menu text size: the game's own
    icon art drawn larger (x1.3 at 65%, unchanged at 50% and below), centred in
    a row that grows to hold it, with the name to its right and the stack count
    in its lower right. The icon follows the text size, not the row's height, so it cannot
    push the name onto more lines and enlarge itself again.
  - **Feat and power charts** (`CSWGuiSkillFlow`, `0x006CCE30`): each row grows
    with the same scale (100 at 50% at 3440x1440, 130 at 65%), so its three cells
    grow with it; the feat icons and the arrows between them, which the game draws
    at their textures' own size, are drawn larger about their centres, an icon never
    beyond its cell. Unchanged at 50%. **Update, 2026-10-18:** the feats and the powers
    charts confirmed in play by the maintainer.
  - **The computer terminal's reply scrollbar** sits on the track its artwork
    draws for it (`panel01`, 880..941 x 577..804 at 3440x1440), where
    `computer.gui` puts it: the thumb's track on the artwork's bar, the arrows
    beyond its ends. The engine reads only a scrollbar's width from a
    layout file and drew it at the list's edge, as tall as the list, beside the
    track; seen once larger text first made the replies scroll (2026-10-18).
    Put back on every GUI frame, for named lists only (`kFileBars`,
    `K1RuntimeLayout.cpp`).
  - **Conversation text in the bottom bar** reaches down to the screen's bottom
    less the gap above it, the bars and the picture unchanged. While a line is
    spoken the lower panel was 100 tall in a 240 bar, cutting a two-line
    subtitle; while replies are offered the reply list was 192, cutting the
    third reply (3440x1440, 100%). The panel, `LBL_MESSAGE` and `LB_REPLIES`
    now reach that limit and never pass it: a longer subtitle is fitted to its
    box, more replies scroll (`Dialogue`, `K1TextLayout.cpp`).
  - **Scrolling descriptions and text entry** keep the chosen size.
  - **The pause notice** spans the width of the menu buttons above it and grows
    to fit its text; the Xbox-style HUD keeps its own layout.
  - Five new hooks, on the engine's text object (created, destroyed, wrapped,
    drawn) and on the list box's draw (`kotor1-native-runtime.hooks.toml`);
    every stolen byte checked against the game. Native mock tests cover fitting, row growth,
    counters, scrolling and the pause layout. Installed in the separate test game,
    not yet play-tested: the three font styles, translations, other resolutions
    and repeated size changes are all still to be checked in play.
    **Update, 2026-10-18:** the hooks are six, not five: a sixth, on the engine's
    request for a text's height (`0x0045B7A0`), lets the engine measure at the
    chosen size so a fit survives a restart. Confirmed in play by the maintainer
    at 3440x1440 the same day: the pause notice, the quit box, the inventory,
    Load Game, store, workbench, skill and power rows, the stack count, the
    feats chart, the container panel, the granted popup (its 1.5x limit and its
    original size at 50%), the class name, the computer scrollbar and the
    conversation text; then, at a resolution other than 3440x1440 (which one
    was not recorded), the text work as a whole. See
    [1.6 progress](docs/release-1.6-progress.md).
  See [text layout inventory](docs/text-layout-inventory.md).

- **Text size and font in Graphics Options** (2026-10-17): add a native
  Text Size and Font page above Advanced Options, using the loaded graphics
  screen's own controls and positions. Four sliders group shared fonts for menus
  and replies, subtitles and body text, small text, and HUD text. They move in
  1% increments, keeping the current size at 50%. Link Text Sizes moves all four
  together and is on by default, with mutually exclusive Original Font, Original Sharpened Font and New HD
  Font choices (since 2026-10-18 Original Font, (New) Original HD Font and (Old) HD Font; see
  "HD Original font, the new default" above). Original Font keeps the game artwork at its original resolution
  and lets the engine enlarge it.
  Settings persist in `swkotor.ini`. The engine scales existing font metrics
  and re-wraps text live; each font style has one shared atlas set rather than
  per-resolution artwork. No fonts are rasterized while playing. Override
  translation fonts retain their artwork, glyphs and priority. Native mock
  lifecycle checks cover 70 layouts, and all 1,188 default font heights match
  the previous sizes. Opening, sizing and Default were tested in the earlier
  two-style page; the grouped sliders, fine changes and linking were then tested in the separate
  game. The three-choice font selector awaits its switching/rendering check.
  **Update, 2026-10-18:** switching between the three fonts confirmed in play
  by the maintainer.
  See [in-game text options](docs/ingame-text-options.md).

- **Override font wrapping** (2026-10-17; issue #63): size an Override font's
  metrics when the native TXI loader finishes, before any caller can first
  measure text. This replaces the later GUI-frame/panel-start adjustment that
  could draw larger letters using line breaks cached at the original size.
  The same hook handles loose TXI, embedded TPC metadata and resolution reloads;
  the source font, glyph coordinates and chosen font style stay unchanged.
  Native control-flow checks and 11,880 original/translation/size metric cases pass.
  In-game dialogue wrapping with a translation remains unverified.
  **Update, 2026-10-18:** confirmed in play by the maintainer.
  See [Override font timing](reverse-engineering/override-font-metrics.md).

- **(Windows, Linux) Expanded party roster compatibility** (2026-10-17; issue #38): generate
  the 32-slot party GUI at runtime from the current KMRP layout when the active
  roster patch has no supplied GUI. This covers the missing file in official
  KPM 0.7.3. A supplied valid roster GUI keeps its IDs, navigation, captions and
  portrait fills while receiving KMRP geometry/style; its source stays unchanged.
  Rebuild on a resolution change. Resolve action buttons and page arrows by their
  native tag bindings and live control IDs, supporting separately allocated and
  embedded controls. Controller prompts use those bindings and leave the roster's
  4x4 navigation intact. Lookup handles the release's compact/reordered list;
  IDs are not list positions. Empty portrait labels use the native creature
  portrait getter, working around the released mod's base-object getter, and
  unused extra-slot frames are hidden. Portrait brightness follows native
  selectability instead of selection: available choices stay bright, blocked
  choices stay dim, and missing crew keep their original silhouettes without
  the release's extra white frames. Arrows have square hit targets and copy OK's native
  focus policy; mouse entry/exit remain the engine's.
  **Corrections:** the first fixture used a rebuilt backend; it did not prove
  compatibility with the released implementation. Earlier hover cleanup crashed
  on a null hover, then disturbed portrait focus. The custom hover handlers and
  relocated button offsets have been removed. The user confirmed the previous
  native-policy fix in the rebuilt fixture. Released-backend play-testing exposed
  the empty portrait names, then the separate selection-based dimming error;
  the user confirmed the installed brightness correction looks correct. Automated checks cover generated/supplied
  layouts at 71 sizes, native control lookup with arbitrary IDs, cache rebuilds,
  absent/partial activation and malformed fallback. Official KPM reinstall/start
  succeeds without an Override GUI; live cache contains the generated layout.
  See [roster compatibility](reverse-engineering/party-roster-compatibility.md).

- **Controller: the left stick navigates the screens that navigate themselves** (2026-10-16;
  `src/controller-native/K1NativeJoystick.cpp`, `FillNativeJoystickBufferK1`;
  `docs/controller-behaviour-matrix.md`, the left stick's row). Reported from play on a
  pad-only device: in character generation the D-pad moved the selection and the stick did
  nothing. On a screen the engine navigates itself the D-pad sends the retained direction
  codes and the focus layer stands down ("the engine routes it itself"); the stick only ever
  reached the focus layer, so it was dropped there. The dialogue fold now covers the GUI
  class too, all four directions: the stick's latched direction becomes the D-pad's, with its
  per-axis choice between the engine's codes and the focus layer, its press, release and
  hold-repeat. A folded direction is not the D-pad to the gameplay HUD, so a stick push in
  character generation, where no HUD consumes the request, cannot move the action bar on the
  first gameplay frame. **Built on Linux and played: the stick moves through every character
  generation screen as the D-pad does, and the other menus and conversations are as before.**

- **Controller: target the swoop prompt through the live race model** (2026-10-16;
  `src/controller-native/K1NativeJoystick.cpp`, `SwoopPromptMaterialK1`). Replaces
  global material discovery with the live area's race, its attached
  `m17mg_camera` instance and the engine's named `Plane14` accessor. No weak
  Part/material pointer survives an update, so a rebuilt or unloaded race is
  resolved afresh. The GUI hook alone updates the cue; 38 hook sites remain.
  The focused production-code regression passes 47 checks. Texture work occurs
  only when the cue changes or a failed load retries. See
  `docs/controller-native-path.md`, "Swoop shift prompt". The maintainer confirmed the direct prompt works in
  Steam on 2026-10-16; no numerical in-game FPS measurement was taken.

- **Controller: bounded work for the swoop shift prompt** (2026-10-16;
  `src/controller-native/K1NativeJoystick.cpp`, `UpdateSwoopPromptK1`). The first
  A-prompt build scanned every live material and demanded its texture twice per
  frame; the maintainer reported low race FPS. The intermediate fix cached its live
  material, discovered at most 64 entries per GUI update, and changed the texture
  only when needed; the direct model route above supersedes this cache. In a
  5,000-material synthetic benchmark with real Windows
  memory queries, updater time fell from 15.096 ms to below 0.001 ms per simulated
  frame; these are CPU measurements, not game FPS. The source-based regression
  `testing/regression/Test-SwoopPrompt.py` then passed 114 checks, including zero
  memory
  queries or texture demands across unchanged updates. See
  `docs/controller-native-path.md`, "Swoop shift prompt". In-game retest pending.

- **Controller: the swoop shift prompt follows the active input device** (2026-10-16;
  `src/controller-native/K1NativeJoystick.cpp`, `UpdateSwoopPromptK1`;
  `tools/build_controller_assets.py`). At the shift point the model's Space-key
  image becomes the pad's confirm glyph (A on Xbox/Steam Deck), and returns to
  Space for keyboard/mouse or disconnect. The game's model animation still
  controls when it appears. The texture reference is switched through the engine's
  ownership calls from the existing GUI hook. Four private glyph
  textures are embedded; no game resource is replaced on disk. See
  `docs/controller-native-path.md`, "Swoop shift prompt". The maintainer confirmed
  the swoop cue works in Steam on 2026-10-16; other glyph families remain unplayed.

- **Controller: overlapping turret fire inputs remain independent** (2026-10-16;
  `src/controller-native/K1NativeJoystick.cpp`, `NativeMiniGameAxisK1`). Holding A
  or one trigger no longer swallows a new press of another fire input. Each input
  keeps its own held bit; simultaneous presses request one fire in that frame.
  Held inputs do not repeat, paused presses are still consumed, and the swoop
  still fires on A alone. See `docs/controller-native-path.md`, "Swoop racing and
  the turret". The maintainer confirmed A, LT and RT each fire in Steam on
  2026-10-16. Overlapping holds remain covered by the 512-transition regression;
  that exact sequence has not been reported from play. **Update, 2026-10-18:** overlapping holds
  confirmed in play by the maintainer.

- **Controller: swoop racing and the gun turret take the pad** (2026-10-13; issue #47;
  `src/controller-native/K1NativeJoystick.cpp`, `NativeMiniGameAxisK1`;
  `docs/controller-native-path.md`, "Swoop racing and the turret"). Reported by a player:
  "swoop racing doesn't have controller support". It had none: the two minigames are not
  screens but `CSWMiniGame`, which the game drives by polling keyboard actions (`keymap.2da`:
  `MGActionLeft`/`Right` on A and D, `MGActionUp`/`Down` on W and S, `MGshoot` on Space), and
  the pad's stick and A have events of their own that nothing there reads. Now the left
  stick steers the swoop bike and aims the turret, and A does what Space does: starts the
  bike and changes gear, or shoots (in the turret either trigger shoots too). It is one
  press, one action, as with the key. Start pauses and continues, through the game's own
  `PauseMinigame` action. The keys keep working beside it. One new hook, at the entry of
  `CSWMiniGame::UpdateAxis` (`0x00670FB0`), so the controller patch has 38. The Xbox manual
  has the same controls (pages 34 and 35). **Built; the package tests pass (38 guarded sites
  on the clean executable).**

  **Played once by the maintainer** (2026-10-13, a race on Tatooine, Steam's game, 3440x1440,
  the first build of it): A started the bike and changed gear; left and right were the wrong
  way round; RT changed gear as well, which he did not expect; Start did not pause (Escape
  did). Corrected the same day: right is the positive direction (the first build took the
  first key of the pair, `MGActionLeft`, for the positive one), the triggers fire in the
  turret only, Start asks the router for action `0xFD`, and nothing fires while the game is
  paused, as in the game's own handler. **Update, 2026-10-16:** the maintainer
  confirmed the final swoop prompt works and A, LT and RT each fire in the turret.
  They also confirmed A fires in the original Xbox game, beyond the manual's
  documented triggers. Start, overlapping holds and the turret's vertical direction
  were not individually reported as tested. **Update, 2026-10-18:** Start, overlapping holds and
  the turret's vertical direction confirmed in play by the maintainer.

  **The other half of the report, the HUD** ("its Hud i don't think covered the whole screen
  like everywhere else"; `macos/tools/kmrp-swoophud.c`, `K1RuntimeAssets.cpp`). The game has
  no layout file for that HUD: all 84 `.gui` files in `gui.bif`, the 7 in `patch.erf` and
  every module were listed, and KMRP scales every one of the 84, so nothing was left out of
  its set. The dashboard, the timer and the gauges are one model, `m17mg_camera` in
  `models.bif`, that rides in front of the camera on all three tracks (textures `LMG_HUD01`,
  `LMG_Numbers`, `LMG_BikeGuiA0` to `A5`). It is drawn in the 3D view, whose height is fixed
  (65 degrees), so on a wide screen it keeps the width it has at 4:3 and the track shows
  beside it. That is left as it is: stretching it would distort the art.

  What was wrong in it, seen by the maintainer at 3440x1440: a red chevron at the bottom
  left, outside the dashboard, for the whole race. It is the ninth segment of the speed
  gauge (`Plane09`), which the model keeps 1.55 units left of the gauge until the bike is
  that fast, 2.03 from the middle: outside a 4:3 view (half its width is 1.46 there) and
  inside a wide one (1.95 at 16:9, 2.62 at 21:9). The tenth segment the artists parked far
  away (-99.87). KMRP's module now makes a copy of the model from the player's own file with
  the ninth parked where the tenth is, and the two animations that bring it in (`meter8`,
  `meter9`) grown by the same distance, so it arrives where it always did: five numbers
  changed, 20 bytes of 223,752, checked byte for byte against the game's file. Only a model
  with exactly the game's values is changed. Made where the tutorial icons are made, into
  the same cache; nothing is written to the game's folder. **Built and installed; not yet
  seen in the game.** The helper is plain C beside the Mac's others; the Mac build does not
  call it yet (`docs/macos-changes-from-windows.md`, item 54).
  **Update, 2026-10-18:** the chevron's absence confirmed in play by the maintainer.

  **Still open:** the "PAUSED" box in a race is small and see-through with its text running
  over (same screenshot). Not looked at.

- **Controller: the left stick walks a conversation's replies** (2026-10-15;
  `src/controller-native/K1NativeJoystick.cpp`, `FillNativeJoystickBufferK1`;
  `docs/controller-behaviour-matrix.md`, the Dialogue row and the left stick's). Reported from
  play on a pad-only device: in a conversation the D-pad moved the highlight and the stick did
  nothing. `CSWGuiDialog` keeps the reply index itself and answers only its previous and next
  events (`0x31`, `0x32`), which the module sends for the D-pad as the direction codes; the
  stick's latched direction went to the focus layer, which has nothing to move on that panel.
  In the dialogue input class the stick's latched up or down is now folded into the button
  word before the D-pad loop, with the real D-pad taking precedence while held, so it gets the
  pad's press, release and hold-repeat unchanged; nothing changes in any other class. **Built
  on Linux and played: the stick walks the replies, the D-pad still does.**

- **Controller: the stick's movement vector stays inside the unit circle** (2026-10-15;
  `src/controller-native/K1NativeJoystick.cpp`, `FillNativeJoystickBufferK1`;
  `docs/controller-native-path.md`, "Deadzone"). Reported from play on a ROG Ally X under
  Proton: a quick tilt of the left stick, forward then hard right, ran the character faster,
  and at times the wrong way. Read from the pad log (`debug-logs=2`): the engine's own
  movement fields reached `ud=-999 lr=999`, a vector of 1.41, whenever the flick landed in a
  corner of the stick's gate, against 1.00 for a straight push. The buffer's replacement
  clamped the deflection to 1 but scaled the raw direction, which keeps the corner's length,
  and the analog path skips `Vector::Normalize`, so that length became speed. It now scales
  the unit vector, as `ReadNativeStickK1` already did for the diagnostics. **Built on Linux
  and played: the speed is constant across the flick and the reversal was not seen again in
  the same test.** The reversal's own mechanism was not read out of the engine; a vector longer
  than 1 is the only input to its heading code that changed.

- **Controller: A on a message box no longer clicks the button behind it** (2026-10-13;
  `src/controller-native/K1NativeJoystick.cpp`, `GuardPanelEchoK1`;
  `reverse-engineering/retained-xbox-gui-events.md`). Reported by the maintainer on Party
  Selection with a forced party, Cancel focused: B or Cancel opens "You cannot cancel from
  this screen at this time", and A on its OK closed the box and opened it again; only B
  closed it. Read from the executable: the box acts on A's press alone
  (`CSWGuiMessageBox::HandleInputEvent`, `0x006250F0`) and is gone before the release, so the
  release goes to the panel behind, which hands it to its focused control
  (`CSWGuiPanel::HandleInputEvent`, `0x00409E60`); a control runs its handler for a release as
  for a press (`0x00418750` skips only the enter and exit calls when the value is 0), and
  Cancel's handler for A is the thunk that presses B on the panel
  (`CSWGuiPartySelection`'s constructor, `0x006BFA40`: `AddEvent(back_button, 0x27,
  CSWGuiPanel::OnBButtonPressed)`), with value 1 whatever it was given. So the release was a
  second click of Cancel. The hand-off of a release to a control whose handler would press an
  event on its own panel is now made inert, on every screen; a press is handed on as before.
  No new hook. **Seen fixed in the game by the maintainer on 2026-10-13** (Steam's game,
  controller module SHA-256 `E02901ED...`): "the popup fix works too". Other screens where a
  box closes over a focused button were not reported on. **Update, 2026-10-18:** other screens
  confirmed in play by the maintainer.

- **Controller, the Xbox-style HUD: Stealth is in the action row** (2026-10-13; issue #50;
  `src/controller-native/K1XboxHud.cpp`, `KmrpXboxHudStealthK1`;
  `docs/controller-xbox-hud.md`, "Stealth"). Reported by a player of 1.5.1: Stealth could not
  be switched on with a pad. The Xbox-style HUD parks the PC's Stealth toggle and the pad had
  no button for it. The Xbox game has none either: its manual
  (`docs/reference/kotor-xbox-manual.pdf`) lists every control without it (page 5) and puts
  skills in the Action menu's second icon (page 8). So "Stealth" is now an entry of the row's
  second place, with the skill's own name and icon, last in its list after the character's own
  Force powers, whenever the game's own Stealth button would work: the area allows it, the
  character can use the skill and wears a stealth field generator. A on it does what that
  button does, the question about solo mode included. One new hook, at the entry of
  `CSWGuiTargetActionMenu::PopulateMenus` (`0x00689410`), so the controller patch has 37.
  Only while the Xbox layout is shown; with mouse or keyboard nothing changes. As before, the
  second place shows a target's feats while the target has any, so Stealth is reached with no
  target or with one that has none. **Update, 2026-10-18:** Stealth now follows the target's
  feats in that place and the hook moved later in the same routine (the entry above, "the
  action row is the Xbox manual's six places"). **Built; the package test passes (37 guarded sites on the
  clean executable).**

  **The first build of it ended the game on A** (2026-10-13, the maintainer, Steam's game:
  `0xC0000005` at `0x28808AA6`, an address inside the character's object; the dump's stack
  had the return into `CSWGuiMainInterface::OnDefaultActionLeft` at `0x0068B994` and the id
  `0x10000002` in `esi`). The entry was shown and A reached its routine, so the row's side
  worked. The routine then called `CSWCCreature::PartyMenuStealth` with no arguments, as the
  decompiler's signature has it; the routine takes two words off the stack itself (`ret 8` at
  `0x0060F4F5` and `0x0060F508`; the toggle pushes two zeros for it at `0x0068866D`), so it
  took eight bytes of the caller's frame and the caller returned into the character's
  address. Now called with two zeros. Every other engine routine the change calls was then
  read for what it takes off the stack (`IsStealthCapable`, `GetSWParty`,
  `GetPlayerCharacter`: none; `Allocate`, `CExoString`'s assignment: one word;
  `GetGUIString`: two) and matches. **Seen in the game by the maintainer on 2026-10-13 (Steam's game, the corrected build, controller module SHA-256 `E02901ED...`): "stealth works now". Reported as that one sentence; which of the cases in `docs/controller-xbox-hud.md` were tried was not said.**

- **(macOS) The Mac App Store's game: work in progress** (2026-10-13; `docs/macos-app-store.md`,
  sections 7.7 and 7.8). Not released: the macOS installer on the 1.5.1 release was taken
  down again the day it was added, and `README.md` and `docs/features.md` say 1.5.0 and
  Steam's game, as before. With a save loaded the game ran at a few frames a second with KMRP
  (92 frames in five seconds, then fewer; about 600 without FTD's Stray Bug Fixes), and the
  maintainer reported that everything moves very fast. Three hooks load an address as a
  64-bit constant, which the translation of the hook list left as Steam's: two in Stray Bug
  Fixes (its texture-bucket guards) and one in High FPS Fixes (the frame's length).
  `macos/tools/appstore/make_runtime.py` now translates them. **Written, not yet built or
  tested.** An audit of every address the sources use is in section 7.7.

- **(macOS) The Mac App Store's game: a message box, a dialogue and the area map no longer end
  the game** (2026-10-12; `macos/tools/appstore/rewrite_sources.py`; `docs/macos-app-store.md`,
  section 7.6). Reported by the maintainer: "when pressing load game in the kotor with kmrp it
  crashes". With no save, Load Game opens "You have no saved games", and the game ended at
  that box. FTD's widescreen patch writes 14 calls, jumps and addresses as bytes (stubs in the
  padding before an unused routine, and the 5-byte calls to them); the build's translation
  from Steam's addresses changed literals and not those bytes, and site and stub do not move
  by the same amount between the two builds, so each landed 0x40 short and ran into the
  routine after the padding. The translation now rewrites calls, jumps and addresses inside
  byte arrays that are written to a literal address, and stops the build on one it cannot.
  Steam's game was never affected: its bytes are the ones FTD wrote.

- **(macOS) The Mac App Store's game covers the display, and the macOS version is 1.5.1**
  (2026-10-12; `macos/appstore/fullscreen.m`; `docs/macos-app-store.md`, section 7.5). With
  "Full screen" chosen in Aspyr's launcher, and full screen in the game's own settings
  (`Data.json`, `ASL_DisplayFullScreen` true), the App Store's game opened an ordinary window
  with a title bar: 1024x768 without KMRP, and with KMRP the display's size cut to what fits
  under the menu bar, the Dock over its foot (the maintainer: "its windowed fullscreen").
  Steam's game, with the same setting, covers the display. KMRP's library in that game now
  takes the title bar off the game's window, gives it the display's frame and hides the menu
  bar and the Dock, when the launcher is set to full screen; "In a window" is left alone. The
  mouse ratio Aspyr's window object keeps is asked for again afterwards (`KMRP_WindowChanged`,
  `kmrp-assets/resolution.cpp`): without that the pointer landed 6.6% low. Measured on the
  built-in display: the window 1512x949 with a title bar before, 1512x982 at 0,0 without one
  after. Not seen: a change of resolution in the game with the window covered, a second
  display. `macos/VERSION` and the three macOS manifests are 1.5.1, so the package is
  `KMRP-macOS-1.5.1` and holds everything below.
  **Corrected the same day:** a first attempt set the launcher's `DisplayFullScreen`
  preference from the loader. The launcher had that value already and the game deletes its
  preferences at every start, so it did nothing, and it is removed.
  **Docs:** that the Mac version supports two games, and how KMRP differs between them, is
  now said where the Mac is described: `macos/README.md` ("The two games", a table row by
  row), `macos/PLAYER-README.md`, `README.md`, `docs/features.md` and
  `docs/macos-changes-from-windows.md` (items 7 and 51).

- **(macOS) Anti-aliasing off at 3840x2160 pixels or more, by the size the game runs at**
  (2026-10-12, at the maintainer's word; `macos/patches/kmrp-assets/resolution.cpp`,
  `ApplyAntiAliasRule`). The installer's rule of 2026-10-09 went by the display at the time
  of install. A size chosen later in the game, a display connected later, the setting put
  back in the options screen, and a game whose `swkotor.ini` the installer cannot write were
  not covered. KMRP's module now sets the renderer's sample count to 0 before each start of
  the renderer at such a size: start-up's own (a new hook, `KmrpStartRenderer`, at its call
  to `Global::ReInitAurora`, `0x10026cf81`) and the mode switch's (`KmrpModeSwitch`). Only
  the renderer's count (`0x1006338e4`, through `0x1001bb7fb`) is changed, not the player's
  setting (`CClientOptions` +0x38): the options screen and `swkotor.ini` keep what the
  player chose, and a smaller size chosen in the same run is started with it again.
  `--keep-anti-aliasing` now also writes `keep-anti-aliasing=1` to `configs/kmrp.ini`,
  which the module reads and then leaves the game alone. Measured on the built-in display
  with the cut-off lowered for the run (`KMRP_AA_OFF_PIXELS=1000000`, the setting at 2x,
  1512x982): "anti-aliasing off at 1512x982 (the game's setting is 2x)", and the context
  the renderer made has 0 sample buffers; without it, 1 sample buffer and 2 samples.
  **Not seen:** a display of 3840x2160 (none was connected), a change of size in the game
  across the cut-off, the setting changed in the options screen while the rule holds (the
  engine sets the count itself there, so the choice probably lasts until the next start of
  the renderer), and the frame rate.

- **(macOS) The Mac App Store's game is supported** (2026-10-12; `docs/macos-app-store.md`).
  It is another build of the same game (bundle id `com.aspyr.kotor`, 1.4.1, `KOTOR_Exe`
  `d03315aa...`), sandboxed, and macOS does not start it once any file of its bundle has been
  added or changed, so KMRP does not install into it. The installer adds an app of its own
  beside it, **KOTOR with KMRP**, which starts the unchanged game with KMRP brought in
  (`macos/appstore/launcher.c`, `loader.c`): the game started by its own icon is the game
  without KMRP, and uninstall deletes that one app. The build makes a second set of all five
  patches for that executable when it is at hand (`macos/build.sh`, `--appstore-exe`;
  `macos/tools/appstore/`): the two files are matched instruction by instruction, every
  address in the sources and every hook is translated (1,175 addresses and 138 hooks, none
  failed), and the package carries each module as what turns Steam's into it (about 3 MB more,
  nearly all of it SDL). `kmrp-mac.sh` takes `--app-store`, or the game's path, or finds the
  App Store copy when there is no Steam copy; KMRP Installer does the same with Browse.
  **Seen in the game** (1512x982, through the installed app, all five patches): the main
  menu, Options, Graphics, the Screen Resolution list with the display's sizes, a change to
  1280x800 and the first screen of a new game, each laid out as in Steam's game; SDL loaded
  for the controller; the game's settings file put back afterwards. **Not seen:** a save
  loaded and play, a controller connected, High FPS Fix's effect, the installer's window with
  that game chosen, an Intel Mac, macOS before 27. New: `testing/regression/Test-MacAppStore.py`.
  Two things differ from Steam's game because the installer cannot write the game's sandboxed
  settings: the game starts at the display's size (not a chosen one), and the controller's
  settings file is the one the module writes on first start. The controller patch now looks
  for SDL beside its module before the copy it unpacks: the sandboxed game stopped at loading
  a library it had unpacked itself.

- **(macOS) The repairs of 1.5.1 that the Mac needed** (2026-10-12; `docs/macos-changes-from-windows.md`,
  items 42 to 49). 1.5.1's note that none of its faults is in the Mac build did not hold for
  three of them:
  - **The player's Override comes before KMRP's files.** As on Windows until 1.5.1, the Mac
    registered its folders after the game's override folder and so ahead of it: a mod's layout,
    texture or font was ignored wherever KMRP had a file of that name. The game is now given
    links to KMRP's cache without what the override folder has (a file of the same name; for a
    texture KMRP's `.tga`, `.tpc` and `.txi`, whichever format the player's is).
    `Test-MacAssets.py` checks it; not seen in the game with a mod.
  - **A font from Override is drawn at the size of KMRP's own**, as on Windows (issue 34).
    Not seen in the game: no translation was installed.
  - **Pazaak with a controller: A plays the focused hand card** (issue 42), read from the Mac
    executable; not played.
  - **One pad seen twice** (Steam Input, a translator): another pad takes over only after the
    one read has been at rest for 80 ms, and a pointer that moves while the pad is held is not
    mouse use. Not measured on the Mac.
  - `controller.log` names the key that took the game to the keyboard, and a pad's product id.

  Not needed on the Mac: the destroyed input object after a change of resolution (the Mac
  never uses the pointer it keeps outside the engine's own poll), the key filter for Linux,
  and everything about Wine, Proton, Windows 7 and `%TEMP%`.

## [1.5.1] -- 2026-10-12

**A hotfix for 1.5.0, for Windows and for Linux with Proton. SteamOS is tested and
working** (the maintainer, SteamOS 3.8 on a desktop PC, Proton 11.0; a Steam Deck
itself was not tried: `docs/linux-proton-steam-deck.md`). The macOS installer is
not rebuilt: none of these faults is in it, and 1.5.0 stays the macOS release. What a
player notices, each with its own entry below:

| | 1.5.0 | 1.5.1 |
| --- | --- | --- |
| Linux with Proton, and Windows 7 | the game did not start, or ran unscaled ("Cabinet.dll.40", "ordinal 40 not found") | starts; confirmed on SteamOS, not tried on Windows 7 |
| The installer under Proton | found the game only from inside its folder; Restore Original could stop at the high-DPI record | finds Steam's game; Restore Original completes |
| A change of resolution with a save loaded, with a controller | could end the game (seen on SteamOS) | does not |
| A mod's files in `Override` | ignored wherever KMRP had a file of the same name (load screens, fonts, icons) | always win |
| A translation's fonts | missing letters or garbled text, then tiny | drawn at the interface's size (Polish tried) |
| `%TEMP%` with both patches | 177 MB left behind at every start | removed at the next start, old folders too |
| Pazaak with a controller | A on a card ended the turn | plays the card |
| A pad behind PadForge, DS4Windows and the like | stuttering movement | steady |
| An Xbox pad on Bluetooth under Linux | Back flashed the keyboard and mouse HUD | does not |
| Controller trouble | one counters log | `kmrp-controller-events.log` as well |

Not in this release, and still open: the left stick on a real 2026 Steam Controller
(issues 32 and 37, whose log shows no fault), module-load crashes with some mods (issue
15), the black square of issue 39, Modern Driver Compatibility under Linux (issue 44),
swoop racing and the turret with a controller.

- **Linux and Proton: the game starts again, the installer finds it, and Restore Original
  no longer stops at the high-DPI record** (2026-10-11; issues 30, 31 and 36). Built as
  `dist\KMRP-Windows-1.5.0-proton-test.exe` for the maintainer's SteamOS test. Checked
  on Windows when written. Run by the maintainer on SteamOS (Proton 11.0, RTX 3080) on
  2026-10-11 and 2026-10-12 with the later test builds: the game starts, the installer
  finds the game, and Restore Original completes (his report for the last two; the
  installer's log of the tenth build shows the restore and the install at
  `S:\steamapps\common\swkotor`).
  - **The modules decode their own banks.** KMRP 1.5.0's two modules unpacked their
    embedded files with the Windows Compression API (`CreateDecompressor`, `Decompress`:
    `cabinet.dll` ordinals 40 and 43). Wine has no such exports up to 11.0, nor do Valve's
    `proton_9.0` and `proton_10.0` branches (their `cabinet.spec` read 2026-10-10), so the
    game ended at startup with `unimplemented function Cabinet.dll.40`; Wine's later
    exports are stubs that decode nothing. `src/controller-native/K1Xpress.cpp` now decodes
    the same streams (the API's 24-byte container, 64 MB chunks, XPRESS with Huffman as
    [MS-XCA] describes it), and neither module links `cabinet.lib`. The banks and their
    builders are unchanged, and the builders still use the API, on Windows. Checked by
    `testing/regression/Test-Xpress.py`: all 3,866 objects of KMRP's bank and all 1,014 of
    the controller patch's decode to their SHA-256, as do 14 streams made with the API
    (among them one above a chunk and blocks at the 65,536-byte table boundary), and about
    189,000 cut or altered streams neither crash it nor are accepted when cut. In the
    scratch install at 3440x1440 the interface files took 9.9 s, as with 1.5.0's module
    (9.9 s on 2026-10-09).
  - **The LZMS bank is refused.** `tools/build_native_assets.py --lzms` still builds
    `KNASL002`, but the module no longer reads it: it needed the same API. It was never
    shipped.
  - **The installer looks for Steam's game under Wine** (`GameFolders.Wine`,
    `KmrpPatcher.cs`). There the registry is the prefix's, so the game was found only with
    the installer in its folder. Under Wine alone (ntdll's `wine_get_version`) it now also
    tries `STEAM_COMPAT_INSTALL_PATH`, `steamapps\common\swkotor` on each drive (Proton
    maps the game's library to `S:`), and the libraries Linux's Steam lists under each home
    folder, with their Linux paths read through `Z:`. Nothing of it runs on Windows.
  - **Restore Original with the game at another path.** `DpiCompatibilityOperations.Restore`
    threw "The Windows high-DPI manifest belongs to a different executable path" when the
    path differed from the one recorded at install: the same folder through another Wine
    drive, or a game folder moved on Windows. That came after the patches were removed and
    before `swkotor.ini` was put back. It now restores the setting under the recorded path
    when the game is no longer there or is this same folder, and leaves the setting alone,
    with a line in the log, when another copy of the game is still at that path.
    `Test-DpiCompatibility.ps1` passes; it has no case for a moved folder yet.
  - **First run on SteamOS (2026-10-11, Proton 11.0-100, the build above): the game
    starts.** The `Cabinet.dll.40` abort did not come back in 28 logged launches.

- **Installer on Linux: the controller layout has to be Gamepad, and says so**
  (2026-10-12; thirteenth test build, `dist\KMRP-Windows-1.5.0-proton-test13.exe`). On
  SteamOS the game got no pad at all with Steam's default layout for KOTOR, which sends
  keyboard and mouse (the game is listed without controller support): Steam's log read
  "Controller 0 mapping uses xinput : false" until the layout was changed to the Gamepad
  template. After an install under Wine or Proton with Controller Support on, the
  installer now shows a notice saying so, with the steps, and writes it to the log
  (`OfferSteamLayout`, `KmrpPatcher.cs`). Nothing of Steam's is written or opened, and
  nothing is shown on Windows, where Steam Input is off for an Xbox pad unless the
  player turned it on. **Not yet seen under Proton.**

- **Controller: a key that is not the keyboard's is not keyboard use** (2026-10-12;
  eleventh test build, `dist\KMRP-Windows-1.5.0-proton-test11.exe`). First run of the
  tenth build on SteamOS (Proton 11.0, RTX 3080, 3440x1440, an Xbox Elite Series 2 on
  Bluetooth through Steam Input): each press of Back showed the keyboard and mouse HUD
  for some 30 ms. The events log had "the game goes to keyboard and mouse (key 80)" and
  "the game goes to the pad" 29 to 35 ms apart, five presses of five. Under Linux that
  pad is also a keyboard to the system (the kernel's `hid-microsoft` driver; it has
  `KEY_BACK` and `KEY_HOMEPAGE`), Steam Input hides only the pad side, and 0x80 is no
  DirectInput key. `KmrpNoteKeyboardK1` now takes for keyboard use only the keyboard's
  own keys (`IsKeyboardUseKeyK1`: the main block, the keypad, F1 to F12, the Japanese
  and Brazilian extras, the extended keys), not media, browser, power or Windows keys
  nor a code with no key; the record itself is passed on as before. Run by the
  maintainer on the same SteamOS machine afterwards: Back no longer shows the keyboard
  and mouse HUD. That Back is the button sent as `KEY_BACK` is inferred, not observed.
  From the same run, not faults of the patch: the installer ran and Restore Original
  completed under Proton; one pad was seen, through XInput, with no second view of it;
  with Steam's default layout for KOTOR the game got no pad at all until the layout was
  changed to the Gamepad template, which belongs in the Linux notes.

- **Controller: a log of events for a player's report** (2026-10-12; tenth test build,
  `dist\KMRP-Windows-1.5.0-proton-test10.exe`). `kmrp-native-joystick.log` is the
  counters twice a second, which could not show the faults found on 2026-10-11 until
  they were counted by hand, nor a fault that lasts a frame (the log a reporter sent for
  issue 32 showed nothing wrong). With `debug-logs` on the controller module now also
  writes `kmrp-controller-events.log` beside the game (`ControllerLogK1`,
  `K1NativeJoystick.cpp`): every pad there is with its USB ids, SDL's type and name, and
  the one read, whenever either changes, with the reason; each change between the pad
  and keyboard and mouse, with the key or the pointer that did it; the keys dropped
  while a Steam pad is held; the screens the game has up when Start asks for the Map or
  Escape is pressed. `debug-logs=2`, written into `configs\kmrp-controller.ini` by hand
  (the installer's switch writes 1), adds the pad read each time anything on it changes
  and what the game's movement was given. A file of its own, because the controller
  tests read the other by its last line. Written and read in the scratch game through
  three sessions with PadForge. In one of them Start, Back and Escape opened nothing for
  the last 30 seconds, after a match of Pazaak, while the log showed the module passing
  all three on; the screen listing was added for that, and the next two sessions, one
  with a match, did not show it again. **Unexplained.**

- **A font from Override is drawn at the size of KMRP's own** (2026-10-11, issue 34;
  eighth test build, `dist\KMRP-Windows-1.5.0-proton-test8.exe`). With Override first, a
  translation's fonts replace KMRP's whole, texture and metrics, and they are made for
  the game's own interface: the Polish translation's `dialogfont16x16` is 16 pixels high
  in a 256-pixel texture where KMRP's at 1440 lines is 32. Seen by the maintainer at
  3440x1440 in a scratch game with that translation: the letters right, the text tiny.
  The module now keeps the glyph height of each of its own fonts that Override replaces,
  and multiplies the five metrics of the live font (`fontheight`, `baselineheight`,
  `texturewidth`, `spacingR`, `spacingB`, at texture+0x38) by KMRP's height over the
  font's own, whatever that is: at every GUI frame, as a panel starts loading and after
  the metrics are read again on a change of size (`KmrpScaleOverrideFontsK1`,
  `K1RuntimeAssets.cpp`). Seen by the maintainer the same day with the Polish
  translation: the main menu, Options and Graphics Options at the usual size with the
  Polish letters; the log read `dialogfont16x16b` 2.00 times its size and `fnt_d16x16b`
  1.68 times. **Not tried:** a change of resolution with it, a dialogue, the Czech
  translation. The letters are enlarged, not redrawn, so they are as sharp as the
  translation's texture. A font in Override under a name KMRP has no font for is left at
  its own size. The first text laid out with a font in the moment it is made is still
  measured at the small size.

- **Controller: one pad seen twice no longer stutters** (2026-10-11; sixth test build,
  `dist\KMRP-Windows-1.5.0-proton-test6.exe`). A translator that leaves the real pad
  visible (PadForge, DS4Windows, reWASD), and possibly Steam Input, shows the module one
  pad twice: through XInput and, through SDL, as the device behind it. Whichever showed
  new activity became the pad read at once, and each change blanks the input for a
  frame, restarts rumble and changes the button pictures. Measured in the scratch game
  with PadForge presenting an Xbox pad as a Steam Controller, 202 seconds: 77 changes of
  family and 2,556 times the game was taken to be on the mouse (the emulated pad also
  moves the pointer), with stuttering movement; two sessions with the Xbox pad alone had
  0 changes and 0 and 1. Two changes:
  - `K1ControllerBackend.cpp`: another pad takes over only when the one being read has
    been at rest for 80 ms after the other moved, so the second view of the same pad
    never does.
  - `MouseIsBeingUsedK1` (`vendor/K1XboxControls.cpp`): pointer movement within a second
    and a half of the pad being held is not mouse use.

  Played once with those two (test6, 91 seconds, the same PadForge setup): no change of
  family, 77 times taken for the keyboard or mouse instead of 2,556, menus and the right
  stick right; the left stick pushed in two directions still stuttered, and the log
  showed the game taken for the keyboard with the stick held. So, in the seventh test
  build (`dist\KMRP-Windows-1.5.0-proton-test7.exe`):
  - `KmrpNoteKeyboardK1`: a Steam Controller types by itself while held (its stick is
    also arrow keys) unless something turns that off, and the emulated one does not. A
    key pressed while the pad is held, with one of Valve's pads among SDL's, is made a
    release and is not keyboard use. A keyboard beside any other pad is as it was.
  - When no pad is being read, SDL's are tried before XInput's, so a pad seen both ways
    is read as the device it is.

  Played by the maintainer with the seventh build and the same PadForge setup, 66
  seconds: "it works perfectly"; one change of family (the first pick, SDL's pad), twice
  taken for the keyboard or mouse. Two things were left, and both were traced to the
  emulation, with SDL 3.4.16 set up as the module sets it up and the game closed:
  - **No rumble.** SDL reports the pad (`28DE:1302`, the 2026 Steam Controller) as able
    to rumble and accepted a three-second command at full strength; the real pad behind
    PadForge did not move. The module had sent 48 rumble commands in that session.
  - **Start and Back the other way round.** Start, then Back, pressed on the real pad:
    SDL reported Back, then Start. SDL's driver for this pad reads the report's "menu"
    bit as Back and its "view" bit as Start (`SDL_hidapi_steam_triton.c`, the same in
    SDL's main branch), and the module passes SDL's two buttons through unchanged.

  **Not tried: a real Steam Controller.** A log from one (issue 32, crocer211, KMRP
  1.5.0, 43 seconds) shows none of this: one SDL pad, never taken for the keyboard or
  mouse, the stick at rest within 900 of the centre, and the game's movement values and
  the character's velocity following the stick in every direction. So these changes are
  for pads behind a translator, and what that reporter sees is not explained by them. A
  pointer that moves by itself while the pad is at rest is still taken for the mouse
  after a second and a half. Which keys the emulated pad sends was not logged.

- **Controller, Pazaak: A plays the focused hand card** (2026-10-11, issue 42; fifth test
  build, `dist\KMRP-Windows-1.5.0-proton-test5.exe`). Reported from play with a
  DualSense: A on a card ended the turn and played nothing. Read from the executable:
  each hand card has the Xbox's handler for A (`0x00680790`), which plays the card only
  in a "choose a card" mode (`[panel+0x86E4] == 1`) that nothing on the PC enters, and
  the mouse's (`0x0067EF80`). With the focus on a card, A is now the mouse's click on it
  and the engine's own A is not sent (`PazaakPlayFocusedCardK1`, a row of
  `K1_BUTTON_REMAPS` in `K1NativeJoystick.cpp`). Played by the maintainer the same day in
  the scratch game (a save at Yavin Station, against Suvam Tan): it works. Which input
  class the table runs in was not measured, so the remap is asked about in the menu
  class and the mini-game class. The flip buttons, End Turn,
  Stand, the wager box, swoop racing and the turret are as they were and still unplayed
  with a controller.

- **Windows 7: the two modules can be loaded** (2026-10-11, issue 41; fourth test build,
  `dist\KMRP-Windows-1.5.0-proton-test4.exe`). 1.5.0 showed "ordinal 40 not found in
  Cabinet.dll" there and ran unscaled: the Compression API is of Windows 8 and later,
  and the decoder above already removes it. The controller module was also linked to
  `xinput1_4.dll`, again of Windows 8 and later. `K1ControllerBackend.cpp` now loads
  XInput at run time from the system folder, `xinput1_4.dll` first as before, then
  `xinput1_3.dll` and `xinput9_1_0.dll`, and neither module links `xinput.lib`; their
  import tables name nothing Windows 7 lacks. **Not run on Windows 7**, and with a pad
  not yet run on any Windows since the change. Synchro's Modern Driver Compatibility
  (`dinput8.dll` and its `.asi`) imports Windows 8 functions itself and stays
  unavailable on Windows 7, as the reporter had found with 1.0.

- **Controller: the game no longer uses a destroyed input object after a change of
  resolution** (2026-10-11, second test build, `dist\KMRP-Windows-1.5.0-proton-test2.exe`).
  Found on SteamOS: with a save loaded, the second or third change of resolution in a
  session ended the game, four sessions of four, with a null read at `0x005E0DFB` or a
  wild read inside the controller module. The change destroys the game's input object
  after the module's `GetEvents` hook has run for the frame, and the movement hook then
  wrote to and polled the old one (`g_stick.input`). `LiveStickInputK1`
  (`K1NativeJoystick.cpp`) now asks the engine's own global each time. Measurements and
  what is not verified: `docs/controller-native-path.md`, "The same crash from a change
  of resolution". Not reproduced on Windows. Run by the maintainer on SteamOS on
  2026-10-12, where it had failed: changes of resolution with a save loaded, and the
  game stayed up (his report; the number of changes was not written down).

- **The player's Override comes before KMRP's files** (2026-10-11, the maintainer's
  decision after a player's own Override files had no effect; third test build,
  `dist\KMRP-Windows-1.5.0-proton-test3.exe`). Since 2026-10-04 the game read KMRP's
  unpacked files ahead of `Override`, so a layout, texture or font put there was ignored
  whenever KMRP had one of the same name. The module now takes out of its own folder
  every file the player has in `Override` before the game is shown the folder
  (`YieldToOverride`, `K1RuntimeAssets.cpp`): a file of the same name, and for a texture
  KMRP's `.tga`, `.tpc` and `.txi` of that name whichever of the two formats Override
  holds. `kmrp-kpm.log` says how many were left out. Consequences: an interface mod's
  `.gui` in Override now replaces KMRP's scaled layout for that screen, at whatever size
  it was made for, and a font from Override is drawn with its own or the game's metrics.
  The controller patch's own files are unchanged and still come first. Run once, on
  Windows, 2026-10-11: a scratch copy of the game with this build and then K1 Community
  Patch 1.10.0 (561 Override files, installed with PyKotor's installer), 3440x1440; the
  log read "18 of KMRP's interface files left out", and the maintainer played to Trask in
  the party without the black screen of issue 35. Which of the 18 are which was not
  listed, and no layout or font from Override has been looked at.

- **Controller beside KMRP: the folder of unpacked files is removed again** (2026-10-11,
  same build). Every start of the game with both patches left 177 MB in `%TEMP%`: a
  stale folder was known by `kmrplayout.gui`, which the module itself deletes beside
  KMRP. 83 folders and 15 GB had gathered on the maintainer's PC. The marker is now
  `kmrp-sdl3.dll`, so the first start of this build also removes the old folders. See
  `docs/controller-standalone.md`. Run on that PC the same day: after one start one
  folder was left, the running game's, and the drive had 15 GB more free.

- **Documents: the Mac version works on Intel and on Apple Silicon Macs** (2026-10-09, the
  maintainer's report: both tried). `README.md`, `docs/features.md` and the press kit's
  macOS card said "Intel Macs untested" and now say both were tested. `macos/README.md`
  keeps its measurements, all from the M5 MacBook Pro, and records the report with what it
  does not include (the Intel model, its macOS version, what was played).

- **Documents: Linux with Proton told apart from the Steam Deck** (2026-10-08). The
  maintainer ran a development build of 1.5 on Ubuntu under the stable Proton and
  under Proton Experimental, and it worked; the platform lists (`README.md`,
  `docs/features.md`, `docs/features-technical.md`) said "experimental" for both and
  now say what was tested and that no Steam Deck was. His report is recorded in
  `docs/linux-proton-steam-deck.md` with what it does not include (hashes, Proton
  versions, what was played).

## [1.5.0] -- 2026-10-09

**KMRP 1.5**, the second public release, tagged `v1.5.0`: the Windows installer
(`KMRP-Windows-1.5.0.exe` on the release; the build writes it as
`KMRP - KOTOR Modern Restoration Patch.exe`; it reports 1.5.0) and, for the
first time, a macOS installer for the Steam game (`KMRP-macOS-1.5.0.dmg`). What a
player gets is in [`docs/features.md`](docs/features.md); how it is made is in
[`docs/features-technical.md`](docs/features-technical.md). The entries below are
everything since 1.0, newest first, each as it was written on its day: a later
entry corrects or replaces an earlier one, and each says what was and was not
seen in the game.

- **Windows: four repairs from the Mac's play at 3840x2160** (2026-10-09, master
  `da12c81`; items 23 to 26 of `docs/windows-changes-from-macos.md`, from
  `docs/windows-handoff-2026-10-09.md`). The maintainer tested the installer on the Steam
  copy at 3440x1440 that day and found all of it right; none of it was looked at on
  Windows at 3840x2160.
  - *Controller badges have a least size.* A badge is never less than three quarters of
    its button's height (`K1UniformBadge`, not for a badge of a given height). The
    container's three buttons, whose textures were made for an area 273x10, had badges a
    quarter as tall as the button.
  - *The message popup's widening step follows the screen.* The game widens a box whose
    text does not fit by 40 per pass, a signed byte; the 27 bytes at `0x006256FC` now use
    one 32-bit step, `40 * height / 720`, so a long text makes a wide box at a high
    resolution and not a tall, narrow one.
  - *The combat-mode message is sized from its font.* The button's picture, the gaps and
    the two texts' widths come from the label's font, as the pause notice's do, in place of
    22 px, 9 px and the engine's measure to the nearest 10.
  - *A shop's stack count sits in its icon's lower right corner.* On Windows the store
    row's count label was 21 or 42 wide whatever the screen and as tall as the icon; the
    49 bytes at `0x006C2704` now follow the inventory's rule (21s or 42s wide, 19s tall,
    its top at the icon less its height).

  The two byte changes are in the run-time recipe (`tools/build_native_engine.py`, three
  new resolution fields) and in the installer's reference image (`ResolutionPatch`).
  Both are in `reverse-engineering/binary-inventory.md` (*Written at install*: 112
  positions in 18 runs, 833 with gold's 721, measured with installer `7FF9DAE4…` at 66
  resolutions) and in the table of executable changes above.

- **macOS: the stack count in a shop** (2026-10-09, reported by the maintainer with a
  photograph at 3840x2160: the counts stood at their icons' upper right corner, "wrong only
  in the shop"). The count's label is made in code; the inventory's width, height and place
  were scaled with the screen and the store's row, which has the same instructions, had only
  its icon scaled. `kmrp-layout/resolution_sizes.cpp` now writes the store's width (`21s`),
  height (`19s`) and top (the icon less the label's height) around the icon's number, which
  whoever writes the layout's sizes still writes. `Test-KmrpLayoutPatch.py`: 58 sites at 76
  resolutions. **Not yet seen in the game.** Item 26 of `docs/windows-changes-from-macos.md`
  and item 4 of `docs/windows-handoff-2026-10-09.md`: Windows scales only the inventory's.

- **macOS installer: anti-aliasing off on a 4K display** (2026-10-09, at the maintainer's
  word, after the main menu still stuttered on a 4K television at 60 Hz with the repair below
  in). Measured there, the main menu over twelve seconds: 59 frames a second at the game's 2x
  anti-aliasing, with a frame in twenty over the 16.7 ms a refresh allows; **82 with
  anti-aliasing off**; 60 and 61 with frame-buffer effects and with soft shadows off. Without
  the High FPS patch the menu ran at 56 to 63, the same edge, so the patch is not the cause
  there. `kmrp-mac.sh` writes `Anti Aliasing=0` when the main display has 3840x2160 pixels or
  more, records it like the size (uninstall puts back what was there, unless the player has
  chosen again since), and leaves it with `--keep-anti-aliasing`. `Test-MacInstaller.py` is
  told its display (`KMRP_DISPLAY_GEOMETRY`), so its rounds are the same on any Mac, and has
  one round on a 4K display. Not covered: a game installed on a smaller display and played
  on a 4K one later.

- **macOS: High FPS Fixes no longer slows the main menu** (2026-10-09, reported by the
  maintainer: "very low frame rate" on the menu at 3840x2160 on a 60 Hz television, high in
  the game). Measured on the main menu at 3024x1964, five seconds of frames each: 83 frames a
  second without the patch, **70 with it**; at 1512x982 both are at the display's 120. The
  menu's smoke is what the frame rate hangs on at a high resolution, and the patch emitted
  116 particles a second where the unpatched game emitted 100 at the same frame rate
  (counted with a module made for it): D3M0's rule emits an emitter's rate exactly, the
  game's own drops the part of a particle left over. With V-Sync at 60 Hz, a little under 60
  becomes 30. `HfpsFountainEmit` (`macos/patches/high-fps-fixes/high_fps_fixes.cpp`) now runs
  the game's own rule in steps of a sixtieth of a second, whatever the frame rate: what the
  game emits at 60 frames a second. **Measured after it: 80 frames a second** on the same
  menu. No particle effect in the game was looked at with it; at 3840x2160 see the entry
  above. This
  is where the Mac's port departs from D3M0's on purpose.

- **macOS: four repairs from play at 3840x2160 on a television** (2026-10-08, reported by
  the maintainer with photographs; **all four seen right by him on the same television on
  2026-10-09**, "all is good").
  - *The pointer after a change of resolution in the game* (KMRP's patch,
    `kmrp-assets/resolution.cpp`, `RefreshMouseScale`). Aspyr's window keeps how many game
    pixels a point of the window is, worked out when the window is set up (`0x10002537C`) and
    not again after a switch: started at 1512x982 and changed to 3840x2160 the pointer reached
    only the first size's part of the screen. The window is given the new size and asked for
    the ratio again after every switch; the old and new ratio are printed.
  - *The message popup's widening step* (KMRP's patch, `kmrp-layout/kmrp_layout.cpp`). The
    game grows a box whose text does not fit by 40 px of width and one line of height per
    pass; the 40 was never scaled, so at 4K a long text made a tall, narrow box. The step is
    `40 * height / 720` now. Item 24 of `docs/windows-changes-from-macos.md`: Windows has the
    same loop.
  - *Badges never less than three quarters of their button's height* (the controller patch,
    `overlays.cpp`). The rule taken from Windows that morning, as large as fits both ways,
    left the container's three badges a quarter of their buttons' height, at every size:
    their textures are strips 27 times as wide as tall. Item 23 of the same document.
  - *The combat-mode message* (the controller patch, `xbox_hud.cpp`, `CombatMessage`). The
    button's picture was 22 px and the gaps 9, made beside a 16 px font, and the two texts'
    widths were the engine's, to the nearest 10: at 4K the picture was a dot and the first
    text broke in two lines. All of it comes from the font's line height now, as the pause
    notice's does.
  Left as they are, at the maintainer's word: the journal and experience icons, top centre.
  Not found by reading: badges on their captions in a 1024x768 window, which a forced size
  the display does not have fell back to.

- **macOS: High FPS Fixes in the installer, and Advanced Settings as tiles** (2026-10-08, at
  the maintainer's request: the installer ships the patches that work together). The Mac port
  of D3M0's High FPS Fixes is a fifth patch of the package, `High FPS Fixes (macOS).kpatch`:
  built, validated and staged by `macos/build.sh` (two more hook lists,
  `patch_config.high-fps.toml` and `patch_config.controller-off.high-fps.toml`), installed
  by `kmrp-mac.sh` while *High FPS Fix* is on (`--high-fps`, `--no-high-fps`; with neither,
  on where the display reports 62 Hz or more, Windows' rule), delivered to KPM's patch folder
  with the others, and switched in Advanced Settings. Advanced Settings shows its five
  options as tiles, three to a row, as Windows does. Seen: the Steam game started with all
  five patches' 137 hooks loaded; the installer suite with the patch on and off, with and
  without the controller; the tiles in the app's own snapshot. Not seen: the patch's visual
  fixes (as before), a 60 Hz display, the tiles clicked by hand. D3M0's licence ships in the
  package.

- **macOS: the documents for the release of KMRP 1.5** (2026-10-08). `README.md` and
  `docs/features.md` no longer call the Mac installer "in development": it is part of 1.5,
  with what it was tested on (one Apple Silicon Mac; Intel Macs untested) and where its own
  instructions are. The Mac tracker has Windows' changes of 2026-10-09 as items 38 to 41.

- **macOS installer: step 3 says "resolution"** (2026-10-08, Windows' wording of master
  `a46d0f3`). On an installed game step 3 reads "The game starts at this resolution. Choose
  another in the game's Graphics options." Checked the same day and left as it is: the Mac
  does not need Windows' bringing of the game's window to the front, the pad is read from
  the start (rows 39 and 40 of `docs/macos-changes-from-windows.md`).

- **macOS: the badge rule of Windows' master `843320b` ported** (2026-10-08, at the
  maintainer's request; the controller patch, `overlays.cpp`). Every badge is drawn on a label
  of the patch's own, none as its button's fill; it is as large as fits its button's fill
  area both ways, in the proportions its texture was made for (`UniformBadge`), so a row
  taller than its fellows has no larger badge; and it stands in the middle of its button,
  the caption brought to that line. The corrected table of made shapes came with the merge.
  Seen at 1512x982 with the scripted pad: the main menu's A is 27 px tall on New Game, Load
  Game and Quit; the in-game menus look as before; Level Up and Auto Level Up, seen for the
  first time on the Mac in a save given the experience, have their Y and A round, the same
  size and under each other. Not seen: other resolutions, the store. Row and section 38 of `docs/macos-changes-from-windows.md`.

- **After a change of resolution in the game, with the controller patch: three
  repairs** (2026-10-09; all three seen in a scratch copy, 1920x1080 to 1680x1050
  with the pad, before and after;
  [`reverse-engineering/resolution-switch.md`](reverse-engineering/resolution-switch.md),
  section 8a).
  - *A party portrait at the old size's place* (KMRP's patch). On Abilities,
    Character, Equip and Inventory the controller patch reads the layout file's
    place of the first portrait by loading its entry a second time and freeing
    what it loaded; KMRP's record of that control went with the freed one, so the
    portrait was never laid out for the new size and stood over the second.
    `KmrpPanelControlK1` now takes `InitControl`'s last argument and leaves a
    tag's record alone when a second, unfiled control is loaded from it (found on
    the Mac on 2026-10-07 in the ported code).
  - *A caption and its badge at the old size's place* (the controller patch).
    Abilities' Close had its caption and B below and right of the button, and
    after 3440x1440 to 1920x1080 off the screen. A caption this patch had moved
    was given its remembered rectangle back after the button had been laid out
    again; the rectangle is now dropped once the button's is another
    (`DropK1StaleCaptionRect`, `vendor/K1XboxControls.cpp`).
  - *No badges until the next press* (the controller patch). The window is made
    again and the pointer put into it, which was taken for mouse use; for a
    second and a half after the screen's size changes no pointer movement counts
    (`MouseIsBeingUsedK1`).

- **Five repairs brought over from the Mac** (2026-10-09; the Mac's tracker,
  [`docs/windows-changes-from-macos.md`](docs/windows-changes-from-macos.md), items
  19 to 22, which arrived with the Mac's pull request 28, merged that day). KMRP's
  patch has 28 hooks with them and the controller patch 36.
  - *Xbox-style HUD: a parked action slot comes back as it was* (the controller
    patch; the maintainer reproduced the fault on Windows on 2026-10-08). The
    layout parks one of two slots in each of two places and hides its button; the
    engine sets that button's visible flag only when the slot's contents change. A
    slot was shown again only if it had something in it, so one the engine had
    been showing empty stayed missing from the action row. Its flag is now
    remembered when it is parked and given back (`g_shownWhenParked`,
    `K1XboxHud.cpp`). **Not seen in the game on Windows.**
  - *Xbox-style HUD: the pause box while the game lays it out* (the controller
    patch; item 21, reproduced on Windows by the maintainer on 2026-10-08). Each
    time the game pauses or changes the reason it lays the box out its own way,
    and the box could be drawn once before the HUD put it right: the trigger's
    picture as large as the game's button for a frame. Two hooks on
    `CSWGuiInGamePause::SetPauseReason` (`0x006C00C0` and `0x006C02A4`): the
    picture comes off at the entry, and the box is laid out and placed at the end
    (`KmrpXboxHudPauseReasonK1`, `KmrpXboxHudPauseReasonDoneK1`). The box was
    seen right with them; **the one-frame fault was not looked for.**
  - *After a change of resolution in the game, the conversation* (KMRP's patch;
    found on the Mac, where black covered most of the picture). The game makes the
    HUD, the dialogue and the message box again for the new size, and KMRP's
    re-layout of live panels ran over those too and scaled what the game's code
    adds a second time. A panel loaded at the size being laid out for is now left
    alone (`KmrpRuntimeLayoutDimensions`, `K1RuntimeLayout.cpp`). **Not tried in
    a conversation on Windows**; the HUD was seen right after a change.
  - *After a change of resolution in the game, the abilities' rows* (KMRP's
    patch; a new hook on `CSWGuiListBox::AddControls`, `0x0041C1D0`). A skill's
    row and a row of the powers' or the feats' chart are made once and kept the
    old size's height under the new size's icons. Each is given the height its
    constant has now (`KmrpListAddRowsK1`). Seen on the skills' list; **the two
    charts were not looked at.**
  - *The area map after a change* (already here since 2026-10-09) was seen in the
    same runs: the picture fits its frame after 3440x1440 to 1920x1080.

- **macOS: High FPS Fixes, a port of D3M0's patch, as a patch of its own** (2026-10-08, the
  maintainer: "create a standalone Mac version of D3M0's fix"; KOTOR 1 only, KOTOR 2 not being
  installed here). `macos/patches/high-fps-fixes` and `macos/tools/make_high_fps_patch.py`
  build `High FPS Fixes (macOS).kpatch`, id `high-fps-fixes` as on Windows: 26 hooks for the 36
  Windows sites of High FPS Fixes 1.0.1 (MIT), each found in the Mac game (the same per-frame
  code everywhere; nothing Aspyr had already made time-based), several cut differently because
  a handler here can return a value and write memory and cannot set another register, an xmm
  register or the flags. Not yet part of KMRP's package or installer. Seen on the Steam game,
  beside KMRP's four patches, at 230 to 500 frames a second: every hook loads; the letterbox
  bars arrive in about 0.5 s where they took about 1.75 s without the patch; the maintainer
  played two fights and moved on after each. **Not established:** that movement after combat
  fails without the patch on this Mac; water, animated and scrolling textures, dangly meshes,
  lightsaber trails, particles, camera shake and the mouse's free look, none compared at 60
  frames a second. **Taken, not read from the Windows game** (no copy of it here): the global
  the Windows patch divides by is 60; and what the two one-byte patches of the lightsaber's and
  the dangly meshes' animation step over (the lower clamps of the frame's length).
- **macOS: the conversation after a change of resolution in the game** (2026-10-08, reported
  from play: black over most of the picture). The game makes the HUD, the dialogue and the
  message box again for the new size, and KMRP's re-layout of live panels ran over those as
  well, scaling the game's own additions a second time. `Relayout` now leaves a panel that was
  loaded for the size alone (`layout.cpp`). Seen: bars 200 and 175 at 1920x1200 after a change
  from 1512x982, and the menus and the HUD after a change as before. For Windows:
  `docs/windows-changes-from-macos.md`, item 22.
- **macOS: the trigger's picture in the pause box no longer drawn huge for a frame**
  (2026-10-08, reported from play and reproduced on Windows by the maintainer). The picture
  comes off the pause box's button when the game is about to lay the box out its own way
  (`KmrpXboxHudPauseReason`, a detour at `CSWGuiInGamePause::SetPauseReason`, `0x1002E0BA4`),
  and the HUD's pass puts it back at its size. The maintainer's slow-motion film then showed
  the box as the game's two lines for one frame, so the box is also laid out and placed the
  HUD's way at the routine's end (`KmrpXboxHudPauseReasonDone`, `0x1002E0D04`), before
  anything draws it. Seen in the game by the maintainer the same day. For Windows: item 21
  there; item 20 is the parked action slot of 2026-10-07.

- **Step 4's line after patching** (2026-10-09, reported by the maintainer; the
  installer). When an install finished, step 4 showed the operation's last message,
  whichever sentence that was: on a PC with KOTOR Patch Manager it was the one
  naming KPM's patch folder with its whole path, which ran under "Patched
  successfully" on the right and was cut off. A message of up to 80 characters is
  shown; a longer one stays in the log, and the step says what it says when the
  window is opened on a patched game, "KOTOR is ready to play at 3440 × 1440."
  Step 3 on a patched game reads "The game starts at this resolution. Choose
  another in the game's Graphics options." (it said "size"). Seen on the window
  opened on a patched game; **not seen straight after a patch run**, which I did
  not start on the maintainer's Steam copy.

- **Button badges: one way to the screen, one factor for width and height**
  (2026-10-09, reported by the maintainer; the controller patch). Beside KMRP at
  3440x1440 the main menu's A on Quit was "stretched vertically": measured from a
  screenshot, 46 wide and 50 tall where the other rows' was 39 by 41. Three things
  were wrong, found in this order:
  - *The badge's size followed its button's height alone.* Quit's row is 630x81
    there and the other four are 630x66, so its A was a fifth larger. A badge is
    now as large as fits its area both ways (`K1UniformBadge`,
    `vendor/K1XboxControls.cpp`), the one place its size is decided.
  - *Two ways to the screen.* A badge whose button had the shape its texture was
    made for, within 2 per cent, stayed the button's fill, stretched over it; the
    others went on a label of their own, whose width is its height times the
    texture's proportions. Every badge goes on a label now. In the unchanged game it
    lies exactly where the fill was; on an interface of another size every badge
    stands beside its caption (the four equal rows had theirs 85 px from the caption
    and Quit 17).
  - *The table of made shapes was wrong for the main menu*, which is what was left
    after the first two: Quit still measured 39 by 43. Its texture is the other
    rows' byte for byte, made for 235x24 from the layout the game loads above
    640x480, but `K1ControllerBadgeShapes.inc` was written from `mainmenu.gui`, where
    Quit is 210x27 with a 2 px border: 206x23 for Quit and 210x22 for the others,
    so all five were drawn in the wrong proportions, Quit most.
    `build_controller_assets.py --badge-shapes` now reads the loaded file.
  - *In the middle of its button, top to bottom* (the maintainer, the same day): a
    badge's middle is its button's, always. Until then it stood on its caption's
    line where the caption could be measured, wherever in the button that was; now
    a caption that is not on the button's middle line is brought there with it
    (until then only a caption aligned to the top or the bottom was). Measured on
    Quit: the row is 954 to 1035, the A 974 to 1012.
  `Test-ControllerKpatch.py` held the table only to "what the tool writes"; it now
  also requires every face-button texture to be round in the area the table names
  (133 badges, worst 3.3 per cent off square). **Seen in a scratch copy** with the
  virtual pad after the three: the A on New Game, Options and Quit the same size
  and beside its caption, Quit's 39 by 39; Options and Graphics Options looked as
  before. Not looked at: every other screen, where badges that stood where their
  art had them now stand beside their captions.

- **The game in front when it starts** (2026-10-09, reported by the maintainer; the
  controller patch). The pad would not skip an intro movie until the mouse had been
  clicked, "like the window isnt focused but its fullscreen". The pad is read only
  while a window of the game is the foreground one, and Windows does not always make
  a newly started program's window that. Measured: the scratch game started by a
  script drew full screen for 45 seconds with another program's window in front
  throughout. `TakeForegroundAtStartK1` (`K1ControllerBackend.cpp`) brings the
  game's window to the front until it has been there once, for its first 20 seconds
  only. Started the same way after it: in front from the twelfth second.

- **macOS: the hand-off of 2026-10-09 taken up** (2026-10-09; `docs/macos-handoff-2026-10-09.md`,
  rows 31 to 37 of `docs/macos-changes-from-windows.md`). Ported: a button made wider for its
  badge (Level Up, Auto Level Up) is its screen's own size again while another screen is in
  front, so a change of resolution in the game no longer lays it out from the wide rectangle
  (`overlays::RestoreGrown`, Windows' `RestoreK1GrownButtons`); not seen in the game, no save
  here can level up. Advanced Settings has Windows' names and order for the four switches the
  Mac has: Native Controller Support (by RaymanGT), Area Map Marker Fixes, HD Item Icons,
  Debug Logs. Already there before the hand-off, which did not know of them: the Xbox-style
  HUD, on by default since 2026-10-07, and the `hd-icons` option. Not found on the Mac: the
  area map keeping the first size after a change of resolution (opened after four changes on
  2026-10-07 and 08, right each time). Nothing to port: High FPS Fixes, which has no hooks for
  the Mac game. Left to decide: frame rates.

- **Frame rates: the game's own list, opened up with High FPS Fix and held at 60
  without it** (2026-10-09, at the maintainer's request; the installer and KMRP's
  patch). The maintainer asked for 60, 90 and 120 in the graphics options where the
  display supports them and the fix is installed, and 60 otherwise. The game has
  this already, half hidden: its Screen Resolution list shows a size once for each
  refresh rate of 60 Hz or more ("3440 x 1440 @ 120 Hz"), and in fullscreen with
  V-Sync it draws as many frames a second as the mode's rate; but rates above 85 Hz
  are left out, and a `RefreshRate` above 85 is read as 60, unless `swkotor.ini`
  has `AllowHighMonitorFrequency=1` (`CClientExoAppInternal::ReadVideoModeSettings`,
  `0x005F0CE0`; the dialog's constructor, `0x006E0710`, compares with 85.0 at
  `0x00752C90`). So no new control was made:
  - *with High FPS Fix* the installer writes `AllowHighMonitorFrequency=1` and
    `RefreshRate` as the highest rate the display reports at the start size, and
    leaves `V-Sync` alone. The list then offers every rate of the display, not only
    60, 90 and 120;
  - *without it* the installer writes `AllowHighMonitorFrequency=0`, `RefreshRate=60`
    and `V-Sync=1`, and KMRP's module hides every rate above 60 from the list
    (`EnumModesOnce`, `K1RuntimeResolution.cpp`: a size keeps its lowest rate of 60
    or more, so a display with no 60 Hz mode of a size still offers the size). The
    module goes by whether `high-fps-fixes.dll` is loaded beside it.
  - The installer's High FPS Fix tile says in green what the display can do
    ("Display supports 120 Hz").
  - `Test-InstallerPatch.ps1` requires the three lines in each case.

  **Seen in a scratch copy of the game** that day, installed by this installer's
  command line and driven with the virtual pad, on a 3440x1440 display that
  reports 60, 75, 85, 100 and 120 Hz. With High FPS Fix: `swkotor.ini` held
  `RefreshRate=120`, the list offered 3440 x 1440 at all five rates with 120
  selected, and the screen was updated 599 times in 5 s at the main menu (120 a
  second). Without it: `RefreshRate=60` and `V-Sync=1`, the list offered every size
  at 60 Hz only, and the screen was updated 300 times in 5 s (60 a second). The
  updates were counted from the desktop's duplication (`ffmpeg`, `ddagrab` with
  `dup_frames=0`), since PresentMon needs an elevated prompt; that counts what the
  screen showed, at the menu, not the game's own frames in play. The list's rows
  are in the display's order (60, 85, 75, 100, 120), not sorted.

  Not covered: V-Sync switched off in the game's own
  options without the fix (the game then draws as fast as it can, as it always
  did); a windowed game; a game whose patches KOTOR Patch Manager applied, where
  the installer writes no `swkotor.ini`.

- **High FPS Fix: D3M0's High FPS Fixes as an option, on by itself above 60 Hz**
  (2026-10-09,
  at the maintainer's request; the installer). [High FPS Fixes
  1.0.1](https://github.com/gnw-d3m0/D3M0s-KPatches/releases/tag/HighFpsFixes-1.0.1)
  (MIT) is a KOTOR Patch Manager patch for play above 60 frames per second. The
  installer carries the release's own `HighFpsFixes.kpatch`, unchanged, and with
  *High FPS Fix* on in Advanced Settings installs it as a third patch, id
  `high-fps-fixes`: its module under `patches`, its 36 hooks in `patch_config.toml`
  after KMRP's two patches, and the file itself in KOTOR Patch Manager's patch
  folder (a file of that name already there is the player's and is left alone).
  Restore removes all of it.
  - New: `tools/build_bundled_kpatch_config.py` makes the installer's hook blocks
    from a patch file as KOTOR Patch Manager's own applier writes them, and refuses
    a patch that does not declare KMRP's three executables, names a function its
    module does not export, has a static hook, or overlaps a hook of KMRP's two
    patches or a byte of the engine recipe. For this patch: no overlap.
  - `Test-InstallerPatch.ps1`, Case 6: with the option on, three patches in order,
    27 + 34 + 36 hooks, the module and the delivered file are the bundled ones,
    restore leaves the folder as it was. Off, as in every other case, nothing of it
    is installed.
  - Advanced Settings has six rows, in the order the maintainer set: Native
    Controller Support (by RaymanGT; "Controller Support" by KMRP until this day),
    Modern Driver Compatibility, Area Map Marker Fixes, HD Item Icons, High FPS
    Fix, Debug Logs. They are tiles, three by two, since later that day (rows
    across the card until then, which six no longer fitted without smaller text;
    the maintainer asked for tiles): the title on top, the description under it,
    the credit and the switch along the bottom. Seen on the installer's window at
    3440x1440, every description whole.

  *The default follows the display* (the same afternoon, at the maintainer's request:
  the game's timing breaks above 60 frames a second without the fix). The option was
  off unless turned on; now it is on by itself where the display reports a refresh rate above 60 Hz at its current
  size (62 or more: 59, 60 and 61 count as 60), off otherwise
  (`ResolutionSelection.HighestRefresh`, `KmrpSettings.HighFpsFixAuto`). A choice the
  player makes in Advanced Settings is kept (`highFpsFix` in the settings file, written
  only then), and Restore Defaults forgets it. The tile says which it is: "On by
  default: this display runs at 120 Hz." on the maintainer's display.
  `Test-InstallerPatch.ps1` now writes the choice in every case, so its cases do
  not depend on the test machine's display.

  **Not run in the game:** KMRP with High FPS Fixes beside it. The patch's own
  behaviour is its author's; what was checked here is that it installs, that its
  sites are free, and that it comes out again.

- **Bundled work checked for newer versions** (2026-10-09). K1 Area Map Fixes is at
  1.0.3; its note table, the one file KMRP takes from it, is byte for byte the
  1.0.0 one (SHA-256 `880A325D...C0CCAA5`), so nothing changes. K1 Modern Driver
  Compatibility is at 1.3.0 (KMRP bundles 1.2.0): **not updated yet.**
  `THIRD_PARTY_NOTICES.md` linked the wrong Deadly Stream page for the map fixes
  (file 3062, another mod); corrected to file 3091.

- **Two faults after changing the resolution in the game** (2026-10-09, reported by
  the maintainer; KMRP's patch and the controller patch). Both are in
  [`reverse-engineering/resolution-switch.md`](reverse-engineering/resolution-switch.md),
  written that day, with the game's whole path for a change of size.
  - *The area map kept the first size's surfaces.* Started at 3440x1440 and changed
    to 1920x1080, the map's picture and grid were drawn far larger than their
    frame. `CSWGuiInGameMap`'s constructor (`0x00694D50`) sizes the picture's canvas
    and the markers' overlay from four operands of the recipe; the module wrote
    them for the new size, but the panel is made once, with the game, and the game
    does not make it again on a change (`CGuiInGame::ResetInterfaceForSize`,
    `0x0062F5F0`, makes the HUD, the dialogue and the message box again, nothing
    else). `KmrpRuntimeLayoutDimensions` now gives a live map panel's canvas,
    overlay and the overlay's two pictures the new size's rectangles. The HUD's own
    instance, for the minimap, is left as the recipe's wrapper made it.
  - *Buttons wider after a change there and back.* The controller patch grows the
    Character screen's Level Up and Auto Level Up buttons for their badges and left
    them grown while another screen was in front; a change of size laid them out
    from the grown rectangles, which the controller patch then took for the
    screen's own. It now makes a grown button its screen's size again whenever
    another screen is in front (`RestoreK1GrownButtons`,
    `vendor/K1XboxControls.cpp`). This cause is read from the source: which buttons
    the maintainer saw is not established.

  **Neither repair has been seen in the game.** Not repaired: the abilities'
  chart, whose rows the Mac found keeping the old size's height after a change
  (repaired there on 2026-10-05, not ported).

- **The HD item icons are an option, on by default** (2026-10-08, at the
  maintainer's request; KMRP's patch and the installer). JackInTheBox's KOTOR 1 HD
  Icon Pack was always installed; a player asked on Deadly Stream why it was
  mandatory. Now:
  - KMRP's patch has a third option, `hd-icons` (`tools/build_native_kpatch.py`),
    which a KOTOR Patch Manager with patch options shows; 0.7.1 installs it on;
  - Advanced Settings has a fifth row, *HD Item Icons* (`KmrpSettings.HdIcons`,
    saved as `hdIcons` only when off), and the installer writes the choice as
    `hd-icons` into `configs\kmrp.ini`;
  - with it off the module does not unpack the pack's files, so the game draws its
    own icons of the same names (`HdIcon`, `K1RuntimeAssets.cpp`). The pack's files
    are the common `.tpc` files named `ia_`, `ii_` and `iw_`: 351, and no other
    file, which `Test-NativeAssetsBank.py` now requires. No hook belongs to the
    option, and the bank is unchanged.

  Advanced Settings is laid out for five rows: its line of explanation shares the
  title's row, the two buttons are 60 high (were 76), and a row centres its two
  lines where it is shorter than before. Seen on the installer's window at
  3440x1440: every row shows its whole description. Two descriptions changed:
  Modern Driver Compatibility ("Fixes lighting, fog, reflections, soft shadows and
  grass on modern graphics cards.") and Controller Support, which now names rumble
  and the Xbox-style HUD.

  The portraits stay part of KMRP. **Not seen in the game with the option off**:
  the game's own 64-pixel icons are then drawn in KMRP's enlarged icon boxes.
- **macOS: the HD icon pack is an option, on by default** (2026-10-08, the maintainer, as on
  Windows the same day, after a player asked on Deadly Stream whether the bundled mods have to
  be installed). KMRP Installer's Advanced Settings has a fourth switch, **HD Icons** (by
  JackInTheBox), on unless turned off; `kmrp-mac.sh --no-hd-icons`; and `KMRP-macOS.kpatch`
  has the option `hd-icons` for KOTOR Patch Manager, recorded as `hd-icons=` in
  `configs/kmrp.ini`. The pack's 351 item icons are a group of their own in the module's bank
  (`make_kmrp_assets.py --hd-icons`), and with the option off the module leaves them out of
  the artwork folder it gives the game (`LinkArtwork`, `assets.cpp`): the game shows its own
  item icons, or the player's. Nothing else changes with it: the party portraits, KMRP's own
  artwork and the enlarged feat, power and skill icons stay. Seen on the Steam game at
  1512x982, the inventory and the equip screen: with the option on, the pack's icons (520
  bundled files given to the game); installed with `--no-hd-icons`, the game's own icons in
  the same slots (169 given). The switch was seen in the installer's Advanced Settings; it
  was not clicked, and KPM's own options dialog was not tried.

- **macOS: the download is about half the size** (2026-10-08, the maintainer, on hearing 217 MB
  against Windows' 140: "do it now"). KMRP's module carried every file of all 66 menu sets;
  Windows' has left out since 2026-10-05 what its module can make itself, and the Mac's now
  does the same, by the same rule: the blend helper compiled into the module
  (`macos/tools/kmrp-guiblend.c`) writes a size's layouts, badges, prompt manifest and HUD box
  from `gui-blend.bin`, for most listed sizes exactly as the build's set has them, so
  `make_kmrp_assets.py --helper` runs it for every set and stores a file only where the helper
  does not write it so (fonts, the files the blend makes differently, a set outside the blend).
  The module writes the bank's files, runs the helper, puts the bank's file back wherever the
  helper's differs, and holds every file against the set's index before the game sees the
  folder (`BuildSet`, `assets.cpp`; the bank is `KMAST002`). The bank went from 216,600,987 to
  104,605,483 bytes and the disk image from 217 MB to 114 MB. Checked: all 66 sets made through
  the module are the build's, byte for byte (`Test-MacAssets.py`, `KMRP_ALL_SETS=1`; its usual
  run now covers a set rebuilt in part, one rebuilt whole, the one stored whole and a blended
  size); on the Steam game 1512x982 was made at the first start (867 files by the module, 65
  of the bank's put back), 3024x1890 chosen in the game and kept at the next start, the menus
  as before. The first start at a size takes the helper's time once; the set is kept in the
  cache after that. Not measured: how long that first start takes compared with before.

- **macOS: the two patch files of KMRP's own are named for the Mac** (2026-10-08, the
  maintainer: "macos both kpatch files are macos specific"). `kmrp.kpatch` is now
  `KMRP-macOS.kpatch` (the patch's name in KOTOR Patch Manager: "KMRP for macOS") and
  `kmrp-controller.kpatch` is `KOTOR 1 Native Controller Mod + Xbox HUD (macOS).kpatch`
  (name: "KOTOR 1 Native Controller Mod + Xbox HUD (macOS)"). Why: Windows' files,
  `KMRP.kpatch` and `KOTOR 1 Native Controller Mod + Xbox HUD.kpatch`, are the same two
  patches for the other system, and neither system's files run on the other; the names now
  say which is which. The ids are unchanged, `kmrp` and `kmrp-controller`, so the installed
  modules (`patches/kmrp.dylib`, `patches/kmrp-controller.dylib`) and the option files
  (`configs/kmrp.ini`, `configs/kmrp-controller.ini`) keep their names, and an install made
  before is still recognised. `kmrp-mac.sh` removes a copy under an old name from KOTOR
  Patch Manager's patch folder when its manifest has KMRP's id (`OLD_KPATCH_FILES`), since
  KPM would otherwise list the patch twice; anyone else's file of that name is left. FTD's
  two files are unchanged. Changed: `macos/build.sh`, `macos/kmrp-mac.sh`,
  `macos/tools/make_kmrp_patch.py`. The entries below name the files as they were on their
  day. **Not tried:** the renamed files in KOTOR Patch Manager's window.

- **macOS: no resolution choice, exactly as on Windows** (2026-10-08, the maintainer: "make it
  exactly like on windows", after Windows' entry of 2026-10-07 below). KMRP Installer's step 3
  has no button and reads "Starts at W × H. The game lists every resolution the connected
  display supports." Removed, all of it one day old and never released: the checklist and its
  custom-size dialog (`installer-app/main.m`), `--resolutions` and `kmrp-resolutions.txt`
  (`kmrp-mac.sh`, which removes a list file left over), and in the module the reader of that
  file and the hook that added sizes to Aspyr's list (`KmrpDisplayModes`, `0x10001deca`). A
  size is now valid for the game's list only when the display reports a mode of it, in points
  or in pixels (`KmrpResolutionKnown`, Windows' `DisplayReports`): Aspyr's own 1280x720 and
  1344x756, listed until now on a display with no such mode, are gone from the list. The
  record of a size chosen in the list that is no mode of the display
  (`chosen-resolution.txt`, of 2026-10-07) went too: the game starts at the size in
  `swkotor.ini` when the display reports it and at the display's own size otherwise, which is
  Windows' rule. What the entries below say about the checklist describes that one day.
  One difference from Windows is left for KMRP 1.6: Windows makes the list each time the
  dialog opens, the Mac game once when it starts, so a display connected while the game runs
  is offered after a restart (`macos/README.md`, "Planned for KMRP 1.6").

- **macOS: the pad's badges and cues after the resolution is changed in the game**
  (2026-10-07, reported from play, 1512x982 to 3024x1964: Close's badge standing on its
  caption, Abilities' Close button and a party portrait left where the old size had them).
  Two causes. The controller patch finds where a control is in its layout file by loading it
  once more into a label it then frees, and KMRP's record of the panel's controls took that
  label for the tag's control: after a switch the real control was not moved, and whatever
  had the freed memory was. `KmrpPanelControl` now keeps a tag's control when a second,
  unfiled one is loaded from it. And a badge was placed from its caption's width once per
  rectangle and caption, so it kept the old size's font's width; the font's metrics are now
  part of what a badge's place depends on (`overlays::Signature`). A third cause showed when
  this was tried in the game, 1280x720 to 2688x1512 with the scripted pad: a badge's label made
  before the switch went on drawing its texture at the old size, unstretched, in the middle of
  its new rectangle, so the badge stood small on the caption; a label whose rectangle changes
  now takes its texture again (`overlays.cpp`). Seen afterwards on the Steam game: Graphics
  Options, the map, Options, Equip, Inventory, Character, Abilities, Messages and Quests after
  1512x982 to 1280x720 and after 1280x720 to 2688x1512, every badge beside its caption and
  round within a pixel, Close and the portraits in place.
- **macOS: a size ticked in KMRP Installer above the display's points is listed in the game**
  (2026-10-07; the checklist, `KmrpDisplayModes` and `-KMRPClick` were removed on 2026-10-08,
  above; found on the first run of the chosen list on the Steam game: 1700x1000 and
  1920x1080 ticked, logged as added, neither listed). The game keeps a mode only when it is no
  larger than the display in points and gives each a twin at the display's pixels, so every
  size it lists above the points is such a twin; `KmrpDisplayModes` now adds a larger size as
  the mode it is the twin of (1920x1080 as 960x540 at ratio 2), which the list's own filter
  keeps out, not being ticked. A size above the display's pixels is not listed, as the
  maintainer wants ("it should only show up if the screen can run it"). Seen on a 14" MacBook
  Pro: 1147x716 unticked and gone from the list; 1700x1000 and 1920x1080 listed; 3840x2160
  not; 1920x1080 chosen, the menus laid out for it, and kept at the next start. The installer's
  checklist was driven for this by a new scripted check, `-KMRPClick`, which presses Choose,
  clicks each row where it is drawn and presses Return (macOS gives a script neither clicks
  nor pictures of another app's window here).
- **macOS: the installer's checklist sorts sizes as the game lists them** (2026-10-07; the
  checklist and its scripted checks were removed on 2026-10-08, above). It
  asked only the display's points, so 1600x900 and 1920x1080 stood under "larger than this
  display" on a 14" MacBook Pro (1512x982 points, 3024x1964 pixels), where the game lists
  them. A size now fits when it is within the points or is the twin at the display's pixels
  of one that is, which is the game's rule; the third section is headed "Not on this display".
  Found by a scripted run of the custom-size dialog (`-KMRPType`: the size typed into its two
  fields, "Add This Size" pressed) with `-KMRPEnd cancel` and `reset`: a typed size is added
  ticked, 300x200 and 5000x900 are refused with their reasons, Cancel saves nothing, and
  "This display's sizes" drops the typed sizes and ticks the display's 23 again.
- **macOS: the game starts at the resolution last chosen in it again** (2026-10-07, the
  maintainer: "does the game save the new resolution? It should"). The game did save it
  (`Width`, `Height` in `swkotor.ini`), and KMRP gave it to the widescreen patch as
  `ForceWidth` and `ForceHeight` in what that patch read of the file; since KMRP builds on
  FTD's patch as a patch of its own (2026-10-04) that patch reads the file itself, and the
  game started at the display's size whatever had been chosen. KMRP's module now hands the
  size over through `K1Widescreen_SetTargetResolution` when it loads (`layouts_ini.cpp`). A
  size that is no mode of the display (the game's own 1280x720) is taken when it was chosen in
  the game's list, which `KmrpModeSwitch` records in
  `~/Library/Caches/KMRP/chosen-resolution.txt`, and fits the display (that record and the
  listing of such a size were removed on 2026-10-08, above; the hand-over through
  `K1Widescreen_SetTargetResolution` stays). Seen: 1280x720 and
  2688x1512 chosen, the game quit and started again at each, menus and badges as after the
  switch.
- **macOS: the installer refuses a running game only when it is the game it installs into**
  (`refuse_if_running`), not any copy of KOTOR running on the Mac: the regression suite's
  stand-in game could not be installed into while the real one was played.

- **macOS: the installer's step 3 is "Resolutions", as Windows'** (2026-10-07; the checklist,
  `--resolutions`, `kmrp-resolutions.txt` and `KmrpDisplayModes` described here were removed
  on 2026-10-08, above; the maintainer:
  "installer is still old ... it installs all display supported resolutions automatically and
  lets the user choose additional ones from a checklist"). It no longer asks for the one size
  to install for: KMRP's patch has every resolution's menus, the game starts at the size macOS
  is set to and offers every size the display does. "Choose" opens a checklist in three
  sections (this display, ticked; fits this display; larger than this display), with a size of
  the player's own. A larger size can be ticked too (the maintainer: "let a person choose it
  in case they connect to an external monitor"): the game keeps, for each display, the sizes
  that fit it, so such a size is listed on a display it fits and dropped on this one. Only when the player chose is anything
  written: `kmrp-mac.sh install --resolutions W1xH1,W2xH2,...` records the list as
  `kmrp-resolutions.txt` beside `KOTOR_Exe`, Windows' file and format. KMRP's module then
  accepts only the listed sizes for the game's Screen Resolution list, and adds a listed size
  the display does not offer to Aspyr's display modes with the game's own routine for its
  three extra sizes (`KmrpDisplayModes`, a detour at `0x10001deca`; the game makes a twin at
  the display's pixels for it, as for every mode). One limit: an unticked size among the
  game's own five (800x600, 1024x768, 1280x960, 1280x1024, 1600x1200) that the display offers
  stays in the list, since that check is the game's and the hook can only add to it.
  `Test-MacInstaller.py` covers the option, the file and its removal. **Not run in the game:**
  a list with an added size, or with a display size unticked.

- **macOS: controller support is a patch of its own, and works without KMRP** (2026-10-07,
  the maintainer: "macos kmrp needs to now ship latest ftd k1widescreen kpatch plus kmrp
  kpatch + native controller kpatch", and for the controller patch "also works without KMRP").
  As on Windows since 2026-10-05 (`docs/macos-two-patches-handoff.md`). KMRP for macOS is now
  four KotOR Patch Manager patches: FTD's Stray Bug Fixes and Widescreen Patch, `kmrp`, and
  `kmrp-controller` ("KOTOR 1 Native Controller Mod + Xbox HUD"; "… (macOS)" since
  2026-10-08, above), which requires nothing.
  - `kmrp` no longer holds the controller or SDL and has no `controller` option; its frame
    work has a hook of its own (`0x10049f63e`). 24 hooks.
  - `kmrp-controller` carries its own files (the game's layouts with the controller's cues,
    its badge art, the Controller Layout screen, SDL: 1,014 files, made by Windows' asset
    steps on the Mac game's layouts) and registers them with the game itself; beside KMRP it
    leaves the layouts to KMRP. 22 hooks, and two for the Xbox-style HUD.
  - A badge keeps its shape on any interface: where a button is not the shape its badge was
    made for, the badge is drawn on a label beside the caption (`overlays.cpp`, the port of
    Windows' badge overlays).
  - The store has badges, A, X and B (Windows' of 2026-10-06; the three buttons' places are
    from the Mac store screen's constructor).
  - The Xbox-style HUD, Windows' of 2026-10-05 (`xbox_hud.cpp`), **on by default on the Mac**
    (the maintainer, 2026-10-07: "this is standard with controller"; Windows' was off unless
    chosen until 2026-10-08, "The Xbox-style HUD is on by default", below): on unless `Style=PC` under `[Hud]` in `kmrp-controller.ini`, or the patch's
    `xbox-hud` option, says otherwise. The installer writes `Style=Xbox` in a new settings
    file and adds the `[Hud]` section to one that has none, leaving the rest as it is. Seen beside KMRP and on the
    unmodified game at 1512x982 with the scripted pad: the action box, the focused slot, the
    target's name, the map, the framed party, and the game's own HUD back on a key press.
    A fight, the pause notice and the speech box were not seen. Added the same evening and
    **not run in the game** (the maintainer tests these himself): the HUD's font on its four
    labels (`SetFont`, the two steps of `CSWGuiText::Load`), the party bars' textures told to
    clamp, a parked slot coming back as it was when parked (a personal slot stayed away and
    left a hole in the row's second place with no target), and the action box's empty line
    taken from the description's own line (it stood taller over an empty slot than over a
    named one).
  - The installer installs the controller patch while Controller Support is on, and records
    each patch's options in its own file (`configs/kmrp.ini`, `configs/kmrp-controller.ini`).
  Seen in the game with a scripted pad at 1512x982, the in-game menu's eight tabs in each:
  beside KMRP, beside FTD's two patches alone, and alone on the unmodified game. **Not seen:**
  a real pad, rumble, a fight, a conversation, the store, the badges after a change of
  resolution in the game (those were seen later the same day, once fixed: "the pad's badges
  and cues after the resolution is changed in the game", above). Ported the same evening and **not run in the game**: Windows' Level Up and
  Auto Level Up (the box stays on the button, the glyph on a label, the buttons wide enough
  for badge and caption; `overlays.cpp`, `ShowBacked`), and its placing of the added cues from
  live controls (`cues.cpp`: the sub-tab cue 1.2 times its size, the party cue from the live
  portraits, LT and RT sized and placed from the live tab). `macos/README.md`, section 7a.

- **macOS: the Windows work of 2026-10-05 and 06 taken over** (2026-10-07; the branch
  `kmrp-two-patches`, `docs/macos-two-patches-handoff.md`): the badges made for the area a
  button's border fills, with a second texture for the focused border, which the Mac's
  controller now asks for (`prompts.cpp`; the Mac draws a border's fill as Windows does,
  `CSWGuiBorder::Draw` `0x1004A1E40`); the fonts' `spacingR 0`; the four pictures added to the
  glyph pack; the installer's wording for a game KotOR Patch Manager manages. The measured
  list-row offsets did not change with the rebuilt sets (`build.sh`'s check). From Windows'
  version of the list rows, the store's and the workbench's rows are set in from both borders
  by `3.5 * scale` (`kRowGap`); the Mac keeps its own inset for a chart row, which was counted
  in the game at 7 and 7. **Open, as on Windows:** `LBL_ARROW_MARGIN` in the Mac sets'
  `mipc210x7.gui` is not scaled either (1, 88, 1122, 342 at 1512x982); which HUD file the Mac
  loads at each size was not determined.

- **The Xbox-style HUD is on by default** (2026-10-08, at the maintainer's request;
  the controller patch). It was an option, off by default, since 2026-10-05. It is
  shown only while the pad is in use, as before; with mouse and keyboard the game's
  own HUD is shown. Changed: the module's fallback when `kmrp-controller.ini` has no
  `Style` under `[Hud]` (`Enabled`, `K1XboxHud.cpp`: `Xbox`, was `PC`), the settings
  file the module writes when there is none (`K1ControllerStandalone.cpp`), the
  settings file the installer writes (`ControllerOperations.DefaultSettings`, which
  had no `[Hud]` section), and the `xbox-hud` option's default in the patch's
  manifest (`tools/build_controller_kpatch.py`). To turn it off: `Style=PC`, or the
  option in a KOTOR Patch Manager that offers options. A settings file already
  beside the game is never rewritten, so one the module wrote before this day
  holds `Style=PC` and keeps the game's own HUD until the line is changed or the
  file deleted. **Not seen in the game with the new default**; the code path is the
  one `Style=Xbox` took, last seen on 2026-10-06.

- **Documentation brought up to the two patches and put in order for release**
  (2026-10-08). Every tracked document outside the macOS ones was read against the
  code and corrected where it described an earlier design as current (the patched
  executable, the four-patch edition, one patch with a controller option, the
  resolution checklist); the macOS documents were left as they are, at the
  maintainer's request.
  - New: [`docs/features.md`](docs/features.md), for players, everything KMRP changes
    compared with the unmodified game in plain words; and
    [`docs/features-technical.md`](docs/features-technical.md), the same list with
    the mechanism, the patch, the source and the reference document of each, and
    what has not been seen in the game.
  - `docs/README.md` is grouped by subject. Five records that describe nothing in
    the current build moved to `docs/history/`: `kpatch-runtime-design.md`,
    `controller-handover-plan.md`, `v1.5-development-validation.md`,
    `phase-0-plan.md` and `technical-reconstruction/`.
  - `README.md`: the install section is rewritten as steps, short subsections and a
    table of what the installer touches. Its dated asides about earlier builds were
    taken out; this file holds that history.
  - **Wrong and shipped to players until this day:** `KPM-PATCHES-README.txt`, which
    the installer writes beside the `.kpatch` files, still described one patch with
    three options, controller support among them, and did not name the controller
    patch. Rewritten for the two patches.
  - Corrected along the way: the README linked the release tag `v2.10.0` (the
    release is `v1.0.0`); the build needs the game's 84 layout files in
    `build-inputs\vanilla-gui` since the installer carries the controller patch, where
    five documents named the texture pack as the only game-derived input;
    docstrings and comments that still called controller support an option of
    KMRP's patch or a patch it requires (`tools/build_native_kpatch.py`,
    `tools/build_controller_kpatch.py`, `build_kmrp.ps1`, `KpmEdition.cs`,
    `KmrpOptions.h`, two tests).
  - Run on the build of this day: `Test-KpatchSource.py`, `Test-InstallerPatch.ps1`,
    `Test-ReinstallOverOlderBuild.ps1` and the link check.

- **No resolution choice: the game lists what the connected display supports**
  (2026-10-07, at the maintainer's request; KMRP's patch and the installer). Since
  2026-10-04 step 3 of the installer had a "Choose" button: a checklist to hide
  sizes of the display and to add others, custom ones too, written beside the game
  as `kmrp-resolutions.txt`; a chosen size the display did not report was added to
  the game's list and run in a borderless window. The maintainer wanted the PC moved
  to a 4K television to offer that television's sizes with nothing to set up, and
  then no choice at all ("not have any choice in the resolution"). Now:
  - the game's Screen Resolution list is what the connected display reports, made
    from the display's modes each time the dialog opens, repeats removed as before;
    KMRP's patch has a layout for each, built or blended;
  - the installer's step 3 has no button. It reads "Starts at W × H. The game lists
    every resolution the connected display supports.";
  - nothing is written for it: no `kmrp-resolutions.txt`, and `resolutionsOff` and
    `resolutionsExtra` in KMRP's settings are no longer read or saved. A list file
    of an earlier install is removed when that install is replaced or restored,
    and the module does not read one.

  Removed: in the module (`K1RuntimeResolution.cpp`, `K1NativeJoystick.cpp`) the
  reading of the list, the added modes past the display's own, the hook on the
  game's `ChangeDisplaySettingsA` slot (`0x0073D3E8`), the centring of the game's
  windows at an added size and the cursor confinement for that window; in the
  installer (`KmrpPatcher.cs`, about 650 lines) `ResolutionsDialog`,
  `CustomSizeDialog` and the selection model. `Test-InstallerPatch.ps1`, Case 3, now
  requires that a choice left in the settings writes no list.
  - *The game starts at the display's own size when it has no mode of
    `swkotor.ini`'s size.* `swkotor.ini` holds the size of the display the installer
    was run on. Measured that day with 3000x1300 in the file on a 3440x1440 display:
    KMRP's answer to the game's `IsValidResolution` said yes to every size it has a
    layout for, the game kept 3000x1300 as its size, the engine took the largest
    mode that fits inside it (`CAurInternal::GetValidMode`, `0x0044D6E0`:
    1920x1200), and the menu was drawn for 3000x1300 on a 1920x1200 screen,
    unreadable. Now a size is valid only if the display reports a mode of it
    (`DisplayReports`), and the game's two 800x600 fallbacks (`0x005F0FB2` in
    `ReadVideoModeSettings`, `0x005F5B84` in `ReadAndSetVideoMode`) are written
    again when the module loads as the desktop's size (`KmrpStartAtDisplaySize`,
    `K1RuntimeResolution.cpp`). Run again the same way: the game came up at
    3440x1440 with its menu drawn for that size, and `swkotor.ini` still held
    3000x1300, which is used again once a display reports it. (A first attempt
    wrote only the second fallback and changed nothing: the size was already
    accepted before it.)

  The installer's window was looked at on a clean fixture: step 3 has no button and
  its line fits. **Not seen:** the game on a second display (no 4K television was
  connected); the start on a display lacking the file's size was tested by putting
  a size this display lacks into the file.
- **Two checks brought up to the two patches, and the build of 2026-10-06**
  (2026-10-06). `tools/check_kpm_overlaps.py` took KMRP's hook sites from the four
  patches retired on 2026-10-04, the controller's among them, and so reported the
  controller patch as overlapping KMRP at six sites KMRP no longer hooks; it now
  takes them from the patch KMRP ships (`build_native_kpatch.all_hooks`). Run on
  KOTOR Patch Manager 0.7.1's patches with the controller patch among them: five
  overlaps, all declared conflicts (KPM's 4 GB, grass, texture and save-game
  patches and Better Movie Playback, at KMRP's movie site `0x00404D06`), none
  undeclared; the controller patch only neighbours KMRP, at the two pairs of
  adjacent sites. `Test-ReinstallOverOlderBuild.ps1`, Case 2, hashed
  `kmrp-kpm.dat`, which the installer has not written since 2026-10-04, and
  stopped there; it now hashes the patches' modules, and all five cases pass (40
  checks, over the last standalone installer). Also run on this build:
  `Test-KpatchSource.py`, `Test-ControllerKpatch.py` (on a `dist\controller`
  package rebuilt from the same module, `1EA6A0D0...`, the file inside the
  installer), `Test-ControllerPromptAssets.py` (66 archives, 135 targets),
  `Test-InstallerPatch.ps1` (43 checks) and the link check. The installer is
  146,874,368 bytes, SHA-256 `C5BDE472...EBF05FFC`, holding `KMRP.kpatch`
  `4B0E818E...` (27 hooks) and the controller patch (34). Started once in a scratch
  copy at 3440x1440 with both patches, no input: both modules loaded and the game
  ran. Installed in the maintainer's Steam game by the installer, not started
  there. **Not seen in play on this build:** the store's row gap and badges and
  the chart rows.
- **A list's rows stand as far from their box's left border as from its right**
  (2026-10-06, KMRP's patch; the Mac's work of 2026-10-04, brought to Windows at the
  maintainer's request). A list's box is drawn by its panel's artwork, not by the
  list, and the rows' rectangle the layout gives is not centred in it; a row's own
  artwork also begins further inside its rectangle on one side than on the other.
  Counted before this, the inventory at about 3440x1440 in a window: 19 dark columns
  between the box's left border and the icons, 12 between the buttons and the right
  border. Now a row is handed a rectangle that begins further left, by two numbers
  added together, and ends where it did:
  - where the layout puts the rows in the box, from `K1ListRows.inc`: a copy of the
    Mac's measured table (`macos/patches/kmrp-assets/list_rows.inc` on the branch
    `macos-standalone-kpatch`), ten lists in each of the 66 menu sets. The Mac's
    measuring tool run on the Windows build's sets gives the same 66 rows. A size
    with no set takes the sets nearest in shape, then in height;
  - where a row's artwork begins inside its rectangle, by the row's kind
    (`RowInset`): an item, a skill, a row of the powers' or feats' chart, a store
    item, a workbench item, a script.

  Where the box reaches further right than the rows (the store, the workbench) the
  list is made wider instead. Three detours in `CSWGuiListBox::OrganizeControls`,
  where it hands a row its rectangle (`0x0041B4BF`, `0x0041B540`, `0x0041B59F`;
  `KmrpListRowK1` in `K1RuntimeLayout.cpp`); KMRP's patch has 27 hooks with them.
  A list also takes the new size's `PADDING` and scrollbar width when the
  resolution is changed in the game, which it did not before.

  Counted at 3440x1440 fullscreen, on screenshots of the maintainer's run, dark
  columns left and right of the rows: the inventory 7 and 7, the journal 5 and 6,
  the store 0 and 1, the powers' chart 11 and 7. Two things were changed after that
  count, and neither has been seen yet:
  - *The chart's rows.* The Mac's number for them (1.47 pixels to the right for each
    720 lines) is wrong here: the game puts a chart row's first picture at its
    rectangle's left and its third at the right
    (`CSWGuiSkillFlow::SetExtent`, `0x006CCE30`), so the number is 0.
  - *The store's rows* stood against both borders of their box, which the
    maintainer asked to change on seeing a merchant. They are set in from both
    sides by 3.5 pixels for each 720 lines, the 7 the inventory's rows keep at that
    size (`kRowGap`). The workbench's rows get the same, because the artwork draws
    their box alike; the workbench has not been seen on either platform.

  Not counted: a skill's row, a script's row and Quest Items (no screenshot of
  them), and every other size. Not seen in the game on either platform: the
  workbench, character creation's feats, the level-up's powers. Not brought over:
  the Mac's later fix for the abilities' row height after a resolution change (its
  commit `3e0cc2b`). `Test-KpatchSource.py` compares `K1ListRows.inc` with the Mac's
  file when both are in the tree. Details:
  [`reverse-engineering/listbox-geometry.md`](reverse-engineering/listbox-geometry.md),
  "Rows centred in their box".
- **The store shows its controller buttons** (2026-10-06, the controller patch). It
  had no badge at all, which the maintainer saw at a merchant. Now A stands on Buy
  or Sell, X on Show Sell List or Show Buy List, and B on Close: what the screen's
  own dispatcher does with the pad whatever holds focus
  (`CSWGuiStore::HandleInputEvent`, `0x006C2190`: B closes it, X swaps the two
  lists; A buys or sells the row in focus, the event the first button's own click
  raises). At a shop that only buys or only sells the game does not draw the X
  button (`InitializeStoreType`, `0x006C1B50`), and its badge is not drawn either.
  `K1_STORE_PROMPTS` in `vendor/K1XboxControls.cpp` (the buttons at `0x20A8`,
  `0x1EE4` and `0x1D20` of the panel, from its constructor at `0x006C1C00`); three
  targets in `tools/build_controller_prompt_textures.py` (`kmrpa_storebuy`,
  `kmrpx_storelist`, `kmrpb_storeback`), each placed against the wider of its two
  captions; `K1ControllerBadgeShapes.inc` now has 133 rows. The same three are
  built into KMRP's menu sets, which no longer use them. Not seen in the game yet.

- **The controller patch's badges and cues on any layout** (2026-10-06). Beside
  KMRP at 3440x1440 the maintainer saw four things: the X of Inventory's "Show ..."
  button an oval, the party cue against the left portrait, an A beside Equip's empty
  button, and the A of an Options row far from its caption. All four were the
  standalone controller patch's own placement on a layout that is not the game's,
  and none was in KMRP before the two patches were split (its module then drew
  badges fitted to its own layouts). The maintainer's direction: the controller
  patch scales itself to whatever interface is loaded, the game's, a widescreen
  patch's or KMRP's, and takes nothing from another patch. Four changes, all in the
  controller patch (`vendor/K1XboxControls.cpp`, `K1NativeJoystick.cpp`):
  - a badge with one texture per caption (`kmrpx_invnew0` to `5`) finds its row in
    `K1ControllerBadgeShapes.inc`, so the shape guard covers it;
  - a caption's width is the sum `Draw` makes from its font, not a search with the
    line breaker, which KMRP's patch changes (`MeasureK1CaptionByFont`);
  - a badge on a label of its own is drawn only while its button is, and is placed
    again when the caption or the button's rectangle changes
    (`SyncK1BadgeOverlays`);
  - the party cue is placed from the live portraits: an eighth of its size from the
    one on its left, or in the middle of a narrower gap.
  Seen in the scratch copies, pad driven: beside KMRP at 3440x1440 the main menu,
  Options, Inventory, Equip with a slot and with an item chosen, Character,
  Abilities and Map; the controller patch alone on the unchanged game, the main
  menu, Options, Inventory and Equip. `Test-ControllerKpatch.py` passes. Not run:
  any other size, a fight. Later that night, pad driven beside Scaled Kotor 1.3.1 at
  3440x1440: the main menu, character generation, Options, Inventory, Equip with a
  slot and with an item chosen, Abilities and Map, badges round and beside their
  captions, the party cue after the second portrait.
- **Level Up and Auto Level Up have a badge that can be read, and room for it**
  (2026-10-06, the controller patch). Their badge was the button's own box with the
  glyph on it, and the two buttons have a 16-unit border with corner art, so the
  box was stretched over a strip 8 and 20 units tall: in the scratch copy of the
  unchanged game at 1280x960, the first time the Character screen was seen with a
  level to take, the A was a dot and the Y a smear over "Auto". Now the box stays
  on the button and the glyph is drawn from a plain badge of the same letter on a
  label of its own, at the size the Close badge has. The maintainer then set how it
  stands, looking at four builds: the buttons are made wide enough for the badge
  and the caption, both to the wider of the two needs, growing about their own
  middles; a caption keeps the number of lines its layout gives it ("Auto / Level
  Up" stays two); the badge stands at the button's left end with the caption
  centred in the rest; three quarters of the badge's height at each end and a third
  between badge and caption. Every length is a share of the button's height or a
  measure of the caption in its own font, taken in the running game, and the
  buttons get their own rectangles back when the badge goes. Seen by the maintainer
  at 1280x960 in the unchanged game; `vendor/K1XboxControls.cpp`,
  `ShowK1BackedBadge`. Not seen: beside KMRP, whose buttons are larger, and the
  mouse taking the buttons back.
- **The Xbox-style HUD shows that the game is paused, and marks its target as the
  Xbox does** (2026-10-06, the controller patch, `K1XboxHud.cpp`). Three things the
  maintainer saw beside KMRP at 3440x1440:
  - *A paused game said nothing.* The game places its pause notice under the
    Equipment button of the PC's row of menu buttons
    (`CSWGuiMainInterface::SetupPauseGuiExtent`, `0x00688DB0`); this HUD parks that
    row, and the notice went with it. It now stands left of the minimap, as on the
    Xbox, and reads on one line "PAUSED. PRESS [the right trigger] TO CONTINUE",
    the trigger drawn for the pad in use (Xelu's `360_RT_ALT` and `PS5_R2_Light`,
    which the maintainer added to the pack for it, and the pack's Switch and Steam
    Deck triggers), made the way the combat-mode message is: two labels with the
    picture between them, every length from the font's line height. An enemy or a
    mine sighted reads the same way. English only: another language keeps the
    game's own lines. With the mouse or keyboard the box is the game's again,
    exactly: read from the running game after a pause on the pad, its box was 540
    wide with both labels at 27 and 490 wide, the reason 32 tall at 15, the second
    line 64 tall at 49 and the box 118 tall, which are `pause.gui`'s numbers for
    3440x1440 and what the game itself then made of them on its next pause.
  - *A target in the lower half of the screen had an arrow on its head and no
    circle.* The game draws the circle only inside `LBL_ARROW_MARGIN` and an arrow
    on that rectangle's edge outside it (`UpdateIndicator`, `0x0068A310`), and in
    KMRP's HUD for 3440x1440 (`mipc210x7.gui`) the rectangle is 3, 129, 2554, 501.
    While this HUD is up the rectangle is the screen between the target's name frame
    and the action box, read from both as they stand.
  - *The circle was a dot.* The game sizes it 16 to 64 pixels by distance whatever
    the screen, the Xbox's sizes on 480 lines. With this HUD it is scaled by the
    screen's height over 480, about its middle.
  The maintainer saw all three working at 3440x1440. **Not fixed, and KMRP's own:**
  the same rectangle in `assets/override-3440x1440/mipc210x7.gui` hides the circle
  for a target below 630 or right of 2557 with the PC's HUD too.
- **Text no longer runs over the right edge of its box** (2026-10-05). KMRP's
  fonts carried `spacingR 0.005`, half a pixel, as a margin for the engine's line
  breaker. The engine draws that value after every glyph (`0x0045AF6F`), and its
  line breaker adds it before truncating each glyph to a whole pixel
  (`0x0045A552`), where it vanishes: KMRP's glyphs are whole pixels wide since the
  sets are baked per resolution. So every line was drawn about 3% wider than it
  had been measured. The maintainer saw speech lines cut off at the right of the
  speech box at 1920x1080, with the game's own HUD and the Xbox-style one. In the
  scratch copy the same line, stored as 763 px, drew 786 px with the value and
  762 px with it set to 0 in memory. The font sets now carry `spacingR 0`, as the
  game's own fonts do (`LETTER_SPACING_PX` in
  `tools/prepare_universal_resources.py`); `reverse-engineering/font-atlases.md`
  said the renderer did not read the value and is corrected. All text is drawn
  that much narrower than in 1.4. Not yet seen in play from a built package.
- **A slot's picture sits in the middle of its box** (2026-10-05, the Xbox-style
  HUD). The slot box is not in the middle of its texture: it is two and a half of
  the texture's 64 pixels higher and half a pixel left. The module centred a slot's
  picture and arrows on the frame's rectangle, so in the large frame of the selected
  slot the picture sat five screen pixels low at 1280x960, and the maintainer saw
  the speech icon off centre. The picture of every slot, and the selected slot's
  arrows, are now centred on the box the frame draws (`OnBox` in `K1XboxHud.cpp`,
  from `SLOT_BOX_CENTRE` in `tools/build_xbox_hud_art.py`). Seen at 1280x960 with
  the first and the second slot selected (package SHA-256 `93000490...8EA6F009`);
  `Test-ControllerKpatch.py` passes. Not run: any other size, a fight.
- **KMRP and the controller patch are two patches, each working without the other**
  (2026-10-05, on the branch `kmrp-two-patches`). The maintainer decided that day that
  KMRP ships `KMRP.kpatch` and the standalone controller patch ("KOTOR 1 Native
  Controller Mod + Xbox HUD", id `kmrp-controller`) and has no controller of its own,
  and then that neither may need the other: the controller patch can be added to a
  game that has KMRP, or taken away, in the installer or in KOTOR Patch Manager.
  - *The patches.* `KMRP.kpatch` has 24 hooks, no controller group, no `controller`
    option and requires nothing; its options are `map-notes` and `debug-logs`
    (`tools/build_native_kpatch.py`, `K1RuntimeEngine.cpp`). KOTOR Patch Manager
    allows one patch per address, and both patches work in the GUI frame, the movie
    frame and the resource lookup, so each has sites of its own there:

    | | The controller patch | KMRP |
    | --- | --- | --- |
    | GUI frame | `0x0040CE70` | `0x0040CE76`, the next instruction (`8B 85 8C 00 00 00`, EBP the GUI manager): `KmrpCoreGuiWorkK1` |
    | Movie frame | `0x00404D96` | `0x00404D06`, earlier in the same loop, once per frame (`8B 56 48 50 8B 46 4C`, ESI the movie player): `KmrpCoreMovieWorkK1` |
    | Resource lookup | `0x00407235` | `0x00407230` |

    KMRP's two do its share of each frame: the resolution sampled, the cursor kept to
    the picture and the status summary laid out; the movie window centred, tracked
    and given its bars (`K1NativeJoystick.cpp`). The controller patch does not list
    `kmrp` as a conflict; beside KMRP it leaves the cursor to KMRP and deletes its
    own copies of the game's layouts from its temporary folder, so that KMRP's scaled
    ones are used (`tools/build_controller_kpatch.py`, `K1ControllerStandalone.cpp`).
    (For some hours that day the controller patch held KMRP's two frame sites and
    called into KMRP's module, and KMRP required it.)
  - *The installer* installs both while Controller Support is on in Advanced
    Settings, the default (`src/patcher/KpmEdition.cs`): both modules under
    `patches\`, KMRP's first; both patches' hooks in `patch_config.toml`;
    `configs\kmrp.ini` and `configs\kmrp-controller.ini`, the second with
    `debug-logs` only, so that the player's own `Style` under `[Hud]` in
    `kmrp-controller.ini` still decides the Xbox-style HUD; both `.kpatch` files in
    KOTOR Patch Manager's patch folder; and Restore Original removes all of it. With
    Controller Support off, the controller patch is neither installed nor delivered:
    KMRP's patch is the same either way. `build_kmrp.ps1` builds the controller
    patch and embeds it and its hooks (`tools/build_controller_kpatch.py
    --config-dir`). The installer is 146,088,960 bytes with both inside (SHA-256
    `CB53B901...64D5C3D0`), ten megabytes more.
  - *Run.* `Test-InstallerPatch.ps1` (on: both patches in the config in order, 24 + 34
    hooks, both modules the ones inside their `.kpatch` files, both files delivered;
    off: KMRP alone with the same 24 hooks, one module, nothing of the controller
    patch; the folder as it was after a restore), `Test-KpatchSource.py` and
    `Test-ControllerKpatch.py` pass, each updated for this. The two patches of that
    build, installed by KOTOR Patch Manager 0.7.1's launcher into a scratch copy at
    1920x1080, reached the main menu.
  - **Not done, not run.** KMRP's movie hook is at a new place in the movie loop and
    **no movie has been watched with it**: that a movie is centred, has its bars and
    can be skipped is unverified, with either patch alone or both. Not started: KMRP
    alone, the controller patch alone on this build, a save, the HUD. The installer
    itself was not run on a game outside its test fixture. KMRP's bank still carries
    its per-resolution badge textures under the controller patch's names (which set
    wins is not established). Modern Driver Compatibility is still the installer's
    loose files, not an option of the patch. `Test-ReinstallOverOlderBuild.ps1` and
    `tools/check_kpm_overlaps.py` were not run or updated; `docs/kpm-edition.md`,
    `docs/controller-standalone.md` and the README still describe one patch with a
    controller option. Not run: a fight, any other resolution, the GOG and Steam
    executables.
- **The Xbox-style HUD's frames are drawn, and its portraits are framed alike**
  (2026-10-05, the standalone controller patch). The HUD was dressed in the game's
  own HUD textures, 16 to 256 pixels across and stretched over a modern screen:
  soft lines, stair-stepped curves. The maintainer asked for a crisp HUD, looked at
  upscaled versions (bilinear, Lanczos, a pixel-art scaler, Real-ESRGAN and six
  community models) and at a hand-modelled speech icon, and chose: every icon stays
  the game's own, and the frames are redrawn.
  - *Seventeen frames, as geometry.* The slot box in blue and yellow, the slot
    arrows in both, the minimap's frame, the portrait's frame, the vitality, poison
    and Force bars with their two empty forms, the description box's two ends, the
    target's name bar for a friend and for an enemy, the combat queue's frame and
    the curve beside the portraits. Each of the game's textures was measured row by
    row and is described as lines, arcs and polygons in its own pixel units and
    colours, then rendered at four times its size
    (`tools/build_xbox_hud_art.py`, new). Nothing is read from the game at build
    time and no game art is in the patch. They have names of their own, `kmrx_*`,
    so the game's textures are untouched for the PC HUD and for other mods; the
    table and the module ask for the new names (`tools/build_xbox_hud.py`,
    `K1XboxHud.cpp`). The package grew by 46 KB.
  - *Each texture carries `clamp 3`* (a `.txi` beside it). The engine repeats a
    texture past its edge and makes smaller copies of a TGA; in those a frame's
    last row was mixed with its first, and the description box showed a dark seam
    where its two ends meet. With the edge rows whole, the one-pixel overlap of the
    box's two halves (`SEAM_OVERLAP`) showed as a dark line instead, so it is 0 now.
  - *The bars keep their outline.* The empty bar was a bare half-opaque shape and
    the filling carried the black outline, so a wounded character's bar lost its
    outline from the top down. The empty bar has the outline now. The second
    drawing of a bar's outer edge beside itself, added earlier that day because the
    game's art has that edge cut by its texture's side, is removed at the
    maintainer's request: the drawn arc is half a pixel further in and its outline
    is whole.
  - *The three portraits are framed alike.* The Xbox layout puts each portrait a
    fraction of a unit off its frame's panel, differently for each: one showed a
    black strip under it, one beside it, the leader's none. The module now puts
    each frame around its portrait in screen pixels (`FramePortraits`): the
    portrait's top and bottom edges fall in the middle of the frame's blue lines,
    which are three pixels thick in the drawing for that; at each side a black
    hairline stands between the picture and the lens, drawn from the frame's
    outline at the top to its outline at the bottom, and the picture is kept one
    whole pixel clear of each lens, giving up a pixel or two in width and height.
    The bars are placed the leader's way on all three; the layout has the
    companions' wider for their height and further in, and their ends lay on the
    picture's corners.
  - Seen in a scratch copy of the CD 1.03 game at 1280x960 in a window, the patch
    alone, a save with a friendly creature targeted and two companions, one of
    them and the leader wounded (package SHA-256 `A1D5A6D2...59786F8F`,
    10,027,574 bytes, 34 hooks). `testing/regression/Test-ControllerKpatch.py`
    passes and now checks that the bank holds exactly the seventeen drawings, each
    with its `.txi`. **Not run:** a hostile target (the red name bar), a fight (the
    queue's frame, the combat strip), a poisoned character, an empty Force bar, any
    other screen size, fullscreen, beside Scaled Kotor or another patch, the swap to
    the game's own HUD and back, and the GOG and Steam executables.
    [`docs/controller-xbox-hud.md`](docs/controller-xbox-hud.md), "Drawn frames".
- **KMRP's patch is half the size: 129 MB instead of 249 MB** (2026-10-05). The
  patch's module carried every file of every
  resolution's set, 62,898 files for 66 sizes. It also carries the blend helper
  (`KmrpGuiBlend`, `macos/tools/kmrp-guiblend.c`), which writes a size's layouts,
  badges, prompt manifest and HUD box from the blend table, and for most listed
  sizes what the helper writes is the build's own set, byte for byte. So the build
  now runs that helper for every set, compiled with the module's own flags, and
  stores a file only if the helper does not write it exactly: the fonts, 1280x1080
  (outside the blend), and the 32 to 329 files per set that the blend makes
  differently at 20 sizes. 56,349 files are left to the module; the bank is
  128,804,860 bytes instead of 248,545,368 (`tools/build_native_assets.py`, format
  `KNAST002`), `KMRP.kpatch` 129,287,315 bytes instead of 249,026,195, and the
  installer 136,111,616 bytes instead of 255,850,496 (130 MB for 244 MB; it was
  196 MB before the focused badge textures).
  - *The result is unchanged.* A set's index still names every file with its
    SHA-256. The module writes the files it has, runs the helper, puts stored files
    back over the helper's, and holds every file against the index; a difference is
    reported in `kmrp-kpm.log` and the blend's file is used
    (`K1RuntimeAssets.cpp`, `KmrpRuntimeAssetsDimensions`). Compared in a scratch
    install against the module of the build pushed the same day, every file of the
    module's folder hashed: identical at 1920x1080 (rebuilt whole), 1360x768 and
    1344x840 (rebuilt in part), 1280x1080 (stored whole) and the unlisted 1700x1000.
    Installed by the rebuilt installer and looked at: 1360x768 in a window and
    3440x1440 fullscreen, where the 953 files of the set also hash to the build's
    archive.
  - *Starting the game takes as long as before.* Measured on this PC, 1920x1080:
    6.5 s to produce the interface files, of which the helper 1.3 s; a size with
    every file stored took 5.9 s. Two savings in the same change pay for the
    helper: a decoded object is no longer hashed a second time before it is
    written, and after the helper only the set's files are read back, not the
    300 MB of common files. Most of the time is the creation of about 2,100 files,
    which this change does not touch.
  - `testing/regression/Test-NativeAssetsBank.py` (new) checks the index against
    the archives, that nothing the module cannot make is missing, and that an
    independently built helper makes every left-out file exactly (all 56,349, with
    `--all`). It, `Test-KpatchSource.py` and `Test-InstallerPatch.ps1` pass on the
    rebuilt installer (SHA-256 `928A35A8...0CE3E8`). `Test-GuiBlendHelper.py` and
    `Test-ControllerPromptAssets.py` were not run again: the resources and the
    helper are the pushed build's, unchanged.
  - **Stronger compression is a build switch, and off.** With
    `tools\build_native_assets.py --lzms` the bank is LZMS instead of
    XPRESS-Huffman: 94,534,820 bytes instead of 128,804,860, the same files in the
    scratch install at 1920x1080, and 9.0 s instead of 6.5 s to produce them at
    every start of the game on this PC (two runs each). 34 MB of download against
    2.5 s per start is the maintainer's trade to make; the module reads either
    bank.
- **LT and RT beside the menu's tab strip are arrows in the game's style** (2026-10-05,
  the standalone controller patch). In place of the controller family's trigger
  pictures: a triangle with rounded corners pointing along the strip, the trigger's
  name in its wide end (LT and RT, L2 and R2, ZL and ZR by family), in the strip's own
  colours (the dark fill of a tab's box, the frame and glow in the blue of the tabs'
  icons, sampled from a screenshot; it was a lighter body in a brighter frame for one
  commit), drawn by `tools/build_tab_arrows.py` with no one's art and no font (the
  letters are strokes). The maintainer chose the look from four prototypes
  and set the rest in the running game: the arrow's flat side is as tall as a tab's
  box without its lip and level with it, and the arrow is as far from the strip as
  the tabs are from each other. The module computes all three from the live tab
  beside each cue, so they hold at any size. Measured in the unchanged game at
  1280x960: 12 px between two tabs and 12 px from each arrow to its tab, the flat
  side on the box's rows; seen the same with Scaled Kotor at 3440x1440, where the
  eight tabs, the HUD, and the swap to the mouse and back to the pad were also run.
  [docs/controller-standalone.md](docs/controller-standalone.md), "Beside a patch
  that rescales the interface".
- **The standalone controller patch's prompts follow another patch's scaling, and a
  glyph never changes shape** (2026-10-05). Beside Scaled Kotor at 3440x1440 the
  maintainer found the LT, RT, sub-tab and party cues small in a corner, the badges on
  reshaped buttons oval, and badges far from their captions. Now, in this patch only:
  - a cue (LT, RT, the sub-tab cue, the party cue) is put where its layout file puts
    it relative to the control it was placed beside, as that control is now, and
    scaled by one factor;
  - a badge on a button whose shape is no longer the one the badge was made for, in
    either its normal or its focused state, is drawn on a label of the made-for shape
    instead of stretched over the button
    (`K1ControllerBadgeShapes.inc`, 130 badges, written by
    `tools/build_controller_assets.py --badge-shapes`);
  - that label stands beside the caption as it is on screen, a quarter of the
    button's height from the text, inside the button, and on the caption's line: a
    resized button whose caption is no longer on its middle line (the Map screen's
    two rows, three times as tall with their text still at the top) has its badge
    moved to a label for that reason alone, and its caption brought to the button's
    middle line with the badge while the badge is shown;
  - the sub-tab cue is 1.2 times its size and the party cue sits nearer the portrait,
    on the portraits' middle line.
  In the unchanged game a badge is on its button as before. Seen by the maintainer on
  the CD 1.03 executable with Scaled Kotor 1.3.1 at 3440x1440: the in-game menu's
  tab strip, Abilities, Options, Gameplay and Graphics Options, the resolution
  pop-up, character generation. Not run: the unchanged game since these changes
  (the regression test passes), the other screens, other sizes.
  [docs/controller-standalone.md](docs/controller-standalone.md), "Beside a patch
  that rescales the interface".
- **The standalone controller patch is now "KOTOR 1 Native Controller Mod + Xbox HUD"** (2026-10-05).
  The file is `KOTOR 1 Native Controller Mod + Xbox HUD.kpatch` and KOTOR Patch Manager
  lists it under that name; it was "KMRP Controller". Its id (`kmrp-controller`), its
  settings file and its log keep their names.
- **The standalone controller patch installs beside Scaled Kotor, and the Xbox-style
  HUD works with it at 1920x1080 and 3440x1440** (2026-10-05).
  KOTOR Patch Manager refused the pair: both hooked the entry of
  `CSWGuiPanel::StopLoadFromLayout` (`0x0040B8F0`). The standalone patch now reaches
  the same two moments from sites of its own, the entry of `CRes::Release`
  (`0x00409B80`, acting on one caller only) and `0x0040CFAB` in the panel's
  destructor; 34 hooks. KMRP's own patch is unchanged. With Scaled Kotor 1.3.1 at
  1920x1080 the Xbox HUD lays out as at the game's own sizes; the minimap's frame,
  which Scaled Kotor moves back every frame, is drawn by the module around the map
  when that happens. Also in the Xbox-style HUD:
  - the PC HUD's menu buttons keep their dark backing after a swap (the module
    draws with that label and had not put its art back);
  - the party's bars have their whole outer outline and no faint ticks at their
    ends: the module draws them and sets their textures to clamp at the edge;
  - the party's group is 85% of the Xbox layout's size.
  - the party's group is drawn with each bar's outer outline completed (the art's
    edge column repeated once, in its middle rows);
  - beside a patch that takes the minimap's frame, the frame is left without art
    rather than made invisible: invisible, the engine drew the speech box across the
    whole screen (seen at 3440x1440);
  - the Controller Layout entry in Options, Gameplay is placed from the live Mouse
    Settings and Key Mapping buttons, so it follows another patch's scaling (at
    3440x1440 with Scaled Kotor it stood over the first rows). Not looked at since.
  Seen: both patches at 1024x768, 1920x1080 and 3440x1440 with a loaded save and a
  line of speech; the rest on the controller patch alone at 1024x768. Not run with
  both: a fight, the swap back to the pad, the menus' badges. Text beside Scaled
  Kotor is small at 3440x1440, as it is with Scaled Kotor alone (measured: the main
  menu's capitals 9 px with and without this patch). [docs/controller-xbox-hud.md](docs/controller-xbox-hud.md),
  "Beside a widescreen patch: Scaled Kotor".
- **The Xbox-style HUD follows the device and fits any screen** (2026-10-05). It no longer replaces the game's HUD layout files.
  The module finds each of the HUD's controls at its fixed place in the game's HUD
  object and moves and dresses it itself, from a table `tools/build_xbox_hud.py`
  writes (`K1XboxHudLayout.inc`, 101 controls), for the screen the game is drawing:
  - while the pad is in use the HUD is the Xbox one; the moment the mouse or
    keyboard is used it is the game's own again, exactly as it was, and back with
    the pad. Seen both ways at 1024x768, peaceful and in a fight, and after a
    conversation;
  - the layout is computed from the real screen size and does not depend on its
    shape, and it no longer matters which HUD layout file is loaded, so another
    mod's layout is left alone. Only the game's own sizes were run (the unchanged
    executable refuses others); the regression test lays it out for ten screens
    from 800x600 to 3840x2160;
  - the minimap is the size the game's own HUD has it, in both;
  - the box a line of speech appears in starts by the target bar's left edge, right
    under the bar, as in the Xbox game, and is one and a half times the bar's width.
  The four `kmxh*.gui` files are gone from the bank. No new hook: a call from the
  existing panel hook tells the module of a new HUD object.
  [docs/controller-xbox-hud.md](docs/controller-xbox-hud.md), "Laid out at run time".
- **An Xbox-style HUD for the standalone controller patch** (2026-10-05). An
  option of `KMRP Controller.kpatch`, off by default (`Style=Xbox` under `[Hud]` in
  `kmrp-controller.ini`, or the patch's "Xbox-style HUD" option where the manager
  offers options). The HUD is laid out and behaves as the original Xbox version's,
  at its proportions:
  - the action menu at the bottom left, a box with the selected action's name over
    a row of six slots, the selected one large and yellow; the first place is the
    default action ("Attack", "Open", "Dialog", or "No Action" without a target),
    the target's feats and powers take the next two while there is a target, and
    grenades take the mines' place while the target offers any;
  - the target's name and health fixed at the top left, in a red frame for a
    hostile target; the party at the bottom right with curved bars that empty from
    the top; the minimap at the top right;
  - in combat mode a strip across the top with the Xbox game's own line, "COMBAT
    MODE engaged. (B) to disengage.", the pad's B drawn in it. B disengages when no
    slot is selected; beside the queue only Y is left.
  The layout is the Xbox HUD's own (`mi8x6.gui`, still in the PC data) applied to
  the PC HUD's controls by `tools/build_xbox_hud.py`, each group moved a little
  nearer its corner at the maintainer's direction; the art and the combat line are
  the game's own, and the patch carries no font. Two new hooks, 33 in all
  (`K1XboxHud.cpp`): one at `CSWGuiMainInterface::DrawMap` (`0x0068AB10`) places and
  dresses the controls before each draw, one at `CSWGuiTargetActionMenu::Draw`
  (`0x00685ED0`) draws the first place and the party's bars. Seen with a virtual
  pad on the CD 1.03 executable: a friendly target and a fight at 1024x768, and the
  layout at 800x600, 1280x960 and 1600x1200; `Test-ControllerKpatch.py` passes.
  Not built: the PC HUD coming back when the mouse is used, and any screen size but
  the game's four. Text is the PC's size, 0.61 of the Xbox's.
  [docs/controller-xbox-hud.md](docs/controller-xbox-hud.md) has the design, the
  limits and what was not run. KMRP's own patch does not have it.
- **Controller badges are made for the area a button's border really fills**
  (2026-10-05). A badge is a texture on its button's fill, and a border that names
  corner art draws that fill inside itself, by its `DIMENSION` on every side
  (`CSWGuiBorder::Draw`, `0x004168C0`, read from the decompiled function). KMRP made
  every badge for the whole button, so on a bordered button it was drawn squeezed:
  about 13% wider than tall on a 720x90 one, and 28x20 on the game's original 240x40
  Options buttons, where the standalone controller patch showed it. Now:
  - each badge is drawn for its border's area and kept whole inside it;
  - where a button's focused border fills a different area than its normal one (a
    Close button has no normal border and a 6 px focused one), there is a second
    texture for the focused state, `kmf...` beside `kmr...`, and the module asks for
    it (`SetK1ControllerPromptFill`);
  - the blend table is version 5 and carries each badge's two insets;
    `macos/tools/kmrp-guiblend.c` and `src/patcher/GuiBlend.cs` draw the same for a
    size with no set. A version 4 table is refused;
  - the Container screen's Give Items button, which is widened until its badge sits
    at the designed gap from the caption, is widened for the smaller area too
    (`badge_fit_width` takes the border's inset). Without that the badge sat up to
    3 px nearer the caption than designed at 24 blended sizes, which
    `Test-GuiBlendHelper.py` reported.
  Per set, 196 of the 552 badge textures change and 280 are new. **The installer
  grows from 196 MB to 244 MB**, because every set carries the focused textures (the
  entry above takes that back, and more, by making them on the player's PC). Measured in a scratch install on the CD 1.03 executable: Options at
  1920x1080 in a window, the focused Gameplay A 47x46 px, Close's B 32x32 and
  focused 31x31; at 3440x1440 fullscreen 61x61, 43x43 and 42x41. Other screens at
  those sizes were not measured, and the measurements are from the build before the
  Give Items change, which touches no other screen. `Test-ControllerPromptAssets.py`
  (66 archives, 34,848 textures), `Test-GuiBlendHelper.py`, `Test-InstallerPatch.ps1`
  and `Test-KpatchSource.py` pass on the final build.
  The Mac's controller code does not ask for the focused texture yet
  ([docs/macos-changes-from-windows.md](docs/macos-changes-from-windows.md), item 18).
- **The installer's Controller Support row names KMRP as its author** (2026-10-05).
  It read "KMRP, based on Saul0097" (Windows) and "RaymanGT, based on Saul0097"
  (macOS). The maintainer asked for the public-facing credit to be KMRP's alone; the
  licence notices, `THIRD_PARTY_NOTICES.md` and the documentation still credit
  Saul0097's KPM Xbox Controls, whose code is in the module. The macOS line was
  changed in source and not built.

- **KMRP Controller: controller support as a patch of its own** (2026-10-05).
  `KMRP Controller.kpatch` (id `kmrp-controller`) is KMRP's native controller
  support for a game without KMRP: the pad in the game and in every menu, the
  button prompts of four controller families, rumble and the Controller Layout
  screen, on the game's original interface. It needs no other patch and no
  installer, writes nothing to Override, and carries none of KMRP's other work.
  KMRP's own patch already contains it, so KOTOR Patch Manager refuses the two
  together. Built by `src\controller-native\build_controller_standalone.cmd` and
  `tools\build_controller_kpatch.py` into `dist\controller\`; its files are made
  for the game's own layouts by `tools\build_controller_assets.py`.
  - *Badges keep their shape on the game's small buttons.* A button's border
    draws its fill inside the border when it has corner art, so a badge made for
    the whole button came out oval (28x20 on the original Options screen) or cut
    off (the focused Close). Badges in this patch are made for the area each
    border fills, with a second texture for the focused border where the two
    differ.
  - Seen in scratch copies with the CD 1.03 and GOG executables, installed by KOTOR
    Patch Manager 0.7.1, at 800x600, 1024x768, 1280x960 and 1600x1200, with a
    virtual Xbox pad and a virtual DualShock 4. Not run: Steam's executable,
    fullscreen, a real controller (so rumble), combat, another language.
    [docs/controller-standalone.md](docs/controller-standalone.md) has the full
    list. `testing\regression\Test-ControllerKpatch.py` passes.
- **macOS: every list's rows sit as far from their box's left border as from its right**
  (2026-10-04, asked for by the maintainer: "all rows everywhere make sure they are centered
  and measure correctly not against the scrollbar"). A list's box is drawn by its panel's
  artwork, and the rows' rectangle in the layout file is not centred in it; a row's icon also
  sits further inside its rectangle than its button does. Counted on the game's own picture
  as the dark columns between the border and the row's artwork, left and right, before and
  after:

  | List | 1512x982 before | 1512x982 | 1280x720 | 1280x800 | 3024x1964 |
  | --- | --- | --- | --- | --- | --- |
  | Inventory | 17, 7 | 7, 7 | 7, 6 | 6, 6 | 8, 8 |
  | Abilities, skills | 17, 7 | 7, 7 | 6, 6 | 5, 6 | 6, 6 |
  | Abilities, powers and feats | 10, 7 | 7, 7 | | | |
  | Quests | 12, 7 | 7, 7 | 7, 7 | 7, 7 | 8, 9 |
  | Quest items | 23, 8 | 8, 8 | | | |
  | A party member's scripts | 9, 7 | 7, 7 | | | |

  The three other sizes were reached by changing the resolution in a loaded game; 1147x716, a
  size the build has no set for, gave 9 and 7, 7 and 7, 6 and 7 before the icons' fit below.
  How: `macos/tools/measure_list_rows.py` measures, for each of the 66 menu sets and ten
  lists, where the rows' rectangle sits between the box's borders in the panel's artwork
  (`macos/patches/kmrp-assets/list_rows.inc`, checked by `macos/build.sh`); the module adds
  the row kind's own inset and moves each row's left edge by the sum, from three detours in
  the list's own layout routine (`layout.cpp`, "List rows"). The file's PADDING and extents
  are not changed. **Not seen in the game**, no save reaching them: the store's two lists
  (by the artwork about 3 px, on the right), the workbench's item list (about 6 px, on the
  right), and the feats and powers lists of character generation and level-up (5 to 6 px);
  theirs is the artwork's measurement alone, which gave the inventory's, the quests' and the
  quest items' numbers to within a pixel. Not changed: the equip screen's list and the
  container's, whose rows have no outline on the right to compare with, and the lists that
  have no box (saved games, movies, key mapping, messages, feedback options). The Mac only.
  **Earlier the same day** the inventory alone was moved by a detour on its row's layout,
  first 16 px times the scale, measured against the scrollbar's line instead of the box's
  border (the icon landed on the border; the maintainer caught it in a screenshot), then 8.
  That detour also moved the equip screen's icons, which use the same row, 11 px left; it is
  gone, and the equip list is as it was.

- **macOS: a list keeps up with a resolution changed in the game** (2026-10-04). A list
  that existed during the switch kept the old size's PADDING and scrollbar width, which the
  game reads once with the panel: after 1512x982 to 1147x716 the inventory's rows began where
  the old, wider scrollbar ended. Both are now the new size's (`layout.cpp`, `Relayout`).
  The abilities' rows also kept the old size's height: a skill and a chart row of powers or
  feats are made once with their panel, and after 1512x982 to 3024x1964 the skills overlapped,
  the new size's icons at the old size's pitch (seen 2026-10-04). Each is now given the row
  height of the size in force when its list is filled (`KmrpListAddRows`, a detour at
  `CSWGuiListBox::AddControls`, `0x1004a9be6`). Seen 2026-10-05 after a switch to 3024x1964
  (skills) and to 1280x720 (skills, powers, feats): rows apart, none overlapping.

- **macOS: KMRP is a patch on top of FTD's two, no longer a copy of them** (2026-10-04, the
  maintainer: "instead of bundling his mod we make his mod required"). `kmrp.kpatch` now
  holds KMRP's own code only and `requires` FTD's Widescreen Patch and Stray Bug Fixes;
  KMRP Installer installs all three. KMRP asks the Widescreen Patch for its `.gui` mode and
  tells it the resolution through entry points added to that patch for this
  (`K1Widescreen_UseGuiFileLayouts`, `K1Widescreen_SetTargetResolution`), sent to FTD the
  same day and **not merged yet** (merged upstream on 2026-10-05,
  LaneDibello/Kotor-Patch-Manager#319, merge commit `7546ae5`): until they are, the build needs `--kpm` with a tree that
  has them, and a Widescreen Patch without them leaves KMRP's menus out. What FTD's
  current patch already does is left to it: five hooks now in his Stray Bug
  Fixes (four memory-safety hooks and the Scripts Enter fix; this said "five memory-safety
  hooks" until 2026-10-08), and all 16 groups of layout sizes and stubs, which his `.gui` mode writes itself
  (measured: 41 of 53 sites byte for byte KMRP's, 11 a jump to his stub in place of
  KMRP's, one left vanilla by another route). Measured in the Steam game: 100 hooks
  applied, none refused; the Options screen within 2,272 of 1,484,784 pixels of the
  one-patch build's; 1512x982 to 3024x1964 in the game as before. Not tested: a controller
  in hand, a loaded game. See
  [macos/README.md, "KMRP on FTD's patches"](macos/README.md#kmrp-on-ftds-patches-and-the-controller-as-a-patch-of-its-own).

- **macOS: the resolution is chosen in the game, and changes at once** (2026-10-04).
  Options, Graphics, Screen Resolution now lists every size this display offers that KMRP
  has menus for, the Retina display's pixel sizes included (on a 14" MacBook Pro, 1147x716
  up to 3024x1964), and choosing one takes effect immediately, fullscreen: the widescreen
  patch's target, KMRP's layout constants and the menu set follow the game's own mode
  switch, the fonts' metrics are read again, the drawing surface is resized, and the panels
  that already exist are given the new size's extents. Before, a choice there only wrote
  `swkotor.ini`. The game starts at the size last chosen when the display offers it, and
  KMRP Installer writes the starting size as the game's `Width` and `Height` instead of
  forcing one (`ForceWidth`/`ForceHeight` remain for a size the display does not offer).
  Measured in the Steam game: 1512x982 to 1024x768 and to 3024x1964 from the Graphics
  screen, then Options and the main menu, each drawn at the new size with its text intact;
  a start at 3024x1964. Not tested: a switch while in a game world, windowed mode, an
  external display. See
  [macos/README.md, "The resolution chosen in the game"](macos/README.md#the-resolution-chosen-in-the-game).

- **macOS: one `kmrp.kpatch` with options, as Windows** (2026-10-04). The Mac patch is
  built once, not four times. Controller support, map notes and debug logs are patch
  options in its manifest, in the format of KOTOR Patch Manager's patch-options pull
  request (LaneDibello/Kotor-Patch-Manager#310): 20 of the controller's hooks carry
  `when = "controller"`, no address has two hooks, and `kmrp.dylib` reads the choice from
  `configs/kmrp.ini` beside `KOTOR_Exe`, with the defaults when the file is missing.
  `kmrp-mac.sh` installs the hook list for the choice, writes the `[Patch Options]`
  section and takes it out on uninstall; `--debug-logs` and a *Debug Logs* toggle are
  new. `controller.log` is written only with debug logs on. Measured: 94 hooks, or 74
  with the controller off, through KPM's pull-request build (`90b5602`) and through the
  installer; 94 and no options file through KPM without options (`2a784bf`).
  `Test-MacInstaller.py` and `Test-KmrpLayoutPatch.py` pass. The resolution chosen in
  the game is not done; see
  [the tracker, items 15 and 16](docs/macos-changes-from-windows.md).

- **macOS: the menus inside the patch; nothing in the override folder** (2026-10-04).
  `kmrp.dylib` now carries every resolution's menu set, KMRP's artwork and SDL (a bank of
  158 MB, `macos/tools/make_kmrp_assets.py`), unpacks what the resolution needs to
  `~/Library/Caches/KMRP` when the game starts, blends a set for a size the build has
  none for and makes the game-derived art itself (`macos/patches/kmrp-assets/`). So
  `kmrp.kpatch` applied by hand in KOTOR Patch Manager is the whole of KMRP, and KMRP
  Installer no longer writes the override folder (some 1,800 files before),
  `UseGuiFileLayouts` or SDL beside the game; it takes the module out of `kmrp.kpatch`.
  Measured in the Steam game at 1512x982: the patch alone through KPM gives KMRP's
  Options screen, which differs from the same screen after an install by the previous
  build in 2,362 of 1,484,784 pixels (by at most 24 of 255). The files the game is given
  are byte for byte the installer's for a listed and a blended size
  (`Test-MacAssets.py`). Only the main menu and Options were looked at. See
  [macos/README.md, "The menus inside the module"](macos/README.md#the-menus-inside-the-module).

- **The resolution checklist shows every size KMRP has, in sections** (2026-10-04).
  Step 3's **Choose** listed the display's sizes and, of KMRP's other sizes, only
  those no larger than the desktop, so 3840x2160 was missing on a 3440x1440
  display. It now lists all of them under three headings: *This display*
  (fullscreen, ticked), *Fits this display* (runs in a window) and *Larger than
  this display* (cut off at the right and bottom). Each row shows the size, its
  shape (16:9, 21:9, or a number such as 1.55:1 for a shape without a common name)
  and its common name where it has one (4K UHD, Ultrawide QHD, Steam Deck handheld);
  the display's current size is marked *current* and a size the player typed
  *custom*. The list draws its own rows and has the shell's dark scrollbar.
  Measured: 3840x2160 on that display ran as a 3840x2160 window at the top left
  corner with the main menu's lower buttons off the screen, which is what the third
  heading says. The dialog was looked at through a harness that opens it alone, not
  from the installer's own window.

- **Options in `configs`, and debug logs off by default** (2026-10-04, after the
  entry below).
  - **Where the options are recorded.** `configs\kmrp.ini` in the game folder,
    section `[Patch Options]`, a key per option, `1` or `0`: the layout KOTOR Patch
    Manager's patch-options pull request settled on that day (not merged yet). The
    installer writes that section, leaves anything else in the file alone, and
    Restore Original takes it out again. `patch_config.toml` no longer has a
    `[patches.options]` table, and KMRP's module reads the file instead
    (`KmrpOptions.h`); a missing file, section or key is the default, so KPM 0.7.1
    still runs controller support and map notes on.
  - **Debug logs.** A third option, `debug-logs`, off by default, with a fourth row
    in Advanced Settings. Without it the module writes none of its diagnostic logs
    (`kmrp-native-preview.log`, `kmrp-layout-lifecycle.log`, `kmrp-confirm-focus.log`,
    `kmrp-native-joystick.log`) and only errors and warnings to `kmrp-kpm.log`; until
    now all of them were written on every run. A run to the main menu wrote no
    `kmrp-*.log` with it off and three with it on. The controller tests read
    `kmrp-native-joystick.log`, so their game folder needs `debug-logs=1`.
  - **Removed:** `tools/build_kpatch.py`, `src/controller-native/build.cmd` and
    `tools/check_patcher_hook_table.py`, the last files of the four-patch edition.
    What the other builders used of the first is now `tools/kpatch_common.py`.
    `tools/check_controller_drift.py`, `tools/check_module_exports.py` and
    `testing/controller/select_controller_path.py` still describe the four-patch
    layout and were not run or changed.

- **KMRP is one patch.** The installer installs KOTOR Patch Manager's runtime with a
  single patch, `kmrp`, in place of four (KMRP, KMRP Controller, KMRP Movies, KMRP
  Map Notes), a per-resolution data file and about 1,850 files in `Override`. The
  patch's module carries the engine changes, every resolution's files, the controller
  and SDL, so nothing is written to `Override` and nothing is built for one
  resolution. Decided by the maintainer on 2026-10-04; measured the same day on
  scratch copies of the editable 1.03 game and installed on the play-test game.
  - **Options.** Controller support and map notes are options of the patch, chosen
    in Advanced Settings as before; the installer writes the hooks of the options
    left on into `patch_config.toml` itself and the chosen values into
    `configs\kmrp.ini` (first a `[patches.options]` table in `patch_config.toml`; see
    "Options in `configs`" below). With
    both off it wrote 24 of the 52 hooks and the game logged "KMRP + Movies". The
    movie fixes are always installed: they were a third option for a few hours and
    the maintainer made them part of KMRP ("standard baked into KMRP, non-negotiable").
  - **Resolutions.** The pick-one-resolution step is gone. The game starts at the
    display's current size, written to `swkotor.ini`, and offers every size the
    display supports under Options, Graphics. Step 3's **Choose** opens a checklist
    with those sizes ticked: unticking one hides it in the game, and ticking a size
    the display does not support (a listed one or a custom one) adds it. The choice
    is written beside the game as `kmrp-resolutions.txt` only when it differs from
    the default. The game takes its modes from Windows and fell back to 800x600 for
    a size Windows does not report, so the module adds such a size to the modes it
    sees; it runs in a window, and with fullscreen on as a borderless window on the
    desktop's own mode, since asking Windows for the mode made the game exit
    (3000x1300 on a 3440x1440 display). That window is kept in the middle of the
    display and the mouse is confined to it, as in fullscreen: it sat at the top
    left corner at first, and a click outside it minimised the game (2000x1200 on
    the same display: at 720,120 through the intro movies, the main menu and a
    minimise and restore; a click on Options opened it).
  - **One `.kpatch`.** `KMRP.kpatch` is delivered to KOTOR Patch Manager's patch
    folder in place of four files, and `--export-kpm-patches` writes the one. KPM
    0.7.1 installs it with every option on. The installer carries the 189 MB module
    once, inside the `.kpatch`, and is 195.8 MB (164.8 MB before).
  - **Upgrading.** An install of the four-patch edition is restored first, by the new
    installer's own restore: on a scratch game its 1,854 `Override` files, data file,
    modules and SDL were removed, the new patch installed, and Restore Original then
    left the original files.
  - **Patch ids.** `kmrp-controller`, `kmrp-movies`, `kmrp-map-notes` and the
    experimental `kmrp-native`, `kmrp-native-options` and `kmrp-native-map-notes`
    are retired; `kmrp` lists them as conflicts.
  **Removed with the old layout:** the installer's Override install code and the
  three regressions that asserted four patches (`Test-KpmEdition.ps1`,
  `Test-ControllerSupport.ps1`, `Test-InstalledOverride.ps1`);
  `Test-InstallerPatch.ps1` and a rewritten `Test-KpatchSource.py` cover the one
  patch. The restore of older installs is unchanged. The sections of
  [KPM edition](docs/kpm-edition.md) below its first describe the old layout. Steam's executable was run by the maintainer (a resolution
  change in the game included) and GOG's to the main menu on a scratch game, both
  on 2026-10-04.

- Mouse confinement now applies in fullscreen only. A windowed game no longer
  traps the cursor inside its window: confinement is skipped, and released if
  held, whenever the client area does not cover its whole monitor. Both copies
  changed (the installer edition's module and the standalone module). See
  [Mouse confinement](docs/controller-support.md#mouse-confinement-on-multi-monitor-setups).

- Experimental standalone package: one `KMRP Standalone.kpatch` built by
  `tools/build_native_kpatch.py` carries the core, movie and memory hooks with
  the engine recipe and resource bank embedded in its module, and the licence
  texts of the bundled work. It installs through KOTOR Patch Manager 0.7.1's own
  installer on a clean CD 1.03 fixture and needs no KMRP installer. Changes made
  while play-testing it on 2026-10-04:
  - Stack arguments use KPM's `esp+N` slot-address form. The released runtime
    drops a bracketed `[esp+N]` source, which crashed the first build at startup.
  - A resolution change in Options keeps its text: a hook at `0x005F18F6` puts
    the new size's files in place before the window is re-created, and every
    font's TXI metrics are re-read. Play-tested by the maintainer across several
    switches.
  - The module makes the files the installer makes from the player's own game
    (tutorial popup icons, `tutorial.2da`, hex row frames, feat, power and skill
    icons), at startup and on every size change. Without them the tutorial
    popup's icon tiled.
  - The message popup's icon square follows the resolution in force
    (`K1PopupFit.cpp`), where it kept the size the box was constructed with.
  - The private resource cache of a game that has exited is removed at the next
    launch; none was ever removed before.
  - The module opts the process out of DPI virtualization, as the installer's
    AppCompat value does.
  - Map notes left the main patch: Derslok's corrections are the add-on
    `KMRP Standalone Map Notes.kpatch`, which the module detects in
    `patch_config.toml`.
  - A size the layouts cannot reach is refused, as the installer refuses it: the
    Screen Resolution list offers only sizes KMRP has a layout for.
  - Screen Resolution lists each size and refresh rate once. Windows reports one
    mode per scaling variant, and the game listed them all.
  - After a switch, a control keeps what the engine's own code added to its
    layout file. The Options screen's five buttons sat 20 px high at 1080 lines
    after a round trip; they now return to the fresh-load position.
  - A second package, `dist/native-options/KMRP.kpatch`, makes controller
    support, map notes and the movie fixes options of the one patch, all on by
    default. A KOTOR Patch Manager with patch options (upstream issue 13;
    prototyped locally) lets the player turn each off. KPM 0.7.1, which has no
    options, installs it with every option at its default: on. The first
    package is unchanged in what it installs. Both carry the same module, which
    now contains the controller code, its prompt art and SDL.
  - The module makes the installer's NVIDIA check itself, at the first frame of
    each run. If the game would inherit "Prefer layered on DXGI Swapchain" from
    NVIDIA's global setting (the white flashes of issue #14), it writes a
    warning to `kmrp-kpm.log` that says so and that KMRP is setting "Prefer
    native" for `swkotor.exe`, then sets it in the game's own NVIDIA profile.
    The global setting is never written, a value set for the game is left as it
    is, and the change applies from the next start. `KMRP_NVIDIA.manifest`
    beside the game records it in the installer's format. See
    [NVIDIA present method](docs/nvidia-present-method.md#the-standalone-module).
  **Still experimental.** Known gaps are listed in the
  [runtime experiment](reverse-engineering/runtime-resolution-preview.md#standalone-package-2026-10-04).

- Added an experimental embedded engine/resource bank and existing-panel geometry
  migration for the standalone core. Removed the terminating zero from native
  control tag keys. This is unfinished runtime
  work, not a complete KMRP package; font cache migration and full mode-switch
  coverage remain pending. See the [runtime experiment](reverse-engineering/runtime-resolution-preview.md).

- Added an experimental, independent Windows native-resolution `.kpatch` build
  without controller or installer-resource dependencies. It exposes native
  driver modes through Graphics → Screen Resolution and includes existing
  keyboard/memory repairs. Live testing found and corrected the native tooltip
  layout-load hole for width 1280 with non-vanilla heights. This is a first slice,
  **not complete standalone KMRP**: layout/font/map/movie migration and broader
  input/mode-switch coverage remain unfinished. See the
  [runtime resolution experiment](reverse-engineering/runtime-resolution-preview.md).

- Ported the Mac row traversal, list-boundary handoff, and stationary-mouse
  focus mechanism to Windows core hooks, independently of the controller option.
  Keyboard aliases alone enter the repair; controller traversal and shared MOVETO
  links remain unchanged. Synthetic Windows-layout tests pass at five heights.
  Physical-keyboard and live controller/mouse verification remain pending; this
  is not yet a verified fix for the reported Windows keyboard failure. See the
  [Windows navigation reference](reverse-engineering/windows-keyboard-navigation.md).

- Mac uninstall now checks KPM’s `InstalledPatches` state before removing a runtime taken over by KPM. Byte-only foreign patches retain their runtime; invalid state also prevents removal.

- Integrated FTD's Mac Scripts-menu Enter callback fix: dismissing the Combat Scripts tutorial leaves Scripts open. Clean executable bytes and hook compatibility are verified. **Status correction, 2026-10-03:** the maintainer confirmed Scripts-menu Enter in game on 2026-10-02; broader mouse/controller selection remains unverified. His new GUI-layout writers overlap KMRP's existing guarded layout patches and are not enabled alongside them.

- macOS native ideal-text-height calculations now round upward at their existing quantization stages. The previous action-label frame adjustment was removed after a play-test showed native layout overwrote it before rendering. The correction uses the resolution-scaled font, object scale and wrapped line count. The font-height getter uses the same upward rounding so confirmation-button sizing can terminate. **Status correction, 2026-10-03:** the maintainer confirmed the final two-line action name and Exit Game in game on 2026-10-02; broader resolution/controller gameplay remains unverified. These native hooks are Mac-only; the Windows port is unfinished.

- macOS status-summary popups now choose text widths using native wrapping and round the rendered height upward. XP text at 1920×1200 no longer depends on an underestimated glyph-width calculation; rows that must wrap expand vertically, with OK below them. Automated coverage passes; the maintainer confirmed the XP popup in game at 1920×1200.

- macOS: installation enables Aspyr fullscreen by default; uninstall restores the previous setting if the player has not changed it.

- macOS: guard texture-bucket insertion and cap its clearing maximum at 4999; guard both grass cleanup paths against deleting an aliased buffer twice. These core protections also apply with controller support disabled.

- Ported the Windows resolution-menu acceptance patch to macOS. The configured
  size now replaces the vanilla 800x600 whitelist entry; display enumeration and
  the other native accepted sizes remain unchanged. The user confirmed
  1920x1200 at 120 Hz appears. Guards and output values pass at 76 resolutions.
  See the [port audit](reverse-engineering/macos-resolution-port-audit.md).

- Restored loading of macOS menu direction targets from GUI resources. The Mac
  engine left those slots at zero, sending arrow-key focus to control 0. Main-menu
  Up/Down and wraparound, Options Close navigation, and stationary-pointer
  keyboard navigation are user-tested at 1920x1200. The default mouse clamp now
  follows the active game viewport instead of the Mac desktop point size; the
  user confirmed mouse clicks on Close and the corrected single highlight.
  Follow-up submenu failures revealed incomplete resource navigation cycles; the
  shared handler now repairs reachability from live actionable controls, including
  late-bound buttons. The user confirmed submenu reachability. A further refinement
  makes Up/Down move between rows and Left/Right move within a button row;
  the user confirmed the row behavior and Feedback list boundary handoff. A structural audit of 87 effective GUI resources (67 menu layouts) passes; other runtime paths remain untested. See [runtime evidence](reverse-engineering/macos-keyboard-navigation.md).

- The macOS status-summary layout attempts a text reflow when a row remains
  wrapped despite an unchanged extent. **Correction, 2026-10-02:** the earlier
  entry presented a stale-layout explanation as established fact. It was not
  measured in-game, and the user's subsequent 1920x1200 play-test still shows
  missing XP text. This unsuccessful retry has now been replaced by the native-wrap
  and upward-rounded-height repair described above. Menu navigation was repaired
  separately; see the runtime evidence linked above.

- The macOS package-art builder now writes `Icon.icns` with Pillow instead of
  `iconutil`. On macOS 26.0.1, `iconutil` rejected both KMRP's complete iconset
  and an iconset it had extracted from Apple's QuickTime icon, stopping the app,
  ZIP and disk-image build before signing.

- The generated HUD action description reserves three lines using the shared
  `max(1, height / 720)` scale, a 16-pixel baseline and upward-rounded float32
  height arithmetic. It remains bottom-anchored and expands its background with
  the same scaled margins. **Correction, 2026-10-03:** the earlier entry assumed
  10-pixel font lines and a 51-pixel requirement at 1920×1200. Live Mac measurement
  instead found 27.0000019-pixel lines: two require 55px and three require 82px.
  The rebuilt Windows archives reserve 48px at 800×600/1280×720, 82px at
  1920×1200, 96px at 3440×1440 and 144px at 3840×2160. All 66 archives pass
  geometry checks; these resource measurements do not establish Windows' live
  font metrics or fix native height rounding. See the
  [Windows verification record](docs/handoffs/windows-text-clipping-2026-10-02.md).

- The generated-GUI regression now checks keyboard/controller Up and Down
  navigation through all five main-menu layouts in every resolution archive.
  The files use two different ID assignments for Exit and the hidden Warp
  control, so the check resolves targets by tag; all existing navigation maps
  already form the correct five-button cycle and leave Warp disconnected.

- The font cache builder now reports the documented scale-12 shared-atlas
  fallback instead of failing after baking every other scale. Ubuntu regeneration
  completed with 40 cached scale sets. The Proton archive audit checks the current
  resolution catalog rather than a stale fixed count of 49. A missing or unexpected
  resolution remains a failure. A whitespace fix in the native controller module
  also permits its existing arithmetic expression to compile with MinGW.

- Windows now assembles engine fixes from tracked patch sites and x86 source
  builders. Building the installer needs no clean 1.03 executable, gold snapshot,
  gold delta or extracted-originals resource. The build also compiles its native
  module. Runtime byte guards, relocation, optional feature flags and restore
  ownership remain in place. The source regression compiles the C# installer
  code and checks all 66 shipped resolutions plus three edge cases on Ubuntu;
  the native Windows/MSVC build remains untested. See
  [the source build reference](docs/windows-engine-source.md).

  The complete Ubuntu build exposed additional clean/gold file reads in the
  `.kpatch` packager. It now takes the documented CD/GOG header edit from source,
  checks packaged runtime hooks against the tracked measured table, and rejects
  any source engine write over their stolen bytes. Corrupted original bytes,
  static replacement bytes, missing hooks and missing target builds are rejected.

  The complete installer was cross-built on Ubuntu on 2026-10-01 and passed
  actual install/restore tests through Proton Experimental at 3440×1440 and
  1920×1080. The live Steam game was then installed at 3440×1440, preserving its
  executable hash. A subsequent Steam launch applied all 81 engine guard runs
  and 46 relocations. Menus, dialogue, save/load, an NPC label, and virtual Xbox
  movement/camera were exercised at 3440×1440; the gameplay follow-up also
  loaded High FPS Fixes 1.0.0 separately and showed about 120 FPS. That extra
  patch is not bundled in this installer. Stable Proton, Steam Deck and the
  remaining hardware/gameplay matrix are untested. See
  [the Ubuntu record](docs/linux-proton-steam-deck.md#ubuntu-installer-test-2026-10-01).

  *Correction, 2026-10-01:* the initial entry described installer-only coverage
  and said Proton gameplay was untested; the later checks supersede that limit.

**This is KMRP 1.5**, the build in progress. Its installer reports 1.5.0 in
Properties → Details and in the install record
(`swkotor.exe.kotor-ui-patch.json`).

Until 2026-09-24 it carried internal numbers, and they disagreed.
`PatchVersion` read `2.11.0-movieaspect`, but Properties → Details still
reported `2.10.0-mapnotes`. It was the second time these two drifted apart;
1.0 itself reports 2.7.0.0 there. `build_kmrp.ps1` now refuses to compile
while they disagree. Before the versions were corrected, it was run against
the real mismatch and refused it.

The 1.5.0 installer of 2026-09-25 (`873A01E2…36870`, 179,625,984 bytes) was
compared with the play-tested one of 2026-09-24 (`ECA3DE4B…`):
- its `--apply` output at the 48 resolutions both builds share is
  byte-identical, so every executable measurement below that cites `ECA3DE4B…`
  also holds for it;
- the 49th resolution, 2880x1620, is new (below);
- its GUI archives differ, because every resolution now ships `dialog.gui` for
  the dialogue A. It has 70 resources: the 49 archives, the MIT licence and the
  controller module with the fixes below.

Intermediate builds of the same days, never installed as releases:
- `D81E640C…`, the relabel without the licence;
- `7933…`, with the licence;
- `78A5CC43…`, the first build with 49 resolutions;
- `B599303A…`, committed as `1cca3fe`, before BioWare's rumble table.

The **haptics installer** of the same day (`C796489A…FDFC`, 179,650,560 bytes)
changes only the controller component: the module
(`E52826A2…`), eight new hooks in `patch_config.toml`, and a settings file. Its
executable patching code is unchanged in source, but its `--apply` output was
not re-compared. It still carries 70 resources. The builds before it, in order:
- `13ADCC63…`, `F328A18A…` and `C00B66AF…`, superseded before any test. The
  first predates the fade radius's 2 m floor. The second predates the pause
  and menus no longer freezing the clock (see
  [controller-rumble.md](docs/controller-rumble.md)). The third predates two
  fixes: damage no longer registers on a corpse, and a looping BioWare row no
  longer restarts while it is already playing, which the engine's own
  `PlayRumblePattern` also refuses (`0x005FB4BB`–`0x005FB4D2`).
- `74011765…` (179,645,440 bytes), the first pad test: the hum at BioWare's full
  level, far too strong.
- `6BEE57FF…` (179,645,952 bytes), a steady `SaberHum`. The second pad test found
  it too strong even at the pad's lowest step.
- `F4B4CE4F…` (179,646,464 bytes), the hum pulsed at a fixed 50 ms every 500 ms.
  The third pad test settled the defaults this build ships, with a random gap
  between pulses.
- `BA103494…` (179,648,512 bytes), that random gap set as one range key,
  `SaberHumPeriodMs=1000-2000`, superseded before any pad test by separate
  `SaberHumPeriodMinMs` and `SaberHumPeriodMaxMs`.
- `8C0A6D94…` (179,648,512 bytes), with those two keys, the build of the first
  combat test. Every combat pattern reached the pad at its intended strength
  but lasted 0.1–0.2 s, too briefly to feel. No saber hit could fire, because
  the hook sat on blade-on-blade contact rather than a blow landing. And no
  positional rumble was logged at all, grenades included.
- `1815ED7A…` (179,650,560 bytes), which fixed those three (see
  [controller-rumble.md](docs/controller-rumble.md)), superseded before any pad
  test.
- `4C02A277…` (179,650,560 bytes), adding the action bar keeping focus after a
  slot is used (issue #17, below) and the 500 ms shortest gap between hum
  pulses. The fourth pad test ran on it and found it right. This build differs
  only in writing `Debug=0` into a new `kmrp-controller.ini`; the module is the
  same, `E52826A2…`.

*Corrected before any commit:* this paragraph once named `F328A18A…` as
`F4B4CE4F…`. Each build's hash update was applied to the whole file, and it
rewrote the names of earlier builds along with the current one.

Builds after the haptics installer, the same day, each adding to the one
before:
- `99A9ECC6…` (179,832,832 bytes), X and Y in combat with their HUD badges, and
  the window's v1.5.0 label. Its four Python checks were run and pass.
- `D58A2E33…` (179,832,320 bytes), the dialogue A moved to the end of the reply,
  and the combat message widened at 3440x1440. Its four Python checks were run
  and pass. Its module is 204,800 bytes, `577AAE92…`.
- `7C2FFF8B…` (179,837,952 bytes), the update check. It was built with
  `-ReuseResources`, so its archives and module are `D58A2E33…`'s, and those
  checks hold for it; `Test-UpdateCheck.ps1` was run against its source and
  passes. `Test-ControllerSupport.ps1` and `Test-ReinstallOverOlderBuild.ps1`
  were run against it and pass; neither was run on the two builds before it.
  Superseded before any test by the dialog's second layout.
- `AD3DC07D…` (179,837,440 bytes), that second layout (Download and Skip
  version, the switch naming the version); nothing else changed. Its archives
  and module are still `D58A2E33…`'s. `Test-UpdateCheck.ps1`,
  `Test-ControllerSupport.ps1` and `Test-ReinstallOverOlderBuild.ps1` were run
  against it and pass. **Installed and play-tested that day:** the dialogue A
  sat mid-sentence and the combat message showed one of its two lines (both
  entries above). X and Y in combat were not reported on.
- `E5AFC981…` (179,838,464 bytes): the A from the drawn layout, and the combat
  message on one line at 1120 px. A full build: every archive regenerated, and
  the module rebuilt, 205,824 bytes, `32F018CF…`. The four Python checks,
  `Test-ControllerSupport.ps1` and `Test-ReinstallOverOlderBuild.ps1` were run
  against it and pass. Installed and play-tested that day: character creation
  crashed (the first entry under Fixed).
- `EC98B10F…` (179,840,000 bytes): the character-creation A
  guard, five more hooks (31 native). Built with `-ReuseResources`, so its
  archives are `E5AFC981…`'s. The module is 206,336 bytes, `628D4DC2…`; a
  rebuild after a comment-only edit gave the same hash.
  `Test-ControllerSupport.ps1`, which byte-checks the five new sites, and
  `Test-ReinstallOverOlderBuild.ps1` were run against it and pass. Installed
  and play-tested that day: no crash was reported, and the Attributes screen's
  D-pad was (next entries).
- `189DF101…` (208,659,456 bytes), the character-creation badges, a full build,
  29 MB larger for their 8,232 textures. Its module is 208,384 bytes,
  `5F7FB20A…`. `Test-ControllerPromptAssets.py` failed on it: the 42 new
  targets had no caption STRREFs, so their badges were placed at a fixed inset.
  Superseded.
- `EE262D77…` (208,663,552 bytes), with those STRREFs, including Feats' and
  Powers' runtime Add/Remove captions. A full build: the four Python checks
  (99 mappings, 19,404 textures), `Test-ControllerSupport.ps1` and
  `Test-ReinstallOverOlderBuild.ps1` pass, as do `Test-LargeAddressAware.ps1` and
  `Test-DpiCompatibility.ps1` with the new DPI cleanup (on `189DF101…`).
- `1720E0C1…` (208,664,576 bytes): Attributes and Skills
  navigated by KMRP. It reuses `EE262D77…`'s archives, and its module is
  209,408 bytes, `B7307208…`. `Test-ControllerSupport.ps1` and
  `Test-ReinstallOverOlderBuild.ps1` pass, and the runs left no test DPI value
  in the registry.
- `BCA35F28…` (208,672,256 bytes), Feats' A and X swapped; a full build. **Broken,
  and installed.** The name-entry guard was added to the source while it built.
  The installer compiles its hook table at the end, so the table named
  `GuardNameConfirmK1`, but the module it embedded (`609368A7…`) was built
  before the edit. The runtime stopped at that entry, the 13th of 36. The 23
  hooks after it never applied: movies (no skip), rumble, the camera, the
  action bar, and the keyboard and mouse detection. The maintainer reported it
  that day: "something is wrong with the mouse and keyboard and controller
  switching, and I can't skip movies". The pad log agreed, with no movie frame
  and no keyboard-or-mouse switch in either session. Every regression check
  passed it: they compared the hook table with the source, not with the
  module. `tools/check_module_exports.py` now does that, and
  `Test-ControllerSupport.ps1` runs it; it fails on that install and passes on
  the next.
- `DB9D7A08…` (208,672,256 bytes): `BCA35F28…`'s archives
  with a module built after the last edit, 209,920 bytes, `B28A80F7…`. It
  includes the name-entry guard and the dialogue A's larger gap, lower seat and
  bigger badge. `Test-ControllerSupport.ps1`, with the new exports check, and
  `Test-ReinstallOverOlderBuild.ps1` pass. Not yet play-tested.
- `4EF3C181…` (145,208,320 bytes): `DB9D7A08…` with the
  resolution layouts pooled, 63,463,936 bytes smaller (under Changed). Built
  with `-ReuseResources`, so its archives and module are `DB9D7A08…`'s. It
  embeds 22 resources instead of 70. `Test-ControllerSupport.ps1`,
  `Test-ReinstallOverOlderBuild.ps1` and the new `Test-InstalledOverride.ps1`
  at all 49 resolutions pass, as does a direct comparison with `DB9D7A08…`'s
  install. Not yet play-tested.
- `6A822AAC…` (155,054,592 bytes): the settings screens' badges and the D-pad
  glyphs on the -/+ arrows, Y on Default, Left and Right on -/+ rows, Pazaak's
  wager and the dialogue A on its line (all below). A full build, 9.8 MB larger
  than `4EF3C181…` for 30 badges and 42 arrow glyphs a resolution; its pool is
  67.1 MB. The four Python checks, `Test-ControllerSupport.ps1`,
  `Test-ReinstallOverOlderBuild.ps1` and `Test-InstalledOverride.ps1` pass. Its
  module is 214,528 bytes, `968A1C0D…`.
- `D407BF3A…` (155,056,640 bytes): `6A822AAC…`'s archives with the status
  summary's layout added to the module, 216,576 bytes, `36D23D9B…`.
  `Test-ControllerSupport.ps1` and `Test-ReinstallOverOlderBuild.ps1` pass.
  Previewed in a scratch copy of the game on 2026-09-25 (below); not
  play-tested by hand.
- `13A6270E…` (155,056,640 bytes): built with `-ReuseResources` before
  `src/controller-native/build.cmd` had compiled the module, so it embeds
  `D407BF3A…`'s module unchanged. Superseded and not tested; the build ladder
  in `docs/agent-memory/WORKFLOWS.md` now starts with the module.
- `63E7AAB9…` (155,057,664 bytes): the status summary's A, module 217,600
  bytes, `D13FF3CB…`. `Test-ControllerSupport.ps1` and
  `Test-ReinstallOverOlderBuild.ps1` pass. Previewing it found the D-pad
  crash on the status summary (under Fixed), which the builds before it share.
- `B5D3CBB7…` (155,057,664 bytes): the D-pad kept off the status summary's
  OK, module 217,600 bytes, `1419AD04…`. Both scripts pass, and the crash
  sequence runs clean in the scratch copy.
- `49671B67…` (155,057,664 bytes): the swap-tabs cue beside Close and a first
  try at the status summary's line spacing, a full build; module 217,600
  bytes, `42426D92…`. The four Python checks, both scripts and
  `Test-InstalledOverride.ps1` pass. The spacing read the wrong field and
  changed nothing (under Fixed).
- `80616FE6…` (155,057,664 bytes): `49671B67…`'s archives
  with the spacing read from the right field; module 217,600 bytes,
  `CB61BF17…`. `Test-ControllerSupport.ps1`,
  `Test-ReinstallOverOlderBuild.ps1` and `Test-InstalledOverride.ps1` pass.
  Seen in the scratch copy at 1920x1080 and 3440x1440: the status summary
  and its A, and the swap-tabs cue with X cycling the sub-tab, at both; the
  crash sequence at 3440x1440. Not played by hand.
- `128CDC79…` (156,569,600 bytes), 2026-09-26: A on Level
  Up, Y on Auto Level Up and A on the skill-info notice's OK; the D-pad kept
  off the Character screen and the notice; a full build. Module 218,112 bytes,
  `C19CC772…`; pool 68.5 MB. The four Python checks,
  `Test-ControllerSupport.ps1`, `Test-ReinstallOverOlderBuild.ps1` and
  `Test-InstalledOverride.ps1` pass. Seen in the scratch copy at 3440x1440
  through four level-ups (above). Not played by hand.
- `9736B41F…` (152,089,600 bytes), 2026-09-28: the echo
  guard on every panel (under Fixed) and the - and + arrows back to the game's
  own art (under Changed); a full build, 4.3 MB smaller than `128CDC79…`, pool
  64.3 MB. Module 217,600 bytes, `69E1811B…`; 33 native hooks. The four Python
  checks, `Test-ControllerSupport.ps1`, `Test-ReinstallOverOlderBuild.ps1` and
  `Test-InstalledOverride.ps1` pass, and so does
  `tools/check_controller_drift.py` against the scratch copy. Seen in the
  scratch copy at 3440x1440 and 1920x1080 on the virtual pad (under Fixed).
  Not played by hand.
- `C77F7640…` (152,090,112 bytes), 2026-09-28: KMRP's
  runtime on every patch, the controller option switching only its own hooks
  (under Changed). Built with `-ReuseResources`, so its archives and pool are
  `9736B41F…`'s; module 217,600 bytes, `AF223C4D…`, rebuilt first and
  confirmed installed. `Test-ControllerSupport.ps1` (143 checks, three new
  cases), `Test-ReinstallOverOlderBuild.ps1` and `Test-InstalledOverride.ps1`
  pass, as do the hook-table, stolen-byte, export and drift checks for both
  sets. Seen in the scratch copy at 1920x1080, both ways (under Changed). Not
  played by hand.
- `D6E40FAF…` (152,119,808 bytes), 2026-09-28, with the
  first KPM edition beside it in `dist\KMRP for KPM\`: `KMRP for KPM.exe`
  (147,598,848 bytes, `9ED1C740…`), `KMRP.kpatch` (133,757 bytes, `E3429B2B…`)
  and `KMRP (no controller).kpatch` (132,914 bytes, `0EEBEBA1…`); module
  236,544 bytes, `57E68A91…`, now with the applier (under Added). Built with
  `-ReuseResources`. `Test-ControllerSupport.ps1` (143),
  `Test-ReinstallOverOlderBuild.ps1` (12), `Test-InstalledOverride.ps1` (28) and
  the new `Test-KpmEdition.ps1` (77) pass. (These counts, and the 143 above, were
  first recorded one higher: a case-insensitive count of "PASS" also matched each
  suite's closing "All checks passed." Corrected the same day.) The standalone was seen in the scratch
  copy with the new module: 37 hooks, the applier idle. Not played by hand.
- `125DEA64…` (152,127,488 bytes), 2026-09-28, with the KPM
  edition as four patches (under Added): `KMRP for KPM.exe` (147,601,920 bytes,
  `2C715CA5…`), `KMRP.kpatch` (136,021 bytes, `0E454D87…`), `KMRP
  Controller.kpatch` (136,714 bytes, `5A29F9CD…`), `KMRP Movies.kpatch` (135,933
  bytes, `77CC3D71…`) and `KMRP Map Notes.kpatch` (391 bytes, `1D365F9F…`); module
  241,664 bytes, `0C89C330…`. Built with `-ReuseResources`.
  `Test-ControllerSupport.ps1` (143), `Test-ReinstallOverOlderBuild.ps1` (12),
  `Test-MovieResolution.ps1` (36) and `Test-KpmEdition.ps1` (98) pass. The KPM
  edition was seen in the scratch copy three ways (under Added). Not played by
  hand.
- `603DC45D…` (152,135,168 bytes), the current build, 2026-09-28, with the KPM
  edition self-contained and supporting Steam's executable (under Added):
  `KMRP for KPM.exe` (147,611,648 bytes, `1533474E…`), `KMRP.kpatch` (138,747
  bytes, `C27E108A…`), `KMRP Controller.kpatch` (138,764 bytes, `56C45ED3…`),
  `KMRP Movies.kpatch` (137,986 bytes, `014743BB…`) and `KMRP Map Notes.kpatch`
  (446 bytes, `D7977A3A…`); module 245,248 bytes, `4B1131DA…`. Built with
  `-ReuseResources`. `Test-ControllerSupport.ps1` (143),
  `Test-ReinstallOverOlderBuild.ps1` (12), `Test-MovieResolution.ps1` (36),
  `Test-LargeAddressAware.ps1` (15), `Test-InstalledOverride.ps1` (28) and
  `Test-KpmEdition.ps1` (107, its Steam case included) pass. Seen in game on the
  editable 1.03 executable and on Steam's (under Added). Not played by hand.

- **The KOTOR Patch Manager MIT licence is installed with the controller.** The
  runtime, the controller module and the memory-safety patches all come from
  KPM, which is MIT-licensed, and MIT asks for the notice to travel with every
  copy. The installer shipped all three without it. It now embeds
  `LICENSE-KOTOR-PATCH-MANAGER.txt` and installs it as
  `kmrp-kotor-patch-manager-LICENSE.txt`; the controller manifest owns it, and
  Restore removes it. `Test-ControllerSupport.ps1` checks the installed copy
  byte for byte, and `Test-ReinstallOverOlderBuild.ps1` also passes.

### Added

- **Windows: any resolution, not only the listed ones** (2026-09-30, at the maintainer's
  request: "make the choose resolution arbitrary ... macOS already achieved arbitrary
  resolution ... look at the pull request and how it did it"). The patcher's third step lists
  this display's size first, then the 66 listed sizes, and ends with **Custom size…**, which
  takes any size from 640x480 up that the finished sets reach -- shapes from 4:3 to 32:9 --
  and otherwise says which heights they reach at that shape. A listed size installs as
  before. Any other size installs the nearest listed set (the nearest height, then the
  nearest shape, the Mac installer's rule) with its `.gui` files blended from the finished
  sets around it, the Container widened and the Controller Layout screen laid out for the
  size: `src/patcher/GuiBlend.cs`, the C# of the Mac's `macos/tools/kmrp-guiblend.c`, over
  the same table (`tools/build_gui_blend_table.py`, embedded gzipped as `Kmrp.guiblend`,
  `build_kmrp.ps1` step 4a). The engine needs nothing new: every value `ResolutionPatch`
  writes follows the height, and the five map fields the catalogue carried are computed
  with the catalogue's own formula (`ResolutionChoice.ForSize`, from
  `tools/analyze_resolution_guis.py`), which every one of the 66 listed rows equals. The
  command line (`--apply`, `--in-place`) takes any such size too. `Test-GuiBlendHelper.py`
  runs on Windows (the helper built with LLVM clang) and requires the installer's blend,
  through its new `--derive-gui`, to equal the helper's byte for byte: it did at 369 sizes,
  300 of them random, and both refused the same 7. `Test-InstalledOverride.ps1` installs
  three sizes with no set. **Played** at 1600x1024, a mode the test monitor offers and no set
  has (between the 4:3 and 16:10 families), fullscreen, on GOG's executable in a scratch copy
  of a GOG install: KMRP applied in memory (91 of 91 runs), and the main menu, character
  generation (class, the hub, portrait), Load Game and the game itself on Manaan laid out
  with the blended menus. Windowed at 2560x1200 the engine's render window stayed 800x600 at
  the intro in that copy, which was not pursued; fullscreen at such a size needs a mode the
  display offers. The installer of these changes, `EE0CF629…` (159,756,800 bytes, with the game found in
  step 1 and the KPM option removed, below), passes all nine Windows suites:
  `Test-LargeAddressAware.ps1` (38), `Test-InstalledOverride.ps1` (1,963, with the three
  sizes without a set), `Test-KpmEdition.ps1` (165), `Test-ControllerSupport.ps1`
  (173), `Test-ReinstallOverOlderBuild.ps1` (38), `Test-MovieResolution.ps1` (36),
  `Test-DpiCompatibility.ps1` (16), `Test-NvidiaPresentMethod.ps1` and `Test-UpdateCheck.ps1`.
- **GOG's own `swkotor.exe`** (2026-09-30, at the maintainer's request: "the only two that
  exist is GOG and Steam"). GOG's v1.03 (`9C10E045…`) is the editable 1.03 build with the 16
  bytes of `Hellspawn Reborn` at FILE `0x000AC0`, header padding nothing reads, zeroed:
  zeroing them in the editable build gives GOG's SHA-256 exactly (measured 2026-09-30; until
  then KMRP had no copy and refused it by hash). The installer knows the three builds by hash
  (`GameExecutable`), GOG's also with the 4 GB flag set (`01B80825…`, computed by setting the
  flag), and on GOG's sets the flag as on the editable build and names GOG's file in
  `patch_config.toml`, `kpm_install_state.json` and KPM's backup record. `--apply` normalises
  GOG's file to the editable build by putting the watermark back; gold's fifth section header
  lands on those bytes anyway, so both give the same output. KMRP's four `.kpatch` files list
  it as `kotor1_gog_103`, the static 4 GB hook included. `Test-LargeAddressAware.ps1` Case 6
  makes GOG's file from the editable build, requires GOG's hash, the same `--apply` output,
  the flag, KPM's records naming GOG's file and an exact restore, and refuses another byte in
  that padding (38 checks pass). In game: that file, in a scratch copy of a GOG install folder,
  installed at 1600x1024 (the executable became `01B80825…`), started with KMRP applied (91
  of 91 runs), was played to the Manaan save, and restored to `9C10E045…` byte for byte.

- **One installer for the editable and Steam executables, on KOTOR Patch
  Manager's runtime** (2026-09-29, at the maintainer's request: "build its own
  KPM launcher that accepts the editable version and the Steam version ... just
  do patch and then I can start the game normally"). KMRP's installer no longer
  writes KMRP into `swkotor.exe`. It installs the KPM edition's files -- the data
  file, SDL, Override, the INI -- plus KOTOR Patch Manager's runtime, laid out as
  KPM's own proxy deployment lays out a game folder: KPM's `binkw32.dll` proxy in
  place of the game's (renamed `binkw32Hooked.dll`), `KotorPatcher.dll`,
  `patch_config.toml`, and KMRP's four patches' modules in `patches\`. The
  player starts the game as always, from Steam or `swkotor.exe`; the runtime
  loads KMRP's module, which applies the executable changes in memory, and the
  hooks. So both executables run the same bytes, and Steam's, whose DRM refuses
  a changed file, is supported without KOTOR Patch Manager. The details, the
  measurements and what was rejected are in
  [docs/kpm-edition.md](docs/kpm-edition.md), section 1a:
  - **The runtime is built from the submodule**, `third_party/Kotor-Patch-Manager`
    at `17fd051` -- since that evening FTD's `widescreen-patch`, first
    `9884466` (the same tree), then `71ac5fa` (new patches, the runtime's
    sources unchanged), both of which build the same bytes -- by the new
    `src/kpm-runtime/build.cmd`, which
    `build_kmrp.ps1` runs: `KotorPatcher.dll` and KProxy's `binkw32.dll`,
    statically linked, since KPM's own build needs the Visual C++
    redistributable. It waits for SteamStub to decrypt before patching.
  - **Each patch's config section is generated** by `tools/build_kpatch.py
    --config-dir` from the same hook table as its `.kpatch`, and checked against
    it; the installer joins the chosen ones under the executable's hash. The
    options choose the patches: controller support adds `kmrp-controller`, the
    marker fixes `kmrp-map-notes`; `kmrp` and `kmrp-movies` always go in.
  - **On the editable build the one change to `swkotor.exe` is the 4 GB flag**,
    set and cleared by the installer and checked by hash; Steam's is never
    changed.
  - **It replaces an earlier KMRP install**, which wrote `swkotor.exe`, with that
    install's own restore and backups first; with a damaged backup it refuses
    and changes nothing.
  - **KMRP for KPM is part of it** (later the same day, at the maintainer's
    request: "we should remove the for kpm version because this is already the
    standard version"). The installer installs for KOTOR Patch Manager -- the
    KPM edition's install, no runtime, `swkotor.exe` untouched, and the player
    ticks KMRP's patches in KPM -- when the new *KOTOR Patch Manager* option in
    Advanced Settings is on, or by itself when KPM's runtime is already in the
    game folder (`binkw32Hooked.dll`, `KotorPatcher.dll`, `patch_config.toml` or
    `kpm_install_state.json` this install did not write, or that has changed
    since). The first build of
    the day refused such a folder instead. The separate `KMRP for KPM.exe`, the
    `KPM_EDITION` compile and `dist\KMRP for KPM\` are gone; the four `.kpatch`
    files shipped in `dist\KPM patches\` with their README
    (`src/patcher/KPM-PATCHES-README.txt`, until then
    `KMRP-for-KPM-README.txt`). Advanced Settings has four rows now, 78 px each
    where three were 86, so all fit above the buttons.
  - **The installer is the one file** (that evening, at the maintainer's request:
    "cant we bundle it into the exe?"). It carries the four `.kpatch` files, their
    README and KPM's licence, and `dist\KPM patches\` is gone. For KPM's app to
    list KMRP's patches, the installer puts them in KPM's own patch folder, which
    it reads from KPM's settings (`%APPDATA%\KPatchLauncher\settings.json`), on
    either kind of install; when KPM has none, an install for KPM puts them in a
    `KPM patches` folder in the game folder and says so. Restore removes the ones
    it added while they are unchanged. A KMRP patch already in KPM's folder is
    brought up to this version and left on restore; a file of the same name that
    is not KMRP's is left alone. `--export-kpm-patches <folder>` writes the set
    out for sharing. `Test-KpmEdition.ps1` Cases 11 and 12 cover KPM's folder and
    the export, with a settings file whose path is escaped as KPM writes it; the
    six suites that install move KPM's own settings aside for their run, so a
    test never writes into a player's KPM folder. The installer that does this,
    `C4E01BB6…`, is 161,857,024 bytes, 425 KB more; all nine Windows suites
    passed on it, `Test-KpmEdition.ps1` with 171 checks. **Seen with KPM's own
    window the same evening**, on the maintainer's game: with KPM 0.7.1's
    settings naming the game's `patches` folder, a normal install put the four
    there (the manifest's `kpatch` rows, `created`), and KPM listed KMRP,
    Controller, Movies and Map Notes at 1.5.0 beside its own patches, with the
    game identified as "KOTOR 1.0.3". KPM's Apply was not part of that check.
  - **KPM's Apply keeps KMRP's proxy, fixed in KPM itself** (that night). KPM
    0.7.1 picks the deployment from its global *Use library proxy* setting alone,
    so with it off an Apply in KPM moved this install to injection, and the game
    started directly ran unpatched (0 of 37 hook sites, measured). The fix went
    upstream as
    [LaneDibello/Kotor-Patch-Manager#283](https://github.com/LaneDibello/Kotor-Patch-Manager/pull/283),
    merged the same night: KPM keeps the method a game's `kpm_install_state.json`
    records, both ways, on Apply and Launch. The installer records the proxy
    there, and now on Steam's executable too, where it wrote no such file before:
    KPM knows Steam's unchanged file by its hash, but on Steam only the proxy works.
    KPM's merged code read the file the installer writes over Steam's executable
    and kept the proxy with the setting off. So from KPM's first release after
    0.7.1 nothing has to be set; with 0.7.1 the player ticks *Use library proxy*
    first (README). Rejected the same night: having the installer turn that
    global setting on in KPM's own settings file. It would be obsolete with KPM's
    next release, and on 0.7.1 it would change the method for every other game
    KPM manages. The installer with the Steam state file is `8AB56A02…`
    (161,857,024 bytes); all nine Windows suites passed on it,
    `Test-ControllerSupport.ps1` now checking the Steam state file (173 checks).
  - **It hands its runtime to KOTOR Patch Manager** when KPM takes it over. KPM
    0.7.1 reads a game's installed patches from `patch_config.toml`, and this
    config is KPM's format, so KPM lists KMRP's patches as installed and lets
    the player add others. KPM knows a game only by its executable's hash, and
    CD 1.03 with the 4 GB flag is not one it knows, so on CD 1.03 the installer
    also leaves KPM two files: `kpm_install_state.json`, KPM's record that the
    executable was CD 1.03, and, just before it sets the flag, a backup of the
    unmodified `swkotor.exe` as KPM makes one (`swkotor.exe.backup.<time>` and
    its `.json`). KPM's Apply starts by restoring the newest backup, so it
    starts from the unmodified file and sets the flag itself, and its own
    backup, which its "uninstall all" restores, is the unmodified file.
    Measured with KPM 0.7.1's launcher, KMRP's four patches and KPM's Fair
    Pazaak Turn Order: with neither file (`5CCC1961…`) KPM refused every patch,
    "Game version: KOTOR Unknown", having already removed KMRP's runtime; with
    the state file alone, written by hand as `702034D8…` then wrote it, it
    applied them but backed up the flagged file; with both (`D25212D7…`) it
    applied them from the unmodified file. The game then ran from KPM's launcher
    and from `swkotor.exe` directly with all 91 runs, the 37 KMRP sites and Fair
    Pazaak's hook. KPM's "uninstall all" was read in its source and replayed by
    hand, not run in its window (the table is in
    [kpm-edition.md](docs/kpm-edition.md), section 1a). Once KPM's Apply has
    rewritten `patch_config.toml`, the installer treats the runtime as KPM's: a
    reinstall is one for KPM, and restore leaves the runtime, the modules, the proxy, the state file, the
    backup and the 4 GB flag in place. Found tracing that case through: a reinstall would otherwise have
    deleted the modules KPM had re-extracted byte for byte. `Test-KpmEdition.ps1`
    Case 10 covers it, and was run against the build before the fix
    (`D12C44F5…`), where it failed on exactly that: the modules deleted, the
    proxy undone, the 4 GB flag cleared. A `patch_config.toml` that is gone
    rather than changed is not a takeover -- KPM's "remove all patches" deletes
    it with the rest -- and gets the usual restore.
  - **Two ordering faults fixed before release:** a refusal could come after the
    previous install was already removed -- every check that can refuse now
    runs first -- and restore skipped K1DC in the KPM edition's build, so
    switching to it left K1DC behind. Both were found reading the code, not by a
    test; `Test-KpmEdition.ps1` Cases 8 and 9 were added for them and passed on
    the first build with the fix (`208C7344…`). They were not run against the
    build before, so they are not shown to catch the faults.
  - **Retired:** installing the gold image into `swkotor.exe`
    (`ApplyStandalone`), the standalone's runtime -- Saul0097's statically linked
    KPM runtime as an `.asi`, loaded by K1DC's `dinput8.dll` -- and its
    hand-written hook table (`ControllerOperations.BuildConfig`, a second copy
    of `kotor1.hooks.toml`). K1DC's loader now installs only with K1DC. The
    standalone's restore stays, for the upgrade. `--apply` still writes the
    gold image to a new file, as the reference the in-memory result is proved
    against.

  Seen in game on 2026-09-29 at 3440x1440, started as a player starts it: on the
  editable build, upgraded over the last standalone build (`061AD6A2…`), and on
  the maintainer's Steam test install through Steam. Both applied all 91 runs
  and hooked all 37 sites, and the memory matched the data file exactly (the
  table is in section 1a); the Steam folder was restored and checked against its
  backups afterwards. Not played beyond the menus on Steam.

  The builds of that day named here and in section 1a: `061AD6A2…`, the last
  standalone, which the upgrade was measured over; `D12C44F5…`, before the
  takeover fix; `208C7344…`, the first with the ordering fixes; `112CA755…`,
  while KMRP for KPM was still a separate installer; `5CCC1961…`, one installer,
  before the two files for KPM; `702034D8…`, with `kpm_install_state.json`; and
  `D25212D7…` (168,930,816 bytes), with the backup as well, the final one. On
  `702034D8…` and on `D25212D7…` all nine Windows suites passed; on the final
  one `Test-ControllerSupport.ps1` with 171 checks, `Test-KpmEdition.ps1` 148,
  `Test-InstalledOverride.ps1` 462 at all 66 resolutions,
  `Test-ReinstallOverOlderBuild.ps1` 38, `Test-MovieResolution.ps1` 36,
  `Test-LargeAddressAware.ps1` 23, `Test-DpiCompatibility.ps1` 16, the NVIDIA
  self-test 34 and the update-check self-test. The checks added for the backup
  were not run against a build without it, so they are not shown to catch its
  absence.

- **KMRP for KOTOR Patch Manager: a second edition, built from the same
  source** (2026-09-28, at the maintainer's request: "one source, two ways to
  build it"). The standalone installer writes KMRP's changes into swkotor.exe,
  which KOTOR Patch Manager (KPM) then no longer recognises, so KMRP could not be
  combined with KPM patches such as High FPS Fixes (issue #22). The KPM edition
  never modifies swkotor.exe:
  - **Four patches, one per fix** (split the same day at the maintainer's
    request: "Each fix is a different patch ... Not a bundle"):
    **`KMRP`**, required -- the widescreen interface and everything KMRP always
    does; **`KMRP Controller`**; **`KMRP Movies`** -- the movie display-mode
    operands, the aspect fit and the black movie window; and **`KMRP Map
    Notes`** -- Derslok's marker corrections, a manifest-only patch that KPM
    records and loads nothing for. KMRP requires nothing: it carries the
    texture, grass and save-game memory fixes itself, as the standalone does,
    and on the editable 1.03 executable sets the 4 GB flag with a static hook,
    so it conflicts with
    KPM's four patches that make the same fixes (no KPM patch requires them).
    The three add-ons require KMRP. The other conflicts are per patch: Map
    Texture Patch and Scaled Kotor with KMRP, Movie Patch with KMRP Movies only,
    Expanded Keyboard Control and Xbox Controls K1 with KMRP Controller --
    measured, not guessed: no other byte of any K1 patch KPM 0.7.1 ships
    overlaps KMRP's (`tools/check_kpm_overlaps.py`). Earlier that day it was two
    files, KMRP with and without its controller, and then four with KMRP
    requiring KPM's patches -- which Steam's executable could not satisfy.
  - **Steam's own `swkotor.exe` is supported** (at the maintainer's request,
    with a clean Steam install lent for testing). It is the editable 1.03
    executable's program behind SteamStub DRM: decrypted in memory, its code is
    the editable executable's byte for byte,
    measured at every byte KMRP changes. Its file is encrypted, so the installer
    carries the unmodified bytes it builds the data file from (91 ranges,
    `tools/kpm_originals.py`, proved against the gold delta and every resolution
    field) and writes the same data file for both executables. Steam refuses to
    start a changed executable, so there KPM must use its `binkw32.dll` proxy,
    KMRP applies after the game has started (about 460 ms in, pausing the game's
    threads while it writes), and the game runs without the 4 GB flag. The
    standalone now refuses Steam's executable with that explanation.
  - **The module applies the executable changes in memory** when KPM loads it
    (`K1KpmApplier.cpp`): gold's runs, and its eleven appended sections copied
    to memory it allocates -- their own addresses are taken by Windows in an
    unmodified process, measured -- with the 46 addresses that name them moved.
    Only KMRP's own copy applies, and it leaves out the Movies and Map Notes
    parts unless `patch_config.toml` shows those patches installed. All or
    nothing: every original byte is checked before any is written, and
    `kmrp-kpm.log` says why when nothing is applied. In the standalone edition
    it does nothing.
  - **`KMRP for KPM.exe`**, the same installer compiled with `KPM_EDITION`:
    Override, the resolution, DPI and NVIDIA settings, plus `kmrp-kpm.dat` --
    the final bytes, built as the standalone builds its executable, so no
    resolution rule exists twice -- and SDL beside the game. For the editable
    1.03 executable or Steam's.

  The relocation table is found twice by independent methods that must agree
  and proved by moving the code (`tools/kpm_relocations.py`); the `.kpatch`
  files are checked against KPM 0.7.1's install rules (`tools/build_kpatch.py`);
  and `Test-KpmEdition.ps1` proves, at 1920x1080, 3440x1440 and 1024x768, that
  the data file makes byte for byte the standalone's executable with all four
  patches, and the standalone's with its marker fixes off without Map Notes.
  **Seen in game on 2026-09-28** through KPM 0.7.1's own launcher in a scratch
  copy at 1920x1080, three ways -- all four patches; KMRP and KMRP Controller;
  KMRP, Movies and Map Notes -- each time with the running game's memory exactly
  the data file's for the patches ticked, at three different load addresses,
  and exactly the expected sites hooked (37, 35, 9). With KMRP Controller the
  pad drives the menus and skips movies; without KMRP Movies a movie switches
  the display to 640x480 as the unmodified game does, and with it plays at
  1920x1080, fitted. The first two-variant version was also seen in game: its
  main menu, HUD, Map and Inventory matched the standalone's captures. The
  final, self-contained build (`603DC45D…`) with only the four KMRP patches
  ticked: memory exact, the 37 sites hooked, and the 4 GB flag set by KMRP's own
  static hook, on disk and in the running game. **On Steam's executable**, in a
  clean Steam install the maintainer lent, a trial build of the same design
  applied 457 ms after the game started through KPM's proxy deployment, with
  memory exact and the 37 sites hooked; the main menu, character creation,
  Options and a movie matched the editable executable's captures. On
  2026-09-29 the final build did the same on that install: its installer left
  Steam's executable untouched and wrote the data file byte-identical to the
  editable executable's, and in game every change applied with memory exact
  (KMRP's code placed below the image this time), the 37 sites hooked, the pad
  driving the menus, and the screens matching again. Steam gameplay was not
  played, to keep the install's cloud save untouched. Not GOG yet, not KPM's graphical
  launcher, not played by hand. See [kpm-edition.md](docs/kpm-edition.md).
- **macOS: KMRP Installer, a window like the Windows patcher's** (2026-09-30). The Mac
  package is now `KMRP Installer.app` with the installer and everything it installs inside
  it, in place of `Install KMRP.command` and `Uninstall KMRP.command`, which ran the same
  script in Terminal. It is the Windows patcher's window, ported: the same colours, brand
  lockup and animated smoke header, the four-step card with its icons, the progress fill
  on the action button, Advanced Settings and the footer. Advanced Settings has Windows'
  two Mac-relevant options, the area map's marker fixes and controller support
  (`kmrp-mac.sh --no-controller` is new: no module, SDL or settings file), both on by
  default. Its icon, and the disk image's, is
  the Jedi crest from the lockup over "KMRP". The Mac download is a disk image,
  `KMRP-macOS-<version>.dmg`, whose window shows KMRP Installer, an arrow and Applications,
  in the installer's art direction; the build also makes a zip for sites that take only
  archives.
  Step 3 lists this display first (native, and half on a Retina display), then 34 Mac and
  external display sizes grouped by shape, and takes a custom size, which it checks the
  menu sets can reach. It runs `kmrp-mac.sh` and shows what it refuses. For macOS 10.13 and
  later, Intel and Apple Silicon. Restore Original and Start Patching were run through it on
  the live game at 3024x1964, and `Test-MacInstaller.py` passes on its payload. Not yet
  tried: a downloaded copy's first run through Gatekeeper (it is signed ad hoc, not by a
  Developer ID, so macOS asks the player to allow it) (`macos/README.md`, *The installer
  app*).
- **macOS: the installer runs its helpers from a copy without the quarantine flag**
  (2026-09-30). Gatekeeper kills a downloaded, flagged helper as it starts (exit 137,
  tested), and the app's own copy is read-only, so `kmrp-mac.sh` copies `bin/` to its work
  folder and clears the flag there. `status --brief` reports without hashing every
  installed file, for the app.

- **17 more resolutions, the sizes of current Mac displays** (2026-09-29): each display's
  default size and the pixel size it renders at on a Retina panel, from 1344x840 to
  4480x2520, listed under **macOS** in the launcher, 66 in all. Upstream ships no set for
  any of them, so each is derived: `derive_resolution` (`tools/derive_resolution_gui_set.py`)
  blends the upstream sets around it in aspect ratio and in height. Predicting each upstream
  16:10 set from the 4:3 and 16:9 ones this way puts every field within 1 px of the real
  one (`Test-ResolutionDerivation.py`; `docs/universal-resolution-math.md`). The Windows
  installer offers them because it embeds the same pool as the Mac port. Seen in play only
  on the Mac, at 3024x1964 and 1512x982; not yet built or run on Windows.

- **KMRP for macOS** (2026-09-29), for the Steam Aspyr build (`KOTOR_Exe` 1.4.0,
  `C1FCB8D3…6D71`), in [`macos/`](macos/README.md). The goal is a Mac build that cannot be
  told apart from Windows at the same resolution; `macos/WINDOWS-PARITY.md` tracks it
  Windows site by Windows site.
  - The same files as Windows: every resolution's menu set (the 49 Windows sizes and 17
    new Mac ones, `GROUPS["macOS"]`), pooled as the Windows installer pools them, with its
    fonts baked at `max(1, H / 720)`; for any other size the installer blends the `.gui`
    files from the finished sets around it (`tools/build_gui_blend_table.py`,
    `macos/tools/kmrp-guiblend.c`: 99.9% of fields within 1 px when a known set is predicted
    from the others) and takes the nearest set's fonts and art. The feat, power and skill
    icons are enlarged at install by a byte-identical port of `AbilityIconGenerator.cs`.
  - The engine: FTD's widescreen patch (a KotOR Patch Manager patch) is the base, with
    KMRP's engine fixes ported to it as K1–K8, plus K9, which makes a Retina display's pixel
    resolution a valid mode, and one setting, `UseGuiFileLayouts`, which turns its own
    layout off for pre-laid-out `.gui` sets. What the gold delta and the installer's
    per-resolution writes do beyond that is `macos/patches/kmrp-layout`: list-row, stack
    label, chain-row and popup sizes, list-box `PADDING` as a gutter (gold v11, v12),
    text-list rows, and the area map's canvas, overlay, marker positions and sizes.
  - On a Retina display the installer offers native resolution (3024x1964 on a 14" MacBook
    Pro) or half (1512x982, scaled up by macOS), or `--size` for any other. The mouse needs
    no fix at native: Aspyr's own conversion scales it once the mode exists.
  - Derslok's map-note corrections are a separate KPM patch.
  - `macos/kmrp-mac.sh` installs, uninstalls and reports, from a hashed manifest that also
    covers the three `swkotor.ini` keys it writes.

  Play-tested on a 14" MacBook Pro through Aspyr's launcher, fullscreen, at native
  3024x1964, installed by the installer: main menu, Load Game, HUD, inventory, abilities
  (skills, powers), journal, area map, options, the quit confirmation and a conversation;
  the same screens at half, 1512x982; and a blended size, 1352x878, windowed. Install and
  uninstall were tested against the live game and against a stand-in game for a listed and
  a blended size (`Test-MacInstaller.py`); the game and `swkotor.ini` came back identical.
  Store rows, the stack-count label, tutorial popups, pressing Play
  in the Steam client itself and any other display were not tested. See `macos/README.md`, *Coverage*.

  *Corrected 2026-09-29:* the first Mac build, the same day, laid out the vanilla menus with
  the widescreen patch's own runtime layout, wrote `NativeResolution`, `FontScale` and
  `FullWidthMenus`, and installed per-scale fonts and none of KMRP's `.gui` sets. It looked
  visibly different from Windows (4:3 menus, larger inventory rows, no feat and power row
  fix) and was replaced before release.

- **The skill icons grow with the Skills rows** (2026-09-29, Windows and macOS, at the
  maintainer's request: "the skills have small icons still"). The Skills tab's rows grow to
  42s, but the eight `isk_*` icons are 32x32 textures the engine draws one texel per pixel,
  so at 3024x1964 a 32 px icon sat in a 115 px row. `AbilityIconGenerator.cs` now also
  writes them, at `round(32s)` capped at 64: none at 720 and below, 44 px at 982, 48 at 1080,
  64 from 1440 up. They keep their vanilla proportion to the row until the cap. The Mac
  helper does the same; `Test-AbilityIcons.py` compares both byte for byte at ten heights
  and checks the sizes against the rule itself. Seen in game on the Mac at 1512x982 the
  same day: 44 px icons filling their frames. Not yet seen on Windows.

- **The Character screen shows A on Level Up and Y on Auto Level Up, and the
  granted-feats notice shows A on its OK** (2026-09-26, at the maintainer's
  request after a preview found neither had a glyph). The Character screen
  levels up on A and auto-levels on Y itself, with nothing focused
  (`0x006B2295`, `0x006B233C`), so both badges are unconditional; the buttons
  are drawn only while the member on screen can level up. Unlike every badge
  before them, these two stand on a filled button: their box is `dialog2`,
  uniform black at half alpha (read from `swpc_tex_gui.erf`). The build now
  composites a badge over such a fill (`backing` in
  `tools/build_controller_prompt_textures.py`), the module puts `dialog2` back
  whenever the badge is not shown, and the badges are sized like the screen's
  Close and Scripts badges rather than from their own 120 and 156 px buttons.
  The installer's re-placement for other languages slides a badge sideways;
  the columns it vacates now repeat the edge column, so a backed badge keeps an
  unbroken box. Every one of the 26,460 ordinary badges in the build has a
  transparent edge column, and a harness around the real `ShiftColumns` found
  40 of them byte-identical to the old shift at six distances. The notice is
  `skillinfo.gui`, "You have been granted the following feat(s) this level"
  (`CSWGuiSkillInfoBox`, vtable `0x00757940`); its dispatcher closes it on A
  whatever holds focus, so its OK carries a plain A. `Test-ControllerPromptAssets.py`
  checks the backed badges' fills, that everything but the glyph is exactly
  the backing, and that the glyph stays clear of the texture's edges.
  **Seen in game** in a scratch copy of the game at 3440x1440 with `128CDC79…`
  installed, on a copy of the maintainer's save levelled from 12 to 16 on the
  virtual pad alone (2026-09-26 and 2026-09-28): the badges on the Character
  screen, gone once no level is left; the level-up list, Attributes, Skills,
  Feats and Powers with their badges; the granted-feats notice with its A; and
  the "following power(s) have been recommended" notice, which Powers' Y opens,
  with the same A, since it is the same `skillinfo.gui` panel. Not played by
  hand.

- **The status summary shows the pad's A beside OK** (2026-09-25, at the
  maintainer's request: "just add the glyph to the journal entry popup"). The
  box that says "Journal Entry Added", "Item(s) Received" and the like has the
  A left of its OK while a controller is in use, placed as on the confirmation
  boxes: a disc the height of OK, a quarter of its size clear of OK's edge. A
  already pressed OK there; the panel registers OK's handler (`0x00624BA0`)
  for `0x27`. The box widens when one short line would leave no room for the
  A. The game's own `statussummary.gui` has no control for a badge, and KMRP
  does not ship that file, so the module adds one as the panel is built: a
  label loaded from `LBL_JOURNAL`'s definition without taking its place, put
  in the empty slot the file's missing ID 16 leaves in the panel's control
  array, and freed with the panel. The mechanism is in
  [custom-gui-controls.md](reverse-engineering/custom-gui-controls.md).
  **Seen in game on 2026-09-25** in the scratch copy, at 3440x1440 and
  1920x1080: the A left of OK while the pad is in use, gone while the mouse
  is, and A closing the box.

- **Every settings screen shows its controller buttons** (2026-09-25, from a
  play-test screenshot of Advanced Graphics: "add glyphs to all settings
  screens"). Y now presses Default on the nine screens that have one --
  Graphics, Advanced Graphics, Sound, Advanced Sound, Gameplay, Mouse, Feedback,
  Auto-Pause and Key Mapping -- and each Default carries a Y. No settings panel
  answers Y itself, so the module presses the button as a click does
  (`PressDefaultK1`). The five Y registrations the engine has on these screens
  are the gamma and volume sliders' change callbacks (`0x006E0190`,
  `0x006E0F50`), which only re-apply the current value. A follows the focus down
  both Options lists and onto the buttons that open another screen: Screen
  Resolution, Advanced Options, Mouse Settings, Key Mapping and Controller
  Layout. With a pad in use, the - and + of the focused row show the D-pad's
  left and right in their place: Difficulty, Texture Quality, Anti-aliasing,
  Anisotropy, EAX, and every row of Attributes and Skills. Their own art comes
  back when the row loses focus or the mouse is used. Portrait's arrows and
  Pazaak's wager show them all the time, since they act whatever holds focus,
  and the wager also gets A on Wager and B on Quit. That is 30 badges and 42
  arrow glyphs a resolution, for each controller family.
  `Test-ControllerPromptAssets.py` checks every arrow's art, size and centring,
  and which side each glyph lights. This reverses the 2026-09-08 rule that
  Default takes no badge, which held while no controller button pressed it.
  **Seen in game on 2026-09-25**, from screenshots of a scratch copy of the
  game at 3440x1440 with `D407BF3A…` installed, driven by the virtual pad
  (`testing/controller/virtual_pad_server.py`): every Default's Y, the A on
  the focused Options entry, Screen Resolution and Mouse Settings, the D-pad
  glyphs on Difficulty, Texture Quality, Anti-aliasing, Anisotropy, EAX,
  Attributes, Skills and Portrait, the arrows' own art back on rows without
  focus, and Y resetting Advanced Graphics to the engine's defaults. The
  wager and the other controller families were not seen, and nobody has
  played it by hand yet. **Correction, 2026-09-28:** the D-pad glyphs on the
  - and + are gone again at the maintainer's request, and the arrows keep the
  game's art (under Changed). The badges, and Left and Right changing the
  value, stay.

- **X disengages and Y cancels the last queued action, in combat**, each with
  its badge on the HUD. The engine has both buttons: Disengage (`BTN_CLEARALL`)
  and a "clear one" button over the action queue (`BTN_CLEARONE`). The second
  calls `OnCombatYButton`, which removes the last queued action and, once none
  is left, clears everything -- the Xbox build's Y in combat, by its name. On
  PC they took a mouse click; nothing routed a button to them. Now the pad
  presses them through the engine's own click handlers, so a press is exactly a
  click, first-time tutorial included, and only while the button is on screen.
  - **X** disengages: combat mode off and the whole queue cleared, as the
    on-screen button does.
  - **Y** removes the last queued action; pressed again with the queue empty,
    it clears everything too.

  An X badge beside Disengage and a Y beside the queue show only while those
  buttons do, and only with a pad in use, in all four controller families. At
  every resolution they are placed from the buttons themselves, and
  `Test-GeneratedGuiGeometry.py` checks their size, placement, and that they
  cover no button or queue icon at all 49. The Controller Layout screen now
  reads "Disengage / Menu action" for X and "Undo action / Menu action" for Y,
  where both said "Screen action". **Untested in game.**
- **Controller glyphs on every character-creation and level-up screen**
  (issue #21). There are 42 badges in all four controller families, on class
  selection, Quick or Custom, both step lists, Portrait, Attributes, Skills,
  Feats, Name, the level-up list and Powers:
  - **B** is Cancel or Back;
  - **Y** is Recommended, or Random Name on Name;
  - **X** is Feats' Add Feat and Powers' Select. Feats' own A and X are the
    other way round, and the module swaps them there, at the maintainer's
    request after a play-test screenshot, so every screen has A on OK;
  - **A** follows the focused step on the step lists, and sits on each other
    screen's own A button.

  Every glyph is a button the screen's own dispatcher answers; the handler
  addresses are in the module's tables. Tags, indices, empty fills and widths
  were checked in all 49 archives before the targets went in. The Quick or
  Custom, step-list and Portrait screens were also missing from the module's
  menu-panel list, so no badge could have shown there. **The D-pad now picks
  portraits** on the Portrait screen, as LT and RT already did. The class
  portraits and the +/− arrows carry art and take no badge. A pad still cannot
  type a name; Random Name works. The full table is in
  [controller-prompt-specification.md](docs/controller-prompt-specification.md).
  **Seen in game on 2026-09-25**, in the same scratch copy, on every
  character-creation screen; level-up and Powers were not reached. The notice
  Feats opens with, "You have been granted the following feat(s) this
  level", has no badge on its OK.

- **The installer's window says v1.5.0.** Its label was a hardcoded `"v1.0.0"`,
  a second copy of the version that did not follow `PatchVersion` to 1.5.0. It
  is derived from `PatchVersion` now.
- **The installer says when a newer KMRP is out.** When its window opens, it
  asks GitHub once, in the background, for the repository's latest release. If
  that release is newer than the installer, a dialog offers **Download**, which
  opens the [Deadly Stream page](https://deadlystream.com/files/file/3096-kmrp-kotor-modern-restoration-patch/), and **Skip version**.
  A switch names the version on offer, *Don't remind me again for 1.6.0*. It
  stops that one version from being offered again, whichever button closes the
  dialog; a later one still is, and nothing turns reminders off for good. The
  first layout was replaced the same day as unintuitive: a plain **Skip**, and
  a switch titled only *Don't remind me again*. The version turned off is
  remembered as `skippedUpdate` in
  `%LOCALAPPDATA%\KMRP\settings.json`.
  - **What it sends:** one HTTPS request carrying only the User-Agent GitHub
    requires, `KMRP/1.5.0`. The command-line modes never make it.
  - **What it reads:** only the tag name, digits and dots. The Download link is
    fixed in the installer, never taken from the answer.
  - **Failures:** it gives up after five seconds. Any failure is silent:
    offline, rate limited, or a tag that is not a version.
  - It never appears while a patch or restore is running.

  Releases must now be tagged with the public version. On 2026-09-25 the 1.0
  release moved from tag `v2.10.0`, its internal number, to `v1.0.0` on the
  same commit, because 2.10.0, read as a version, is later than 1.5.0, and every
  1.5 player would have been offered 1.0. `Test-UpdateCheck.ps1` checks the tag
  parsing, the comparison, the remembered version, and that case. Asked live,
  GitHub answered 1.0.0, and the check stayed quiet. **The dialog has been drawn
  to an image, not seen over the real window, and its Download has not been
  clicked.**

- **Rumble modes, Off, Original and Enhanced, with haptics beyond what
  shipped.** **Felt on an Xbox pad on 2026-09-25 and judged right**, after four
  pad tests that tuned it; what was and was not covered is listed in
  [controller-rumble.md](docs/controller-rumble.md). A single
  mixer in the controller module (`K1Rumble.cpp`) now plays every rumble,
  BioWare's included. It takes each motor's maximum across everything playing,
  and it records what kind each rumble is:
  - **Original BioWare rumble.** The shipped mappings, unchanged: the grenades,
    the Stomp footsteps, Force Choke, Push and Wave, the terentatek, the
    Korriban ceiling and obelisk, and the Endar Spire.
  - **Restored cut BioWare rumble.** Rows 0 `LightSaberOn` and 21 `Whirlwind`,
    which nothing shipped fires. They now play while the controlled character
    holds a lit saber, and while it is caught in Force Whirlwind. These
    attachments are KMRP's; what fired the rows on Xbox is not known.
  - **KMRP Enhanced haptics.** 25 patterns of KMRP's own, named `KMRP_…` and
    numbered from 100:
    - melee hits, a saber's or any other weapon's, felt as the blow lands;
    - saber ignition and retraction, hits (a swing that meets nothing is
      silent), parries, deflections and the saber feats;
    - blaster recoil by weapon class, for the controlled character only;
    - damage received, scaled by the share of health it took and merged within
      50 ms, and death;
    - lightning, drain, Force buffs and stun;
    - droid explosions, the poison and adhesive grenades, rockfalls, and the
      space-laser strike;
    - the Rancor's death, on BioWare's Rancor row.

    None of it existed on Xbox.

  Every one-shot pattern holds its peak for 100–180 ms and runs 0.3 s or more,
  because the first combat test showed shorter ones reach the pad but are not
  felt. Enhanced plays BioWare's positional rumble -- grenades, Force Push, the
  Stomp footsteps -- measured from the controlled character rather than the
  engine's sound listener, reaching three times BioWare's cutoffs under 10 m
  (grenades 15 m instead of 5 m), and fading with distance to nothing there.
  Original leaves it to the engine, full strength inside the 2DA's cutoff, as
  vanilla does. Rumble is silent in menus, pause, fades and load screens, and
  stops on death.

  `kmrp-controller.ini`, beside the game, sets Mode, Strength (0–100%),
  SaberHum (0–100% of BioWare's hum level, default 6), SaberHumPulseMs
  (default 100), SaberHumPeriodMinMs and SaberHumPeriodMaxMs (default 500 and
  2000; the gap before each pulse is drawn at random between them, as settled
  in the third pad test), and Debug. The first pad test
  (2026-09-25) found BioWare's hum at its full 0.20 far too strong. The second
  found even an Xbox pad's weakest steady vibration, 1% of full power, too
  strong, so the hum now pulses that level by default. The installer writes it once and never overwrites an edited copy.
  `Debug=1` logs every rumble event to `kmrp-rumble.log`. It defaulted to 1 in
  the hardware-test builds and is 0 since they passed.

  There are eight new hooks. One of them declines `PlayRumblePattern`'s own
  queue, so the mixer alone drives the motors. All eight pass
  `check_hook_stolen_bytes.py` and `check_patcher_hook_table.py`. All 170
  pattern arrays are in the compiled module byte for byte.
  `Test-ControllerSupport.ps1` passes, with a new case for edited settings, and
  so does `Test-ReinstallOverOlderBuild.ps1`.

  Deferred, with the reasons in
  [controller-rumble.md](docs/controller-rumble.md): critical hits, the Krayt
  dragon, doors, the swoop and turret minigames, damage types, and an installer
  or in-game control for the settings.

- **Rumble uses BioWare's own patterns, all 22 of them.** The rumble KMRP
  restored earlier ran on nine envelopes KMRP had authored, one for each index
  the shipped content fires, with every other index silent. BioWare's data was
  thought lost with the Xbox build. It is K1's `rumble.2da`, published by the
  OpenKotOR wiki ([rumble-k1.md](https://github.com/OpenKotOR/wiki/blob/main/wiki/odyssey-engine/2da/rumble-k1.md)), and the module now installs it
  verbatim:
  - 22 rows, 0 to 21, with their keyframes, sample counts and looping flags;
  - generated from that page by script, and validated row by row (counts match
    the filled cells, times ascend, magnitudes stay within 0 to 1);
  - checked in the compiled module, where all 78 arrays appear byte for byte.

  Every rumble the game fires now feels as it did on Xbox: the grenades
  (FragGenade), the Stomp footsteps (Heavy_step), Force Choke, Push and Wave
  (Critical_hit), the terentatek (Rancor), the falling ceiling on Korriban, and
  the Endar Spire's tremors (Endar_01, Endar_02). The row names match those
  indices, which identifies the table. The engine's three rumble entry points
  pass the index as data, so nothing is fired that content does not ask for;
  the two looping rows, LightSaberOn and Whirlwind, are fired by nothing
  shipped. How the envelope evaluator treats rows with an empty motor or a late
  first keyframe was read from its code before relying on it. **Not yet felt on
  a pad.**

- **2880x1620, the 49th resolution** (issue #16), for DSR at 2.25x on 1080p
  screens. High Resolution Menus has no layout for it, and its layouts are made
  by hand per resolution, so scaling one does not reproduce another. But
  2880x1620 is exactly halfway between two it does ship, 1920x1080 and 3840x2160,
  so `tools/derive_resolution_gui_set.py` interpolates every field halfway:
  - an extent upstream doubles comes out 1.5x;
  - one it holds fixed, such as the list prototypes, stays fixed;
  - a hand adjustment lands between its two values.

  The same method, run at a third of the way, reproduces upstream's real
  2560x1440 set: 87.6% of its 9,276 extent fields exactly and the rest within
  1 px, against 73.9% for plain scaling. It gets its own 2.25x font set. The
  installer's catalog check, the build's resolution count and the
  virtual-display profile now expect 49. **Not seen in play**, since no
  maintainer screen runs 2880x1620.

- **An A beside the highlighted dialogue reply** (issue #21), at the end of the
  reply's last line since the third play-test (below); it was first placed left of
  the reply's number, following the highlight like the main menu's A. It shows only
  while a controller is in use and replies can be picked, and it hides while a
  line plays, when A would skip it instead. Every resolution now ships
  `dialog.gui` to carry the label. Below 3440x1440 that is a vanilla-equivalent
  file rebuilt from the tuned 3440x1440 asset, differing from the game's own
  only in four colour floats in the seventh decimal. The art is the confirm
  boxes' A, in all four families. **Untested in game.** Two of its inputs --
  which field holds the highlighted row, and which space the row rects are in --
  are read from the disassembly, not measured. It writes a `dialog-geometry`
  line to `kmrp-layout-lifecycle.log` the first time each conversation shows
  replies, so one play-test confirms the placement or shows how to fix it.

  **That play-test (2026-09-25, 3440x1440) found it off screen.** The log
  confirmed both inputs: the rows are relative to the list, and `[panel+0x68]`
  and the list's own index agreed. But it read `placed=(-77,0,32,32)` for a panel
  at x 48, which is screen x −29. The rows are 3312 px wide in a 3344 px list,
  because the list's 32 px scrollbar sits on their left, and the A had been
  placed from the row's edge rather than from where the text starts. It is now
  placed just left of the text (list left + scrollbar width), clamped to the
  screen. At 1920x1080 the same rule gives the text start seen in a screenshot,
  48 + 16 = 64 px. **The corrected placement is untested in game.**

  **The second play-test (same day) still showed no A.** The log read
  `placed=(-41,0,32,32)`: correctly just left of the text, but at a negative x
  inside the dialogue panel, and the engine does not draw a panel's children
  outside the panel. Nothing left of the reply text can be seen, because at
  3440x1440 the text begins at the panel's own left edge; the screenshot shows
  the "1." starting at exactly that edge. **So the A now sits at the end of the
  highlighted reply's text**, which is where the maintainer asked for it. The
  engine measures the text itself (`CSWGuiText::GetIdealWidthAndHeight`, the
  function its tooltips use), once whenever the highlight or the replies
  change. The A goes a quarter of a glyph past the text, and a reply that wraps
  gets it on its last line. The log line now carries `textWidth=`. **Untested
  in game.**

  **The third play-test (same day, `AD3DC07D…`) showed the A mid-sentence**,
  over "of" in "Can you show me one of the visions again?". The log read
  `textWidth=320`, but the screen showed that line at about 600 px: the
  engine's measure read about 1.875 times short. **The A now sits at the end of the
  highlighted reply's last line.** That line's width is read from the layout
  being drawn: the text object's line lengths and the font's own glyph
  rectangles, at one atlas texel per pixel. The A is centred on that line,
  keeps the height of a one-line row, and sits an eighth of its size past the
  text. The log line now carries `lineWidth=`, `lines=`, `textScale=` and the
  render viewport. **Untested in game.**

  **The fourth play-test (same day) placed it at the end of the line**, and
  the maintainer asked for three changes. The gap is now half the badge; an
  eighth, with the art's rim, still touched the last letter. The badge sits
  half a text line lower, using the reply font's own `fontheight`. It is a
  quarter larger than a one-line row: 40 px at 3440x1440, against 32. The log
  line adds `lineHeight=`. **Untested in game.**

  **The fifth play-test (same day) found it low**, and the maintainer asked for
  "vertical lineheight based centering". Measured on that screenshot, the
  reply's capital tops and baseline sit 11 and 28 px into its 32 px line at
  3440x1440. So the letters' middle is 19.5 px down, and the A's middle was at
  32. The A is now centred on its line's letters: 5/8 of the line height below
  the top of the reply's last line, 20 px at 3440x1440. A reply's lines are
  centred in its row. The two builds before put the A's middle at half a line
  (seen as sitting high) and at a whole line (seen as low). **Measured in
  game on 2026-09-25** in the scratch copy, on Trask's first reply at
  3440x1440: the A covers rows 1206 to 1233, centre 1219.5, and the reply's
  capitals and baseline rows 1210 to 1229, centre 1219.5. Not yet played by
  hand.

  *Corrected 2026-09-25:* this entry, the code and commit `f423d03` blamed the
  text object's scale (`+0x40`), put at about 0.53. The next play-test's own log
  line read `textScale=1.0000`, so that is not the cause, and why the engine's
  measure read short is not established. The new placement does not depend on
  it. It reads the drawn layout, and the same log gave `lineWidth=435` and
  `470` for two replies. Whether the A then sat at their ends was not reported.

- **Menu and dialogue text is drawn at the size it was rendered at** (issue
  #16). Two players reported pixelated, aliased text, one at 1920x1080 and one
  at 3440x1440, which ruled out any single resolution being at fault. The font
  atlases were baked once at scale 3.0 and reused everywhere, with the
  per-resolution TXI rescaling `texturewidth` — and `texturewidth * 100` is what
  turns glyph coordinates into texels, so it matched the atlas's real width at
  3840x2160 and nowhere else. 1080p declared 512 px of a 1024 px atlas, 1440p
  declared 683. Every font TXI also carries `mipmap 0` and `filter 0`, so that
  resampling was point sampled: texels dropped rather than blended, which threw
  away the antialiasing the atlas had, and 1440p's uneven 1.5:1 ratio is what
  made strokes look ragged. Each resolution now ships atlases baked at its own
  scale, so one texel lands on one pixel and nothing is resampled. **The
  typeface is unchanged** — the same Old Republic and Arimo Medium as before,
  baked more than once. Adds about 15 MB to the installer;
  `Test-FontAtlasScale.py` asserts the one-texel-per-pixel invariant for every
  font at every resolution. 15360x8640 is the one exception and still resamples,
  because its scale-12.0 atlas is larger than the baker can produce.
  **Play-tested on 2026-09-25 at 3440x1440**, the second reporter's
  resolution: the text reads right. 1080p, the first reporter's, has not been
  checked in play.

- **The mouse stays inside the game window** on multi-monitor setups (issue
  #20). KOTOR steers the camera with mouse movement but never clips the cursor,
  so a wide enough sweep put the pointer on the next display and the camera
  stopped following. The cursor is now clipped to the game window's client area
  whenever KOTOR is the foreground window, and released on Alt-Tab, on losing
  focus, on minimise and on exit — a crash cannot leave it trapped, because the
  clip does not outlive the process. The game imports no `ClipCursor` of its
  own, so nothing in the engine is being overridden. It first shipped inside
  the optional controller component, so a player who declined that component
  did not get it; since 2026-09-28 it installs either way (under Changed). See
  [controller-support.md](docs/controller-support.md). Untested on real
  multi-monitor hardware: the maintainer has none to test on. Issue #20 was
  closed on 2026-09-28 on that basis, with a note asking anyone whose cursor
  still escapes to reopen it.

### Changed

- **The patcher's second step names the game version** (2026-09-30, at the maintainer's
  request: "drop the verify editable exe ... It should automatically say which one is it
  Steam or GOG ... or the editable one"). "2. Verify Editable EXE" is now "2. Detect Game
  Version": beside its badge it names what it found -- Steam, GOG or Editable -- and its
  subtitle says so ("The Steam version of KOTOR detected.") or which file it could not use.
  The recovery it grew into when the file was not the editable build, "Get Editable EXE" (a
  link to the Deadly Stream page) and "Check Again", is gone: every version KMRP knows is
  installed as it is, and the window checks again whenever it is activated. The room the
  card kept for it stays, so the window keeps its proportions (the Mac's copies them). The
  resolution list now starts at this display's size (`EnumDisplaySettings`, in pixels, since
  the patcher is not DPI-aware), where it started at 3440x1440.
- **Advanced Settings has no *KOTOR Patch Manager* option any more** (2026-09-30, the
  maintainer: "I feel like the kpm option in advanced settings is redundant now right?").
  It chose an install for KPM -- KMRP's files and data, no runtime, KMRP's patches ticked in
  KPM -- where KPM did not manage the game yet. The installer still chooses that install by
  itself where KPM's runtime is in the game folder, and anywhere else KMRP's own install is
  one KPM recognises and takes over when its Apply is pressed (`kpm_install_state.json`,
  the KPM-format backup, the `.kpatch` files in KPM's folder), so the option decided only
  who installed the runtime first. On Steam with KPM 0.7.1 it also left the runtime to KPM,
  which injects unless "Use library proxy" is ticked, and a game Steam starts then ran
  without KMRP. The saved `kotorPatchManager` key is no longer read or written.
  `Test-KpmEdition.ps1` now gives its for-KPM fixtures stand-ins for KPM's runtime, and its
  Case 9 checks that a settings file with the old key on changes nothing. Advanced Settings
  is back to three rows.
- **The patcher finds Steam's and GOG's KOTOR by itself** (2026-09-30, at the maintainer's
  request: "can we auto detect steam version if its there? cus macos can do that"). Step 1
  started at `swkotor.exe` beside the patcher or in the current folder, and otherwise asked
  for Browse. It now also looks where Steam installed app 32370 -- Steam's uninstall record,
  then every library `steamapps\libraryfolders.vdf` lists, at the folder its appmanifest
  names (`steamapps\common\swkotor`), as `kmrp-mac.sh`'s `find_game` looks on the Mac -- and
  then at GOG's registry entry for the game (`GameFolders`). The registry and Steam's own files
  are read; no drive is searched. On the test PC it found Steam's install in the first of
  three libraries (identified as Steam) and GOG's entry for the main game folder (the editable
  build); a harness listing `GameFolders.Installed()` was the check. **Browse** is unchanged.
- **The patcher header's smoke fades out before the header's bottom edge** (2026-09-30,
  `docs/windows-changes-from-macos.md` item 11, found on the Mac's port of the same code). The
  smoke and the motes are drawn only inside the header, and where the plume reached furthest
  they stopped on a straight line beside the card. Both are now multiplied by the Mac's
  `BottomFade`, a smoothstep from 1 at 70% of the header's height to 0 at its bottom. **Not
  yet watched on Windows.**

- **No release carries anything taken from the game any more** (2026-09-29, Windows and
  macOS, after an audit the maintainer asked for). Three things did:
  - the four hex frames list rows tile behind item icons (`lbl_hex`, `lbl_hex_3`,
    `lbl_hex_6`, `lbl_hex_7`, at `56s`), exported from the build machine's texture pack into
    every resolution's archive;
  - the tutorial popup's thirteen `tut_*` icons (`64s`), exported the same way;
  - `tutorial.2da`, the game's table with its `icon` column pointed at those copies, committed
    to the repository and shipped in `override-common.zip`.

  Both installers now make all eighteen at install from the player's own game:
  `src/patcher/GameArtGenerator.cs` on Windows and `macos/tools/kmrp-gameart.c` on the Mac.
  They read `TexturePacks/swpc_tex_gui.erf`, and `tutorial.2da` through `chitin.key` from
  `data/2da.bif`. `Test-GameArt.py` checks them:
  - the two are byte-identical at 48 heights, on both Mac slices;
  - an independent Python reference agrees;
  - every texture has the size the sets shipped (1,122 compared);
  - `tutorial.2da` is byte-identical to the file that was committed.

  One difference is deliberate. The build decoded the DXT5 sources with pykotor, which weights
  the eight-level alpha codes by i/7 instead of (i − 1)/7. The installers use the standard
  formulas, so at 1964 the colour is identical to what shipped and the alpha differs by up to
  36 on soft edges.

  If the texture pack or `chitin.key` cannot be read, none of the eighteen is installed and the
  game keeps its own: its small icons then tile in the enlarged popup, and its frames tile in
  the enlarged rows. On the Mac, a blended size now gets its icons at exactly its own `64s`
  instead of the nearest set's. The build also now refuses to ship the game's own font art.
  It never did, since all 18 fonts have KMRP atlases, but nothing enforced it.

  The same audit compared every image in both installers with the game's texture pack; nothing
  else is the game's art (THIRD_PARTY_NOTICES.md, *The game's own files*). The Windows side
  compiles as C# 5 against .NET Framework 4.8, checked on the Mac, but has not been built or
  run on Windows.

  *Updated the same evening, merging it into the Windows work:* built and run on Windows.
  The installer `4EEA6F04…` (161,432,064 bytes) carries none of the eighteen, checked in all
  66 archives, `override-common.zip` and the layout pool. `Test-GameArt.py`'s checks, run
  through a harness because the machine then had neither clang nor the .NET 8 SDK:
  `GameArtGenerator.cs` compiled with .NET Framework's `csc`, as the installer is, and
  `kmrp-gameart.c` built with MSVC for x64 (`/fp:strict`) made the same bytes at all 48 set
  heights, matched the Python reference at five, and `tutorial.2da` passed against pykotor.
  The x86 build of the helper was not compared: Bitdefender quarantined it each time it was
  linked, a false positive on a test build that ships in nothing. Installed in a scratch copy
  at 3440x1440, the eighteen files were byte-identical to that output, and in game the
  inventory drew each hex frame whole around its item. The tutorial popup's icons were not
  seen: no tutorial comes up in the save used. All nine Windows suites passed on
  `4EEA6F04…` with the same counts as on `D25212D7…`. The merge needed `GameArtGenerator.cs`
  in four more compile lists -- the resolution-site lister in `build_kmrp.ps1`, where the
  first full build stopped, the NVIDIA and update-check self-tests, and
  `Restore-TestNvidiaProfiles.ps1`, which every suite runs.

  Later that evening, with LLVM's clang and the .NET 8 SDK installed, `Test-GameArt.py`
  itself passed on Windows, the helper built as one x64 program
  (`testing/regression/native_helpers.py`): byte-identical to the C# at the same 48 heights,
  the Python reference and `tutorial.2da` as before. Its two comparisons with what the build
  shipped had nothing to compare, since the new archives no longer carry those textures; the
  Mac run against the older archives stands for them. Two things in the test had assumed
  macOS and were changed: the Python reference's temporary files, which Windows will not let
  a second writer open, and the helper's paths, now given with forward slashes, the only
  separator the helpers split on.

- **Turning controller support off no longer removes fixes that have nothing to
  do with controllers** (2026-09-28, at the maintainer's request). KMRP's
  runtime -- the KOTOR Patch Manager hook engine and KMRP's module -- installed
  only with the optional controller component, and so did every run-time fix
  it carries. A player who unticked Controller Support also lost the three
  memory-safety fixes (the texture-bucket overrun, the grass double free, the
  save-buffer leak), mouse confinement (issue #20), the black bars beside a
  narrow movie, and the status summary fitting KMRP's larger text. The runtime
  now installs on every patch, with its ASI loader:
  - **always:** the seven core hooks -- the movie window's two, the four
    memory-safety byte patches and the save-buffer hook;
  - **with controller support** (the default, unchanged): the controller's 30
    other hooks, 37 in all, the same table as before;
  - **without it:** two core stand-ins at controller sites instead,
    `CoreGuiFrameK1` (mouse confinement and the status summary's layout) and
    `CoreMovieFrameK1` (the movie bars), 9 hooks in all. Nothing that reads the
    pad, draws a prompt or rumbles is installed.

  The core hooks come first in `patch_config.toml`: KPM's runtime stops at the
  first hook that fails, so no controller hook can keep them from applying.
  Which hook belongs to which install is one new key, `install`, in
  `src/controller-native/kotor1.hooks.toml`; `tools/kmrp_controller.py` derives
  both sets from it, and `Test-ControllerSupport.ps1` checks both installs
  against it, and switching the option on an installed game both ways. The
  option's name and default are unchanged; the file names still say
  "controller", since renaming them would orphan older installs' manifests. A
  foreign `patch_config.toml` still skips the whole runtime, as it skipped the
  controller component before. **Seen in game on 2026-09-28** in the scratch
  copy at 1920x1080 with `C77F7640…`, read from the running game's memory:
  - **controller off:** of the 37 distinct hook sites, exactly the 9 core
    ones held a jump and the other 28 their original bytes. The bars beside
    the 4:3 LucasArts logo measured pure black (0) against the movie's own
    dark edge (about 12). The D-pad moved nothing on the main menu, and no
    badge showed. A 100x100 cursor clip set from outside was replaced by the
    game's own within half a second, which only the per-frame confinement
    does; with no game running the same clip stayed;
  - **controller on,** reinstalled over it: all 37 sites hooked, the D-pad
    moved the main menu's focus, and the cursor was confined as before.

  The status summary's layout without the controller was not seen: no box
  came up in that session. It is the same function the controller path runs.

- **Item icons sit in their slots at the game's own size** (2026-09-29, Windows and
  macOS, at the maintainer's request: "can we keep the same ratio for inventory items
  within their frame? I think they are too big now", then "normalize all of the HD pack
  icons to make them have the same size"). The game draws an item icon scaled to its slot,
  so what sets its size in the frame is how much of the canvas the picture fills.
  Measured at the half-opaque edge, the game's own 64x64 icons are all drawn to one size:
  a median of 39 px of 64, half of them within 37-41, and the same for armour, weapons and
  items. The HD Icon Pack's pictures span 0.56 to 0.95 of theirs, and the weapons' median
  is 0.82. The HD items therefore sat larger in their frames than vanilla's, and a robe's
  sleeves reached past the inventory's hex frame at 1512x982. The build's existing resample
  of the pack (192 to 160 px) now also sizes each picture to 39/64 of the canvas, centred
  (`ICON_PICTURE_SPAN`, `frame_icon` in `tools/prepare_universal_resources.py`). Measured
  in the shipped DXT5 files, all 351 are 96-100 px of 160, 232 of them exactly 98, and
  centred within half a pixel. Before, they ranged from 89 to 155 px. No picture loses a
  pixel: the build refuses one that would. The size of the files is unchanged, 8.6 MB.
  A rebuild of every resource with the change matched the previous one in every file but
  `override-common.zip`, and there in every entry but these 351. Seen in game on the Mac at
  1512x982 the same day: the robe inside its frame, and the arm band and shield clear of
  the frame's edge. Windows gets it from the next build that does not reuse resources;
  not yet seen there.

- **The - and + arrows keep the game's own art** (2026-09-28, at the
  maintainer's request: "I dont want the dpad leave the + and -"). Since
  2026-09-25 the focused row's arrows on the settings screens, every row of
  Attributes and Skills, Portrait's arrows and Pazaak's wager showed the
  D-pad's left and right in their place. The 42 glyphs a resolution are no
  longer built or installed, and the module no longer swaps them in; the
  installer is 4.3 MB smaller (`9736B41F…`). The D-pad still changes the
  value: Left and Right press the row's arrows as before.
  `Test-ControllerPromptAssets.py` now fails if any archive carries a D-pad
  arrow glyph (`kmr?dl_*`, `kmr?dr_*`). **Seen in game** in the scratch copy
  at 3440x1440: Gameplay's Difficulty shows the game's - and + with the pad
  in use, and D-pad right still took it from Normal to Difficult; at
  1920x1080 the same, and Skills' + keeps its art on level-up.

- **The Abilities screen's swap-tabs cue sits beside Close** (2026-09-25, at
  the maintainer's request). The X-and-arrows cue that says X cycles Skills,
  Powers and Feats sat past the last sub-tab, at the top. It is now in the
  bottom bar with the screen's other button prompts: a third of its height
  left of Close, centred on it, and the size it was. `add_subtab_swap_cue`
  places it from each resolution's own Close and refuses a spot over a
  button or another cue; all 49 resolutions place it, 6 to 108 px clear of
  Close.

- **The installer is 60.5 MB smaller**: 145,208,320 bytes, down from
  208,672,256. Explorer lists it as 141,805 KB instead of 203,782 KB; the
  maintainer asked why it had grown to "203 MB". It embedded all 49
  per-resolution archives, 118.2 MB, to install one. Most of their files are
  the same bytes at several resolutions: a prompt badge is drawn for its
  button's size, and many buttons are the same size at many resolutions. The
  archives held 27,342 files, and 11,930 of them were distinct. (MB here as the
  build prints it, 1,048,576 bytes. 29 MB of the growth came with the
  character-creation badges, `189DF101…` above.)

  The installer now embeds one pool, 57.7 MB, holding each distinct file once
  and an index per resolution. A new build step makes it
  (`tools/pack_resolution_layouts.py`), and the installer rebuilds the chosen
  resolution's files from it (`GuiPool` in `src/patcher/KmrpPatcher.cs`). What
  reaches Override does not change. Three checks hold it there:
  - **At build time**, the packer rebuilds all 49 resolutions from the pool. It
    stops the build unless each has its archive's names, in its archive's
    order, with the same SHA-256s. It was proved on five kinds of damage planted
    in a pool, and stopped on each: a changed object, a missing object, an index
    line pointing at another object, an index missing its last file, and two
    names swapped. Two runs over the same archives give the same bytes.
  - **At install time**, each file written from the pool must match its
    object's name, the first 16 hex digits of its SHA-256. Otherwise the install
    stops before replacing anything. A prompt badge moved for the player's own
    `dialog.tlk` is exempt, since it is meant to differ.
  - **Through the real installer**, the new `Test-InstalledOverride.ps1`
    requires a fixture's Override to hold exactly the files of
    `override-common.zip` and the resolution's archive, byte for byte. It also
    requires Override to be empty after restore. It passed at all 49
    resolutions on `4EF3C181…`, and at 3440x1440 on `DB9D7A08…`, which still
    embedded the archives. With one byte of `abchrgen.gui` changed in a copy of
    the archives, it failed and named that file.

  The old and new installers were also compared directly, once, at 3440x1440.
  That fixture had the texture pack, and a copy of `dialog.tlk` with its 55
  prompt labels lengthened. So 420 badges were moved and 302 ability icons
  were generated, the two paths a plain fixture never reaches. Both installers
  wrote the same 1,714 files, the same patched executable and the same
  Override manifest. The new installer then upgraded the old one's install to
  those same files. It restored both fixtures to the clean
  executable and an empty Override.

  The archives stay in `build\kmrp\resources`, where the Python checks read
  them. The pool is written one folder up, as
  `build\kmrp\resolution-layouts.zip`, so no check that globs the resources
  folder picks it up. One side effect: an installer missing its interface files
  now also removes the backup folder it has just made, rather than leaving it
  to block the next attempt. The files are now opened inside the install
  transaction rather than before it.

  Not done: a solid archive. It would also shrink files that are close but not
  identical, such as one badge a pixel wider. But the installer is .NET
  Framework, which reads Deflate and nothing stronger, so it would need a
  decoder shipped inside it. Its saving was not measured.

### Fixed

- **The target's action buttons cut off, at every size but 3440x1440** (2026-10-01; a
  tester's screenshots at 1920x1200, Windows and the Mac alike). The engine clips the target
  menu at the name box's right edge (`LBL_NAME`). Since 2026-09-05 the name strip has been
  scaled by height while the buttons kept High Resolution Menus' width-scaled places, so the
  second and third button reached past it (250 px against 377 at 1920x1200). The whole target
  menu now follows one rule, `target_menu_extents` in `tools/apply_gold_hud_proportions.py`,
  from the play-tested 3440x1440 HUD: the strip at `max(1, H/720) / 2`, the buttons and their
  icons 1.5 times that (the maintainer, in play at 1512x982), centred under the bar and 8
  gold pixels below the health line, the bar widened only where the buttons need it. 3440x1440
  itself, whose HUD is gold's own file, gets the same. Gold's first slot had its up and down
  arrows swapped, a slip of its hand editing; read the right way up. `Test-GeneratedGuiGeometry.py`
  checks every target control at all 66 sizes and that no button ends past the name box.
  Seen in play at 1512x982 on the Mac (an enemy, a door); not yet on Windows.
- **macOS: A on a door did nothing after an action slot had the focus** (2026-10-01, in play).
  The action bar's focus outlives the target: a slot focused on an enemy stayed focused on a
  door, which has no actions there, and A pressed the empty slot while the world's default
  action was declined (76 such presses in one session's log). A focused slot now holds A
  only while it can act (`hud.cpp`, `ActionBarFocused`). Windows' `IsActionBarFocused` makes
  the same test (`docs/windows-changes-from-macos.md`, item 18).
- **Windows: the same for A after a stale action-slot focus** (2026-10-01, from the Mac). A
  uses a focused action slot, and the world action is declined, only while that slot can act
  (`IsActionBarFocused`, with `IsActionButtonSelectable`, the D-pad's own test); B still lets
  go of any focused slot (`KmrpActionBarHeldK1`). Not seen in play on Windows.
- **macOS: the installer patches to the resolution macOS is set to** (2026-10-01; the
  maintainer: "I want it to patch to the currently running resolution"). On a Retina display
  it chose the pixel size (3024x1964 on a 14" MacBook Pro), which a tester reading 1512x982 in
  System Settings took for a wrong guess. The current resolution is now first and chosen; full
  Retina sharpness is the second choice (`--resolution current|native`; `half` still works).
- **Credits** (2026-10-01, the maintainer): KMRP's Windows patches are RaymanGT's; the Mac
  patch, `kmrp`, is RaymanGT's and FTD's, who laid its foundation. FTD's own widescreen patch
  manifest also names J and Vriff.

- **macOS: KotOR Patch Manager's own window over KMRP** (2026-10-01; built and run on a Mac
  with KPM 0.7.1, the current release, `KotorPatchManager-macos-arm64-v0.7.1`). Four fixes
  found by doing it:
  - KPM 0.7.1 refused `kmrp.kpatch` outright: the controller's movie hook took its argument
    from `rbp-0x4b0`, a parameter source added to KPM after 0.7.1. It now takes `rbp` and the
    handler subtracts `0x4b0`; all four builds pass 0.7.1's own KPatchCore (`LoadPatch`,
    `ValidateHooks`, no overlaps). A and Start still skip movies (the maintainer, in play).
  - KPM's Apply empties `patches/` and puts back only each patch's module, so the controller's
    `kmrp-sdl3.dylib` there was deleted and the pad fell back to Apple's GameController. SDL
    now goes beside `KOTOR_Exe` and the module looks there after its own folder, as Windows
    does (`K1ControllerBackend.cpp`).
  - Uninstall after that Apply took KPM's runtime half out: it found a takeover only from
    `patch_config.toml` changing, and KPM writes it byte for byte as KMRP does (as it does
    `kmrp.dylib`), while `KOTOR_Exe`, `KotorPatcher.dylib` and `kpm_install_state.json`
    change. A takeover is now any recorded runtime file changed, except a `KOTOR_Exe` back to
    the untouched game. The maintainer's install was put back by hand, the leftovers kept in
    `~/KMRP-mac-backup/2026-10-01-kpm-takeover`.
  - With KMRP KPM's only patch, uninstall now also removes KPM's runtime as KPM's own Remove
    would (`addresses.db` included), leaving the untouched game and nothing to untick in KPM;
    beside another KPM patch it is as before. Windows does neither yet
    (`docs/windows-changes-from-macos.md`, item 16). (*It does both since the same day:
    below.*)

  KPM's settings are in `~/Library/Application Support/KPatchLauncher/settings.json` on the
  Mac (KPM 0.7.1 is .NET 8; seen 2026-10-01), one of the two places the script reads.
  `Test-MacInstaller.py`'s round 6 now does both takeovers as KPM 0.7.1 was seen to: 0
  problems. In play: KPM's Apply and launch, then Steam's launch, both ran the game.

- **Windows: uninstall after KotOR Patch Manager's takeover, as on the Mac** (2026-10-01,
  `docs/windows-changes-from-macos.md`, item 16). A takeover is found from any runtime file
  the install recorded having changed, not `patch_config.toml` alone; the game's own
  `binkw32.dll` back over the proxy is not one. With KMRP's patches all KPM has (its config,
  its state file's patch list and `patches\`), Restore removes KPM's runtime too, as KPM's own
  removal would (`addresses.db` and `sqlite3.dll` included), and puts back the untouched
  `swkotor.exe` from KPM's newest backup or by clearing the 4 GB flag, so nothing is left to
  untick in KPM; with another patch in KPM's list the runtime is left to KPM, as before. A
  reinstall over a takeover still installs for KPM and keeps its runtime.
  `Test-KpmEdition.ps1` Cases 10b and 10c; then KPM 0.7.1's own Apply (its command line, not
  its window) on a copy of the game: KMRP alone with injection and with the proxy, and beside
  Fair Pazaak Turn Order, each followed by KMRP's restore, all as above; the game ran with
  KMRP's 95 of 95 runs each time. Fair Pazaak has no module, so only KPM's state file showed
  it was there.

- **macOS: KotOR Patch Manager handled as on Windows** (2026-10-01, the maintainer: "It should
  do the same with kpm as windows"). KMRP's own install now leaves KPM's records as the
  Windows installer does: `kpm_install_state.json` with KPM's identity for the Aspyr build, a
  copy of the untouched `KOTOR_Exe` in KPM's backup format, and `kmrp.kpatch` (now in the
  package, declaring a conflict with FTD's two patches, which it carries) in the patch folder
  KPM's settings name, so KPM recognises the install and can take it over; uninstall then
  leaves KPM's runtime to it. With KPM patches installed that are not FTD's, KMRP installs for
  KPM instead of refusing: the menus and settings, `KOTOR_Exe` and KPM's files untouched,
  `kmrp.kpatch` for the player to tick. An install of FTD's patches alone is still replaced.
  Written on Windows: the script's syntax and its KPM functions checked under WSL's zsh (18
  checks); `Test-MacInstaller.py` extended for it. Built and run on a Mac the same night (the
  entry above).

- **Windows: message popups fit their contents, and the granted popup's rows look like the
  inventory's** (2026-09-30; the Mac did both first, `docs/windows-changes-from-macos.md`,
  items 1 and 10; the maintainer: "you didnt apply the quit game fixes we did on macos").
  Both are the Mac's layout-patch code ported to KMRP's module, which every KMRP patch
  loads, as three detours installed with or without the controller option: the popup fit
  (`K1PopupFit.cpp`, at `FixMessageLabel`'s end, `0x006258E2`) and the granted popup's
  rows (`K1GrantedPopup.cpp`, after its fill hands the rows to the list, `0x006CE0B0`, and
  before each row gives its text its rect, `0x006AB9D5`), with every offset read from the
  Windows executable. Seen in play at 3440x1440: the Exit Game box ("Do you really want to
  quit?") 657x272 px and centred, the Attributes and Skills tutorials and the Solo Mode
  prompt fitted and centred, and the recommended-feat popup cut to its one row with the hex
  as tall as the text frame and the text inside it. `KMRP.kpatch` carries 10 hooks, 40 in
  all four. Installer `17EE496D…`. All nine Windows suites pass on it, `Test-ControllerSupport.ps1` checking the new hooks against the module's exports and KMRP's patch configurations.

- **Windows: the Options check boxes scale with the resolution, and the Feedback list's rows
  with them, on both platforms** (2026-09-30; the Mac scaled the check boxes first the same
  day, `docs/windows-changes-from-macos.md`, item 13). The Options toggles (Gameplay,
  Feedback, Auto-pause, Graphics, Advanced Graphics, Mouse, Advanced Sound) drew their
  circle in a fixed 25x25 square, 2 px below the middle, with the label 30 px in, at every
  resolution (`CSWGuiOptionsCheckbox::SetExtent`, `0x006DE000`). The installer now writes
  `25s`, `2s` and `30s` there: the square's operand in place, the drop's signed byte in
  place, and the label's two signed-byte operands, which `30s` outgrows above 3048 px tall,
  replaced by a jump into the 15 bytes of padding after the function, where they take 32-bit
  operands. Read back from the installer's `--apply`: a 50-px circle, 4 below the middle,
  the label 60 px in at 3440x1440; 38, 3 and 45 at 1920x1080; vanilla's at 720 and below.
  Seen in play at 3440x1440: in Gameplay, Auto-pause and Graphics each circle is 50 px in its
  120-px toggle. In the Feedback list they overlapped, 50-px circles 44 px apart: its rows
  are check boxes too, built at the height of `LB_OPTIONS`'s row template, 43 in every set,
  which the runtime row scale does not reach, so they had stayed 43 px at every resolution.
  The Mac's patch does the same there (68-px circles in 43-px rows at 3024x1964). The
  resource build now scales that template, `round(43s)` (`scale_listbox_padding.py`,
  `FEEDBACK_LIST`): 86-px rows at 3440x1440, nine circles 87 px apart, all nine options on
  screen, measured in play. And at the maintainer's request ("move the points more to the
  right", the scrollbar left where it is) the list's gutter beside its scrollbar is 16 x
  font scale, where it was 6: the circles 36 px from the scrollbar at 3440x1440, where they
  were 16, the scrollbar unmoved (measured in play). `Test-GeneratedGuiGeometry.py` checks the
  rows in the 66 sets; `Test-KpmEdition.ps1` shows KOTOR Patch Manager installs carry the new
  sites; `build_binary_inventory.py` finds every byte documented. Installer `97BEA480…`. The Mac
  gets the rows and the gutter with its next build (`docs/macos-changes-from-windows.md`,
  item 11); not played on the Mac.

- **Windows builds: the Mac sizes' fonts drawn one texel per pixel** (2026-09-30, found by
  `Test-FontAtlasScale.py` while testing the merge). The build takes each resolution's font
  atlases from a cache baked per scale (`build/fonts`, git-ignored, made by
  `tools/build_font_scale_sets.py`). This machine's cache had no set for 16 of the 17 Mac
  sizes' scales, so the Windows builds from 2026-09-29 gave those sizes the shared 3.0 bake,
  resampled -- the ragged text of issue #16 -- and a custom size took them from its nearest
  set. The 49 Windows sizes had their own. The baker filled the 16 scales in (15360x8640's
  12.0 is still too large to bake, as before), and `Test-FontAtlasScale.py` passes on the 66
  sets of `97BEA480…`. The Mac's own cache is unseen from here
  (`docs/macos-changes-from-windows.md`, item 12).

- **Controller badges and the HUD's button-row boxes at sizes with no set, on both
  platforms** (2026-09-30, found while bringing the Mac's blend to Windows; the maintainer:
  "the issue is significant this needs a fix on both mac and windows"). A badge is a 512x64
  texture the engine stretches over its whole button, drawn to come out round on that
  button. At a size with no set both installers took the nearest set's, drawn for that set's
  buttons, and the blended buttons have other shapes: measured on the blended files, the
  worst badge came out 1.857 times as wide as tall at 3440x1400 (nearest set 1856x1392, the
  resolution screen's OK drawn for 336x64 and shown on 624x64), 1.835 at 3200x1350 and 1.375
  at 2560x1200. `lbl_mileftbot.tga`, the boxes under the HUD's eight top-right buttons, is
  drawn per set from that set's `mipc28x6.gui` and so followed the nearest set's buttons too.
  `gui-blend.bin` is version 3: it carries `build_prompt_tga`'s constants, the 16 glyph
  artworks the badges use, and for each of the manifest's 552 badges where its button sits,
  its glyph, its backing and the controls that size it, and where LBL_MENUBG and the HUD
  buttons sit. The Mac helper and the Windows installer draw every badge again for its
  blended button, with Pillow 12's arithmetic (the Lanczos resample on premultiplied alpha
  in 22-bit fixed point, the masked paste, `alpha_composite`), write the prompt manifest with
  the blended sizes, and draw the HUD boxes from the blended HUD. A plain-Python model of that
  arithmetic reproduced Pillow's `resize` in 60 of 60 random cases and `build_prompt_tga` in
  40 of 40. `Test-GuiBlendHelper.py`: the helper equals the build's own `build_prompt_tga` and
  `build_menubg_texture` at 24 sizes; every one of the 45 anchors rebuilt from the table is
  the build's set byte for byte, badges, manifest and HUD boxes included; every badge at the
  24 sizes is round on its blended button within 5% (worst 1.049, texel rounding); the
  Windows installer equals the helper. The table grew from 3.2 to 3.7 MB (0.8 MB gzipped).
  `kmrp-mac.sh` installs every file the helper writes. **Built and tested on Windows only**;
  what the Mac still has to build and check is `docs/macos-changes-from-windows.md`, a new
  tracker of changes made on Windows first. Seen in play on Windows at 1600x1024: every badge
  on the main menu, character generation and Load Game round and beside its words, and the
  HUD's eight boxes under its eight buttons. Not played on the Mac.

- **The skill icons sit inside their frames** (2026-09-29, Windows and macOS, at
  the maintainer's request: "The skills are a bit too big make it fit in the
  frame correctly"). The enlargement below kept stock's proportion, and stock's
  eight `isk_*` pictures fill their whole 32x32 canvas, so each sat on the
  border of its frame -- `lbl_hex_3`, fitted to the Skills row's icon box
  (`42s`) -- rather than inside it; stock does the same. Measured in game at
  3440x1440 (box 84): the frame's outline spans x 8..70 and y 11..80 of the
  box, its opening about 57x65, and the 64 px canvas, centred in the box, lay
  over the border on the right and at the bottom. The canvas keeps its size and
  place; the picture inside it is now `round(0.62 × 42s)`, on transparent
  pixels, centred and then moved `(round(−0.5s), round(−2s))` px, since the
  canvas sits about 1.5 px right of and 2 px below the frame's opening at 1440p
  (`SkillPictureOfBox`, `SkillShiftX`, `SkillShiftY` in
  `AbilityIconGenerator.cs`, the same in `macos/tools/kmrp-abilityicons.c`). The
  icons are written at every height, 720 and below too:

  | height | canvas | picture | at (left, top) |
  | --- | --- | --- | --- |
  | 720 and below | 32 | 26 | 3, 1 |
  | 982 | 44 | 36 | 3, 1 |
  | 1080 | 48 | 39 | 3, 1 |
  | 1440 | 64 | 52 | 5, 2 |
  | 1964 and up | 64 | 64 | 0, 0 |

  How large: the frame's border pixels were read from an in-game shot at
  3440x1440 (those border-coloured in at least four of five rows), and all eight
  pictures resampled at each size and placed as above. 52 px is the largest that
  keeps every opaque pixel of every picture 2 px clear of the border; centred
  without the move, 46 px was, and at 55 px Awareness touches it. A first pass
  the same day shipped 46 px centred; the maintainer asked for them larger
  ("Increase them a bit but dont let them touch the frame").

  Checked in game at 3440x1440 through the new installer: every picture inside
  its frame's opening, clear of the border on each side. The Windows generator
  and a Windows build of the Mac helper (MSVC, `/fp:strict`) wrote
  byte-identical files at the ten heights `Test-AbilityIcons.py` uses, which now
  checks the picture's size and place and that nothing is drawn outside it;
  `Test-AbilityIcons.py` itself, which needs clang and the .NET 8 SDK, was not
  run. Only 1440p was seen in game.

  *Updated the same evening:* `Test-AbilityIcons.py` passed on Windows, with LLVM's
  clang 18.1.8 and the .NET 8 SDK, once the tests build the Mac helper there as one
  x64 program (`testing/regression/native_helpers.py`, shared with
  `Test-GameArt.py`; on macOS both slices, as before). The helper and the C# were
  byte-identical at the ten heights, 2,704 icons, and every skill icon had the size
  and place the rule gives, with nothing drawn outside its picture.

  *Changed the same day, in the merge of the macos branch:* the skill rows are `50s` now
  (below, *Skill rows are as tall as the Feats and Powers rows*), and the frame is stretched
  over the row's icon box (`lbl_hex_3` is 64x64 with its outline at x 7..55, y 6..59, which
  stretched to 84 gives the outline measured above). So the canvas is `round(32s x 50 / 42)`,
  the picture `round(0.62 × 50s)`, and its move `(round(−0.5s × 50 / 42), round(−2s × 50 /
  42))`, both growing with the box:

  | height | canvas | picture | at (left, top) |
  | --- | --- | --- | --- |
  | 720 and below | 38 | 31 | 2, 1 |
  | 982 | 52 | 42 | 4, 2 |
  | 1080 | 57 | 46 | 4, 1 |
  | 1440 | 64 | 62 | 0, 0 |
  | 1964 and up | 64 | 64 | 0, 0 |

  At 1440p the 64 px cap leaves the picture one pixel to move, where the rule asks five up
  and one left: it sits about 4 px lower in its frame than the measurement above centred
  it. Not yet seen in play at the new sizes.

- **macOS: the left stick steers where it points** (2026-10-01, reported from play: diagonals
  went the wrong way; Windows was right). The Mac engine does not pass the analog axes through:
  each comes back as sign(v) x (0.5 + 0.5 |v|), measured at Control's Normalize call (a stick
  1,668/32,767 right of centre gave -0.525, 386 left gave +0.506), so any drift from straight up
  steered half sideways and diagonals bent by up to 27 degrees. While the stick drives, KMRP's
  hook there now writes the stick's own direction and deflection into the movement vector
  (`gameplay.cpp`, `KmrpSkipNormalize`); the keyboard path is unchanged. Seen in play at
  3024x1964 with a DualSense.
- **macOS: one patch, built on FTD's current patches, replacing an install of his** (2026-09-30).
  FTD's `widescreen-patch` moved on after the version KMRP shipped (`71ac5fa`, 27 commits to
  `074972b`): he applied the chargen fix (bit `0x08` kept), split the fixes that hold at any
  resolution (K1, K2, K3, K5, K6) into a separate *Stray Bug Fixes* patch that the widescreen
  patch now requires, and dropped the K7 hook that stretches the dialogue reply list. As pushed,
  the two did not install together: the widescreen patch still declared the 11 moved hooks, and
  KPM's own check reported "Multiple hooks at address" for all of them. Now:
  - the submodule is `RayesDiyab/Kotor-Patch-Manager`, branch `kmrp`: FTD's `074972b` with those
    hooks declared once (it followed FTD's branch directly until now), so KMRP takes his changes
    when they are merged there;
  - KMRP is one KPM patch, `kmrp` (`patches/kmrp.dylib`), where it was five: FTD's two patches
    compiled from their source with KMRP's layout, map-note and controller code linked in
    (`macos/tools/make_kmrp_patch.py`), in four builds for the two options. Every byte hook comes
    before every detour, as FTD's hook file requires; FTD's constructor runs before KMRP's layout
    code (checked in the built module); a hook two parts declare identically is kept once. KPM
    validates and stages each build with no overlapping hooks (78 hooks with both options);
  - K7's reply-list stretch is KMRP's layout code (`dialogue_replies.cpp`), so KMRP no longer
    depends on the base patch keeping it;
  - an install of FTD's patches through KotOR Patch Manager is replaced, with FTD's agreement:
    the installer puts back the untouched game from KPM's copy, deletes his patch files and KPM's
    leftovers, and installs KMRP; Restore Original then leaves the untouched game. Any other KPM
    patch stops the install, by name, and changes nothing (*since 2026-10-01 it installs for
    KPM instead, as Windows does: above*).
  `Test-KmrpLayoutPatch.py` (53 sites; it fails against the old base, whose K7 hook overlaps the
  new site) and `Test-MacInstaller.py` (a fifth round: a stand-in KPM install replaced, and one
  with another patch refused) pass. Installed at 3024x1964; **not yet played**.
- **Lists are as tall as whole rows, spaced as the inventory's** (2026-09-30, found by an
  audit of every list at every resolution after the journal's report). A list box shares the
  height left under its last whole row between its rows, and rows sized in code (items 56s,
  skills and feats 50s) sit in lists the upstream layouts scale with the screen, so the gaps
  depended on what was left over. Measured over the 66 sets, where the inventory keeps 8 to
  12.5% of a row:
  - the Container (footlockers, bodies): 4 rows of 153 px, 34 px apart at 3024x1964 (22%), and
    over 13% in 64 sets;
  - the granted popup ("You have been granted the following feat(s) this level."): 22% in 64
    sets, which only the Mac's layout patch corrected, at run time;
  - character creation's Feats: 7 rows of 136 px, 19 px apart at 3024x1964, up to 18% in 46
    sets;
  - below 1024x768 and at 1920x540: the store, level-up powers, equipment, upgrade items and
    the Abilities screen, up to 32%.
  The resource build now makes each of these lists as tall as whole rows, each `row // 11`
  from the next (`tools/scale_listbox_padding.py`, `ROW_LISTS` and `fit_list_to_rows`). In the
  two popups the buttons below the list move with it and the panel keeps its centre: at
  3024x1964 the Container is 4 rows 13 px apart and 85 px shorter (1,253 px), the granted
  popup 4 rows 12 px apart. A full-screen list is only shortened, and only where its gaps
  pass an eighth of a row: the Feats list by 51 px there, 12 px apart. All 66 sets now keep
  7.5 to 12.5%. The Container with one row more (5 at 3024x1964, 166 px taller) was tried in
  play against the 4 that fit and declined. The Mac's installer redoes the fit for a size with
  no set: the blend table (version 3 on the macos branch, 4 since the merge with master's
  badges the same day) holds each list as it was before and each set's
  manifest says by how much it changed; blended as fitted, the 17 Mac sets missed by up to
  41 px, fitted at install they are back to 99.90% of fields within 1 px, worst 12 px
  (`Test-GuiBlendHelper.py`). Shared build code: Windows gets it with its next build
  (`docs/windows-changes-from-macos.md`, item 14). *Built for Windows the same evening*
  (`97BEA480…`), whose installer fits the lists for a size with no set as the Mac's helper does
  (`GuiBlend.cs`, equal to the helper at 369 sizes). The Container seen in play on the Mac at
  3024x1964; the others checked by `Test-GeneratedGuiGeometry.py`, not yet seen.
- **Skill rows are as tall as the Feats and Powers rows** (2026-09-30). The Abilities
  screen shows its three tabs in one list, with skill rows at `42s` and the Feats and Powers
  tabs' chain rows at `50s`, so one tab's gaps stayed loose in 11 of the 66 sets: the Skills
  tab 8 to 11 px (18 to 21% of a row) from 800x600 to 1470x956, the Feats and Powers tabs
  10 px at 1920x540 and 1024x576, and fitting either would have taken a row off the other.
  Skill rows are now scaled from 50 on both platforms (`RowSizeGroups` in
  `src/patcher/KmrpPatcher.cs`, `resolution_sizes.cpp` on the Mac): 136 px at 3024x1964, where
  they were 115, so the Skills tab shows five of the eight skills at a time there rather than
  six; the granted popup's rows grow with them. The skill icons keep their proportion to the
  row, `round(32s x 50 / 42)` capped at 64, in `AbilityIconGenerator.cs` and the Mac's helper
  alike: 38 px from 720 down, 52 at 982, 57 at 1080, 64 from about 1210 up (the picture
  inside them grows with the row too: above, *The skill icons sit inside their frames*). Checked by
  `Test-KmrpLayoutPatch.py`, `Test-AbilityIcons.py` (the two generators byte for byte) and
  `Test-MacInstaller.py`; **not yet seen in play**. Windows: `docs/windows-changes-from-macos.md`,
  item 15; *built for Windows the same evening* (`97BEA480…`), `Test-AbilityIcons.py` passing there.
- **macOS: the Options check boxes scale with the resolution** (2026-09-30, found by
  reading the code while auditing what does not scale). The Options screens' toggles
  (Feedback's list, Auto-pause, Gameplay, Graphics, Advanced Graphics, Mouse, Advanced
  Sound) draw their circle in a fixed 25x25 square and start the label 30 px in, at every
  resolution (`CSWGuiOptionsCheckbox::SetExtent`, Mac `0x1002CECEE`, Windows `0x006DE000`),
  so at 3024x1964 the circle was 25 px in toggles 117 to 164 px tall, where vanilla drew
  it in 43- and 60-px ones. The Mac's layout patch replaces the function with the same
  layout at 25s, 30s and 2s (`resolution_sizes.cpp`): a 68-px circle and the label 82 px
  in at 3024x1964, 38 and 45 at 1920x1080, vanilla's at 720 and below. Checked against
  the game binary by `Test-KmrpLayoutPatch.py` (52 sites); **not yet seen in play**.
  **Windows does not have this yet** (`docs/windows-changes-from-macos.md`, item 13).
  *Windows since the same evening, and the Feedback list's rows fixed for both: above.*
- **The journal shows six quest rows, spaced as the inventory's** (2026-09-30, reported
  from play at 3024x1964: the rows sat far apart). A list box shares the height its rows
  leave over between them, and every set's `journal.gui` kept upstream's 78-unit row
  template, twice vanilla's 39, so four rows fit and each gap was 22% of a row: 47 px under
  213-px rows at 3024x1964, 25 under 117 at 1920x1080, where the inventory's are 8 to 10%
  and vanilla's journal showed six rows. The resource build now sizes the template per
  resolution from its own list (`tools/scale_listbox_padding.py`, `fit_rows_to_list`) so
  six rows fill it, each an eleventh of a row from the next: at 3024x1964, 158-px rows
  15 px apart (the inventory's: 153 and 15); across the 66 sets, gaps of 8 to 11% of a
  row. Only the template's height changes. Shared build code: Windows gets it with its
  next build (`docs/windows-changes-from-macos.md`, item 12); seen in play on the Mac at
  3024x1964 only. `Test-GeneratedGuiGeometry.py` checks every set. *Built for Windows the
  same evening* (`97BEA480…`).
- **macOS: the granted popup's rows look like the inventory's** (2026-09-30, reported
  from play: "You have been granted the following feat(s) this level."). The text touched
  its frame's left line, the hex beside it was shorter than the text frame, and the rows
  sat far apart. For this popup's rows only, the Mac's layout patch
  (`granted_popup.cpp`) now insets the text by an eighth of the row, grows the hex, its
  highlight and the icon by a seventh so the hex spans the text frame, and cuts the list
  to the rows it shows at a pitch of the row plus an eleventh, about the share the
  inventory's list spreads between its rows (8 to 10%); OK and the panel move up with it,
  and the popup stays centred. At 3024x1964, with four feats: rows 141 px apart became
  125 (14 px between frames), the hex went from 97 to 111 px beside a 111-px frame, the
  first letter from 2 to 14 px inside the frame, and the popup from 941 to 876 px tall
  (screenshots). Every size follows the row's height, so it holds at any resolution;
  seen at 3024x1964 only, and a list long enough to scroll has not been seen. **Windows
  does not have this yet** (`docs/windows-changes-from-macos.md`, item 10). *Windows since the
  same evening: above.*
- **macOS: message popups fit their contents** (2026-09-30, reported from play:
  the tutorial boxes and the Exit Game box were far taller than their text).
  The shared popup keeps the height `confirm.gui` gives it, sized for the
  tallest case, and its message area keeps a height sized for a four-line
  tutorial, with OK hung under it. At the end of the popup's own layout
  (`FixMessageLabel`, `0x100306552`) the Mac's layout patch now narrows the
  message to the least width at which its text keeps its line count (never
  narrower than the buttons), shrinks it to its text, moves OK and Cancel up
  under it with the engine's own spacing, fits the panel around it with the
  message's own margins, and keeps the popup centred. At 3024x1964 the Exit
  Game box went from 1,224x711 px to about 880x365, and the Attributes, Skills
  and Feats tutorials were seen fitted and centred in play the same day, with
  their line counts unchanged (screenshots). Only while the text fits without a scrollbar; otherwise the
  popup is left as the engine made it. **Windows does not have this yet**: its
  popups keep the file's height until the same step is added after
  `0x006253A0` (`reverse-engineering/message-popup.md`). *Windows since the same
  evening: above.*
- **Controller badges sit at their designed distance from the words, and no
  longer on them** (2026-09-30, reported from play on the Mac: the Square of
  the Container's "Switch To Give Item" sat on the "S" at 3024x1964). The
  prompt generator measured each caption with the font's `spacingR` scaled by
  `texturewidth` -- 2.56 px a letter at `texturewidth` 5.12, 5.12 px at 10.24 --
  where the engine adds `spacingR * 100`, half a pixel. Every caption measured
  long, more so at higher resolutions, and every badge sat about twice its
  designed gap from its text: the A of Gameplay's Controller Layout entry 50 px
  away at 3024x1964, 13 px now (screenshots before and after). Seven Options
  captions read off a 3024x1964 screenshot inked 0.825 to 0.843 of the old
  measure and 0.96 to 0.97 of the corrected one, the rest being side bearings.
  Where a long caption nearly filled its button, the generator's rule that a
  badge never leaves its button put it on the text. Windows places badges from
  the same textures and the same manifest, so this applies to both platforms.
  The Controller Layout screen had absorbed the error as a 0.88 draw ratio
  (`RENDER_FACTOR` 0.92); it is now a 4% margin over the corrected measure
  (1.04): the caption boxes played at 3440x1440 grow by 7 to 9 px, and those at
  3024x1964, which the error made wider, lose 18 to 32. Every caption still fits
  its box (`Test-ControllerPromptAssets.py`).
- **The Container's buttons are wide enough for "Switch To Give Item" and its
  badge** (2026-09-30, the same report). With the measure corrected, the
  caption is 425 px of text on a 528 px button at 3024x1964, where the badge
  needs 70 px beside it on either side; 45 of the 66 sets were short, by 2 to
  182 px. The build now widens `container.gui` -- the panel about its centre,
  its title, item list and all three buttons -- by exactly what that button
  needs, in each set that needs it (`fit_container_to_caption` in
  `tools/prepare_universal_resources.py`): 38 px at 3024x1964, 44 at 1512x982,
  none at 3440x1440. `Test-ControllerPromptAssets.py` checks every set.
  Measured with the English wording, like the badge; a longer localised one is
  re-placed at install as before and still meets the button's edge. **Not yet
  seen in play**; the rest of the screen is unchanged.
- **A with a button focused presses that button once, on every screen**
  (2026-09-28, at the maintainer's request after the Level Up freeze below:
  "create this for all screens"). Many buttons do nothing of their own: their
  click presses A, B, X or Y on their own panel, through four two-instruction
  thunks (`0x00624BA0`, `0x00624BB0`, `0x00624BC0`, `0x00644720`). A panel acts
  on a button press and then hands it to the focused control (`0x00409E60`).
  A click never sets the focus, so it never mattered; the D-pad does. With
  such a button focused, one A either echoed -- the button pressed A back on
  the panel, without end: the status summary's stack overflow and the
  double level-up -- or ran a second action, A accepting and the focused
  Cancel's B cancelling too. A scan of all 515 `AddEvent` calls in the
  executable found 62 such registrations on 39 panels (the table is in
  [retained-xbox-gui-events.md](reverse-engineering/retained-xbox-gui-events.md)).
  Two halves now cover all of them:
  - A with such a button focused presses that button and nothing else,
    exactly as a click does (`PressFocusedRaiseButtonK1`). Character
    creation, Feats and the resolution box keep their own tested A paths.
  - A panel never hands an event to a focused control whose own handler would
    press that same event back: the hand-off becomes the inert `0x41`
    (`GuardPanelEchoK1`, a new hook at `0x00409E60`, the 33rd native hook).
    It catches what the first half does not, such as a focused OK on a screen
    that answers A itself.

  `K1_NO_PAD_FOCUS_PANELS` stays, since those screens need no focus.
  **Seen in game on 2026-09-28** in the scratch copy at 3440x1440 with
  `9736B41F…`, on the virtual pad: A on a focused Close on Gameplay and on
  the in-game Options each pressed it once. With OK focused on level-up
  Skills and points unspent, A showed one "unspent skill points" box, the
  guard made the echo inert, and the level was then accepted. The Load Game
  list loaded the save. Inventory used a focused shield once, 3/5 charges to 2/5;
  Messages' X, the Journal's A and Y, the Map's A and B, Party Selection's B,
  Abilities' X, Start, R3, and a conversation (A to talk, A to skip a line,
  the D-pad down the replies, A to pick one) each did one thing. The guard
  log shows the two presses and the one inert hand-off, nothing else.
  **The same walk at 1920x1080**, the same day and build: the same three
  log lines and no other; Gameplay's Close and the in-game Options' Close
  each pressed once; A on the Character screen opened one level-up, whose
  Skills OK showed one box, and Powers' notice closed on A; the level was
  accepted (Jedi Guardian 10 to 11). Inventory used the shield once (4/5 to
  3/5), and R3, Abilities' X, Messages' X, the Journal's A and Y (Order
  Received to By Name), the Map's A and Party Selection's B, Equipment's A
  and B, and a conversation (one A per line or reply) each did one thing.
  Not played by hand.

- **Level Up no longer opens twice and freezes the game** (found 2026-09-26
  in a preview, with a copy of the maintainer's save). With the D-pad focus on
  the Character screen's Level Up, one A opened two level-up screens, stacked,
  and the game froze; the maintainer closed it. The screen levels up on A
  itself (`0x006B2295`) and then passes A to the focused control
  (`0x00409E60`), and Level Up's click raises A on the screen again
  (`0x00624BA0` through the vtable's `+0x50`, `0x0040B640`). Auto Level Up's
  click raises Y the same way (`0x00644720`, `+0x5C`), so a focused Auto Level
  Up would have run both actions. The pad no longer moves the focus on the
  Character screen: every action there has a button of its own -- A Level Up,
  Y Auto Level Up, X Scripts, B Close, R3 the next party member. The status
  summary's rule from yesterday and the granted-feats notice are in the same
  list now, `K1_NO_PAD_FOCUS_PANELS`. The other panels with such buttons are
  covered by the echo guard since 2026-09-28 (the entry above).
  **Seen in game on 2026-09-26** in the scratch copy with `128CDC79…`: after
  two D-pad presses on the Character screen, A opened exactly one level-up
  screen, and four level-ups then ran on the pad without a freeze (2026-09-28).

- **The status summary no longer crashes the game after a D-pad press**
  (found 2026-09-25 while previewing its A). With the box up, a D-pad press
  moved the pad's focus onto its OK, and the next A closed the game with a
  stack overflow, exit code `0xC00000FD`, with or without the new A. The
  box's handler (`0x00625AC0`) closes it on A and then passes every event to
  the focused control (`0x00409E60`), and OK's A handler (`0x00624BA0`) is
  the box's own "press A" (`0x0040B640`). So with OK focused the two call
  each other until the stack runs out. A stack capture of the crash shows
  that cycle 116 times in the 12 KB read, with the box's click sound at the
  top, where the stack ran out. The game never focuses OK, and A closes the
  box without it, so the D-pad now does nothing there. In the scratch copy
  the same sequence -- the mouse moved, D-pad presses, A -- closes the box
  and the game runs on (`B5D3CBB7…` and `80616FE6…`, 3440x1440).

- **The status summary's text no longer crowds its right edge** (1920x1080,
  2026-09-25). The module measured each line from its glyphs alone, but the
  engine also adds the font's `spacingR` to every glyph's width
  (`0x0045ABDF`), half a pixel in KMRP's `dialogfont16x16`. "Journal Entry
  Added" measured 262 px at 1920x1080 and drew 273, 6 px from the border; at
  3440x1440, 357 and 364, 17 px from it. The measure now includes the
  spacing: 271 px and 15 px clear at 1920x1080, 366 px and 26 px clear at
  3440x1440, seen in the scratch copy. The first build of it, `49671B67…`,
  read the neighbouring field, spacingB, which is 0, and changed nothing.
  The dialogue A's measure keeps the short width, because its gap was tuned
  by eye on top of it.

- **D-pad left and right change a setting** (play-test, 2026-09-25: "pressing
  D-pad right doesn't change the settings"). On Advanced Graphics the pad moved
  the focus from a value onto its + and stopped there, because the native path
  only moved focus spatially and nothing lies right of the +. Left and Right on a
  row with a - and a + now press them the way a click does (the arrow's own
  registered `0x27`), and the focus stays on the value. An arrow hidden at the
  end of its range does nothing. Up and Down leave from the row, never onto an
  arrow. The rows are Difficulty on Gameplay; Texture Quality, Anti-aliasing and
  Anisotropy on Advanced Graphics; and EAX on Advanced Sound (`K1_CYCLE_ROWS`).
  The keyboard's arrow keys already did this. Sliders were not affected: the
  engine's slider takes Left and Right itself. With Attributes, Skills and
  Portrait, every screen whose values move by - and + now moves them on Left and
  Right. **Seen in game on 2026-09-25** in the scratch copy: Right took
  Difficulty from Normal to Difficult, Left took Texture Quality from High to
  Medium and Anisotropy from 16x to 8x, Right changed the portrait and raised
  Strength, Dexterity and Computer Use, and the focus stayed on its row each
  time.

- **Pazaak's wager moves with the D-pad.** Its dispatcher (`0x0067E150`) lowers
  the wager on Left and Down and raises it on Right and Up whatever holds focus
  (`0x0067E221`, `0x0067E23D`), accepts on A and quits on B. The retained-event
  inventory never listed the panel, so KMRP owned its directions and moved the
  focus between its buttons instead. It is now one of the screens the engine
  navigates itself, and KMRP moves no focus there. **Untested in game.**

- **The status summary fits its text** (screenshots, 2026-09-25). This is the
  box that lists "Journal Entry Added", "Credits Lost: 100", "Experience Points
  (XP) Received: 50" and "Item(s) Received" beside their icons, with OK under
  them. At 3440x1440 its text ran past the right edge, OK was drawn over the
  last line as a bar, and the XP line showed only "Received: 50". The panel
  lays itself out in code (`0x00625C60`), in 640x480 pixels. It uses the game's
  own 640x480 `statussummary.gui`, which High Resolution Menus does not ship.
  Its rows are 37 px apart, and each line is widened 20 px at a time until the
  line breaker fits it on one line, never past 440. The box is that width plus
  62, with OK 7 px above the next row. KMRP draws its text at 32 px a line
  there, against the 16 it was laid out for. So the XP line hit the 440 cap and
  wrapped: the box measured 507 px on the screenshot, and the formula gives 502.
  The breaker's short measure let the other lines overflow, and the rows and OK
  collided. The controller module now lays the box out again after the engine,
  every frame: the same layout scaled by the lines' font height over 16, each
  line as wide as the glyphs the engine draws for it, capped only by the screen.
  It runs from KMRP's runtime, with or without controller support since
  2026-09-28; until then it came only with the controller component.
  **Seen in game on 2026-09-25** in the scratch copy, with one
  row, "Journal Entry Added", after Trask's first conversation. The log read
  `box=(1475,648,489,144) ok=(144,80,200,44)`, and the screenshot shows the
  line inside the box and OK centred under it. Two or more rows have not been
  seen.

- **Attributes and Skills are navigable with the D-pad** (play-test,
  2026-09-25). Left and Right always lowered or raised the selected attribute,
  even with focus on the bottom buttons, and moved along those buttons at the
  same time. So Left from OK lowered Charisma and showed "cannot be reduced
  below 8", and Right to Cancel raised it. Both screens are the Xbox design:
  Up/Down had no handler, Left/Right changed the value, and the focus was
  never meant to reach the buttons. KMRP now owns the D-pad there, in character
  creation and level-up:
  - **Up/Down** walks the rows, and Down from the last row reaches OK;
  - **Left/Right on a row** lowers or raises that row, through the panel's own
    routines and sound, and focus stays;
  - **on the bottom strip**, Left/Right moves between Recommended, OK and Cancel
    without touching a value, and Up returns to the row last in focus.

  A row is its value button. Focusing it runs the engine's own "enter" event,
  which is what selects the row, so the description follows too.
  **Seen in game on 2026-09-25** in the scratch copy: Down went from Strength
  to Dexterity and from Computer Use to Demolitions, and Right raised each
  with the focus kept on its row. The bottom strip was not tried.

- **Regression runs no longer leave Windows high-DPI values behind.** A fixture's
  `HIGHDPIAWARE` value was removed only by its own `--restore`, so a run that
  stopped part-way deleted the folder and kept the value. Twelve such values
  were found on the maintainer's machine and deleted at their instruction. The four in-place scripts now remove
  their own values in `finally`. It was a test fault, not an installer one: a
  foreign `patch_config.toml` only skips KMRP's runtime (then the controller
  component), and the
  completed install's value is removed by Restore Original. Details are in
  [windows-dpi-scaling.md](docs/windows-dpi-scaling.md).

- **The Name screen stays open after A** (play-test, 2026-09-25). A on the
  Name step opened it, and letting go of A closed it again with the name
  accepted: the screen stayed up only while A was held. The release reached the
  focused name box, whose A is wired to "done" (`HandleDoneButton`,
  `0x006F9CD0`). The engine's base control handler runs a wired event on a
  release as well as a press. The Name screen's dispatcher (`0x006FA220`) now
  has the same guard as the five in the entry below. A release there is inert,
  and a press reaches the focused control as before. **Untested in game.**

- **Character creation no longer crashes on A** (stack overflow). On the
  Attributes screen, D-pad Left on an attribute at 8 shows "Attribute scores
  cannot be reduced below 8.", and confirming it crashed the game: three times
  on 2026-09-25, each `0xC00000FD` at `swkotor.exe+0x3000BE`. The Attributes,
  Skills, Feats, Powers and Portrait screens are retained Xbox panels that answer
  A themselves *and* pass it on to the focused control
  (`CSWGuiPanel::HandleInputEvent`, `0x00409E60`, forwards to `[panel+0x1C]`).
  Their buttons are wired to raise the panel's events: the Attributes OK's click
  runs `AcceptButtonCallback` (`0x00624BA0`), which calls the panel's
  `HandleInputEvent(0x27, 1)` through vtable `+0x50` (`0x0040B640`). So with OK
  focused, one A was the panel's A, OK's click, the panel's A again, and so on
  until the stack ran out. Each pass re-showed the "spend your points" box. A
  mouse never loops, because clicking does not set the panel's focused control;
  the pad's D-pad focus does. A hook at each of the five dispatchers now does
  three things:
  - A presses the focused button once, as A does on every other KMRP screen;
  - the one re-entry that press raises is let through, and a deeper one becomes
    an inert event (`0x41`);
  - a release can no longer click anything.

  This also fixes A on a focused Cancel, which ran the screen's accept and then
  Cancel. With no button in focus, A is still the screen's own A. The D-pad
  Left that showed the box is the Xbox screen's decrease, working as designed.
  Diagnosed from the crash record and the bytes, not reproduced here.
  **Untested in game.**

- **The combat-mode message reads in full at 3440x1440.** "COMBAT MODE
  engaged. Press the Disengage button to cancel." showed only "the Disengage /
  button to" (play-test screenshot, 2026-09-25). KMRP's hand-tuned 3440x1440 HUD
  moved the message to the top-left corner, but left its text label 300 px
  wide. Its background twin kept 564 px, and upstream's box is 1895. At that
  resolution's font the sentence is about 1,049 px, so it wrapped to five lines
  and the 50 px box showed the middle two. The build now gives both labels
  **1120 px**, where both wordings -- mouse and keyboard -- read on one line,
  with about 30 px to spare either side of the longer. The label draws in
  32 px lines at 1440, `dialogfont16x16`'s, whatever its `.gui` says, so its
  50 px box holds one line. `Test-GeneratedGuiGeometry.py` now wraps both
  wordings against the box at all 49 resolutions, using a width factor
  calibrated on the first screenshot. Before the fix it failed at 3440x1440
  alone, with exactly the five lines seen. **Untested in game.**

  *Corrected 2026-09-25:* the first fix made the labels 660 px, to fit two
  lines, and a play-test screenshot showed only the second, "Disengage button
  to cancel.". Two 32 px lines do not fit a 50 px box, and the engine skips a
  line that starts above the box. The check had passed that build because it
  took a line to be 25 px. At 32 px it fails the 660 px build, at 3440x1440
  only, for both wordings. The width factor was confirmed on the same
  screenshot: it gives 480 px for the visible line, and the screen showed 478.

- **Down from Close no longer loses the focus on in-game Options.** Reported
  2026-09-25 with a screenshot: pressing Down at Close, the bottom entry, left
  nothing highlighted, and Up could not bring the focus back. With nothing
  below Close, the D-pad navigation wrapped to the farthest control above it in
  the same column, which was the description pane. That is a list box, which
  the navigation admits on tab screens so the Messages and Journal lists can be
  reached. The pane draws no focus highlight and keeps every D-pad press to
  scroll its text, so focus could not leave it. The navigation now never chooses
  a screen's description pane. The right stick scrolls it, and the vendor code's
  per-screen table (`FindK1DescriptionListbox`, now exported as
  `KmrpDescriptionPaneK1`) says which control it is. Down from Close wraps to a
  real button instead. Diagnosed from the code and the report, not
  reproduced; **play-tested on 2026-09-25 at 3440x1440: fixed.**

- **Controller buttons leave every screen when the mouse or keyboard takes
  over**, not only the screen in front. Reported 2026-09-25: switching to mouse
  and keyboard cleared the badges on the current screen, but the next screen
  opened with the mouse still showed them. Badges are texture swaps on a
  screen's own buttons, and the in-game menu builds its tab screens once and
  keeps them, so a tab painted while the pad was in use kept its art. The clear
  ran only on the panel in front when the device changed, assuming that any
  other panel reaching the front in keyboard/mouse mode was new and blank.
  `UpdateK1ControllerPrompts` now records every panel it paints (with its
  vtable, so a freed-and-reused address is not written to) and clears each one
  the first time it comes to the front in keyboard/mouse mode. The R3, LT/RT and
  swap-tab cues never had the problem: every live cue is shown or hidden each
  frame. **Play-tested on 2026-09-25 at 3440x1440: fixed.**

- **Cancel now cancels on the Solo Mode prompt** (issue #21). Pressing A with
  Cancel highlighted turned Solo Mode on anyway. The panel is a retained Xbox
  one: its handler at `0x006C244C` calls `CClientExoApp::TogglePartyFollow`
  before looking at anything, and never reads which button has focus — on the
  Xbox there was none, A meant yes and B meant no. KMRP now consumes A there
  when Cancel holds focus and exits into the panel's own close path, so A on
  Cancel does exactly what B does. That first fix left **both buttons
  refusing**: it was a KPM consumed-exit hook, and KPM runs a hook's stolen
  bytes before it tests the handler's answer. The stolen instruction loaded
  EAX, so the test never saw the answer and every A took the close path, OK
  included. Both hooks now sit at the panel's input-handler entry and, with
  Cancel focused, rewrite A into B on the stack, so the game's own dispatcher
  cancels; A on OK runs the vanilla confirm once. `check_hook_stolen_bytes.py`
  now refuses a consumed-exit hook whose stolen bytes touch EAX or the stack.
  **Play-tested on 2026-09-24:** A on OK turns Solo Mode on and A on Cancel
  leaves it off; `kmrp-confirm-focus.log` records each decision. Checked
  again on 2026-09-25.
  **The resolution screen had the identical
  defect** and was fixed with it: A applied the highlighted resolution from
  Cancel, through `CSWGuiOptionsResolution::OnResolutionChosen`. That half was
  play-tested on 2026-09-25 at 3440x1440 and works. Ordinary
  confirmation boxes were never affected — they implement no `0x27` at all, so
  A genuinely reaches the focused control.

- **Sound Options: Down from Movie Volume reaches Advanced Options.** It jumped
  to Default, while Up from Default reached Advanced correctly. A focused slider
  handled every direction itself, and for Up and Down it follows the game's own
  links, which skip Advanced. A horizontal slider now keeps only Left and Right;
  Up and Down go through the same navigation as every button, on every options
  screen with a slider. Play-tested on 2026-09-24.

- **The Movies screen shows B / Circle on Close.** The screen already closed on
  B; nothing said so. Play-tested on 2026-09-24.

- **Xbox LT and RT use the Xbox 360 trigger art**, like the rest of the Xbox
  set, on the menu tab strip and the Controller Layout screen. Play-tested on
  2026-09-24.

- **The R3 party-switch cue is 10% smaller, and sits beside the portraits
  where it did not fit between them.** On all four party screens. Its side
  was the whole space between the two portraits -- the gap or their height,
  whichever was smaller -- and is now 90% of the portrait height
  (`R3_CUE_SCALE`).

  It stays centred in the gap wherever the gap holds it with a tenth of it
  free either side: every 32:9 and 21:9 resolution but 1280x1080, 3440x1440
  included, where nothing moved. At 4:3, 16:10 and 16:9 the gap is narrower
  than a portrait, and a cue sized to fit it was a few pixels wide -- 6 px at
  800x600, and 5 px once made 10% smaller, which is what prompted the move.
  There it now sits right of the second portrait, a third of a cue away, like
  the tab-strip cues. Right rather than left: the portraits sit at the curved
  left end of a bar the background art draws, and on the left the cue was
  rendered crowding that curve on all four screens, while the bar runs on
  empty to the right. Measured in the built archives, identical on all four
  screens:

  | Resolution | Portrait | Gap | Before | Now | Where |
  | --- | ---: | ---: | ---: | ---: | --- |
  | 800x600 | 35 | 6 | 6 | 32 | right of the portraits |
  | 1920x1440 | 84 | 15 | 15 | 76 | right of the portraits |
  | 1920x1080 | 63 | 36 | 36 | 57 | right of the portraits |
  | 2560x1440 | 84 | 48 | 48 | 76 | right of the portraits |
  | 3840x2160 | 126 | 72 | 72 | 113 | right of the portraits |
  | 3440x1440 | 84 | 94 | 84 | 76 | between them |
  | 5120x2160 | 126 | 138 | 126 | 113 | between them |

  The build refuses a cue that would cover a button or a list, and
  `Test-GeneratedGuiGeometry.py` now checks the cue's size, placement, spacing
  and centring in all 48 archives; nothing checked its geometry before. The new
  check rejected the old placement on the 160 of 192 screens it changes.
  Rendered against the real background art at 800x600, 1920x1080 and
  3440x1440. **Play-tested on 2026-09-24 at 3440x1440**, where the cue stays
  between the portraits; the right-of-portraits placement is not yet seen in
  game.

- **Swap-tabs prompts for every controller.** The "swap tabs" art existed for
  Xbox only, and the other controllers showed a bare X-position button there.
  PlayStation, Switch and Steam Deck now have their own. Reported working in
  play on 2026-09-24; the families tried were not recorded.

- **Installer: the optional components are independent.** Controller support
  no longer forces Modern Driver Compatibility on. Both need the same ASI loader,
  so it is installed whenever either is chosen, and Synchro's patch itself only
  when driver compatibility is. The controller option is described as what it
  now is -- Xbox, PlayStation, Switch and Steam Deck, credited to KMRP and the
  Saul0097 module it grew from -- and each row's credit no longer overlaps its
  switch. Controller support is now on by default like the other two, and
  *Restore Defaults* turns all three on. The independent switches were
  play-tested on 2026-09-24.

- **Loading a save from in game no longer crashes.** With a save already loaded
  from the main menu, loading another from the in-game menu crashed mid loading
  screen, every time. KMRP's controller module kept a table of the controller
  cues it adds to in-game screens and checked each frame whether their screens
  still existed by reading them; loading a save destroys those screens, and once
  their memory was released the check itself crashed. Cues are now forgotten when
  their screen is destroyed, their labels are freed rather than leaked, and no
  remembered screen is read without first confirming its memory is still there.
  Present since the R3 cue was added on 2026-09-15. **Play-tested on
  2026-09-24:** the same sequence now loads.

- **Feedback Options: the circles no longer sit on the scrollbar.** The option
  list keeps its scrollbar on the left, the game starts each row exactly where
  the scrollbar ends, and draws each circle at the row's very edge. The list now
  has a small gutter on that side, 12 px at 3440x1440, scaled with the
  resolution. Awaiting an in-game check.

- **Script Selection: the option rows are centred in their box.** They started
  outside the box's left edge and stopped short of its right one. The box is
  drawn by the background art at a fixed share of the screen width, so the
  rows' left inset is now computed per resolution to leave the same margin on
  both sides. Awaiting an in-game check.

- **Answering a dialog no longer acts on the world behind it** (issue #21).
  Dismissing "do you wish to turn Solo Mode on?" with A went on to start a
  conversation with whoever was targeted. A asks for the world-interaction
  bridge on press, and that request was made whatever owned the input; the
  consumer checks that gameplay is active, but it checks when it runs, and
  closing the dialog handed the input back well inside the request's 250 ms
  window. The request is now gated on press, exactly as B's already was.

- **The resolution screen has controller glyphs**, the one Options screen that
  never did (issue #21). A on OK, B on Cancel, and the D-pad moves between them.

- **A confirmation box no longer blanks the badges of the screen behind it.**
  `CSWGuiMessageBox` was missing from the panel search, and the modal branch
  returns nothing for a top modal it does not recognise, so opening any Yes/No
  dialog cleared the prompts on the screen underneath.

- **Yes/No boxes show an A beside the focused button** (issue #21, Quit Game).
  Exit Game, Solo Mode, overwrite and delete save all use one confirmation
  box, whose buttons the engine shrinks to fit their captions, so no badge can
  be painted inside them. The A is now a control of its own that sits just
  left of whichever button has focus and moves with the D-pad, like the main
  menu's. Shown only while a controller is the active device. **Play-tested
  on 2026-09-25 at 3440x1440** on Quit Game.

- **Removed the Solo Mode prompt's Cancel badge**, which drew as a thin red
  smear across the caption rather than a glyph beside it. `FixMessageLabel`
  (`0x006253A0`) rewrites both message-box button extents before drawing,
  overwriting the third field with `0x64`, so the button is roughly an eighth of
  the width its `.gui` declares and the badge is stretched by the wrong factor.
  Rebuilding it for the real width does not help: a disc sized to the control's
  height covers the middle of a button only two and a half times as wide as it
  is tall. These buttons needed a prompt drawn beside them instead of inside,
  which is what the travelling A above now is.

### Added

- Added a **Controller Layout** screen, opened from **Options → Gameplay** by a
  button directly under Keymapping. A real controller diagram — Xelu's CC0
  Xbox Series X or PS5 silhouette, tinted to KOTOR's palette with the pad's own
  face-button glyphs on it — sits between two columns of callouts, each an
  engine-drawn glyph and caption joined to its button by a leader line. It
  follows the pad: Xbox, PlayStation, Switch and Steam Deck each get their own
  diagram and glyphs, swapped live without rebuilding the screen. Captions
  describe what the native controller path actually does (View is solo mode,
  LB/RB cycle targets, Start opens the Map), not the legacy key table the first
  draft used. Row order is searched so that no leader line passes through a
  button that is not its own; on the Xbox silhouette, which three families
  share, none cross either. The screen is full-screen rather than a box: a
  navy backdrop with dim, original edge art anchored to the real screen edges
  at every aspect — corner brackets, hairlines, two status readouts, and in the
  side margins a turret gunnery station and a light freighter's deck plan. Its
  lettering is real Aurebesh (SilvinoR's OFL font) spelling English that means
  what it says. The A that opens it no longer closes it again: the screen used
  to flash for a frame and shut unless A was held. Nor does the A that closes
  it through Back reopen it, and Back now shows the pad's B / Circle glyph.
  The long captions are whole again: the game draws the screen's labels in the
  larger menu font, so they wrapped and showed only their last line ("Free
  look", "Tab"). Their boxes are now sized from that font at every resolution.

- **Options → Gameplay: Mouse Settings, Keymapping and Controller Layout sit
  higher**, by half their own spacing, so the new button no longer touches the
  bottom bar. In-game manual acceptance
  remains outstanding.

- Added a hybrid XInput / SDL3 HIDAPI controller backend and pinned x86 SDL
  packaging. Xbox retains XInput; mapped non-Xbox devices feed the existing
  normalized controller state, physical-position Nintendo glyphs, and rumble.
  Device discovery is throttled and handoff releases old-device input. Runtime
  and physical-device validation remain outstanding; see
  [controller-sdl-backend.md](docs/controller-sdl-backend.md).
- Hardened NVIDIA profile ownership: a same-name foreign profile is not adopted,
  existing shared profiles are left alone, and unavailable-driver restore keeps
  its recovery record. Verified saves remain eligible for rollback even when
  their subsequent readback fails.

- **Controller glyphs follow the controller** (issue #19). The badges and cues
  show PlayStation, Switch or Steam Deck buttons when that is the pad being used,
  and Xbox otherwise. The module asks about the one pad it reads, the way SDL
  does: `XInputGetCapabilitiesEx` (`xinput1_4.dll` ordinal 108) gives the USB
  vendor and product id behind that XInput slot -- Sony `054C` is PlayStation,
  Nintendo `057E` Switch, Valve `28DE:1205` the Steam Deck, anything else Xbox.
  Through **Steam Input** the slot holds Steam's virtual pad (`28DE:11FF`), and
  Steam publishes the physical controller behind it in the file named by
  `SteamVirtualGamepadInfo`, which the module reads for that pad's `[slot N]`. A
  translator that presents an Xbox pad of its own, such as DS4Windows, gets Xbox
  buttons. It is asked only when that pad connects or changes slot, or when Steam
  rewrites its file: no timer, nothing to configure.

  All four families are built and shipped, named by the resref's fourth letter
  (`kmrpb_charexit` Xbox, `kmrsb_…` PlayStation, `kmrnb_…` Switch, `kmrdb_…` Steam
  Deck), so the Xbox names are unchanged and nothing grows past 16 characters;
  the installer grew 28.1 MB. The Switch set maps by button **position** -- the
  bottom button a Switch Pro labels B carries the A action -- which assumes a
  positional translator. `check_controller_drift.py` fails if the module's and the
  build's family letters disagree or any family's art is missing, and
  `Test-ControllerPromptAssets.py` checks every family's badges against that
  family's own art.

  **Verified:** the call on this machine (a virtual Xbox 360 pad reads
  `045E:028E`) and the parsing of Steam's file in SDL's documented format.
  **Untested:** a real Steam virtual pad, any physical PlayStation, Switch or Steam
  Deck controller, Proton, and the new families' art in game. See *Controller
  families* in [`docs/controller-support.md`](docs/controller-support.md).
  **Reported working by the maintainer on 2026-09-28**, and issue #19
  closed that day; which controllers were used was not recorded.
- **Start opens the Map, and closes the menu again** (issue #18). In the world
  it now sends the engine's own Map hotkey, event `0xD7`, instead of Start's
  `0x0B`, which opened Options; with the in-game menu in front it acts as B, so it
  closes the Map or whichever screen LT/RT moved to. The Map is `0xD7` because the
  router sends `0xD1`–`0xD8` to one handler (`0x006218D5`) that shows screen
  `event - 0xD1`, and the Map's tab ID in `top.gui` is 6. Options and every other
  screen stay one LT/RT away. **Play-tested on 2026-09-25 at 3440x1440: it
  works.** `testing/controller/test_hud_release_and_start_map.py` checks it
  against the engine's memory once a save is loaded.
- **X is shown beside the Skills / Powers / Feats tabs.** It has cycled them
  all along and nothing said so.

  That it really does was read from the handler rather than assumed: the
  ABILITIES panel registers `0x29` at `0x006AE714`, which reads a byte at
  `CGuiInGame+0xBC0`, switches on 0, 1 and 2, and writes 0 back on the third
  -- a three-state cycle that wraps, which is exactly three sub-tabs.

  One control rather than two: the bundled `Swap_tabs.png` is already the
  whole phrase, the X button and the arrows together. Its art is about two to
  one, so its control is given that shape and its texture the same, which
  keeps the engine's stretch equal on both axes -- the square cue builder now
  takes a height for exactly this.

  Placed from the sub-tab row: one third of a tab's height past the last tab,
  on the row's own line.
- **LT and RT are shown either side of the menu tab strip.** They have moved
  between the eight in-game screens since controller support landed, and
  nothing said so.

  The same mechanism as the R3 cue, on a panel that took no extra proving:
  the tabs are not in the screens that display them -- `inventory.gui` has no
  tab controls at all -- they belong to `top.gui`, whose panel draws with the
  base `CSWGuiPanel::Draw`, the same child-walk the cue mechanism relies on.

  Both cues are positioned from the strip itself: its pitch, its height and
  its vertical centre, each sitting one pitch beyond the outermost tab, where
  a ninth and a zeroth tab would be. So they follow the strip at every
  resolution with no coordinates to keep in step.

  The runtime table changed shape -- from a list of panels sharing one tag to
  a list of (panel, tag) pairs -- because this panel wants two cues rather
  than one. Nothing else about the binding changed.
- **R3 changes which party member a menu is showing.** Character, Equipment,
  Inventory and the Skills/Powers/Feats screen are each about one party
  member, and with a pad there was no way to switch between them: the two
  portrait buttons in the bottom bar could only be clicked.

  Nothing new had to be invented. `0xCE` is a retained GUI event the screens
  implement themselves, and the full event inventory says exactly four panels
  implement it -- ABILITIES, CHARACTER, EQUIP and INVENTORY, which are
  precisely the four screens that carry the portrait pair. That match is the
  evidence it is the party switch rather than something else sharing a code.

  Dispatched to the panel rather than to `CClientExoAppInternal`. The two are
  different actions with one name: `0x09` changes who the player controls in
  the world, `0xCE` changes who a screen is about. Only the second belongs in
  a menu. It is performed on the GUI frame rather than in the input hook,
  because the handlers rebuild the screen around the new character -- the same
  reason the Journal's remapped buttons are deferred. Counted as `psw`.

  R3's native code is suppressed while a menu is in front. It did nothing
  there already -- free-look enter is registered in `ICPC` only, so the slot
  is not polled in `ICPCGUI` -- but one press meaning one thing is the rule
  the rest of the input layer follows. Free look in gameplay is unchanged.

  **It is advertised by the two portraits, on a control the game does not
  have** -- between them, or right of them where the gap is too narrow (the
  entry above; it was always between them until 2026-09-24, 5 px wide at
  800x600). There was nowhere to put a badge: a badge replaces a control's
  `BORDER.FILL`, the portraits' fill *is* the portrait -- rewritten per
  character by the panel -- and the gap between them holds no control. No
  spare label exists to move there either; Inventory has fifteen controls and
  uses all fifteen.

  Adding one to the `.gui` does nothing on its own, which was measured rather
  than assumed: a control was added to a live `inventory.gui` and nothing
  drew. The reason is that a panel does not load the file's controls, it asks
  for the ones it knows by name -- `0x0040B930` resolves a tag by walking the
  GFF and comparing `TAG` -- so a control nobody asks for is never built.

  So the build adds `LBL_KMRPR3` to the four screens, placed from each
  resolution's own portrait extents, and the module binds it at runtime. That
  is possible in exactly one instant: every panel constructor ends by calling
  `CSWGuiPanel::ReleaseGff`, which deletes the parsed `.gui` and nulls the
  pointer the binder reads. Hooking that one function catches all 68
  constructors with the panel already in `ecx`, and its prologue has no
  relative operand for a trampoline to relocate. Panels that are not party
  screens are ignored.

  The control is then drawn because `CSWGuiPanel::Draw` walks the same array
  the binder files into, skipping null slots and gating each child on
  `bit_flags & 2`. That bit is the engine's own show/hide -- it sets it on a
  control that loaded and clears it to hide one, which is how CHARACTER hides
  its ten alignment-meter labels immediately after binding them -- so the cue
  follows the pad by flipping one bit rather than swapping any artwork.

  Sizes and addresses were read from the gold image and each confirmed more
  than once; `reverse-engineering/custom-gui-controls.md` records every one,
  including the ownership question -- the array's destructor frees the pointer
  block and never dereferences an element, so a control we allocate is never
  freed. That is a `0x140` byte leak per panel construction, against the
  `0x1DE8` the engine allocates for the panel itself.

  The glyph is `XboxSeriesX_Right_Stick_Click.png`, on its own square texture:
  the control is square at every resolution, so unlike the caption badges it
  needs no pre-compensation and one texture serves the whole game. `L3` is
  deliberately left on the 360 artwork -- nothing uses it, and restyling an
  unused glyph is a change nobody asked for.

### Fixed
- **B lets go of the bottom-right action bar** (issue #17), so the next A talks
  to the NPC or opens the door again. B uses nothing -- it had no other effect
  in the world. D-pad Left/Right re-enters the bar as before, and A on a slot
  uses it and **keeps the bar focused**, so an attack or a grenade can be used
  again at once. The press that uses a slot also clears the world interaction's
  pending request, so one press does exactly one thing. `hrel=` in the
  diagnostic line counts the releases. **Play-tested on 2026-09-25** on an Xbox
  pad at 3440x1440 ("works perfectly"): A keeps the bar focused. B's release
  was not separately reported. See
  `testing/controller/test_hud_release_and_start_map.py`.

  *Changed 2026-09-25, at the user's request:* this entry first had A let go of
  the bar too, after using a slot. In combat that meant D-pad Right before
  every action, where the user wanted to press attack repeatedly.
- **The one-frame white flash in the in-game menus is gone** (issue #14), along
  with two quieter relatives: the menu backdrop drawn alone for a frame when
  switching to the Utility or Equipable filter, and a half-drawn world, with
  characters missing, on the frame a menu closes.

  None of the three was the engine's doing. NVIDIA's **"Vulkan/OpenGL present
  method: Prefer layered on DXGI Swapchain"** puts frames on screen that the game
  has not finished drawing, and each symptom is a frame caught while it stalled:
  the flash is `WinMain`'s bare frame-start `glClear` (the area's `SunFogColor`,
  near-white on Manaan) during the 15–65 ms the inventory takes to rebuild.
  Measured on an RTX 3080, driver 32.0.16.1656, two-minute captures:

  | present method | menu fix | white flashes | other unfinished frames |
  | --- | --- | ---: | ---: |
  | Prefer layered (global) | off | 7 of 8 tab entries | — |
  | Prefer layered (global) | on | 0 | 2 and 6 in two runs |
  | Prefer native | on | 0 | 0 |
  | Prefer native | off (checked in the live process) | 0 | 0 |

  NVIDIA's default is Auto, and on Auto the driver presented both vanilla and
  KMRP natively in-game; this machine's *global* had been set to prefer layered.
  So the patcher now checks, through NvAPI, what the driver will do for the
  installed `swkotor.exe`, and **only if it would inherit Prefer layered** sets
  Prefer native (`OGL_CPL_PREFER_DXPRESENT`, `0x20D690F8` = `0`) in the game's
  own profile — normally NVIDIA's predefined KOTOR profile — recording it in
  `KMRP_NVIDIA.manifest`. A value set for the game on purpose is left alone,
  the global profile is never touched, restore removes only KMRP's value, and
  any error is logged with the manual steps rather than failing the install. No
  administrator rights needed. See
  [`docs/nvidia-present-method.md`](docs/nvidia-present-method.md) and
  `testing/regression/Test-NvidiaPresentMethod.ps1`.

  **Correction, 2026-09-19:** the development renderer-clear mitigation was
  removed from the module, exports, TOML, and installer. It had hooked VA
  `0x0040467C` (`NativeFrameClearK1`) and `0x004512D0`
  (`NativeSceneRenderK1`), with diagnostic `fcl=` counters. Native driver
  presentation is the production fix; no independent engine defect justified
  retaining clear suppression. Historical measurements remain in
  [the investigation](reverse-engineering/experiments/white-flash-video-capture.md).

  **Untested:** a full install writing a real KOTOR profile (this machine's
  already held a value, which the installer correctly kept), 32-bit Windows,
  older drivers, Optimus laptops, and AMD or Intel, where no such path was seen.

  **Play-tested on 2026-09-25 at 3440x1440: no white flash** when switching
  party members. On that PC the driver resolves Prefer native from the game's own NVIDIA profile, with the global still Prefer layered (read 2026-09-25 with `NvidiaPresentSelfTest describe`), so KMRP's step found a value set on purpose and left it alone; there is no `KMRP_NVIDIA.manifest`. That confirms the setting removes the flash, not KMRP writing it in a real install.
- **Three memory-safety patches from the Kotor Patch Manager project are now
  installed.** Two are VexFlint's and one is Lane Dibello's, each adopted
  rather than re-derived: the replacement bytes are copied verbatim, so the
  behaviour is the one reviewed there. KMRP
  had already folded in KPM's *rendering* fixes -- cube maps, grass tearing,
  soft shadows -- and none of its memory ones, and that split was not
  principled. Two of the three are bounds and lifetime bugs that get more
  likely the more textures and data a session loads, which is what KMRP does to
  this engine.

  They install as ordinary entries in KMRP's own hook table, so the executable
  on disk is not touched and the gold SHA-256 is unchanged at
  `9DD81A75F4888FD67242B682BEE0AB4392EA8923CDF4A020CA3EDD2464C05E0A`. Each
  patch's `original_bytes` was checked to match **both** the clean source and
  the gold image -- KMRP's own delta touches none of those four addresses.

  | site | address | type | what it does |
  | --- | --- | --- | --- |
  | `AurTextureGetMaxTexID` | `0x0041FEB5` | `replace` | saturates the returned id at 4999 |
  | `AddPartToMeshBuckets` | `0x0046BE64` | `replace` | range-checks the id before the indexed write, rejoining at `0x0046BEB1` |
  | `DestroyGrassPolys` | `0x004A847C` | `replace` | zeroes the argument when `+0x3C` aliases `+0x38` |
  | `~CAurTriangleBin` | `0x004A8380` | `replace` | the same, with `eax` for `edx` |
  | `CERFFile::WriteResource+0x272` | `0x005DDE32` | `detour` | `NativeFreeSaveBufferK1` frees the buffer the writer abandons |

  The first two are the texture-bucket overrun: three 5000-entry arrays at
  `0x008194E0` are indexed by driver-assigned GL texture names with no range
  check, and `maxTexID` (`0x007A46BC`) only ever rises. Saturating rather than
  masking, because an `AND` would wrap a legitimate 4500 down to 404 and leave
  stale buckets uncleared. See
  [`reverse-engineering/experiments/texture-bucket-overrun.md`](reverse-engineering/experiments/texture-bucket-overrun.md).

  The grass pair is one allocation stored in two fields that two paths each
  free; `free` (`0x006FB7B2`) guards NULL explicitly, so zeroing the aliased
  argument is a safe no-op. The save detour reclaims one buffer per resource
  written, counted as `sbf` in the diagnostic line.

  The hook tooling had to learn that a hook need not name an exported function:
  `kmrp_controller.is_byte_patch` identifies one, ownership for those is KMRP
  directly, the renderer emits `replacement_bytes` instead of `function`, and
  the drift checker matches them by address. Without that, adding the first
  byte patch would have raised `KeyError` in every one of those checks.

  **Measured in play, not assumed:** across two sessions on this build
  `maxTexID` peaked at 471 and 296 against the 5000-entry array, so the
  overrun was not reached in either -- the patch is a guard, and nothing here
  claims it fixed a symptom that was observed. `sbf` stayed 0 because neither
  session saved.
- **Holding a D-pad direction now scrolls a list, on every screen.** Reported
  on Quest Items: a held Down moved one item and stopped.

  Two layers navigate menus, and only one of them repeated. Where KMRP moves
  the focus itself it has always held-and-repeated -- 400 ms, then every
  120 ms -- which is why the tabbed screens behaved. Where the ENGINE
  navigates, KMRP stands down and emits the retained direction code instead:
  `NavigateFocusK1` declines when a focused control navigates itself and the
  screen has no tab strip, and `KmrpOwnsDirectionsK1` agrees. That path sent
  one press and one release, and `CSWGuiListBox` acts on the press and
  nothing after it -- it has no auto-repeat of its own.

  The emitter now repeats the presses it sends, on the same two constants, so
  a held direction feels identical whichever layer is handling the screen. It
  repeats only what actually went out (`dpadEmitted`), so the screens KMRP
  navigates are untouched and the direction is never delivered twice -- the
  double-step `KmrpOwnsDirectionsK1` exists to prevent. Each repeat releases
  before pressing, because a second press with no release in between is not
  an edge and the engine would ignore it. Counted as `drp` in the diagnostic
  line.

- **A pad that is plugged in shows its badges from the first frame**, instead of
  waiting to be pressed. Reported from the launch sequence: skipping the intro
  movies with the pad and then arriving at a main menu with no badges on it.

  "Nobody has used anything yet" was the state that did not exist. The flag was a
  boolean over two meanings -- pad, or not-pad -- with not-pad as the opening
  value, so a menu reached before any press read as keyboard-and-mouse. It is now
  three: the pad is in use, the keyboard or mouse is in use, or the question is
  still open. While it is open a connected pad answers it, because a pad plugged
  in is a statement of intent where a keyboard sitting there is not. The instant
  either device is actually used the question closes for good, so nothing about
  how the two hand over has changed -- only where they start.

  The connected half had to be taught to the native path too.
  `g_controllerConnected` was maintained only by `ReadPad`, which runs from the
  legacy poll; the native module reads XInput itself, so it knew a pad was
  answering while that flag did not, and the opening state could never have
  fired. `ReadPadAxes` now reports presence either way.

  Worth noting for anyone chasing the same symptom: `ConsumeMovieSkipK1` was
  *not* the culprit. It already raises the active flag when a skip button is
  held, so skipping a movie with the pad did count as pad use. **Playtest
  pending.**

### Added
- **An A badge that follows the focus down the main menu**, and badge art for
  the equipment and quest items screens, which had none at all.

  The main menu's badge is a new kind of binding, `FocusOnly`: it is painted only
  while its control holds the panel's focus and cleared otherwise, so one A
  travels with the selection instead of five sitting there at once. Clearing is
  as much the point as painting -- without it the badge would be left behind on
  the entry the focus just left. The focused control is now part of the state the
  repaint compares against, or the early-out would hold the first frame's badge
  for as long as the screen stayed up, which is the trap the inventory filter's
  caption fell into.

  All five are placed as a **badge group**: sized from the shortest control in
  the group and placed against the widest label in it, so they stand in one
  column at one size. Placing each against its own button gave five glyphs that
  stepped sideways down the list, and made Quit's a fifth larger than the rest
  because it is 81 tall where the others are 66.

  | Button | Label | Was | Now |
  | --- | --- | --- | --- |
  | New Game | 181px | x 194.7, r 19.1 | **x 187.0, r 19.1** |
  | Load Game | 197px | x 187.0, r 19.1 | **x 187.0, r 19.1** |
  | Movies | 121px | x 224.8, r 19.1 | **x 187.0, r 19.1** |
  | Options | 142px | x 214.4, r 19.1 | **x 187.0, r 19.1** |
  | Quit | 74px | x 241.8, r **23.5** | **x 187.0, r 19.1** |

  The installer's re-centring survives grouping without any change to it, and
  the reason is worth recording: its shift is
  `CenterFor(measured) - CenterFor(baked)`, which reduces to
  `(baked - measured) / 2` -- the radius cancels. So giving every member of the
  group the same variants in the manifest makes them all resolve the same
  measured width and shift by the same amount, and the column survives a
  language whose wording is longer.

- **The control offsets came out of the engine rather than a symbol database.**
  A panel's controls are embedded objects and the bind call names each one:

  ```
  0067AE38  push 0x752F0C          "BTN_LOADGAME"
  0067AE4D  lea  eax, [esi+0x5B4]   the embedded control
  0067AE5E  call 0x0040B930         bind
  ```

  `tools/extract_control_offsets.py` reads all 771 of those call sites. Doing it
  mechanically mattered: the four upper main-menu buttons sit on a uniform
  `0x1C4` stride and `BTN_EXIT` does not -- it is bound earlier, at `0x1084` --
  so extrapolating the stride would have put that badge on nothing. The register
  holding the control also varies (`ecx`, `eax`, `edx`, and `ebx` loaded 240
  bytes earlier on the quest items screen), which mispaired two tags until the
  extractor matched `lea`/`push` pairs rather than a fixed register; every
  offset below was then checked against the disassembly.

  | Screen | Button | Offset | Badge |
  | --- | --- | --- | --- |
  | Main menu | NEWGAME / LOADGAME / MOVIES / OPTIONS / EXIT | `0x3F0` `0x5B4` `0x778` `0x93C` `0x1084` | A, follows focus |
  | Equip | BTN_EQUIP / BTN_BACK | `0x3698` / `0x385C` | A / B |
  | Quest items | BTN_BACK | `0x8A8` | B |

  **Playtest pending.**

### Fixed
- **The mouse no longer stops working at random, and the pointer hides and
  returns with the input device reliably.** Reported as two symptoms -- sometimes
  no menu item can be clicked, keyboard only; and the cursor not disappearing for
  the pad and reappearing for the mouse -- which turned out to be one mechanism,
  and two faults in it rather than anything to do with detecting input.

  KMRP parks the pointer near the top of the screen and hides it through the
  engine's own reason mask while the pad is the device in use.

  **A failed park or unpark was forgotten.** The pending flag was cleared
  unconditionally, before the move was attempted:

  ```
  g_pendingCursorToggle = false;         // cleared whatever happens
  if (MoveK1Cursor(!g_cursorParked)) {   // and this can fail
  ```

  `MoveK1Cursor` returns false whenever there is no active GUI manager or its
  viewport is not sized -- during a load, a movie, a scene transition. The
  request was dropped there, and since the edge that raised it had already
  recorded the new device, it could never be raised again until the device
  changed a second time. When the failure landed on the *unpark*, the cursor
  stayed parked and hidden while the player was on mouse, and the per-frame
  re-assert kept snapping it back to the top of the screen: invisible, immovable,
  hit-testing nothing. That is the "I can't press any menu items with the mouse"
  exactly, and as intermittent as whether a GUI manager happened to exist at that
  moment. The flag is now cleared only once the move has actually happened.

  **The module counted its own cursor moves as the player using the mouse.**
  `MoveK1Cursor` goes through the engine's `MoveMouseToPosition`, which forwards
  to `HandleMouseMove` -- the very function KMRP hooks to notice mouse activity.
  So every park, and every re-assert of the park spot, read as though a hand had
  moved the pointer. That broke the detector both ways: several panels place the
  cursor on a default control as they open, so the re-assert undoing it could
  accumulate the 24 pixels and 2 events that mean "the mouse is in use" and hand
  the pointer back mid-controller-session; and while parked, a real movement and
  the snap-back cancelling it both counted, so the distance measured bore little
  relation to how far the hand moved. A guard around the module's own moves now
  keeps them out of the detector.

  One consequence of retrying is that a flip can still be pending when the device
  changes again, which would apply it the wrong way round. The device-change edge
  now *assigns* the flag rather than only raising it, so a stale request is
  cancelled -- which also means a device change wins over a pending F9, the right
  precedence for an override that only applies within a mode. **Playtest
  pending.**

- **The Journal's A and Y buttons do what their badges say.** Reported from
  play: the button labelled A, "Active Quests", was pressed by Y, and the button
  labelled Y, "Sort by Priority", answered to nothing.

  Read out of `CSWGuiInGameJournal`'s dispatcher at `0x006456E0`:

  | Event | Handler | What it does | Pad sent it |
  | --- | --- | --- | --- |
  | `0x29` | `0x00645C8C` | opens Quest Items, via `0x0040BC70` on `[panel+0xFB4]` | X |
  | `0x2A` | `0x006459CE` | Active/Completed -- `0x00645610`, then a re-sort | **Y** |
  | `0x2B` | `0x0064573F` | the sort order -- `inc eax / cmp eax, 4` into `[0x00833A90]` | **Back** |
  | `0x28` | `0x00645CAB` | close | B |

  So the badges were right about the intended layout and wrong about the facts.
  The sort was not unreachable -- Back sends `0x2B` -- but no badge says so, so
  in practice it answered to nothing a player would try.

  A now sends `0x2A` and Y sends `0x2B`, on this screen only, through a small
  per-panel remap table. The native code is **suppressed** for a remapped
  button, which is what makes it a remap rather than an addition: without that,
  Y would sort *and* toggle in one press. The decision is taken at the press and
  remembered for the release, the same way the direction codes do it -- deciding
  again at the release would let a screen change mid-press leave a digital
  description holding a value nothing ever clears, and the button would stick on
  for the rest of the session.

  Back keeps `0x2B`. It is a second way to reach the sort, it collides with
  nothing, and removing it was not asked for. The comment on that binding said
  "Journal quest items", which was wrong -- quest items is `0x29`, on X -- and
  now says what `0x2B` actually is.

  `rmp=` in the diagnostic line counts remapped presses performed.
  **Playtest pending.**

### Changed
- **The item icons ship at 160x160 instead of 192x192**, taking the pack from
  12.4 MB to 8.5 MB: 25.0 KB an icon rather than 36.1 KB. This reverses an
  earlier decision to keep them at native size, so the reasoning for the
  reversal is recorded beside the reasoning it replaces.

  The cost is real and measured. `equip.gui` draws item icons through controls
  whose EXTENT is exactly 192x192 at the authored resolution, so 192 is native
  and 160 is upsampled 1.2x on the largest place icons are drawn -- 24.1 dB
  against 27.8 dB on colour weighted by visibility.

  | Size | Each | 351 total | Visible colour |
  | --- | --- | --- | --- |
  | 192 | 36.1 KB | 12.39 MB | 27.8 dB |
  | **160** | **25.0 KB** | **8.57 MB** | **24.1 dB** |
  | 144 | 20.2 KB | 6.94 MB | 23.5 dB |
  | 128 | 16.0 KB | 5.48 MB | 22.6 dB |

  **The free version of this saving does not exist**, which is why resolution
  was the only lever. DXT1 would have halved the size at 34 dB -- it carries no
  alpha, so it spends its whole budget on colour -- but it needs one bit of
  alpha and this executable cannot upload that at all. The format table at
  `0x0073F36C` holds the no-alpha `0x83F0` and DXT5's `0x83F3` and nothing else;
  `GL_COMPRESSED_RGBA_S3TC_DXT1` (`0x83F1`) appears nowhere in the image.
  Repointing `0x83F0` would hand the transparent three-colour mode to all 5,229
  shipped DXT1 textures, and **1,387 of them use it** -- holes through Jawa,
  Gammorean and Ithorian skins and the BioWare logo.

  **The resize is premultiplied**, and that is a correctness fix rather than a
  refinement: the RGB of a fully transparent pixel in these icons is arbitrary,
  and a straight Lanczos blends it into the visible edge as a fringe. Measured
  on twelve icons, the naive and premultiplied resizes differ by 30.5 dB -- the
  same order as the compression error itself, so doing it the easy way would
  have thrown away much of what the remaining pixels buy.

  `ICON_TEXTURE_SIZE` in `prepare_universal_resources.py` is the one place this
  lives; setting it back to `ICON_SOURCE_SIZE` restores native size and nothing
  else has to change. **Playtest pending.**

### Fixed
- **The full-screen menu backgrounds are compressed.** With the item icons
  converted, they were what was left: an installed Override measured 1008 MB, of
  which all 351 icons are 12.4 MB -- 1.2% -- and forty-nine full-screen
  backgrounds are 768 MB, at 15.68 MB apiece, uncompressed 32-bit. Two of them
  are `lbl_equip` and `lbl_invent`, read exactly when the Equipment and
  Inventory screens open, which is where a residual hitch was reported after the
  icons were fixed.

  Measured on the installed files at 2867x1434:

  | | Size | | Quality |
  | --- | --- | --- | --- |
  | uncompressed | 15.68 MB | | |
  | **DXT1** | **1.96 MB** | 8.0x | 37.7 dB |
  | DXT5 | 3.91 MB | 4.0x | same colour; the alpha is all 255 |

  27 of the 49 are fully opaque -- every `lbl_*` menu background, including both
  of the two that matter -- so they take DXT1, which with no alpha to carry
  spends its whole budget on colour. That is why it scores *better* here than
  DXT5 does on the item icons (36.9 dB), where half the bits go to an alpha
  channel. The engine already uploads 5,229 of its own textures this way. The
  other 22 are loading screens carrying alpha on 0.49% of their pixels, and take
  DXT5.

  Across all 49: **768 MB -> 139 MB**, and opening Equipment reads 1.96 MB where
  it read 15.68 MB.

  Two details worth keeping. DXT encodes 4x4 blocks and these are 2867x1434, so
  the image is padded up to the block grid by repeating its last row and column
  -- padded rather than cropped, because the added pixels duplicate the frame
  border where a crop would shave three columns off it. And the source TGAs
  carry descriptor `0x08`, bottom-left origin, matching TPC's own row order, so
  they are flipped before encoding exactly as the icons are; the icons once
  shipped upside down for want of that.

  **Font atlases are excluded and must stay excluded.** `dialogfont32x32` is
  2048x2048 -- *larger* in pixels than these backgrounds, so a size threshold
  alone would catch it -- and DXT on glyph edges would visibly damage every line
  of text in the game. The selection tests the name as well, and the build now
  fails if the number of backgrounds it compresses is not exactly 49, so a
  change to the shared assets cannot quietly pull a font in or drop a background
  out. **Playtest pending.**

- **The compressed item icons can actually reach an existing installation.**
  The HD icons ship as DXT5 `.tpc` rather than 192x192 uncompressed `.tga`,
  because Inventory and Equipment are the only two screens that stall and the
  only two that draw dozens of icons. On any machine that already had KMRP
  installed, that fix could never land, so the stall stayed.

  Bundled third-party art yields to whatever is already in `Override`, so KMRP
  never overwrites a mod the player installed on purpose -- and the test spans
  texture extensions, because the engine resolves a texture by resref and
  prefers `.tpc` over `.tga`, so a bundled `.tpc` would otherwise silently win
  over a player's `.tga`. But it only asked whether a sibling *existed*, never
  whose it was. Installing `i_x.tpc` looks up `i_x.tpc` in the manifest, does
  not find it -- the manifest holds `i_x.tga` from the build before -- and then
  yields to that `.tga`. **KMRP was deferring to itself.**

  Measured on a live installation patched before the change:

  | | |
  | --- | --- |
  | `.tga` in Override | 1095 |
  | `.tpc` in Override | **0** |
  | at 147,500 bytes (192x192, uncompressed) | 399 |
  | of those, bundled by the current build as `.tpc` | **351** |
  | files recorded in the manifest as KMRP's own | 1196 |

  Those 351 total 12.4 MB as `.tpc` against 51.8 MB as `.tga` -- 4.1x smaller,
  39.4 MB less to load on the two screens that stall.

  Two changes. The sibling test now ignores a sibling the manifest already
  records as ours, since a file KMRP installed is not the player's file whatever
  extension it carries. And installing a texture over our own superseded sibling
  deletes that sibling, so the uncompressed copies do not sit on disk forever
  and do not keep blocking every future install. The sibling's manifest record
  is deliberately left in place: restore skips its hash check when the file is
  gone, and still copies the player's original back if they had one.

  The installer now reports how many it replaced.

  **Not changed:** 48 icons still ship as 192x192 uncompressed, and they are
  KMRP's own art rather than the bundled pack -- 18 empty-equipment-slot
  placeholders and 30 `lbl_*` tab and HUD pieces. They are interface chrome with
  hard edges, where DXT artefacts show far more than they do on item art, and 18
  textures are not what makes a full inventory stutter. Left alone on purpose.
  **Playtest pending.**

- **The X badge sits beside the inventory filter button's caption, whichever
  caption it is showing.** It used to be drawn on top of the words. The badge is
  placed against the measured width of the label, and this button was declared
  as STRREF 32182 -- the bare words "Quest Items", which it never says.

  Its caption is built at runtime from an index:

  ```
  006B3A58  call 0x005ED690               CClientExoApp::GetGuiInGame
  006B3A5D  movzx eax, byte [eax+0xBC1]   the current filter
  006B3A64  inc eax                       the button offers the NEXT one
  006B3A65  cmp eax, 6 / mov 0            six wraps to zero
  006B3A88  mov edx, [ecx*4 + 0x756444]   that index into a STRREF table
  006B3AAC  push 0xA577                   42359, "Show"
  006B3ADD  call 0x005E5D10               append
  ```

  so it reads "Show " plus one of six filter names -- All Items, New Items,
  Quest Items, Equippable Items, Utility Items, Useable Items. Six, not the five
  consecutive strings `41818`-`41822`: "New Items" sits apart at `42165`, and is
  the one the `kmrpx_invnew` resref was named for.

  Measured on the 1166px-wide button with the metrics inside the built archive:
  "Quest Items" is 222px, and placing the badge for it put the glyph on top of
  **every one of the six captions** -- 19px into the shortest, 90px into the
  longest. The first pass at these figures used a font atlas found by globbing
  the repository rather than the one this resolution ships, and understated it.

  Rather than place it against the longest caption -- which never overlaps but
  leaves it floating up to 103px away from the shortest -- the build now bakes
  **one badge per caption**, `kmrpx_invnew0`-`5`, and the module picks the
  matching one from the engine's own filter index. Not by reading the label,
  which would depend on the player's language: `CGuiInGame+0xBC1` plus one,
  wrapping at six, is exactly the index the engine itself used to choose the
  words. Every caption now clears the text by the same 15px:

  Clearance is the gap between the badge's right edge and the first letter;
  negative means the glyph is drawn over the words.

  | Index | Caption | Label | Shipped | Widest-only | Per-caption |
  | --- | --- | --- | --- | --- | --- |
  | 0 | Show All Items | 289px | **-19px** | 86px | 15px |
  | 1 | Show New Items | 300px | **-24px** | 80px | 15px |
  | 2 | Show Quest Items | 337px | **-42px** | 62px | 15px |
  | 3 | Show Equippable Items | 431px | **-90px** | 15px | 15px |
  | 4 | Show Utility Items | 353px | **-50px** | 54px | 15px |
  | 5 | Show Useable Items | 379px | **-63px** | 41px | 15px |

  The middle column is what declaring the six captions but keeping one texture
  would have given: never overlapping, but drifting up to 86px from the words.
  The last is what shipped -- the same 15px on every caption, which is the
  generator's own gap constant, `radius * 0.55`.

  Each numbered texture carries only its own wording in the placement manifest,
  so the installer's existing per-row re-centring against the player's real
  `dialog.tlk` handles each one correctly with no change to it. The unnumbered
  `kmrpx_invnew` is still generated, placed against the widest, as the fallback
  for a module that cannot read the index.

  Three other toggling buttons were declaring only one of their wordings and had
  happened to pick the wider one: Messages' "Show Feedback" / "Show Dialog", the
  Journal's "Completed Quests" / "Active Quests", and its four sort orders. They
  now declare all of them. No English art changes, but the installer re-resolves
  these against the player's own `dialog.tlk`, so an undeclared variant is an
  overlapped badge in any localisation where the other wording is longer. These
  keep a single texture: their captions differ by far less, and each would need
  its own index read to do better. **Playtest pending.**

### Removed
- **The D-pad no longer moves focus onto the in-game menu's tab strip.** That
  layer was built before LT and RT changed screens; with those working it was a
  second, worse way to do the same thing, because focus could sit on a tab frame
  and a direction press then had two possible meanings depending on invisible
  state. The strip is no longer a focus target at all: every direction press
  acts on the content of the tab being shown. LT and RT change screen, X still
  cycles sub-tabs.

  Removed with it, each having existed only to serve focus sitting on a frame:
  the frames walk and the enter-content press, both routes back up to the strip
  (off the top of a list, and off a content panel's top boundary), the
  A-on-a-focused-frame bridge and the request the input hook raised for it, the
  tab-frames-only candidate filter, and five helpers left with no callers. The
  `entered`, `returned` and `activated` counters went too, since nothing could
  increment them any more. **Playtest pending.**

### Added
- **The diagnostic line's format and argument list are checked against each
  other.** `check_controller_drift.py` now parses the `wsprintfA` call, counts
  conversions against top-level arguments, and reports the worst-case width
  against the buffer. This is the bug it exists for: a conversion was once
  inserted mid-format with its argument appended at the end of the list, so
  every field after it printed the wrong variable, and the widened line overran
  a 512-byte stack buffer and tripped the `/GS` stack cookie -- the game froze
  on load and the cause looked nothing like a logging change. Verified to fail
  by introducing a mismatch deliberately.

### Fixed
- **Left and right on the equipment screen move sideways instead of jumping a
  row up.** The 3x3 slot grid is 192x192 cells on a row pitch of 150, so
  consecutive rows overlap by 42 pixels while the columns, on a pitch of 268, do
  not overlap at all. The focus layer waived its cross-axis penalty outright
  whenever two controls overlapped on that axis, so pressing right from Body
  scored the correct neighbour (Right Arm), the slot above it (Hands) and the
  slot below it (Right Weapon) at exactly 268 apiece -- same horizontal step, all
  three counted as "in the row". The tie-break is a strict less-than, so the
  first in the control array won, and the array runs top to bottom.

  The waiver is now a discount: a candidate that still touches the row pays a
  third of the rate one that misses it entirely pays, rather than nothing.
  Scored against the real geometry from the generated `equip.gui`, over all nine
  cells and all four directions, the old rule was wrong eight times -- every one
  of them a left or a right, with up and down always correct because the columns
  do not overlap -- and the new rule is wrong none. **Playtest pending.**

### Added
- **Rumble works.** The engine's rumble subsystem was never removed from the PC
  build -- `UpdateRumble` ticks every frame, the pattern evaluator and the mixer
  are both intact, and the module already forwarded the result to XInput. One
  field stopped all of it. `PlayRumblePattern` tests the caller's index against
  the pattern *count* before anything else:

  ```
  005FB49F  cmp ebp, dword ptr [ecx+0x344]
  005FB4A5  jge 0x5fb536                      -> return 0, nothing queued
  ```

  and that count is zero for the life of the process, so every rumble the game
  asked for was dropped at the door. Two instructions in the entire class write
  those fields -- the constructor zeroing them (`0x005FC15C`, `0x005FC168`) and
  the destructor freeing and re-zeroing (`0x005FC82A`, `0x005FC844`) -- found by
  sweeping every instruction in the class's address range, not by inference.
  The loader went with the Xbox build.

  KMRP now supplies the table, and nothing else changes: `PlayRumblePattern`
  appends an instance, `UpdateRumble` walks the list taking each motor's maximum
  through `CSWRumblePattern::GetMagnitudes`, and the detour already sitting on
  `0x005F7617` forwards the pair to XInput.

  **Which patterns exist is measured, not invented.** Two exhaustive sweeps of
  the shipped content:

  | Source | Swept | Patterns found |
  | --- | --- | --- |
  | 2DAs with a `rumblepattern` column | all 209 in `chitin.key` | `footstepsounds` → 17; `visualeffects` → 11, 14, 16, 20 |
  | NCS calls to routine 370, `PlayRumblePattern` | all 401 bifs, rims, erfs and mods | adds 5, 12, 13, 15 |

  The union is 5, 11, 12, 13, 14, 15, 16, 17, 20, so the count is 21 and every
  index nothing references is silent rather than guessed at. The same sweep
  found **no** call to `StopRumblePattern` anywhere in the shipped content, which
  settles the loop flag: a looping pattern would never be stopped and the motors
  would run until the area unloaded, so every entry is one-shot.

  | Pattern | What fires it | Shape |
  | --- | --- | --- |
  | 5 | `k_pend_1b_area2` | a swell, ~1.1s |
  | 11 | tarentatek/terentatek arrivals, `VFX_FNF_TERANTANAK_DEATH` | slow and heavy, ~0.9s |
  | 12 | `k_pkor_ceil_fall` | the hit, then debris, ~1.2s |
  | 13 | `k_pkor_ther_dest` | demolition: full scale, long tail |
  | 14 | all seven grenade VFX plus 18 script sites | a crack and a fast decay, ~0.45s |
  | 15 | `k_pend_rumble01` | a sustained tremor, ~2.2s |
  | 16 | `k_pend_area02`, `VFX_IMP_SCREEN_SHAKE` (cutoff 30) | strong and sustained, ~1.6s |
  | 17 | `footstepsounds` rows 5 and 10, both `Stomp` | one short heavy footfall |
  | 20 | Force Choke, Force Push, Force Wave | a shove, no crack |

  **What each one feels like is authored**, and that is the honest limit here:
  BioWare's envelope data went with the Xbox build and cannot be recovered from
  the PC files. The *mapping* is not authored -- each shape is cut to the events
  the sweeps name.

  The table is allocated with the engine's own `operator new` (`0x006FA7E6`),
  because the destructor frees it with the matching `0x006FA390`. The hook now
  also takes `UpdateRumble`'s own `this` from `EBP` and refuses to install
  unless it matches the module's pointer walk, since a table written to the
  wrong object would be handed to `free()` later. **Playtest-confirmed on a
  real pad**: a frag grenade, pattern 14, rumbles.

  *Superseded 2026-09-25:* the shapes above are no longer KMRP's own. BioWare's
  `rumble.2da` turned up, published by the OpenKotOR wiki, and the module now
  installs all 22 of its rows as authored; see *Rumble uses BioWare's own
  patterns* above.

  This also settles which magnitude drives which motor, previously left open:
  `0x005F760F` loads envelope B's maximum into `EAX` and `0x005F7613` loads
  envelope A's into `ECX`, so A is the heavy low-frequency motor and B the light
  high-frequency one -- which is the pairing the shapes were cut for.

### Fixed
- **The D-pad moves through the Powers, Feats and Skills lists.** It could not
  before: the press was swallowed and nothing on those screens moved. Their
  selection is not a focused control at all but a cursor owned by the screen, so
  neither a retained event delivered to a control nor the module's own spatial
  focus layer could reach it. Measured in the clean executable --
  `CSWGuiInGamePowers::HandleInputEvent` serves all eight direction events from
  one arm at `0x006F297B`, which walks a cursor object at `panel+0x19FC`
  (`+0x0C` column, `+0x0D` row, `+0x04` the count) through `0x006CDD80`, then
  stores the resulting selection at `panel+0x19C4` via `0x006F1460`.
  `CSWGuiInGameAbilities` does the same at `0x006AE818`/`0x006AE839`, and
  `SKILLS`, `FEATS` and `MAP` are built the same way.

  Behind the tab strip, `NavigateFocusK1` asked `PanelNavigatesItselfK1` with
  `reachable = false`, which by design drops the panel half of the test and
  leaves only the control half, so the panel was never dispatched to and the
  press fell through to the spatial layer, which sees nothing there because the
  grid is not made of controls. The screen is now handed its own direction event
  directly, and before the focused control rather than after: these screens own
  all four directions and forward to their own description box where that is
  what they mean (`0x006F299E` takes `0x3A` and sends `0x32` to the listbox at
  `+0xFCC`), so a description list holding focus would otherwise swallow up and
  down and leave the grid frozen.

  One deliberate consequence: up no longer climbs back to the tab strip on these
  screens. The grid wraps -- `0x006CDDB8` sets the row to 0 on passing the last
  -- so there is no top edge to detect. LT and RT still change screen, which is
  what the strip was being focused to do. **Playtest-confirmed**: the D-pad
  moves through the Powers, Feats and Skills lists.

### Fixed
- **R3 free look no longer crashes the game.** Raising the input device count so
  the engine polls a pad claimed a device that DirectInput never created, and
  nothing allocated its raw state block. `CExoRawInputInternal::GetLastState`
  indexes that block as `[rawInput+0x30] + (deviceIndex - 2) * 0x74`
  (`0x005E397F`-`0x005E3985`), so with the base null it read address 0. Measured
  under x32dbg on the live game: `0x005E399B`, `mov eax,[eax]` with `eax = 0`,
  called from `CExoInputInternal::GetEvents` at `0x005E2968` with `(2, 0)` — the
  pad's index and `DIJOFS_X`. Free look is what reaches it because vanilla
  registers the analog stick events in `ICPC` and `ICFreeLook` only, and the
  enter handler at `0x006216C7` calls `CExoInput::ClearEvents`, emptying the
  buffered records the pad normally speaks through. The module now allocates the
  block alongside the device count it raises, with the engine's own
  `operator new`, and only when the slot is null so a real DirectInput joystick
  keeps its own. Only two functions in the image index that array —
  `GetJoystickBuffer` at `0x005E31D4`, which the module already declines, and
  `GetLastState` — and a sweep of `0x005E2E00`-`0x005E3A00` finds no store to
  the pointer and no null test on it, so nothing gates on it or frees it.
  **Playtest-confirmed on a real pad**: R3 enters and leaves free look
  without crashing.

  A first attempt detoured `GetLastState` itself and was withdrawn: it sourced
  its parameter from `EAX` while also excluding `EAX` from restore, so the
  re-executed `cmp eax,[0074D3D0]` compared the handler's return value against
  the joystick index instead of the device index. It did not fix the crash and it
  broke controller/keyboard device-activity detection.

### Added
- **Linux/Proton diagnostics and a reproducible Steam Deck procedure.** A new
  case-sensitive package audit checks all 48 resolution archives, 3,889 GUI
  resources, referenced font pairs, archive collisions/paths, and the active
  target-name font chain. A read-only report collector records hashes, manifests,
  resolution, key HUD/font resources, and case collisions without copying game
  content. The Protontricks install/restore workflow and remaining stable,
  Experimental, controller, and hardware matrix are documented without claiming
  unperformed gameplay tests. See `docs/linux-proton-steam-deck.md`.
- **Optional Xbox controller support is now integrated under Advanced Settings.**
  KMRP embeds Saul0097's KPM Xbox Controls K1 1.2 module and a statically linked
  KOTOR Patch Manager runtime, generates a hash-bound seven-detour configuration,
  and uses ownership manifests for safe install and restore. The option is off by
  default and enables the bundled ASI loader when selected. Automated regression
  covers exact hook bytes, TOML structure, foreign-config refusal, rollback, and
  restore; a named-copy Windows launch loaded both modules and showed `E9`
  detours at the original six sites without changing the executable on disk. Physical
  XInput gameplay and Proton/Steam Deck remain untested. Dynamic, original KMRP
  A/B/X badges now appear on ten verified Character, Container, Save/Load, and
  Upgrade action buttons while XInput is connected, and clear on disconnect.
  Normal and highlighted button fills are both covered so focused controller
  navigation does not hide the badge. All 480 resolution-specific
  textures and control mappings are regression-checked. The PC data's retained
  Xbox strings and seven legacy textures remain unused because their console
  mapping conflicts with this module. See `docs/controller-support.md`.
  *Since superseded:* this is the first integration. The component is now KMRP's
  native path -- the pad driving the game's own input pipeline, 18 detours and 4
  byte patches, prompts in four controller families -- and it is on by default
  since 2026-09-24; see the controller entries above.

### Changed
- **Mod-build compatibility now has an explicit supported-input and install-order
  contract.** The exact LAA-only source variant is accepted, K1CP/K1R content
  installs before KMRP, separate UniWS/High Resolution Menus/4 GB steps are
  replaced by KMRP, and KOTORganizer's manual-patch workflow is documented.
  KotOR Patch Manager and another public executable-fix set were audited rather
  than treated as automatically compatible; their remaining hash/restore limits
  are stated in `docs/mod-build-compatibility.md`.

### Fixed
- **Controller button badges now sit next to the button's words, and use the
  words your game actually shows.** The A/B/X badge used to sit at a fixed
  distance from the button's left edge, while the game centres a button's label —
  so on a wide button such as the 978-pixel "Upgrade Items" the badge floated most
  of a screen away from the text it belonged to. It is now placed against the
  measured width of the label, about thirteen pixels to its left, the way the
  original Xbox release drew it.

  Which words those are is no longer guessed. All ten buttons store a `dialog.tlk`
  string reference rather than literal text, and the first version of this
  measured a hand-written list of English labels that was wrong for five of the
  ten: the Container "Cancel" button and both "Back" buttons actually read
  "Close", the save/load button reads "Save" or "Load" rather than always "Load",
  and "Switch To Give Items" is two shorter strings that add up to something
  else. The patcher now reads those references out of your own `dialog.tlk` at
  install time and re-places each badge against the real label, so localised
  installs are measured correctly too. Where a button's wording changes while the
  screen is open — save versus load — it is measured against the wider of the two
  so the text can never overlap the badge. If `dialog.tlk` cannot be read, the
  English placement is used and nothing fails.
- **A controller-support conflict no longer aborts the whole patch.** Every
  reason the optional component could not install -- a `patch_config.toml` owned
  by another KPM mod, a missing ASI loader, or a build without the controller
  resources -- threw `InvalidDataException` out of `ApplyInPlace`. A user who
  happened to have any other KPM mod installed therefore got no fonts, no GUI
  archives and no executable patch either, with a .NET stack trace as the only
  explanation; `dist/KMRP.startup-error.log` recorded exactly that. The ownership
  guard itself was right and is unchanged -- KMRP still never overwrites a file it
  does not own. It now reports and skips, which is how
  `DriverCompatOperations.Install` has always handled the identical case
  ("Left the existing dinput8.dll alone"). Optional components decline; they do
  not take the install down with them.
- **Full-screen movies are no longer cropped on a screen wider than the movie.**
  KOTOR derives its Bink scale from the client *width* alone -- `fdiv` of client
  width by movie width at `0x004057CB`, with height never read -- so at 3440x1440
  a 640x480 logo scaled by 5.375 to 3440x2580 and lost 1140 rows off the top and
  bottom. Gold v24 redirects `0x004057AC` into a `.kmv` stub that takes the
  smaller of the width and height ratios, so every movie is letterboxed or
  pillarboxed rather than cropped, and vanilla and upscaled replacements share
  one policy. Verified by simulation across five client/movie pairs and by
  patching a clean executable end to end; **not yet play-tested**.

  Two failures are recorded rather than quietly fixed. The tool that does this
  existed since 2026-09-05 but was wired into nothing and had an empty expected
  output hash, so it had never been run to completion. And its stub jumped to
  `0x0087703C`, one byte inside the shared `mov [esp+0x14], edi`, which would
  have resumed on `7C 24` -- a `jl` into nothing -- on every movie. The
  displacement is `0x0A`, not `0x0B`; it was caught by disassembling the built
  image rather than the intended assembly, and the builder now checks that every
  internal branch lands on an instruction boundary.
- **Holding a D-pad direction now repeats in menus instead of stepping once.**
  The four directions went through the module's held-key demand set, and that set
  produces exactly one edge per state change, so a held direction moved the
  selection a single row and then sat there. Only the right stick repeated, and
  the upstream source says why: DirectInput reports key transitions only. A
  keyboard does not behave that way -- holding an arrow makes the OS auto-repeat
  and the engine sees a stream of keydowns -- so holding a direction was strictly
  *less* faithful than the keyboard it emulates. The directions are now driven as
  repeating taps through `SendInput`, the same mechanism the right-stick scroll
  already used: the press acts immediately, the next waits 400 ms, and the rest
  follow every 120 ms. Pressing a second direction hands over and restarts the
  delay, and holding two at once does nothing rather than walking diagonally at
  double rate. Reported from play-testing; the repeat rate itself has not been
  play-tested yet.
- **The Character Scripts and Feedback screens are no longer rebuilt from stale
  prototype geometry.** `fix_feedback_list_prototypes.py` rewrote each listbox's
  `PROTOITEM` extent to its parent's content area, on the assumption that those
  coordinates share the parent's space. They do not: upstream ships prototypes
  sitting above and to the left of their own parent (`scriptselect`
  `LST_AIState` parent `TOP=103`, prototype `TOP=84`), which no absolute reading
  explains, and the play-tested 3440x1440 gold files leave every one of them at
  its vanilla value while scaling the parent listbox fully. The rewrite shipped
  and the Character Scripts screen came back broken from play-testing. The pass
  is disabled, both screens now match gold field for field, and
  `Test-GeneratedGuiGeometry.py` asserts these extents equal what upstream ships
  -- the inverse of what it asserted before. The 3840x2160 report that prompted
  the change is unexplained again and needs a different diagnosis.
- **Controller buttons can now skip Bink movies.** KOTOR suspends its ordinary
  input loop during playback, so controller-generated keyboard events were
  never produced. A verified seventh runtime detour polls XInput once per movie
  frame and edge-triggers cancel for A, B, LB, or Start.
- **Controller prompt badges remain visible on focused buttons.** The earlier
  implementation changed only the normal button border, but controller
  navigation selects the separate highlight border immediately. Both empty
  fills now receive the badge while an XInput pad is connected.
- **Controller support no longer hides and parks the Windows mouse cursor on
  startup.** Keyboard/mouse remains immediately available; F9 still toggles the
  optional parked controller-only cursor state.
- **Opening Save/Load with controller prompts active no longer dereferences the
  wrong GUI object.** An unreleased prompt build treated packaged GUI list order
  as the live panel control-array order and crashed in `SetFillImage` at
  `swkotor.exe+0x14C3E`. Runtime prompt assignment now uses the ten verified
  embedded button offsets from the K1 1.0.3 class-layout database. The report,
  matching Windows crash dump, and rejected lookup are recorded in
  `docs/controller-support.md`.
- **Full-screen movies no longer request a separate 640×480 display mode.** Gold
  v23 changes the comparison operands at FILE `0x3D6C` / `0x3D78` and the
  temporary-mode operands at `0x1F5B3B` / `0x1F5B43` to 3440×1440;
  `ResolutionPatch` strictly replaces all four with the selected resolution.
  The Bink renderer itself was confirmed to derive scale and centring from the
  live client rectangle and BIK dimensions, so movie files are not stretched or
  rewritten. A published helper's ambiguous second signature was rejected after
  it matched unrelated instructions. Four output resolutions pass structural
  regression; actual movie playback and minimize/focus transitions remain
  untested. See `reverse-engineering/movies.md`.
- **KMRP now enables Large Address Aware / 4 GB virtual-address support on
  64-bit Windows.** Gold v22 changes only
  `IMAGE_FILE_HEADER.Characteristics` at file `0x926`, from `0x010F` to
  `0x012F`. The exact clean executable with that one bit already set is accepted,
  normalized for deterministic patching, and backed up unchanged; restore
  returns either supported input byte-for-byte. Other executable changes remain
  rejected. `testing/regression/Test-LargeAddressAware.ps1` covers both inputs,
  identical output, an unrelated-header rejection, and both restore paths.
  Memory-heavy gameplay remains untested.
- **The remaining reported 3840×2160 HUD and full-screen layout defects are now
  generated from measured geometry instead of width-scaled upstream defaults.**
  `optfeedback.gui` aligns each embedded row prototype with its scaled parent
  list and scrollbar, restoring the full text pane. `scriptselect.gui` now does
  the same for the Character Scripts list and description pane, whose frame had
  scaled while its content rows remained at 640×480 coordinates. The shared
  `confirm.gui` panel now contains both action rows instead of ending 115 pixels
  before Cancel at the tuning scale. The target name/health strip
  and transient journal, credit, XP, item, stealth, and alignment notifications
  now use the shared height-based UI scale and the play-tested 3440×1440 gold
  proportions. `testing/regression/Test-GeneratedGuiGeometry.py` reads all 48
  packaged archives and verifies the active HUD, both affected prototype pairs,
  and confirmation-child containment.
  The packaged 3840×2160 files were installed and hash-verified. **Tested in
  game at 3840×2160 by the maintainer on 2026-09-28** and reported to look
  right; issue #4 closed that day.
  *Superseded in part:* the prototype rewrite for `optfeedback.gui` and
  `scriptselect.gui` was reverted on 2026-09-06 -- see *The Character Scripts and
  Feedback screens are no longer rebuilt from stale prototype geometry* above --
  and on 2026-09-24 those screens got a scrollbar gutter and centred rows
  instead. The HUD, notification and confirmation parts stand.
- **Windows display scaling no longer applies a second zoom layer to KMRP's
  resolution-aware interface.** In-place installs now add the per-user
  `HIGHDPIAWARE` compatibility flag for the selected `swkotor.exe`. KMRP records
  the exact prior compatibility string in `KMRP_DPI.manifest`; restore puts that
  string back only if the value still equals what KMRP installed, so a later user
  change is never overwritten. Permission failures leave the registry unchanged
  and report the manual Compatibility-tab fallback. The four ownership paths are
  covered by `testing/regression/Test-DpiCompatibility.ps1`. Automated on Windows
  11 build 26200; visual tests at 125%, 150%, 175%, and 200% and Windows 10 remain
  untested.

---

## [2.10.0] — 2026-09-04

First tagged release, and the first public one: **KMRP 1.0**. The tag and the
GitHub release keep the internal number, and its Properties → Details report
2.7.0.0 (see [1.5.0]). `PatchVersion` in
`src/patcher/KmrpPatcher.cs` reads `2.10.0-mapnotes`; gold snapshot
`swkotor_gold_v21_mapnotes.exe`, SHA-256
`9ACE45023EAB9063803136E6C312E5E87DD85E07E33CCB5525C04DCA38C478DC`.

### Added
- **Area map fog now covers the whole map.** The grid was built and normalised
  inside the 1478x720 marker overlay while the map picture was drawn on a
  1720x720 canvas, so 242px down the right showed picture no fog tile ever
  covered. Gold v19 rewrites `0x006944A8` / `0x006944C4` from
  `fdivr [shared constant]` to `fidivr [ebx+0x0C]` / `[ebx+0x10]`, stepping the
  grid by the live rectangle instead of a constant, and gold v21's Option D sizes
  the canvas so the map content fills its frame, `LBL_Map` cropping the surplus
  as vanilla does. See `reverse-engineering/area-map-surface.md`.
- **250 map-note position corrections** from *K1 Area Map Fixes* by Derslok,
  GPL-3.0, used with permission. Only the data is taken; the lookup is KMRP's and
  needs no hook of its own, because the wrapper KMRP already installs at
  `0x0086D000` receives the note's world position as its own first two arguments.
  Optional under Advanced Settings. See `reverse-engineering/map-markers.md` §7.
- **K1 Modern Driver Compatibility 1.2.0** by Synchro, MPL-2.0, bundled with
  permission and installed unless turned off. Two files beside `swkotor.exe`;
  the executable is never touched. Its eight patch sites were checked against
  every byte KMRP writes: 0 of 8 collide, and 8 of 8 still hold the bytes it
  expects. See `docs/third-party-driver-compat.md`.
- **Party Portraits** by MadDerp and the **KOTOR 1 HD Icon Pack 1.0** by
  JackInTheBox, both bundled with permission and not optional.
- **Advanced Settings** in the patcher — a settings view in the same card, with a
  cross-fade, for turning the two optional components off. The choice persists in
  `%LOCALAPPDATA%\KMRP\settings.json`.

### Fixed
- **Map clicks landed 141px right of the pointer** after the map surface moved.
  The hit-test wrapper centred the canvas in the window, but `LBL_Map` is placed
  by the overlay and the canvas overhangs it. Since the overlay is
  `screenWidth // 2`, the inset collapses to `window / 4`: eleven bytes replaced
  by eleven, no relocation. Measured live before and after -- 719, then 860.
- **Hand-tuned 3440x1440 layouts reached only 17 GUI files.** The transfer was an
  allow-list and had drifted, so 23 tuned files -- `abilities.gui`, `store.gui`,
  every options screen -- shipped upstream's extents at every other resolution and
  their text ran to the edge of the artwork. The set is now derived from which
  files actually differ, covering 39.
- **A gap between the map and its frame.** The frame's opening measured 726 rows
  against a 720-row map. `tools/fit_map_frame_art.py` moves the top edge down 5
  and the bottom up 1, touching only the frame's own columns.
- **Bundled artwork no longer overwrites another mod's files.** A bundled file
  already in `Override` that KMRP's manifest does not claim is skipped, so K1CP's
  `ia_class8_004.tga` and `ia_class9_003.tga` survive. Scoped to the bundled art;
  KMRP's own files install as always.

  executable in place.** `IsVerifiedPatchedInstall` called an install patched
  whenever the sidecar's `patchedSha256` matched the file on disk, which proves
  only that nothing edited the executable since — not that those bytes came from
  the current build. `--in-place` therefore exited 0, rewrote the sidecar, and
  skipped the executable: reinstalling over gold v19b left `0x006944A8` still
  reading `fdivr dword ptr [0x008750A0]` instead of the new
  `fidivr dword ptr [ebx+0x0C]`. The Gold branch of `ApplyInPlace` now rebuilds
  the expected bytes from the verified clean backup and compares; anything else
  is restored and re-applied. The sidecar also records `goldTargetSha256`, the
  gold hash of the build that patched the install, which is what the check falls
  back to when no backup is available. Reusing the same `PatchVersion` string
  made the old behaviour easier to hit but was never the cause. Covered by
  `testing/regression/Test-ReinstallOverOlderBuild.ps1`.
- **Area map markers no longer shrink as the map grows.** Map note, party and
  player-arrow rectangles were built from vanilla immediates while the marker
  overlay scaled with the screen, so at 3440x1440 they were 3.4x smaller
  relative to the map than in vanilla. **Fourteen** sites now scale by
  `max(1, height/720)`, giving 2x markers at 1440p: four sizes, eight centring
  offsets and two control extents. A map note has separate selected and
  unselected draw paths, and `mm_barrow` and `lbl_mapcircle` each carry their own
  control extent — the first two attempts scaled only some of them. Gold v18.
  See `reverse-engineering/map-markers.md`.

### Documentation
- Repository documentation set: `LICENSE` (GPL-3.0), `CONTRIBUTING.md`,
  `CODE_OF_CONDUCT.md`, `SECURITY.md`, this changelog, issue and pull request
  templates, a continuous integration workflow, `.gitattributes`, and indexes
  for `docs/` and `reverse-engineering/`.
- **A byte-level audit of the patched executable.** At the time this entry was
  written, `reverse-engineering/binary-inventory.md` called a merged 893-byte
  presentation span “changed bytes.” That wording was corrected on 2026-09-05:
  the current inventory counts actual unequal byte positions separately from
  the readable merged spans and ties every run to the document explaining it;
  `tools/build_binary_inventory.py` regenerates it and exits non-zero if any run
  has no write-up. Its first run found six patch sites that were implemented and
  explained in build scripts but had never reached a document — including the
  reference build's baked-in 3440x1440 constants and the two guards that were
  blanking stack counts. Those six are now written up.
- A plain-language summary of every executable change, above, so the patch can be
  understood without reading the version history.

### Changed
- `README.md` rewritten for people who have not seen the project before:
  what it is, how to install and undo it, what it fixes, and how it works.

---

## [2.7.0] — 2026-09-02

Gold snapshot `swkotor_gold_v15_popup.exe`
(`79356D1A92637C1B5C619B530FDA742A622A330E19AD628DBA19464202425048`).

### Added
- Shared message popup (tutorial hints and confirmations) rebuilt: auto-fit
  height stop, width cap and icon rect raised in the executable, with the
  `confirm.gui` layout generated per resolution from a play-tested table.
- Thirteen tutorial icons shipped at the popup's icon size per resolution, with
  `tutorial.2da` repointed at private copies so the eight shared source
  textures keep their existing sizes everywhere else.

### Fixed
- **Message text clipped mid-word.** The auto-fit loop widens the popup only
  while it is narrower than a cap authored for 640×480, so at any HD size the
  loop never ran.
- **The patcher could not install over an existing installation.** Four places
  assumed every install was a first install, so no build could ship a changed or
  added Override file without a full restore first; three of them reported it as
  a resolution mismatch. An interrupted install could also leave a backup file
  that permanently blocked retries.
- Tutorial icons were written upside down, and were generated from KMRP's own
  scaled output rather than the stock texture pack.

### Changed
- Patcher executable now carries version information (product, description,
  version, copyright) instead of a blank description and `0.0.0.0`.

## [2.6.0] — 2026-09-02

Gold snapshot `swkotor_gold_v14_minimap.exe`
(`1F1684A5DC8BC440B2C8FF0194873315EDD39DE1C1039CB2E73861A4B3732504`).

### Fixed
- **HUD minimap content was not zoomed to the player** at resolutions the engine
  did not recognise, and the fog-of-war grid did not match the zoomed map.
  Added as the `.kmz` and `.kfg` sections.

## [2.5.0] — 2026-08-31

### Fixed
- **Item stack-count numbers disappeared** once the font was enlarged. The label
  is built in the inventory row's `SetRect` rather than any `.gui`, and is
  bottom-right-aligned inside the icon box, so scaling the icon left it behind.
  Three of its four constants were `imm8` operands capped at 127, so the
  arithmetic was relocated into a `.ksc` stub with `imm32` operands.

## [2.4.0] — 2026-08-31

### Fixed
- **List rows grew every time a list was repopulated** — a vanilla BioWare bug,
  reproduced with a `.gui` byte-identical to the original. Invisible at low
  resolution because growth is clamped by box height; measured ratcheting
  42 → 56 → 126 on the Powers tab with a larger box.

## [2.3.0] — 2026-08-31

### Fixed
- Inventory, Abilities and Store rows and icons stayed vanilla-sized, being
  driven by hardcoded constants no `.gui` edit can reach.

## [2.1.0] — 2026-08-30

### Fixed
- **Inventory crash** on items with long descriptions. The line-breaker's only
  guard compared against the start of the string rather than the current line,
  so an unbreakable line looped until the allocator failed.

## [2.0.0] — 2026-08-29

### Added
- First universal release: one patcher covering **48 resolutions** across 4:3,
  16:10, 16:9, 21:9 and 32:9, replacing the earlier 3440×1440-only gold patcher.
- Resolution-aware font scaling (`max(1.0, height / 720)`) carried on the font
  atlases' TXI metrics, list-row scaling, and a height-derived dialogue
  letterbox.
- Verified backup and restore for the executable, INI and Override folder.

[1.5.1]: https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/compare/v1.5.0...v1.5.1
[1.5.0]: https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/compare/v1.0.0...v1.5.0
[2.10.0]: https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/releases/tag/v2.10.0
