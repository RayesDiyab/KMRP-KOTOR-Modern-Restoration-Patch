# KOTOR Patch Manager patches beside KMRP

**Kind:** reference, measured on 2026-12-07 (issue 127). It says, for every patch in KOTOR
Patch Manager's own catalog, whether to install it beside KMRP on Windows, and why. Held to
[`documentation-standard.md`](documentation-standard.md).

**Short version for players.** KMRP already contains the 4 GB fix, the three memory fixes,
a movie fix and an Alt-Tab fix: leave KPM's versions of those unticked (KPM refuses them
anyway, because KMRP lists them as conflicts). If you turned on High FPS Fix in KMRP's
installer, leave **Post-Combat Movement Fix** off. If K1 Modern Driver Compatibility is on,
leave **Cube Map Fix** and **Soft Shadows Fix** off. Never install a second copy of a patch
KMRP's installer already put in (Marked Empty Containers). Everything else shares no bytes
with KMRP; most of it has not been played beside KMRP yet. On the European build 514081
that the Polish translation, KGMP and Allard's Russian translation install, no KPM patch can
be added at all: KPM's app does not know that executable, and KMRP installs there with its
own runtime alone ([build-514081.md](build-514081.md)).

## 1. What was compared, and how

**KPM's side.** The `Patches` folder of `LaneDibello/Kotor-Patch-Manager` at `760e923`
(2026-12-05, release 0.8.2): 75 patch folders, 42 of which support a Windows KOTOR 1 1.03
executable (CD, GOG or Steam). Each patch's `manifest.toml` and every `*hooks.toml` it
runs on those executables (a hooks file's `[metadata] target_versions`, or the manifest's
versions when the file names none, as KPM 0.8 reads them).

**KMRP's side**, everything KMRP's installer can put in:

| Part | id | Spans | Bytes | Where they come from |
| --- | --- | --- | --- | --- |
| KMRP | `kmrp` | 135 | 873 | the engine recipe's runs, the large-address flag, every hook site of the patch, the module's own sites among them (`tools/check_kpm_overlaps.py`). Counted by `tools/kpm_compat_matrix.py` against the same `760e923` catalog on 2026-12-08, with the Abilities step's label detour (issue 129: `0x006F83AF`, 5 bytes); every row of the matrix came out as before. 134 and 868 until then, counted the same day with the eight hooks of the female talk table (issue 129: `0x0041E305`, `0x0041E566`, `0x0041E944`, `0x005AFF3C`, `0x005EE3BE`, `0x0062E197`, `0x006DBA14`, `0x006F07DF`, 38 bytes), every row as before; 126 and 830 until then; 123 and 809 until 2026-12-07, when the Display Mode hook at `0x005F1956` came; 124 and 811 until KMRP Reverb's 9-byte detour at `0x005EE8C9` came the same day, and 125 and 820 until its 10-byte doorway blend detour at `0x005EE8D8` came later that day (both counted by hand, not yet by the tool; no catalog patch has an address in `0x005EE000` to `0x005EEFFF`, so no row of the matrix changes) |
| Native Controller Mod + Xbox HUD | `kmrp-controller` | 40 | 247 | its `.kpatch`'s `kotor1.hooks.toml` |
| High FPS Fixes 1.0.1 (D3M0) | `high-fps-fixes` | 36 | 518 | the bundled `.kpatch` |
| K1 Marked Empty Containers 1.0.0 (ShaeMyName) | `k1-marked-empty-containers` | 1 | 5 | the bundled `.kpatch` |
| K1 Modern Driver Compatibility 2.0.1 (Synchro) | `k1-modern-driver-compatibility` | 28 | 177 | the bundled `.kpatch` |

**The measurement.** `tools/kpm_compat_matrix.py <KPM Patches folder>` intersects every
hook of every KPM patch with every span above, lists hooks within 32 bytes of one, and
reads the conflicts both sides declare. KPM's own install checks catch only two hooks at the
same start address; two hooks whose bytes overlap pass the install and fail when the game
starts, and the first failure stops every hook after it. So an overlap that nobody declares
is the thing to find. **There is none**: every overlap below is declared by one side.

What the tool cannot see: two patches that change the same behaviour from different
places. Those were found by reading what each patch does (section 3).

## 2. The matrix (Windows)

"Shares bytes" and "Next to" are measured. "Played" says whether the pair was run in the game.

