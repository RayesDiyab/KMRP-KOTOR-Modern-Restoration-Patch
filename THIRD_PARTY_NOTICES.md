# Third-party notices

> **Documentation standard.** This document follows
> [`docs/documentation-standard.md`](docs/documentation-standard.md). Read it before editing
> this file, and check the result still meets it — measured claims only, every
> site tabulated, rejected alternatives and corrections kept visible, and
> anything untested labelled as untested.

## The game's own files

No KMRP release carries a file taken from *Star Wars: Knights of the Old Republic*.
What KMRP needs of the game's own art and data it makes on the player's machine,
from the player's copy: on Windows when the game starts, by the patch's module,
into its own temporary folder (since 2026-10-04; at install before that); on macOS
at install.

| Made from the player's copy | From | By |
| --- | --- | --- |
| enlarged feat, Force-power and skill icons | `TexturePacks/swpc_tex_gui.erf` | `macos/tools/kmrp-abilityicons.c`, compiled into the Windows module too (`AbilityIconGenerator.cs` is the C# reference it is compared with) |
| the four hex row frames (`lbl_hex*`), the tutorial popup's thirteen `tut_*` icons | `TexturePacks/swpc_tex_gui.erf` | `macos/tools/kmrp-gameart.c`, likewise (`GameArtGenerator.cs`) |
| `tutorial.2da`, its `icon` column pointed at the `tut_*` copies | `chitin.key`, `data/2da.bif` | the same |

*Corrected 2026-09-29:* until then the hex frames and tutorial icons were exported
from the build machine's game into every resolution's archive, and `tutorial.2da`
was committed to this repository and shipped. Checked the same day against every
shipped image: nothing else in either installer is the game's art. The fonts are
KMRP's own renderings, and `lbl_mileftbot` is KMRP's own drawing under the game's
name. The HD icons, portraits and menu art below are their authors' remakes,
bundled with permission.

Since 2026-10-22 the HD Original font's atlases are drawn from the KMRP Original HD
fonts ([fonts/](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/fonts/README.md), in the KOTOR-KMRP Font Converter repository
since 2026-11-08), KMRP's own, Copyright 2026 RaymanGT, licensed under the SIL Open Font
License 1.1 ([fonts/OFL.txt](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/fonts/OFL.txt)); until then they
were rendered from Bank Gothic Medium and Helvetica fitted to the game's letters
(`tools/build_hd_original_fonts.py`, those font files never in the repository), which
no build uses any more.


## Party Portraits

Party and player portrait artwork is **Party Portraits** by **MadDerp**, bundled with
the author's permission and carried inside KMRP's patch module (until 2026-10-04,
installed as part of KMRP's Override payload):

169 `.tga` files, shipped unmodified. The mod also offers the same portraits as
`.tpc` and its ReadMe says to install one format or the other; KMRP ships the TGAs,
matching the rest of the Override payload.

Vendored at `third_party/Included/Party Portraits by MadDerp/`.

## KOTOR 1 HD Icon Pack

Interface icon artwork is the **KOTOR1 HD Icon Pack 1.0** by **JackInTheBox**, bundled
with the author's permission:

The 351 icons in the mod's `Override` folder, **converted at build time**: each
192×192 32-bit `.tga` is downscaled to 160×160 and compressed to a DXT5 `.tpc`,
49.4 MB of TGA becoming 8.6 MB (`compress_bundled_icons` in
`tools/prepare_universal_resources.py`). At the mod's own size the Inventory and
Equipment screens, which draw dozens of icons at once, stalled and flashed when
switched between quickly. The optional `BonusICON` variants the mod also offers are
**not** included.

Since 2026-09-29 the same resample also sizes each picture within its canvas, centred:
to 39/64 of it, the median of the game's own icons, instead of the 0.56 to 0.95 the
pack's pictures span, so every item sits in its slot at the size vanilla's does
(`ICON_PICTURE_SPAN`). Nothing of any picture is cut off.

*Corrected 2026-09-24:* this section said the icons shipped as unmodified `.tga`.
They have been converted since commit `6793e48` (2026-09-14); the installer holds
all 351 as `.tpc` and not one of the pack's TGAs.

Vendored at
`third_party/Included/KOTOR1 HD ICON PACK ver1.0 1.0.0 by JackInTheBox/`.

Both of the above are **not optional**: they are artwork, and they replace none of
KMRP's own files. They also **never displace a player's file on disk**: since
2026-10-04 KMRP writes nothing into `Override`, and the game reads the module's
copies from the module's own folder, ahead of `Override`. Whether a player's
portrait or icon of the same name is then still the one shown has not been
compared; the main menu's layout was, and KMRP's won. (Until 2026-10-04 these
files were installed into `Override`, and one already there that KMRP did not put
there -- K1CP's `ia_class8_004` and `ia_class9_003`, for instance -- was left in
place and kept winning. An earlier version of this paragraph said
`OverrideOperations` backed up whatever they displaced; they displaced nothing.)

## K1 Area Map Fixes

The 250-entry map-note correction table is from **K1 Area Map Fixes** by **Derslok**,
used with the author's permission:

https://deadlystream.com/files/file/3091-k1-area-map-fixes-high-resolution-area-map-map-marker-fix/

Licensed under the **GNU General Public License version 3**. A copy travels with the
data at:

`third_party/Included/K1-Area-Map-Fixes-1.0.0 by derslok/More info/LICENSE`

**Only the data is used.** `note_table.bin` -- 250 entries of four little-endian
floats, each a note's shipped world position and Derslok's hand-measured correction --
is baked into KMRP's `.kmn` section, SHA-256
`880a325d982d74df496b02782faefdd3ae3802efbba030b9fbccc967cc0ccaa5`, unmodified. The
lookup that reads it is KMRP's own, and none of his code, his scaling work or his
patcher is included or derived from. His `TECHNICAL.txt` ships beside the table so the
data's provenance travels with it.

Separately, and predating this: his published research identified the two area-map
tile-size operands and the 440:512 atlas relationship that KMRP's own map scaling is
built on. That is acknowledged in
[`reverse-engineering/area-map-surface.md`](reverse-engineering/area-map-surface.md).

The correction can be turned off under *Advanced Settings*; see
[`docs/third-party-driver-compat.md`](docs/third-party-driver-compat.md) for how the
optional components are installed.

## K1 Modern Driver Compatibility

**K1 Modern Driver Compatibility 2.0.1** (2.0.0 until 2026-10-31, 1.2.0 until 2026-10-19) by
**Synchro** is redistributed inside the Windows and Linux installers, with the author's
permission, and installed unless the user turns it off under *Advanced Settings*.
It is never installed on the European build 514081 (since 2026-12-08 a supported
executable), for which it was not made.

https://codeberg.org/Synchro/kotor-modern-driver-compatibility
https://deadlystream.com/files/file/3048-k1-modern-driver-compatibility-patch

Licensed under the **Mozilla Public License 2.0**. The licence text ships inside the
patcher and a copy is preserved at:

`third_party/Included/k1-modern-driver-compatibility-2.0.1 by Synchro/LICENSE`

Two of the author's 2.0.1 downloads are shipped, unmodified and byte-for-byte identical to
the published release, so they can be hashed against it:

- `k1-modern-driver-compatibility.kpatch`, the KOTOR Patch Manager release, installed
  beside KMRP's patch where it can run (Windows 10 or later, and Linux through Proton);
- `standalone-win7/dinput8.dll` and `standalone-win7/k1-modern-driver-compatibility.asi`,
  the standalone build for Windows 7 and 8, written beside the game there instead.
  `dinput8.dll` is Ultimate ASI Loader; its licence terms and those of everything built
  into it are in `standalone-win7/THIRD-PARTY-NOTICES`.

No KMRP code is derived from K1DC, and none of its code is altered. It does not modify
`swkotor.exe`. (Until 2026-10-31 the installer shipped the 2.0.0 standalone build for
Windows 8 and later, and Windows 7 had no K1DC.)

What it writes, and the check showing it does not collide with anything KMRP writes,
is documented in [`docs/third-party-driver-compat.md`](docs/third-party-driver-compat.md).

## K1 Marked Empty Containers

**K1 Marked Empty Containers 1.0.0** by **Shae Condon (ShaeMyName)** is carried inside
the installer and installed while *Marked Empty Containers* is on under *Advanced
Settings*, the default (since 2026-10-19, issue 43), and never on build 514081. ShaeMyName gave KMRP permission
on Deadly Stream to include it as an optional feature, with credit. It names a
container or a body with nothing left in it "... (empty)" when the player points at it.

https://deadlystream.com/files/file/3006-k1-marked-empty-containers/
https://github.com/LaneDibello/Kotor-Patch-Manager/tree/master/Patches/K1MarkedEmptyContainers

KMRP carries the KOTOR Patch Manager patch, which is part of KOTOR Patch Manager's
repository and so under its **MIT License**, Copyright (c) 2025 Lane Dibello and KotOR
Patch Manager contributors. The licence text ships inside the installer and a copy is
preserved at:

`third_party/Included/K1MarkedEmptyContainers-1.0.0 by ShaeMyName/LICENSE`

`K1MarkedEmptyContainers.kpatch` is the file KOTOR Patch Manager 0.7.1's release ships,
unmodified (2,502 bytes, SHA-256
`8B1FEAA817B8A6DA4B01A54D6C9EA4426CF8D5AB2B797FD10CCD7A31C2F51F09`); its hooks are
those of the patch's source at `third_party/Kotor-Patch-Manager`. KMRP changes nothing
in it: the installer writes its one hook into patch_config.toml as KOTOR Patch Manager
would, and puts the same file in KOTOR Patch Manager's patch folder.

## High FPS Fixes

**High FPS Fixes 1.0.1** by **D3M0** is carried inside the installer and installed
only while *High FPS Fix* is on under *Advanced Settings* (on by itself where the
display runs above 60 Hz, off otherwise; since 2026-10-09), and never on build 514081. It is a KOTOR Patch Manager patch: timing and animation fixes for
play above 60 frames per second.

https://github.com/gnw-d3m0/D3M0s-KPatches
https://github.com/gnw-d3m0/D3M0s-KPatches/releases/tag/HighFpsFixes-1.0.1

Licensed under the **MIT License**, Copyright (c) 2026 D3M0. The licence text ships
inside the installer and a copy is preserved at:

`third_party/Included/HighFpsFixes-1.0.1 by D3M0/LICENSE`

`HighFpsFixes.kpatch` is the release's own file, unmodified (SHA-256
`B02313D83129691BE383E312EA28A13FC97ED586A8DB627C177F28A911AA868D`), so it can be
hashed against the release. KMRP changes nothing in it and derives no code from it:
the installer installs its module and its hooks as KOTOR Patch Manager would, and
puts the same file in KOTOR Patch Manager's patch folder.
`tools/build_bundled_kpatch_config.py` checks at every build that none of its 36 hooks
overlaps a hook of KMRP's two patches or a byte KMRP's engine recipe writes. The author
was not asked before it was bundled: the licence permits it, and the notice above
travels with it.

## KPM – Xbox Controls for KOTOR 1

**KPM – Xbox Controls for KOTOR 1 1.2** by **Saul0097** is the basis of KMRP's
controller support, an Advanced Settings component that is on by default, used
with the author's permission:

https://github.com/scopeking0117-alt/KPM-Xbox-Controls-K1

KMRP builds its patch module (`kmrp-native.dll`, installed as `patches\kmrp.dll`;
until 2026-10-04 `kmrp-controller.module`) from its own sources and Saul0097's source at
commit `78e7eaa3b9554ec0e6732f749424dc916f3a1895`, as modified by KMRP; the
modifications are recorded in `KMRP-CONTROLLER-MODULE.diff` (below). The module
has grown well past the original -- a native joystick path, an XInput/SDL
backend, button prompts, the Controller Layout screen -- but the original's
files are still in it, so the credit and licence below still apply.

How much of it is KMRP's, measured on 2026-09-29 against
`KMRP-CONTROLLER-MODULE.diff`, which reverse-applies cleanly to the tracked sources:

| | Lines | KMRP | Saul0097 |
| --- | --- | --- | --- |
| KMRP's own files (`K1NativeJoystick`, `K1Rumble`, `K1ControllerLayout`, `K1ControllerBackend`, with headers) | 8,143 | 8,143 | 0 |
| The three files that began as his (`K1XboxControls.cpp`, `K1InputDevice.cpp` and `.h`, until 2026-11-01 `vendor/K1XboxControls.cpp`, `vendor/K1XboxControlsXInput.cpp` and `.h`; the table is as measured on 2026-09-29, before 2,811 lines of his keystroke path left them) | 5,420 | 1,843 | 3,577 |
| **All C++** | 13,563 | **9,986 (74%)** | 3,577 (26%) |
| Hooks in `kotor1.hooks.toml` | 44 | **38 (86%)** | 6 |

His remaining code is the movie skipping, the action bar, focus fixes, and the
cursor and device-switch policy. The native joystick path, the backend, the
prompts' runtime, rumble and the Controller Layout screen are KMRP's.

**Licence: MIT**, inherited. The module is a derivative of
`ExpandedKeyboardControl`, a patch inside the KOTOR Patch Manager repository
contributed by **J**, so it is covered by that project's licence --
`Copyright (c) 2025 Lane Dibello and KotOR Patch Manager contributors`, vendored
as `LICENSE-KOTOR-PATCH-MANAGER.txt`. Saul0097 described the derivation himself
and all three authors gave explicit permission to bundle; the exact quotations
are recorded in `NOTICE.txt` beside the binaries.

Credit is due to **Saul0097** (controller module), **J** (the expanded keyboard
patch it builds on) and **Lane Dibello** (KOTOR Patch Manager).

The module is loaded by **KOTOR Patch Manager**'s runtime, by **Lane Dibello and
contributors**, licensed under MIT:

https://github.com/LaneDibello/Kotor-Patch-Manager

**Since 2026-09-29** KMRP's installer builds that runtime itself from the
submodule `third_party/Kotor-Patch-Manager` (commit `71ac5fa` of FTD's fork
`FTD516/Kotor-Patch-Manager`, branch `widescreen-patch`, whose runtime sources
are those of the commit it was first built from, `17fd051` of
`RayesDiyab/Kotor-Patch-Manager`, branch `kmrp-engine-fixes`) with
`src/kpm-runtime/build.cmd`, and installs two
of its binaries: `KotorPatcher.dll`, compiled unmodified from `src/KotorPatcher` but statically
linked, and KPM's `binkw32.dll` proxy, KProxy, compiled unmodified from
`src/KProxy` ([src/kpm-runtime/README.md](src/kpm-runtime/README.md) has the hashes).
Beside them it installs the submodule's own `LICENSE` as
`kmrp-kotor-patch-manager-LICENSE.txt`; its text is identical to the copy
vendored with Saul0097's package (compared 2026-09-29). Since 2026-10-20 that copy
is `KMRP\kotor-patch-manager-LICENSE.txt`, in the folder KMRP keeps its own files in
inside the game folder; an install moves an earlier one there. The runtime is laid out
as KPM's own proxy deployment lays out a game folder, which is KPM's design.

**Until 2026-09-29** it was a statically linked build of KOTOR Patch Manager at
commit `7d53e52f55622a48ab97001c2680fd9fb59c8f98`, shipped as
`kmrp-controller-runtime.asi` from Saul0097's package and loaded by K1DC's ASI
loader. The paragraphs below describe that build and are kept as its record.

The MIT text, source revisions, the runtime binary and its hash, KMRP's
self-module-name patch to the runtime (`KMRP-RUNTIME-PATCH.diff`) and KMRP's
changes to the controller source (`KMRP-CONTROLLER-MODULE.diff`) are preserved
under `third_party/Included/KPM-Xbox-Controls-K1-1.2 by Saul0097/`, whose
`NOTICE.txt` gives the hashes of the runtime and module the installer ships. The
exact runtime design and test boundary are documented in
[`docs/controller-support.md`](docs/controller-support.md).

**The installer carries the MIT text since 2026-09-25.** It embeds
`LICENSE-KOTOR-PATCH-MANAGER.txt` as `Kmrp.controller.kpmlicense` and installs it
beside the game as `kmrp-kotor-patch-manager-LICENSE.txt` (the resource is
`Kmrp.engine.license` since 2026-09-29; the file is `KMRP\kotor-patch-manager-LICENSE.txt`
since 2026-10-20). The copy covers the runtime, the module and
the three memory-safety patches below. `KMRP.kpatch` carries the same text, and
SDL's, in its `licenses` folder (2026-10-04), so the patch file is complete where
it travels without the installer. `Test-ControllerSupport.ps1` checked that the
installed file is byte-identical to the vendored one and that Restore removes it,
until that test was removed with the four-patch layout on 2026-10-04.
Until then, "Permission is hereby granted" occurred nowhere in the installer
(`ECA3DE4B…`, 2026-09-24), although the installer shipped both the runtime and
the module. The phrase occurs once in `7933…`.

## KOTOR Patch Manager — the KPM edition

Since 2026-10-04 KMRP ships as one `.kpatch` file for KOTOR Patch Manager,
`KMRP.kpatch` ([docs/kpm-edition.md](docs/kpm-edition.md)), and KMRP's own
installer installs that same patch on the runtime above. It carries KMRP's module
(the MIT-covered code described above is part of it) and hook tables KMRP wrote; it
does not carry KPM's runtime, which the player's own KPM supplies. (From 2026-09-28
it was four files, three with the module and KMRP Map Notes a manifest only.) The
patch carries the same copies of KPM's three memory-safety fixes the standalone ships
(next section), and on the editable 1.03 executable the one-bit large-address
flag, so it declares
conflicts with KPM's `4gb-patch`, `texture-bucket-safety`, `grass-memory-safety`
and `save_mem_leak` instead of requiring them: two of those do not support
Steam's executable, which KMRP does. A `KPM patches` folder the installer
writes carries `LICENSE-KOTOR-PATCH-MANAGER.txt` beside the `.kpatch` file. KPM's formats and
rules were read from its source at release 0.7.1.

## KOTOR Patch Manager — three memory-safety patches

Three patches from the **KOTOR Patch Manager** repository, commit
`7d53e52f55622a48ab97001c2680fd9fb59c8f98`, are installed through KMRP's own
hook table. Their replacement bytes are **copied verbatim rather than
re-derived**, so the behaviour is the one reviewed in that project.

https://github.com/LaneDibello/Kotor-Patch-Manager

| KPM patch id | author | what KMRP installs |
| --- | --- | --- |
| `texture-bucket-safety` | **VexFlint** | two `replace` patches, at `0x0041FEB5` and `0x0046BE64` |
| `grass-memory-safety` | **VexFlint** | two `replace` patches, at `0x004A847C` and `0x004A8380` |
| `save_mem_leak` | **Lane Dibello** | one detour at `0x005DDE32`, into KMRP's own `NativeFreeSaveBufferK1` |

Licensed under **MIT**, `Copyright (c) 2025 Lane Dibello and KotOR Patch Manager
contributors`, the same licence already vendored for the controller module as
`LICENSE-KOTOR-PATCH-MANAGER.txt`.

Only the save-game fix carries KMRP code: the detour calls a handler in
KMRP's module that frees the abandoned buffer, because KMRP's hook
table reaches an exported function more cleanly than it reaches a code cave.
The analysis of *which* buffer leaks is KPM's.

`swkotor.exe` is not modified by any of the five: they are entries in
`patch_config.toml`, written at runtime like every other KMRP hook. None of the
five overlaps any of the 742 byte positions KMRP's installer writes at any of its
48 resolutions, and each finds its expected original bytes in every one of those
outputs -- checked 2026-09-24 against the installer's own `--apply` output. (The
first check used gold's delta, then 702 bytes; gold alone misses the 21 bytes
the installer writes over values gold leaves vanilla.)

