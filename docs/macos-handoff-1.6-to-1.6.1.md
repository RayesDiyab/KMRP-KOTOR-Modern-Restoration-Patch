# macOS handoff: everything from 1.6.0 to 1.6.1

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md). Read it before editing
> this file, and check the result still meets it: measured claims only, every
> site tabulated, rejected alternatives and corrections kept visible, and
> anything untested labelled as untested.

**Kind: handoff.** Started 2026-12-06 at the maintainer's request. Mac players have **KMRP
1.6.0** (`macos/VERSION` says 1.6.0; the package is `KMRP-macOS-1.6.0.dmg`, its port record
[`macos/PORT-1.6.md`](../macos/PORT-1.6.md)). Windows tagged `v1.6.0` at `14dbe7b` on
2026-11-13. This document holds everything Windows has changed since that tag that the Mac
needs, and lists the rest, Windows' alone, at the end with the reason. It continues
[macos-handoff-1.5-to-1.6.md](macos-handoff-1.5-to-1.6.md), which now ends at item 144.

**How it was made.** A commit-by-commit check of `v1.6.0..84084f3` (26 commits, 2026-11-14 to
2026-12-06), against the CHANGELOG's Unreleased section and
[`1.6.1-issue-fixes.md`](1.6.1-issue-fixes.md). Items 145 to 156 were written in the 1.5-to-1.6
handoff as their changes landed; they moved here on 2026-12-06 with their numbers and their
text, because the CHANGELOG, the crash audit and the code cite them by number. Where the check
found one of them incomplete or wrong, a paragraph headed **Added 2026-12-06** or
**Corrected 2026-12-06** says so. Items 157 on are new.

**Checked again on 2026-12-07** against every commit of `v1.6.0..083b43d` (42 commits, to
the EAX experiment): items 161 to 179 were written as their changes landed, and every
commit is either an item below or a row of the Windows-only table at the end. The overview
table had no rows for 168 to 178 until this check, and rows 161 to 167 still said
"uncommitted"; both are corrected.

**Checked again on 2026-12-08** against every commit of `v1.6.0..da57772` (60 commits), before
the maintainer moves to the Mac. The 18 commits since the last check are items 180 to 189, item
190 (ae65c31, which had no item), or rows of the Windows-only table. Item 191 is new and comes from
no commit: the maintainer asked for Live Adaptive Layout to be complete on the Mac, as on
Windows and Linux. "Starting on the Mac", after the overview table, groups every item by what it
asks of the Mac.

**Added on 2026-12-08, on the Mac:** item 150 is done (built and tested, not seen in play), and
items 192 to 202 are an optimization list brought by the maintainer, each claim read again in the
source, with corrected fixes (section "Optimizations checked on 2026-12-08"). Their Windows parts
are in [windows-handoff-2026-12-08.md](windows-handoff-2026-12-08.md).

**Added on 2026-12-09, on the Mac:** the mouse and keyboard HUD's boxes (148) and action shapes
(180) measured in play, and the room reverb and Headphones 3D of issue 117 made with Apple's own
audio ([macos-reverb.md](macos-reverb.md)), which this handoff had as Windows only.

**Windows' answer, merged on the Mac on 2026-12-08** (`2341383`, `ab0c0fc`, pulled over this
file's uncommitted edits with no overlap): Windows made 192 to 199 and left 200 to 202, and
corrected three claims of the list (each now marked where it stands below). What that asks of the
Mac is under each item as **Windows' answer**: the shared tools and C (194, 195, 197, 198) come
with any Mac build from `ab0c0fc` on; 198 was a correctness bug after all; 192's two extra loops
are ones the Mac's list already names; 193's swoop guard has no Mac counterpart; 196 and 199's
fixes are Windows' alone. The Mac's state after building them is in the overview table.

**Done on the Mac on 2026-12-08** (uncommitted when written): every item that asks something of
the Mac was ported, built and run through `Test-MacAssets` and the Mac suite (installer, App Store,
KPM ownership, fullscreen, the layout patch's 75 sites, memory safety), all passing. What was seen
in the Steam game at 1512x982 with a pad, and what was not, is in each row of the overview table.
Not seen in play: items 152 and 163 and the combat notice's glyph (no fight was reached by pad or
by a test script), 145 (workbench), 154 (party selection), 172 (free look), 169 (sounds), and the
App Store game (178). Items 181 and 182 were seen with test talk tables made from the English one
(line 210 replaced; `dialogf.tlk` with "[F] " before Trask's line 10314), not with a translation.
**Glyphs at 80% of the button itself, on the Mac since 2026-12-08.** As first ported, the
caption badges (`overlays.cpp`, Windows' `ShowK1BadgeOverlay`, audit sites W1 to W3 and W8) and
the Text and HUD pages' Y, X and B (`options_pad.h`, Windows' `K1OptionsPad.h`, W15 and W16) took
80% of the button's fill area, the rectangle less the border's DIMENSION where it has corner art,
as [`controller-glyph-sizing.md`](controller-glyph-sizing.md)'s site table says. On the HUD Size
page that made them 26 pixels on 45-pixel buttons (Graphics Options' footer: 36), much smaller
than the button's art. The maintainer's rule is 80% of the button's whole rectangle; both Mac
sites now size from it (width still no wider than the fill, placing unchanged). Seen at 1512x982:
36 pixels on the HUD Size page, 46 on Graphics Options' footer, every picture drawn, none
failed.

**For Windows, found on the Mac:** `K1FontInfoReload.h` cannot be included on the Mac (its
`CAurFontInfo` offsets are the 32-bit ones; the Mac's are a 0x38-byte object, the glyph count at
`+0x20`, the TXI-loaded flag at `+0x10A`); taking the layout as a parameter would let both share it.
The comment above `UNLOADED_HUD` in `build_native_assets.py` describes Windows only. And the
glyph sizing above: `ShowK1BadgeOverlay` and `K1OptionsPad.h` `Update` size from the fill area,
where the maintainer wants the button's whole rectangle; the site table in
`controller-glyph-sizing.md` (W1 to W3, W8, W15, W16) says the fill too.

**Windows' answer (2026-12-09):** the glyph sizing is done as the Mac did it. Both sites size
from the button's whole rectangle, no wider than the fill, placed as before
(`K1XboxControls.cpp` `ShowK1BadgeOverlay`, `K1OptionsPad.h` `Update`); the header's comment
and the site table say so. *Measured* in the test game, glyph against the drawn frame, fill
area in brackets: the HUD Size page 38 px on 50 (28) at 1920x1080 and 51 on 66 (41) at
3440x1440; Graphics Options' footer 48 on 63 (39) and 63 on 84 (54). 1512x982 is not a mode
of the Windows test display, so the Mac's 26 and 36 px were compared at 1920x1080, whose
buttons are the Mac's scaled by height ([`controller-glyph-sizing.md`](controller-glyph-sizing.md)
section 3). Nothing for the Mac to do. The `K1FontInfoReload.h` and `UNLOADED_HUD` notes are
not done yet.

**Until 2026-12-08 this said: "Nothing here was built or run on a Mac."** Findings about the Mac were read in `macos/`. These
Mac files were changed on Windows since 1.6.0, each with the Windows change it follows, and
none has been compiled by the Mac's build (until 2026-12-07 this said five files; the last
four commits below were missing):

