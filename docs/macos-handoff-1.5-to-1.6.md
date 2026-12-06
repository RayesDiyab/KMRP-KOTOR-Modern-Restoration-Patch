# macOS handoff: everything from 1.5.0 to 1.6

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md). Read it before editing
> this file, and check the result still meets it: measured claims only, every
> site tabulated, rejected alternatives and corrections kept visible, and
> anything untested labelled as untested.

**Kind: handoff.** Started 2026-10-22 at the maintainer's request: Mac players have **KMRP
1.5.0** (tag `v1.5.0`, 2026-10-09) and nothing after it. The Mac's 1.5.1 installer was taken
down the day it was added, so 1.5.1's repairs never reached them either. Everything that
changed from 1.5 to 1.6, small or large, that the Mac needs is here; the changes that are
Windows' alone are listed at the end with the reason. It replaces
`docs/macos-changes-from-windows.md` (items 1 to 87, in git history up to 1ec85d1): the
items before 42 were all from before 1.5.0 and are dropped; items 42 to 87 are carried over
with their numbers and their text, and 88 to 94 were added after a commit-by-commit check of
`v1.5.0..1ec85d1` on 2026-10-22. Where that check found an item incomplete, a paragraph
headed **Also (2026-10-22)** says what it lacked.

**Brought up to date on 2026-10-31**, after a commit-by-commit check of `1ec85d1..c7d015e`
(56 commits): every item now names the commit it landed in (items 97 to 124 had none, and
fifteen still said "uncommitted"), items 125 to 128 were added, the Windows-only table
gained the changes it lacked, and the Codex handoff for Live Adaptive Layout of
2026-10-29 (`docs/handoffs/codex-live-adaptive-layout-2026-10-29.md`, never committed) is
merged in as the last section, its state brought forward.

**Brought up to date on 2026-11-03**, after a commit-by-commit check of `c7d015e..03d9395` (101
commits, 23 of them documents only). Items 131 to 141 and the additions dated 2026-11-03 come
from it. Findings about the Mac were read in `macos/`, not run on a Mac. The shared C changes
(`kmrp-file.h`, `kmrp-image.h`, `kmrp-keyed.h`, `kmrp-embedded.h`) have not been compiled by the
Mac's build. **Correction:** the statement above that every item names its commit holds for 97
to 128 and for the items from 131 on. Items 50, 51, 52, 54 to 66, 68 to 87, 95 and 96 have none,
and item 67 has one only in its addition.

Each item says what changed on Windows, where, what the Mac needs and how to check it.
Nothing here was built or run on a Mac for this document. The Mac's own reference is
[`macos/README.md`](../macos/README.md), and [`macos/WINDOWS-PARITY.md`](../macos/WINDOWS-PARITY.md)
keeps a table of Windows changes and their state on the Mac. **It has no rows yet for 1.6's
features** (Icon Size, HUD Size, Text Size, issue 92 and others): this document is the complete list.

| # | Change |
| --- | --- |
| 42 | 1.5.1: the player's Override comes before KMRP's files (`YieldToOverride`, 2026-10-11) |
| 43 | 1.5.1: a font from Override is drawn at the size of KMRP's own (`KmrpScaleOverrideFontsK1`, issue 34) |
| 44 | 1.5.1: Pazaak, A plays the focused hand card (issue 42) |
| 45 | 1.5.1: one pad seen twice no longer stutters (the 80 ms take-over; the pointer while the pad is held) |
| 46 | 1.5.1: a log of controller events for a player's report |
| 47 | 1.5.1: a key that is not the keyboard's is not keyboard use (a pad's Back as `KEY_BACK` under Linux) |
| 48 | 1.5.1: a destroyed input object used after a change of resolution (seen on SteamOS) |
| 49 | 1.5.1: the modules decode their own banks (no `cabinet.dll`), XInput loaded at run time (Windows 7), the installer under Wine, Restore Original at another path, the `%TEMP%` folders |
| 50 | Anti-aliasing off at 3840x2160 pixels or more, in the module |
| 51 | The Mac App Store's game |
| 52 | Xbox-style HUD: Stealth in the action row |
| 53 | Controller: swoop racing and the gun turret |
| 54 | Swoop race: the speed gauge's parked segment on a wide screen |
| 55 | Override fonts finalized before the first text layout |
| 56 | Native text-size and font page, shared font atlases |
| 57 | Text fitted to its space at any text size |
| 58 | Xbox-style HUD: the action row as the Xbox manual's six places (issues #55, #50) |
| 59 | HUD Size page; the mouse and keyboard HUD placed at run time |
| 60 | Controller remapping on the Controller Layout screen |
| 61 | HUD Size and Text Size sliders: the mouse reaches 100% |
| 62 | HUD Size preview: Disengage in its frame |
| 63 | HD font atlases rebuilt: every Windows-1252 character, no stray lines |
| 64 | HD Original font, the default; the HD fonts at 6x, fitted at run time |
| 65 | The action description at the text size; the Xbox action box as tall as the tallest action |
| 66 | From the pad to the mouse at once; HUD Size up to twice; HUD sliders with a pad |
| 67 | KMRP's option pages with a pad; the entry buttons' A |
| 68 | The size search finds the largest size that fits |
| 69 | Xbox-style HUD: the name bar grows with a long name |
| 70 | Text Size and Font: the right-hand column inside its frame |
| 71 | Dated builds and Upgrade in the installer |
| 72 | Windows keeps its cache too, and goes two steps further |
| 73 | The art pack, and every size made at install: the Mac does the same |
| 74 | Modern Driver Compatibility left out where it cannot run: not on the Mac |
| 75 | Marked Empty Containers, and Advanced Settings that scrolls: the Mac needs a port |
| 76 | The original Xbox controls everywhere: the Mac's controller patch needs the same |
| 77 | KMRP's files in one folder: the Mac should do the same |
| 78 | Movies in a 16:9 area, and Bink with GDI: what applies to the Mac |
| 79 | A Default button on the Controller Layout screen as it opens |
| 80 | Remapping in a table |
| 81 | A round o in the Original HD Font |
| 82 | The HUD font's black outline |
| 83 | The stick's vector never longer than 1 at the engine |
| 84 | Free look looks up and down |
| 85 | The galaxy map navigates itself, and the action row has one lit place |
| 86 | A shop's list widened by its rows' real height (issue 61) |
| 87 | The galaxy map from the game's own places (issue 67) |
| 88 | The 32-slot party roster (issue 38) |
| 89 | A on a message box no longer clicks the button behind it |
| 90 | The left stick walks a conversation's replies |
| 91 | The left stick on screens that navigate themselves |
| 92 | The pad log lists SDL's pads (issue 54) |
| 93 | The run-time asset notes only with debug logs |
| 94 | The stick's vector inside the unit circle, in the buffer |
| 95 | Glyph buttons are hints: the D-pad never lands on them |
| 96 | Main menu captions in the middle of their bars |
| 97 | HD Original's atlases drawn from KMRP's own fonts |
| 98 | Controller buttons drawn from outlines (issue 68) |
| 99 | Controller art only in the controller (the Mac keeps it in KMRP's sets for now) |
| 100 | A on the Resolution screen confirms once |
| 101 | Windows' controller draws every picture at run time; the Mac carries them |
| 102 | Live Adaptive Layout: the options screens laid out at run time |
| 103 | X is OK on Advanced Graphics |
| 104 | Glyphs on the middle of their caption's letters |
| 105 | Close in one place on every in-game screen |
| 106 | Character creation with the pad |
| 107 | The galaxy map with the pad |
| 108 | A pad button's release goes where its press went |
| 109 | Pazaak's side deck screen with the pad, drawn as the Xbox drew it |
| 110 | Pazaak gameplay's four action boxes |
| 111 | Class selection joins Live Adaptive Layout |
| 112 | Controller-owned GUI preload during movies |
| 113 | First-priority 3D preview initialization |
| 114 | Abilities and the menu strip join Live Adaptive Layout |
| 115 | Gameplay and Feedback Options join Live Adaptive Layout |
| 116 | The row-fitted lists join Live Adaptive Layout |
| 117 | Pause notice and party selection join Live Adaptive Layout |
| 118 | The tooltips join Live Adaptive Layout |
| 119 | The HUD's combat cues: placed with the HUD, and given to a mod's HUD file |
| 120 | Main menu in live layout, a kept-shape control's centre, adapter order |
| 121 | Message popup, area map and conversation box join Live Adaptive Layout |
| 122 | The C helpers open files through `kmrp-path.h` |
| 123 | Windows' sets no longer carry the live screens |
| 124 | The Windows controller patch cues the screens at run time |
| 125 | SDL started on the game's main thread, so a pad coming back is seen (issue 71) |
| 126 | A mod's copy of a file KMRP changes is merged with KMRP's change, by format (issue 79) |
| 127 | Live Adaptive Layout on a mod's file: moves carried, line-ups kept, already-scaled files (issue 79) |
| 128 | `kmrp-path.h`'s library pragma only for MSVC |
| 129 | Two fonts: Original Font and HD Font; the old HD font removed |
| 130 | An Icon Size slider for feat, power and skill icons (issue 80) |
| 131 | A cursor shown again while the pad is in use is hidden again (issue 85) |
| 132 | The action bar under a bark bubble, and a D-pad press in a menu (audit PAD-4, PAD-5) |
| 133 | What the 1.6 audit's fixes mean for the Mac |
| 134 | The press that skipped a movie, and the slot's icon (audit PAD-9, PAD-3) |
| 135 | Descriptions for three Graphics Options rows |
| 136 | Brightness, the Container's badge and the pause notice |
| 137 | A saved display mode the display no longer has (issue 92) |
| 138 | The pad lost to a pointer nobody moved, at low resolutions |
| 139 | A set's marker counts its files |
| 140 | A failed art helper retries before the set is sealed |
| 141 | Check: a held button when the input object is rebuilt (audit PAD-6) |
| 142 | Check: the mouse turning the camera while the pad is in use |
| 143 | Modded Font, and a font from Override fitted to its size |
| 144 | Check: keyboard and mouse after the startup movies |
| 145 | X is Assemble on the workbench (issue 104) |
| 146 | Equipment rows no longer grow on every slot change (issue 106) |
| 147 | Check: a crash on character creation's Feats page (issue 107, Mac only) |
| 148 | One `lbl_mileftbot.tga` for every size; blend table version 7 |
| 149 | SDL loaded all or none (audit F-14) |
| 150 | The old HD font deleted; every style's size from a table |
| 151 | The PC HUD's combat queue in the game's order (issue 125) |
| 152 | Mines joined to the grenades on the Xbox-style HUD (issue 113) |
| 153 | A badge dimmed while its button is disabled (issue 110) |
| 154 | X confirms the party selection (issue 111) |
| 155 | KMRP Original HD in every translation's letters (issue 122) |
| 156 | The Xbox HUD's name bar no longer names slot -1 (crash audit C-01) |

Items 46 and 47 are in the 1.5.1 group below (46: the controller events log; 47: a Linux
pad's own key, Windows and Wine only).

## 1.5.1's repairs on the Mac (items 42 to 49)

**Not released.** Ported in `master` on 2026-10-12, but the Mac's 1.5.1 installer was taken
down the day it was added (`CHANGELOG.md`, "macOS, the Mac App Store's game: work in
progress"): Mac players have 1.5.0, and these reach them with the Mac's 1.6. Items 43 and
45 are already superseded on Windows by items 55 and 66.

| # | 1.5.1's change | State on the Mac (as written 2026-10-12) |
| --- | --- | --- |
| 42 | 1.5.1: the player's Override comes before KMRP's files (`YieldToOverride`, 2026-10-11) | **ported 2026-10-12**: the Mac had the same fault, not "none" as 1.5.1's note says. `assets.cpp`, `PlayerHas`, `LinkSet`; `Test-MacAssets.py` case 3. Not seen in the game with a mod's files |
| 43 | 1.5.1: a font from Override is drawn at the size of KMRP's own (`KmrpScaleOverrideFontsK1`, issue 34) | **ported 2026-10-12** (`assets.cpp`, `ScaleOverrideFonts`), from the Mac's texture array and font object. **Not seen in the game**: no translation installed |
| 44 | 1.5.1: Pazaak, A plays the focused hand card (issue 42) | **ported 2026-10-12** from the executable (`gui.cpp`, `PazaakPlayFocusedCard`). **Not played**: no save reaches a table |
| 45 | 1.5.1: one pad seen twice no longer stutters (the 80 ms take-over; the pointer while the pad is held) | **ported 2026-10-12** (`backend_sdl.cpp`, `prompts.cpp`). **Not measured**: no translator or second view of a pad at hand |
| 46 | 1.5.1: a log of controller events for a player's report | **the Mac's `controller.log` is such a log already**; added 2026-10-12: the key that took the game to the keyboard, and a pad's product id beside its vendor |
| 47 | 1.5.1: a key that is not the keyboard's is not keyboard use (a pad's Back as `KEY_BACK` under Linux) | **not needed on the Mac**: the fault is Linux's kernel driver presenting the pad as a keyboard too; the key is now logged (item 46) should it ever show |
| 48 | 1.5.1: a destroyed input object used after a change of resolution (seen on SteamOS) | **not on the Mac**: see the section |
| 49 | 1.5.1: the modules decode their own banks (no `cabinet.dll`), XInput loaded at run time (Windows 7), the installer under Wine, Restore Original at another path, the `%TEMP%` folders | **n/a**: Windows, Wine and Proton only; the Mac's banks are zlib and its caches are per build, with ended runs' folders removed |

**2026-10-12.** 1.5.1 was released for Windows and for Linux with Proton with the note that
none of its faults is in the Mac build. Each entry of `CHANGELOG.md`'s [1.5.1] was read against
the Mac's code that day; three faults were there too.

**Override first (42).** The Mac registers its two folders after `OVERRIDE:`, and a folder
registered later is searched first (`macos/README.md`, "The menus inside the module"): exactly
Windows' 1.5.0. Only the bundled third-party art yielded to the player's files. Now `Prepare`
(`patches/kmrp-assets/assets.cpp`) gives the game links to the cache without any file the
override folder has (`PlayerHas`: the same name, and for a texture the `.tga`, `.tpc` and
`.txi` of that name, as `YieldToOverride`). Where Windows deletes the files from its folder of
the launch, the Mac leaves the set whole in its cache and makes a folder of links a
registration, `set-<pid>-<n>`, beside `art-<pid>`; both are removed when their run has ended.
`layout.cpp`'s `LoadLayout` reads a layout from the override folder when the player's has taken
the set's place. `Test-MacAssets.py`, case 3: with five files in the override folder (a KMRP
texture, a layout, a font's texture in the other format, two of the bundled art) exactly those
and their `.txi` are left out, and the cache keeps the set. **Not seen in the game.**

**Fonts (43).** The Mac's textures are the array at `0x100635b58` (`0x100635b60` of them),
names at +0xBC, the font object at +0x48 (`resolution.cpp`, `ReloadFontMetrics`); its fields
are Windows' (`kmrp-layout/text.h`). `ScaleOverrideFonts` multiplies fontheight,
baselineheight, texturewidth, spacingR and spacingB (+0x04 to +0x14) by KMRP's `fontheight`
for that name over the font's own. The five offsets were read from the Mac's TXI parser
(`CAurFontInfo::ParseField`, `0x1001F850E`), which writes them in that order. Called where
Windows calls it: each GUI frame, as a panel starts loading, and
after the metrics are read again.

**Pazaak (44).** `CSWGuiPazaakGame` (constructor `0x1002204A6`, vtable `0x1005A5B80`,
`HandleInputEvent` `0x100222B9C`) has four `CSWGuiPazaakCard`s from +0x3A40, 0x3F0 apart
(`SetHandEnabled`, `0x100222AC4`). Each gets four handlers (`0x100220F4E` on): A (0x27)
`0x100221B7C`, which plays the card only when `[panel+0xAB30] == 1`; the drop of a drag
(0x17FEB) `0x100221BD6`; 0x1F9 `0x100221C5A`, which plays it on the player's turn
(`[panel+0xAB20] == 3`); 0x44 `0x100221C78`. Windows calls "the mouse's" handler
(`0x0067EF80`); here that is taken to be `0x100221C5A`, the one that plays a card with no
further condition, **not matched to Windows' by its code**. A on a focused card with no mode
set calls it and the engine's A is not sent, in the menu class and the mini-game class.

**Also (2026-10-22).** On the original Xbox layout (item 76) Pazaak's A is End Turn and X
plays the focused card: the Mac's port of playing the focused card on A has to move to X.

**Two views of one pad (45).** `ReadSdlPad` took whichever pad moved, at once, as Windows'
did. The 80 ms rule and the second and a half in which a moving pointer is not mouse use are
Windows' (`K1ControllerBackend.cpp`, `MouseIsBeingUsedK1`). The Mac reads pads through SDL
only (GameController only when SDL is missing), so one pad twice needs Steam Input or a
translator; none was tried.

**Also (2026-10-22).** The "pad that types" rule (`KmrpNoteKeyboardK1`, 161559c): a key
pressed while one of Valve's pads is held is made a release and is not keyboard use (a Steam
Controller's lizard mode types arrow keys, Enter and Escape). Needed on the Mac wherever its
keyboard-use test runs. The SDL-before-XInput order does not apply (the Mac has SDL only).

**The input object (48).** Windows kept the object its `GetEvents` hook saw and polled it
later in the frame from the movement hook, after a change of resolution had destroyed it. The
Mac keeps the pointer too (`native.cpp`, `g_input`) but uses it only inside the engine's own
poll of that object (the device read), and its movement, camera and HUD hooks are handed
their object by the engine each call. Changes of resolution with a save loaded and the pad in
use were made on 2026-10-08 (items 31, 32 and 41) without a crash.

## 50. Anti-aliasing off at 3840x2160 pixels or more, in the module

**Mac only, 2026-10-12.** Windows has no such rule. The installer's (2026-10-09) went by the
display at the time of install; the module now keeps it by the size the renderer is started
with, at start-up (`KmrpStartRenderer`, hook `0x10026cf81`) and at a change of size
(`KmrpModeSwitch`), by setting the renderer's sample count (`0x1006338e4`) and leaving the
player's setting (`CClientOptions` +0x38, `swkotor.ini`) as it is. `keep-anti-aliasing=1` in
`configs/kmrp.ini` (the installer's `--keep-anti-aliasing`) turns the rule off. Measured with
the cut-off lowered on a 1512x982 game: 0 sample buffers with the rule, 1 buffer of 2 samples
without. Not seen at 3840x2160 itself, nor across a change of size in the game.

## 51. The Mac App Store's game

**Mac only, 2026-10-12** (`docs/macos-app-store.md`, section 7). A second build of the game
that cannot be installed into: KMRP is an app beside it that starts it with the patcher
inserted, every address translated from Steam's build by the Mac build's tools
(`macos/tools/appstore/`). Nothing of it is in Windows' code or installer.

So the Mac version is to support two games from its 1.6 (built in `master` since 1.5.1's
work, not released), as Windows supports three executables,
but not in the same way. Windows' three are told apart by the installer and patched in
place by one runtime with an address table for each. The Mac's two are told apart by bundle
id and SHA-256; Steam's is patched in place, and the App Store's is left as it is and
started by KMRP's app, with the sources' addresses translated at build time instead of
looked up at run time. The row-by-row comparison is in `macos/README.md`, "The two games".
Since the same day KMRP also makes that game's window cover the display
(`docs/macos-app-store.md`, section 7.5): set to full screen it opened a window with a title
bar, which Steam's game does not.

## 52. Xbox-style HUD: Stealth in the action row

**To do on the Mac, 2026-10-13** (issue #50; `src/controller-native/K1XboxHud.cpp`,
`KmrpXboxHudStealthK1`; `docs/controller-xbox-hud.md`, "Stealth"). On Windows the controller
patch has one more hook, at the entry of `CSWGuiTargetActionMenu::PopulateMenus`
(`0x00689410`), which adds a "Stealth" entry to the first personal action list while the Xbox
layout is shown and the leader can use Stealth (superseded on 2026-10-18 by item 58: one hook
later in the same routine, Stealth with the feats and skills). Seen working on Windows by the maintainer the
same day, after a first build that ended the game on A: `PartyMenuStealth` takes two words
off the stack, which a decompiler's signature did not show. Check the Mac routine's own
arguments before calling it.

What the Mac needs: the same routine in its copy of the HUD, hooked where the Mac game calls
the target menu's `PopulateMenus` from the HUD's, with the Mac addresses of `IsStealthCapable`,
`PartyMenuStealth`, `GetSWParty`, `GetPlayerCharacter`, the action list's `Allocate`,
`CExoString`'s assignment and `GetGUIString`, and the entry's layout checked there (on
Windows `0x38` bytes; the routine at `+0x0C` is called as a member of the character with the
id and the character on the stack, and takes both off). To check: a character with the skill
and a stealth field generator shows "Stealth" in the row's second place; A toggles it.

## 53. Controller: swoop racing and the gun turret

**To do on the Mac, 2026-10-13** (issue #47; `src/controller-native/K1NativeJoystick.cpp`,
`NativeMiniGameAxisK1`; `docs/controller-native-path.md`, "Swoop racing and the turret"). On
Windows the pad did nothing in a swoop race or in the turret: the game polls keyboard actions
there. One new hook at the entry of `CSWMiniGame::UpdateAxis` (`0x00670FB0` on Windows) adds
the left stick to the polled vector and calls `CSWMiniPlayer::Fire` once for each press of A
or a trigger (triggers in the turret only). **Update, 2026-10-16:** the maintainer
confirmed the swoop prompt works and A, LT and RT each fire in Windows Steam's
turret. Start and the turret's vertical direction remain unreported from play.

What the Mac needs: the same routine at the Mac game's `UpdateAxis`, with the Mac's offsets
of the game's type and player and the address of `Fire`, each read from the Mac executable
(what a routine takes off the stack included: item 52). To check: a swoop race steers with
the stick and A starts and shifts; the turret aims with the stick and a trigger fires.

**Also (2026-10-22), not in the text above** (fd14f6a): the swoop race's shift prompt shows the
pad's A glyph instead of the Space picture while a pad is in use (`UpdateSwoopPromptK1`,
`SwoopPromptMaterialK1`, found through the race's `m17mg_camera` model, `Plane14`), with four
private glyph textures from `tools/build_controller_assets.py`; and the turret's fire inputs
each keep their own held bit (`NativeMiniGameAxisK1`), so one fire a frame is asked for.

## 54. Swoop race: the speed gauge's parked segment on a wide screen

**To do on the Mac, 2026-10-13** (issue #47; `macos/tools/kmrp-swoophud.c`; CHANGELOG,
[Unreleased]). On a screen wider than 16:9 a red chevron stands at the bottom left of a swoop
race, outside the dashboard: the ninth segment of the speed gauge in the HUD's model,
`m17mg_camera`, parked just outside a 4:3 view. The new helper makes a copy of the model from
the player's game with that segment parked far away (five floats changed) and writes it with
its `.mdx`. Windows calls it from `K1RuntimeAssets.cpp` after `KmrpGameArt`, into the same
cache. Built and installed on Windows; **not yet seen in the game there.**

What the Mac needs: `kmrp-swoophud.c` in the list of helpers linked into the patch
(`macos/tools/make_kmrp_patch.py`, with `-DKMRP_EMBEDDED`) and a call to
`KmrpSwoopHud(key, outdir)` where the Mac makes its game art. The file was compiled with
clang and MSVC on Windows only. To check: a race at a wide size shows no chevron outside the
dashboard, and the gauge's last two segments still light at top speed.

## 55. Override fonts finalized before the first text layout

**To do on the Mac, 2026-10-17** (issue #63;
[Windows reference](../reverse-engineering/override-font-metrics.md)). Windows now
sizes the five existing Override font metrics at the native TXI loader's common
return, replacing the frame/panel-start walk. This prevents first-use line breaks
from being measured before enlargement. The same callback finalizes resolution
reloads, preserving source files, artwork and glyph coordinates. Native control-flow,
9,504 metric cases and Windows installer/package regressions pass; real dialogue
wrapping with translation fonts is not yet visually verified.

The Mac still uses `ScaleOverrideFonts` in `assets.cpp`, called from its GUI-frame,
panel-start and resolution-reload paths. A port must first measure the Mac's own
font-loader completion path and apply sizing before the first layout consumer.
No Mac addresses or in-game result are claimed by this Windows change.

## 56. Native text-size and font page, shared font atlases

**To do on the Mac, 2026-10-17.** Windows now clones the live Graphics screen's
Advanced button for a Text Size and Font entry. Its native page provides four shared-font sliders (menus/replies, subtitles/body,
small text and HUD), with 1% increments and Link Text Sizes on by default,
and mutually exclusive Original/Original Sharpened/New HD font choices, with the former actual size labeled
50%. The module stores one atlas set per style, scales native metrics and reflows
strings live; it does not rasterize fonts while playing. Override translation
fonts keep their files and glyphs. Windows source/mock verification is described
in [in-game text options](ingame-text-options.md); actual game presentation and
interaction remain unverified. This menu, shared-bank format and saved preferences
have not been ported to the macOS module.

**Superseded in part (2026-11-03):** the font choices and style numbers here are replaced by item 129.

## 57. Text fitted to its space at any text size

**To do on the Mac, 2026-10-17** (depends on item 56). Windows fits each native
text string on its own when the engine wraps and draws it
(`src/controller-native/K1TextLayout.cpp`, `K1TextRows.cpp`, `K1TextFitPolicy.h`):
fixed boxes draw at the largest size up to the chosen one that fits; list rows grow
with their text and the list's scroll, selection and click areas follow; scrolling
descriptions and text entry keep the chosen size; the PC pause notice takes the
menu-button row's width. Five new hooks sit on `CSWGuiText`'s constructor,
destructor, wrap and draw and on the list box's draw (Windows addresses in
`kotor1-native-runtime.hooks.toml`). The size search (`K1TextFitPolicy.h`) is
platform-independent; the Mac needs its own addresses for those five functions and
the same object offsets confirmed. The store/inventory and workbench row classes
pin their button's border, highlight and text to the icon height whatever the row's
height (Windows `0x006B5270`, `0x006C2650`), so the row adapter also stretches those
three; check the Mac's copies of both functions do the same. Windows mock tests pass; not yet play-tested on
Windows either.

An item's stack count (`+0x324` on inventory and store rows, `+0x334` on workbench
rows) is a box the size of its digits at the chosen text size, its lower right
corner at (52, 54) of the 56 px hex art in proportion to the live icon, capped at
half the icon each way with the digits shrunk to fit beyond that. The maintainer
placed it in play on Windows on 2026-10-18, after trying it centred in the hex's
lower-right notch, at (52, 53), (56, 56) and (52, 52). The Mac should use the same
proportions.

Feat and power chart rows (`CSWGuiSkillFlow`, Windows vtable `0x7578A8`, SetExtent
`0x006CCE30`) grow by the same icon scale (text size / 50, never below 1), and the
drawn rectangle (`CSWGuiImage` +0x14, the only one `Draw` uses) of each cell's feat
icon (cells of 0x128 bytes from +0x5C, icon at +0x74 in each) and of the two arrows
(+0x3D4, +0x428) is scaled about its centre on every list draw, an icon kept inside
its cell. The Mac needs its own offsets for the same layout.

The computer terminal's reply list (`computer.LB_REPLIES`) has its scrollbar put where
its `.gui` puts it, relative to the list, on every GUI frame (`PlaceBars`,
`K1RuntimeLayout.cpp`): the engine's `CSWGuiListBox::SetScrollBarExtent` (Windows
`0x004181F0`) uses only the file's width and moves the bar to the list's edge at the
list's height, beside the track `panel01` draws for it. The bar is the list's member at
+0x104 on Windows; the Mac needs its own offset. Its track (not its whole extent) is the
file's rectangle: the arrows (the bar's image at +0x134, as tall as its texture) go
beyond each end.