Background on the texture-bucket pair, including the measured
`maxTexID` values from play, is in
[`reverse-engineering/experiments/texture-bucket-overrun.md`](reverse-engineering/experiments/texture-bucket-overrun.md).

## KOTOR Patch Manager and the K1 Widescreen Patch — macOS

The macOS package (`macos/`) installs pieces of the **KOTOR Patch Manager** repository into
the game's `Contents/MacOS`:

- **KotorPatcher**, KPM's runtime, by **Lane Dibello** and the KPM contributors,
  built from `src/KotorPatcher`;
- **K1WidescreenPatch** by **FTD and RaymanGT**, compiled from
  `Patches/K1WidescreenPatch`;
- **K1StrayBugFixes** by **RaymanGT and FTD**, compiled from `Patches/K1StrayBugFixes`:
  KMRP's engine fixes that hold at any resolution, split out of the widescreen patch by FTD
  on 2026-09-30.

The two patches are not installed as patches of their own: since 2026-09-30 they are compiled
into KMRP's one patch, `kmrp.dylib` (`macos/tools/make_kmrp_patch.py`), with KMRP's code, and
that patch as a whole is distributed under KMRP's GPL-3.0 with their MIT notice kept. All three
pieces are built from https://github.com/RayesDiyab/Kotor-Patch-Manager, branch `kmrp`:
FTD's fork https://github.com/FTD516/Kotor-Patch-Manager, branch `widescreen-patch`
(commit `074972b`), where KMRP's fixes were merged on 2026-09-29
(https://github.com/FTD516/Kotor-Patch-Manager/pull/1), with the two patches' duplicated
hooks declared once. Until 2026-09-30, FTD's branch itself (commit `71ac5fa`). Licensed under **MIT**,
`Copyright (c) 2025 Lane Dibello and KotOR Patch Manager contributors`; the
package carries the licence as `licenses/KotOR-Patch-Manager-LICENSE.txt`.

The package also installs **kmrp-controller**, KMRP's controller module ported to the
Aspyr build (`macos/patches/kmrp-controller`), with SDL3 (above). Its code is written for
the Mac executable, but it follows the Windows module's design, including the parts that
began as **Saul0097**'s *KPM – Xbox Controls for KOTOR 1* (the movie skipping, the action
bar, focus fixes, and the cursor and device-switch policy; see that section), so his credit
and the MIT licence above apply to it as well. Its button art is Xelu's (below).