| KPM patch | id | With KMRP | Shares bytes with | Next to (within 32 bytes) | Why |
| --- | --- | --- | --- | --- | --- |
| 4GB Memory Patch | `4gb-patch` | **Built in, leave off** | KMRP (1) | | KMRP sets the same flag; declared conflict. On Steam the executable cannot be changed at all |
| Grass Buffer Double Free | `grass-memory-safety` | **Built in, leave off** | KMRP (2) | | the same fix is in KMRP; declared |
| Save Game Memory Leak Fix | `save_mem_leak` | **Built in, leave off** | KMRP (1) | | the same fix is in KMRP; declared |
| Texture Bucket Memory Safety | `texture-bucket-safety` | **Built in, leave off** | KMRP (2) | | the same fix is in KMRP; declared |
| Movie Patch | `better-movie-playback-v1` | **Built in, leave off** | KMRP (1) | | KMRP keeps movies in the game window and fits them itself; declared |
| Alt Tab Patch | `alt-tab-patch-v1` | **Built in, leave off** | KMRP (2) | KMRP (1) | KMRP's Alt-Tab return hooks the same code; declared |
| Map Texture Patch | `hud-minimap-map-size-fix-v1` | **Conflicts** | | | forces a 512x256 minimap draw size next to KMRP's map code (`docs/kpm-edition.md`); declared by KMRP (behaviour, no shared byte) |
| Expanded Keyboard Control | `expanded-keyboard-control` | **Conflicts** | Controller (4) | | the controller patch hooks the same input code; declared by both KMRP patches |
| K1 Marked Empty Containers | `k1-marked-empty-containers` | **Already installed by KMRP** when that option is on | | Empty Containers (1) | same id, so KPM holds one copy. KPM's catalog now has a newer variant (a detour at `0x00685E62`) under the same id and version as the bundled one (a replace hook at `0x00685E69`); the two end and start at the same byte. Keep KMRP's or KPM's, not both |
| Post-Combat Movement Fix | `post-combat-movement-fix-v1` | **Leave off with High FPS Fix** | | High FPS Fixes (1) | section 3.1 |
| KOTOR 1 Cube Map Fix | `cube-map-fix` | **Leave off with Driver Compatibility** | Driver Compatibility (1) | | declared by Driver Compatibility, which does the same job |
| KOTOR 1 Soft Shadows Fix | `soft-shadows-fix` | **Leave off with Driver Compatibility** | Driver Compatibility (2) | | declared by Driver Compatibility |
| Borderless Fullscreen | `borderless_fullscreen` | **Built in, not needed** | | | KMRP's Display Mode row has Borderless Window, on every copy including Steam (section 3.2). KPM's works beside KMRP on GOG and CD (played 2026-12-07); a game that has it starts in KMRP's Borderless Window |
| Semi-Transparent Letterbox | `semi-transparent-letterbox` | No shared bytes | | | changes only the letterbox's alpha (read, `docs/kpm-edition.md`); not played |
| Additional Console Commands | `additional-console-commands` | No shared bytes | | | not played |
| AurPostString Enabled | `enable-script-aurpoststring` | No shared bytes | | | not played |
| Expanded Vanilla Options | `expanded-vanilla-options` | No shared bytes | | | adds menus for hidden settings through Mods Options GUI; not played |
| Fair Pazaak Turn Order | `fair-pazaak-turn-order` | No shared bytes | | | not played |
| K1 Alternate Pazaak Turn Order | `alternate-pazaak-turn-order` | No shared bytes | | | not played |
| KOTOR 1 Pazaak KOTOR 2 Speed | `k1-pazaak-k2-speed` | No shared bytes | | | not played |
| Frame Limiter | `frame-limiter` | No shared bytes | | | caps the frame rate without V-Sync (its description: V-Sync must be off); not played |
| Grass Rendering Fix | `grass-render-fix` | No shared bytes | | | not played |
| GUI Tests | `gui-test-1` | No shared bytes | | | a test patch |
| K2-Style Party Transition Rule | `k1-k2-party-transition-rule` | No shared bytes | | | not played |
| Security and Demolitions XP Rewards | `k1-security-demolitions-xp` | No shared bytes | | | not played |
| Security Spikes | `k1-security-spikes` | No shared bytes | | | not played |
| Skill Points INT Modifier Fix | `k1-skill-points-int-mod-fix` | No shared bytes | | | not played |
| Max Level Increase | `level-up-limit` | No shared bytes | | | not played |
| Mods Options GUI | `mod-options-gui` | No shared bytes | | | custom options screens for mods, which KMRP lays out at run time like any `.gui`; not played |
| More Appearance Body Variations | `appearance-model-tex-columns` | No shared bytes | | | not played |
| Numbered Dialogue Replies Past 9 | `replies-past-9` | No shared bytes | | | not played |
| Party Roster Limit 32 (beta) | `party-roster-limit-32-k1` | No shared bytes | | | KMRP has a layout for its 32-slot screen (issue 38); not played this time |
| Placeables 2DA Row Limit Expansion | `more-placeables-in-2da` | No shared bytes | | | not played |
| Max Planets Limit Increase | `planets-limit` | No shared bytes | | | not played |
| Referenced Model Stealth Fix | `referenced-model-stealth` | No shared bytes | | | not played |
| Saber Throw Flight SFX | `saber-throw-flight-sfx` | No shared bytes | | | not played |
| Lane's KotOR Script Extender | `script-extender` | No shared bytes | | | not played |
| ShipBuild False | `ship-build-false` | No shared bytes | | | not played |
| Stores: 2500-Credit Confirmation Threshold | `store-confirm-threshold-2500` | No shared bytes | | | use one of the two store patches |
| Stores: No Confirmation Prompts | `store-confirm-no-threshold` | No shared bytes | | | use one of the two store patches |
| Shader Debug | `shader-debug` | No hooks for Windows | | | a shader debugging module; not played |
| Snake | `snake` | No hooks | | | a module alone, run by Additional Console Commands |