| Mac file | Commit | Item |
| --- | --- | --- |
| `macos/patches/kmrp-controller/gui.cpp`, `prompts.cpp` | ae5629e | 145 |
| `macos/tools/kmrp-livelayout-table.h` (generated) | ae5629e | 157 |
| `macos/patches/kmrp-layout/text_rows.cpp` | 227ff74 | 146 |
| `macos/tools/kmrp-guiblend.c` | 9a900af | 148 |
| `macos/patches/kmrp-controller/backend_sdl.cpp` | bb285a9 | 149 |
| `macos/patches/kmrp-controller/xbox_hud.cpp` | cb98c8a | 156 |
| `macos/patches/kmrp-layout/area_map.cpp` | a6109d8 | 167 |
| `macos/patches/kmrp-layout/granted_popup.cpp`, `text_fit.cpp`, `text_fit.h`, `text_rows.cpp` | c8043c4 | 176 |
| `macos/tools/kmrp-livelayout-table.h` (generated) | c8043c4, 39e9bf0 | 177, 179 |
| `macos/tools/appstore/make_runtime.py`, `testing/regression/Test-MacAppStore.py` | 88b0a4c | 178 |
| `macos/tools/kmrp-embedded.h` (declarations of KMRP Reverb's functions only), `kmrp-roomreverb.c`, `kmrp-reverb-map.h`, `kmrp-doorway-blend.h` (new; only the Windows module builds them) | 0b829cd, 80ae467, c1ce181 | Windows-only table; **built into the Mac's module too since 2026-12-09** (`make_kmrp_patch.py`, KMRP Reverb on the Mac, [macos-reverb.md](macos-reverb.md)) |

**Version.** Windows' `PatchVersion` is `1.6.1-beta.1`, set for the Linux-only beta of issue
102 (CHANGELOG, Unreleased). The Mac's `macos/VERSION` and its three patch manifests say 1.6.1
since 2026-12-09, for the Mac's 1.6.1 package (`KMRP-macOS-1.6.1.dmg`).

**For the 1.6.1 release (one release for all three platforms, the maintainer, 2026-12-09).**
The Mac's row for the CHANGELOG's table of released files, which the Windows side writes when
it turns `[Unreleased]` into `[1.6.1]` (with `PatchVersion` 1.6.1, `README.md` and
`docs/features.md` naming `KMRP-macOS-1.6.1.dmg`):

| File | Bytes | SHA-256 | Built from |
| --- | --- | --- | --- |
| `KMRP-macOS-1.6.1.dmg` | 59,919,668 | `2411C5BE17D788583DC934DF4F59E998F5C6CCA41511FD2D66D839267B524182` | `d8f4e99`, with SDL 3.4.22 (item 204), made 2026-12-09 14:50; `macos/build.sh --reuse-resources`, the resources of the full build of 2026-12-09 |

The disk image holds `KMRP Installer.app` 1.6.1 (macOS 10.13 or later, ad-hoc signed); its 41
files listed in `SHA256SUMS` all match, and `hdiutil verify` passes. It replaces the first 1.6.1
image (59,881,709 bytes, `DF643430…357A`, SDL 3.4.16), which was not released; the only Mac
change between the two is SDL. Tests on the first image: `Test-MacAssets`,
`Test-MacInstaller`, `Test-MacAppStore`, `Test-MacKpmOwnership`, `Test-MacFullscreen`,
`Test-KmrpLayoutPatch`, `Test-MacMemorySafety` and `Test-MacTextHeight` pass;
`Test-MacGuiNavigation` (an in-game run) was not run for it. On the second: installed in
Steam's game and played with the scripted pad (item 204); the regression tests were not run
again. Hooks: 191 for Steam's game (159 with `--no-controller`, 217 with High FPS Fix), 163 for
the App Store's.

## What changed, and the Mac's state

"Ported" means the change was made in `macos/` from Windows, not built. "Shared" means the Mac
compiles or builds from the same file, so a Mac build from this commit has it. "Port" means the
Mac's own code needs the change.

| # | Change | Windows commit | Mac |
| --- | --- | --- | --- |
| 145 | X is Assemble on the workbench (issue 104) | ae5629e | **Done on the Mac 2026-12-08**: built (BTN_ASSEMBLE `+0x3638` read in the constructor `0x100217CAE`); the workbench not reached in play |
| 146 | Equipment rows no longer grow on every slot change (issue 106) | 227ff74 | **Done on the Mac 2026-12-08**: built; the Equipment screen seen at Text 75%, slot changes not driven |
| 147 | Check: a crash on character creation's Feats page (issue 107, Mac only) | c5069f8 | **Checked on the Mac 2026-12-08**: not reproduced. A Custom character to Feats at 1512x982: the tutorial box, the granted popup (four feats) and the Feats page, no crash |
| 148 | One `lbl_mileftbot.tga` for every size; blend table version 7 | 9a900af | Shared: built 2026-12-08; **seen 2026-12-09** at 1512x982, HUD Size 50% and 100%: each box on its button to 1 px |
| 149 | SDL loaded all or none (audit F-14) | bb285a9 | **Done on the Mac 2026-12-08**: built; SDL loaded and the pad driven in every run |
| 150 | The old HD font deleted; every style's size from a table | 8f03248 | **Done on the Mac 2026-12-08**: built, `Test-MacAssets` passes; the HD Font seen in play (menus, dialogue, credits, Text Size page) |
| 151 | The PC HUD's combat queue in the game's order (issue 125) | b4391bb | Shared: built 2026-12-08; the PC HUD run 2026-12-09, its combat queue not seen (no fight reached) |
| 152 | Mines joined to the grenades on the Xbox-style HUD (issue 113) | 720f41b | **Ported 2026-12-08**: `xbox_hud.cpp` joins the personal list's mines to the target's grenades after both are filled (`0x100231179`); built, not seen in play (no fight reached) |
| 153 | A badge dimmed while its button is disabled (issue 110) | 216e2ea | **Done on the Mac 2026-12-08, seen**: Aspyr's `SetEnabled` (`0x1004A5256`) writes bit 0x08 of `+0x68`, as Windows'; the first level-up screen's B is dim, bright after a step |
| 154 | X confirms the party selection (issue 111) | 95b92a5 | **Ported 2026-12-08**: `kOkButtons` `{0x1005ada20, 0x3400}`, badge `kmrpx_ptyok`; built, party selection not reached in play |
| 155 | KMRP Original HD in every translation's letters (issue 122), packed to the code page | 6bdcec6, 84084f3 | **Ported 2026-12-08**: the code page from `Contents/Assets/dialog.tlk`, KMRP Original HD packed to it; built; the English game logs Windows-1252 |
| 156 | The Xbox HUD's name bar no longer names slot -1 (crash audit C-01) | cb98c8a | Ported; built 2026-12-08, the Xbox-style HUD's name bar seen in play |
| 157 | The workbench's lightsaber description inside its frame | ae5629e | Shared: built 2026-12-08 |
| 158 | The art pack without the seven HUD files the game never loads | 48bafb0 | **Done on the Mac 2026-12-08**: the seven files out of the pack (`kUnloadedHud`, five name sites read) |
| 159 | The crash audit's other eight risks (C-02 to C-09) on the Mac; Windows' second C-07 site and the shared `K1FontInfoReload.h` | cb98c8a, e77da34 | **Done on the Mac 2026-12-08**: C-02, C-07 (with the Mac's own `CAurFontInfo` offsets: `K1FontInfoReload.h` assumes 32-bit), C-08; C-09 absent on the Mac |
| 160 | The December 2026 code audit: what concerns the Mac | bb285a9 | Nothing more to port |
| 161 | Pazaak's End Turn and Stand by the pad: enabled is bit 0x08 (issue 118) | a6109d8 | **Done on the Mac 2026-12-08, seen**: Pazaak by pad; X plays a card, Y stands, End Turn and Stand dim under the set's box |
| 162 | RB asks only the screen in front: not the Character screen behind a level-up (issue 112) | a6109d8 | **Done on the Mac 2026-12-08, seen**: the engine's `IsPanelOnTop` rule (`0x1004A0306`); RB changes the character on the Character screen and nothing during a level-up |
| 163 | Stealth or a mine from the target's row is not an attack (Xbox-style HUD) | a6109d8 | **Ported 2026-12-08**: hooks `0x100231A32` and `0x100231BE9`; built, not seen in play (no fight reached) |
| 164 | A resolution change after a Text Size change rereads the font TXIs | a6109d8 | **Checked on the Mac 2026-12-08**: the Mac had the fault; ported, and seen: Text 75%, then 1512x982 to 1024x665, "font metrics read again for 3 of 118 textures", text sharp |
| 165 | The credits at the game's size and place (issue 103) | a6109d8 | **Done on the Mac 2026-12-08, seen**: Movies, Credits at the game's size and place (`KmrpCreditsText`, `0x1002ab99b`) |
| 166 | The minimap's arrow sized and centred on the Xbox-style HUD (issue 66) | a6109d8 | **Done on the Mac 2026-12-08, seen**: the minimap's arrow 32/120 and centred on the Xbox-style HUD |
| 167 | The map arrow and markers at the game's proportions: the minimap's arrow 32/120 of its window on both HUDs, the Map screen's markers (H // 2) / 256 (issue 66) | a6109d8 | **Done on the Mac 2026-12-08**: shared `area_map.cpp` and the Xbox HUD's share; minimap and Map screen seen |
| 168 | Every copy of the list's "too tall" test takes the item height alone (nine engine sites) | 4a043fa | **Done on the Mac 2026-12-08**: 17 PADDING loads zeroed by the layout part, `popup_fit.cpp` as Windows'; FTD's `MsgFits` made conditional on KMRP's byte (`SOURCE.md`); popups fit in play |
| 169 | One click sound for a pad press | 4a043fa | **Ported 2026-12-08**: the three extra sounds removed; not listened to |
| 170 | A pad press needs the button enabled (bit 0x08, not 0x20) | 4a043fa | **Done on the Mac 2026-12-08, seen** with item 161 |
| 171 | Texture references given back after reading a picture's size | 4a043fa | **Checked 2026-12-08**: `text_fit.cpp`'s `Picture` now gives its reference back; the other sites keep theirs on purpose |
| 172 | Free look's exit asks the camera's mode | 4a043fa | **Ported 2026-12-08**: the camera's mode `[[internal+8]+0x5B] == 5` (`0x1002FA3C9`); not seen in play |
| 173 | A controller cue never replaces a control | 4a043fa | **Ported 2026-12-08**: `cues::BindOne` restores the control and deletes an orphan label; cues seen |
| 174 | Drawn button fills inset like the game's border | 4a043fa | **Ported 2026-12-08**: `prompts.cpp` and `overlays.cpp` inset through `0x1004A1518` |
| 175 | The minimap constructor's wrapper never ran | 4a043fa | **Checked 2026-12-08**: nothing on the Mac |
| 176 | The granted popup read from its fill, not from the GUI manager (issue 124, and 107) | c8043c4 | **Done on the Mac 2026-12-08, seen** with item 147 |
| 177 | The gold tooltip panel fits the screen (issue 119) | c8043c4 | Shared: built 2026-12-08 |
| 178 | The App Store tool moves addresses passed as hook parameters (issue 108) | 88b0a4c | Ported (Mac tool); **built on the Mac 2026-12-08**: `parameter const:0x100022696 -> 0x100020edf`, no frame problem, 0 problems in the four App Store runtimes; the App Store game run to the main menu, Options and Graphics Options with KMRP's pages, no errors in its log |
| 179 | The debug menus' panel fits the screen (`debug.gui`, live layout table remade) | 39e9bf0 | Shared: built 2026-12-08 |
| 180 | The shapes behind the four action slots centred on them (`lbl_mimidbot.tga`, issue 128) | 41b4e25 | Shared: built 2026-12-08; the action slots seen; **measured 2026-12-09** at HUD Size 100%: each shape within 0.5 px of its slot's centre |
| 181 | The female talk table, `dialogf.tlk`, kept at the player's sex (issue 129) | 3bb8691 | **Done on the Mac 2026-12-08, seen with test tables**: the Mac opens `dialogf.tlk`; a female player gets its line (Trask's first), set at character creation and by a loaded save |
| 182 | The Abilities step's "Points Remaining" from the talk table's line 210 in a translation (issue 129) | 00748fa | **Done on the Mac 2026-12-08, seen with a test table**: the level-up Attributes label from line 210 |
| 183 | The code page reader's floor: no code page under nine tenths of the letters, the game's own fonts (issue 129's audit) | 00748fa | Shared: built 2026-12-08 |
| 184 | dialogF.tlk Support, an Advanced Settings option, on by default, for item 181's hooks (issue 129) | 00748fa | **Done on the Mac 2026-12-08**: the installer's tile (a scrolling third row), `--no-female-talk-table`, the ini key; installer tests updated |
| 185 | KMRP on the Windows European build 514081 (Allard's Russian 1.72, KGMP, the Polish translation): an address map and a second build of both modules (issue 129) | 00748fa | Windows only |
| 186 | Every controller glyph at 80% of its button or of one text line (the dialogue A 100%), HUD cues as they were (issue 131) | 0588f67 | **Done on the Mac 2026-12-08, seen**: Controller Layout, confirmations, dialogue, Pazaak, galaxy map, HUD Size page; 80% of the button's whole rectangle (see the note at the top) |
| 187 | Every HD Font and Original Font glyph on whole pixels: each atlas cell made again at its drawn size (`K1AtlasAtSize.h`, replaces item 155's packing) | 0588f67 | **Ported 2026-12-08**: every style through `KmrpAtlasAtSize`; text seen sharp at 75% |
| 188 | Bastila's blade yellow in her party selection picture, `po_pbastila3.tga` (issue 134) | 022bade | Shared: built 2026-12-08 |
| 189 | KMRP's font linked as a `.tpc` where the override has the name as one (`K1FontTpc.h`; issue 133) | 2abe697 | **Ported 2026-12-08** (`K1FontTpc.h`); built |
| 190 | Load screen captions follow the area's own picture (issue 130); the mouse taken at once at the main menu (issue 132) | ae65c31 | **Ported 2026-12-08**: the load screen's caption; built, not checked in play |
| 191 | Live Adaptive Layout complete on the Mac: the sets without the 73 screens, the controller's 16 cued screens made at run time, every controller picture drawn at its size | the maintainer's request, 2026-12-08 | **Done on the Mac 2026-12-08**: A, the sets without the 73 screens; B, the 16 cued screens made at run time; C, every picture drawn at its size, the carried art dropped |
| 192 | One-byte memory probes per letter: `Readable`'s second read, `Signature`, `LabelTextWidth`, `FittingWidth` | optimization list, checked 2026-12-08 | **Done on the Mac 2026-12-08**: `ReadableUpTo`, one probe per page |
| 193 | `AfterDraw` returns before `SceneOf` when nothing is waiting | optimization list, checked 2026-12-08 | **Done on the Mac 2026-12-08** |
| 194 | `kmrp-glyphs.bin` written once by the build | optimization list, checked 2026-12-08 | **On the Mac from `ab0c0fc`**: built 2026-12-08, `Test-MacAssets` 0 problems (the art helpers run through the installer's procedure) |
| 195 | The resource build: font atlas header only; a GUI not written back unchanged after the first pass | optimization list, checked 2026-12-08 | **On the Mac from `ab0c0fc`**: built 2026-12-08, `Test-MacAssets` 0 problems (the art helpers run through the installer's procedure); the sets made afresh |
| 196 | The installer's refresh hashes `swkotor.exe` 7 to 9 times | optimization list, checked 2026-12-08 | Nothing (Windows and Linux installers) |
| 197 | The art helpers read the texture pack's tables, not all 111 MB | optimization list, checked 2026-12-08 | **On the Mac from `ab0c0fc`**: built 2026-12-08, `Test-MacAssets` 0 problems (the art helpers run through the installer's procedure); also `KmrpReadPreloadTexture`, which the controller calls |
| 198 | `kmrp-2da.h` growth and column lookups | optimization list, checked 2026-12-08 | **On the Mac from `ab0c0fc`**: built 2026-12-08, `Test-MacAssets` 0 problems (the art helpers run through the installer's procedure); a silent byte loss fixed on Windows' side |
| 199 | Build: `compile_part` in parallel; `make -j`; one `shasum` | optimization list, checked 2026-12-08 | **Done on the Mac 2026-12-08**: parts compiled in parallel (8.8 to 2.2 s), `make -j`, one `shasum`; output byte-identical |
| 200 | The main interface's 12,737-word sweep | optimization list, checked 2026-12-08 | **Done on the Mac 2026-12-08** with 191C: the in-game interface swept by `xbox_hud.cpp`'s table, not word-scanned |
| 201 | Text draw: one lookup, one hash; resrefs compared in place | optimization list, checked 2026-12-08 | **Done on the Mac 2026-12-08**: one lookup, the hash passed, resrefs compared in place |
| 202 | Status summary twice; MSAA resolves the whole frame | optimization list, checked 2026-12-08 | Nothing |
| 203 | The `.kpatch` description names the KPM patches it cannot go with; README KPM tables | uncommitted on 2026-12-09 | **To do**: check the README's Mac table, give `KMRP-macOS.kpatch`'s description the list |
| 204 | SDL 3.4.22 for the controller (3.4.16 before); `macos/build.sh` pinned on Windows | faa0f52; built on the Mac 2026-12-09 | Built: the image's hash accepted, `SDL3 3.4.22 loaded` in `controller.log`, the scripted pad played. **To do**: a real pad (PlayStation, Nintendo, Steam) |
| 205 | HD Font in Turkish translations that write ı as í: the code page reader and the `cp1254` TXIs | uncommitted on 2026-12-09 | **Shared**: build again; check `Test-MacAssets` and the translation's main menu |

## Starting on the Mac

Every item above, by what it asks. Within a group, the order is the suggested order of work.

| What to do | Items |
| --- | --- |
| **First:** `macos/build.sh` stops without it | 150 (done 2026-12-08, on the Mac) |
| Build, then test in play: made in `macos/` on Windows, never compiled there | 145, 146, 149, 156, 176, 178 |
| Comes with the build (shared files): check in play | 148, 151, 157, 177, 179, 180, 183, 188, 205 |
| Port, fonts, in this order (each builds on the one before) | 155, 187, 189 |
| Port, controller and HUD | 152, then 163; 153, 154, 161, 162, 165, 166, 167, 169, 170, 172, 173, 186 |
| Port, engine list sites | 168 |
| Port, translations' female table (check first whether the Mac game opens `dialogf.tlk`) | 181, then 182 and 184 |
| Port, small, found in the last check | 190 |
| Port, the largest piece: Live Adaptive Layout's other half | 191 (its part C can come before 186, so 186's sizes are drawn rather than scaled) |
| Check on a Mac, port only if the Mac has the fault | 147, 164, 171, 174, 175 |
| Optional | 158 (drop the seven unloaded HUD files), 159 (C-02, C-07, C-08 are present on the Mac) |
| Optimizations, after the ports above (items 192 to 202) | 199 (parallel compiles) first; 192 and 193; 201 with 190; 200 when 191C is ported; 194, 195, 197 and 198 come by merge from Windows' side |
| Nothing | 160; 185 (Windows' build 514081 only); 196 and 202 (Windows only) |

**Not fixed on Windows**, so nothing for the Mac yet (2026-12-07): issue 120 (mouse and pad;
the README now points at Steam Input's layout, no code change), and the gameplay reports
109, 114, 115 and 116. Issue 117 (EAX) is a Windows-only experiment, in the table at the end.
**Added 2026-12-09:** the Mac has issue 117's settings too, made with Apple's own reverb and
HRTF ([macos-reverb.md](macos-reverb.md)); the rows of the table at the end say so.
Their state is in [`1.6.1-issue-fixes.md`](1.6.1-issue-fixes.md). *Until 2026-12-07 this
also listed issues 66, 103, 119, 118 and 112, which items 161 to 167 and 177 fix.*

## 145. X is Assemble on the workbench (Windows 2026-11-14, issue 104)

With a pad, upgrades could be added to an item at a workbench but not applied: the game keeps
the D-pad off `BTN_ASSEMBLE` and `CSWGuiUpgrade`'s handler answers only B and the description
scroll, so A only reached the focused slot or upgrade, and B cancelled. Windows' X now presses
Assemble wherever the focus is (`K1_OK_BUTTONS` in `src/controller-native/K1NativeJoystick.cpp`)
and its badge is `kmrpx_upgasm` (X) in place of `kmrpa_upgasm` (A).

**Made on the Mac, not built or run:** `kOkButtons` in `macos/patches/kmrp-controller/gui.cpp`
has `CSWGuiUpgrade` (`0x1005a5180`) at `0x3638`, the `BTN_ASSEMBLE` offset `prompts.cpp`
already gave for the badge, and `prompts.cpp` names `kmrpx_upgasm` there. The offset comes from
that badge row, which was itself mapped from Windows' `0x2AA0`; it was not read again from the
Mac binary. **How to check:** at a workbench with a pad, put an upgrade in a slot with A,
press X: the screen closes, and reopening it shows the upgrade applied. The badge on Assemble
is X.

## 146. Equipment rows no longer grow on every slot change (Windows 2026-11-15, issue 106)

With the menu Text Size above 50%, the equipment screen's item rows grew taller each time the
player moved to another slot, until only "None" was left in view (reported on a Steam Deck).
The screen refills its list on every slot change with the same row objects and has the list
restore their saved extents first (`CSWGuiListBox::AddControls`, restore extents on, Windows
`0x006B985A`). Those extents hold the height KMRP's text rows gave the rows. A row that had
left the list was forgotten, so it came back with that grown height as its authored one, and
the room for the larger icon was added on top again. Windows' `K1TextRows.cpp` now keeps a
row's state after it leaves its list (`departed`) and treats a saved height it gave the row
itself as its own (`OwnHeight`).

**Made on the Mac, not built or run:** the same change in
`macos/patches/kmrp-layout/text_rows.cpp` (`State::departed`, `Depart`, `OwnHeight`, and
`RowsForget` erasing from it). It passed a syntax-only clang compile on Windows with a stub
`mach/mach.h`. That the Mac's equipment screen refills its list the same way was not read from
the Mac binary. **How to check:** set the menu Text Size to 75%, open Equipment with items in
the inventory, and move between a slot that has items and an empty one ten times: the rows keep
one height and every item stays in view.

## 147. Check: a crash on character creation's Feats page (issue 107, Mac only, 2026-11-15)

A public Reddit report, copied into issue 107 on 2026-11-15: with KMRP 1.6 on Steam's Mac
game, the game crashes every time the player opens the Feats page in character creation. The
report gives no crash log, macOS version, Mac model or list of other mods, and it has not been
reproduced. Nothing like it has been reported from Windows or Linux.

**Not reproduced, read on Windows only.** No Mac and no `KOTOR_Exe` were at hand, so this is
a reading of `macos/` against Windows' code and the game's `CSWGuiFeatsCharGen`
(`OnPanelAdded`, Windows `0x006F2F30`). The cause is not known.

What opening Feats in character creation does, in order: `OnPanelAdded` shows the Feats
tutorial box (`ShowTutorialWindow(0x12, ...)`), and when that closes, the granted popup
(`skillinfo.gui`, "You have been granted the following feat(s) this level."). `BuildButtons`
fills `LB_FEATS` with the chart's rows (`AddControls(..., 0, 1, 0)`), and the page lays out
`LB_DESC`. KMRP for macOS changes each of these:

| Suspect | Where | Why it is suspected |
| --- | --- | --- |
| The tutorial box fitted to its text, with KMRP's `tutorial.2da` and `tut_*` icons (merged with Override's since item 126) | `popup_fit.cpp`, `assets.cpp` | Shown first. Seen fitted on the Mac on 2026-09-30, on 1.5 |
| The granted popup: rows spaced, list, OK and panel grown with the text size (`GrantedFilled`, `GrantedBaseline`, `GrantedFrame`) | `granted_popup.cpp`, `text_rows.cpp` | Shown next. The growth with the text size is new on the Mac in 1.6. The popup was seen on 2026-09-30, on 1.5 |
| `ftchrgen.gui` and `skillinfo.gui` laid out at run time | Live Adaptive Layout, item 116 | New in 1.6. Not seen in play on Windows either |
| The five KotOR Patch Manager patches added on 2026-11-13 (FTD's Stray Bug Fixes and Widescreen of 2026-11-09, K1 Shader Fixes, MP3 Playback Fix, Anti-Crash Prophylactics) | `macos/third_party/kpm-patches` | Added on release day, and checked only on the menus, Dantooine and Manaan |
| The chart rows' text size and Icon Size code (`Chart`, `ChainRowExtent`) | `text_rows.cpp` | Less likely: the in-game Abilities screen uses the same row class (`0x1005a9cd0`) and was seen working at 50% and 100% text in 1.6 |

None of the Mac's custom-character screens has been seen in 1.6: the 1.6 playtest of
2026-11-03 made its character with the quick option (`macos/PORT-1.6.md`, *Playtest*).

**Ruled out by reading:**
- No hook of the 208 in the Mac package lies in the Feats screen's code or in the chain-row
  code (`0x10028c000` to `0x10028e000`).
- Item 146's change is not in 1.6.0 (it came after `v1.6.0`).
- The controller's Feats offsets in `prompts.cpp` and `gui.cpp` follow Windows' class layout
  with the Mac's 0x240-byte button (Windows 0x1C4). Its Feats code runs only on a pad press.
- `ApplyIconRows` writes the chain row's height at `0x100570efc`, which is in
  `__TEXT,__const` (`resolution_sizes.cpp`), so putting that page back to read and execute is
  correct.

**To check:**
1. With the package installed as a player gets it, start New Game, choose Custom, and go to
   Feats. Note whether the crash comes before the tutorial box, after it closes (as the
   granted popup opens), or once the page itself is shown. Keep the crash report from
   Console.
2. If it crashes, install again with the five KotOR Patch Manager patches of 2026-11-13
   ticked off in KotOR Patch Manager, then try again. This tells KMRP's own code apart from
   theirs.
3. Try at 50% and at 100% Text Size, and with an empty `Override` and one holding a mod's
   `tutorial.2da`.
4. If it does not crash, ask the reporter for the crash report, macOS version, Mac model and
   mod list. Ask the maintainer before posting anything on the issue.

## 148. One `lbl_mileftbot.tga` for every size; blend table version 7 (Windows 2026-11-16)

At 4:3 sizes the boxes behind the HUD's eight top-right buttons were one solid black bar that
showed between the buttons. The build drew the texture per size from that size's
`mipc28x6.gui`, but since item 59 the module places those buttons from the 3440x1440 HUD, and
in every 4:3 file the buttons overlap. It is now one file, drawn from
`assets/override-3440x1440/mipc210x7.gui` (`tools/build_menubg_texture.py`), in the common
files. `gui-blend.bin` is version 7 with no HUD section, and `kmrp-guiblend.c` no longer draws
it.

**For the Mac:** the helper change is in the shared `macos/tools/kmrp-guiblend.c`, and the
table and the common files come from the same build, so a Mac package built from this commit
has it. The Mac places the PC HUD from the same table (`macos/patches/kmrp-assets/pc_hud.cpp`
includes `K1PcHudLayout.h`), so the boxes fit it there too. **How to check:** at a
4:3 size such as 1600x1200, the eight buttons stand on separate boxes with the game showing
between them, and at 50% and 100% HUD Size the boxes stay under the buttons.

## 149. SDL loaded all or none (Windows 2026-12-05, audit F-14)

When `kmrp-sdl3.dll` lacked one of the functions KMRP uses, the loader stopped at it and freed
the library, but the pointers it had already filled still pointed into the freed library.
Nothing called them, since every call is behind a flag that stays false, so it was latent.
Windows' `K1ControllerBackend.cpp` now resolves every function, and if any is missing clears
them all before freeing the library.

**Made on the Mac, not built or run:** the same change in
`macos/patches/kmrp-controller/backend_sdl.cpp` (`Load`: `missing`, `CLEAR`); the log line
still names the first missing function. A syntax-only clang compile on Windows with stub
`dlfcn.h`, `unistd.h` and `mach-o/dyld.h` raised nothing in the changed lines (only
`CLOCK_MONOTONIC`, which the stubs leave out). **How to check:** nothing changes with the
shipped `kmrp-sdl3.dylib`: the log still says `SDL3 3.4.16 loaded from ...` and a pad works.

## 150. The old HD font deleted; every style's size from a table (Windows 2026-12-06)

The old HD font is gone from the repository: `assets/hd-fonts` (its 18 atlases and TXI
files), `assets/fonts` (Old Republic, Arimo, `KOTOR_UI_Open.ttf`, the FontForge files and the
glyph templates) and its tools (`build_font_from_ttf.py`, `build_font_scale_sets.py`,
`build_kotor_font.py`, `export_glyph_templates.py`, `build_hd_fonts.py`), with the superseded
HD Original tools `build_hd_original_fonts.py` and `build_hd_original_otf.py`. KMRP's two
fonts are the game's own and KMRP Original HD. What Windows changed:

- **The size reference.** Every style's size was reckoned from the old font's TXI files,
  carried in the pack as `kmrfhdNN.txi`. Their 18 `fontheight` values are now a table, the same
  numbers: `FONT_SIZE_REFERENCE` in the new `tools/hd_font_sizes.py` (no Windows imports) and
  `kFontSizeReference` in `K1RuntimeAssets.cpp`. The pack no longer carries `kmrfhd`
  (pack version 11).
- **The sets.** `prepare_universal_resources.py` no longer takes the `hd_fonts` argument or
  `--font-scale-sets`. Each set now carries the 18 TXI files the module writes for KMRP
  Original HD at the set's size (`hd_font_sizes.shared_font_txi`) and no atlas; the layouts
  are measured with them (the Controller Layout screen's captions, the Container's width,
  the prompt list). The script also makes HD Original's `fnt_galahad14` from the texture
  pack first (`build/native-runtime/hd-original-fonts`).
- **The remapping screen's "?".** Its outline is in
  `assets/controller-glyphs/remap-question-mark.json`, taken from `KOTOR_UI_Open.ttf`. The
  controller patch's drawn mark is byte for byte the same.

**What the Mac needs:** `macos/build.sh` still passes `$ROOT/assets/hd-fonts` and
`--font-scale-sets`, which the script no longer accepts: drop both. `make_kmrp_assets.py`
reads `assets/hd-fonts/<name>.txi` for `kmrfhdNN.txi`, which `fonts.cpp` (`FontSizes`,
`Source("kmrfhd", ...)`) reads for its size: either write `fontheight <value>` from
`hd_font_sizes.FONT_SIZE_REFERENCE`, or, like Windows, put the table into `fonts.cpp` and drop
`kmrfhd`. `make_package_art.py` uses Arimo for the package art and needs another font
(KMRP's own OFL fonts are in the KOTOR-KMRP Font Converter repository). **How to check:**
text is the same size as before at every text size, and the Mac's sets build.

**Done on the Mac, 2026-12-08** (built and tested on the Mac; not seen in play):

| Mac file | Change |
| --- | --- |
| `macos/build.sh` | No `assets/hd-fonts` argument and no `--font-scale-sets` (`build/fonts` is no longer read) |
| `macos/patches/kmrp-assets/fonts.cpp` | `kFontSizeReference[18]`, Windows' numbers in `kNames`' order, with a `static_assert` on its length; `FontSizes` reckons from it instead of `kmrfhdNN.txi` |
| `macos/patches/kmrp-assets/assets.cpp`, `assets.h` | `HasFontSources()`: whether the bank has the fonts' group, so `FontSizes` still answers no for a bank without it and `Prepare` keeps the set's fonts, as before |
| `macos/tools/make_kmrp_assets.py` | The fonts' group no longer carries `kmrfhdNN.txi` |
| `macos/tools/make_package_art.py` | Arial Bold and Arial from macOS's Supplemental fonts in place of Arimo SemiBold and Medium |
| `testing/regression/Test-MacAssets.py` | Holds `fonts.cpp`'s table to `hd_font_sizes.FONT_SIZE_REFERENCE`, as `Test-NativeAssetsBank` holds Windows'; the override check takes `dialogfont16x16.txi`, since a set carries no font atlas now |
| `macos/README.md` | The font-set step and build step 5 say why `build/fonts` is gone |

**How it was checked.** The 18 `fontheight` values of `8f03248^:assets/hd-fonts/*.txi`, read from
git, equal `FONT_SIZE_REFERENCE` as 32-bit floats (0 differences), and the old `FontHeightOf` read
them with `atof` and a cast to float, as `static_cast<float>` does with the table: no size can
move. `macos/build.sh --exe <clean KOTOR_Exe>` without `--reuse-resources` ran to the end (exit 0,
resources made afresh, App Store runtime 0 problems). `Test-MacAssets.py` on that build: 0
problems, the four sizes as the installer made them, the table check passing. The package art,
drawn with Arimo (taken from git) and with Arial and compared at 2x: the same layout, the bold line
about 2.5% wider (842 to 863 pixels) and heavier. **Not done:** text seen in the game at the
three text sizes; `Test-MacInstaller.py`.

## 151. The PC HUD's combat queue in the game's order (issue 125) (Windows 2026-12-06)

KMRP's 3440x1440 HUD, `assets/override-3440x1440/mipc210x7.gui`, had `LBL_QUEUE1` and
`LBL_QUEUE3` swapped (1616 and 1680), so the next queued action stood furthest from the current
one. The two left edges are swapped in place (QUEUE1 1680, QUEUE2 1648, QUEUE3 1616), and
Windows' `K1PcHudLayout.inc` is generated again from it. **What the Mac needs:** the Mac's
sets come from the same file through `prepare_universal_resources.py`, so a rebuild of its sets
brings it. **How to check:** queue three actions; the next one stands beside the current one.

**Corrected 2026-12-06:** the queue's places reach the Mac through the code, not only the sets.
The Mac's `macos/patches/kmrp-assets/pc_hud.cpp` and `hud_options.cpp` include
`src/controller-native/K1PcHudLayout.h`, which includes the regenerated `K1PcHudLayout.inc`,
so the Mac's PC HUD takes the new order when its module is built from this commit; the sets
bring the same file.


## 152. Mines joined to the grenades on the Xbox-style HUD (issue 113) (Windows 2026-12-06)

The Xbox-style HUD's third place showed the target's grenades while it offered any and the
character's mines otherwise, so mines could not be chosen in a fight. Windows'
`KmrpXboxHudListsK1` (`K1XboxHud.cpp`) now joins the mines (the fourth personal list) to the
end of the target's grenade list while it has entries, with `JoinList`, as the medical items
are joined. **What the Mac needs:** the same join where the Mac's Xbox HUD builds its lists, if
it shares the place. **How to check:** in a fight with grenades and mines, the third place lists
both and a mine is laid.

**Added 2026-12-06:** the Mac's lists are joined in `ShapeLists`
(`macos/patches/kmrp-controller/xbox_hud.cpp`), which already joins the other usable items to
the medical ones with the Mac's `JoinList`, and the Mac file has Windows' place numbers
(`kSharedTarget = 2`, `kSharedPersonal = 6`, `kTargetSlots = 3`). Windows' change, with the
Mac's list stride (`kListStride`, 0x10) in place of 0xC:

```cpp
void* grenades = Part(menu, kMenuActionLists + kSharedTarget * kListStride);
if (ListCount(grenades) > 0)
    JoinList(grenades, Part(hud, kHudPersonalLists + (kSharedPersonal - kTargetSlots) * kListStride));
```

On Windows it runs before the target's lists are read for the HUD; where in the Mac's frame
`ShapeLists` runs against that was not read.


## 153. A badge dimmed while its button is disabled (issue 110) (Windows 2026-12-06)

Windows' `SyncK1BadgeOverlays` (`K1XboxControls.cpp`) now dims a badge label every frame
while its button's enabled bit (bit 3 of the control's flags at `+0x44`, which
`CSWGuiControl::SetEnabled`, `0x004176A0`, writes) is clear, with Pazaak's shade, 0.4
(`KmrpPromptDimK1`). Level-up's first screen disables Back and its B was bright. **What the Mac
needs:** the same check where the Mac syncs its badge labels. **How to check:** level up with a
pad; B is dim on the first screen.

**Added 2026-12-06:** the Mac syncs its badge labels in `overlays::Sync`
(`macos/patches/kmrp-controller/overlays.cpp`), which copies only the visible bit today, and
has Pazaak's shade as `overlays::Dim(button, dim)` (0.4), which `pazaak.cpp` already calls. The
Mac's `gui.cpp` names two bits of the flags byte at `+0x68`: `kCtlSelectable` (0x08) and
`kCtlDisabled` (0x20). Which one Aspyr's `SetEnabled` writes was not read; read it in
`KOTOR_Exe` before choosing, since Windows' bit 3 (0x08) is the one `SetEnabled` writes there.


## 154. X confirms the party selection (issue 111) (Windows 2026-12-06)

Windows adds `{K1_PARTY_SELECT_PANEL_VTABLE, 0x28B0}` to `K1_OK_BUTTONS`
(`K1NativeJoystick.cpp`), so X presses OK from any focus, and the badge is `kmrpx_ptyok` (X,
shown always) in place of `kmrpa_ptyok` (A, on focus). **What the Mac needs:** the same row in
the Mac's OK list and, in `macos/patches/kmrp-controller/prompts.cpp`, `{0x3400,
"kmrpx_ptyok", Variant::None, ...}` (BTN_DONE); the badge comes from
`build_controller_prompt_textures.py`. **How to check:** party select with a pad: A adds or
removes, X confirms from any focus, B backs out.

**Added 2026-12-06:** both addresses are already in the Mac's files. `CSWGuiPartySelection`'s
vtable is `0x1005ada20` (`prompts.cpp`, the `kPartySelectPrompts` row of the panel table) and
`BTN_DONE` is `+0x3400` (`kPartySelectPrompts`, Windows `0x28B0`), so the row in `kOkButtons`
(`macos/patches/kmrp-controller/gui.cpp`) is `{0x1005ada20UL, 0x3400}`, and the badge row
becomes `{0x3400, "kmrpx_ptyok", Variant::None, nullptr, nullptr}`.

## 155. KMRP Original HD in every translation's letters (issue 122) (Windows 2026-12-06)

The HD atlases in `assets/hd-original-fonts` now hold the letters of Windows-1250, 1251, 1253,
1254 and 1257 beside Windows-1252's, whose cells did not move. Seven atlases grew from 1024 to
2048 a side, and every TXI now has 256 places (fnt_console had 127, dialogfont32x32 and the
Light fonts 255). Each other code page has a TXI of its own in
`assets/hd-original-fonts/cpNNNN/`, the same atlas pointed at its letters; Windows' pack
carries them as `kmrf50NN.txi`, `kmrf51NN`, `kmrf53NN`, `kmrf54NN` and `kmrf57NN`
(`tools/hd_font_sizes.py`, `CODE_PAGE_PREFIX` and `hd_original_code_page`). Windows' module
reads the game's `dialog.tlk` once a run to learn its code page (`K1CodePage.h`, no Windows
code in it; reference `tools/kmrp_codepage.py`), reads HD Font's TXI for that code page with
the one atlas (`K1RuntimeAssets.cpp`, `HdTxiPrefix`, `StyleTxiPrefix`), and leaves the game
its own fonts where KMRP has none of the style for it: Original Font outside Windows-1252, any
style in a two-byte code page.

**What the Mac needs:**

- `macos/tools/make_kmrp_assets.py`: add the five code pages' TXI files under those names
  (`hd_font_sizes.hd_original_code_page(name, encoding)` for each `CODE_PAGE_PREFIX` entry).
  The atlases themselves come from the same files as now, only larger.
- `macos/patches/kmrp-assets/fonts.cpp`: include `K1CodePage.h` and read the game's
  `dialog.tlk` with it once; `CachedFont` takes the atlas prefix and the TXI prefix apart (the
  cached pair named by the TXI's); `LinkFonts` picks the prefix as Windows'
  `StyleTxiPrefix` does and leaves names out of a fresh view where it returns none.
- `macos/patches/kmrp-assets/fonts.cpp`, `CachedFont`: pack the atlas to the code page
  before fitting it, as Windows does. Windows' `CachedFont` reads the atlas's side from the
  TGA header, calls `KmrpAtlasCompact::Compact(txi, tga, packed)` (`K1AtlasCompact.h`, plain
  C++17, no Windows code: include it as it is) on the decoded atlas and the code page's TXI,
  fits the result with `FitAtlas` as before, and writes `texturewidth` as the unpacked
  atlas's fitted width times `packed` over the side, rounded up to six decimals, in whole
  numbers: `(width * packed * 10000 + side - 1) / side` millionths, `width` being
  `lround(side * factor)`. `packed` is the new square's side, the old side where nothing
  changed (the formula then gives `width / 100` exactly). Without packing the seven atlases
  that grew to 2048 fit to four times the pixels they did: about 84 MB more at 100% text
  on a 2160-line screen and 21 MB at 1080 (measured from `FitAtlas`, not in game). With it
  the 17 atlases take 110 to 115 MB at the bake size by code page, where 1.6.0 took 236 MB.
  *Corrected 2026-12-06:* this item first said "the fitted copies are as before", then gave
  the 84 MB as a cost Windows shared; Windows now packs. A first packing into oblong
  atlases overlapped list rows in game and was replaced the same day by squares: the
  engine steps between lines by v span x `texturewidth`.

**How to check:** `testing/regression/code_page_harness.cpp` is plain C++17 and reads
`dialog.tlk` files the way the module does; `Test-CodePage.py` builds it with MSVC only, so on
the Mac build it with clang and compare its answers with `tools/kmrp_codepage.py`.
`testing/regression/atlas_compact_harness.cpp` does the same for the packing
(`Test-AtlasCompact.py`): built with clang it must write the same files as on Windows
(both removed 2026-12-08 with the packing: item 187). In play: English text unchanged, the Options list's rows one under another as in 1.6.0 (oblong packing laid them over each other); a Polish or Russian `dialog.tlk` shows its letters
under HD Font, and the game's own fonts under Original Font.

**Also (same day):** in `fnt_d16x16.txi` and `fnt_d10x10b.txi` the cells of `]`, `‹` and `‘`
(places 0x5D, 0x8B, 0x91) are narrowed to the width of `[`, `›` and `’` (192 px to 36, 36
and 24), the left and top unchanged, so a conversation line has no wide gap after them. The
atlas pixels are the same. The Mac takes this with the same TXI files; nothing in its code.

## 156. The Xbox HUD's name bar no longer names slot -1 (Windows 2026-12-06, crash audit C-01)

A Windows player's game crashed five times reading the target action menu's slot -1:
`CSWGuiTargetActionMenu::SetTarget` reads `m_aActions[slot].IsActive()` before it checks the
slot is not negative, and the Xbox HUD set the slot to -1 for that call to keep the target's
name in the name bar ([`crash-audit-2026-12.md`](crash-audit-2026-12.md), C-01). Windows now
names the focused slot and sets that slot's list count to 0 for the one call, then puts both
back. **The Mac copy had the same code** (`macos/patches/kmrp-controller/xbox_hud.cpp`, the
`if (seen)` block in `Frame`) and was changed the same way from Windows, with the Mac's
`kListStride` (0x10) and `kListCount` (+8); **it was not built or tried on the Mac.**
**What the Mac needs:** build it, and confirm in the Mac executable that `UpdateNameLabel`
(`0x100230cb4`) reads no action list, as `0x00685CB0` does not on Windows. **How to check:**
with a pad and the Xbox HUD, target an enemy and move the focus along its action slots: the
name bar keeps the target's name, and nothing crashes. The rest of the crash audit is
Windows code only; `macos/patches/` was not reviewed for the same kinds of bug.
**Added 2026-12-06:** it has been read since, item 159.

## 157. The workbench's lightsaber description inside its frame (Windows 2026-11-14, ae5629e)

On the upgrade screen for a lightsaber the description's text started about 3 to 7 px right of
and 3 to 5 px below its frame's inner edge, against about 15 and 22 px on the item list before
it (the maintainer's screenshots, 3440x1440). The lightsaber screen's `LB_DESC_LS` sat at
(1768, 198), level with its frame `LBL_DESCBG_LS` (1758, 198). In
`assets/override-3440x1440/upgrade.gui` it is now 1780, 216, 1375 x 996 (was 1768, 198,
1387 x 1014): the item list's inset, its right and bottom edges where they were. The other
upgrade screen's `LB_DESC` already sits further in and is unchanged.

**Shared:** `macos/tools/kmrp-livelayout-table.h`, which `tools/build_live_layout.py` writes from
that file, changed in the same commit in that one row, and the Mac lays the screens out with it
since its 1.6 port (`assets.cpp`, `KmrpLiveLayoutSet`; `macos/PORT-1.6.md`, items 102 and 111
to 124). A Mac build from this commit has it. **Not seen in the game on any platform.** **How
to check:** at a workbench, open a lightsaber's upgrade screen: the description's first line
stands as far from the frame's top left corner as on the item list.

## 158. The art pack without the seven HUD files the game never loads (Windows 2026-12-06, 48bafb0)

Windows' `kmrp-assets.pack` named, for each resolution, nine HUD files besides KMRP's
Controller Layout screen and prompt list. KMRP's HUD selector (constructor at `0x0068C4E2`)
loads only `mipc210x7` (at 3440 wide) and `mipc28x6` (everywhere else); `mi8x6`, `mipc8x6`,
`mipc10x7`, `mipc12x9`, `mipc16x12`, `mipc212x9` and `mipc216x12` were never read. They are
left out by `UNLOADED_HUD` in `tools/build_native_assets.py` (pack version 10), and
`kUnloadedHud` in `K1RuntimeAssets.cpp` deletes the blend helper's copies when a size's set is
made.

**The Mac still packs all seven, and loads none of them with KMRP's sets** (read 2026-12-06,
not built). `macos/build.sh` makes `layouts.zip` with `tools/pack_resolution_layouts.py`, which
has no HUD filter, and `macos/tools/make_kmrp_assets.py` turns every entry of each size's index
into a pack entry; it imports neither `UNLOADED_HUD` nor anything like `kUnloadedHud`, and
nothing in `macos/patches/kmrp-assets` deletes them. Which HUD file the game loads is set by the
Mac's widescreen patch: in its `.gui`-file mode, which KMRP forces whenever it has a set
(`kmrp-assets/layouts_ini.cpp`), `WriteGuiFileHudTemplate`
(`macos/third_party/kpm-patches/K1WidescreenPatch/mac_widescreen.cpp`) points all five name
sites of the HUD's constructor (`0x100233429` to `0x1002334d8`) at `mipc28x6`, or at
`mipc210x7` at 3440x1440. Only its own layout mode, which does not use KMRP's sets, pins
`mipc212x9`. The strings' addresses (`0x10052ac5c`, `0x10052ac52`) are taken from that
source's comment, not read in `KOTOR_Exe`.

**Corrected 2026-12-06:** the comment above `UNLOADED_HUD` in `tools/build_native_assets.py`
says "The Mac's sets keep them: its widescreen patch loads mipc212x9". That holds only for the
widescreen patch's layout mode, not with KMRP's sets.

**What the Mac can do:** nothing is broken; the seven are dead weight in the pack and the
cache, as they were on Windows. To match Windows, leave `UNLOADED_HUD` out in
`make_kmrp_assets.py` and delete the blend helper's copies when a set is made, as
`kUnloadedHud` does in `K1RuntimeAssets.cpp`, then correct that comment. A mod's own copy of a
HUD file in Override is handled apart (`assets.cpp`, `kmrp-livelayout-table.h`) and is not
affected. **How to check:** the pack's index names four files per size; the PC HUD and the
Xbox-style HUD look as before at 1512x982, 3024x1964 and 3440x1440.

## 159. The crash audit's other eight risks (C-02 to C-09) on the Mac (2026-12-06, cb98c8a)

[`crash-audit-2026-12.md`](crash-audit-2026-12.md) found eight more crash risks of the kind
item 156 fixes, by reading Windows' native code; none has been seen in a crash. Windows fixed
all eight in `cb98c8a`. Item 156 said the Mac's patches were not reviewed for them. They were
read on 2026-12-06, in `macos/` on Windows (no Mac and no `KOTOR_Exe` at hand):

| ID | Windows risk | Mac code | On the Mac |
| --- | --- | --- | --- |
| C-02 | The D-pad on the Abilities screen with an empty Powers or Feats list reaches the game's list routine, which never checks for empty | `macos/patches/kmrp-controller/gui.cpp`: `kAbilities` (`0x10022d672`) is in `kNativeDirectionPanels`, and `NavigateFocus` hands the direction to the panel with no check of the list's count | **Present in KMRP's code.** Whether Aspyr's list handler checks the count was not read |
| C-03 | The device count raised a frame before the pad's state block exists | `kmrp-controller/native.cpp`: `KmrpControllerTick` calls `EnsurePadState(input)` before it raises the count, in the same call | Not present |
| C-04 | The background prebuild empties a size's folder the game is reading | `kmrp-assets/assets.cpp`: no prebuild thread; sets are made on the game's thread, and the game is given `set-<pid>-<n>`, a folder of hard links, never the set itself | Not present. Left over: where `link()` fails, `Link` falls back to `symlink`, and another process emptying an unsealed set would leave dangling links |
| C-05 | Out of memory throws out of a hook or a thread | No `try` or `catch` in `macos/`; exceptions on (`macos/tools/make_kmrp_patch.py`, no `-fno-exceptions`) | Same shape, trigger absent: the module is x86_64, so the 32-bit address space that runs out on Windows does not exist. Judged negligible |
| C-06 | A badge label filed into a panel already destroyed | `kmrp-controller/prompts.cpp` reads `FrontPanel(manager)` afresh every frame; `overlays::Make` files into the panel its caller passes | Not present |
| C-07 | The font reload after a size change calls the TXI load in place, which frees the font info every font points at where the `.txi` is missing or has no glyphs | `kmrp-assets/resolution.cpp`, `ReloadFontMetrics`: Windows' old code, unchanged, calling `0x1001f866a` on every texture with info at `+0x48`; its own comment says the load frees the object when the TXI gives no glyph coordinates. The same call is in `kmrp-assets/fonts.cpp`, `fonts::Reload` | **Present.** Whether the Mac also frees on a missing `.txi` was not read |
| C-08 | Rumble calls the engine on a cached player pointer during load screens and fades | `kmrp-controller/rumble.cpp`, `Tick`: `EngineSilent` only mutes; `PollHealth` and `UpdateSabers` still run, and `UpdateSabers` calls GetEquippedItemID (`0x1002977b4`) on the creature pointer | **Present, milder:** health is found by object id through the server, and `VfxOn` reads with `mach_vm_read_overwrite`. Whether `0x10028bc40` caches the player as Windows' `0x005F1420` does was not read |
| C-09 | The controller patch's first unpack runs on two threads at once | `kmrp-controller/standalone.cpp`, `Unpack` and `FilesDirectory`: unlocked, as Windows' was | Probably not present: Windows' second thread is its movie thread, and the Mac's movie loop (`0x1000139e4`) is described as running inside the game loop (`gameplay.cpp`, `backend_sdl.cpp`); the preload thread is given the folder already made. Which thread runs Aspyr's movie loop was not read |

The table comes from a read of the Mac source by a helper agent, which the maintainer's session
spot-checked against the files for C-02, C-07 and C-08 and the HUD item (158); C-03 to C-06 and
C-09 were not re-read.

**What the Mac needs:**

- **C-07 first:** do as Windows' `ReloadFontMetrics` now does (`K1RuntimeResolution.cpp`;
  [`crash-audit-2026-12.md`](crash-audit-2026-12.md), C-07): give the load a fresh object, keep
  the fonts' object aside, swap the contents in only when the load gives glyphs, and free the
  fresh one as the engine does. It needs, read in `KOTOR_Exe`, the Mac's `CAurFontInfo` size
  (Windows' 0x30 bytes, no vtable; the 64-bit layout differs) and its destructor and the
  delete it is freed with. Apply it to both sites, `ReloadFontMetrics` and `fonts::Reload`.
- **C-02:** spend the D-pad press on the Abilities screen while the shown list (Powers or
  Feats) is empty, as Windows' `AbilityChartEmptyK1` does (`K1NativeJoystick.cpp`). It needs
  the Mac's offsets of `CGuiInGame`'s ability view (Windows `+0xBC0`) and the two lists'
  counts (Windows `+0x3F78`, `+0x3F88`).
- **C-08:** skip the saber and health work, not only the output, while `EngineSilent` is
  true, and mark the health reading invalid so a change across a load is no hit, as
  Windows' `K1Rumble.cpp` now does (`g_health.valid = false` while `frozen`).

**Also on Windows (found by this read, fixed 2026-12-06):** Windows had a second copy of
C-07's call. `ReloadFonts` in `src/controller-native/K1TextOptions.cpp` called the TXI load
(`0x00422AF0`) in place on every font texture whenever the text size or the font style
changed, and `cb98c8a` had not changed it. It is the same call `fonts::Reload` makes on the
Mac. Both Windows sites now call `KmrpFontInfo::Reload` in
`src/controller-native/K1FontInfoReload.h`: plain C++, no Windows code, the engine's routines
passed in, so the Mac can include it as it is and pass its own routines for both of its sites
(the metrics hook, operator new, the TXI load, `~CAurFontInfo`, operator delete). It reads the
texture's TXI-loaded flag at +0xE6, which every load sets and FreeImage clears (a reset or a
new load of the picture): a texture with it set (a change of size alone) is not loaded, only
rescaled, because the load would parse the stored TXI without its
coordinates and crash on a fresh object; a reset texture (a change of font) gets a fresh,
zeroed object, swapped in only when it read glyphs. Check that flag's offset and the metrics
hook on the Mac build before using it. Seen in game on Windows 2026-12-06 after two failed
versions; `docs/crash-audit-2026-12.md`, C-07, has the details.

**How to check:** on the Abilities screen of a character with no powers, press the D-pad
towards Powers and along it: nothing crashes. Change the resolution, then the Text Size and the
font, ten times each: text keeps its letters. With a pad and rumble on, travel between modules
and through a cutscene: nothing crashes.

## 160. The December 2026 code audit: what concerns the Mac (Windows 2026-12-05, bb285a9)

[`audit-2026-12-findings.md`](audit-2026-12-findings.md), F-01 to F-17. What it says about the
Mac, item by item:

| Finding | Windows | The Mac |
| --- | --- | --- |
| F-14, SDL partial load | Fixed | Ported: item 149 |
| F-16, the pack's TGA filter and the font atlas fit in 32 bits | Fixed: sizes in 64 bits; the fit refuses an atlas over 65,535 px a side or 64 MB | Read, left alone: the Mac's `FitAtlas` (`macos/patches/kmrp-assets/fonts.cpp`) is built for x86_64 and arm64 only, where `size_t` is 64 bits |
| F-12, 64 KB arrays on the stack every frame | Fixed: heap strings | Read, left alone: the Mac's 64 KB buffers (`assets.cpp`, `fonts.cpp`) are in load-time functions, not per frame |
| F-11, Windows and Mac copies of the same logic (`K1Rumble.cpp` and `rumble.cpp`, `K1TextRows.cpp` and `text_rows.cpp`) | Deferred | Deferred until after the Mac handoff: sharing them means the Mac build compiling Windows sources |
| F-03, KotOR Patch Manager keeps hooks it wrote when a later one fails | Narrowed; a rollback proposed in KMRP's KPM fork | The Mac installs through KotOR Patch Manager too, so a fix there would reach it; nothing to port |

The rest (F-01, F-02, F-06, F-07, F-09, F-13, F-17, and the build tools found by
`tools/find_vcvars.cmd`) is Windows' start-up, crash record, build and CI, in the table below.

## 161. Pazaak's End Turn and Stand by the pad (Windows 2026-12-06, issue 118)

On Windows the pad pressed Pazaak's table buttons by calling the handler with the button,
and `HandleContinue` and `HandleStand` then decline unless the button's `+0x4C` (the value of
its last input event, written only by a mouse click) is set, so A worked or not by chance.
Windows now hands no control and takes a button as enabled by bit `0x08`, as `SetEnabled`
writes it. **The Mac already hands no control** (`macos/patches/kmrp-controller/gui.cpp`,
`reinterpret_cast<PazaakClickFn>(click)(panel, nullptr)`). **What the Mac needs:** its
`Clickable` (`gui.cpp`) tests the disabled bit (`kCtlDisabled`); on Windows `0x20` turned out
to mean only "the mouse ignores it". Read the Mac's `SetEnabled` and test the bit it writes.
**How to check:** a Pazaak game with a pad: A ends the turn and Y stands, every time, and
neither works while the opponent plays.

## 162. RB asks only the screen in front (Windows 2026-12-06, issue 112)

Windows looked for any shown panel with the Character screen's dispatcher, so during a
level-up, with the Character screen shown behind it, RB changed the character in the
middle of the level-up. It now asks the panel in front by the engine's rule
(`CSWGuiManager::IsPanelOnTop`, Windows `0x0040ADF0`: the last modal panel without the
fading bits, and only with none, the last such panel of the whole list; the modal list is
the manager's `+0x94`, count `+0x98`), or the tab's screen when the tab strip is in front.
**The Mac has the old rule:** `PanelWithDispatcher` and `TopPanel` in
`macos/patches/kmrp-controller/gui.cpp` walk the whole list only. **What the Mac needs:**
find the modal list in the Mac's `IsPanelOnTop` and port both. **How to check:** on the
Character screen RB changes the character; with X (Script Selection) open over it, and
during a level-up, RB changes nothing.

## 163. Stealth or a mine from the target's row is not an attack (Windows 2026-12-06)

On the Xbox-style HUD, Stealth and the joined mines are used through the target menu's use
routine (Windows `0x00689610`), which, with a hostile targeted out of combat, marks the use as
an attack and attacks after it. Windows hooks it twice (`0x006896E9` before the target-kind
tests, `0x0068979B` after the entry's routine) and gives a joined entry the kind -1 between;
see [`controller-xbox-hud.md`](controller-xbox-hud.md), "A joined entry is not an attack".
**What the Mac needs:** item 152 first (the mines joined), then the same two hooks at the
Mac's sites. **How to check:** out of combat, target an enemy, and choose Stealth or a mine
from its row: no "COMBAT MODE engaged", and Stealth stays on.

## 164. Check: a resolution change after a Text Size change (Windows 2026-12-06)

On Windows KMRP's reload after a change of Text Size loads each font's TXI with no picture
load after it, so the texture's TXI-loaded flag (`+0xE6`) stayed set, and a later change of
resolution only rescaled the old metrics. Windows now clears the flag before the
resolution reload (`K1RuntimeResolution.cpp`). **The Mac reloads another way** (its TXI load's
common return, `macos/patches/kmrp-assets/fonts.cpp`). **What the Mac needs:** a check only.
**How to check:** change Text Size, then the resolution: menu and dialogue text is sharp and
spaced as before the change, not too small or too large.

## 165. The credits at the game's size and place (Windows 2026-12-06, issue 103)

Three changes on Windows, measured against the unmodded game (CHANGELOG, Unreleased):
the credits fonts drawn at the game's own rule, `fontheight` times 100 times the screen's
height over 480 (`K1RuntimeAssets.cpp`, `FontSizes`); the credits list's one row left at the
engine's height by the row adapter (`K1TextRows.cpp`, `CreditsList`, the panel's vtable
`0x007541F0`); and a space before a credits text that starts with a newline, because KMRP's
text setter strips leading newlines (`0x0068F53B`, `KmrpCreditsTextK1`). **What the Mac
needs:** the font rule in the Mac's `FontSizes` (`macos/patches/kmrp-assets/fonts.cpp`, the
same rule as Windows had, for `fnt_credits`, `fnt_creditsa`, `fnt_creditsb`); a check of
whether the Mac's `text_rows.cpp` sizes the credits row; a check of whether the Mac strips a
text's leading newlines. **How to check:** Movies, Credits: "- BIOWARE -" stands near the
middle of the screen, a line is about 4% of the screen's height, and the long blocks rise
from the bottom.

## 166. The minimap's arrow on the Xbox-style HUD (Windows 2026-12-06, issue 66)

The engine centres `LBL_ARROW` in the map once, in the HUD's constructor. Windows' Xbox-style
HUD moves and resizes the map, so it now sizes the arrow at 32/120 of the map's shorter side
(48/270 when first written; item 167) and centres it (`K1XboxHud.cpp`, `kHudArrow`
`+0x5F40`), and gives the PC layout its own back. Seen in game on Windows at 3440x1440. **The Mac's `xbox_hud.cpp` has no row for
`LBL_ARROW`.** **What the Mac needs:** the arrow's offset in the Mac's HUD and the same rule.
**How to check:** the Xbox-style HUD at two resolutions: the arrow in the middle of the
minimap, the same share of it at both.

## 167. The map arrow and markers at the game's proportions (Windows 2026-12-06, issue 66)

The maintainer asked for the game's map-to-arrow and map-to-marker ratio. Two parts:

1. **The minimap's arrow** is the game's share of the map's window, 32 of 120 (the game's
   `LBL_ARROW` in `LBL_MAPVIEW`, the same in all its HUD files), on both HUDs, centred.
   Windows: `K1PcHudLayout.h` (`kPcArrowShare`, the PC HUD's arrow after the parts are
   sized) and `K1XboxHud.cpp` (`kArrowShare`). At 3440x1440 the arrow is 72 px in the
   270 px window. **What the Mac needs:** wherever the Mac places `LBL_ARROW` for the PC
   HUD and the Xbox-style HUD, the side `round(window * 32 / 120)`, centred.
2. **The Map screen's markers** scale by `(H // 2) / 256`, capped at 127/16, in place of
   `max(1, H / 720)`. **Done in `macos/patches/kmrp-layout/area_map.cpp` (`MarkerScale`),
   not built or run.** The map's own size is unchanged: `W // 2 x H // 2`, stretched on
   screens wider than 16:9, by the maintainer's choice. `Test-KmrpLayoutPatch.py` checks
   the new sizes (it needs the Mac executable).

**How to check:** the minimap at two resolutions, the arrow 32/120 of the window at both;
the Map screen at 1440 lines, the arrow 90 px, the selected note 56, the other notes 39,
the party 45, each on its place, and clicking a note selects it.

## 168. Every copy of the list's "too tall" test takes the item height alone (Windows 2026-12-07)

Gold v11 made `OrganizeControls` call a list too tall by its item height alone (the padding
became a horizontal inset). The game has the same `padding + itemSize > area` test in nine
more places, which kept the padding, so a list laid out as fitting could still get a scroll
bar or a popup sized as if it did not. Windows now changes all nine in the engine recipe
(`src/engine/windows-sites.json`; the table is in
[`../reverse-engineering/listbox-geometry.md`](../reverse-engineering/listbox-geometry.md),
"The other copies of the test"): `CSWGuiListBox::IsOversized` and `Draw`,
`CSWGuiMessageBox::FixMessageLabel` (four), and `SetDescription` of the in-game options, the
store and the quick-or-custom panel. **What the Mac needs:** the same nine in the Mac's
executable, wherever its listbox padding change (`listbox_padding.cpp`) made
`OrganizeControls` use the item height; and in `macos/patches/kmrp-layout/popup_fit.cpp`,
`Fits` as `item <= inner` (it still adds the padding at `+0x373`), with the message fitted to
its text plus the padding (Windows' `Snug` in `K1PopupFit.cpp`). **How to check:** an
inventory item whose description is just under the box's height: no scroll bar; a message
popup with three lines: the box hugs the text.

## 169. One click sound for a pad press (Windows 2026-12-07)

A pad press of a screen's default button, OK, Cancel or Pazaak's Play, and stepping a row of
choices, played the button's own click and a second one from KMRP: the game's button plays
its sound itself for a press (event 0x27) when it has an owner. Windows removed KMRP's extra
`PlayGuiSound` in `PressDefaultK1`, `PressListedButtonK1` and `StepCycleRowK1`. **What the Mac
needs:** the Mac's `Sound()` calls in `kmrp-controller/gui.cpp` that come before or after a
button press, removed where the press already clicks. **How to check:** A on OK in a message
box: one click.

## 170. A pad press needs the button enabled (Windows 2026-12-07)

The game's disabled state is bit 0x08 cleared (`CSWGuiControl::SetEnabled`); bit 0x20 only
makes the mouse pass over a control. Windows read 0x20 as disabled, so A pressed Pazaak's
Play before ten cards were chosen. Windows' presses now need visible, 0x08 set and 0x20 clear
(`PressableK1`). **What the Mac needs:** `kmrp-controller/gui.cpp` lines with
`!(flags & kCtlDisabled)` alone (the press of a default or listed button, the focused raise
button, the focused hand card) test `kCtlSelectable` too, as line 410 already does.
**How to check:** Pazaak's side-deck screen with fewer than ten cards: A on Play does nothing.

## 171. Texture references given back after reading a picture's size (Windows 2026-12-07)

`AurTextureGetReference` makes a new reference on every call; Windows read pictures' sizes
through it in four places (Pazaak's card strip, the class-selection art, the Pazaak setup
picture, drawn captions' pictures) and never released them, some every frame. Windows now
releases each through `AurTextureRelease` (`K1CaptionInk::TextureRef`, `ReadTexture`).
**What the Mac needs:** the Mac's calls of the same routine in `kmrp-controller/minigame.cpp`,
`kmrp-controller/preload.cpp`, `kmrp-assets/hud_options.cpp` and `kmrp-layout/text_fit.cpp`
checked: a reference only read, never kept, released after.

## 172. Free look's exit asks the camera's mode (Windows 2026-12-07)

The game's own free-look exit (event 0x06) tests the camera's mode byte (`[[internal+4]+0x6D]`
is 5); Windows sent 0x06 when the input class was free look, which could reach "select the
previous target" in a frame where the camera had already left. Windows now also needs that
byte to be 5. **What the Mac needs:** `PerformFreeLookExit` in
`kmrp-controller/gameplay.cpp` tests the class alone; the same mode byte on the Mac's offsets.

## 173. A controller cue never replaces a control (Windows 2026-12-07)

Binding a cue's label with `InitControl` writes over whatever control holds that index.
Windows now keeps a copy of the list before binding, puts back a control the label displaced
and deletes the label, and deletes a label whose tag is not in the layout (it leaked).
**What the Mac needs:** the same in `kmrp-controller/cues.cpp`'s binding.

## 174. Drawn button fills inset like the game's border (Windows 2026-12-07)

With a border's `DIMENSION` 0 and a corner image, `CSWGuiBorder::Draw` insets by the corner
image's own width and height; Windows' `K1ButtonFillInset` used 0 and now takes the corner's
width. Windows also counts an activated button (Pazaak's Add Card) and a toggle button as
buttons when it draws exact-size pictures. **What the Mac needs:** the Mac's equivalent in
`kmrp-controller/overlays.cpp` or `layout.cpp`, if it insets drawn fills.

## 175. The minimap constructor's wrapper never ran (Windows 2026-12-07)

Gold wrapped the call at `0x0062B39B` (Windows) in `CGuiInGame::SetCurrentPanel`'s map case.
That case runs only while the byte at `0x007A2370` is 0; it is 1 and nothing writes it, so the
wrapper never ran, and it returned with ESI changed. Windows' recipe dropped it. **What the
Mac needs:** if the Mac's map patch wraps the same call, it is dead code there too; nothing
else. Rumble's blank cutoff (Windows now 10 m) needs nothing: the Mac already uses 10 m.

## 176. The granted popup is read from its fill, not from the GUI manager (Mac source changed, 2026-12-07, issue 124)

A Mac player crashed at character creation's feats step in `kmrp::textfit::GrantedFrame`:
it read the popup from the frame's GUI manager at `+0x128`, which held
`0x0000103500000000`. This time the Mac source itself was changed, in
`macos/patches/kmrp-layout`:

- `text_rows.cpp`: the baseline keeps the list it was read from (`granted.box`).
  `GrantedFrame()` takes no argument now. It reads that list's popup, checks the memory with
  `text::Readable`, and checks the vtable. `RowsForget` drops the baseline when that list
  is destroyed.
- `granted_popup.cpp`: `KMRP_GrantedForget`, called from `ForgetControl` in
  `text_fit.cpp`, forgets the remembered popup when its list is destroyed.
- `text_fit.h` and `text_fit.cpp`: the new `GrantedFrame()` signature and the forget call.

They pass a syntax check with clang on Windows, with a stub `mach/mach.h`. **What the Mac
needs:** build it, then repeat the reporter's steps: a new game, character creation to the
feats step, and a level-up whose granted popup shows. Windows' `KmrpGrantedPopupForgetK1`
is the same forget.

## 177. The gold tooltip panel fits the screen (Windows 2026-12-07, issue 119)

`assets/override-3440x1440/tooltip6x4.gui` had a 2560x1600 root, so the game skipped the
tooltip panel at every size. The root is now 3440x1440, and `macos/tools/kmrp-livelayout-table.h`
was made again: one row changed. **What the Mac needs:** nothing beyond a rebuild, since
the Mac reads the same table. Then check that a portrait's tooltip shows at 3024x1964.

## 178. The App Store tool moves addresses passed as hook parameters (Mac tool changed, 2026-12-07, issue 108)

A player with the Mac App Store's game crashed before the main menu, every time, in
`mp3-playback-fix.dylib` (`PreferLooseMp3+198`, under `K2LooseMp3`), and the game started
once they removed that module. The music fix's first hook
(`macos/third_party/kpm-patches/MP3PlaybackFix/kotor1-steam-aspyr-macos.hooks.toml`) passes
`source = "const:0x100022696"`, Steam's `DOS2MacPath`. `macos/tools/appstore/make_runtime.py`
moved the hook to the App Store's `0x100173B42` but wrote its parameters out unchanged, so the
module called Steam's address inside the App Store's game.

The tool now:

- moves a `const:` parameter that lies inside the game's image through the same map as
  everything else, and prints it (`parameter const:0x100022696 -> ...`); a constant outside
  the image (`const:0`, `const:0x50`) stays;
- stops with a problem when a hook's parameters read the frame (`rbp-...`, `rsp-...`) and the
  App Store's instruction at that hook uses another frame offset. The old check compared only
  mnemonics and sizes, so `lea rdi, [rbp-0x440]` and `lea rdi, [rbp-0x450]` matched.

A stand-in test on Windows checked both (the frame helper on the hook's real bytes, the
constant through a stand-in map). `Test-MacAppStore.py` now also fails when a `const:`
parameter that is an address of Steam's game reaches an App Store hook list unchanged.
**What the Mac needs:** run `macos/build.sh` with
`--appstore-exe`, check that the output shows `parameter const:0x100022696 -> 0x...` and no
"reads the frame" problem, then start the App Store game with KMRP to the main menu and play
a scene with music. If the frame check stops the build, the App Store build keeps the
candidate in another slot: read `InitializeSource` in that build and give the App Store its
own hooks file rather than turning the check off.

The reporter's second finding, the menus at 1024x768 in the top left after deleting the
module, is most likely a result of the deleting: the patch config still names the module's
hooks, and the log line "KMRP's module was not told" says `kmrp.dylib` was not among the
loaded images. Ask the reporter to check it again on a build with this fix and the module
in place.

## 179. The debug menus' panel fits the screen (Windows 2026-12-07)

`assets/override-3440x1440/debug.gui`, which only the developers' debug menus load, had a
root of (790, 300, 3440, 840), past the gold screen's right edge, so the game skipped the
panel. It now has the game's own shape in the centred 4:3 area: root (1063, 300, 1320, 840).
`macos/tools/kmrp-livelayout-table.h` was made again (four rows). **What the Mac needs:**
nothing beyond a rebuild. It cannot be seen without the game's debug mode.

## 180. The shapes behind the four action slots centred on them (Windows 2026-12-07, issue 128)

`assets/override-3440x1440/lbl_mimidbot.tga`, which `LBL_MOULDING3` stretches behind the
mouse and keyboard HUD's four action slots, had its four dark capsules spaced for the game's
own slots (gaps of 30, 24 and 30 texture pixels), while the HUD table places the slots evenly
(74 px wide, 94 px apart on a 356 px strip). The shapes sat off their slots by up to 2.7 px at
3440x1440 and 50%, and about twice that at 4K with a larger HUD Size.
`tools/fit_action_strip_texture.py` moved each shape, unchanged, to centre it on its slot
(1, -2, 0 and -3 texture pixels); `Test-HudOptions.py` runs its `--check`.

**For the Mac:** the texture ships in the common files, and the Mac places the PC HUD from the
same table (`macos/patches/kmrp-assets/pc_hud.cpp` includes `K1PcHudLayout.h`), so a package
built from this commit has it; no code changes. **How to check:** at HUD Size 100%, the dark
capsule behind each action slot ends inside the slot's blue outline on both sides, the fourth
slot's right side included.

## 181. The female talk table, `dialogf.tlk` (Windows 2026-12-08, issue 129)

The Polish and Russian translations have a second talk table for the lines that change with
the player's sex. On Windows KMRP's module now keeps the talk table's gender byte (`+0x3C`)
at the player's sex instead of letting each fetch set it, as the European build 514081 does:
four per-fetch writes NOPed and four detours (`src/controller-native/K1TalkTableGender.cpp`,
every site and both builds' addresses in [`translated-executables.md`](translated-executables.md)).
Since item 185 the Windows installer also installs on that build itself, with these hooks left out.

**What the Mac needs:** first, whether the Mac game opens a `dialogf.tlk` at all (the Windows
build's talk table opens the name with "F" added; look for the same in the Mac executable's
talk table code). If it does, the same rule at the Mac's own addresses: the stores to the
table's gender on each fetch removed, the gender set when the player's creature stats load
(IsPC set), when character creation picks a character and when that choice is cleared, female
again after the male fallback, and the GUI string cache emptied on a change. None of the
Windows addresses apply. **How to check:** the Polish `dialog.tlk` and `dialogf.tlk` in the
game folder and a female character: Trask's first line (StrRef 10314) reads "Spadłaś", a male
character's "Spadłeś".

## 182. The Abilities step's "Points Remaining" in a translation's words (Windows 2026-12-08, issue 129)

The points label of the Abilities step (character creation and level-up, `abchrgen.gui`) is a
string of the executable, "Points Remaining", so it stays English in every translation;
Allard's Russian executable translated those 16 bytes. On Windows one detour after the label's
CExoString is built (`0x006F83AF`, `src/controller-native/K1TranslatedLabels.cpp`) reads the
talk table's line 210, the same phrase ("Remaining Points" in English), and assigns it to the
label when it is not empty and not the English line.

**What the Mac needs:** the same at the Mac's own address: find where the Abilities panel's
constructor takes the "Points Remaining" string, and after it give the label line 210 of the
talk table through the Mac's GUI string fetch, under the same two conditions. **How to check:**
Allard's or the Polish `dialog.tlk` in the game folder, then a new character's Abilities step:
"Осталось очков" or "Pozostałe punkty"; with the English table, "Points Remaining" as before.

## 183. No code page when none reads the text surely (Windows 2026-12-08, issue 129's audit)

`K1CodePage.h` (shared as it is, item 155) and its reference `tools/kmrp_codepage.py` take a
code page other than Windows-1252 only when its score is at least nine tenths of the letters
(`kSureTenths`, `SURE_TENTHS`); below that the result is 0, as for a two-byte code page, and
the game shows its own fonts. An Arabic fan translation's table of pre-shaped glyphs scored 73
in a hundred and was read as Cyrillic; every translation measured scores more than 99.

**What the Mac needs:** nothing beyond taking the header again, as it is included unchanged.
The Mac's font choice must treat 0 as "the game's own fonts", which item 155 already asks.
`testing/regression/Test-CodePage.py` has the case.

## 184. dialogF.tlk Support, an option on by default (Windows 2026-12-08, issue 129)

The maintainer asked for item 181 to be an option, on by default, in the installer's Advanced
Settings. On Windows it is the patch option `female-talk-table` ("dialogF.tlk support" in
`KMRP.kpatch`'s manifest): the eight talk table hooks carry `option = "female-talk-table"` in
`kotor1-native-runtime.hooks.toml`, so they are `kmrp.hooks.female-talk-table.toml`, installed
only with the option on. The tile "dialogF.tlk Support" (author KMRP) is the third row's first,
Debug Logs moved to the second (`KmrpPatcher.cs`, the AppImage's `MainWindow.cs`); Restore
Defaults turns it on; the setting is `femaleTalkTable` in `settings.json`, written only when
off, and the option `female-talk-table=1` in `configs\kmrp.ini`.

**What the Mac needs:** once item 181 is ported, the same toggle in the Mac installer's
Advanced Settings (`macos/installer-app/main.m`, beside Debug Logs), on by default and in
Restore Defaults, deciding whether those hooks are applied. If the Mac game turns out to have
no `dialogf.tlk` (item 181's first check), neither the hooks nor the toggle. **How to check:**
item 181's check with the toggle on; with it off, a female character's Trask line is the male
one.

On Windows the toggle changes nothing on the European build 514081 (item 185), which keeps the
gender itself and gets none of these hooks; the Mac has no such executable.

## 185. KMRP on the European build 514081 (Windows 2026-12-08, issue 129)

Windows only, listed so the numbering stays whole. The Windows installer now installs on the
`swkotor.exe` that Allard's Russian translation, KGMP and the Polish translation put in place of
the game's: every 514077 address is translated through `src/engine/514081-map.json` and both
modules are compiled a second time ([`build-514081.md`](build-514081.md)).

**What the Mac needs:** nothing. The Mac game is its own executable, and none of these
translations replace it. Shared C files are unchanged: the C helpers in `macos/tools` hold no game
address, and the Windows build links them into both modules as they are. One thing to keep: a
Windows address written into a shared header or a `macos/tools` file used by the Windows module
must be in the map, or the Windows build stops (`tools/kmrp_514081.py`).

## 186. Every controller glyph at 80% of its button or of one text line (Windows 2026-12-08, issue 131)

On Windows every controller glyph that is not a HUD cue is now sized by one rule
(`src/controller-native/K1GlyphSize.h`, [`controller-glyph-sizing.md`](controller-glyph-sizing.md)):
80% of the element's height, 10% clear above and below, on its middle line, the width from the
glyph's own proportions. The element is the button, or one line of text: a wrapped dialogue
reply's A is sized from its last line and stands after its last letter, the same size for one,
two or three lines. That A is the one exception to 80%: it is 100% of the line (the
maintainer asked for it after seeing 80%). Windows draws each glyph at run time at exactly that box. The HUD cues (R3
party cue, Abilities swap cue, LT and RT tab arrows, the combat cues, the Xbox HUD queue Y) keep
their sizes: the maintainer chose that after comparing both in the game.

**What the Mac needs:** the Mac shows the build-time textures and mirrors the old Windows rules
(the audit's M1 to M9, [`controller-glyph-sizing-audit.md`](controller-glyph-sizing-audit.md)).
In its own placing code:

| Mac site | Was | Now |
| --- | --- | --- |
| `kmrp-controller/overlays.cpp` `UniformBadge`, `ShowBacked` | fit to the button, at least 3/4 of the fill; Level Up 28/40 or 28/52 | glyph height `(element * 8 + 5) / 10`, width by its proportions, no wider than the fill; a wrapped caption by one line |
| `kmrp-controller/layout.cpp` confirmation and Journal A | square, side = the button | 80% of the button, centred on it |
| `kmrp-controller/layout.cpp` dialogue A | 1.25 x the shortest reply row, 5/8 down the last line | **100%** of one line (`(line * 10 + 5) / 10`, the one exception, `kDialogueTenths`), centred on the last line's letters, after its last letter |
| `kmrp-assets/options_pad.h` | fill x 0.9375 / 0.86 | 80% of the fill |
| `kmrp-controller/layout.cpp` remapping table and footer | row x 4/5; the file's square | 80% of the row; 80% of the button |
| `kmrp-controller/xbox_hud.cpp` combat message and pause notice | line + 3/8 | `SquarePictureSide(line)` = 80% / 0.86 of the line |
| `kmrp-controller/pazaak.cpp` LT, RT beside the title | 18 x panel height / 480 | 80% of the title's line |
| `kmrp-controller/cues.cpp` | unchanged | unchanged (HUD cues) |

A square picture of one glyph keeps its 0.86 rim (`SQUARE_GLYPH_FILL`), so a label showing one is
the glyph's height over 0.86. **How to check:** a conversation with a reply that wraps (a test
`.dlg` with replies of one, two and three lines, as in the reference's section 8): the A must be
the same size after each, and as tall as one line (every other glyph about four fifths).

## 187. Every HD Font and Original Font glyph on whole pixels (Windows 2026-12-08)

On Windows the module no longer scales a whole HD atlas to its drawn size. Scaled whole,
the atlas's cell corners fell between texels, a different fraction for each row (letters a
pixel above or below their neighbours), and every glyph's width came out a fraction of a
pixel. The engine's line breaker (`0x0045A2F0`) truncates each width to a whole pixel and
Draw (`0x0045A850`) does not, so full lines ran past their box: 694, 700 and 712 px in a
688 px reply row at 800x600. Windows now makes each cell again by itself at the drawn size,
widths whole, corners whole texels in a power-of-two square
([`src/controller-native/K1AtlasAtSize.h`](../src/controller-native/K1AtlasAtSize.h), plain
C++17, no Windows code). This supersedes item 155's packing: `K1AtlasCompact.h` is gone.
Original Font, whose TXI alone was scaled, had the same fractional widths (seen: "woul" and
"wh" cut at 800x600) and goes through the same step; its cells grow (1.68 times at 1440
lines), and growing uses the same area average as shrinking, which keeps them as sharp as
the card drew them (linear growing blurred them at 3440x1440).

**What the Mac needs:** in `macos/patches/kmrp-assets/fonts.cpp`:

| Mac site | Was | Now |
| --- | --- | --- |
| `CachedFont`, fitted branch | `FitAtlas(tga, sized / own, newWidth)`, `texturewidth` the fitted width; Original Font not fitted | `KmrpAtlasAtSize::Build(txi, tga, drawn / own, sized / drawn, side)` on the decoded atlas and the code page's TXI, after `FontTxiAtHeight`, for every style (no `fitted` argument); it writes the TGA, every corner and `texturewidth` itself |
| `CachedFont`, cached name | `%02u-%08X` | `%02u-w%08X` (and `-w%08X-%08X`): the cache folder is named after the asset pack, so without a new name an atlas made the old way is read back |
| the Override font fit | `FontTxiAtHeight` then `FitAtlas` | `FontTxiAtHeight` then `Build(txi, tga, sized / own, 1.0, side)`; names `ovrw-` |
| `FitAtlas` | used by both | no longer needed |
| `kmrp-assets/text_options.cpp`, `FitFonts` | returns at once for Original Font | refits every style when the sizes changed |

The Mac's own packing (if it took item 155) goes with it. The build's caption measure
(`tools/hd_font_sizes.py`, `shared_font_txi`) is unchanged on purpose: it still describes
the whole-atlas fit, within half a pixel of each glyph drawn (checked on Windows: no
Controller Layout caption sized for one line overflows with the new widths in any of the 66
sets). **How to check:**
`testing/regression/atlas_at_size_harness.cpp` (`Test-AtlasAtSize.py`) built with clang
must write the same files as on Windows. In play: a reply long enough to wrap wraps inside
its row, no letter cut at the right edge, and the letters of a line stand on one pixel row
(at 800x600 the difference is plainest), in HD Font and in Original Font.

## 188. Bastila's blade yellow in her party selection picture (Windows 2026-12-08, issue 134)

The party selection preview is a fixed picture, not a model: the engine fills `LBL_3D` with
the companion's portrait name plus `3` (`3e` below 50 alignment, if the file exists), so its
blade never follows what she carries. KMRP's `assets/override-3440x1440/po_pbastila3.tga`
showed her blade, and its light, green; `tools/recolor_bastila_saber.py` made them yellow,
as yellow light over what is behind it, the core at the green's brightness (`E154E21C...`, was `36394E51...`).

**What the Mac needs:** nothing but a rebuild. `macos/build.sh` reads the same
`assets/override-3440x1440` folder. **How to check:** the party selection screen with
Bastila's portrait focused shows her blade yellow.

## 189. KMRP's font as a `.tpc` where the override has one (Windows 2026-12-08, issue 133)

With HD Font, a font name the override held as a `.tpc` drew garbage on Windows. The game
prefers a `.tpc` to a `.tga` wherever each is, so the override's picture won; the loose `.txi`
came from KMRP's fonts folder, searched first, so KMRP's letter places won. Seen with the
Czech translation, which ships 14 of the 18 names as `.tpc` files. Original Font in
Windows-1252 links the same way. Windows now records at the start which names the override
has as a `.tpc`. For those names it makes the cached atlas into a `.tpc` and links that under
the name, with the `.txi`
([`src/controller-native/K1FontTpc.h`](../src/controller-native/K1FontTpc.h), plain C++17, no
Windows code: uncompressed RGBA, one mip, rows bottom up, the TXI appended). Seen in a scratch
copy of the GOG game with the Czech translation: all three styles read correctly.

**What the Mac needs:** in `macos/patches/kmrp-assets/fonts.cpp`:

| Mac site | Was | Now |
| --- | --- | --- |
| `State` | `inView[18]` | also `bool tpcAtStart[18]`, set when the override list is first read: the name's override base exists with `.tpc` |
| `LinkFonts`, KMRP's font (after `CachedFont`) | `Link(tga, name + ".tga")` | where `tpcAtStart[i]`: a `.tpc` beside the cached `.tga` (same path, `.tpc` extension), made once with `KmrpFontTpc::FromTga(tga, txi, tpc)` and written atomically; then `Link(tpc, name + ".tpc")` instead of the `.tga` link. The `.txi` link is unchanged |
| `LinkFonts`, `fresh` and a name not in view | unlinks `.tga` and `.txi` | also unlinks `.tpc` |

Modded Font is unchanged: a name with a `.tpc` in the override stays out of the view. **How to
check:** `testing/regression/font_tpc_harness.cpp` (`Test-FontTpc.py`) built with clang must
pass as on Windows. In play: a `.tpc` font in the override (any of the 18 names), HD Font
chosen: the menus read correctly and show KMRP's letters, not pieces of the override's.

## 190. Load screen captions follow the area's picture; the mouse taken at once at the main menu (Windows 2026-12-07, issues 130 and 132)

Found missing from this handoff on 2026-12-08: ae65c31 had no item. Both faults are in the Mac's
code as they were in Windows'.

**Issue 130.** KMRP puts a caption on the bar in the art behind it, and looked at that art again
only in a GUI frame. A load screen is placed on its `.gui`'s picture (`load_default`). Then the
game shows the area's own picture, whose bars stand a few rows lower, and the whole load is one
frame. So the hint and "Loading" stayed on the old bars and dropped 6 and 3 px when the load
ended. Windows now checks, on each draw of a caption placed on art, what its control is drawn on
(`ArtFollows` in `src/controller-native/K1TextLayout.cpp`, a few rectangle tests). It places the
panel again when that changed, or when the picture has been uploaded since.

**Issue 132.** The mouse filter ignores the mouse for 1.5 s after the screen's size changes, and
took the first size it saw for a change. So the quiet time began on the first move at the main
menu: a player who skipped the movies moved the mouse with no pointer, and the pad's badges
stayed up. Windows now only notes the first size (`MouseIsBeingUsedK1`, `K1XboxControls.cpp`).

**What the Mac needs:**

| Mac site | Was | Now |
| --- | --- | --- |
| `kmrp-layout/text_fit.cpp`, the captions on their art's bar (`ArtCaptions`, from about line 629) | the bar found when the panel is laid out | as Windows' `ArtFollows`: on each draw, compare what the control is drawn on (the picture's name and its upload) with what it was placed on, and place the panel again when it differs |
| `kmrp-controller/prompts.cpp` `Frame()` (about line 939) | a size different from `g_mouse.screenWidth`/`screenHeight`, which start at 0, sets `quietUntil` | the first size only stored; `quietUntil` set only on a later change |

**How to check:** load a save from the main menu and watch the hint and "Loading" as the area's
picture replaces the default one: they stay on their bars. Skip the movies with the pad, then
move the mouse at once: the pointer shows and the badges go within a frame or two. Windows' live
trials, `testing/controller/trial_load_screen_text.py` and `trial_menu_mouse.py`, show what was
measured there.

## 191. Live Adaptive Layout complete on the Mac (the maintainer's request, 2026-12-08)

The maintainer asked for Live Adaptive Layout to work on the Mac as it does on Windows and Linux
(the Linux AppImage installs the Windows modules under Proton, so Linux is Windows here). It is
partly there already, and this item says exactly which part.

**What the Mac has since 1.6.0** ([`macos/PORT-1.6.md`](../macos/PORT-1.6.md), items 86 to 124):
the menu layout half. `AdaptLiveLayout` in `macos/patches/kmrp-assets/assets.cpp` lays out the 73
screens of `macos/tools/kmrp-livelayout-table.h` for the size in use, from a mod's file in the
override folder or the game's own through `chitin.key`. Then come the galaxy map, the main menu's
bars and the files made from a mod's copies, in Windows' order. It was **seen in play** at
3024x1964 and 1024x768. The HUD is placed from the shared table (items 59 and 119), also seen.
Shared fixes since 1.6.0 arrive with the table (items 157, 177, 179).

**What the Mac lacks**, in three parts. On Windows each is done and seen in play.

**A. The sets still carry the 73 screens (item 123).** Windows' art pack leaves them out, so one
file never has two sources. The Mac's sets keep a copy of each as a fallback: when a screen
cannot be laid out, the set's copy stands, and that copy is a build-time layout which ignores a
mod's file. To do:
- leave the 73 names out of the Mac's sets, as `tools/build_native_assets.py` does for Windows
  (`LIVE_LAYOUTS`, read from the table);
- in `AdaptLiveLayout`, log a screen that could not be laid out as an error, as Windows'
  `AdaptLiveLayoutK1` does, rather than falling back;
- make `Test-MacAssets` expect the sets without them.

**B. The controller's 16 cued screens are carried, not made at run time (item 124).** On Windows
the controller patch carries only `kmrplayout.gui`. As the game starts, it calls
`KmrpControllerCues(key, name, source, out, donor)` from `macos/tools/kmrp-guiadapt.c` for each
of `KmrpControllerCueScreen(i)`, with `kmrplayout.gui` as the donor
([`controller-live-adaptive-layout.md`](controller-live-adaptive-layout.md), "The screens'
cues"). So a GUI mod's screen gets the pad's cues too. The Mac's `make_controller_assets.py`
sets `CARRY_CUED = True` and carries the 16 files, made at build time from the game's own
layouts, so a mod's screen has no cues. To do:
- in the Mac controller module, call `KmrpControllerCues` the same way before its folder is given
  to the game (`standalone.cpp`, where the folder is registered at `0x10026c73e`), with the
  override file when the player has one;
- then set `CARRY_CUED = False`.

The helper is plain C in `kmrp-guiadapt.c`, which the Mac already builds for KMRP's assets
module. The controller module would link it too.

**C. Every controller picture is carried as a texture, not drawn at its size (items 99 and
101).** Windows' controller patch carries no texture. It keeps every picture as outlines in
`kmrp-glyphs.bin`: the badges, the cues, the Controller Layout and remapping pictures, the swoop
prompt and the Xbox-style HUD's frames. It draws each at the size of the control that shows it,
with `kmrp_glyph_draw` from `macos/tools/kmrp-glyphs.c`, and writes it into its folder
(`K1XboxControls.cpp`; the whole mechanism is in `controller-live-adaptive-layout.md`, sections 3
and 4). The Mac's build sets `CARRY_DRAWN = True` and passes `--controller-art` to
`prepare_universal_resources.py`, so its sets and controller carry about a thousand fixed-size
textures, which the engine scales. To do, following Windows' five paths (the sweep each frame, a
picture set by name, stamps, the swoop prompt, the background thread for the Controller Layout):
- build `kmrp-glyphs.c` into the controller module and ship `kmrp-glyphs.bin` beside it;
- port the drawing (`K1SceneTexture`: name `kmzs` + hash + size, TGA with a `mipmap 0`,
  `clamp 3` TXI) onto the Mac's `WritePicture` in `pazaak.cpp`, which already writes a drawn
  picture and lists the folder again;
- then drop `CARRY_DRAWN` and `--controller-art`, the `build.sh` guard on badges in the sets,
  and the sets' `kmr*` art.

This is the largest part. It also gives item 186's sizes exactly instead of scaled.

The engine sites part C needs, Windows' against what the Mac code already has:

| What | Windows | Mac |
| --- | --- | --- |
| `CSWGuiBorderParams::SetFillImage` | 0x00414C00 | 0x1004A17C2 (`prompts.cpp`, `layout.cpp`) |
| The folder listed again after a picture is written | 0x004088E0 | `standalone::ListAgain` (`CExoResMan::AddKeyTable` 0x100369130) |
| The GUI manager's panels and modal stack | +0x88/+0x8C, +0x94/+0x98 | +0xD8/+0xE0, +0xE8/+0xF0 (`prompts.cpp`) |
| The screen size | 0x0078D1D4, 0x0078D1D8 | the manager's +0xA4, +0xA6 (`prompts.cpp`) |
| `CSWGuiPanel` constructor, destructor | 0x0040B570, 0x0040CF70 | 0x10049D7F8, 0x10049D8C8 (`layout.cpp`) |
| `StartLoadFromLayout`, `InitControl` | 0x0040A680, 0x0040B930 | 0x10049DFE4, 0x10049E476 |
| Label, button constructors | 0x0041ACD0, 0x0041C0F0 | 0x1004A54AA, 0x1004A5E8E |
| Label, button, toggle vtables | 0x0073E5B8, 0x0073E658, 0x0073EB88 | 0x1005B3C50, 0x1005B47B8, 0x1005B3DA8 |
| Progress bar vtable | 0x0073E7A0 | **not yet found**; its Draw is 0x1004A6F2C (`xbox_hud.cpp`) |
| The in-game interface's own controls (target menu, party members) | `CSWGuiMainInterface` +0xBC, +0x1F88 | the Mac's `xbox_hud.cpp` reaches them; offsets as it has them |
| A label's and a button's fill parameters | +0x70; +0x80 and +0xF4 | `layout.cpp` `kLabelFillParams`; `prompts.cpp` `kButtonBorderFill`, `kButtonHilightFill` |

Every Mac address above is one the Mac code already calls or reads. None was read again for
this item.

**Suggested order:** A (small), then B (small, one helper call), then C (large). With A and B done,
a GUI mod in the override folder gets KMRP's layout and the pad's cues on the Mac, as on Windows.

**How to check:**
- `testing/regression/Test-LiveLayout.py` passes on the Mac, built with clang.
- A: a Mac set no longer holds `optionsmain.gui`, and the screens look as before at 3024x1964 and
  1024x768.
- B: a test `optionsmain.gui` in the override folder, laid out for 640x480, shows KMRP's layout
  and the pad's badges.
- C: the Mac's controller files hold no `kmrpa_*` texture, the badges are sharp at 1024x768 and
  at the display's own size, and the Controller Layout opens with its pictures at once after a
  change of resolution.

## Optimizations checked on 2026-12-08 (items 192 to 202)

**Where they come from.** A list of eleven candidates the maintainer brought on 2026-12-08,
"KMRP Confirmed Optimization Candidates", written against `1ddbe8b`. None is a correctness bug.
*Corrected after Windows' answer:* 198 is one (a failed append dropped bytes silently), and on
Windows 199 found the module step's cache broken since 2026-12-07.
Each claim was read again in the source at `1ddbe8b` on the Mac on 2026-12-08, function by
function, and the fixes checked against their callers. Item 192 is the list's item 1, and so on
to item 202, its item 11. Where the list's fix was wrong, the item says so and gives the
corrected one; parts dropped are kept below with the reason. **Nothing here has been changed or
profiled in the game.** Timings marked *measured* were taken on the Mac with the work venv's
Python on 2026-12-08; any other cost is an estimate from how often the code runs.

The parts that need Windows' own code are also in
[windows-handoff-2026-12-08.md](windows-handoff-2026-12-08.md), under the same numbers.

| # | Candidate | Verdict | Mac | Windows |
| --- | --- | --- | --- | --- |
| 192 | One-byte memory probes per letter | True; fix amended | Port | Port |
| 193 | Early returns for finished preloads and the idle swoop prompt | True; the swoop guard was wrong | Port, small | Port |
| 194 | `kmrp-glyphs.bin` written twice by the build | True | Shared tool | Shared tool |
| 195 | A whole font atlas read for two bytes; a GUI written back unchanged | True; the GUI fix was wrong | Shared tool | Shared tool |
| 196 | One installer refresh hashes `swkotor.exe` 7 to 9 times | True | Nothing (C# installer) | Port |
| 197 | The art helpers read the whole 111 MB texture pack | True; fix amended | Shared C | Shared C |
| 198 | `kmrp-2da.h` grows a byte at a time | True; negligible | Optional, shared C | Optional, shared C |
| 199 | Build steps uncached or serial | True in part | Port: parallel compiles | Port: stamps |
| 200 | A 12,737-word sweep of the main interface every frame | True; profile first | Note for item 191C | Optional |
| 201 | Text drawn with two lookups and two hashes; captions' backward scan | True; one fix wrong | Port, with item 190 | Port |
| 202 | The status summary laid out by both modules; MSAA resolves the whole frame | True; first part dropped | Nothing | Profile first |

### 192. One-byte memory probes per letter (list item 1)

**Mac, true.** `Readable` (`macos/patches/kmrp-layout/text.cpp:32`) makes two
`mach_vm_read_overwrite` calls, at the first and last byte, also when `size` is 1 and both are
the same byte. The game is x86_64, so on Apple Silicon each trap goes through Rosetta. Three loops
call it once per letter, so two traps a letter:

| Function | Where | Cap | How often |
| --- | --- | --- | --- |
| `overlays::Signature` (with 5 more probes in `FontOf`) | `macos/patches/kmrp-controller/overlays.cpp:709` | 96 | Every frame while the pad is in use, for each watched button (`prompts.cpp:833`, from the frame at `prompts.cpp:953`): the costly one |
| `LabelTextWidth` | `macos/patches/kmrp-layout/text.cpp:67` | 256 | When a screen is laid out (`layout.cpp:828`, `pazaak.cpp:753`) |
| `FittingWidth` (not in the list) | `macos/patches/kmrp-layout/status_summary.cpp:85` | 4096 | When the status summary is laid out |

**To do on the Mac:** in `Readable`, skip the second read when both ends are on one page, with the
page size from `vm_page_size` or 4096. Never 16 KB: a Rosetta process sees 4 KB pages. Protection
is per page and the pages between were never probed either, so this changes nothing. In the three
loops, probe once per page and read the letters up to that page's end, keeping each cap.
`overlays.cpp` is also changed by items 153, 174, 186 and 191C: make this change after them or
with them.

**Windows, true:** `Letters` and `CaptionWidth` in `src/controller-native/K1CaptionInk.h:247`
call `IsReadableK1(chars + i, 1)`, one `VirtualQuery` per letter (slower under Proton). The list
said once per page. `IsReadableK1` already has the region (`K1EngineMemory.h:61`), so the
corrected fix is one query per region, scanning to `BaseAddress + RegionSize`.

**Windows' answer (2026-12-08):** done with `ReadableSpanK1` in four loops: the two named, and
`controlTextWidth` (`K1GuiControls.h`) and `K1CaptionSignature` (`K1XboxControls.cpp`, every frame
for every badge). Both extra ones have Mac counterparts already in the table above
(`LabelTextWidth`, `overlays::Signature`), so the Mac's list stands as it is. Seen in play on
Windows.

### 193. Early returns for finished preloads and the idle swoop prompt (list item 2)

**Mac, true:** `AfterDraw` (`macos/patches/kmrp-controller/preload.cpp:154`) calls `SceneOf`, two
`Readable` calls, on every draw of a 3D scene view, before it looks at `g_ready`. **To do:**
`if (!g_ready || g_ready->empty()) return;` first. It is safe: `g_ready` is made once, emptied by
`erase`, and used on the main thread alone (`Prime`, `preload.cpp:148` and `:212`). It runs only
on screens with a 3D view, so the saving is small. Item 171 reads the same file.

**Windows, three guards, all true and all saving under a microsecond a frame:**

- `KmrpPreloadHudPagesK1` (`K1HudOptions.cpp:899`): `preloadNext` is never reset, so
  `if (preloadNext > count) return;` is safe.
- `KmrpControllerGuiPreloadFrameK1` (`K1ControllerPreload.cpp:163`): check `readyTextures` under
  `stateLock` before asking for the GL context, as the list says; `stateLock` is held briefly
  everywhere.
- `UpdateSwoopPromptK1` (`K1NativeJoystick.cpp:8481`). **The list's guard is wrong.**
  `original` is a function static, set at `:8502` and never cleared, so
  `!original` is false for the rest of the run after the first race, and the guard stops
  working. Read on 2026-12-08. **Corrected:** a static `swapped`, set when a glyph is assigned and
  cleared when `original` is put back or the material is gone; guard with
  `InputClassK1() != K1_CLASS_MINIGAME && !swapped`, placed after the statics.

**Windows' answer (2026-12-08):** all three done; `swapped` also follows a texture that is not
KMRP's. Seen in a swoop race on Windows. **Nothing of it for the Mac:** the Mac's
`UpdateSwoopPrompt` (`kmrp-controller/minigame.cpp:136`) is called only from `KmrpMiniGameAxis`,
the swoop's own input step, not every GUI frame, so it has no idle cost to guard. The Mac's 193 is
`AfterDraw` alone.

### 194. `kmrp-glyphs.bin` written twice by the build (list item 3)

**True, both builds.** `tools/build_controller_assets.py`, `make()`: `pack_glyphs()` is written
at L263 and `pack_glyphs(scenes)` over it at L311. Nothing between reads the file: the `files`
loop uses names only, and `scenes_for` skips everything but `.tga`. The first call differs only
in an empty `SCEN` section, and the outline checks run in both. **To do:** delete the L263 write,
keep `prompts.append(glyph_bank)` at L264. *Measured:* about 1 s a build. The Mac runs it through
`macos/tools/make_controller_assets.py:104`, Windows through
`src/controller-native/build_controller_standalone.cmd:27`. A shared tool: Windows' side changes
it (the Mac does not edit Windows files); the Mac gets it by merge.

**Windows' answer (2026-12-08):** done as given; the glyph bank is the same bytes. On the Mac
from `ab0c0fc`, with nothing to change.

### 195. A whole font atlas read for two bytes; a GUI written back unchanged (list item 4)

**a. True, and optional.** `shared_font_txi` (`tools/hd_font_sizes.py:112`) reads each atlas
whole for its width at bytes 12 and 13. The atlases are larger than the list says: 16 of
`assets/hd-original-fonts` are 16,777,234 bytes, `dialogfont32x32.tga` 64 MB. *Measured* warm,
though, 18 calls take 0.02 to 0.06 s against 0.0004 s for headers only: about 2 to 4 s of CPU
over the 66 sets, under 1 s of wall time in the process pool. If changed: read the 18-byte
header, still through `hd_original()`, which makes `fnt_galahad14` when it is missing.

**b. True, and the list's fix is wrong.** `scale_listbox_padding` (`tools/scale_listbox_padding.py:118`)
always writes its GUI. The list's fix copies the source when nothing changed. But the first pass
(`prepare_universal_resources.py:1257`) also gets the upstream and gold files as they are, and
*measured* on 200 upstream GUIs, 3 come out of pykotor's round trip with other bytes (the second
round trip changes nothing). Copying them would ship other bytes, change the sets' hashes and
break the blend helper's byte-for-byte match (`Test-GuiBlendHelper.py`). **Corrected:** the first
pass always writes; later passes (`source == dest`) return when nothing changed. *Measured* about
0.12 s a pass per set: 1 to 2 s of wall time a build.

**Windows' answer (2026-12-08):** both done as corrected; all 66 sets made again were the same
bytes as the `1ddbe8b` build's. On the Mac from `ab0c0fc`. `shared_font_txi` is the function item
150's Mac sets now use, so the Mac's own sets are the check: see the overview row.

### 196. One installer refresh hashes `swkotor.exe` 7 to 9 times (list item 5; Windows and Linux only)

**True, and more than the list says.** `MainForm.RefreshStatus` (`src/patcher/KmrpPatcher.cs:4851`)
calls `Inspect`, `CanRestore` (which inspects twice), `CompareInstalled` (which calls
`NeedsRepair`, `KpmEdition.cs:291`), `NeedsRepair` again, `ChangedSettings`, `UpdateGameStep`
(`Identify`), `TryReadInstalledResolution` up to twice and `InstalledBuild`. Each inspection hashes
the executable and then reads it whole again (`IsSupportedSourceFile`); each `NeedsRepair` hashes
every runtime file in the manifest. That is about 7 to 9 whole reads of the executable, the runtime
files twice and the manifest several times, on the UI thread, on every `Activated` and on every
keystroke in the path box (`TextChanged`, `KmrpPatcher.cs:3317`). The Linux installer's `Refresh`
(`src/installer-linux/MainWindow.cs:1066`) does the same. **The Mac has nothing to do:** its
installer is `kmrp-mac.sh` and its app, not this C#. The fix is in the Windows handoff.

**Windows' answer (2026-12-08):** done, *measured* 127 to 28 ms a refresh. One premise above was
wrong: Windows' path box is never on the form, so there are no keystrokes and no debounce was
added.

### 197. The art helpers read the whole texture pack (list item 6)

**True, both platforms.** `kmrp-abilityicons.c` (`:169`) and `kmrp-gameart.c` (`:465`) read all of
`swpc_tex_gui.erf` (111,598,685 bytes, Steam's) to take a few textures, each time a set is built at
run time: 2 x 111 MB a set. `kmrp-abilityicons.c` also opens and closes `kmrp_derive.txt` for every
icon. Both are compiled into the Mac's module (`make_kmrp_patch.py:90`, called from
`assets.cpp:934` and `:938`) and Windows' (`build_native_runtime.cmd:38`,
`K1RuntimeAssets.cpp:1779`), where a contiguous 111 MB allocation in a 32-bit game is a risk of
its own. **Corrected fix:** not `KmrpReadPreloadTexture`'s way, which seeks once per key; read the
key list and the resource list with one `fread` each, then seek to each texture wanted. Keep
`kmrp_derive.txt` open over the loop with an `fclose` on every early return (a leaked `FILE*` in
the module keeps a handle). Optionally read the pack once for both helpers.
`Test-AbilityIcons.py` and `Test-MacAssets.py` must still find the output byte for byte. No other
item touches these files.

**Windows' answer (2026-12-08):** done through a new shared reader, `macos/tools/kmrp-erf.h`, in
both helpers and in a third copy, `KmrpReadPreloadTexture` (`kmrp-gameart.c`), which the Mac's
controller module calls too (`kmrp-controller/preload.cpp:308`). Windows' output matched the C#
and the old helpers byte for byte; *measured* 1.7 times faster there. `make_kmrp_patch.py`
compiles the helpers from `macos/tools` with their directory on the include path, so the new
header needs no Mac change. Windows could not run `Test-MacAssets.py`; the Mac's run is in the
overview row.

### 198. `kmrp-2da.h` grows a byte at a time (list item 7; optional)

**True, and negligible.** `kmrp_2da_put` (`macos/tools/kmrp-2da.h:245`) reallocates on every
append, and `kmrp_2da_find` (`:386`) looks a column up by name on every row; the list missed the
value dedupe of `kmrp_2da_write_binary` (`:273`), also quadratic. The fixes are safe (a
`capacity` field keeps the `{ NULL, 0 }` initialisers valid). But the only table written at run
time is the small `tutorial.2da`, once a set, and a merge only when the override has a mod's copy.
Last of all, if at all.

**Windows' answer (2026-12-08): a correctness bug, fixed.** `kmrp_2da_put_text`, `_u16` and `_u32`
ignored `kmrp_2da_put`'s answer, so an append that found no memory was skipped and the table came
back with bytes missing from its middle. Now the first failure marks the buffer and
`kmrp_2da_done` returns no table. The Mac links the same header into `kmrp-gameart.c` and
`kmrp-merge.c` (`KmrpMerge2da`, `assets.cpp:759`, which already falls back to the mod's copy when
it returns no table). Capacity doubling and the column found once are done; the dedupe is left.
On the Mac from `ab0c0fc`.

### 199. Build steps uncached or serial (list item 8)

**Mac.** The list's order, item 150 first, is met (2026-12-08). Measured or read:

| Step | Finding | Worth it |
| --- | --- | --- |
| `compile_part` (`macos/tools/make_kmrp_patch.py:161`) | Serial: about 60 objects a run, and `build.sh` runs it four times (L297, L300, App Store L429, L432), so about 120 serial clang runs; the six helpers are compiled again, one after another, for `kmrp-prepare` (`build.sh:203`) | **Yes**: compile in a thread pool, keeping the objects in source order so the link order stays the same. Not timed; plausibly a minute or more on ten cores |
| `make` without `-j` (`build.sh:78`) | KotOR Patch Manager's objects stay in its build folder, so `make` is incremental; about 5 sources per architecture | A clean build only, seconds |
| One `shasum` per file (`build.sh:496`) | 41 files in this build's log | Seconds: `find . -type f ! -name SHA256SUMS -print0 \| LC_ALL=C sort -z \| xargs -0 shasum -a 256` from `$PKG` keeps the paths' form |

**Windows** (in the Windows handoff): stamps on the SDL3 and OpenAL preparation that cover the
extracted files, not the archive alone (today's forced extraction is what repairs a damaged
`build/deps`), and a fingerprint, not `-Test`, for `kmrp-reference.exe`, which
`build_binary_inventory.py` and other tests use.

**Windows' answer (2026-12-08):** done, step 4a too (*measured* 6.2 s, not "under a second"). It
also found Windows' module cache broken since 2026-12-07 (the OpenAL licence rewritten every
build) and its DLLs not the same bytes twice (the PDB's age); both fixed. **Nothing of it for the
Mac:** no Mac step reads `build/deps`' times for a fingerprint, and nothing under `macos/` links
with `/DEBUG`. The Mac's part, the parallel compiles, is still to do.

### 200. A 12,737-word sweep of the main interface every frame (list item 9; profile first)

**True on Windows; the Mac has none.** `K1SweepRuntimePictures` (`K1XboxControls.cpp:2432`) reads
`(0xC8CC - 0x1C4) / 4` = 12,737 words of `CSWGuiMainInterface` every frame in play, before the
prompts' early return: about 50 KB read in order, a few microseconds. Its keys, 16-letter `kmz`
names, are one letter past 32-bit MSVC's 15 inline. **For the Mac (item 191C):** 191C ports "the
sweep each frame", but the Mac reaches the main interface's embedded controls through
`xbox_hud.cpp`'s known offsets; take them from there and do not port this scan. The key point
does not apply to the 64-bit Mac (libc++ keeps 22 letters inline). The Windows fix (offsets found
once, each frame's check their vtable words; not "when the panel changes", which misses a reused
address) is in the Windows handoff.

### 201. Text drawn with two lookups and two hashes; captions' backward scan (list item 10; profile first)

**True on both.** `KmrpTextStringDraw` (`macos/patches/kmrp-layout/text_fit.cpp:1103`), as
Windows' `KmrpTextStringDrawK1` (`K1TextLayout.cpp:915`), looks the text up and hashes it in
`Apply`, looks it up again, and hashes it again in `CentreLetters`. `OwnArt` builds a string of the
resref to ask whether it is empty. `ArtBehind` scans back for the label under a caption, each
caption each frame (`ArtCaptions`, `text_fit.cpp:798`).

**To do, with item 190** (which adds Windows' `ArtFollows` to `text_fit.cpp`, where it is
missing): one `strings` lookup per draw; `OwnArt` and `ArtBehind` test the first byte
(`!= '\0'`) and compare the 16-byte resrefs in place, which is exactly equivalent. Pass the hash
from `Apply` on only with a flag that it was made, since `Apply` returns before hashing in Flow
mode and when measuring, and with the same cap: `MakeKey` takes up to 262,144 letters,
`CentreLetters` 4,096. **Dropped:** the list's "check the previous backing label first".
`ArtBehind` must return the nearest label behind the caption's centre; skipping those between
would miss one of them gaining art, the fault issue 130 fixed. The savings are under a
microsecond a draw.

### 202. The status summary laid out by both modules; MSAA resolves the whole frame (list item 11; Windows only)

Nothing for the Mac: it already splits the status summary (`kmrp-layout/status_summary.cpp` lays
it out, the controller's `UpdateStatusSummary` only places the badge) and has no offscreen MSAA
buffer.

**Dropped:** stopping `kmrp.dll`'s `StatusSummaryFrameK1` when the controller is loaded. Both do
run it (`K1CoreFrames.cpp:119`, `K1ControllerLayout.cpp:1771`), but the second pass changes
nothing (`setExtentIfChanged`, `K1StatusSummary.cpp:113`), it costs microseconds, and the change
would make one patch depend on the other, with an order risk. **Profile first** (Windows
handoff): `ReadPlain` (`K1OffscreenFrame.cpp:375`) resolves the whole frame for every copy or
read while MSAA is on; audit F-05 already defers it to a measurement.

### Dropped from the list, with the reason

| List item | Part dropped | Why |
| --- | --- | --- |
| 4 | Copy the GUI when nothing changed | Ships pykotor-unnormalised bytes for 3 in 200 upstream files (item 195) |
| 5 | Cache `ResolutionCatalog` | `Find` runs once per install, not in the refresh |
| 8 | Cache Windows' Step 2 and merge the three `build_bundled_kpatch_config.py` runs | *Measured* 0.035 s each: Python start-up only |
| 8 | Gate `kmrp-reference.exe` on `-Test` | Other tools use it; a fingerprint instead |
| 10 | Check the previous backing label first | Breaks the nearest-label rule (item 201) |
| 11 | `kmrp.dll` skips the status summary | Microseconds, against each patch working alone (item 202) |

## 203. The `.kpatch` description names the KPM patches it cannot go with (Windows 2026-12-09)

**What Windows did.** KMRP's and the controller patch's descriptions, which KPM's app shows,
end with a short "Not with:" list (`tools/build_native_kpatch.py`, `tools/build_controller_kpatch.py`),
and every patch in it is in the manifest's `conflicts`. The README's new **KPM Integration**
section has two tables of KPM's catalog at `760e923`: Windows and Linux, and the Mac's 10
KOTOR 1 patches.

**For the Mac.** The README's Mac table was written on Windows from KPM's manifests and from
`macos/README.md`; check each row on the Mac, chiefly two that were read, not measured:
K1 Marked Empty Containers (KMRP for macOS has the fix, option `marked-empty`) and Post-Combat
Movement Fix beside the Mac's High FPS Fix (`macos/patches/high-fps-fixes`, which makes
movement after combat time-based). Semi-Transparent Letterbox and the two Stores patches are
marked "Not checked". Then give `KMRP-macOS.kpatch`'s description in
`macos/tools/make_kmrp_patch.py` the same kind of list, for example "Not with: Widescreen
Patch, Stray Bug Fixes (already in KMRP); with Marked Empty Containers on, K1 Marked Empty
Containers; with High FPS Fix on, Post-Combat Movement Fix", with the first two already in
its `conflicts`. Not done on Windows: the Mac's build makes that file.

## 204. SDL 3.4.22 for the controller (Windows 2026-12-09)

**What Windows did.** `tools/prepare_sdl3.ps1` pins SDL 3.4.22, the newest stable release on
2026-12-09, up from 3.4.16: `SDL3-devel-3.4.22-VC.zip`, SHA-256
`8E2ABF2C6A0D91593B1CC9AF6DA5368F916DA7FC8DEFAE1BB1921247BA30954B`, which is the digest
GitHub publishes for the asset and the hash of the file downloaded. The controller module was
built with it and embeds `kmrp-sdl3.dll`, 2,373,632 bytes, SHA-256 `2AEE8BC9…6EF8` (3.4.16:
2,358,784 bytes). The same commit changes the Mac's side, written on Windows and **not built**:

| File | Change |
| --- | --- |
| `macos/build.sh` | `SDL3-3.4.22.dmg` from `release-3.4.22`, `SDL_SHA=9f5e89a9280b25ed82fc74f647d56fc75e5aac10da3e79851db43c9725365231`, folder `build/deps/SDL3-3.4.22-macos` |
| `testing/regression/Test-GuiAudit.py` | `--sdl` names `build/deps/SDL3-3.4.22-macos` |
| `macos/patches/kmrp-controller/backend_sdl.cpp`, `pad.mm` | comments only |
| `macos/README.md`, `macos/WINDOWS-PARITY.md` | the release and the image's hash |

The `.dmg` hash is GitHub's published digest; the image was not downloaded on Windows.

**What changed upstream that touches the pad** (the release notes of 3.4.18, 3.4.20 and
3.4.22, and the diff of `SDL_gamepad.h`, `SDL_hints.h` and `SDL_joystick.h` from
`release-3.4.16` to `release-3.4.22`):

| Change | Release | For the Mac |
| --- | --- | --- |
| `SDL_GAMEPAD_TYPE_STEAM` for Steam Controllers, added after `SDL_GAMEPAD_TYPE_GAMECUBE`, before `_COUNT` | 3.4.18 | No value moves. `SdlPadFamily` (`backend_sdl.cpp`) tests vendor `0x28de` before the type, so a Steam Controller keeps family 3; the new type is never reached there |
| The Steam Controller no longer shows up twice on macOS 27 | 3.4.18 | The Mac's own fix: check a Steam Controller on macOS 27 is one pad in `controller.log` |
| Switch controllers' stick and IMU calibration fall back to defaults; Joy-Con charging grips no longer seen as Switch 2 Joy-Cons | 3.4.20, 3.4.22 | Family 2 pads; nothing to change |
| HIDAPI reads and rumble writes no longer share a per-device lock; the new Steam Controller's rumble on SDL's rumble thread | 3.4.20, 3.4.22 | Rumble path; nothing to change |
| No hint KMRP sets renamed or changed (only `SDL_HINT_PS2_GS_COLOR_DEPTH` added); no function KMRP loads removed | | Nothing to change |

**Built on the Mac (2026-12-09, from `d8f4e99`).** `build.sh` downloaded `SDL3-3.4.22.dmg`
and accepted its hash, `9f5e89a9…5231`, the digest written on Windows; the framework inside
says 3.4.22. The package (`KMRP-macOS-1.6.1.dmg`, 59,919,668 bytes, `2411C5BE…4182`) was
installed in Steam's game with Debug Logs on and played with the scripted pad
(`KMRP_PAD_SCRIPT`): `controller.log` says `SDL3 3.4.22 loaded from ...`; Game 22 loaded from
the main menu, Start opened the in-game menu, RT changed its tab and B closed it. A real pad was
not connected, so no PlayStation, Nintendo or Steam pad was seen on 3.4.22.

**How to check on the Mac:** `macos/build.sh` downloads the image and accepts its hash
(a mismatch stops the build: "SDL3 image hash mismatch"); with Debug Logs on, `controller.log`
says `SDL3 3.4.22 loaded from ...`; a pad works, with its prompts (PlayStation, Nintendo,
Steam). **Not checked on Windows either:** a real non-Xbox pad in game. The Windows virtual-pad
test `testing/controller/Test-SdlBackend.cmd` no longer links (the backend calls
`ControllerLogK1`, which it does not define), and with that stubbed it stops at its family
check on 3.4.16 and 3.4.22 alike, so it says nothing about the update.

## 205. HD Font in Turkish translations that write ı as í (Windows 2026-12-09, after 1.6.1)

**What Windows did.** A Turkish translation made for the game's own fonts writes ı as í
(0xED) and İ as Í (0xCD). KMRP read its `dialog.tlk` as Windows-1257 and HD Font drew Baltic
letters (CHANGELOG, Unreleased, "HD Font in Turkish translations that write ı as í"). Now
`tools/kmrp_codepage.py` counts í and Í as Turkish letters, its table in
`src/controller-native/K1CodePage.h` written again, and the 17 TXIs in
`assets/hd-original-fonts/cp1254` draw ı and İ at those places. `ASSETS_VERSION` is 13.

**For the Mac.** Nothing to write: `macos/patches/kmrp-assets/fonts.cpp` includes
`K1CodePage.h`, and `macos/tools/make_kmrp_assets.py` packs the `cp1254` TXIs as `kmrf54NN.txi`.
Build again and check: `testing/regression/Test-MacAssets.py` passes, and a game whose
`dialog.tlk` is such a translation prints `[KMRP] the game's text is in Windows-1254` (`fonts.cpp`,
to stderr) and draws "Çıkış" on the main menu with HD Font. The translation is not in the repository; the maintainer has it.

## Windows-only changes from 1.6.0 to 1.6.1 (nothing for the Mac)

| Change | Commit | Why not the Mac |
| --- | --- | --- |
| Experimental, off by default: EAX without DSOAL through OpenAL Soft, and a trace of the game's Miles 3D calls (issue 117, `K1Miles3D.cpp`, `docs/eax-openal-soft.md`) | 083b43d | the Windows game's `mss32.dll` imports; the Mac port has its own sound code. Heard working on Windows on 2026-12-07. **The Mac's own since 2026-12-09:** through Apple's OpenAL, not OpenAL Soft ([macos-reverb.md](macos-reverb.md)) |
| EAX on by default with OpenAL Soft installed in `KMRP\`, KMRP Reverb (each room's reverb from its walkmesh, model, materials, doorways and the things in it, read from the map `macos/tools/kmrp-reverb-map.h` made by `tools/build_reverb_map.py`; hook `0x005EE8C9`; the ambience and reverb blended within 4 m of a doorway, `macos/tools/kmrp-doorway-blend.h`, hook `0x005EE8D8`) and the Reverb row on Advanced Sound Options (issue 117, `K1RoomReverb.cpp`, `K1SoundOptions.cpp`, `macos/tools/kmrp-roomreverb.c`, `docs/eax-openal-soft.md` section 9) | 0b829cd | it changes what the Windows game sends to EAX through Miles; the Mac game's own OpenAL sound has no EAX rows to change. `kmrp-roomreverb.c` sits with the shared C tools but only the Windows module builds it. The doorway blend of the ambience is the engine's own volume, not EAX, so a Mac port could take it (`kmrp-doorway-blend.h` is plain C), but on Windows it is part of KMRP Reverb and goes with it. A port must send the blended volume at most every 150 ms (the engine applies its eased ambience only on frames where the wanted volume did not change) and take one-sided doorways from both rooms (`DoorwaysBothWays`). The quit crash fix (closing OpenAL Soft's device in `AIL_close_3D_provider`) is Windows only. **The Mac's own since 2026-12-09:** through Apple's OpenAL, not OpenAL Soft ([macos-reverb.md](macos-reverb.md)) |
| Headphones 3D (HRTF): Off, Auto or On on Advanced Sound Options, `[KMRP Sound] Headphones3D` in `swkotor.ini`, asked of KMRP's OpenAL Soft through `ALC_SOFT_HRTF` (On also asks stereo HRTF output, `ALC_SOFT_output_mode`) at context creation, on a change (`alcResetDeviceSOFT`) and with every reopen of the device, the state read back; the choices offered come from a silent probe of the output (a saved On it cannot take runs as Auto and stays saved). EAX on that screen is one On/Off switch (On = EAX 3), with Environmental Reverb and Headphones 3D shown under it only while it is on (issue 117, `K1HrtfPolicy.h`, `K1Miles3D.cpp`, `K1SoundOptions.cpp`, `Test-HrtfPolicy.py`, `Test-HrtfOpenAL.py`, `docs/eax-openal-soft.md` section 11) | 0b829cd | it applies to the OpenAL Soft device KMRP's Windows module opens for the game's Miles 3D calls; the Mac game's sound is the Mac port's own and is not claimed. A Mac port that opens OpenAL Soft itself could reuse `K1HrtfPolicy.h`'s logic (its INI functions are Windows ones), and would need its own listening tests. **The Mac's own since 2026-12-09:** through Apple's OpenAL, not OpenAL Soft ([macos-reverb.md](macos-reverb.md)) |
| The 1.6.1 audio audit (issue 117, [`audio-audit-1.6.1.md`](audio-audit-1.6.1.md)): room models' nodes turned and the ceiling found per square metre of floor (`macos/tools/kmrp-roomreverb.c`, the map `kmrp-reverb-map.h` made again, `Test-RoomModel.py`), the doorway blend one step on at corners (`kmrp-doorway-blend.h`), the WAV reader (`K1WavImage.h`, `Test-WavImage.py`), the Advanced Sound rows' state, `soft_oal.dll` loaded with the safe search flags, the OpenAL Soft licence header | 80ae467 | `kmrp-roomreverb.c` and `kmrp-doorway-blend.h` sit with the shared C tools but only the Windows module builds them; everything else is the Windows game's Miles 3D replacement. A Mac port of KMRP Reverb would take the new map and both headers as they are. **The Mac's own since 2026-12-09:** through Apple's OpenAL, not OpenAL Soft ([macos-reverb.md](macos-reverb.md)) |
| The audio audit's follow-up (issue 117, `audio-audit-1.6.1.md`, **Follow-up**): OpenAL Soft written by KMRP's installer in a game Kotor Patch Manager manages too (`KpmEdition.cs`), the reverb row arithmetic, Advanced Sound state, WAV voice and measuring queue moved unchanged into headers so tests compile them (`K1ReverbRow.h`, `K1SoundOptionsState.h`, `K1WavVoice.h`, `K1JobQueue.h`), a non-finite room measure or pull weight left out, five tests and a benchmark; the rooms' hum held down (HUM-1 room LF per row, measured by `tools/measure_reverb_rows.py`; HUM-2 room rolloff 1); nothing late (LATE-1, LATE-2): the map has every room of every layout, those with nothing to measure zeroed (`KmrpReverbMapWrite` in the shared `kmrp-roomreverb.c`), and the module reads `placeables.2da` ahead and measures a mod's rooms on the area's first frame; room-by-room statistics of KMRP Reverb against Standard with a saved baseline (`tools/reverb_room_stats.py`, `docs/reverb-room-statistics.md`) | c1ce181 | the Windows module's Miles 3D replacement and the Windows and Linux installers; the Mac installs no OpenAL Soft. A Mac port of KMRP Reverb would take `K1ReverbRow.h` as it is. **The Mac's own since 2026-12-09:** through Apple's OpenAL, not OpenAL Soft ([macos-reverb.md](macos-reverb.md)) |
| Display Mode on Advanced Graphics: Fullscreen, Borderless Window, Windowed (issue 95, `K1DisplayMode.cpp`, hook `0x005F1956`); the controller patch sends Left and Right to a focused button with its own `0x2F`/`0x30` events, so the pad steps that row | 4929f6c | Windows window styles and the Windows mode switch. The Mac game's window is the Mac port's own, and the Mac's controller code has no such row to step |
| The controller drift check reads the export lists the modules link; `exports.def` documented as the upstream copy | 4a043fa | Windows build tooling |
| Comments and names corrected after the December engine-contact read (camera, movie, panel, rumble, HUD, hook tables), and notes on the resource tables and font line steps | 4a043fa | comments, no change in behaviour |
| The controller module fills only the joystick the engine asks for (no change in play: the engine asks for device 0 alone) | 4a043fa | the Windows DirectInput buffer hook; the Mac reads pads through SDL |
| Linux AppImage on a Steam Deck: portrait modes read as their landscape size (issue 102), `1.6.1-beta.1` | 58b0fcb | the Linux installer's `LinuxDisplay`; the Mac installer is its own |
| A crash record in `KMRP\logs`: `kmrp-crash.log` and a minidump (`K1CrashRecord.cpp`, [`crash-record.md`](crash-record.md)) | 46481a6 | Windows' exception filter and minidumps. macOS already keeps a crash report of its own for every crash (Console, Crash Reports), which item 147 asks for |
| The applier waits for a thread returning into a run (F-02); cache sweep out of `DllMain` (F-01, partly); every replaced crash filter called once (F-13) | bb285a9 | the Windows module's Steam start, loader lock and exception filter |
| PDBs and maps in `dist\symbols\<version>\` (F-06); `tools/find_vcvars.cmd`; the CI `windows-tests` job and `run_regression.py --group ci` (F-07, F-17); requirements installed in CI | bb285a9, 741f372 | Windows build and CI; the Mac builds with `macos/build.sh` |
| The controller module's README and its hash history (F-09) | bb285a9 | documents |
| The Windows installer's command line for unattended installs: `detect`, `install`, `verify`, `uninstall`, presets, a JSON config file, JSON output and exit codes (`CommandLine.cs`, `HeadlessOperations.cs`, [`headless-installer.md`](headless-installer.md)); Install's refusals gathered into `CheckInstall` and tagged by kind | 00748fa | the Windows installer. The Mac installer is a script of its own with no unattended mode; a Mac modpack interface would follow the same exit codes and JSON fields if one is ever wanted |
| Restore Original removes Modern Driver Compatibility's `K1DriverCompat.ini` and `logs\K1DriverCompat.log` when they were not there before the install (a `k1dc` row in `KMRP\kpm.manifest`, `KpmEdition.cs`) | 4a2c204 | K1DC is Windows code; the Mac installs none |
| Docs and comments: KMRP ships no menu layout (Live Adaptive Layout makes them) | 7a0c0b7 | documents, and comments in `tools/` with no change in behaviour |
| EAX through OpenAL Soft heard working; shorter Advanced Sound descriptions in the game's manner (issue 117, `K1HrtfPolicy.h`, `K1SoundOptions.cpp`) | 283b0eb, ead1586 | the Windows module's sound options, as the EAX rows above. **The Mac's own since 2026-12-09**: the same page and descriptions, adjusted for macOS ([macos-reverb.md](macos-reverb.md)) |
| The docs audit for build 514081, dialogF.tlk and the command line (README, SECURITY, features, the installer's `--help` ending with the guide's address) | 36424d9 | documents and the Windows installer; what concerns the Mac is in items 181 to 185 |
| `Test-OpenAlInstall` anchored to the `if (engine)` that opens `InstallEngine`'s block | 2abe697 | a Windows installer test |
| This document's own updates | 2912b20, 1cb329e, dda85ea, da57772 | documents |
| The GUI audit's baseline: the workbench description's scrollbar is not applicable | 1bf7a0f | test data |
| README, features and press kit for the 1.6 release | 8ffe0e5, 2497b9d | documents |
| The 1.6.1 issue plan, the crash audit's and the code audit's documents, issue 122's docs | 4384efc, fa311f7, fcb4828, 88c31c1, 19d752a | documents (what they ask of the Mac is in the items above) |
| Source citations in comments and docs cleaned up, the TXI load notes corrected, the Xbox HUD's string-assign address under its shared name | 3f7cc2b, c8d434e, aee505f, ad4e14a | comments and names, no change in behaviour |
| Which KOTOR Patch Manager patches go with KMRP (issue 127, [`kpm-compatibility.md`](kpm-compatibility.md), `tools/kpm_compat_matrix.py`) and the EAX plan ([`eax-openal-soft.md`](eax-openal-soft.md)) | b980f17, 265d13c | documents about the Windows game: KPM's catalog measured is the Windows one |
| The 1.6 Nexus Mods and Deadly Stream page texts, the Nexus banner and its script | 2b11972 | release pages |
