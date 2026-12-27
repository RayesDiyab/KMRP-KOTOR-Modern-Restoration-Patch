# macOS resolution acceptance and Windows port audit

This reference follows [the documentation standard](../docs/documentation-standard.md).
Audit date: 2026-10-02. Source comparison, guarded generated-byte checks, a live
mode enumeration, and the user's resolution-popup check are distinguished below.

**This is a record of 2026-10-02, not the present build.** What has changed since
(`macos/README.md` has the present state):

| Statement below | Since |
| --- | --- |
| `kmrp_layout.cpp` writes the configured W/H into the first accepted pair (`0x10026f1f2`, `0x10026f1ff`) | 2026-10-04: not written. `KmrpResolutionKnown`, a detour at `0x10026f1ee` (`macos/patches/kmrp-assets/resolution.cpp`), decides, and those bytes are inside it. Since 2026-10-08 it accepts a size when KMRP has menus for it and the display reports a mode of it |
| "resources are installed for a selected size: exposing other native modes does not regenerate their GUI assets on the fly" | 2026-10-04: KMRP's module carries every size's set and lays the menus out again when the resolution is changed in the game (`macos/README.md`, "The resolution chosen in the game") |
| The rows mapped to `resolution_sizes.cpp`, `listbox_padding.cpp`, `area_map.cpp`, `popup_fit.cpp`, `granted_popup.cpp`, `dialogue_replies.cpp` | 2026-10-04: those sites are written by FTD's Widescreen Patch in its `.gui` mode; `kmrp-layout` keeps the code and does not write them beside it (`macos/README.md`, section 4) |
| The texture-bucket and grass hooks as KMRP's | they are FTD's Stray Bug Fixes' in the shipped patches; KMRP's identical declarations are left out of its patch |
| "combined package 84 hooks and minimal package 63"; `validate PATH_TO/kmrp.kpatch` | four patches of 16, 45, 24 and 24 hooks in the package of 2026-10-08; KMRP's file is `KMRP-macOS.kpatch` |

## The desktop mode on macOS

**Correction, 2026-12-27.** The whitelist check alone only helps sizes already in
Aspyr's list. On a 32:9 display running at 5120×1440 and 60 Hz, the game's active
KMRP 1.6.1 layout and saved size were both 3840×1080. CoreGraphics gave three
different answers on that same main display.

| Query | Result |
| --- | --- |
| `CGDisplayCopyDisplayMode` | 5120×1440 in both points and pixels |
| `CGDisplayCopyAllDisplayModes` with no options | 36 modes, at most 3840×1080 |
| Same query with `kCGDisplayShowDuplicateLowResolutionModes` | 84 modes, 5120×1440 only as the pixels of 2560×720 |

With one pixel per point, Aspyr creates no Retina twins. The extra pixel size
therefore passed KMRP's display check but was missing from the game's choices.
Replacing Aspyr's 1344×756 preset with 5120×1440 in a local test gave a
5120×1440 gameplay window and active KMRP layout. That loses a preset and
works for one size. The change here keeps all three presets and adds the desktop
to Aspyr's existing set.

**What stayed unchanged.** The first revision also queried the active mode
in `DisplayOffers`. With a temporary `swkotor.ini` on the same display, the
original and revised checks both accepted 5120×1440, 3840×1080 and 2560×720
and rejected 1344×756 and 12345×6789. The expanded mode list already supplied
the missing size in pixels. We removed the extra query and left validation of
saved sizes and menu choices unchanged.

Disassembled from the clean Steam Mac 1.4.0 `KOTOR_Exe`, 6,333,424 bytes, SHA-256
`c1fcb8d37c702849882a17751c63ee0af7c2b9cbbc3b31b98a5f0edbc27c6d71`.
These are preferred virtual addresses (FILE = VA − `0x100000000`).

| VA | FILE | Size | Original | Change |
| --- | --- | --- | --- | --- |
| `0x10001df0d` | `0x1df0d` | 7 bytes | `c7 45 b0 00 04 00 00` | Detour to `KmrpAddDesktopMode`, then replay the write of 1024 |

The one hook runs after the first extra size, before Aspyr filters the set
against the desktop bounds and adds the pixel twins. The three pointers survive
the call in callee-saved registers.

```asm
10001de34  lea r14, [rbp-0x98]    ; set of candidate modes
10001def7  lea rbx, [rbp-0xb8]    ; SDL desktop format, width, height, refresh
10001df01  lea r13, [rbp-0x30]    ; display index
10001df08  call 0x10001e8e8       ; insert 1280x720, keeping unique entries
10001df0d  mov dword ptr [rbp-0x50], 1024
```

