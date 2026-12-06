# Linux, Proton, and Steam Deck compatibility

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md). It separates the
> reproducible installation procedure and package-level measurements from the
> observed gameplay and the coverage that remains untested.

**Kind: compatibility procedure and test record.** KMRP is a Windows patcher for
a Windows game. Installer 1.5.0 passed install/restore tests under Proton
Experimental on Ubuntu on 2026-10-01, followed by limited gameplay at 3440×1440:
dialogue, save/load, NPC labels, menus, and virtual Xbox movement and camera.
Stable Proton was untested in that record, and the Steam Deck still is. The
procedure below follows the
official Protontricks and Valve Proton interfaces; the test record distinguishes
the tested direct Proton/Sniper launch from the community-reported Protontricks
launcher and does not claim full hardware or gameplay coverage.

**What that test did not cover (added 2026-10-08).** The installer tested on
2026-10-01 (`7C8CB153…`) installed four patches, a data file and about 1,850
`Override` files. The installer built since 2026-10-04 installs none of those:
KMRP's module carries what each resolution needs and unpacks the set in use to a
folder under the user's temporary folder (since 2026-10-30 it ships no menu screen's
layout and lays the menus out at run time), the controller is a second patch since
2026-10-05, and since 2026-10-07 the game lists the sizes the display reports.
**None of that has been run under Proton**: the records below, including every
count of Override files and "KMRP's four components", describe the 2026-10-01
build.

**The maintainer's later test (reported 2026-10-08).** A development build of 1.5
from after 2026-10-04, so one that writes nothing to `Override` and offers the
resolution in the game, was installed and played by the maintainer on Ubuntu under
the stable Proton of the day and under Proton Experimental, and worked. This is
his report, not a measured record like the one below: the build's hash, the two
Proton versions, the Ubuntu version, the resolution and what was played were not
written down. It lifts two statements of this page, "stable Proton untested" and
"none of that has been run under Proton", for that build. **Still not done:** the
released 1.5 installer itself under Proton, any distribution other than Ubuntu,
and a Steam Deck, which is why the two are named separately wherever KMRP's
platforms are listed.

**SteamOS: tested and working with 1.5.1 (2026-10-12).** The maintainer's runs on
SteamOS 3.8.14 on a desktop PC (NVIDIA RTX 3080, driver 615.78.08, Proton 11.0-100,
3440x1440, an Xbox Elite Series 2 on Bluetooth through Steam Input), with the test
builds that became 1.5.1:

| What | Result | How it is known |
| --- | --- | --- |
| The installer, through `protontricks-launch` | finds the game, installs, exit code 0 | the installer's log of the tenth build (`S:\steamapps\common\swkotor`); his report |
| The game | starts and is played; no `Cabinet.dll.40` | 28 logged starts of the first build; the patch log of the tenth |
| A change of resolution with a save loaded | the game stays up | his report of 2026-10-12; it had ended the game four sessions of four |
| Restore Original | completes, the high-DPI record restored | the installer's log |
| The controller | one pad, through Steam's virtual one, with KOTOR's layout set to **Gamepad** | `kmrp-controller-events.log`; Steam's own log |
| Back on the pad | no longer shows the keyboard and mouse HUD | his report, after five of five before |

**Not in that record:** a Steam Deck, any other distribution, AMD or Intel graphics,
Modern Driver Compatibility (then its standalone build, inert without
`WINEDLLOVERRIDES="dinput8=n,b"`; since 2026-10-31 its `.kpatch`, loaded by KPM's proxy
with no override, issue 44, and not yet run under Proton),
the released 1.5.1 file itself (it is the last test build with the version number).

**SteamOS: 1.6.0, the saved display mode and a save that would not load (2026-11-04).** The
same PC: SteamOS, NVIDIA RTX 3080, driver 615.78.08, Proton 11.0-100 (`proton-11.0-2e`), a
3440x1440 display whose X server lists 3440x1440 at 119.98 Hz only (`xrandr`). KMRP 1.6.0 was
installed by the AppImage (`KMRP\kpm.manifest`: built 2026-11-03T23:09:55+02:00,
`patches\kmrp.dll` SHA-256 `C70FA16FEDB22CFD…`) with five patches: KMRP, the controller patch,
High FPS Fixes, Marked Empty Containers and Modern Driver Compatibility 2.0.1.