## NVIDIA NvAPI — interface identifiers

The patcher's NVIDIA present-method step talks to the driver's own
`nvapi64.dll` / `nvapi.dll`, loaded from System32 at run time. **No NVIDIA code
or library is redistributed or linked.** What KMRP takes from NVIDIA's public
NvAPI headers is interface data: sixteen function identifiers passed to
`nvapi_QueryInterface`, the setting id `OGL_CPL_PREFER_DXPRESENT` (`0x20D690F8`)
and its values, the status codes it checks, and the layouts of `NVDRS_SETTING`,
`NVDRS_APPLICATION` and `NVDRS_PROFILE`, marshalled by explicit offset.

https://github.com/NVIDIA/nvapi (`nvapi_interface.h`, `NvApiDriverSettings.h`,
`nvapi_lite_common.h`; the repository's libraries are MIT-licensed,
`Copyright (c) 2024 NVIDIA CORPORATION & AFFILIATES`).

The layouts were cross-checked against **NVIDIA Profile Inspector** (Orbmu2k,
MIT), https://github.com/Orbmu2k/nvidiaProfileInspector — read, not copied: KMRP
uses NVIDIA's documented entry points throughout, where Profile Inspector
prefers undocumented ones for getting and setting a value. See
[`docs/nvidia-present-method.md`](docs/nvidia-present-method.md).