The conversation's lower panel (`CSWGuiDialogCinematic`, Windows vtable `0x755800`),
its `LBL_MESSAGE` and its `LB_REPLIES` grow every GUI frame down to the screen's bottom
less the gap between the bottom bar's top and the panel's top (`Dialogue`,
`K1TextLayout.cpp`); the bars keep the letterbox recipe's height. Not checked on the
Mac: whether its letterbox port also leaves the panel 100 tall while a line is spoken.

**Also (2026-10-22).** There are six hooks, not five: the sixth is on `GetIdealHeight`
(`0x0045B7A0`, added 2026-10-18). Not in the text above: the granted-feat popup grows with
its rows up to 1.5 times its size (`K1GrantedPopup.cpp`, `KmrpGrantedPopupFrameK1`; the Mac
has its own `granted_popup.cpp` to bring in line), and the item, skill and power icons of
the inventory's and store's rows are drawn larger with the menu text size (x1.3 at 65%),
not only the feat and power charts.

## 58. Xbox-style HUD: the action row as the Xbox manual's six places (issues #55, #50)

**To do on the Mac, 2026-10-18.** On Windows the controller HUD's row now follows the
Xbox manual (page 8): default action, feats and skills, offensive Force powers, grenades
or mines, the character's own Force powers, medpacs and the other usable items together.
One hook reshapes the lists the game has just made (`KmrpXboxHudListsK1`, Windows
`0x0068947A` in `CSWGuiTargetActionMenu::PopulateMenus`, after the three target lists
are filled and before any slot is shown, `ebp` the menu):

- the third personal list (other items, `GetUsableItems(4)`) is joined to the end of
  the second (medical), then emptied with `CSWGuiInterfaceAction::Clear` (Windows
  `0x0063C000`) on each entry;
- that emptied list holds Stealth while the leader `IsStealthCapable`, and Stealth is
  also joined to the end of the target's feats (target list 0) when it has any.

This replaces item 52's hook at the routine's entry: Stealth is no longer added to the
character's own Force powers. `kPlace` is `{1, 2, 3, 4, 5, 1, 3}` (the feats and the
skills share the second place, grenades and mines the fourth), the pad's order in
`MoveFocus` `{-1, 0, 5, 1, 2, 6, 3, 4}`, and every place with no slot shown is drawn as
a dim frame. The Mac's `macos/patches/kmrp-controller/xbox_hud.cpp` needs its own
addresses for the site, `Clear` and the routines of item 52; see
`docs/controller-xbox-hud.md`, "The six places". Played on Windows by the maintainer on
2026-10-18: "works". Only while the Xbox layout is shown: mouse and keyboard keep the
game's own lists.

## 59. HUD Size page; the mouse and keyboard HUD placed at run time

**To do on the Mac, 2026-10-18** (`docs/hud-size-options.md`). On Windows, Graphics Options
has a HUD Size page (`K1HudOptions.cpp`) with a slider for each part of each HUD, saved in
`swkotor.ini`, `[KMRP HUD Size]`; 50% is today's size, 100% two and a half times it
(`K1HudOptionsPolicy.h`, `Factor`). KMRP's module now places the PC HUD itself from a table
(`K1PcHudLayout.inc`, written by `tools/build_pc_hud.py`; the placing in `K1PcHudLayout.h`
is plain C++ and can be shared as it is) and applies it from its GUI frame (`K1PcHud.cpp`),
finding controls by tag and setting the HUD's own fields: Windows `+0x6080` (map window),
`+0xA454` (description edge), the target menu at `+0xBC` (`+0x15B4` width, `+0x15BC` clamp,
`+0x1AE8`/`+0x1AE9` gaps), each `CSWGuiMainInterfaceChar`'s home at `+0xE98`, and
`LBL_ARROW_MARGIN`. The Mac needs its own offsets for these fields; the tags are the same.
The Xbox-style HUD scales each part in `ApplyXbox` and reads the ini itself; it now keeps
the PC HUD anew each time it takes it (`Keep` before `ApplyXbox` when the layout is not
up). Two exports connect the modules: `KmrpXboxHudOwnsK1` (controller) and
`KmrpHudAppliedSizeK1` (KMRP). To check: at 50% the HUD is as before; each slider sizes its
part about its corner; the target's name stays centred over its circle.

**Also (2026-10-22).** The minimap's picture zooms with its window only from 121 pixels up,
and shows less of the area below that (`docs/hud-size-options.md`, "Minimap"); the
combat-mode message moves right as the minimap grows.

**Also (2026-11-03, `53ce379`, THR-1):** the page's textures are preloaded from the GUI frame, two a frame, with a check for a GL context (`KmrpPreloadHudPagesK1` in `K1HudOptions.cpp`, called from `KmrpCoreGuiWorkK1`). The movie site it first used has no GL context, and `KmrpMovieFrameK1` is gone. Do it this way when the page is ported.

## 60. Controller remapping on the Controller Layout screen