*The saved display mode* (issue 92; the rules are in `src/controller-native/K1DisplayModePolicy.h`).
`swkotor.ini` was edited before each start and KMRP's lines read from `KMRP\logs\kmrp-kpm.log`:

| Saved in `swkotor.ini` | KMRP's line | What happened | Run by |
| --- | --- | --- | --- |
| 3440x1440 at 75 Hz | `the display has this size but not this rate`, then `now 3440x1440 at 120 Hz` | written back to the file; the game started at 120 Hz | an agent, the file read after |
| 1281x800 at 120 Hz | `Wine may render above the panel` | left as saved | the maintainer |
| 1280x800 at 120 Hz | `the display has this mode` | left; played, "works perfectly" | the maintainer |
| 4516x1950 at 654 Hz | `Wine may render above the panel` | left as saved, 654 Hz included; the game ran | the maintainer |

So under Proton the rate is corrected only when the display has the size; a size the display
lacks is kept with whatever rate was saved, as the policy says. Whether a rate the display
cannot have should still be capped there is **open**: Wine does not switch the panel to it, so
it did no harm in these runs, but the file keeps a rate the game is not running at.

*A save that froze while loading.* Three saves stopped the loading screen at about a third
of the bar, with the screen still drawn and no file read after `data\models.bif`: Game 22
("Trial success", Manaan), Game 375 (Ebon Hawk) and `KMRPSkipKorriban`. Endar Spire saves
loaded. **Cause, measured: those three save folders had no `SAVEGAME.sav`**, only
`GLOBALVARS.res`, `PARTYTABLE.res`, `savenfo.res` and `Screen.tga`. Steam Cloud's record for
the game (`userdata/<account>/32370/remotecache.vdf`) lists `SAVEGAME.sav` for seven saves and
not for these three, all marked synced, so the cloud never held it. The maintainer copied the
three saves from the Windows install where they were made, and they load. Why their
`SAVEGAME.sav` never reached the cloud is **not known**; it happened on the Windows side.

How it was found, and what it was not. Every trial loaded the same save after a fresh start:

| Tried | Loading |
| --- | --- |
| KMRP's art made at install under Proton, then set aside so the game made its own | froze both ways |
| The patches removed from `patch_config.toml` one group at a time, down to none | froze |
| Fully vanilla: KPM's proxy replaced by Steam's own `binkw32.dll` | froze |
| 60 Hz; environmental audio off; frame buffer, grass and shadows off | froze |
| The game held to one CPU core (`taskset`) | froze |
| Steam's and NVIDIA's GL shader caches set aside | froze |
| `WINE_LARGE_ADDRESS_AWARE=1` | froze |
| The same build loading an Endar Spire save | loaded |

A sampling `dinput8.dll` (built for the purpose and removed afterwards) read the main thread's
stack every 2 s while frozen. With function names from KOTOR Patch Manager's address database
(`kotor1_0_3.db`), the thread was in the server's loop, `CServerAIMaster::UpdateState` →
`CSWSCreature::AIUpdate` → `CSWSArea::ComputeHeight` → `CSWRoomSurfaceMesh::CheckAABBWalkable`,
and between those drew `CSWGuiLoadScreen::Draw`: the game was running, waiting on a load that
could not finish, not hung in a driver.

*The offscreen frame under Proton* (issue 93), the same day with the build of
2026-11-04T12:44:51+02:00 (`patches\kmrp.dll` `201708E9FD2C23FA…`), K1DC 2.0.1, anti-aliasing 0,
brightness 57 and `debug-logs=2`, about a minute of play including a loaded save:

| `kmrp-kpm.log` | Value | As on Windows with `import-slots=1`? |
| --- | --- | --- |
| The route | `under Wine or Proton: opengl32 is reached at the import slots` | yes |
| Slots taken | 12 in 6 modules at the start, 8 in 8 at the first `wglMakeCurrent` | yes, the same counts |
| The frame | `on, 3440x1440, 0 samples` | yes (0 samples: anti-aliasing 0) |
| Binds of the window redirected | 0 in the first 600 swaps, then about three a swap: 9541 in 4200 | yes, it works the same way |
| Reads resolved | 0 | yes: nothing to resolve without anti-aliasing |
| `GL error` lines | 32 at one second, 13 s after the frame came on, none after | **no**: Windows had only K1DC's two at start-up |

A second start the same day, with anti-aliasing changed to 8 in the game:

| `kmrp-kpm.log` | Value | As on Windows with `import-slots=1`? |
| --- | --- | --- |
| At the menu | 9600 swaps, 0 binds of the window redirected | the game binds the window only in play |
| After the change | `on, 3440x1440, 8 samples`: the frame made again | yes |
| In play | 9301 binds redirected and 9172 reads resolved in 2400 swaps, about five of each a swap | yes: the resolve runs |
| `GL error` lines | 30 at one second, 8 s after the 8-sample frame came on, none after | **no**, the same burst as the first start |

The picture was right with 8 samples too: edges smoothed, nothing black or flickering (the
maintainer). So the burst comes once per start, a few seconds after the frame does, in both
runs; what the game was doing at that second was not noted either time.

The picture was right throughout: the menu, the save, the brightness, nothing black or
flickering (the maintainer). The 32 errors are 4 `State(s) are invalid: vertex program` and 28
`Calling glActiveTexture from the current immediate mode state is invalid`. **Their caller is not
known:** under Proton the debug callback runs with only Wine's frames on its stack
(`ntdll.dll+48319`), so it cannot name the module, and the naming runs only while the frame is on,
so a run without the frame cannot show whether they come anyway. What the game was doing at that
second was not noted. **Not tested under Proton:** anti-aliasing 4, a movie, Alt-Tab, a change of
resolution.

*Who makes the burst* (the same evening, a build whose error lines name KMRP's state and the
callers on the stack, anti-aliasing 8, `debug-logs=2`; CHANGELOG, 2026-11-04):

| Start | Errors | KMRP's frame | Callers on the stack |
| --- | --- | --- | --- |
| As installed | 33, at swaps 427 to 433 | `not in KMRP's frame` on every line | `swkotor.exe+433C0E`, `+433C60`, the engine's code, through `high-fps-fixes.dll+211C` |
| `window-drawn=1` | 34 | the buffer never made | the same, and `Copy is invalid when anti-aliasing is enabled` from the engine's frame effects |

**The burst is the game's, and it is left as it is** (the maintainer, 2026-11-04: "leave it"). The
`glActiveTexture` errors are the engine's speed blur, `GLRender::RenderAccumulationBlur` (ATI path
0x433970, NV path 0x433DA0), calling `glActiveTextureARB` twice inside the `glBegin`/`glEnd` of
its quad (0x433C03 and 0x433C55; NV 0x433F83 and 0x433FD5); the addresses logged are just past
those calls. The driver ignores them and `glMultiTexCoord2fARB` names its unit anyway, so nothing
drawn changes; Linux's NVIDIA driver reports them, Windows' does not. The 4 `vertex program`
errors at the same second have stack values in `Part::GetMinimumSphere`, likely stale, and are
probably K1DC's emulation of the ATI shader the pass enables. The copy error comes only without
the frame, which resolves that read.

**Correction to how this was reported:** the freeze was first taken for a KMRP or Proton
regression ("it worked on older commits", "only on Linux"). It was neither: the same save files
fail with no KMRP at all, and load once complete.