**Play test, 2026-12-27.** An earlier note covered only the single-size
experiment. We then ran Steam Mac 1.4.0 with the general hook from `ad04974`,
all three presets intact and 5120×1440 already saved. KotorPatcher logged both
`KmrpAddDesktopMode` and `KmrpResolutionKnown`. KMRP laid out 73 screens at
5120×1440. The game window measured 5120×1440 in play and at an in-game
computer terminal. The subsequent cleanup produced identical machine code
for the desktop hook and the same 48 hook declarations. We checked that build
offline. The Mac App Store edition and physical Retina hardware remain untested.

**How to verify.** On macOS or Linux with Python 3.11+ and a C++17 compiler, run
`python3 testing/run_regression.py --only Test-MacDesktopMode`. It checks the
detour, register order and original bytes, then calls the exported handler
with a stand-in that records each insertion. Aspyr owns deduplication and
the later Retina pass. To check the remaining in-game steps, start at a lower
resolution, look for one desktop entry under Options → Graphics → Screen
Resolution, select it and restart to verify that the selection persists.

## Confirmed missing port and repair

Windows `ResolutionPatch.Apply` writes the selected width/height into the first
`IsKnownResolution` pair at VA `0x005F0C65` / `0x005F0C6F` (FILE = VA - 0x400000).
Mac K4 sets the render target and K9 supplies Retina twins, but neither updates
the separate GUI whitelist. The original Mac function accepts only 800x600,
1024x768, 1280x960, 1280x1024 and 1600x1200. The resolution popup calls it via
`0x10028c852` from both its refresh-rate branches, at `0x1002cd1c4` and
`0x1002cd320`. One shared pair therefore covers both branches.

Mac build: Aspyr 1.4.0, clean SHA-256
`c1fcb8d37c702849882a17751c63ee0af7c2b9cbbc3b31b98a5f0edbc27c6d71`.
Diagnostic executable: 6,324,304 bytes, SHA-256
`5294ae4f8390dcee54473028a69546128a6d4c2308bd355a18b55692d6748e48`.
These Mac original-text sites use preferred VA, FILE = VA - 0x100000000.
No executable on disk is changed by the new runtime group.

| Mac VA | FILE | Guard, 6 bytes | Replacement | Windows counterpart |
| --- | --- | --- | --- | --- |
| `0x10026f1f2` | `0x26f1f2` | `81 fe 20 03 00 00`, cmp esi,800 | cmp esi,W | immediate `0x005F0C65` |
| `0x10026f1ff` | `0x26f1ff` | `81 fa 58 02 00 00`, cmp edx,600 | cmp edx,H | immediate `0x005F0C6F` |

`kmrp_layout.cpp` puts these in one guarded group, using the same configured
W/H as the GUI layout. It replaces the first accepted pair just as Windows does;
the remaining native accepted sizes, OS enumeration, mode indices and refresh
rates are untouched. A conflict in either expected instruction skips the group.

| Configured size | Width comparison immediate | Height comparison immediate |
| --- | ---: | ---: |
| 800x600 | 800 | 600 |
| 1920x1200 | 1920 | 1200 |
| 3024x1964 | 3024 | 1964 |
| 3840x2160 | 3840 | 2160 |

The read-only live enumeration found 26 mode records in the vector at global
`0x1006780c0` (24-byte records, width +0, height +4, refresh +8, HiDPI byte +20).
Index 13 was already **1920x1200, 120 Hz, HiDPI=1**. After the patch the actual
whitelist returned 1 for this size. The user then confirmed it appears in Graphics.
This establishes enumeration and visibility; applying every alternate mode is
not play-tested. No synthetic mode or renamed 1024x768 row was needed.

**Correction:** the previous parity tracker grouped the rendering pair and menu
acceptance pair under a single completed row. That claim missed this function.
The earlier hypothesis that an absent OS mode might prevent this size is rejected
for this MacBook's measured 1920x1200 mode; it remains possible on other displays.

## Scope of the broader comparison

The table below inventories every guarded run from the current Windows source
recipe (`tools/build_windows_engine.py:assemble().runs()`), including its
installer-only fields. Each run is mapped to its Mac implementation or a documented
platform difference. A source counterpart is not proof of equivalent gameplay.
The 11 injected Windows pages are covered by the same functional groups: map,
letterbox, fonts/rows, wrap, stack, gutter, newline, zoom, fog, notes and movies.

The Mac layout regression checks 55 generated sites at 76 sizes, their original
bytes against the clean Mach-O, their lengths, widescreen-hook overlaps, scaling
values and relevant generated instruction sequences. It now checks both menu
acceptance instructions against each configured W/H. Navigation regressions cover
the separate shared graph/list repair and 87 effective GUI resources (67 menus).
These tests do not certify every specialized native panel handler or runtime state.