**To do on the Mac, 2026-10-18** (`docs/controller-layout.md`). On Windows the Controller
Layout screen opens as a view with (X) Remap and (B) Back; Remap makes the rows editable,
with (Y) Default, (X) Save and (B) Close. The rules are plain C++ and can be shared as they
are: `src/controller-native/K1ButtonRemapPolicy.h` (what can be remapped, no swapping, the
editor's rows, the per-press translator), tested by `testing/regression/Test-ButtonRemap.py`.
The runtime, `K1ButtonRemap.cpp`, reads and writes `kmrp-controller.ini`, `[Controller Remap]`.
The Mac needs: the translation applied where its controller patch reads the pad (Windows:
`FillNativeJoystickBufferK1`, after `ReadPadAxes`, in the world input classes only, the
triggers folded into bits `0x0400` and `0x0800`); the screen's controls and states, which
`K1ControllerLayout.cpp` builds from the layout file's own controls (`bindAppend`,
`CSWGuiPanel::AddControl`, Windows `0x0040B9A0`); the pad-focus exclusion for the footer's
buttons (`KmrpPadFocusExcludeK1`); the HUD cues following the remap (`ShowActionCueK1`, the
pause notice's `KmrpRemapGlyphK1`); and the new glyph textures, which
`tools/build_controller_layout.py` already makes for every family (`kmr<family>rm<code>`,
`kmrrmask`, `kmrrmlock`, `kmrrmdot`). Tested on Windows with mouse and keyboard only; the pad
flow is untested there too.

## 61. HUD Size and Text Size sliders: the mouse reaches 100%

**To do on the Mac, 2026-10-18** (`docs/hud-size-options.md`). On Windows KMRP's option
sliders get their own copy of the slider's table (Windows `0x0073E9D0`, 40 entries) with the
mouse move (entry 4, Windows `0x00419250`) replaced and the button down (entry 6, Windows
`0x004191D0`) wrapped, so the value is the one the thumb is drawn at
(`src/controller-native/K1SliderGrip.h`; the arithmetic, `DragValue`, is tested by
`Test-HudOptions.py`). The Mac needs the same table's address and the addresses the header
lists (`SetValue`, the thumb's border rect, the panel's pointer position) for its build. To
check: drag each slider to the end of its track and let go; it reads 100%.

## 62. HUD Size preview: Disengage in its frame

**Build and check, 2026-10-18.** The preview now draws the combat queue's backing and frame
(`LBL_COMBATBG2`, `LBL_COMBATBG3`; the table's preview flag, `K1PcHudLayout.inc` from
`tools/build_pc_hud.py`) and the word Disengage centred (`CSWGuiTextParams::SetAlignment`,
Windows `0x00415F20`, alignment 18). The table is shared; the Mac needs the alignment
routine's address if its port of `K1HudOptions.cpp` sets it.

## 63. HD font atlases rebuilt: every Windows-1252 character, no stray lines

**Build and check, 2026-10-18** (`docs/font-scaling.md`). `tools/build_font_from_ttf.py`
now reads each font place as Windows-1252, leaves control characters blank, keeps each
letter inside its own place and stops if the font lacks a character the original holds;
the 18 atlases in `assets/hd-fonts` were rebuilt with it. Nothing in code changed; the Mac
gets the new atlases with its next build of the shared assets. To check: on the Text Size
page with the New HD Font, the HUD sample reads "HUD: 0123456789" with no lines after the
colon, and a text with a euro sign, curly quotes or an ellipsis shows them.

## 64. HD Original font, the default; the HD fonts at 6x, fitted at run time

**Build, 2026-10-18; not yet seen in the game** (`docs/hd-original-font.md`,
`docs/ingame-text-options.md`). What the Mac needs:

- **A third font set.** `assets/hd-original-fonts` (36 files, from
  `tools/build_hd_original_fonts.py`) is the new style, stored in the bank as
  `kmrfho00` to `kmrfho17` in place of `kmrfpc` (Original Sharpened, retired;
  `tools/build_original_fonts.py` no longer writes it). The bank's font version is 4.
- **The style numbers and default.** `FontStyle` 0 is (Old) HD Font, 1 (New) Original
  HD Font, 2 Original Font; a missing or invalid value means 1 (it meant 0). The
  legacy `OriginalFont=0` means Old HD, anything else or nothing HD Original. Labels:
  "(New) Original HD Font", "(Old) HD Font".
- **6x atlases, fitted.** Both HD sets are baked at 6x (`assets/hd-fonts` too; it was
  3x). `ApplyTextPreferences` takes the reference height as Old HD's `fontheight` times
  3/6 (single precision) and resamples each HD atlas to the drawn size (`FitAtlas`:
  each new texel the area average of the old ones it covers), setting `texturewidth`
  to the new width. A port that draws the 6x atlas unfitted gets text sampled down from
  six times its size.
- **The bank's caption measurement** (`shared_font_txi`) now models HD Original's TXI
  at the default size, since that is what the module hands the blend helper by default.
- **`HD_FONT_BAKE_SCALE` is 6.0** in `tools/prepare_universal_resources.py` (only a
  resolution with no font scale set of its own uses it).
- **Old HD's `fnt_d16x16` and `fnt_d10x10b` are Arimo**, baked from the repaired TXI
  (`stock_txi` in `tools/build_original_fonts.py`) as `fnt_d16x16b`'s twins, in
  `assets/hd-fonts` and in every font scale set (`tools/build_font_scale_sets.py`).
  Rebuild the Mac's scale sets for those two names; the runtime then sizes them as
  `fnt_d16x16b`.

To check: a fresh `swkotor.ini` opens the Text Size page with (New) Original HD Font
selected; menu text then matches the original's letters and line lengths; at 100%
text on a large screen it is sharp.

**Superseded in part (2026-11-03):** the font choices and style numbers here are replaced by item 129.

## 65. The action description at the text size; the Xbox action box as tall as the tallest action

**Build, 2026-10-18; not yet seen in the game** (`docs/controller-xbox-hud.md`).
`KmrpTextIdealHeightK1` (`K1TextLayout.cpp`) no longer measures the HUD's action
description (`CSWGuiMainInterface +0xA1D4`) at the original text size: the
`hudDescription` exception and its frame code are gone, so `SetActionDescription`
sizes the label and its background to the text at the size chosen. In
`K1XboxHud.cpp`, `TallestDescription` remembers every action name the row has shown
this session and measures each with the description label (set as its text,
`CSWGuiText::GetIdealHeight`, the label's text put back); when the label's width or font
metrics change, all of them are measured again. The box is as tall as the tallest, never
smaller during a session, and the description is centred in it. A Mac port of either file
needs both changes together: without the first the box stays at the 50% size, without
the second the box changes height from action to action. (Until 2026-10-19 this sentence
stood after item 67, where an insertion had pushed it.)

## 66. From the pad to the mouse at once; HUD Size up to twice; HUD sliders with a pad

**Build, 2026-10-19; not yet seen in the game.**

- **The pointer guard.** `MouseIsBeingUsedK1` (`K1XboxControls.cpp`) passed over
  every pointer movement while any pad had been held in the last 1.5 s
  (`ControllerHeldRecentlyK1`, now removed), so the change from the pad to the mouse
  waited up to 1.5 s. It now passes over the pointer only while a Steam Controller or
  Steam Deck (SDL vendor 0x28de, a translator presenting one included) is held, within
  300 ms (`ControllerTypesByItselfK1`). The Mac has its own copy of the old rule:
  `PadHeldRecently` in `macos/patches/kmrp-controller/backend_sdl.cpp`, used by
  `MouseIsBeingUsed` in `prompts.cpp`; it needs the same change (item 45 above names the
  second and a half).
- **HUD Size.** `MostFactor` in `K1HudOptionsPolicy.h` is 2.0 (was 2.5): 100% draws a
  part at twice its normal size. Shared with the Xbox HUD's sizes.
- **The page's sliders.** `ShowHud` in `K1HudOptions.cpp` gives a slider no left or
  right neighbour, as the Text Size page does; the engine's left and right then move it
  and keep the focus on it.

## 67. KMRP's option pages with a pad; the entry buttons' A

**Build, 2026-10-19; not yet seen in the game.** The controller module exports four more
functions (`tools/build_controller_kpatch.py`, `functions()`): `KmrpPadInUseK1`,
`KmrpGlyphLetterK1`, `KmrpPadFocusSkipK1` (`K1NativeJoystick.cpp`) and
`KmrpPaintGraphicsEntryPromptK1` (`K1XboxControls.cpp`, Advanced Options' A badge
`kmrpa_optgfxadvn` on KMRP's two entry buttons, which are its size). KMRP's pages find
them by name (`K1OptionsPad.h`): the Text Size page has Link above the sliders and opens
on it; the HUD Size page has two tabs, a middle button for the other tab, Link above
side-by-side rows and the preview alone on the right. Both pages handle B (0x28), Y (0x2A)
and (HUD Size) X (0x29) in their input handler, keep those buttons off the pad's focus and
show glyph labels `kmr<family>rm<b|y|x>` beside their captions. A Mac port of the pages
needs its controller module to answer the same four names.

**Also (2026-10-22).** The controller module exports `KmrpControllerConfirmHeldK1` (8830c6b)
too, which the Text Size page asks: a fifth name beside the four above.

## 68. The size search finds the largest size that fits

**Build, 2026-10-19; mock tests pass, not yet seen in the game.** `KmrpTextFit::Fit`
(`src/controller-native/K1TextFitPolicy.h`, shared by both platforms) walks down from
the chosen size in steps of 1/128 to the first size that fits, then refines between it
and the step above; halving takes over only below 13% of the chosen size. It used to
halve until something fitted and bisect below that, which assumes that whatever fits at
one size fits at every smaller one. Native wrapping breaks that: the line breaker
(Windows `0x0045A2F0`) sums glyph advances truncated to whole pixels while the fit
measures the fractional drawn width, so a line the breaker fills may overrun the box by
a few pixels at one size and fit at a slightly smaller one. At 1440x1080 a subtitle
that needed four lines was drawn on one line at about a third of the text size (the
maintainer's capture); with the 2.25 `fnt_d16x16` metrics and a 1368x150 box the old
search gave 0.46 where 1.34 fits, the new one 1.34, within 3% of a 20,000-step scan in
every case simulated. The Mac has no text fitting yet (item 57; `macos/` has no copy of
the search, checked 2026-10-19); building item 57 on the shared header brings this. Test:
`testing/regression/Test-TextFitPolicy.py` (the islands case fails with the old search).

## 69. Xbox-style HUD: the name bar grows with a long name

**Build, 2026-10-19; not yet seen in the game.** In `K1XboxHud.cpp` (Mac:
`macos/patches/kmrp-controller/xbox_hud.cpp`, the block that sets `kMenuNameBackground`
and `kMenuHealthBar` from `fromName`), a name label taller than its row
(`Scale(kNameHeight, ...)`) makes the frame taller by the difference: the frame label's
fill is emptied and `KmrpXboxHudBarsK1`, at the start of the target menu's draw, draws
the top slice `kmrx_miindic1ft` (`et` for an enemy) down to row 32 of the frame's 64,
`...fm` stretched over the extra height and `...fb` under it with `LBL_MENUBG`, in the
frame label's colour and alpha, calling `ClampBoundTexture` after each (the engine's
wrap drew a dark line at both joins without it); the health bar and its background move down by the
difference; the speech box's top (`+0x1A4`) is set every frame to its layout top plus
the combat strip's shift plus the difference (`g_layout.bubbleTop`). The six textures
come from `tools/build_xbox_hud_art.py` (`target_bar_slice`, entries in `DRAWN`), so a
Mac package built from that table's `NAMES` carries them; one that lists the drawings
by hand needs the six added.

## 70. Text Size and Font: the right-hand column inside its frame

**Build, 2026-10-19; not yet seen in the game.** `K1TextOptions.cpp` places the font
choices and the previews from `LB_DESC`: it keeps their left (a 32nd of the list's width
in) and now ends them as far inside the frame's right line as they start from its left
one, the frame being 23/86 of the list's scrollbar width (`LB_DESC +0x110`) left of the
list and ending 13/86 of it short of the scrollbar's strip (the HUD Size page's
measurement, item 67). Until then they ended a 32nd of the width short of the list's
right edge, over the strip, and ran past the frame at 1440x1080. With no scrollbar width
the old rule stands. A Mac port of the page needs the same; `macos/` has no copy of it
yet (checked 2026-10-19).

## 71. Dated builds and Upgrade in the installer

**Build, 2026-10-19; Windows installer only.** The Windows installer now carries the
date of the commit it was built from (CEST, from git; `build_kmrp.ps1`, `BuildStamp`
in `src/patcher/KpmEdition.cs`), records it in the game's manifest, and compares it
with an installed KMRP's: an older one gets Restore Original and Upgrade side by
side, which reinstalls with the settings chosen now; a newer one is never replaced.
If the Mac installer replaces an existing install, it can use the same rule: the
commit's time is the same on every machine, so a Mac and a Windows build of one
commit carry one date. Details in [patcher-ui-build.md](patcher-ui-build.md), *Build
dates*.

## 72. Windows keeps its cache too, and goes two steps further

**Build, 2026-10-19; seen in the Windows test game.** `src/controller-native/K1RuntimeAssets.cpp`
now follows the Mac's `assets.cpp` design: a cache under `%LOCALAPPDATA%\KMRP\cache\<build>\`
with `store\`, `sets\<W>x<H>\` (marker beside each, built under a working name and
renamed), per-run link folders, a run lock, and the stale-cache removal. Two differences
the Mac may want:

- **The cache's folders are registered as they are** when the player's Override has none
  of their files (`OverrideHas`), and link folders are made only otherwise. A change of
  size then costs a registration and nothing else (35 ms on the maintainer's PC, against
  555 ms for linking a set's 1,271 files). The adapted party roster goes into a small
  folder of its own registered after the set, so it is searched first.
- **The blend helper is given the reference metrics** (`ReferenceTxi`: dialogfont16x16 in
  HD Original at the default text size, the TXI the build gives it,
  `build_native_assets.shared_font_txi`), so a set is the same at every text size and
  the helper's files match the build's. The Mac gives the helper whatever fonts the set
  folder holds.

Windows also keeps fitted fonts (`fonts\`, one file pair per style, font and size) and
makes the five largest display sizes ahead on a background thread (`Prebuild`); the Mac
has no runtime font fitting. (Since item 73, every size the display offers, not the five
largest.)

## 73. The art pack, and every size made at install: the Mac does the same

**Build, 2026-10-19; Windows tests pass, not yet seen in play.** The maintainer, the same
day: "Mac must adapt this new bank and whole process as well." On Windows the art left
the module: `kmrp.dll` went from 108.8 MB to 0.7 MB, and the art is a file beside it, the
art pack `kmrp-assets.pack` (55.9 MiB, against 108 MiB as XPRESS), which the installer
carries and writes into the game's `patches` folder. The installer then makes the common
files and every size the display offers that KMRP covers, with the fonts in use at each
height, before the game first starts. What the Mac needs:

- **The format is shared.** `tools/kmrp_pack.py` writes it (`write_pack(path, groups,
  objects, table_key)`, KMRPAK01, documented at the top of the file): the same groups and
  objects as the Mac's bank (KMAST002), so `macos/tools/make_kmrp_assets.py` can call it
  with its own groups, the (0, 1) and (0, 2) groups included. Small files are compressed
  together, one LZMA stream a size; large ones alone; images first through a filter
  (TGA: green taken from red and blue, then the MED predictor; DXT in a TPC: endpoints
  and indices regrouped), each undone exactly.
- **The decoder is shared.** `src/controller-native/K1AssetPack.cpp` and `.h`, plain C++
  with no system calls, and the LZMA SDK's `LzmaDec.c` (`third_party/lzma-sdk`, public
  domain, compiled as C). `assets.cpp` would read the index at start (`ReadHeader`,
  `ReadIndex`), a block when one of its files is needed (`Unpack`, then `Unfilter`), hold
  each file against its SHA-256, and keep blocks of several files unpacked while a set is
  made (Windows keeps up to 48 MiB, `Decode` and `ForgetUnpacked` in
  `K1RuntimeAssets.cpp`). Its identity, the SHA-256 of everything after its field, is the
  build's `KMRP_ASSET_BUILD`; the module refuses a pack of another build.
- **The pack beside the module.** Windows' KPM removes only the modules in `patches`, so
  the pack outlives KPM switching the patch off and on. The Mac needs a place its KPM
  equally leaves alone. Without the pack the module makes nothing and says so in its log;
  the patch alone is no longer the whole of KMRP (the maintainer's choice for the smaller
  installer, "option 2").
- **Every size made at install.** The blend helper and the game-art helpers keep their
  state in globals, so Windows runs workers, each a process: copies of the installer
  started with `--prepare-art`, each loading the module with `KMRP_PREPARE` in its
  environment (its `DllMain` then leaves the process alone) and calling its export
  `KmrpPrepareAssets(game, share, shares, step, context)`; worker 0 also makes the common
  files. Half the processor's threads, at most six. Measured on the maintainer's PC, 19
  sizes and the common files, the game on a hard disk: with the cache on the NVMe SSD 83 s
  with one worker, 33 s with four, 25 s with six, 24 s with eight; with the cache on a hard
  disk 167, 122 (two), 94 (four) and 98 s (eight). The Mac installer could run its module
  the same way in a small host program, or the helpers as programs side by side.
- **A set is made with less reading.** For a listed size the blend helper now runs first
  and the pack's files are written over its output, so only the files left to the helper
  are held against the index (`BuildSet`); nothing is read back after writing, the bytes
  having been checked when unpacked. This cut the common files from 13 to 5 s.
- **Restore Original removes the pack and the cache** (`%LOCALAPPDATA%\KMRP\cache`). An
  install over KMRP keeps the cache, so a reinstall of the same build makes nothing again.
- **What the window shows meanwhile** (the maintainer's design, 2026-10-19): the progress
  text short ("Unpacking KMRP's art…", then "7 of 19 resolutions ready…"), and the time
  left on a line of its own under the button, at its right ("37 s left"), from the
  moment the install starts and counting down a second at a time, never up: first from
  the pace measured for the kind of drive the cache is on, with a margin, then from each
  worker's own, the slowest deciding (`InstallClock`). The Mac can ask the same of its
  drive (solid-state or not). The
  art has 22 to 99% of the bar. Details in [patcher-ui-build.md](patcher-ui-build.md), *Main-window
  flow*. The Mac installer would show the same.

Tests: `testing/regression/Test-NativeAssetsBank.py` reads the pack, with
`asset_pack_harness.cpp` (portable: the test builds it with clang on the Mac);
`Test-AssetPrepare.py` the preparation (Windows); `Test-InstallerPatch.ps1` the pack and
the cache in an install and a restore.

## 74. Modern Driver Compatibility left out where it cannot run: not on the Mac

**State, 2026-10-19: n/a.** On Windows the installer now leaves K1DC out on a PC that lacks
a function its two files import (Windows 7), since there it would keep the game from
starting, and shows the Advanced Settings tile off and disabled with "Needs Windows 8"
([third-party-driver-compat.md](third-party-driver-compat.md), section 3). The Mac installs
no K1DC and no `dinput8.dll`, so there is nothing to take over. If the Mac ever offers an
option that only some systems can run, the same tile (disabled, an amber note giving the
reason, the saved choice kept) is the pattern to copy.

**Correction (2026-11-03, `ddf8697`):** the above stopped being true on Windows. Windows 7 and 8 now get K1DC 2.0.1's standalone build, the tile stays on, and there is no "Needs Windows 8". Nothing changes for the Mac.

## 75. Marked Empty Containers, and Advanced Settings that scrolls: the Mac needs a port

**State, 2026-10-19: not on the Mac.** Windows installs ShaeMyName's K1 Marked Empty
Containers (issue 43) as a further patch, on by default: KOTOR Patch Manager 0.7.1's own
`K1MarkedEmptyContainers.kpatch`, unchanged, whose one replace hook at `0x00685E69`
(in `CSWGuiTargetActionMenu::UpdateNameLabel`, the call to `SetNameLabel`) appends
" (empty)" to the hovered object's name when it is a placeable with no items. Its 141
bytes call four functions of the Windows 1.03 executable by address
(`CSWCObject::GetServerObject`, `CSWSPlaceable::GetItemCount`, `CExoString::operator=`,
`SetNameLabel`) and read `CSWCPlaceable`'s vtable and the server placeable's `+0x324`,
which `GetItemCount` itself tests first (read as whether it has an inventory). The Mac game is another binary, so the Mac would need the same
logic at the Aspyr build's addresses, as it has its own port of High FPS Fixes
(`macos/patches/high-fps-fixes`). ShaeMyName's permission covers KMRP; a Mac port should
credit them the same way.

The Windows installer's Advanced Settings now scrolls (seven tiles, two rows in view, a
scrollbar drawn after KOTOR's list scrollbars, the wheel over the tiles): if the Mac
installer gains a seventh option it can follow the same look
([patcher-ui-build.md](patcher-ui-build.md)).

## 76. The original Xbox controls everywhere: the Mac's controller patch needs the same

**State, 2026-10-19: to do.** Issue 49, the maintainer's decision: "It should be classic
everywhere", with no second layout. Windows changed the controller module
(`src/controller-native/K1NativeJoystick.cpp`, `K1ButtonRemapPolicy.h`, `K1ButtonRemap.cpp`,
`K1ControllerLayout.cpp`, `K1XboxHud.cpp`, `K1XboxControls.cpp`) and the shared
tools; the CHANGELOG's entry of the same day has every row. Nothing of it was seen in play
on Windows yet either.

What the Mac's `macos/patches/kmrp-controller` needs, by what the shared tools now build:

- **The world buttons:** LB pause, RB switch ally (the game's ChangeChar), LT previous
  target, RT next target, X what A does, Y undo or (nothing to undo) flourish, B let go of
  the action bar or disengage on both HUDs, Start the menu screen used last
  (`CGuiInGame+0x2C`, opened with that screen's hotkey event `0xD1` plus the index; the
  Map when it holds none).
- **Remap names:** the keys and `Layout=Xbox` in `K1ButtonRemapPolicy.h`; a layout saved
  without that line is not read. The Mac shares the header if it builds from it.
- **Cue art:** the build now makes `kmrprb_party` (RB) where it made `kmrpr3_party`, and
  `LBL_KMRPX` beside Disengage is filled with `kmrpb_cmbt` (B) where it was `kmrpx_cmbt`.
  `macos/patches/kmrp-controller/cues.cpp` binds both tags and should show RB and B; the
  Mac's own party switch moves from R3 to RB in menus, and RB's menu event becomes the
  Journal's sort (`0x2B`), which was Back's.
- **Badges:** the Journal's `kmrpa_jrndone` and `kmrpy_jrnsort` became `kmrpy_jrndone`
  and `kmrprb_jrnsort` (`macos/patches/kmrp-controller/prompts.cpp` names the old ones,
  lines 200 and 201, and the Mac's Journal remaps must go); Pazaak's table has two new
  ones, `kmrpa_pzkend` and `kmrpy_pzkstand`.
- **Pazaak's table:** X plays the focused card, A End Turn, Y Stand, LB flips the focused
  card, End Turn, Stand and the flip buttons off the pad's focus, and the "X Play Hand
  Card" line made at run time (Windows offsets and addresses in K1NativeJoystick.cpp's
  Pazaak section; the Mac's are its own).
- **The pause notice:** Windows shows the button Pause is on (LB) in the standard drawing.
  The lighter RT, `kmr?rt_pause`, is still built for the Mac's `xbox_hud.cpp`
  (`kPauseGlyph`); when the Mac moves to LB too, `tools/build_controller_assets.py` can
  stop making it.

**How to check:** each row of the CHANGELOG's table with a pad; the Controller Layout
screen's captions; a layout saved before opens on the defaults.

**Also (2026-10-22), not in the text above:** LT also leaves free look; Back and R3 send
nothing in menus; RB's scroll of a computer terminal's text in a conversation keeps working
through a description of its own; the screen's eight new caption strings (see
`K1ControllerLayout.cpp`) come with it; and Pazaak's A and X swap (item 44).

## 77. KMRP's files in one folder: the Mac should do the same

**State, 2026-10-20: to do.** The maintainer: "we shouldnt clutter the folder like this".
On Windows everything of KMRP's own that was loose beside the game is now in a `KMRP`
folder in the game folder: the logs in `KMRP\logs`, the restore backups in
`KMRP\backups`, the manifests, the controller's settings (`KMRP\controller.ini`, the
remap and the HUD style) and KOTOR Patch Manager's licence in `KMRP`. The CHANGELOG's
entry of that day has the table. The installer moves an earlier install's files there
(`KmrpFolder` in `src/patcher/KmrpPatcher.cs`); the game modules write their logs there
and move an old `kmrp-controller.ini` themselves (`KmrpLogPath` and
`KmrpControllerSettingsPath` in `src/controller-native/KmrpOptions.h`).

What the Mac needs: `kmrp-mac.sh` and the Mac's modules to put their own files in the
same `KMRP` folder of the game's data folder, with the same names, and to move an
earlier install's; `macos/patches/kmrp-controller` reads its settings and writes its
logs there. **How to check:** after an install over an old one, nothing of KMRP's is
loose beside the game, and the remap and the HUD style survive.

## 78. Movies in a 16:9 area, and Bink with GDI: what applies to the Mac

**State, 2026-10-20: to check.** Windows fits every movie inside a 16:9 area of the
screen (the `.kmv` fit stub, `tools/build_movie_aspect_fit.py`): at 3440x1440 a 2.35:1
story movie is 2560x1088 where it filled the screen; a movie at least as wide or as tall
as the screen still fills it. The maintainer chose it for ultrawide screens; the Mac's movie fit should follow if it fills the height too.
Windows also makes Bink draw with GDI (`0x00405734`, `00` to `02`) for issue 48, black
startup movies on Windows 7 with a Radeon, with `original-movie-mode=1` in
`configs\kmrp.ini` as a fallback. Those two are about Windows' Bink and DirectDraw and
do not apply to the Aspyr build. The same evening Windows stopped the renderer rebuild
and screen-mode change after every movie (`RestoreResolutionFromMovie`'s 640x480 pair at
the game's size, and the start-up anti-aliasing rebuild taken before the movies): if the
Aspyr build rebuilds its renderer after a movie too, the Mac should do the same. **How to check:** a story movie on an ultrawide Mac
screen has bars on all four sides.

## 79. A Default button on the Controller Layout screen as it opens

**State, 2026-10-20: to do** (item 60's screen; `docs/controller-layout.md`, "The screen,
state by state"). The maintainer asked for a Default button on the Controller Layout
screen. On Windows the view, before Remap, now has (Y) Default, (X) Remap and (B) Back,
three across as while remapping. Default there asks first, in the box Unsaved Changes
uses, with the title "Default Layout", the lines "Every action goes back to its Xbox
button." and "Replace your saved layout?", and (A) Default and (B) Cancel; Default saves
the default layout as Save does (`Layout=Xbox` and the ten keys) and goes back to the
view. Default is grey and does nothing while there is nothing to put back, in the view
and while remapping. Nothing in `K1ButtonRemapPolicy.h` changed (`Mapping::IsDefault` was
already there); the change is the screen's (`K1ControllerLayout.cpp`: `Mode::Default`,
`canDefault`, `askDefault`, `useDefault`).

The same day the maintainer asked that the first install of 1.6 start on the classic
layout and later installs keep what is saved. Windows needed no change for it (the
CHANGELOG's entry says why); the Mac holds if its installer, like Windows', writes the
controller's settings file only when it is absent and its restore keeps a changed one.

On 2026-10-21 Back's caption "Solo mode" was seen drawn into Start's "Last menu / Close
menu" at 3440x1440; the Windows screen now moves the two apart as it lays itself out
(`layoutRemap`: Start's only as far as RT's glyph allows, Back's the rest). If the
Mac's screen centres both over their glyphs too, it needs the same.
**How to check:** with a saved layout, Default and then Default in the box gives the
Xbox layout and a grey Default; Cancel changes nothing; the two captions above the
diagram do not touch.

**Also (2026-10-22).** The controller events log gets `remap-default-ask` and
`remap-default-saved` lines.

## 80. Remapping in a table

**State, 2026-10-21: to do** (items 60 and 79; `docs/controller-layout.md`, "The
table"). The maintainer: "make it a table thats easier for the user to understand".
On Windows the Controller Layout screen still opens on the drawing, and Remap swaps it
for a table: heads Action and Button; one row per action, in `kActionNames` order, its
name and its button's prompt picture (`kmr?rm<code>`), a dot when the button is not
the action's own, an orange "?" and an orange name when it has none; under a line the
five that stay, Move, Camera, Action bar, Menus and Solo mode, grey, with the
drawing's own picture of each control and a padlock. Rows are actions, so a row is
given a button through `Mapping::Assign` in `K1ButtonRemapPolicy.h` (shared, already
tested); `Editor`'s waiting rows are the drawing's rule and are no longer used. The
table's size comes from the room between the heading's hairline and the help line
and from the names measured in the screen's font. **How to check:** Remap shows the
table in the drawing's place; A on Undo or flourish then RB gives RB on that row and
an orange "?" on Switch ally's; Close shows the drawing again.

The same day, after the maintainer's screenshot of the table: Remap opens only while a
pad answers (Windows: `KmrpPadPresentK1`, the flag the pad read sets), with Remap grey
and the help line "Connect a controller to remap its buttons." in orange otherwise; and
the "(A) Change button" hint is a footer button, first of four, (A) Change, (Y) Default,
(X) Save, (B) Close, all one size from the longest label (the view's three the same
size). **How to check:** with the pad unplugged Remap is grey and says why; while
remapping the footer shows four buttons whose labels clear their glyphs.

## 81. A round o in the Original HD Font

**State, 2026-10-21: to do** (`docs/hd-original-font.md`, "The body and light fonts'
o"). Windows' HD Original atlases now draw the o, ò ó ô õ ö and ø of the bold text and
console fonts as wide as they are tall (`tools/build_hd_original_fonts.py`, `RoundO`);
the light fonts keep their narrow o (they had the round one for a few hours). The small
menu fonts' o is a box with round corners and their letters keep the original's gaps. The atlases are in
`assets/hd-original-fonts` and the art pack is version 6: the Mac takes the same files
and pack. **How to check:** "before" in a conversation has a round o.

## 82. The HUD font's black outline

**State, 2026-10-21: to do** (`docs/hd-original-font.md`, "The HUD font's black
outline"). The HD Original `fnt_console` atlas now has a black ring round every letter,
as the original has: white letters over black, so it is the first HD atlas whose colour
is not all white. The Mac's font fitting must resample every channel of an atlas with
colour in it, as Windows' `FitAtlas` does for `fnt_galahad14`, not alpha alone, or the
ring comes out white. Same files: `assets/hd-original-fonts/fnt_console.tga` and the
art pack. The letters themselves are now drawn from geometry
(`tools/hud_font_geometry.py`, the same day): the Mac takes the same atlas. **How to
check:** the HUD's credits over a bright part of a map have a black outline, and the 4
is open at the top.

## 83. The stick's vector never longer than 1 at the engine

**State, 2026-10-21: to do** (`docs/controller-native-path.md`, "Deadzone"; issue 46).
The engine turns the character at `turnMin + (turnMax - turnMin) * (1 - r)`, r being
speed over maximum, which is negative past r = 1.11: a stick vector longer than that
turns the character away from the stick and keeps it turning (the circling and drift of
issue 46). Windows' hook that skips `Vector::Normalize` for the stick
(`NativeJoystickSkipNormalizeK1`) now scales a vector longer than 1 back to 1. The Mac's
stick path needs the same bound wherever its vector reaches the engine's `Control`
unnormalised, besides the unit-circle buffer fix of 2026-10-15. **How to check:** run on
one diagonal and switch to the other without letting go; the character turns straight
across, never the long way round.

## 84. Free look looks up and down

**State, 2026-10-21: to do** (`docs/controller-native-path.md`, "The camera"; issue 45).
In free look (input class 4, camera mode 5) the right stick's Y now drives the free-look
camera's pitch rate through the engine's own `CSWCModule` routine (Windows `0x0063FDB0`,
negated; the camera clears the rate every frame, so it is set every frame the stick is
held). The Mac's camera bridge needs the same call at its build's address. **How to
check:** press R3, push the right stick up: the view tilts up and stays there when let go.

## 85. The galaxy map navigates itself, and the action row has one lit place

**State, 2026-10-21: to do** (issues 57 and 56).
- The galaxy map (`CSWGuiInGameGalaxyMap`, dispatcher `0x00695980` on Windows) answers
  Left/Up and Right/Down itself with `PrevPlanet`/`NextPlanet`, which fill the planet's
  description. Windows now lets the D-pad's codes through on it (the list of screens that
  navigate themselves); the Mac's focus layer must stand down on it the same way.
  **How to check:** on the Ebon Hawk's galaxy map, D-pad right changes the planet's name
  and description together.
- The Xbox-style action row is drawn from the slot the HUD holds as its active control,
  even while another screen (the status summary after a fight) has the input. Drawing it
  from "the slot with the input's focus" lit the first place as well as the engine's
  slot. **How to check:** focus a slot during a fight; when "Experience Points Received"
  comes up, only that slot is lit.

**Also (2026-10-22).** With `debug-logs=2` the Xbox-style action row's state is written to
`kmrp-controller-events.log` whenever it changes (the focused slot, the target's kind and
lists), drawn from the slot the HUD holds (`KmrpHeldActionSlotK1`).

## 86. A shop's list widened by its rows' real height (issue 61)

**State, 2026-10-22: changed in `macos/patches/kmrp-assets/layout.cpp`, not built or run.**
`ListWider` took the usual row's height from the list's row-height field (`+0x368` on the
Mac), which the game writes only once rows are organised, so when a panel had just loaded it
held leftover memory: a large value made the store's list and rows far wider than the screen
(issue 61, reported on a MacBook Pro at 2336x1460). It now uses 56 at the size's scale, the
height the store's rows are built with, as Windows does since the same day. **How to check:**
build the Mac patch, open a shop (Dantooine, by the Ebon Hawk) several times: every row
inside its box with its name in view.

## 87. The galaxy map from the game's own places (issue 67)

**State, 2026-10-22: to do.** Windows writes the galaxy map again each time a size's set
is given to the game (`AdaptGalaxyMapK1`, `src/controller-native/K1RuntimeAssets.cpp`),
with every planet and Live slot where the game's 640x480 `galaxymap.gui` has it (read
through `chitin.key`), or where a mod's 640x480 `galaxymap.gui` in Override has it, on the
same spot of the galaxy. The helper, `macos/tools/kmrp-guiadapt.c` (`KmrpGalaxyMap`), is plain C like the
swoop helper, so the Mac can call it the same way from `assets.cpp` into a folder searched
before the set and the player's override (the Mac's `PlayerHas` leaves the player's file to
the game today). The Mac game's own `galaxymap.gui` is read from its resources instead of
`chitin.key`. **How to check:** the map's planets in the game's arrangement (Dantooine
above the core, Taris to its upper right); with a 640x480 `galaxymap.gui` in override, the
map still fills its frame.

## 88. The 32-slot party roster (issue 38)

**To do on the Mac** (ad968de, 2026-10-17; `src/controller-native/K1PartyRosterGui.cpp` and
`.h`, `K1PartyRosterState.h`, `AdaptPartyRosterK1` in `K1RuntimeAssets.cpp`,
`K1RuntimeLayout.cpp`, `K1NativeJoystick.cpp`, `K1XboxControls.cpp`;
`reverse-engineering/party-roster-compatibility.md`). With KOTOR Patch Manager's Party Roster
Limit 32, the party screen is built at run time from KMRP's layout when the roster patch ships
no layout, and a layout the patch ships gets KMRP's geometry, written into a folder searched
before the set and the override folder. The pad's prompts and its 4x4 navigation use the
roster's own tags and live control ids, and empty portraits are filled through the creature's
portrait getter. `macos/` has no roster code. **How to check:** with the roster patch, the
party screen fills its frame at the Mac's size, both pages of 16, and the pad walks them.

**Also (2026-11-03, `80f9277`, F5):** the roster's portrait repair and page focus now run with KMRP alone (`KmrpCapturePartyIdsK1`).

## 89. A on a message box no longer clicks the button behind it

**To check on the Mac** (6d93283, 2026-10-13; `GuardPanelEchoK1` in `K1NativeJoystick.cpp`).
A box acts on A's press and is gone before the release; the release then reached the panel
behind it and clicked its focused button (`0x006250F0`, `0x00409E60`, `0x00418750` on Windows;
seen on Party Selection's Cancel). Windows makes such a release inert on every screen. The
Mac's `GuardChargen` (`patches/kmrp-controller/gui.cpp`) drops releases only for its own
guard. **How to check:** a message box over Party Selection, A: the box closes and the party
screen stays.

## 90. The left stick walks a conversation's replies

**To check on the Mac** (d2c172a, merged 3adb77c, 2026-10-15; `FillNativeJoystickBufferK1`).
In the dialogue class the stick's latched up or down is folded into the D-pad's bits, so the
game gets events `0x31` and `0x32` with the D-pad's press, release and repeat; the real D-pad
wins while held. The Mac registers those events for the dialogue class (`native.cpp`); whether
its stick reaches them is not known. **How to check:** in a conversation, the stick moves
through the replies as the D-pad does.

## 91. The left stick on screens that navigate themselves

**To do on the Mac** (adec405, merged 49718c9, 2026-10-16). The fold of item 90, extended to
the menu class in all four directions, for the screens the engine navigates itself
(character generation's panels, the galaxy map of item 85, lists that keep their own
direction keys), where KMRP's focus layer stands down. **How to check:** character
generation and the galaxy map with the stick only.

## 92. The pad log lists SDL's pads (issue 54)

**To do on the Mac** (a7f4224, 2026-10-21; `ReadControllerK1` in `K1ControllerBackend.cpp`).
With `debug-logs=2` the events log gets SDL's list of gamepads each time it changes, and
whether a pad that appears could be opened ("SDL lists 1 gamepad(s), first id 2", "SDL
gamepad id 2 opened in slot 4: yes"). The Mac reads pads through SDL only, so the same lines
in its controller log would answer a reconnect report the same way.

## 93. The run-time asset notes only with debug logs

**To check on the Mac** (b7c8bfe, b5cbd6a, 2026-10-19). What the module made in the
background (sets, icons, game art, the swoop model) is written to `kmrp-kpm.log` only with
`debug-logs` on; a failure is always written. Since the installer makes every size, the notes
otherwise left a log in every game folder.

## 94. The stick's vector inside the unit circle, in the buffer

**Probably done on the Mac; to confirm** (cae4531, merged 22209f2, 2026-10-15; ivy's pull
request 59). `FillNativeJoystickBufferK1` scales the stick's unit vector by the rescaled
deflection instead of the raw direction, which kept a corner's length of up to 1.41. The
Mac's `StickToAxes` (`native.cpp`) appears to scale the unit vector already: read, not
measured. Item 83 is the second guard at the engine.

## 95. Glyph buttons are hints: the D-pad never lands on them

**To do on the Mac** (2026-10-22; `KmrpPadHintControlK1` in
`src/controller-native/K1XboxControls.cpp`, `ControlIsNavigableK1` in
`K1NativeJoystick.cpp`). On every screen with a glyph table, a button whose glyph is always
shown (or shown while the focus is elsewhere, FocusFallback) works by its pad button whatever
has the focus, so the pad's focus layer never chooses it; a FocusOnly glyph marks what A
presses and its buttons stay reachable. One test in the focus layer's "can this control be
focused", from the control's panel (`+0x34` on Windows) and that panel's glyph table. The
Mac's controller patch has the same tables (`prompts.cpp`) and focus layer (`gui.cpp`). The
maintainer: "they should be non-focusable with a controller. They should be visual hints."
**How to check:** on Options, Down from Exit Game wraps to the top and never lands on B
Close; on Character, X still opens Scripts while the D-pad never reaches it.

## 96. Main menu captions in the middle of their bars

**To do on the Mac** (2026-10-22; `KmrpMainMenuBars` in `macos/tools/kmrp-guiadapt.c`,
`AdaptMainMenuK1` in `src/controller-native/K1RuntimeAssets.cpp`). The main menu's five
bars in `lbl_mmenubut` are 25 rows apart and the sets' buttons 24, so the captions drifted
up and down the bars. Each time a size's set is given to the game, Windows writes the five
`mainmenu*.gui` again with each button on its bar's rows (by `LBL_MENUBG`'s rectangle),
lifted one row of the art for the engine's low captions, into the same folder as item 87's
galaxy map; a main menu layout in the player's override is left alone. The helper is the
same plain C file as item 87, so the Mac calls it from `assets.cpp` the same way. The
maintainer: "make sure the main menu buttons are centered in the art." **How to check:**
every caption sits in the middle of its bar, New Game to Quit, within a pixel or so.

## 97. HD Original's atlases drawn from KMRP's own fonts (9f78f0e)

**To do on the Mac** (2026-10-22; [fonts/README.md](https://github.com/RayesDiyab/KOTOR-KMRP-Font-Converter/blob/master/fonts/README.md), in its own repository since 2026-11-08,
`tools/build_hd_original_atlases.py`). The 17 atlases in `assets/hd-original-fonts` are now
drawn from the KMRP Original HD fonts in `fonts/otf` (SIL OFL 1.1): straight diagonals,
sharp corners, exact rings in © and ®; their TXI files are unchanged. The Mac's font art
must take the new TGA files (whatever copies or packs them from `assets/hd-original-fonts`),
and anything that caches the art by a version must take it again (Windows raised its art
pack to 7). **How to check:** a diagonal in the menus (a V or a W) is one clean edge at a
large size, not stepped, and every menu and dialogue line sets where it did.

## 98. Controller buttons drawn from outlines (issue 68, 1279935)

**To do on the Mac** (2026-10-27; `tools/controller_glyphs.py`,
`assets/controller-glyphs/glyphs.json`, `macos/tools/kmrp-guiblend.c`). Every controller
badge is drawn from outlines at its size instead of shrinking Xelu's PNGs. For the sets the
build makes this needs nothing on the Mac: they arrive with the new badges. For a size the
build has no set for, `kmrp-guiblend.c` already holds the new drawer (`draw_glyph`) and
reads blend table version 6, so the Mac build must take the new table and helper together:
a version 5 table is refused. `testing/regression/Test-ControllerGlyphs.py` builds the
drawer on its own; on the Mac it should be built for both slices (`native_helpers.build`
does), and `Test-GuiBlendHelper.py` run as before. **How to check:** at a size the build has
no set for, a face button's letter is crisp and centred on its disc.

## 99. Controller art only in the controller (the Mac keeps it in KMRP's sets for now; b1148c9)

**For the Mac: nothing to do yet; one thing to know** (2026-10-27). On Windows KMRP's sets no
longer carry the controller's badges, cues or Controller Layout art: the controller patch,
which works without KMRP, draws and serves its own. The Mac has no separate controller
patch; its controller is part of KMRP's Mac patch and paints its buttons with the sets'
badges, so `macos/build.sh` passes `--controller-art` to `prepare_universal_resources.py`
and the Mac's sets are as before. Two guards: the Mac build stops if it would reuse sets
without badges (`--reuse-resources` after a Windows build), and `build_gui_blend_table.py`
stops on sets of which some carry badges and some do not. Windows' controller patch now
draws its badges at run time, at the size each is shown (`K1XboxControls.cpp`,
`K1DrawnBadge`, from `kmrp-glyphs.bin` with `macos/tools/kmrp-glyphs.c`, which is plain C
the Mac can compile as it is). When the Mac's controller draws
its own badges at run time, as Windows' is about to, the option can go. **How to check:** a
Mac package built from fresh sets shows badges as before.

## 100. A on the Resolution screen confirms once (Windows 2026-10-28, 0ae9175)

On Windows, A on the Resolution screen ran `OnResolutionChosen` twice: once from the
screen's own 0x27 (`CSWGuiOptionsResolution::HandleInputEvent`) and once from the focused
row's or OK's 0x27 handler, to which the screen passes the same event on. The second call
popped Graphics Options off the modal stack without the flags its Close sets; the player
saw Options while the pad's focus moved unseen on Graphics, and Graphics' badges stayed up.
Windows' fix is in its hook on that screen (`ResolveResolutionConfirmK1`,
`src/controller-native/K1NativeJoystick.cpp`): it confirms once itself and turns the event
into one nothing on the screen answers. The Mac has no hook there. **How to check:** with a
pad on the Mac, choose a resolution with A: if Options shows instead of Graphics Options,
the Mac's engine does the same, and the same fix applies at the Mac's addresses for those
two functions. Debug level 2's menu snapshots (`LogMenuSnapshotK1`) show it in one run.

## 101. Windows' controller draws every picture at run time; the Mac carries them (3bdd195 to acf3b48)

From 2026-10-27 to 28 Windows' controller patch came to draw every picture it shows at the
size its control shows it (badges, cues, the Controller Layout, the Xbox HUD's frames),
from `kmrp-glyphs.bin`, and to carry no texture. The shared `make()` in
`tools/build_controller_assets.py` therefore leaves those textures out unless
`CARRY_DRAWN` is set. `macos/tools/make_controller_assets.py` now sets it, so the Mac's
controller assets hold every picture as before. **How to check:** a Mac build's controller
files include the `kmrx_*` HUD frames, the `kmr?lyt*` Layout pictures and the cue
textures. Drawing at run time on the Mac too needs the module's sweep, scene drawing and
`macos/tools/kmrp-glyphs.c` (already plain C) at the Mac's addresses; until then the
carried textures are the Mac's.

## 102. Live Adaptive Layout: the options screens laid out at run time (e237578)

Since 2026-10-28 Windows lays out 11 options screens when a size's set is made ready, from
the player's `Override` file when it is laid out for the game's size, else from the game's
own: `KmrpLiveLayout` in `macos/tools/kmrp-guiadapt.c` (plain C, the table
`macos/tools/kmrp-livelayout-table.h` beside it), called per screen by `AdaptLiveLayoutK1`
in `src/controller-native/K1RuntimeAssets.cpp`, which writes beside the target and moves
the file over it ([docs/live-adaptive-layout.md](live-adaptive-layout.md)). **To do on the
Mac:** call it wherever `KmrpGalaxyMap` is called, with the Mac game's `chitin.key`, the
screen's name from `KmrpLiveLayoutName`, the player's `Override` file or `NULL`, and the
display's size, into the folder searched before the set; a result of 3 means the player's
file is left to the game. **How to check:** `kmrp-guiadapt live` on the Mac game's
`optionsmain.gui` at 3440x1440 gives `LB_DESC` 1780, 280, 1386, 850, and
`testing/regression/Test-LiveLayout.py` passes there (it builds the helper with clang).

**Later the same day: 14 screens.** Inventory, Equipment and Character joined, and the
helper now also fits Equipment's item list to whole rows, carries gold's text alignments,
and adds the R3 cue (`LBL_KMRPR3`, picture `kmrprb_party`) by the party portraits, as the
build does. Nothing more to call: `KmrpLiveLayoutCount` and `KmrpLiveLayoutName` list all
14. **On the Mac** the cue is drawn from KMRP's sets' own art, as the Mac's controller
assets carry it (item 99), so check the R3 cue shows on those three screens once the Mac
calls the helper.

## 103. X is OK on Advanced Graphics (Windows 2026-10-28, 80607b2)

Windows' pad presses Advanced Graphics' and Advanced Sound's OK with X wherever the focus
is, since A toggles the focused box (`PressOkK1`, `K1_OK_BUTTONS` in
`src/controller-native/K1NativeJoystick.cpp`). The shared prompt table now makes OK's badge
`kmrpx_optgfxadv` (X) instead of `kmrpa_optgfxadv` (A), so **the Mac's OK badge is gone
until** `macos/patches/kmrp-controller/prompts.cpp` names `kmrpx_optgfxadv` at 0x2598.
**To do on the Mac:** that rename, and a row in `gui.cpp`'s remap table beside "Y: Default
(settings)": `kSlotX` presses the button at 0x2598 of `CSWGuiOptionsGraphicsAdvanced`, as
`PressDefault` presses Default. The Mac has no Advanced Sound screen. **How to check:** on
Advanced Graphics, with V-Sync focused, A toggles it and X saves and closes.

## 104. Glyphs on the middle of their caption's letters (Windows 2026-10-28, d2a3b54)

Windows' badges beside a caption stand on the middle of its letters, top to bottom, not of
the caption's line or button: the maintainer saw them high on the Map screen's two left
rows. Where the letters stand in a line is read from the font's own picture, once a font
(`src/controller-native/K1CaptionInk.h`: the font is the texture, so its Bind, then
`glGetTexImage`, each character's inked rows mapped through its texture coordinates as
`CAurGUIStringInternal::Draw` maps them onto the line). **To do on the Mac:** the same
in the Mac's badge placement, with the Mac's Draw and texture read. **How to check:** on
the Map screen, the X and Square of the two left rows stand level with their captions'
letters.

Then the same day, every text centred top to bottom is drawn with its letters' middle on
its box's middle, on every screen (`CentreLetters` in `src/controller-native/K1TextLayout.cpp`,
at the string's draw: its top at +0x08 moved up by the letters' distance below the line's
middle). **To do on the Mac:** the same in the Mac's string draw hook. **How to check:**
the Map screen's two left captions stand in the middle of their bars.

The same day, a caption whose control has no art of its own goes on the middle of the box
the art behind it draws (`ArtCaptions` and `BarMiddle` in `K1TextLayout.cpp`). **To do on
the Mac:** the same, reading the panel's picture with the Mac's texture read.

Fonts and those pictures are read where the game uploads them: a KMRP hook at 0x004216F1
in `CAurTextureBasic::BuildAndStoreTexture`, just after `glImage` (`KmrpTextureUploadedK1`),
from the texture's OpenGL name at +0x58; never through the engine's `Bind`, which binds
nothing while textures are locked. **To do on the Mac:** the same point in the Mac's
texture upload.

**Also (2026-11-03, `56962b6`, THR-6):** a list here only grew; its rows now go with their control. Keep that in mind when porting.

## 105. Close in one place on every in-game screen (Windows 2026-10-28, 8ddb433)

The in-game menu's Close and the button beside it take the Character screen's rectangles
on every screen, at every size (`tools/menu_bottom_row.py`, run by
`prepare_universal_resources.py`; four gold files changed). **Nothing to do on the Mac**
beyond taking the new layout sets and Live Adaptive Layout table; both are shared data.
**How to check:** go through the tabs with L2 and R2: Close and its neighbour do not move.

## 106. Character creation with the pad (Windows 2026-10-28, 32b426e)

Square is Cancel on the custom and quick step lists (`PressCancelK1`, badges
`kmrpx_custcncl` and `kmrpx_quikcncl`, never focused); Attributes and Skills keep the D-pad
on their rows, Up and Down going round the list (`NavigatePointsScreenK1`); class
selection shows Select (A) beside Cancel with the pad in use, on a copy of the screen's
picture drawn with two capsules (`ClassSelectArtK1`, `UpdateClassSelectPadK1`), glyph and
word centred together on each (`KmrpBadgeCentreK1`). A button's text is set through its
CSWGuiTextParams at +0x16C, not its CSWGuiText at +0x154 (that crashed). **To do on the Mac:** the badge renames in
`macos/patches/kmrp-controller/prompts.cpp` (0x2838 and 0x1650 to the `kmrpx_` names, shown
always), the X remap rows, the points screens' navigation, and the class screen's Select.
**How to check:** a new game with the pad: Square cancels on both step lists, the D-pad
never reaches the bottom rows, and class selection shows Select and Cancel on two capsules.

## 107. The galaxy map with the pad (Windows 2026-10-28, 32b426e)

The D-pad picks planets by where they are on the map (Left and Right across, Up and Down
up or down, round at the ends) and the focus stays on the selected planet, so one planet is
lit; Travel and Cancel show A and B and are never focused (`NavigateGalaxyMapK1`,
`K1_GALAXY_MAP_PROMPTS`). The engine's own direction handling on that panel (dispatcher
0x00695980) is suppressed, as on the points screens. **To do on the Mac:** the same
navigation, the two hint badges at +0x1F24 and +0x20E8, and A treated as the panel's own
there. **How to check:** open the galaxy map on the Ebon Hawk with the pad: each press
moves one planet in the pressed direction, only it is lit, and A travels, B closes.

## 108. A pad button's release goes where its press went (Windows 2026-10-28, 32b426e)

A detour at `CSWGuiManager::HandleInputEvent` (0x0040C8E0) keeps, for each event, the
screen in front at its press (the top modal panel, or with none the last panel), and
rewrites its release to the inert 0x41 when another screen is in front by then
(`GuardReleaseTargetK1`), as the mouse's capture does. It fixes the save name popup,
which the release of the A on Save confirmed at once, and replaces the name-entry guard
on 0x006FA220 (`GuardNameConfirmK1`), which is gone. **To do on the Mac:** the same rule
at the same function, and the old name-entry guard removed if the Mac patch has it.
**How to check:** save to a new slot and over an old one with the pad: the name popup
stays up, A saves under the name typed, B cancels; character creation's name screen still
stays up after A on its step.

## 109. Pazaak's side deck screen with the pad, drawn as the Xbox drew it (Windows 2026-10-29, 32b426e)

With the pad in use the side deck screen is the Xbox's, redrawn at run time
(`UpdatePazaakSetupPadK1`, `SetupLayoutForK1`, `SetupPictureK1`): the panel's picture is
replaced by one drawn at its size over `lbl_pazaak` (each part a fitted colour and opacity:
backdrop black 0.80, left panel (36,43,64) 0.91, plates (12,11,11) 0.92, frame inside
(6,4,4) 0.86, upper box (18,19,23) 0.95, lower box (37,44,65) 1.0, Play bar (6,7,8) 1.0,
slots (40,46,65) 0.95, outlines (44,52,76)); the available cards' columns respaced for a
left panel 245 Xbox units wide, the chosen cards' two columns spaced evenly in the frame,
each card's face label (+0x1C4) and count label (`m_aAvailNum`, +0x399C) moved with it; the
title, Add Card (the hidden switch, +0x6F34), the list titles (+0x72DC, +0x741C) and Play
(+0x7108) placed in the middle column; LT and RT glyphs beside the titles. **To do on the
Mac:** the same, and the A remap and badges. **How to check:** start Pazaak with the pad:
the Xbox screen over the table, the cards solid and in their places, Y adds and removes, LT
and RT switch lists, A plays; with the mouse, the game's screen as before.

**Also (2026-11-03, `0c3ee0f`):** on the game's own 640-unit panel the third card column lay 93 units over the middle one. Where the columns do not fit, the cards keep the layout's spacing and the middle column takes what is left (`SetupLayoutForK1`, `K1NativeJoystick.cpp`). The Mac has no side deck code yet (no `SetupLayout` or `pazaaksetup` in `macos/patches`), so port this with the item.

## 110. Pazaak gameplay's four action boxes (Windows 2026-10-29, 33a3b4d)

`K1NativeJoystick.cpp` `UpdatePazaakActionStripK1` clones End Turn twice for Play
Hand Card (string 32330, X) and Flip Hand Card (32331, LB). Their boxes mirror Stand
and End Turn about the gap immediately left of End Turn. The loaded background's right action strip is
mirrored to the left; the PC legends are hidden while using the controller. Mouse
input restores the original background and legends. New badge definitions are
`kmrpx_pzkplay` and `kmrpl_pzkflip`, built from End Turn's geometry. Port the same
geometry and private texture copy using the Mac's own controls and texture APIs.
Windows verification is recorded at the end of this item. See the
[controller layout reference](controller-live-adaptive-layout.md#pazaak-gameplay-action-strip-2026-10-29)
for the formula, measured gold extents and manual verification.

Follow-up after the first Windows play-test: use `CSWGuiActivatedButton` for both
new controls so they inherit the native 0.8-second text flash and disabled colour.
Flip is enabled only for a focused +/- card (card value 12 through 17), with no
hand-selection mode in progress, and calls the card's native right-click handler.
Hide each small flip control's Draw only for controller input; changing its visible
flag in a frame update can be undone by the panel's own refresh during drawing.
Restore the mouse drawing path and preserve its native visibility. Windows mock
coverage: 4,092 card/mode/turn cases and draw delegation. This was an intermediate
build; final verification follows below.

Second Windows play-test: the press effects work. Flip's selectable bit clears
in level 2 logs, but native disabled text is still cyan `(0,0.33,0.49)` and the
badge stayed bright. Disabled new actions now use gray text `(0.5,0.5,0.5)` and a
badge multiplied by 0.4, restoring white on enable. Invalid Flip cancels an old
pulse; Play preserves the accepted press pulse after consuming the card. Both PC
Flip legends also need the mouse-only Draw policy: native RefreshDisplay can
restore their visible flags after a frame update and paint over Play. Six controls
now follow the policy (four small flip buttons, the icon and legend). New tests
cover those transitions; final verification follows below.

Next Windows correction: controller hand focus starts at slot zero, rather than
the native End Turn focus seen in level 2 logs. Left/right moves through all four
slots with wrapping, including empty ones. Preserve the played slot after native
handling, even when empty; both new actions are then disabled. For a playable
nonflippable card only Flip is disabled. Keep native per-turn restrictions, and
avoid changing mouse/modal focus or focus while native hand mode is nonzero.
See `EnsurePazaakHandFocusK1`, `NavigatePazaakHandK1` and
`PazaakHandActionEnabledK1`. Production mock tests cover the transitions.

Final Windows verification (2026-10-29): the maintainer tested the final module
in the Steam game at 3440x1440 and reported "works flawlessly". Module SHA-256
`985656DD1B8B108D2EB9CCA98142F4924980811FF7E6F0F033D49F7C985EA8F3`,
2,586,112 bytes. Production handler/focus tests, controller package checks and
relative documentation links pass. Other resolutions and controller families
remain not play-tested. The Mac port of this item is still to do.

**Also (2026-11-03, `45d1e26`):** all four captions stand on one line beside their badges, in one size. Where they do not fit, as at 800x600, the row uses `dialogfont10x10`, whose letters are drawn for that size, and scales only if that is still too wide (the room is the button's width less twice its height). The maintainer chose a real smaller font over scaling, which looked squeezed. End Turn and Stand get `KmrpBadgeCentreK1` while the pad shows, undone in `ForgetPazaakTableK1`, and the font comes back with the mouse. Windows: `UpdatePazaakActionStripK1`; `KmrpCaptionLineWidthK1`, `KmrpCaptionScaleK1`, `KmrpSetCaptionScaleK1`; `CSWGuiTextParams::SetBaseFont` 0x00415DD0; the line breaker 0x0045A2F0; the string's scale at +0x40; the font's name at the text params' +0x3C. Windows addresses: the Mac needs its own.

## 111. Class selection joins Live Adaptive Layout (2026-10-29, 6b4b17f)

`classsel.gui` is screen 45. The shared Python/C layout adds `frame` and
`frame_inclusive` rules: `(v-b)*scale+b`, with `b=-10` for positions, +20 for
dimensions, and +21 for inclusive HEIGHT. Gold ratios apply to the quantity
after subtracting `b`, then put `b` back. The first model uses the frame rule for
TOP/WIDTH/HEIGHT; the first class button uses it for WIDTH and inclusive HEIGHT.
The other 44 screens' rule tables remain unchanged.

The table also carries a mask for clearing gold's empty border/hilight corner
and edge fields. On class selection this clears 24 fields on the six class
buttons only while their art matches the game's own; a mod's art is preserved.
The C redirects field references instead of zeroing shared resref data. The
class title alignment changes from 10 to 18, using the existing alignment path.

Mouse/keyboard and controller modes share the live layout. The Windows
controller's existing Select/Cancel treatment already reads the live panel and
Cancel extents. Porting it is still item 106; calling the shared layout helper
remains item 102. The generated header and C changes in this item must travel
together. Class geometry matches all 66 sets within the existing tolerance,
exactly at 3440x1440; in-game verification of this migration is pending. See the
[layout reference](live-adaptive-layout.md) for formulas and verification.

Verified on Windows: all 45 screens against 66 sets (240,504 extent fields,
94.55% exact, 5.26% one pixel off, 459 further within existing allowances),
12,146 C/Python layout comparisons and 45 refused hires mods, including a
class-selection mod's widened button and replacement frame. The core build,
package checks and documentation links pass. No executable bytes change.

## 112. Controller-owned GUI preload during movies (2026-10-29, 6b4b17f)

Keep preload ownership in the controller patch, independent of KMRP. Windows
submits copied file paths from the movie callback and does GUI file reads,
texture decoding, class-footer composition and scene drawing on the existing
controller picture worker. The GUI thread collects completed files and performs
engine texture upload with its current graphics context. No engine or graphics
call runs on the worker. A GUI-frame fallback submits after resize or skipped
movies. Existing live geometry probes and panel-dependent Pazaak composition
remain in place.

Shared file-only readers `KmrpReadPreloadGui` and `KmrpReadPreloadTexture` are in
`kmrp-guiadapt.c` and `kmrp-gameart.c`, with their C interface in
`src/controller-native/K1GuiPreloadData.h`. The latter supports raw RGB/RGBA,
DXT1/DXT5 TPC and truecolor/RLE TGA; it reads Override, optional KMRP common art,
then the GUI ERF. The pure class-footer helper also handles the original game's
dark-blue art. KMRP can supply live GUI/common-art paths and submit HUD texture
requests, but neither is required for standalone controller operation.

HUD and text sizing belong to KMRP. Standalone controller mode must use standard
sizes even when its game INI still contains older KMRP settings. Windows now
gates its Xbox HUD size reader on `kmrp.dll` being loaded. Retain that boundary
in the Mac integration.

The Windows production-worker harness passes with native and KMRP class sources,
including callback/worker separation, repeated event deduplication, stale geometry
rejection, GUI-only resize and the sizing boundary. In-game startup performance,
GPU collection and the Mac port remain untested. See the
[controller layout reference](controller-live-adaptive-layout.md#movie-triggered-controller-gui-preload-2026-10-29)
for scope, addresses and verification.

**Also (2026-11-03, `1b3e039`, THR-7):** on Windows 64 KB is not cleared per frame on this path, and the file query runs once in 30 frames at a size already seen. Keep both when porting.

## 113. First-priority 3D preview initialization (2026-10-29, 6b4b17f)

The maintainer reports black models on the first New Game opening and, during
diagnosis, on reopening and the main menu. Windows traces show no pending
texture uploads and all three scene lights already present before the first
render. No root cause is claimed from those measurements.

`K1GuiModelPreload.h` gives the six class previews and main-menu preview first
graphics preload priority. Each actual view renders once to `GL_NONE` before
the normal visible draw, with zero local/global animation delta and framebuffer
effects disabled only for that hidden pass. Restore the original draw buffer,
time and effects before display. Optional GUI texture uploads wait for pending
models; file-only preparation continues independently on the controller worker.
Do not move engine rendering onto that worker. No KMRP dependency or standalone
sizing change is introduced.

The Windows helper and guarded model-view callback are in the controller module.
Map the corresponding Mac classes/fields and graphics owner thread before
porting; Windows addresses are not Mac addresses. The
[controller reference](controller-live-adaptive-layout.md#priority-3d-preview-initialization-2026-10-29)
records offsets, the buffered diagnostics and mock verification. The maintainer
confirmed the Windows result in Steam at 3440x1440: "it looks correct now".
Logs show each main-menu/class preview primed `0->1` with hidden output before
its visible class draw `1->2`. Other sizes and the Mac port remain unverified.

## 114. Abilities and the menu strip join Live Adaptive Layout (2026-10-29, a9419f6)

`abilities.gui` and `top.gui` bring the shared rule table to 47 screens. The
Python reference calls the build's existing row fitting and cue functions;
`kmrp-guiadapt.c` repeats them with the shared GFF append writer. Abilities fits
`LB_ABILITY` to 50-unit rows, adds the party cue and then the swap cue left of
Close. The tab strip derives both LT/RT cues from its sorted tab rectangles.
Tags, fills, sub-tab names and aspect come from the build definitions through
the generated header. Carry the header and C together when integrating item 102.

The writer now accepts each cue's tag, fill and rectangle. It preserves the
original controls/field data, chooses IDs above the highest in use and reopens
the written GFF before appending another cue. Existing cues are not duplicated;
missing controls and blocked swap placements omit the added cue. This changes
geometry for both input modes; existing controller binding/visibility and
standalone controller sizing remain unchanged. No executable sites are changed.

The [layout reference](live-adaptive-layout.md) records formulas and measured
rectangles. All 47 screens compare with 66 sets (251,856 extent fields,
94.41% exact, 5.37% one pixel off, 549 further within existing allowances;
3440x1440 identical). All 12,686 C/Python layouts, 47 refused hires files and
36 cue-mod layouts pass, as do both module builds and package checks. Native visual
verification and Mac runtime integration remain pending.

## 115. Gameplay and Feedback Options join Live Adaptive Layout (2026-10-29, a9419f6)

The shared table now has 49 screens, adding `optgameplay.gui` and
`optfeedback.gui`. Gameplay repeats `build_controller_layout.py` `add_entry`:
clone Keymapping as `BTN_KMRPLAY`, derive the step from Mouse, lift all three
buttons by half the step. Without Mouse use half-even `round(height*1.175)`;
with an existing entry skip insertion and lifting. Retain custom border, fill,
hilight, font and alignment. The native template has only a localized STRREF:
the C writer must append its new `TEXT` string field and clear STRREF in the
clone, leaving the original caption intact. The new `ENTRY_*` constants are
shared with the existing builder through the generated header.

Feedback changes only its `LB_OPTIONS` prototype height after ordinary layout,
using the existing single-precision `row_height` rule. Vanilla's 43 becomes 64
at 1080p and 86 at 1440p. Keep prototype left/top/width, including a mod's own
values; use the mod's height as input rather than hardcoding 43. Missing fields
skip only the unsupported step. This preserves the prior prototype-fitting
correction. Both input modes use these layouts; existing controller bindings
and standalone sizing remain unchanged. No executable sites change.

The focused regression passes all 66 sets (7,392 extent fields, 95.22% exact,
3.98% one pixel off, 59 further within existing allowances; 3440x1440 identical),
540 C/Python layouts, two refused hires files, 36 existing cue-mod layouts and
36 option-mod layouts. See the [layout reference](live-adaptive-layout.md) for
formulas and measured coordinates. In-game visual checks and Mac integration
remain pending.

The full 49-screen regression also passes: 259,248 extent fields against 66 sets,
94.44% exact, 5.33% one pixel off, 608 further within the unchanged allowances;
3440x1440 identical. All 13,226 C/Python layouts, 49 refused hires files and
both 36-case mod suites pass. Both Windows module builds, package regressions
and the controller preload regression pass; no live install was performed.

## 116. The row-fitted lists join Live Adaptive Layout (Windows 2026-10-30, 0e4274b)

The shared table now has 58 screens, adding `computer.gui`, `container.gui`,
`ftchrgen.gui`, `journal.gui`, `pwrlvlup.gui`, `scriptselect.gui`,
`skillinfo.gui`, `store.gui` and `upgradeitems.gui`. `kmrp-guiadapt.c` repeats three
more build steps after the gutters, in the build's order: Script Selection's
`LST_AIState` PADDING centred in its art's frame (`centre_rows_in_frame`), the
Journal's row template for six rows (`fit_rows_to_list`), then, after the existing
`ROW_LISTS` fits, the Container widened for its Give Items caption
(`widen_container`, split out of `fit_container_to_caption`).

**What the Mac must do.** The Container needs the caption width, so there is a new entry
point, `KmrpLiveLayoutPrompts(key, name, source, width, height, out, prompts)`, where
`prompts` is the size's `kmrp_prompts.txt` (its `kmrpx_contgive` row, the width the
build measured and `kmrp-guiblend` already reads). `KmrpLiveLayout` stays, calling it
with no manifest, which leaves the Container unwidened. When the Mac adopts live layout
(item 102), pass the set's own manifest, as Windows does from `AdaptLiveLayoutK1`. The
CLI takes it as `live KEY NAME W H OUT [SOURCE|-] [PROMPTS]`. No executable sites change.

The nine screens pass against all 66 sets (32,736 extent fields, 91.36% exact,
8.31% one pixel off, 110 further within the allowances; 3440x1440 identical) and
2,430 C/Python layouts. Two checked allowances are new (Script Selection's PADDING
follows its own list's rounding; a Feats row count crossed by the rounding pixel at
2880x1864); the [layout reference](live-adaptive-layout.md) section 6 has both.
Not seen in the game yet.

## 117. Pause notice and party selection join Live Adaptive Layout (Windows 2026-10-30, 94259de)

The shared table now has 60 screens, adding `pause.gui` and `partyselection.gui`;
neither needs a step of its own, so `kmrp-guiadapt.c` is unchanged apart from the
generated table. **What the Mac must do** when it calls live layout (item 102): skip
`partyselection.gui` while its 32-slot roster adapter has written the file, as
`AdaptLiveLayoutK1` does on Windows (`managedPartyRoster`), or the live layout would
replace the roster's pages. The Mac's pause adapter, if it reads the file's margins
like Windows' `Pause`, needs nothing. Both pass against all 66 sets (pause 1,056
extent fields, 91.10% exact; party selection 10,560, 92.25% exact, 10 further within
the allowance), 3440x1440 identical.

## 118. The tooltips join Live Adaptive Layout (Windows 2026-10-30, 94259de)

The shared table now has 65 screens, adding `tooltip6x4.gui`, `tooltip8x6.gui`,
`tooltip10x8.gui`, `tooltip12x9.gui` and `tooltip16x12.gui`. No step of their own:
the generated table is the whole change, so the Mac needs nothing beyond item 102.
Against all 66 sets: 2,640 extent fields, 97.35% exact, the rest one pixel off,
3440x1440 identical; 1,350 C/Python layouts.

## 119. The HUD's combat cues: placed with the HUD, and given to a mod's HUD file (Windows 2026-10-30, 94259de)

Two changes. **(1)** `K1PcHud.cpp` places `LBL_KMRPY` and `LBL_KMRPX` beside Clear and
Disengage after placing the HUD (`CombatCueRect` in `K1PcHudLayout.h`, the packager's
`add_combat_cues` rule; its constants now come through the generated
`K1PcHudLayout.inc`). If the Mac places the PC HUD from the same table, it needs the same
three lines. **(2)** `kmrp-guiadapt.c` has `KmrpHudCues(source, out)` (CLI `hudcues`): a
mod's `mipc*.gui` with the two cues added, as the build adds them, and nothing else
changed. Windows calls it from `AdaptLiveLayoutK1` for each HUD file in Override and
writes the result into the size's folder; the Mac would do the same where it adapts the
sets. Tested: `Test-LiveLayout.py` compares it with the build's own function on the
game's eight HUD files, each as it is and in five mod-like variants (48 cases);
`hud_options_harness.cpp` checks the rule gives the shipped cues at 3440x1440. Not seen
in the game.

## 120. Main menu in live layout, a kept-shape control's centre, adapter order (Windows 2026-10-30, a314a6d)

The table now has 70 screens, adding the five `mainmenu*.gui`. **(1)** A new rule,
`aspect_centre` (number 8): `kmrp-guiadapt.c`'s `ll_layout` carries gold's correction on
such a control's centre (`build_live_layout.aspect_left`). The generated table names it
for 18 fields; the Mac gets both with the files. **(2)** Order: where the Mac adapts
a size's files, run the party roster, then live layout, then the galaxy map
(`KmrpGalaxyMap`) and the main menu (`KmrpMainMenuBars`) with live layout's output as
their input. On Windows the reverse order wrote the galaxy map over the issue 67
placement from 2026-10-28 to 2026-10-30. Measured with the C on Windows; the Mac does not
call live layout yet (item 102).

## 121. Message popup, area map and conversation box join Live Adaptive Layout (Windows 2026-10-30, 86ee647)

The table now has 73 screens, adding `confirm.gui`, `map.gui` and `dialog.gui`.
`kmrp-guiadapt.c` changes the Mac needs with it: **(1)** `LLFile.gold_size_only`: gold's
geometry at 3440x1440 only for `GOLD_GEOMETRY_EXCLUDED` files and those upstream ships
none of; `LLRow.gold_dimension`: gold's border thickness, at 3440x1440 only. **(2)** Two
steps: `ll_popup` (scale_message_popup's measured table by the font scale) and LBL_Map
from the screen's size. **(3)** Cross-file cloning in the GFF writer (`Sections.foreign`,
`ll_append_from`): the badge labels `LBL_KMRPA` and `LBL_KMRPDLG` are cloned from the
size's `kmrplayout.gui`. **(4)** A new entry point, `KmrpLiveLayoutSet(key, name, source,
width, height, out, set_folder)`: the folder gives `kmrp_prompts.txt` and
`kmrplayout.gui`; the CLI's last argument is that folder. Windows passes the set folder
from `AdaptLiveLayoutK1`. Seen on Windows at 3440x1440 ("All look right").

## 122. The C helpers open files through `kmrp-path.h` (Windows 2026-10-30, ccf4641)

A new header, `macos/tools/kmrp-path.h`, gives `kmrp_fopen` and `kmrp_mkdir`; every
`fopen` and `mkdir` in `kmrp-guiadapt.c`, `kmrp-guiblend.c`, `kmrp-gameart.c`,
`kmrp-abilityicons.c` and `kmrp-swoophud.c` now goes through them. On the Mac they are
the plain `fopen` and `mkdir(path, 0755)`, so nothing changes there, but `macos/build.sh`
must find the header beside the sources (it does: they include it with quotes). On
Windows the paths are UTF-8 and become UTF-16, for user names outside the code page. The
module's `Narrow` short-name fallback is Windows-only.

## 123. Windows' sets no longer carry the live screens (Windows 2026-10-30, 2a12c80)

Windows' art pack (`tools/build_native_assets.py`) leaves Live Adaptive Layout's 73 screens
out of every set, and `BuildSet` deletes the blend helper's copies; the 32-slot roster is
built from `KmrpLiveLayoutSet`'s `partyselection.gui`. **Nothing changes for the Mac until
its module runs live layout** (items 102 and 116 to 121): the Mac installer copies the
build's `gui-*.zip` sets, which still hold every screen. Once it does, the Mac can drop
the same files from what it installs, and should, so one file never has two sources.

## 124. The Windows controller patch cues the screens at run time (Windows 2026-10-30, 2a12c80)

New in `kmrp-guiadapt.c`: `KmrpControllerCues(key, name, source, out, donor)` and
`KmrpControllerCueScreen(i)`, with the CLI commands `cues` and `cuescreens`. Windows'
controller patch now carries only `kmrplayout.gui` and calls these for its 16 cued screens
as the game starts (`CueScreens`). **The Mac keeps carrying the 16 files**:
`make_controller_assets.py` sets `CARRY_CUED = True`. To match Windows, the Mac's module
would call `KmrpControllerCues` on each screen before giving its folder to the game, with
the patch's `kmrplayout.gui` as the donor, and then stop carrying them.

## 125. SDL started on the game's main thread, so a pad coming back is seen (issue 71, dbbbefb)

On Windows, SDL (PlayStation, Switch and Steam pads) was started by the first pad read, on
the game's movie thread. Windows tells SDL that a pad came back through a window message
handled on the thread that started it, and that thread waits between movies, so a
Bluetooth DualSense switched off by Steam's idle timer was never seen again. It is now
started on the main thread before the first movie (`K1ControllerBackend.cpp`,
`docs/controller-sdl-backend.md`); measured on Windows with `debug-logs=2`, the pad was
read again 0.3 s after Windows reported it back. **Not yet confirmed by the reporter.**

**The Mac:** `macos/patches/kmrp-controller/backend_sdl.cpp` starts and polls SDL on the
game's input thread (its line 12). The window-message cause is Windows'; macOS reports
devices to SDL through IOKit, whose notifications need a run loop. Check on a Mac that a
Bluetooth pad switched off and on again while the game runs is read again (the Mac's
`controller.log` lists pads). **Not checked on a Mac.**

## 126. A mod's copy of a file KMRP changes is merged with KMRP's change, by format (issue 79, 36bba22)

Until 36bba22 a file a mod put in Override won whole over KMRP's copy of it, on Windows as
on the Mac (item 42's `PlayerHas` leaves KMRP's copy out), so KMRP's change was lost: the
tutorial popup's sharp icons with a mod's `tutorial.2da`, the enlarged feat, power and
skill icons with a mod's icon (K1CP's 14 weapon feat icons stood small in KMRP's rows),
the swoop fix with a mod's model. Windows now makes each generated file again from the
mod's copy, the strategy chosen by the file's format, never its name
([`mod-file-inventory.md`](mod-file-inventory.md)):

| Format | Windows | Shared C the Mac can use |
| --- | --- | --- |
| any `.2da` | merged three ways against vanilla: KMRP's cells only where the mod left vanilla's, the mod's value where both changed one (logged), rows found by identity (a `label` column, a unique column, named row labels, else the number with a same-row check), the mod's rows, numbers, columns, format and `DEFAULT:` kept | `macos/tools/kmrp-2da.h` (header only), `kmrp-merge.c` (`KmrpMerge2da`, CLI `kmrp-merge 2da NAME BASE OURS THEIRS OUT`) |
| a picture made from a game picture | KMRP's transform run on the mod's picture | `kmrp-gameart.c`, `KmrpDeriveImage` (CLI `kmrp-gameart derive ...`) |
| the swoop HUD model | the chevron moved only where it is still the game's | `kmrp-swoophud.c`, `KmrpSwoopHudModel` (CLI `--model`) |

The generators now write a record of what each file is made from, `kmrp_derive.txt`, into
the folder they make (format in `kmrp-gameart.c`, `derived`): `KmrpGameArt` and
`KmrpAbilityIcons` append to it, and `KmrpSwoopHud` adds its line. **The Mac's module calls
the first two** (`assets.cpp`, line 602), so its sets get the record with no change and the
game ignores it. Windows' run time (`DeriveFromOverrideK1`, `K1RuntimeAssets.cpp`) reads
it each time a size's folders are made and remakes, into the folder searched before
Override, every listed file whose source Override has; it writes each under a temporary
name and moves it into place, as the run's folders hold hard links into the cache. The
set stamp became `art 3` so older sets are made again.

**What the Mac needs:** (1) compile `kmrp-merge.c` into the KMRP module (`make_kmrp_patch.py`
`HELPERS`, with `-DKMRP_EMBEDDED`); (2) a `DeriveFromOverride` in `assets.cpp` doing what
Windows' does, after `LinkSet`, into the run's folder; (3) the vanilla side of a merge from
`chitin.key` (`KmrpReadKeyedResource` in `kmrp-guiadapt.c`, which the Mac does not link
yet: or its own reader); (4) a new stamp, so existing sets gain the record; (5) the swoop
model only if the Mac adopts item 54's model; (6) run `Test-ModCompatibility.py` on the Mac
(627 checks on Windows: ten 2DA cases among them 40 random schemas, six picture formats,
the record, the model, the layouts; every input byte for byte unchanged). Measured on
Windows in the maintainer's game with K1CP and Sleheyron 3.4: 15 icons made from the mods'
own pictures (one a TPC), nothing switched off. **Nothing of it built or run on a Mac.**

## 127. Live Adaptive Layout on a mod's file: moves carried, line-ups kept, already-scaled files (issue 79, 36bba22)

`kmrp-guiadapt.c` and the Python reference (`tools/build_live_layout.py`) changed alike;
the Mac gets this with the C once its module runs live layout (item 102):

- **A control a mod moved** keeps the move on KMRP's calibrated place, for each field gold
  calibrates: `placed = K(vanilla) + round(R(mod) - R(vanilla))` (`ll_layout`, `ll_place`).
  The key mapping list moved 20 px gives 740 at 3440x1440; before, 435.
- **A line-up the mod made stays one**: two top-level controls at the same `TOP` or `LEFT`
  that the step above would part are placed by the rules alone, and noted.
- **A file already scaled** for another resolution is no longer refused when its canvas is
  certain (`ll_canvas`: the root fills it from 0,0, the controls cover it as the game's
  cover the game's, 2/3 to 1.5 times on each axis). The maintainer's three rules: exactly
  as made at its own size; at another, KMRP's calibration once for a control only scaled
  from the game's, the file's own placing converted for any other; where ambiguous the
  mod's placing wins and the skipped calibration is reported. The Feedback screen's
  checkbox row height is not scaled again on such a file.
- **Notes**: `KmrpLiveLayoutNotes()` returns what was decided for the file laid out last;
  Windows logs them as `[KMRP] compatibility:` lines, and the CLI `live` prints them.

`Test-LiveLayout.py` passes as before (73 screens against the 66 sets, 19,706 C/Python
layouts, 73 root-only files refused). [`live-adaptive-layout.md`](live-adaptive-layout.md)
section 3 has the rules.

## 128. `kmrp-path.h`'s library pragma only for MSVC (36bba22)

`#pragma comment(lib, "kernel32.lib")`, added in ccf4641 (item 122), is now inside
`#ifdef _MSC_VER`: clang does not know it, and `Test-GameArt.py` builds the C with
`-Werror`, so the test had failed under clang since ccf4641. On the Mac the line was never
reached (`_WIN32` only); nothing changes there.

## 129. Two fonts: Original Font and HD Font; the old HD font removed (Windows 2026-10-31, 4321723)

At the maintainer's request the Text Size and Font page offers **Original Font** and **HD
Font** (HD Original, the default; "(New) Original HD Font" until now) only.
`K1TextOptionsPolicy.h`: `FontStyle` keeps its numbers (1 HD Font, 2 Original Font), and a
saved `0`, the old HD font, reads as HD Font. Windows' art pack leaves out the old font's
atlases (`kmrfhd*.tga`, 591 KB) and keeps its `.txi` files, every style's size reference
(`FontSizes`); `ASSETS_VERSION` 9. **The Mac:** its page is item 56, not ported yet; when it
is, it offers these two choices, and the Mac's assets need not carry the old atlases
either.

## 130. An Icon Size slider for feat, power and skill icons (issue 80; Windows 2026-10-31, 4321723)

The Text Size and Font page gained "Feat & Skill Icons" (25% the game's icon, 50% KMRP's
size, 100% three times that) with a preview, saved as `[KMRP Text] IconSize`
([`ingame-text-options.md`](ingame-text-options.md)). The arithmetic is shared C,
`macos/tools/kmrp-iconsize.h`. Windows draws the icons at the size in the engine: the skill
row's and the feat and power chart row's `SetExtent` are wrapped (their vtable slots) to draw
each icon at its box's size in a centred square of the slider's size, and the engine
recipe makes the rows grow with the icons (`FieldValue`). No icon file is made per size.
**The Mac:** its page is item 56, not ported; when it is, the same two wrappers (the
the Mac's own addresses for them, as this file's other items give them) and its own row constants made the same way. Not built
or run on a Mac.

**Also (2026-11-03, `8061ac1`, GUI-2):** once the slider leaves its default, the row gives the skill icon its box and the slider sizes it; before, the two undid each other (`KmrpSkillIconOwnedK1`, `KmrpSizeSkillIconK1` in `K1RuntimeLayout.cpp`; `kSkillIcon` 0x1B4 in `K1TextRows.cpp`). GUI-3 in the same commit needs nothing: the Mac's `Relayout` in `kmrp-assets/layout.cpp` already skips with `continue`.

## 131. A cursor shown again while the pad is in use is hidden again (issue 85; Windows 2026-10-31)

Setting KMRP's hide reason (0x100) does not always hide the cursor. On Windows the engine's
HideMouse (`0x005E0070`) calls `ShowCursor(FALSE)` only when Windows says the cursor is
showing at that moment, which with no mouse plugged in (a handheld booted into Steam) it may
not be; when Steam Input's virtual mouse brings a pointer back, it stands at the park spot,
and `SetK1CursorHidden` sees the bit set and never asks again. `ReassertK1CursorHidden`
(`K1XboxControls.cpp`) now looks four times a second while parked: the Windows cursor
showing with KOTOR in front and the pointer over its window, or the GUI manager's software
cursor (`+0x274`, then `+0x24`) existing again, and calls HideMouse with the same reason
again, at most three tries in a row that change nothing. **The Mac:** the same reason mask
is in `prompts.cpp` (`+0x588`); check whether the Mac's HideMouse has the same "only when
showing" test and whether a pointer can come back while the bit is set, and add the same
throttled re-check there if so. Not built or run on a Mac.

## 132. The action bar under a bark bubble, and a D-pad press in a menu (audit PAD-4, PAD-5; Windows 2026-11-01)

Two Windows fixes the Mac needs checked, as its `hud.cpp` follows the same rules. A
`CSWGuiBarkBubble` above the HUD takes no input, so Windows' `IsGameplayHudActive` now passes
it (`K1XboxControls.cpp`): check whether `HudActive` (`hud.cpp:88`) stops at the bark's
vtable. A D-pad request is now raised only in the player's input class
(`RequestNavigationK1`), since the HUD's update does not run in menus: check the Mac's. The Mac
already presses HUD controls through their own input call (`Press`, `hud.cpp:175`), which is
what Windows changed to for PAD-1 and PAD-2, so those two need nothing. Not built or run on a Mac.

## 133. What the 1.6 audit's fixes mean for the Mac (Windows 2026-11-01)

The audit's report, section 7, holds the Mac's own findings (MAC-1 to MAC-8), which wait for the
port. These are the Windows fixes since then that the Mac should look at. Status of each is in
[`cleanup-audit-1.6-disposition.md`](cleanup-audit-1.6-disposition.md). None has been run on a Mac.

**Comes by itself with the next rebuild, as the code is shared:** `kmrp-keyed.h`, the one chitin.key
reader; a file already scaled left as made at its own size (GUI-8); `kmrp-gameart.c` surviving no
memory and a bad key; the swoop tool's shift and 64-bit sums; `kmrp-embedded.h`, which each C tool
now includes, so a signature that differs from the header stops the Mac's build too. `K1PictureKey.h`
is portable. `K1EngineAddresses.h` is Windows' addresses and not for the Mac, which has its own.

**To check and port by hand, the Mac's code being its own:**

| Windows | What to look at on the Mac |
| --- | --- |
| The Container's widening taken for the engine's at a change of size (GUI-4): `KmrpTextLayoutWidenedK1`, `KmrpTextLayoutForgetWidenedK1`; `testing/regression/runtime_relayout_harness.cpp` shows the case | **Corrected 2026-11-03:** `popup_fit.cpp` has no Container code. The Mac's widening is made in the sets (`fit_container_to_caption`, `kmrp-guiblend.c`), so there is no run-time fit to check. This applies once item 57 is ported |
| Picture lookups by hash, the list by border now one map from drawn name to picture (THR-5, GFX-07) | Whether `prompts.cpp` and `overlays.cpp` walk lists per border per frame. Measure before changing it |
| The motors stopped as a movie starts (PAD-7) | `rumble.cpp` has no movie case. The Mac's pads are SDL's, whose rumble is a 1.5 second lease, so it may stop by itself: check before adding anything |
| A Save button on the Text Size page, with a warning on closing unsaved (`K1TextOptions.cpp`, `docs/ingame-text-options.md`) | **The Mac has no text page yet** (item 56): this applies when it is ported. It should do the same. Check first whether it reloads the fitted atlases on a size change; the symptom is soft text until a restart or a change of font |
| Details of that page (`5922c1c`): `m_bForceOk` so that A answers Save, the caption's colour only through `CSWGuiTextParams::SetColor` (`K1_TEXT_SET_COLOUR` 0x00414E10), the box's two buttons one width, Save's caption on Default's line (`KmrpTextLayoutCaptionLikeK1`) | With item 56 |
| The six hints' wording (decision 6, TST-04) | The Mac's prompt table: Travel and Cancel on the galaxy map, OK and Cancel naming a save, Add card and Play setting up Pazaak |

**Not for the Mac:** the font stubs and the unread float taken out of the engine recipe (E-1, E-2; `WINDOWS-PARITY.md` has the Mac's own), the rumble table's removal (R-1; the Mac never had one), the applier's old
edition (E-3), the offscreen frame, and all of the installer's changes, which are in the table below.

**Also (2026-11-03):** `kmrp-file.h` and `kmrp-image.h` (`d5cbc4f`) and GUI-1's limits in `ll_clone_struct` (`75c1ed6`) are shared C and come with the next rebuild, so they belong with the changes that need nothing. None of them has been compiled by the Mac's build yet.

## 134. The press that skipped a movie, and the slot's icon (audit PAD-9, PAD-3; Windows 2026-11-02)

**PAD-9, needs checking on the Mac.** The game does not poll input during a movie, so a press that skipped one and was still held at its end went out again as a fresh press on the next screen. Windows now holds it back until it is released: `K1PadCarry.h`, `g_padCarry` in `K1NativeJoystick.cpp`. `gameplay.cpp`'s movie hook reads the pad too. See whether the Mac's first poll after a movie does the same, with the level 2 style log of a press and its class.

**PAD-3, nothing to do.** Windows sent A to the slot's frame, which has no 0x27 handler, from 2026-11-01 until 2026-11-02. The Mac's `hud.cpp` already presses `kSlotLabel`, the icon.

## 135. Descriptions for three Graphics Options rows (Windows 2026-11-02)

**On the Mac today only Advanced Options applies:** its HUD Size and Text Size rows do not exist yet, and `kmrp-layout/options.cpp` has no description code. `EntryDescription` in `K1HudOptions.cpp`: on a change of focus to HUD Size, Text Size and Font or Advanced Options, the game's own SetDescription (`0x006DEE40`) lays the box out for Grass, whose text is tallest, and the row's words replace it. The Mac needs the same with its own address.

## 136. Brightness, the Container's badge and the pause notice (Windows 2026-11-02)

**Brightness.** The Mac has no offscreen frame and no K1DC, so nothing is needed today (`897a41d`). If it ever gets one, any function a patch can reach through a driver lookup bypasses a redirection of opengl32: hand out the redirected ones from the lookup too.

**The Container.** `K1TextLayout.cpp` now keeps one and a half lines each side of the widest button caption, not half a line, so the badge has room at large text sizes (`ba4015f`). This is the run-time fit, which the Mac lacks until item 57; the widening in its sets is unchanged.

**The pause notice.** Xbox HUD, `K1XboxHud.cpp`: where one line has no room between the name frame and the minimap, the box stands under the frame at its drawn width, in two lines (`3817905`). The clear edge of the frame's art is a 44th of its width on each side.

## 137. A saved display mode the display no longer has (issue 92, Windows 2026-11-02)

(`c28d7f4`.) `K1DisplayModePolicy.h` holds the rules and no platform code, and `testing/regression/Test-DisplayModePolicy.py` tests them. `KmrpSettleSavedDisplayMode` in `K1RuntimeResolution.cpp` feeds it the modes and writes the keys. The Mac needs the same with its own list of modes, before the game reads its settings.

## 138. The pad lost to a pointer nobody moved, at low resolutions (Windows 2026-11-02, 0c3ee0f)

The engine puts the pointer back at the screen's centre and the pad's parking puts it at the top. At 800x600 that jump is 284 pixels, under the 300 that counts as placed by a program, so each pad press handed the menus back to the mouse and hover took the focus. Windows: `MouseIsBeingUsedK1` in `K1XboxControls.cpp` now ignores a jump with no sideways movement to the middle of the screen at the centre's height or the parked height (`K1_SCREEN_WIDTH`, `K1_SCREEN_HEIGHT`, `K1_PARKED_CURSOR_Y`).

**The Mac has the same fault, read not run:** `macos/patches/kmrp-controller/prompts.cpp`, `kMouseTeleport = 300` and `kParkedCursorY = 16`, with no exception, and the same sum applies to any height up to about 632. Which low sizes a Mac can reach was not checked. **To check:** at a low size, press the pad in a menu with the mouse untouched: the focus must stay.

## 139. A set's marker counts its files (Windows 2026-11-01, e3c7a90)

A set's marker now records the folder's file count and bytes, so a file taken out of the cache is made again. Windows: `Contents`, `Complete` and `Build` in `K1RuntimeAssets.cpp`.

**The Mac has the old fault:** `macos/patches/kmrp-assets/assets.cpp`, `Complete` compares the stamp's text only and `Build` writes the stamp only. **To check:** delete one file from a built set and start: it must be made again.

## 140. A failed art helper retries before the set is sealed (Windows 2026-11-01, f29e522)

When an art helper fails with the game's files present, the set is used but not sealed. The next two starts try again, and the third failure seals it, counted in a `.tries` file. Windows: `BuildSet` and `Build(seal)` in `K1RuntimeAssets.cpp`.

**The Mac has the old fault:** `assets.cpp` logs the failure and `Build` seals, so one failure stays for good. **To check:** make the helper fail once: the next start must try again.

## 141. Check: a held button when the input object is rebuilt (audit PAD-6; Windows 2026-11-01, 53ce379)

An input rebuild no longer clears `lastButtons` (`EnsureNativeJoystickK1`), which replayed a held button as a new press and lost its release.

**Not known on the Mac, read not run:** `macos/patches/kmrp-controller/native.cpp`, `KmrpControllerTick`, clears `g_heldDigital` and `g_sentAs` when the input object changes, and the engine rebuilds it after a movie, while `g_pad.buttons` is kept. So a held button may be sent again. The Mac has no remap suppression flag. Goes with item 134. **To check:** hold a button through a movie's end and through Options, release it, and read the log for a second press.

## 142. Check: the mouse turning the camera while the pad is in use (Windows 2026-11-03, 7afa0f2)

Reported from SteamOS with a DualSense through Steam Input: A, B and Y turned the camera a little at each press, and so did leaving a menu with Start. A cursor resting at a screen edge was the cause. `UpdateCamera` turns the camera for it, and `RotateCamera` only stores that turn in camera+0x10C for the camera update later in the frame. So `FeedNativeCameraK1`, with the pad in use and the right stick at rest, now calls `RotateCamera(0, 0)` after it, as the engine does at `0x006039CA` when input is suppressed. Touching the mouse or keyboard hands the camera back.

**Not known on the Mac, read not run:** `FeedCamera` in `macos/patches/kmrp-controller/gameplay.cpp` returns under the deadzone with no such reset, and the Mac turns the camera through `AcclTurnCamera`, not `RotateCamera`. Whether its cursor can turn the camera this way has not been checked. **To check:** with the pad in use and the real pointer at the right edge of the screen, press A, B and Y and leave a menu with Start: the camera must not move.

## 143. Modded Font, and a font from Override fitted to its size (Windows 2026-11-08)

KMRP fits its own HD fonts' six-times atlases to the size in use; a font a mod puts in `Override` (the KMRP Font Converter writes the same six-times atlases) only had its metrics scaled, so the game loaded the whole atlas and shrank it at every draw. Windows now fits one that `Override` has as an uncompressed 32-bit `.tga` with its `.txi`, no `.tpc`, larger than drawn, from the mod's files into the cache (`fonts\ovr-<name>-<id>-<size>`, `<id>` FNV-1a over both files' sizes and write times) and links it into the fonts folder in its place. And the fonts in `Override` are a third choice on the Text Size and Font page, **Modded Font** (`FontStyle` 3), shown only while `Override` has a font and chosen by itself when the set there is new (`[KMRP Text] ModdedFonts`), a later choice kept across starts; Original Font and HD Font then show KMRP's own over `Override`'s. The fonts folder's names are fixed once the game is given it, so a style change only relinks. `OverrideFontFitted`, `OverrideFontSet`, `ApplyTextPreferences` in `K1RuntimeAssets.cpp`; `Initialize`, `Save` and the row in `K1TextOptions.cpp`; `K1TextOptionsPolicy.h`; tested by `Test-OverrideFontMetrics.py` and `Test-TextOptions.py`. The rules and wording are in [ingame-text-options.md](ingame-text-options.md) section 3.

**The Mac has the old behaviour, read not run:** `LinkFonts` in `macos/patches/kmrp-assets/fonts.cpp` skips every font `OverrideFont` names, so the game reads it from `Override` whole, and the Mac's page has two choices. The Mac's `FitAtlas` and `CachedFont` are already there to build the same thing on. **To check:** put a converted font in `Override` at a 1080-line window: Modded Font appears and is chosen, `fonts/ovr-*` appears in the cache, the text is as sharp as KMRP's own HD Font; HD Font shows KMRP's font, and stays chosen after a restart.

## 144. Check: keyboard and mouse after the startup movies (Windows 2026-11-11, uncommitted)

Sometimes, after the startup movies, Windows' game took no keyboard or mouse input until it was
minimised and brought back. The maintainer saw it in vanilla and in KMRP. The cause is in the
Windows build's movie player: each movie plays in a window of a separate movie thread, and that
window takes any loss of activation, including activation passing to the game's own render
window, as the player leaving. At the end of the list the movie thread posts
`WM_ACTIVATEAPP(0, 0)` to the render window (`0x00405CCB`). When the game's thread takes that
message from its queue after the render window already has the foreground again, it switches
input off while the game is in front, and nothing switches it on until the foreground changes.

Windows now drops that one message when the render window is the foreground window and not
minimised: a `WH_GETMESSAGE` hook on the game's thread, `KmrpInstallMovieActivationFilterK1` and
`FilterPostedActivation` in `src/controller-native/K1MovieActivation.cpp`, installed once from
`NativeMovieWindowOpenK1` in `K1MovieWindow.cpp`, in `kmrp.dll` only. No executable byte and no
hook table entry. A player who really leaves during a movie is not in front, so the message goes
through as before. The whole reading, with every address, is
[movie-activation.md](../reverse-engineering/movie-activation.md). **Built, not run in the game.**

**Nothing to port, read not run.** The race needs two threads with a window each and a posted
message between them, and the Aspyr build has neither, as far as KMRP's notes go: its movie loop
(`0x1000139e4`) runs inside the game loop and takes its events from SDL through its own callback
(`0x1000152d8`; the comment above `KmrpMovieFrame` in
`macos/patches/kmrp-controller/gameplay.cpp`). Whether Aspyr's build makes a second window or
thread for a movie, or reacts to the app losing focus during one, was not read in `KOTOR_Exe`;
no Mac executable was at hand for this item. **To check:** start the game ten times with the
mouse and keyboard only, letting the startup movies play out on some starts and clicking through
them on others. At the main menu the mouse must move the highlight and a click must open a menu,
every time, without a Cmd-Tab away and back. Then Cmd-Tab away during a startup movie and come
back: the game must take input again. If input is ever lost, read what `KOTOR_Exe` does when the
app resigns active during a movie before porting anything: the Windows filter is Win32 only and
does not carry over.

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
a reading of `macos/` against Windows' code and the reconstructed `CSWGuiFeatsCharGen`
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

## 151. The PC HUD's combat queue in the game's order (issue 125) (Windows 2026-12-06)

KMRP's 3440x1440 HUD, `assets/override-3440x1440/mipc210x7.gui`, had `LBL_QUEUE1` and
`LBL_QUEUE3` swapped (1616 and 1680), so the next queued action stood furthest from the current
one. The two left edges are swapped in place (QUEUE1 1680, QUEUE2 1648, QUEUE3 1616), and
Windows' `K1PcHudLayout.inc` is generated again from it. **What the Mac needs:** the Mac's
sets come from the same file through `prepare_universal_resources.py`, so a rebuild of its sets
brings it. **How to check:** queue three actions; the next one stands beside the current one.


## 152. Mines joined to the grenades on the Xbox-style HUD (issue 113) (Windows 2026-12-06)

The Xbox-style HUD's third place showed the target's grenades while it offered any and the
character's mines otherwise, so mines could not be chosen in a fight. Windows'
`KmrpXboxHudListsK1` (`K1XboxHud.cpp`) now joins the mines (the fourth personal list) to the
end of the target's grenade list while it has entries, with `JoinList`, as the medical items
are joined. **What the Mac needs:** the same join where the Mac's Xbox HUD builds its lists, if
it shares the place. **How to check:** in a fight with grenades and mines, the third place lists
both and a mine is laid.


## 153. A badge dimmed while its button is disabled (issue 110) (Windows 2026-12-06)

Windows' `SyncK1BadgeOverlays` (`K1XboxControls.cpp`) now dims a badge label every frame
while its button's enabled bit (bit 3 of the control's flags at `+0x44`, which
`CSWGuiControl::SetEnabled`, `0x004176A0`, writes) is clear, with Pazaak's shade, 0.4
(`KmrpPromptDimK1`). Level-up's first screen disables Back and its B was bright. **What the Mac
needs:** the same check where the Mac syncs its badge labels. **How to check:** level up with a
pad; B is dim on the first screen.


## 154. X confirms the party selection (issue 111) (Windows 2026-12-06)

Windows adds `{K1_PARTY_SELECT_PANEL_VTABLE, 0x28B0}` to `K1_OK_BUTTONS`
(`K1NativeJoystick.cpp`), so X presses OK from any focus, and the badge is `kmrpx_ptyok` (X,
shown always) in place of `kmrpa_ptyok` (A, on focus). **What the Mac needs:** the same row in
the Mac's OK list and, in `macos/patches/kmrp-controller/prompts.cpp`, `{0x3400,
"kmrpx_ptyok", Variant::None, ...}` (BTN_DONE); the badge comes from
`build_controller_prompt_textures.py`. **How to check:** party select with a pad: A adds or
removes, X confirms from any focus, B backs out.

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
(`Test-AtlasCompact.py`): built with clang it must write the same files as on Windows. In play: English text unchanged, the Options list's rows one under another as in 1.6.0 (oblong packing laid them over each other); a Polish or Russian `dialog.tlk` shows its letters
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

## Windows-only changes from 1.5 to 1.6 (nothing for the Mac)

| Change | Commit | Why not the Mac |
| --- | --- | --- |
| KMRP's own XPRESS decoder, no `cabinet.dll`; the game found under Wine; the DPI record restored at another path; the `%TEMP%` copy of `kmrp-sdl3.dll` | 1c40997 | Windows, Wine and Proton installers |
| XInput loaded at run time, not linked | 9fee5e4 | Windows 7 |
| A Linux pad's own key (`KEY_BACK`) not keyboard use; the Gamepad layout notice | 8f60e46 | Linux's kernel driver and Wine |
| K1 Modern Driver Compatibility 2.0.0; left out on Windows 7 (both superseded: 2.0.1, row below) | b5cbd6a, f0ca54c | the Mac ships no K1DC or `dinput8.dll` |
| One chitin.key reader for the C tools, `kmrp-keyed.h` (S-8, GUI-7) | 2026-11-01 | none needed: shared C, comes with the next rebuild. `kmrp-gameart` now reads only the resource's bytes, not the whole BIF |
| Live Layout leaves a file already scaled alone at its own size (GUI-8, decision 5) | 2026-11-01 | none needed: shared C, `kmrp-guiadapt.c`, comes with the next rebuild |
| The manifest written first with an `incomplete` row, files by rename, a rollback that reports, a damaged record refused, the game running or a second installer refused, Repair (audit INS-02 to INS-10) | 2026-11-01 | `kmrp-mac.sh` already records first, checks each installed file for `status` and has `refuse_if_running`; it shares none of this code |
| An upgrade keeps `swkotor.ini`; Restore Original goes key by key; installing over 1.0 works (audit INS-01, INS-11) | 2026-11-01 | `kmrp-mac.sh` already restores key by key and refuses an install over an install |
| The frame drawn offscreen and shown when finished, always (`K1OffscreenFrame.cpp`); NVIDIA's present method no longer set by the installer or the module (`K1RuntimeNvidia.cpp` deleted), and an older install's value removed | 81dac75 | NVIDIA's layered present path and opengl32's hot-patch form are Windows; the Mac has neither |
| Hardware mipmaps where only K1DC's emulated ATI extension turned them off (`CorrectHardwareMipmapsK1`); level-2 frame timing and sampler (`kmrp-frame-timing.log`) | 0e4274b | the Mac ships no K1DC; the sampler uses Windows thread APIs |
| Bink drawn with GDI (`0x00405734`), the `[Movies]` 640x480 mode, feature bit 8 | 4a1cd73, 3ab7a87 | Windows' Bink and DirectDraw (item 78 says what applies) |
| The NVIDIA profile's manifest path, the installer's two registry views, the installer's scrolling Advanced Settings page | b5cbd6a, f0ca54c | Windows installer and drivers |
| The KMRP Font Converter (`font-converter`) | 34dfabb | a Windows program |
| OTF fonts of the HD Original font (`tools/build_hd_original_otf.py`) | 34dfabb, 2a76531 | written to `build/`, not shipped |
| 1.5.1's version and update-check self-test | 7999a0c | Windows installer |
| The Xbox manual, typography credits, `dialogfont32x32` note | 489c4d0, 57b2aa1, 7024b9c | documents only |
| Windows' compatibility mode turned off when patching (issue 39) | 8cc57d8 | a Windows setting the Windows installer clears |
| The build reuses unchanged steps and compiles on every core; the 66 resolutions made side by side, Python fingerprinted by its code | e178462, 8f72955 | `build_kmrp.ps1`; the Mac builds with `macos/build.sh` |
| The native Linux installer, an AppImage (issue 76), and the start size from the monitor's own modes under Gamescope or desktop scaling (issue 72); the installer's portable core split out of `KmrpPatcher.cs` (`InstallCore.cs`, `InstallPlatform`) | 2e28473, d86713f, 6dc8c25 | Linux and Proton; the Mac installer is its own (`macos/`) |
| KMRP's fonts kern (pair kerning in `fonts/`) | 8a6fa87 | the font files only: the game's atlases are drawn glyph by glyph and come out as before (CHANGELOG), so nothing in the Mac's assets changes |
| The Save Editor, now KMSE in its own repository; the Font Converter's own folder | ec98f1c to 3615c7e, 3fac29d, 87547b0 | separate programs, not KMRP |
| README coverage and cover image; `.gitignore` for local tooling folders | 3fc008c, f1d0e0a, 8686a75, a0068d0, c7d015e | documents and repository housekeeping |
| Restore Original with the game running: a plain message when `dinput8.dll` is locked (issue 75, `FileGuard.Delete`) | 22f2c9b | the Mac ships no `dinput8.dll` and has its own installer |
| K1 Modern Driver Compatibility 2.0.1 as a bundled `.kpatch` on Windows and Linux, its Windows 7 and 8 build there (issue 44) | 2026-10-31 | the Mac ships no K1DC; its module is a Windows DLL |
| `kmrp.dll` built without the controller code; shared files for what both modules need (issue 82, F1) | 2026-11-01 | the Windows modules' file layout; the Mac's patches are their own sources (`macos/patches/`) |
| `glDrawBuffer` redirected so that GL_FRONT and GL_BACK mean KMRP's buffer; GL errors named at `debug-logs=2`; the offscreen frame's copy checked and `window-drawn=1`; K1DC's lookup handed the redirected copy functions | 2bd8d6f, 397129c, 897a41d | `K1OffscreenFrame.cpp`: the Mac has no offscreen frame (no `glBindFramebuffer` or `glDrawBuffer` in `macos/patches`) and no K1DC |
| Debug log of each movie's geometry | 9895ab2 | `K1MovieWindow.cpp`: the Mac has no movie fit |
| The all-users compatibility mode read from the 64-bit registry view | 44752e6 | Windows setting |
| `--apply` moved out of the installer to `testing/reference` | dd1a626 | Build and installer. Mac comments naming `ResolutionPatch` stay right as a name |
| The keystroke path and the preview module removed | cadbace, cac345e | Windows code the Mac never had (read: none in `macos/patches/kmrp-controller`) |
| A failed preparation stops, not repeating on every resource lookup (THR-2) | 4ef6081 | The Mac's `Register` runs at the override call and on a real change of size, not per lookup. Judged from the commit message and the files named, the diff was not read |
| Worker exceptions caught, 32-bit pointer range, `wcscat` replacements, applier fixes (THR-3, MEM-01 to 05, GFX-02) | 75c1ed6 | The Mac is 64-bit with no picture worker thread, and its `g_hud` is checked against the manager's list |
| The offscreen frame's log names Wine or Proton as the reason it is not used | 346b059 | Log text under Wine and Proton: the Mac has no offscreen frame |
| The Linux installer makes the art ahead under Proton (`kmrp-prepare.exe`, `ProtonArt.cs`) | 2026-11-03 | the Linux installer; the Mac's installer makes its own art |
| The Proton worker windowless, its progress read from files; progress counting shared as `ArtProgress.cs` | 2026-11-03 | the Linux and Windows installers; the Mac's `bin/kmrp-prepare` is its own |
| A crash record in `KMRP\logs`: `kmrp-crash.log` and a minidump (`K1CrashRecord.cpp`, [`crash-record.md`](crash-record.md)) | 2026-11-15 | Windows' exception filter and minidumps. macOS already keeps a crash report of its own for every crash (Console, Crash Reports), which item 147 asks for |
| The four step icons drawn from vectors, now the standard on every installer (the maintainer, 2026-11-04: "should be standard now on windows and linux and mac") | dd5487b (Linux), 2026-11-04 (Windows) | **The Mac installer must do the same.** `macos/installer-app/main.m` draws `folder`, `shield`, `monitor` and `tools` from PNGs (`Art`, `InkBounds`). Draw `src/patcher/icons/<name>.svg` instead, copied into the app's Resources: each holds only `<g>` and `<path>` with absolute M, L, C and Z, and fill, stroke, stroke-width, stroke-linecap and fill-rule on the path or its group. The rules, as in `UiTheme.DrawVectorIcon` (`src/patcher/KmrpPatcher.cs`) and `Ui.Vector` (`src/installer-linux/MainWindow.cs`): the art's ink (every point, widened by half its line) fills the 56.3% box in the 64 px circle; each line's width is rounded to whole backing pixels, at least one, and every end point put on a pixel centre (odd widths) or edge (even widths), each Bezier control point moving with its own end; a filled path (the tools' outline, even-odd) is drawn where it falls. On a Retina display the backing scale is 2, so the rounding is in backing pixels. The gear and the status badges stay pictures |
| The offscreen frame under Wine and Proton, through the import slots (issue 93, `K1OffscreenFrame.cpp`, `TakeAtImports`) | 2026-11-04 | Nothing for the Mac: it has no offscreen frame |
| The cache folder made first, then looked for, so a worker that loses the race to make it keeps its share (`K1RuntimeAssets.cpp`, `Initialize`) | 2026-11-03 | Read: `macos/patches/kmrp-assets/assets.cpp` already makes each folder with `mkdir` and accepts `EEXIST`, so nothing to port |
| Back from Alt-Tab in full screen without rebuilding the window (issue 96, `KmrpFullscreenReturnK1`, `reverse-engineering/alt-tab-fullscreen.md`) | 2026-11-10 | The window procedure and `ChangeDisplaySettingsA` of the Windows build; how the Mac's build returns from Cmd-Tab was not read |
| The version raised to 1.6.0 | e763bab | Windows and Linux, as asked. The Mac's three `manifest.toml` files still say 1.5.1 |

## Working on Live Adaptive Layout (from the Codex handoff of 2026-10-29)

Merged here on 2026-10-31 from `docs/handoffs/codex-live-adaptive-layout-2026-10-29.md`,
written for Codex at `32b426e` and never committed. Its state is brought forward; the
reference for how the layout works is [`live-adaptive-layout.md`](live-adaptive-layout.md),
and [`AGENTS.md`](../AGENTS.md) is the operating contract for any agent working here.

**Where it stands (2026-10-31).** Every one of the 85 layout files is accounted for: 73 laid
out by the shared path, 2 HUD files placed by the HUD's own table, 1 laid out in code each
time, 8 never loaded with KMRP, 1 KMRP's own (`live-adaptive-layout.md`, coverage
inventory). What the note listed as left, and where it went:

| Left on 2026-10-29 | Done in |
| --- | --- |
| the 30 screens of `32b426e` seen in the game | not recorded here for every screen; `live-adaptive-layout.md` says per batch what was seen |
| `classsel.gui`, a width-affine rule | `6b4b17f`, the `frame` rules (item 111) |
| `dialog.gui`, `pause.gui`, `partyselection.gui`, `statussummary.gui` | `94259de`, `86ee647` (items 117, 121); `statussummary.gui` is laid out in code (Run-time code) |
| the screens with build steps (Abilities, the tab strip, Gameplay and Feedback options, the message popup, the area map, the container, the row-fitted lists) | `a9419f6`, `0e4274b`, `86ee647` (items 114 to 116, 121) |
| the HUD, the main menu and tooltip variants | `94259de`, `a314a6d` (items 118 to 120) |
| the live screens out of the sets | `2a12c80` (item 123) |
| a mod's moved controls and already-scaled files | `36bba22` (item 127) |
| the Mac calling `KmrpLiveLayoutSet` | **open** (item 102) |

**The pieces.**

| Piece | What it is |
| --- | --- |
| `tools/build_live_layout.py` | The rules, the table and the Python reference layout. `FILES` lists the screens laid out at run time; it writes `macos/tools/kmrp-livelayout-table.h`; `--check` verifies the table is current. |
| `macos/tools/kmrp-guiadapt.c` | The C that applies the rules to a parsed `.gui`, for the Windows module and the Mac. |
| `src/controller-native/K1RuntimeAssets.cpp` | Calls `KmrpLiveLayoutSet` when a size's folders are made (Windows' module, `kmrp.dll`). |
| `testing/regression/Test-LiveLayout.py` | The run-time result against every one of the build's 66 sets, and Python against C, a mod's file included. Needs `build\kmrp\resources`, `build-inputs\vanilla-gui` and clang on `PATH`. |
| `testing/regression/Test-ModCompatibility.py` | A mod's moved, lined-up and already-scaled files (since 2026-10-31). |
| `build-inputs/vanilla-gui/` | The game's own layout files, from `chitin.key`. |
| `assets/override-3440x1440/` | Gold: KMRP's hand-checked 3440x1440 layouts the ratio is taken from. |

**For each change:** edit `build_live_layout.py` and `kmrp-guiadapt.c` together, run
`python tools\build_live_layout.py`, then its `--check`, then `Test-LiveLayout.py` and
`Test-ModCompatibility.py`; update `live-adaptive-layout.md`'s counts and sections,
`CHANGELOG.md` (Unreleased) and, if the Mac needs it, a numbered item here.

**Building and installing one module for the maintainer's test** (AGENTS.md rule 5):
`cmd /c src\controller-native\build_native_runtime.cmd` builds
`build\native-runtime\kmrp-native.dll`, which is `patches\kmrp.dll` in the game. With the
game closed: copy the old file to `KMRP\backups\<name>.before-<what>-<date>`, copy the new
one in, rewrite its row in `KMRP\kpm.manifest` (`file<TAB>patches\kmrp.dll<TAB><SHA-256>`;
a stale row makes Restore strand the runtime), and report both hashes. A new hook also
needs its row in the game's `patch_config.toml`, and the art pack `patches\kmrp-assets.pack`
must be the build's (compare the hashes on every swap).

**Traps found** (2026-10-29, still true):

- PyKotor's `get_struct` and `get_list` return copies: an edit through them is silently
  lost. Use `acquire`.
- `optionsmain.gui`'s `LB_DESC` at 3440x1440 must be gold's 1780, 280, 1386, 850; any
  difference means the ratio or the table is wrong.
- `KMRP\logs\kmrp-kpm.log` with debug logs on says "live layout: N screens laid out for
  WxH", and since 2026-10-31 names what it decided for a mod's file (`[KMRP] compatibility:`).
- Controls in one column may differ by a pixel (`pazaaksetup.gui`'s `BTN_AVAIL00` at 52,
  `BTN_AVAIL01` at 53): group by tolerance, never by exact x.
- The controller patch moves controls on some screens at run time (Pazaak's side deck,
  class selection, the galaxy map's buttons) and always reads the live rects; check such a
  screen with the pad after changing its file.