Which executables each patch lists (CD, GOG, Steam) is in the tool's output; several list
only GOG and CD.

**Not for KOTOR 1 on Windows** (29): the KOTOR 2 patches, and five for the Mac's KOTOR 1:
`k1-stray-bug-fixes-patch`, `k1widescreenpatch`, `mp3-playback-fix`, `k1_shader_fixes` and
`anti-crash-prophylactics`. KMRP's Mac package already carries all five
(`macos/third_party/kpm-patches`), so on the Mac they are not installed a second time.

**Linux and Steam Deck** run the Windows game under Proton, so the Windows table applies.

## 3. Findings beyond the bytes

### 3.1 High FPS Fixes already has a post-combat movement fix

High FPS Fixes 1.0.1 replaces `0x00623B54` to `0x00623B9B`, the code that lets a held
forward key move the player again after a combat action (its module's
`HfpsPostCombatBefore` and `HfpsPostCombatGate`). KPM's Post-Combat Movement Fix 1.10.0
replaces the next instruction, `0x00623B9C`, to fix the same lock its own way. Both can be
installed together: High FPS Fixes declares conflicts with `post-combat-movement-fix` and
`post-combat-movement-fix-nodelay`, but KPM's catalog calls the patch
`post-combat-movement-fix-v1`, so KPM does not stop the pair. What they do together was not
played. **Use one.** With KMRP's High FPS Fix on, that is High FPS Fixes' own. (Reported here
for issue 97; the id is D3M0's to add.)

### 3.2 Borderless Fullscreen, played beside KMRP (issue 95)

The patch is one 5-byte change at `0x0044DC0C`: the windowed game's window style
`0x02CF0000` (title bar and frame) becomes `0x90000000` (`WS_POPUP | WS_VISIBLE`). It needs
`FullScreen=0` in `swkotor.ini`.

Played on 2026-12-07 in KMRP's test game (GOG 1.03, KMRP and the controller patch, 3440x1440
display), with the same bytes given to KPM's run-time patcher as a `simple` hook:

| | Windowed, no patch | Windowed, with the patch |
| --- | --- | --- |
| Window style | `0x16CF0000`: caption, frame, system menu | `0x94000000`: popup, visible |
| Window and client | window (0,0)-(3456,1460), client 3440x1421 (the frame pushes the bottom off the screen) | window (0,0)-(3440,1440), client 3440x1440 |
| Main menu, HUD | | KMRP's layout, the whole screen; a save loaded and played |
| Mouse | | the pointer moved by the game's own mouse input to (3201, 1325) was over the quick slot drawn there, whose name showed |

KPM ships it as a `static` hook, which KPM writes into `swkotor.exe` when it applies the
patches (`PatchApplicator.cs`, step 4.5). The Steam executable refuses to start once
changed, so on Steam KPM's version cannot work. The same bytes given as a run-time hook, as
in this test, change nothing on disk and would work on Steam too; that would be a KMRP option,
not KPM's patch.

**Since 2026-12-07 it is one** (CHANGELOG, Unreleased): Display Mode on Advanced Graphics
Options, with Fullscreen, Borderless Window and Windowed. KMRP writes the style operand at
`0x0044DC0D` in memory for the chosen mode, and its own hook at `0x005F1956` lets the game
make a window at the desktop's own size (the game's mode switch went full screen there). With
KPM's patch also installed, the executable holds `0x90000000` already: a game whose
`swkotor.ini` has no `[KMRP Display]` key yet starts as Borderless Window, so nobody who had
KPM's patch loses it; after that KMRP's row decides, and Windowed gets its frame back.

## 4. Keeping this current

Run the tool again when KPM's catalog or a KMRP patch changes, and update the matrix from
its output:

    git clone --depth 1 https://github.com/LaneDibello/Kotor-Patch-Manager.git <folder>
    python tools/kpm_compat_matrix.py <folder>/Patches

It exits with 1 when a patch overlaps a KMRP part and neither declares the other, which is
a conflict to add to KMRP's manifest (`tools/build_native_kpatch.py`, `PATCH["conflicts"]`)
or to report to the other author.

**Checked again on 2026-12-09**, before 1.6.1: a fresh clone of KPM's `master` was still
`760e923`, and the tool, run on it with KMRP as of `acc3bf6`, gave every row of section 2 as
before (KMRP 135 spans, 873 bytes). The player-facing summary is the README's **KPM
Integration**, one table for Windows and Linux and one for the Mac's 10 KOTOR 1 patches (the
Mac's rows are read from KPM's manifests and from what KMRP's Mac package carries; this tool
measures only the Windows executables). Since then the two Windows `.kpatch` descriptions,
which KPM's app shows, end with the patches they cannot go with: KMRP's lists the eight above
marked **Built in** or **Conflicts** and the three to leave off with High FPS Fixes or K1
Modern Driver Compatibility, the controller patch's Expanded Keyboard Control. Every patch
in a "Not with" list is also in that manifest's `conflicts`, so KPM refuses the pair. The
three to leave off with another patch are not: with KMRP alone they are fine.