## Xelu's Free Controller & Key Prompts

Controller button artwork for the optional controller component. **CC0 1.0
Universal (public domain)** -- no permission was required and none was sought.

    Author:  Nicolae "Xelu" Berbece
    Source:  https://thoseawesomeguys.com/prompts
    Mirror:  https://github.com/DJLink/Xelu_Free_Controller-Key_Prompts
    Vendored at: third_party/Included/Xelu_Free_Controller&Key_Prompts/

The author's own terms, kept verbatim in `Readme.txt` in that folder: "You can
use all these assets in any project you want to (be it commercial or not). All of
the assets are in the public domain under Creative Commons 0 (CC0)."

Four of the pack's sets are used, one per controller family the module can
detect, sixteen actions each (A, B, X, Y, LB, RB, LT, RT, Start, Back, the four
D-pad directions, L3, R3) -- from `Xbox/` (the 360 set, with the Series X art for
R3), `PS5/`, `Switch/` and `Steam Deck/` -- plus KMRP's own swap-tabs
art, one per family since 2026-09-24: `Xbox/Swap_tabs_360.png.png` (the doubled
extension is its real name), `PS5/Swap_tabs_PS5.png`, `Switch/Swap_tabs_Switch.png`
and `Steam Deck/Swap_tabs_SteamDeck.png`. They are source art, not shipped as files.