**Correction, 2026-10-11: released 1.5.0 does not start under Proton.** Its modules
call Windows' Compression API (`cabinet.dll` ordinal 40, `CreateDecompressor`), which
no Wine up to 11.0 and neither Valve's `proton_9.0` nor `proton_10.0` branch exports;
the game ends with `unimplemented function Cabinet.dll.40` (issue 30: Nobara, CachyOS,
and the maintainer's SteamOS 3.8.14 on 2026-10-11). That call has been in the source
since 2026-10-03, so the report of 2026-10-08 above cannot have been of a build that
contained it, and what it ran is unknown. A build that decodes the files itself,
finds Steam's game from inside the prefix and no longer stops Restore Original at the
high-DPI record was made on 2026-10-11 (`CHANGELOG.md`); **it has not been run under
Proton yet.**

**Correction, 2026-10-01:** this page previously said no Proton gameplay or
native hook execution had been tested. The initial installer-only record was
superseded by the launch, menu and gameplay checks below.

## Installation procedure

KOTOR's Steam App ID is `32370`. Install the Windows build through Steam, select
the Proton version you intend to test in the game's Compatibility properties,
then launch the game once so Steam creates both `swkotor.ini` and its Proton
prefix.

Install [Protontricks](https://github.com/Matoking/protontricks#installation)
using its documented method for your distribution. On Steam Deck, its project
recommends the Discover/Flatpak package. If the game is in a library outside the
default Steam location, grant the Flatpak access to that library as described by
the same installation documentation.

Run the patcher inside KOTOR's Proton environment:

```bash
protontricks-launch --appid 32370 "/absolute/path/to/KMRP-Windows-1.5.1.exe"
```

In the patcher, select the `swkotor.exe` inside the real Steam KOTOR directory,
not the copy of the patcher and not a file under `compatdata`. Steam's usual
location is `steamapps/common/swkotor/swkotor.exe`; the library root varies.
Apply, then launch KOTOR normally through Steam. No resolution is chosen in the
installer since 2026-10-04: the game starts at the display's current size (Steam
Deck LCD/OLED handheld mode is normally 1280×800) and any other size the display
reports is chosen in the game; since 2026-10-07 the installer has no resolution
control at all. Not run under Proton with that build, so what display modes
Proton reports to the game, and which sizes its list then shows, is unmeasured.

**Steam's own executable is supported since 2026-09-29.** KMRP's installer no
longer rewrites `swkotor.exe`: it installs KOTOR Patch Manager's runtime, loaded
through KPM's `binkw32.dll` proxy, which applies KMRP in memory when the game
starts ([kpm-edition.md](kpm-edition.md), section 1a). So Steam's `swkotor.exe`
(`34E6D971…`) no longer has to be replaced with the editable one. Measured on
Windows originally; the installer's file operations were subsequently tested
on Ubuntu on 2026-10-01. The game subsequently loaded KPM and applied all 81
engine guard runs under Proton Experimental; the controller hooks accepted
virtual Xbox input. The Bink proxy loaded from the game folder without an added
Bink DLL override in this test. Steam's *Verify integrity of game
files* puts Steam's own `binkw32.dll` back, which unloads KMRP until it is
installed again.

*Until 2026-09-29* this said the installer accepted only the editable 1.03
`swkotor.exe` (`761F9466…`) and refused Steam's, because Steam's DRM will not
start a changed file, so Steam's had to be replaced with the editable one before
patching. That still describes any KMRP installer from before that day.

Use the same command to open KMRP and choose **Restore Original**. A reinstall
test is: apply, launch, restore, compare the restored hashes, then apply again.
Do not delete the Proton prefix as a substitute for KMRP restore; the prefix does
not own the executable, the INI or KMRP's files in the Steam library.

The official [`protontricks-launch` documentation](https://github.com/Matoking/protontricks#protontricks-launch)
also documents `PROTON_VERSION` for selecting a specific installed Proton build.
Use that to repeat the same test with Proton Experimental and one stable Proton
release. **Tested choice:** Proton Experimental
`experimental-11.0-20260924-x86_64` is the reproducible choice from the Ubuntu
record below. Stable Proton has not been compared, so no superiority is claimed.

## Ubuntu installer test (2026-10-01)

Installer 1.5.0, 168,698,880 bytes, SHA-256
`7C8CB15327EA353564CAFCF3F52E1459EBDC80178145AF9E4044A88565877B38`,
was cross-built from source on Ubuntu 26.04.1 LTS, with Steam's texture pack as
its only game-derived build input. No editable EXE or gold snapshot was present.
See [the cross-build record](windows-engine-source.md#ubuntu-cross-build-and-installation-record-2026-10-01)
for native artifact identities and package checks.

The installer ran inside Steam App 32370's existing prefix using Proton
Experimental `experimental-11.0-20260924-x86_64` and Steam's Sniper runtime.
Its `--in-place` and `--restore` commands passed at 3440×1440 and 1920×1080 in
isolated Steam fixtures: 1,526 installed Override files per resolution matched
the build archives, and restore recovered the exact EXE, INI and Bink hashes.
The live Steam copy was subsequently installed at 3440×1440, after a copy-aside
checkpoint. Its EXE remained unchanged and all 1,854 live Override ownership
hashes passed, including artwork generated from the installed game.

The first capture attempts failed: native desktop capture was unavailable and
GNOME's fallback produced black images. Later the same day, a locally installed
Flameshot captured the installer showing Steam detection, 3440×1440 and
“Patched successfully”. Steam then launched App 32370 with the installed patch;
its introductory movie and main menu rendered. `kmrp-kpm.log` recorded all
81 guarded runs (768 bytes) and 46 relocations applied before the game window,
772 ms after startup. The Steam EXE remained 4,395,008 bytes, SHA-256
`34E6D971C034222A417995D8E1E8FDD9F8781795C9C289BD86C499A439F34C88`.
The running process mapped `KotorPatcher.dll`, the Bink proxy and the KMRP and
controller patch DLLs; the driver compatibility log reported 8/8 startup hooks.

Local evidence is recorded in ignored `build/proton-game-launch-validation.json`,
`build/proton-runtime-kpm.log`, `build/proton-runtime-driver.log` and
`build/screenshots/06-patched-game-menu.png`. An abandoned GNOME screenshot
permission dialog initially overlaid the captures and blocked ordinary interaction;
a later explicitly authorized keyboard script dismissed it with Escape.
`build/screenshots/08-popup-dismissed.png` records the unobstructed main menu.
A subsequent menu demonstration used a temporary Linux `uinput` virtual Xbox
360 device (`045e:028e`) through Steam's existing joystick access. Its D-pad moved
selection; A opened and B returned from the main Options screen, all five main
settings menus (Gameplay, Feedback, Auto-pause, Graphics, Sound), and Controller
Layout. Xbox A/B/Y prompts rendered at 3440×1440. No keyboard or mouse events
were used for this menu demonstration. The virtual device was removed afterward,
and the game remained at the main menu. Local identities and screenshots are in
ignored `build/proton-virtual-xbox-menus.json`.

At the end of the initial menu test, no game session, NPC/door labels,
in-game inventory/map/abilities navigation,
setting changes, physical controller, rumble, reconnect, launches after restore
or reinstall, stable Proton, or Steam Deck gameplay was tested. Issue 13 was
closed as completed at the maintainer's request on 2026-10-01 after this Ubuntu
check and review of current master (`183c372`). The target/name-strip layout
fix is in `4fdd5f3`, merged by `2f1daa9`; `183c372` adds the Windows stale
action-slot interaction fix. Closing the issue does not extend the measured
coverage listed above.

## Ubuntu gameplay follow-up (2026-10-01)

The same installer, original Steam EXE and Proton Experimental build were used
at 3440×1440 on a 120 Hz monitor. This follow-up also loaded D3M0's **High FPS
Fixes 1.0.0** as a separate KPM patch, after KMRP's four components. It is an
additional live test component, not part of installer 1.5.0. Its 36 K1 hooks were
checked in process memory on the first combined launch; all were installed.
The subsequent gameplay launch again logged all 81 KMRP runs and 46 relocations.
These observations establish the tested combination, not an A/B test of each
FPS fix or completion of issue 22's installer integration.

| Check | Observed result and method |
| --- | --- |
| New game and dialogue | A fresh soldier named `KMRP FPS Test` reached Trask's opening conversation. Reply choices worked; subtitles, reply text and the letterbox rendered. |
| Save/load | A new test slot was saved. A separate copy of an existing Manaan save was loaded successfully; the source save's five file hashes remained unchanged when the copy was made. |
| HUD and NPC labels | Manaan's HUD, minimap, action icons and `SELKATH` target name rendered. This checks an NPC label, not the reported door-name case or every HUD element. |
| Controller movement and camera | A temporary Linux virtual Xbox 360 pad (`045e:028e`) reached XInput slot 0 with Steam Input enabled and its **Gamepad** template selected. Left-stick Y moved the character; right-stick X rotated the view. Screenshots and the native log corroborate both; `camwr` reached 117 after the camera test. |
| Frame rate | Steam's visible performance monitor showed 119–121 FPS in dialogue and 120 FPS in Manaan. An independent 80-sample engine frame-delta reading had median 8.3395 ms, implying about 119.91 FPS. A 120 FPS MangoHud cap was configured. This is sampled coverage, not a sustained benchmark. |

The first Steam Input template used keyboard/mouse mappings and triggered a
GNOME remote-desktop permission dialog; it did not establish native controller
support. Selecting the Gamepad template produced the XInput result above.
**Measurement correction:** an earlier counter-rate estimate was discarded
because that counter did not reliably measure rendered frames. The frame-delta
sample and visible Steam counter are the FPS evidence used here.

Local evidence is retained in ignored `build/proton-gameplay-validation.json`,
`build/research/high-fps-live-hooks.json`,
`build/research/high-fps-menu-deltas.json`,
`build/research/fps-test-save-copy.json` and screenshots
`57-large-fps-counter.png`, `58-dialogue-choice.png`,
`82-template-applied.png`, `90-test-save-menu.png`,
`96-manaan-test.png`, `97-manaan-camera.png` and `98-manaan-movement.png`
under `build/screenshots/`. These screenshots are local evidence and are not
shipped game resources.

To repeat the covered checks, use the identified installer and Proton build,
install at 3440×1440, and launch through Steam. Read `kmrp-kpm.log` for the
81/81 runs and 46 relocations. Create a new test character, select a dialogue
reply, and save to a new slot; load a private copy of a save for free movement.
For controller gameplay, select Steam Input's Gamepad template and check
left-stick movement and right-stick camera against the native joystick log.
Turn on Steam's performance monitor to record the visible FPS alongside each
scene. Testing KMRP alone requires omitting the separate High FPS patch; do not
label the combined follow-up as that comparison.

Still **untested**: door/object labels, in-game inventory/map/abilities
navigation, combat and post-combat movement, physical pads and motor output,
disconnect/reconnect, stable Proton, Steam Deck, 1280×800 gameplay, and game
launches after restore/reinstall. Repeated tutorial conversations interrupted
the fresh-character camera test; the camera check was therefore performed in
the private Manaan save. No cause is attributed without a comparison test.

[Issue 13](https://github.com/RayesDiyab/KMRP-KOTOR-Modern-Restoration-Patch/issues/13)
was confirmed **closed / completed** through GitHub on 2026-10-01 (closure time
14:47:45 UTC). That maintainer decision does not convert the remaining Steam
Deck and hardware tests into completed acceptance criteria.

## What is verified without Proton

`testing/regression/Test-ProtonResourceCompatibility.py` reads the final package
archives using case-sensitive comparisons, even when it runs on Windows. On
2026-09-24 it measured the archives embedded in that day's installer; all 48
are byte-identical to the installer's resources:

- 48 of 48 resolution archives present (re-run on 2026-09-25 with the 49th,
  2880x1620: 49 archives, 4,067 GUIs, and `LBL_NAME` resolving at all 49);
- 3,937 packaged GUI resources parsed (3,889 on the 2026-09-05 build, before the
  controller screens were added);
- every GUI font reference resolving to exact-case `.tga` and `.txi` names;
- no case-insensitive duplicate names in an archive;
- no absolute, parent-traversal, backslash, or empty archive member paths; and
- `LBL_NAME` in the active HUD resolving to `dialogfont10x10.tga` and
  `dialogfont10x10.txi` at all 48 resolutions.

This rules out an absent or case-only-mismatched KMRP font resource as the direct
cause of the reported missing NPC and door names. It does **not** prove that
Proton loads or renders that resource correctly. The same target strip had a
separate width-driven geometry defect in KMRP 1.0; the generator of KMRP 1.5
gives it the shared `max(1, height / 720)` scale and verifies its
numeric extent at every resolution.

Run the package audit after a full build:

```powershell
python testing/regression/Test-ProtonResourceCompatibility.py
```

## Collecting a useful report

Before changing a failing installation, capture a read-only report:

```bash
python3 tools/collect_proton_report.py "/absolute/path/to/steamapps/common/swkotor" \
  --output kmrp-proton-report.json
```

The JSON contains file sizes and SHA-256 hashes, selected INI resolution,
presence of KMRP manifests/controller files, the active HUD/font resources, and
case-collision results. It does not include executable bytes, game text, saves,
credentials, or the contents of proprietary resources.

For a Proton failure, set Valve's documented launch option in Steam:

```text
PROTON_LOG=1 %command%
```

Valve documents the resulting log as `$HOME/steam-32370.log`; Proton prefixes
normally live under `steamapps/compatdata/32370/pfx`. Attach the report, Proton
log, KMRP log, exact Proton version, distribution/Steam Deck OS version,
resolution, GPU, and whether K1CP/K1R or another Override mod is installed.
Valve's authoritative configuration reference is the
[Proton README](https://github.com/ValveSoftware/Proton#runtime-config-options).

For missing NPC or door names specifically, compare these cases without deleting
the prefix:

1. KMRP 1.5 (tag v1.5.0) versus KMRP 1.0 (tag v1.0.0, v2.10.0 until 2026-09-25);
2. KMRP alone versus the same install with K1CP/K1R; and
3. the same save at 1280×800 and 1920×1080.

Those comparisons separate the corrected HUD geometry, an Override precedence
conflict, and a Proton rendering problem. Record which names are absent and
whether the health bar/background still appears; that distinction identifies
text rendering versus whole-control placement.

## Controller and Steam Deck coverage still required

The optional controller component has Windows structural and live-hook checks.
It has also been play-tested on Windows with a physical Xbox controller; the
2026-09-24 results are recorded entry by entry in `CHANGELOG.md`. Nothing has
been tested on a physical pad under Proton. The virtual Xbox menu and gameplay
coverage above is now established. Under Proton the component also depends on:
- KOTOR Patch Manager's runtime and its `binkw32.dll` proxy, since 2026-09-29
  (until then, the `dinput8.dll` ASI loader, which needed Wine's
  `dinput8=n,b` override; K1DC did until 2026-10-31, when it became a bundled
  `.kpatch` loaded by the same proxy, issue 44);
- Proton's XInput translation, or the SDL backend for other controllers.

The following remain gameplay tests under Proton, not automated claims:

- combat/action-bar interaction, controller dialogue confirmation, inventory,
  map and pause; movement, camera and the listed settings menus have the limited
  virtual-device coverage above;
- controller connect, disconnect/reconnect, and multiple-device behavior;
- physical-controller Steam Input settings; enabled with the Gamepad template
  worked for the virtual Xbox gameplay test, but disabled was not validated there;
- rumble (KMRP now supplies the engine's rumble table, BioWare's own 22 patterns
  since 2026-09-25, so it works on Windows; see *Rumble works* and *Rumble uses
  BioWare's own patterns* in `CHANGELOG.md`. The Enhanced haptics and the mixer
  of the same day are untested on any platform: `docs/controller-rumble.md`);
- suspend/resume and handheld/docked switching on Steam Deck; and
- game launches following patch, restore, and reinstall under Proton Experimental
  and stable Proton. Installer-only operations under Experimental passed in the
  Ubuntu record above; launches after those operations remain untested.

(Until 2026-09-24 this section said no physical XInput device was available and
that there was no KMRP rumble claim. Both predate the controller work recorded in
`CHANGELOG.md`.)

## Deliberately not changed

- KMRP does not install Wine, Proton, Protontricks, Steam, or Flatpak permissions.
- It does not weaken executable hash validation for a Wine/Proton path.
- The package audit does not label archive inspection as gameplay verification.
- The tested Experimental build is identified; broad Proton/Steam Deck support
  is not inferred from the Ubuntu checks.