| Windows VA | Guard bytes | Mac counterpart / disposition |
| --- | ---: | --- |
| `0x00403D6C` | 4 | Aspyr native movie path; existing platform-specific behavior, not retested here |
| `0x00403D78` | 4 | Aspyr native movie path; existing platform-specific behavior, not retested here |
| `0x004057AC` | 7 | Aspyr native movie path; existing platform-specific behavior, not retested here |
| `0x0040AA65` | 4 | Widescreen K4: target video mode |
| `0x0040AA85` | 4 | Widescreen K4: target video mode |
| `0x0040B6C7` | 4 | Widescreen UseGuiFileLayouts: full-screen recentring |
| `0x0040B6DA` | 4 | Widescreen UseGuiFileLayouts: full-screen recentring |
| `0x0040BA6C` | 4 | Widescreen UseGuiFileLayouts: full-screen recentring |
| `0x0040BA83` | 4 | Widescreen UseGuiFileLayouts: full-screen recentring |
| `0x00415E0D` | 5 | Stray K3: leading-newline trim |
| `0x00417992` | 10 | resolution_sizes.cpp: text-list row scale |
| `0x0041A2F2` | 15 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B1C4` | 1 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B26B` | 1 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B339` | 1 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B3AE` | 1 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B46D` | 12 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B48C` | 5 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B507` | 2 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B52E` | 1 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0041B553` | 1 | listbox_padding.cpp: gutter, item and scrollbar geometry |
| `0x0045992A` | 26 | Widescreen K8: minimap zoom/fog |
| `0x0045A3B7` | 6 | Stray K1: short-string guards and wrap progress |
| `0x0045A3DC` | 6 | Stray K1: short-string guards and wrap progress |
| `0x0045A5E0` | 16 | Stray K1: short-string guards and wrap progress |
| `0x0045A850` | 7 | Runtime font scaling disabled with UseGuiFileLayouts; baked atlases |
| `0x004A1770` | 13 | Runtime font scaling disabled with UseGuiFileLayouts; baked atlases |
| `0x005F0C65` | 4 | New guarded layout group: resolution menu acceptance |
| `0x005F0C6F` | 4 | New guarded layout group: resolution menu acceptance |
| `0x005F5B3B` | 12 | Aspyr native movie path; existing platform-specific behavior, not retested here |
| `0x0062540D` | 4 | resolution_sizes.cpp / popup_fit.cpp: popup caps and icon sizes |
| `0x006256DC` | 11 | resolution_sizes.cpp / popup_fit.cpp: popup caps and icon sizes |
| `0x006256F6` | 4 | resolution_sizes.cpp / popup_fit.cpp: popup caps and icon sizes |
| `0x00625759` | 4 | resolution_sizes.cpp / popup_fit.cpp: popup caps and icon sizes |
| `0x00626F95` | 4 | resolution_sizes.cpp / popup_fit.cpp: popup caps and icon sizes |
| `0x0062B39B` | 5 | Not needed for Mac map-only rect constants; HUD has separate construction |
| `0x0068AC9F` | 5 | kmrp-map-notes: corrected note coordinates |
| `0x0068C4E3` | 4 | Widescreen UseGuiFileLayouts: KMRP HUD resource selector |
| `0x0068C4F4` | 8 | Widescreen UseGuiFileLayouts: KMRP HUD resource selector |
| `0x006928B3` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x006928C3` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x0069405B` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x006940DC` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x006944A8` | 6 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x006944C4` | 6 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x006946F4` | 5 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x0069471A` | 13 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00694763` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00694777` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00694A13` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00694A39` | 5 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00694A53` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00694AAC` | 5 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00694AC4` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00694AD0` | 5 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x0069505C` | 12 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00695082` | 12 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x006A74D2` | 48 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |
| `0x006A7560` | 50 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |
| `0x006A7943` | 41 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |
| `0x006A7B59` | 48 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |
| `0x006A7CD0` | 28 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |
| `0x006A7F3D` | 55 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |
| `0x006A8C4C` | 44 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |
| `0x006A8E1D` | 9 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |
| `0x006AB8EF` | 4 | resolution_sizes.cpp: skills rows |
| `0x006ACB20` | 4 | resolution_sizes.cpp: skills rows |
| `0x006B4FA9` | 4 | resolution_sizes.cpp: inventory rows and stack label |
| `0x006B527F` | 4 | resolution_sizes.cpp: inventory rows and stack label |
| `0x006B5332` | 36 | resolution_sizes.cpp: inventory rows and stack label |
| `0x006B55E3` | 4 | resolution_sizes.cpp: inventory rows and stack label |
| `0x006C265F` | 4 | resolution_sizes.cpp plus widescreen store icon hook |
| `0x006C2A23` | 4 | resolution_sizes.cpp plus widescreen store icon hook |
| `0x006CD8D9` | 4 | resolution_sizes.cpp: feats/powers chain rows |
| `0x006CDB79` | 4 | resolution_sizes.cpp: feats/powers chain rows |
| `0x006DE012` | 4 | resolution_sizes.cpp: options checkbox geometry |
| `0x006DE031` | 1 | resolution_sizes.cpp: options checkbox geometry |
| `0x006DE08E` | 6 | resolution_sizes.cpp: options checkbox geometry |
| `0x006DE0D1` | 13 | resolution_sizes.cpp: options checkbox geometry |
| `0x0075477C` | 4 | area_map.cpp plus full-screen recentring: map geometry and hit testing |
| `0x00755788` | 3 | Widescreen K7 / dialogue_replies.cpp: letterbox and reply extent |

## Additional runtime-hook gaps found

These Windows hooks are outside the 81-run engine recipe. The Mac source/hook
search found no implementation, and the old tracker omitted them. They are
**applicability checks now traced in the [memory-safety audit](macos-memory-safety-audit.md)**.

| Windows sites (VA) | Purpose | Mac result |
| --- | --- | --- |
| `0x0041FEB5`, `0x0046BE64` | texture-bucket saturation and insertion bounds | Implemented guarded insertion bounds and maximum saturation. Native draw ordering already filters IDs. Machine-code tests pass; high-ID gameplay reproduction pending. |
| `0x004A847C`, `0x004A8380` | prevent aliased grass buffers being freed twice | Implemented guarded equality checks for Mac +0x38/+0x40 in both cleanup routines. Machine-code ownership tests pass; a live failing cleanup has not been reproduced. |
| `0x005DDE32` | free an abandoned save-resource buffer | Native Mac normal and exception cleanup already releases this buffer. Do not add the Windows free. |

The shared popup-fit and granted-row runtime callbacks do have Mac counterparts
(`popup_fit.cpp`, `granted_popup.cpp`), independent of the controller option.
The status-summary layout has already been moved into the core in this worktree,
but the user's missing XP text remained unresolved at this audit stage.
**Status correction, 2026-10-03:** the subsequent native-wrap/height repair was
confirmed in game at 1920×1200; see the
[status-summary evidence](custom-gui-controls.md). Other resolutions and popup
wordings remain unverified in play.
Tutorial art is generated by `kmrp-gameart.c`, including tutorial.2da, so the old
tracker warning that it must stop being excluded is stale, not a new missing port.
Controller dispatch/confirmation wrappers exist in `gui.cpp`; a complete replay
of every controller interaction was not performed in this keyboard/resolution audit.

## Review of the recent repairs

The acceptance operands neither alter control loading nor mouse coordinates.
The measured MOVETO zero slots, disconnected footer links, list handler bypass,
stationary-mouse focus takeover and desktop-point cursor clamp each remain
independent reasons for their repairs. No navigation repair was removed merely
because the menu now offers the right mode. The generic list handoff replaces
menu-specific footer routing; same-row navigation is shared, not Feedback-only.

The clamp uses the active viewport when the native default desktop rectangle is
seen. Arbitrary live resolution switching and explicit clipping transitions have
not been exhaustively tested. Likewise, resources are installed for a selected
size: exposing other native modes does not regenerate their GUI assets on the fly,
which is also true of Windows' per-resolution resource installation.

## Verification commands

**Windows follow-up, 2026-10-03:** the PC source now ports row traversal,
list-boundary handoff, and a stationary-mouse latch into core Windows hooks.
They accept keyboard aliases, leave controller traversal and shared MOVETO
links unchanged, and use live object coordinates rather than a resolution-specific
route. Synthetic Windows layouts pass at five heights; physical-keyboard and
live mouse/controller checks remain pending. This does not port the Mac native
text-height rounding fix. See the [Windows navigation reference](windows-keyboard-navigation.md).

```sh
../work/venv/bin/python testing/regression/Test-KmrpLayoutPatch.py CLEAN_KOTOR_EXE
clang++ -std=c++17 macos/patches/kmrp-layout/navigation.cpp \
  testing/regression/Test-MacOptionsNavigation.cpp -o /tmp/kmrp-options-test
/tmp/kmrp-options-test
../work/venv/bin/python testing/regression/Test-MacGuiNavigation.py \
  --game GAME_ASSETS --report REPORT_JSON
dotnet build/macos/kpm-cli/kpm-cli.dll validate PATH_TO/kmrp.kpatch CLEAN_KOTOR_EXE
```

Results: combined package 84 hooks and minimal package (no controller/map notes)
63 hooks; both pass original-byte/parameter validation with zero hook overlaps.
The structural GUI audit reports 87 resources, 67 menus, zero failures; the
standalone navigation regression passes, including horizontal list handoff.

The normal Windows source recipe is the comparison input; the Windows game was
not executed on this Mac. No release, live installation, commit or push is part
of this verification. The user's diagnostic popup check is the live confirmation.