Since 2026-10-27 (issue 68) the badges are not resized from these pictures but drawn from
outlines: `tools/build_controller_glyph_vectors.py` reads the pack's `Vector Source.fla`
(CC0, the same author and terms; kept out of git with the pack's other extras) and writes
the outlines and colours of every picture to `assets/controller-glyphs/glyphs.json`, which
the build and the installers draw at each button's size. Eight pictures the vector file
lacks or draws differently (`360_RT_ALT`, `PS5_R2_Light`, `Switch_LB`/`RB`, `360_LB`/`RB`,
`PS5_L1`/`R1`) and the swap-tabs arrows are redrawn from the PNGs as lines and arcs. The
Steam Deck's letters are text in the vector file, in Raleway ExtraBold (see Fonts); its
shoulder digits are set there in Cocogoose Pro, a commercial face KMRP does not use, so the
PS5 pictures' own digit outlines stand in for them.

The Controller Layout screen also uses each family's whole-stick and D-pad art
(`*_Left_Stick.png`, `*_Right_Stick.png`, `*_Dpad.png`) and the pack's two
unlabelled controller diagrams, `Xbox/XboxSeriesX_Diagram_Simple.png` and
`PS5/PS5_Diagram_Simple.png`. `tools/build_controller_layout.py` tints the
diagram, composites the family's own face-button glyphs onto it and bakes the
leader lines into one texture per family. Switch and Steam Deck have no diagram
in the pack, so they are drawn on the Xbox silhouette.

**Only those four families are kept in the repository** (2026-09-24), with
`Readme.txt` for the terms. The pack's `Others/` folder -- PS3, PS4, PS Vita,
PS Move, Wii, Wii U, Xbox One, Ouya, Stadia, Luna, VR and gesture sets -- was
removed, since KMRP supports none of those controllers and no tool read it; the
pack's keyboard export zip and Flash source stay out of git by `.gitignore`.

*Corrected 2026-09-19:* this section used to say ten files were redistributed,
all from the Xbox 360 set, vendored at `third_party/Included/Xelu-Free-Controller-Prompts-CC0/`
with the terms in `UPSTREAM-README.txt` and `LICENSE-CC0.txt`. None of that was
still true: the whole pack is vendored at the path above with its terms in
`Readme.txt`, and the Xbox set had already grown to its sixteen actions before
the other three families were added.

**The Xbox 360 set is used deliberately.** The pack's Series X and Xbox One sets
draw a grey disc with a coloured letter, which loses most of its contrast at
badge size against KOTOR's dark blue panels. The 360 set is a solid coloured
disc, which also matches how the original Xbox build of KOTOR drew its prompts.

**Microsoft's official Xbox glyphs are deliberately NOT used.** They are
trademarked and licensed for Xbox-licensed titles; this repository is public and
GPL-3.0, so redistributing them would not be permissible. Any future replacement
artwork must be CC0 or compatibly licensed for redistribution.

## KOTOR High Resolution Menus

KMRP's 3440x1440 reference layouts, the rules Live Adaptive Layout measures from them and from
upstream's sets, and the HUD's layout files the module carries are derived from **KOTOR High
Resolution Menus 1.5** by ndix UR. Since 2026-10-30 KMRP ships no menu screen's layout; the
module lays each out at run time from the game's own file or a mod's:

https://deadlystream.com/files/file/1159-kotor-high-resolution-menus/

The upstream package includes the GNU General Public License version 3. A copy is preserved at:

`third_party/Included/kotor-high-resolution-menus-1.5/LICENSE.txt`

The original archive and generation scripts are retained in the project so the derived layouts and rules can be reproduced and audited.

## HD menus and UI assets

The shared interface artwork originates from and/or is derived from **HD Menus and UI
Assets** by **JackInTheBox**:

https://deadlystream.com/files/file/1457-hd-menus-and-ui-assets/

It came to KMRP through the maintainer's own earlier mod, which used the same set
(credited to its author here, not to that mod; until 2026-10-27 this section and the README
named the earlier mod as the source and not JackInTheBox):

https://deadlystream.com/files/file/2288-kotor-3440x1440-enhanced-hudui-and-menus/

Keep these credits with any public release. Confirm any additional redistribution conditions with the original asset authors before publishing outside the existing agreed project scope.

## Fonts

**No font file is redistributed by the KMRP installer.** (The KMRP Font Converter, a
separate download, carries two of KMRP's own OFL fonts: see its section below. Until
2026-11-08 this line said no font file was redistributed at all.) The patcher embeds only rendered TGA glyph
atlases (KMRP Original HD's are drawn from KMRP's own OFL fonts, in the KOTOR-KMRP Font
Converter repository).
Until 2026-12-06 `assets/fonts/` held build-time inputs that stayed on the build machine
(the two faces below and KMRP's trace of the game's font, `KOTOR_UI_Open.ttf`). Verified by inspecting every embedded archive —
there is no `.ttf` or `.otf` anywhere in the shipped executable. Re-checked
2026-09-24 on the installer (`ECA3DE4B…`): none of its 49 embedded archives
holds a font file, and the raw installer contains neither OpenType table tag
(`OTTO`, `glyf`).

### Arimo and Old Republic: the old HD font, not used since 1.6

The old HD font, KMRP's HD style until 2026-10-18 and shipped until 2026-10-31, was baked
from two faces: **Arimo** (Apache License 2.0, by Steve Matteson / Google Fonts) for
`fnt_d16x16b`, `fnt_d16x16` and `fnt_d10x10b`, and **Old Republic** by **Trollax Kinora**
(dafont, marked "free for personal use") for the other fifteen. The Old Republic author's
note calls it a reproduction of the game's font made from screens of the game, and says
it will never be released as anything other than for personal use; the decision on record
was to ship its rendered atlases with the patcher and remove them if Lucasfilm objected.
That question is closed: no KMRP release since 1.6 carries an atlas of that font, and its
faces, atlases and tools were deleted from the repository on 2026-12-06. They remain in git
history (before that day), and `reverse-engineering/font-atlases.md` keeps the reasoning.

### Aurebesh — lettering on the Controller Layout screen's edge art

**Aurebesh** by SilvinoR, SIL Open Font License 1.1, Reserved Font Name
AUREBESH. The no-ligature build, `AurebeshNL.ttf` (sha256
`fab46594e5811925ea4f966e29911b9deb5d307141504db8c63e6fd50b4b56f2`, upstream
commit `1aeb227950f2555923485fb586534cbba8c4a979`), is kept with its licence at
`third_party/aurebesh-font/`. It is a build-time input only:
`tools/controller_layout_backdrop.py` renders labels with it into the
`kmrlyt*.tga` textures, and the font itself is not shipped or modified.

https://github.com/silvinor/font-aurebesh

Its 26 letters were checked against the canonical chart on Wikimedia Commons
(`Star-Wars-aurek-besh-alphabet-chart.svg`) before use.

### Raleway ExtraBold: the Steam Deck's button letters

**Raleway** by Matt McInerney, Pablo Impallari and Rodrigo Fuenzalida, SIL Open Font
License 1.1, as Google Fonts publishes it (the variable font, its wght 800 instance). Kept
with its licence at `third_party/Fonts/Raleway/`. A build-time input only, like the rest:
`tools/build_controller_glyph_vectors.py` turns the letters A, B, X and Y and the Deck's
shoulder labels into outlines in `assets/controller-glyphs/glyphs.json` (2026-10-27,
issue 68), because Xelu's vector source sets them in Raleway. The font is not shipped.

https://fonts.google.com/specimen/Raleway

### Evaluated and not shipped

Chakra Petch (SIL OFL), Montserrat (SIL OFL), Rajdhani, Exo 2, Nimbus Sans L
(GPL, URW), Syncopate (Apache). Retained only as build-machine references.
ITC Blair was considered but is a commercial Monotype/ITC face; it was neither
obtained nor used.


## KMRP Font Converter

A separate download, in its own repository since 2026-11-08 ([KOTOR-KMRP Font Converter](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter),
`font-converter/`; GPL-3.0-or-later like KMRP). It carries KMRP
Original HD Menu and Descriptions as TrueType for its window's text: KMRP's own fonts,
Copyright (c) 2026 RaymanGT, SIL OFL 1.1, no Reserved Font Name (`fonts/OFL.txt`, shipped
in its zip). Its example pictures are drawn in the same fonts; its KMRP and KOTOR logos are
KMRP's sigil with letters drawn in Georgia (a picture, not the font). Game and company names
in its example lines are their owners' trademarks. Its own list is
`font-converter/release/THIRD-PARTY-NOTICES.txt`. Until 2026-11-08 it also carried GitHub's
Octicons mark (MIT) and Deadly Stream's icon on a start pop-up, both removed with the
pop-up.

## KotorUniResPatch (KPM), J0-o

`https://github.com/J0-o/KotorUniResPatch`. No licence file is published in the
repository (checked 2026-09-02, `LICENSE` returns 404).

No code is copied from it. Its `Scaled Map + Minimap` module independently
identified `0x00459920` as the HUD minimap's image-draw normaliser, and named the
surrounding functions; reading it confirmed our own disassembly and, more
usefully, showed that the function is shared with other draws and must be gated
before it is altered. Our `tools/build_minimap_zoom_fix.py` is an independent
implementation: a hand-written x86 stub gated on viewport geometry and source
size, where KPM uses a DLL with detours and a flag set around the draw. The
arithmetic differs too — KPM scales by an integer `round(height/600)` and sets
the viewport to match, whereas ours derives the factor from the viewport the GUI
actually produced.

## SDL3

The optional controller component ships unmodified **SDL 3.4.22, Windows x86**
from the [official SDL release](https://github.com/libsdl-org/SDL/releases/tag/release-3.4.22)
(3.4.16 until 2026-12-09).
Since 2026-10-04 it is carried inside KMRP's patch module, which unpacks it to
its own temporary folder as `kmrp-sdl3.dll` and loads it from there; nothing named
SDL is installed beside the game. The original zlib licence travels in
`KMRP.kpatch` as `licenses/SDL3-LICENSE.txt`. (Before that it was installed beside
the game as `kmrp-sdl3.dll`, with the licence as `kmrp-sdl3-LICENSE.txt`, under
that name to avoid taking ownership of another mod's `SDL3.dll`.) The build downloads a SHA-256-pinned SDK under ignored
`build/deps`; see [the backend reference](docs/controller-sdl-backend.md).

The macOS package ships the same release's macOS library (`SDL3.framework` from the
official `SDL3-3.4.22.dmg` since 2026-12-09, `SDL3-3.4.16.dmg` before, SHA-256-pinned by `macos/build.sh`) as
`engine/kmrp-sdl3.dylib`, installed beside the game in `Contents/MacOS` (in
`Contents/MacOS/patches` beside the controller module until 2026-10-01). Its code is unchanged; its ad-hoc signature is redone,
because the release's seals the framework's `Info.plist`, which the bare library
does not carry. The licence is shipped as `licenses/SDL3-LICENSE.txt`.

Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.

## OpenAL Soft

Since 1.6.1 the Windows and Linux installers ship unmodified **OpenAL Soft 1.25.2, Win32**
(`bin/Win32/soft_oal.dll`) from the
[official release](https://github.com/kcat/openal-soft/releases/tag/1.25.2)
(`openal-soft-1.25.2-bin.zip`, SHA-256
`67A0C4B800BD860C93C04F38CAF8CBE4875F9C84700AC430EFC451F70E265434`), so the game's EAX
room sound works on any sound device ([issue 117](docs/eax-openal-soft.md)). It is
installed as `KMRP\soft_oal.dll`, with its licence as `KMRP\openal-soft-LICENSE.txt`,
whether the patch is installed with KMRP's own engine or with Kotor Patch Manager;
an existing `soft_oal.dll` there that KMRP did not write is kept. KMRP's module loads
it at run time and does not link against it, so a player may replace it with any
other build of OpenAL Soft. The build downloads the archive under ignored `build/deps`
and checks its hash (`tools/prepare_openal.ps1`).

OpenAL Soft is free software under the **GNU Library General Public License,
version 2**. Its source for this build is attached to each KMRP release that carries
the library, as `openal-soft-1.25.2-source.tar.gz` (the upstream
[1.25.2 tag](https://github.com/kcat/openal-soft/tree/1.25.2) as an archive), so it
is offered from the same place as the binary (LGPL version 2, section 4). The licence text is
installed with the library, under a header naming the file it covers, its build and that
source. The library contains a modified PFFFT, copyright (c)
2023 Christopher Robinson, (c) 2013 Julien Pommier and (c) 2004 the University
Corporation for Atmospheric Research, under a BSD-style licence whose full text,
conditions and disclaimer follow the LGPL in the same installed licence file.

## LZMA SDK

KMRP's Windows module reads its art pack, `kmrp-assets.pack`, with the LZMA decoder of
the **LZMA SDK 26.04** by Igor Pavlov, from the
[official SDK](https://www.7-zip.org/sdk.html) (`lzma2604.7z`, SHA-256
`bd98058d0e12c5da970dd4e5e1d8fa24f2d704914d96e69c28f92ed45421a439`), since 2026-10-19.
Five of its files are in `third_party/lzma-sdk`, unchanged (`LzmaDec.c`, `LzmaDec.h`,
`7zTypes.h`, `Precomp.h`, `Compiler.h`; their SHA-256s are in that folder's README), and
are compiled into the module. The pack itself is written at build time by Python's
`lzma` module.

The LZMA SDK is in the public domain. From its `DOC/lzma-sdk.txt`: "LZMA SDK is
written and placed in the public domain by Igor Pavlov." Anyone may copy, change,
publish, use, compile, sell or distribute it, in source or compiled form, for any
purpose; no licence text needs to travel with it.

## Flag of Saudi Arabia (press kit)

The 1.6.1 press kit's languages page shows Arabic with the flag of Saudi Arabia, rendered
from `assets/branding/flags/saudi-arabia.svg`: Wikimedia Commons'
[File:Flag_of_Saudi_Arabia.svg](https://commons.wikimedia.org/wiki/File:Flag_of_Saudi_Arabia.svg),
900 x 600, 28,593 bytes, SHA-1 `6dd7dc77fe79e821a28d8322afce4c1b68f2e6bb` as Commons lists
it, downloaded unchanged on 2026-12-09. The design is the Shura Council's; Commons marks the
file public domain. It is used only for the press kit, not shipped in any installer.
