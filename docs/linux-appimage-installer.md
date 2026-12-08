# Linux AppImage installer: design

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md). Measured facts about
> today's installer are marked as measured; everything else is the plan.

**Progress, 2026-10-30 (uncommitted when written).** Step 1 is done and step 2 started, with
the layout changed from section 2's plan: the core stays in `src/patcher`, split out of the
mixed files, and is not moved to a folder of its own. That keeps the tests and tools that
read or compile these files by path working:

| File | What it is |
| --- | --- |
| `src/patcher/InstallCore.cs` | the 17 portable classes from `KmrpPatcher.cs` (game facts, INI, file, patch and controller operations, settings, the update check), moved unchanged; plus `GamePath`, below |
| `src/patcher/KpmEdition.cs` | the install and restore rules, without `ArtPreparation` |
| `src/patcher/ArtPreparation.cs` | the art prebuild through `kmrp.dll`, Windows only, moved unchanged |
| `src/patcher/InstallPlatform.cs` | the steps only Windows has, as partial methods: the DPI value, K1DC, the old NVIDIA setting, the art prebuild, the display's refresh rate |
| `src/patcher/InstallPlatform.Windows.cs` | the Windows installer's half of them, calling the same classes as before |
| `src/installer-linux/` | the .NET 8 program: so far `kmrp-installer inspect <game folder>` |

Checked:
- The move is exact: every line of the two old files is in the new ones. The only lines
  added are each new file's header and `using` lines.
- The core compiles alone, with no WinForms, GDI+, registry or NvAPI.
- The Windows installer builds, and its tests pass: update check, Large Address Aware,
  DPI, NVIDIA removal, K1DC imports, the blend and the art preparation. The last of these
  read the log from the game folder's root; it has been fixed to read `KMRP\logs`, where the
  module writes since 2026-10-20.
- `dotnet publish -r linux-x64` builds a 67 MB single file on Windows. In WSL's Ubuntu
  26.04 it read the Steam game through `/mnt/c` and found Steam's executable with KMRP
  installed and restorable. That needed `GamePath.Combine`: KMRP's records name files with
  `\` (`KMRP\kpm.manifest`), which on Linux named one file with a backslash in it. They
  keep `\` in the records, so the same game can be restored from either system, and are
  written natively when joined to a folder; on Windows that changes nothing.

**Later the same day: install and restore from Linux.**
- **The payload.** `build_kmrp.ps1` writes the installer's resources as it compiles them
  (`build\kmrp\installer-resources.tsv`, 31 of them). `tools/build_linux_installer.ps1`
  embeds the same files under the same names, so the two installers cannot carry
  different payloads. The Linux file is 126 MB, uncompressed for now.
- **Commands.** `kmrp-installer find | inspect | install [--size WxH] | restore`. They call
  what the Windows window calls (`PatchOperations.ApplyInPlace`, `PatchOperations.Restore`)
  and log every report line to `KMRP/logs/install.log`.
- **Linux's half of InstallPlatform** (`src/installer-linux/InstallPlatform.Linux.cs`).
  KPM's settings are read from the game's Proton prefix
  (`steamapps/compatdata/32370/pfx/.../AppData/Roaming/KPatchLauncher`), and Wine's
  `Z:` and `C:` paths in them are turned into Linux folders. The DPI value, K1DC, the
  NVIDIA cleanup do nothing on Linux. **The art prebuild runs under Proton since
  2026-11-03** (`ProtonArt.cs`, `prepare/kmrp-prepare.c`): see section 6. Restore Original empties that art cache in the prefix, and any
  process named `swkotor.exe` stops an install or restore (both 2026-11-01, compiled, not
  yet run on Linux).
- **Tested in WSL's Ubuntu 26.04,** on a game folder on its own case-sensitive disk
  (Steam's unmodified `swkotor.exe`, its `binkw32.dll`, the original `swkotor.ini`):
  - Without `binkw32.dll` the install refused with the Windows installer's message.
  - With it, the install wrote the same files the Windows installer writes, in lowercase
    `patches` and `configs` folders, none with a backslash in its name.
  - A second install at another size worked.
  - Restore left every game file byte-identical. The only files left are the three KMRP
    keeps on purpose (`KMRP/backups/swkotor.ini`, its `.sha256`, `KMRP/logs/install.log`).
- **Steam discovery** (`SteamLibraries.cs`) reads `libraryfolders.vdf` from native Steam,
  `~/.steam/steam`, Debian's location and the Flatpak, and then `appmanifest_32370.acf`'s
  `installdir`. Tested against a fake home: the game in a second library was found once,
  through the `~/.steam/steam` link too; with no manifest it says so and exits 1.

**Later still that day: the window and the AppImage.**
- **Display detection** (`LinuxDisplay.cs`). `xrandr` gives the outputs' modes and rates; the
  kernel's `/sys/class/drm/card*-*/modes` gives the monitor's own modes. Under Gamescope the
  game starts at the monitor's preferred size, not Gamescope's virtual one (issue 72); otherwise
  at the current size, kept to the sizes KMRP covers (`ResolutionCatalog.Covers`, moved into the
  core from `ResolutionSelection.Covered` so both installers use one rule). Under WSLg it found
  the 3440x1440 display and 28 other sizes, 11 of them not covered.
- **The window looks like the Windows installer's** (`MainWindow.cs`, at the maintainer's
  request: "it needs to look like the windows version"). The same design grid (1980 x 1083,
  the card 1300 x 597 under a 420-pixel header, uniformly scaled), the same rectangles,
  colours, radii, texts and step logic, and the font sizes converted from points.
  - **The header's smoke** is the same code. `LightField` was split: its arithmetic moved
    unchanged into `src/patcher/LightField.cs`, and both windows draw its buffer and motes.
    The Windows window, captured before and after the split six seconds after start, differed
    only in the header, in 91 of 1,507,259 pixels by more than 16 levels (animation timing).
  - **Fonts.** Microsoft's Segoe UI and Bahnschrift cannot ship. Selawik, Microsoft's open
    stand-in for Segoe UI, and Barlow Semi Condensed, for Bahnschrift SemiCondensed, are
    carried (`src/installer-linux/fonts/README.md`).
  - **The step icons are vectors** (since 2026-11-04): `src/patcher/icons/folder.svg`,
    `shield.svg`, `monitor.svg` and `tools.svg`, embedded as `Kmrp.vector.*` and drawn by
    `Ui.Vector`. Each line's width is rounded to whole screen pixels and its centre put on the
    pixel grid; the art's own extent fills the icon box, so the icons are about 1.6 times the
    Windows installer's inside the same 64 px circles. The gear and the status badges stay
    bitmaps, pre-scaled to their size on the screen (`Ui.Mask`). Windows and the Mac still draw
    the PNGs. Measured from renders of a `dotnet build` (`KMRP_RENDER_PNG`, 1710 px wide, scale
    1); **not seen** at a display scale above 1 or in a published AppImage.
  - **Its first size** follows `FitInitialSizeToWorkingArea`: 1772 x 969 on the 3440x1440
    display, where the Windows window opens at 1633 x 923 with its frame.
  - **K1DC's tile works** since 2026-10-31 (issue 44): K1DC is installed as its `.kpatch`,
    a bundled patch beside KMRP's that KOTOR Patch Manager's proxy loads, which is its
    author's route under Proton and needs no `WINEDLLOVERRIDES`. Until then the tile was
    disabled, noted "Windows only", because the standalone `dinput8.dll` needed one.
  - **Issue 129, since 2026-12-08** (shared `src/patcher` code, so the same as on Windows):
    the **dialogF.tlk Support** tile, on by default, third row's first (`MainWindow.cs`), and
    the European build 514081 recognised, its second step reading "The European executable
    (the Polish translation's and KGMP's) detected." **Not run under Proton**, and no
    AppImage was built with it.
- **The AppImage** (`tools/build_linux_appimage.sh`, run by `tools/build_linux_installer.ps1`
  in WSL): `dist/KMRP-Linux-<version>-x86_64.AppImage`, packed by appimagetool 1.9.1 (its
  SHA-256 checked). It holds the program, Skia's and HarfBuzz's libraries, a launcher, a
  desktop entry and the Windows installer's icon.
- **VirusTotal, first scan (2026-11-04):** `KMRP-Linux-1.6.0-x86_64.AppImage`, SHA-256
  `569e7d25811537dc035ee536f8c2c4cafe7b4b2d3bfc8b6dae635265d10ccb4f`, 70,191,608 bytes,
  submitted and analysed 2026-11-04 12:20:06 UTC: **0 of 58 engines** flagged it
  ([report](https://www.virustotal.com/gui/file/569e7d25811537dc035ee536f8c2c4cafe7b4b2d3bfc8b6dae635265d10ccb4f)).
  VirusTotal reads it as an ELF64 static-PIE executable, an AppImage by TrID (98.8%). The hash is
  that of the AppImage installed and played under Proton the same day (the offscreen-frame and
  display-mode records in [linux-proton-steam-deck.md](linux-proton-steam-deck.md)), checked
  against the file on disk. One scan of one build: a later build has a new hash and needs its own.
- **Size.** Windows' installer needs no runtime, since .NET Framework 4 is part of Windows,
  so its 59.8 MB is almost all payload (59.2 MB, the art pack already LZMA-compressed). Linux
  has no .NET, so the program carries .NET 8 and Avalonia. Untrimmed the program was 134 MB
  and the AppImage 91.5 MB. Trimmed (`PublishTrimmed`, partial: only what it calls; the
  warnings are all Avalonia's designer support) the program is 81 MB and the AppImage
  **70.1 MB**.
- **Tested in WSL** on the trimmed AppImage (FUSE present):
  - `sizes` and `inspect` work.
  - `install` without `--size` used the display's 3440x1440.
  - Reinstall at another size worked.
  - Restore left every game file byte-identical, keeping the three files KMRP keeps.
  - The window opened from it found the test game through a fake Steam library and showed
    "Ready to patch".
  - Afterwards the Windows installer's tests passed again: update check, Large Address
    Aware, DPI, NVIDIA removal, K1DC imports, the blend and the art preparation.

Not done:
- The game run under Proton after a Linux install (WSL has no Steam).
- The window's buttons pressed by a person: its install and restore call the same code the
  tested commands do, but only the commands were run.
- Ubuntu, SteamOS, Bazzite and a Steam Deck (issue 76's list); Wayland without XWayland, where
  only DRM's list answers.
- A game whose existing files differ only in case from KMRP's names.
- K1DC under Proton beyond a first run. **Seen on 2026-11-03** (until then this said its log had
  not been seen from a Proton run): AppImage 1.6.0, SteamOS, Proton 11.0-100, RTX 3080, 3440x1440,
  AA 0, no launch option. `logs/K1DriverCompat.log` showed version 2.0.1,
  `capability ati_fragment_shader=accepted`, `install programs=67/67` and no warning or error, a save
  loaded, and the brightness slider worked as reported by the maintainer. That log has no
  `hooks installed=` line on this route; `patch_config.toml` lists its 28 hooks. Side-by-side effects
  with K1DC off, AMD, Intel and a Steam Deck remain untested.
- KMRP's offscreen frame under Proton: until 2026-11-04 it did not run. None of the six functions it
  hot-patches has an `8B FF` entry in Proton 11.0-100's `opengl32.dll`, so the game drew to the
  window. Since issue 93 it takes the six at the import slots instead under Wine and Proton
  (`K1OffscreenFrame.cpp`, `TakeAtImports`): the game's, and every game-folder module's,
  `GetProcAddress` included, which is how K1DC finds them. Seen working on Windows with
  `import-slots=1`, and **under Proton on 2026-11-04** (SteamOS, Proton 11.0-100, RTX 3080,
  3440x1440, anti-aliasing 0 and then 8): the same slot counts as on Windows, the frame on, the
  window's binds redirected, and with 8 samples the reads resolved, about five a swap; the picture
  right both ways (CHANGELOG, 2026-11-04, with the one burst of about 30 GL errors per start that
  Windows did not show and whose caller Proton hides). The log line to look for is `under Wine or
  Proton: opengl32 is reached at the import slots`, then `on, WxH, N samples`. Not seen under Proton:
  anti-aliasing 4, a movie, Alt-Tab, a change of resolution. Whether Proton gains anything from the
  frame has not been measured.
- The window's step texts are a second copy of `MainForm.RefreshStatus`'s, in the same words.
  Moving them into the core for both windows is left for later.

**2026-10-31: issue 72's rule tightened.** Issue 72 was the Windows installer under Proton
writing Gamescope's virtual size into `swkotor.ini`, which broke the main menu; the reporter
fixed it by writing the monitor's own resolution there. Desktop scaling (KDE's 125%, say) can
show XWayland a scaled size the same way. The rule in `LinuxDisplay.Start` is now:
- Where the kernel's DRM list names the monitor's modes, only those are offered. The game
  starts at xrandr's current size only when that size is one of them and Gamescope is not
  running; otherwise at the monitor's preferred mode.
- Where DRM lists nothing (some virtual machines, WSLg), xrandr's modes and current size are
  used, as before.
- `KMRP_TEST_XRANDR` (a file read as xrandr's output, or `none`) and `KMRP_TEST_DRM` (a folder
  read as `/sys/class/drm`) let tests replay recorded displays.

Tested on the rebuilt AppImage in WSL with recorded displays:

| Case | Started at |
| --- | --- |
| Gamescope rendering 3840x2160 on a 1920x1080 monitor | 1920x1080 |
| Steam Deck: Gamescope at 1920x1200 on the 1280x800 panel | 1280x800 |
| Desktop scaling: XWayland sees 2048x1152 of a 2560x1440 monitor | 2560x1440 |
| No scaling, 2560x1440 | 2560x1440 |
| A lower mode chosen on the desktop, 1920x1080 | 1920x1080 |
| No DRM list: xrandr's current size | 2048x1152 |

Under the Gamescope case the virtual 3840x2160 was not among the sizes offered, and a real
install wrote `Width=1920` and `Height=1080` to `swkotor.ini`; restore then succeeded. Not
tested on a real Gamescope session, SteamOS, Bazzite or a Deck. A size picked later in the
game's own Options is outside the installer (section 6).
- `Test-InstallerPatch.ps1` and `Test-ReinstallOverOlderBuild.ps1`, which borrow the real
  KMRP and KPM settings files, were not run.

**Correction, 2026-11-14: the "Steam Deck" row above recorded the wrong panel (issue 102).** It
gave the kernel a landscape 1280x800 mode. A Deck's panel is a portrait 800x1280 that SteamOS
turns to landscape, and its DRM list, `card0-eDP-1/modes`, names 800x1280 only. On X11
xrandr's mode list names 800x1280 as well; the turned 1280x800 is only in the output's header
line (its geometry, and the rotation `right`). XWayland lists 1280x800. So on a real Deck the
1.6.0 AppImage offered 800x1280 alone, a shape outside the 4:3 to 32:9 that KMRP covers, and
"Start Patching" said "This display reports no resolution KMRP can use." Three players
reported it (issue 102 and two on Reddit); one worked around it by running the Windows
installer under Proton. The recording above was written from the issue 72 report's
description, not read off a Deck, which is how the case passed.

**2026-11-14: portrait modes are read landscape (issue 102, 1.6.1-beta.1).** `LinuxDisplay`
now swaps the width and height of any mode taller than it is wide, in both `FromXrandr` and
`FromDrm`. The game only runs landscape (Gamescope and Proton show it 1280x800 on a Deck), and
no portrait shape is covered, so nothing that could be offered is lost. Both sources are
turned alike, so issue 72's comparisons between them are unchanged.

Rejected: offering xrandr's modes beside DRM's when they disagree. On X11 xrandr's modes are
the portrait 800x1280 too, so it would not have fixed desktop mode, and it would have brought
back the Gamescope and desktop-scaling sizes issue 72 removed.

`testing/regression/Test-LinuxDisplay.py` replays recorded displays through the AppImage's
`sizes` command in WSL and checks the start size and every size offered:

| Case | 1.6.0 started at | 1.6.1-beta.1 started at (offers) |
| --- | --- | --- |
| Deck, desktop mode on X11: DRM 800x1280, xrandr mode 800x1280 turned `right` | 800x1280, not covered | 1280x800 (1280x800) |
| Deck, desktop mode through XWayland: DRM 800x1280, xrandr 1280x800 | 800x1280, not covered | 1280x800 (1280x800) |
| Deck, game mode: DRM 800x1280, Gamescope at 1920x1200 | 800x1280, not covered | 1280x800 (1280x800) |
| Deck, DRM 800x1280, no xrandr | 800x1280, not covered | 1280x800 (1280x800) |
| 2560x1440 monitor, no scaling | 2560x1440 | 2560x1440 (2560x1440, 1920x1080, 1280x720) |
| 2560x1440 monitor, XWayland sees 2048x1152 | 2560x1440 | 2560x1440 (the same three) |
| 2560x1440 monitor stood on its side, XWayland sees 1440x2560 | 2560x1440 | 2560x1440 (the same three) |
| No DRM list, xrandr only | 2560x1440 | 2560x1440 (the same three) |

The 1.6.0 column is the released `KMRP-Linux-1.6.0-x86_64.AppImage`; the test fails its four
Deck cases. The Deck recordings are built from the panel's known 800x1280 and xrandr's usual
output for a turned screen, **not read off a real Deck**; whether the beta works on one is
being checked by the issue's reporter. Not tested: a real Deck, a real Gamescope session, an
install on a Deck.

**Kind: design (2026-10-30), being built.** Issue 76 asks for a native Linux
installer, `KMRP-Linux-x86_64.AppImage`, that installs, verifies and restores KMRP in
a Proton KOTOR without running the Windows installer under Protontricks. The
maintainer chose .NET 8 with Avalonia on 2026-10-30. The game still runs under
Proton; only the installer is native.

## 1. What the Windows installer is today (measured 2026-10-30)

`src/patcher`, compiled by .NET Framework 4's `csc.exe` from `build_kmrp.ps1`:
11,154 lines in `KmrpPatcher.cs` (8,754) and `KpmEdition.cs` (2,400), plus
`GuiBlend.cs`, `GameArtGenerator.cs`, `AbilityIconGenerator.cs`,
`ControllerPromptGenerator.cs` and `WindowsEnginePatch.cs` (in `testing/reference/` since
2026-11-01, so in neither installer now). Every class was scanned
for WinForms, the registry, P/Invoke, NvAPI and process control
(`class_map.py` in the session's scratch folder; the hits checked by hand, since
`[Graphics Options]` in INI text matched a naive "Graphics"):

| Group | Classes | Platform |
| --- | --- | --- |
| Install and restore core | `KpmEditionOperations` (`Install`, `Restore`, `Inspect`, `CanRestore`, `PatchConfigSection`), `PatchOperations`, `IniOperations`, `KmrpFolder`, `FileGuard`, `OverrideOperations`, `OverrideRecord`, `InstallClock`, `BuildStamp` | portable: files, TOML, JSON, INI |
| Game facts | `GameExecutable`, `StoreEdition` (the Microsoft Store edition, named and refused, 2026-12-08), `PeCompatibility`, `GoldPatch`, `ResolutionChoice`, `ResolutionCatalog`, `ResolutionPatch`, `ResolutionSelection`, `GuiBlend` | portable (PE reading and tables) |
| Art made at install | `GameArtGenerator`, `AbilityIconGenerator` | portable; `ControllerPromptGenerator` draws with GDI+ |
| Art prebuilt by the module | `ArtPreparation` (loads `kmrp.dll` with `LoadLibraryEx` and runs `KmrpRuntimeAssetsPrepare` for every display size) | **Windows only**: an x86 Windows DLL. Linux runs the same export under Proton through `kmrp-prepare.exe` (`ProtonArt.cs`, 2026-11-03) |
| Driver checks | `DriverCompatOperations` (asks Windows for the functions K1DC's module imports) | **Windows only**; under Proton the `.kpatch` is always the route (since 2026-10-31) |
| Windows settings | `DpiCompatibilityOperations` (AppCompat registry flags), `NvDrsSession`, `NvidiaPresentOperations` (NvAPI) | **Windows only**, and not meaningful under Proton |
| Finding the game | `GameFolders` (Steam and GOG from the registry) | **Windows only** |
| User interface | `MainForm` (2,083 lines), `UiTheme`, the custom controls, `KmrpSettings`, `UpdateDialog`, `Program` | WinForms |
| Update check | `UpdateCheck` | portable |

## 2. Architecture

```
src/installer-core/      shared C#: the first three rows above, moved out of
                         KmrpPatcher.cs and KpmEdition.cs, no UI, no Windows API
src/patcher/             the Windows installer: WinForms + Windows-only steps,
                         compiled with installer-core as today (csc, .NET Framework 4)
src/installer-linux/     .NET 8 + Avalonia app: Linux UI, Steam discovery,
                         display detection; compiles installer-core
```

* **One copy of the rules.** The core moves, it is not copied: the Windows build
  compiles the same files. The core must keep compiling under C# 5 / .NET
  Framework 4 (csc), so no newer language features in it.
* **Platform seams** as small interfaces the core calls: `IGameLocator`,
  `IDisplaySizes`, `IReport` (log and progress), `IArtPreparer` (optional). The
  Windows build passes today's code; Linux passes its own or none.
* **Payload.** The same embedded resources as the Windows installer (the KPM
  runtime, `kmrp.dll`, `kmrp-assets.pack`, the controller patch, K1DC), read
  from the same build outputs; `build_kmrp.ps1` gains a Linux target.

## 3. What Linux does differently

| Step | Windows | Linux plan |
| --- | --- | --- |
| Find the game | registry | Steam's `libraryfolders.vdf` (`~/.steam/steam`, `~/.local/share/Steam`, Flatpak `~/.var/app/com.valvesoftware.Steam/...`), app 32370's `appmanifest`, plus manual selection |
| Display sizes | `EnumDisplaySettings` | the host's outputs: `xrandr` on X11; on Wayland the compositor's own (`wlr-randr`, `kscreen-doctor`, `gnome-randr`), `/sys/class/drm/*/modes` as a fallback; manual entry. Gamescope's virtual size kept apart from the output size (issue 72) |
| Prebuilt art | every display size, through `kmrp.dll` | skipped: the module builds each size the first time it is used, as it does for a size the installer did not prebuild. First visit of a size is slower; measured cost to be recorded |
| NVIDIA present method | NvAPI | none: no NVIDIA profile under Proton |
| DPI and compatibility flags | registry | none under Proton (to be confirmed against Wine's prefix registry) |
| K1DC check | loads its DLL | reads the PE version resource instead (portable), or left to the module |
| Logs | `KMRP\logs` | the same folder in the game |

## 4. Packaging

* `dotnet publish -r linux-x64 --self-contained -p:PublishSingleFile=true`, then
  `appimagetool`, in the WSL Ubuntu on the build PC (`wsl -l` lists `Ubuntu`,
  `Ubuntu-20.04` and `steamos-builder`). The .NET 8 SDK is installed on Windows
  (8.0.204, 8.0.427); the Linux build needs it inside WSL too.
* Size: estimated 60 to 80 MB before the payload; the payload is what the
  Windows installer carries.
* No FUSE: document `--appimage-extract-and-run` for systems without it.

## 5. Order of work

1. Move the core into `src/installer-core` with no behaviour change; the Windows
   installer and its tests (`Test-InstallerPatch.ps1`,
   `Test-ReinstallOverOlderBuild.ps1`, `Test-KpmEdition.ps1`) must pass unchanged.
2. A Linux console front end over the core (install, restore, verify, `--game`),
   run in WSL against a copy of a Proton game folder.
3. Steam discovery and display detection, with tests on recorded
   `libraryfolders.vdf` and `xrandr` outputs.
4. The Avalonia UI, matching the Windows installer's steps and options.
5. AppImage build, checksums, Linux documentation; then the tests issue 76 lists
   (Ubuntu, SteamOS and Bazzite, a Steam Deck, Gamescope scaling).

## 6. Open questions

* Prebuilt art on Linux: **decided 2026-11-03, built.** The maintainer saw the first launch
  take longer than on Windows and macOS, as the game made its art itself. The installer now
  runs `kmrp-prepare.exe` (`src/installer-linux/prepare`, a 32-bit C program, no .NET, linked
  as a windowed program so Proton opens no console for it, compiled by
  `tools/build_linux_installer.ps1` and embedded) with `proton run`, in the game's prefix:
  `STEAM_COMPAT_DATA_PATH` the game's `compatdata/32370`, `STEAM_COMPAT_CLIENT_INSTALL_PATH`
  the first of `~/.steam/steam`, `~/.local/share/Steam`, the Flatpak's and `~/.steam/root`, and the
  Proton the one `config_info` names. It loads the installed `patches/kmrp.dll` with
  `KMRP_PREPARE` set and calls `KmrpPrepareAssets`, in up to six processes. Each worker writes
  its progress to `share-N.txt` in a folder the installer passes, read by `ProtonArt.Poll` four
  times a second and counted by `ArtProgress.cs`, as on Windows: Proton's standard output is
  not used, as a console program's lines went to the console window Proton opened for it.
  Checked on Windows (19 sizes, about 15 s) and in WSL with a stand-in `proton`; run by the
  maintainer on SteamOS on 2026-11-03, where the art was made, but in a visible console with
  the bar standing still until the end, which the windowed build and the progress files fix
  (not yet seen on SteamOS).
  Open: whether a game never started from Steam (no prefix yet) should be told to start once and
  install again, which is what the log says now.
* Issue 72's runtime half: the module may still need to read Gamescope's size at
  run time; the installer alone cannot fix a size chosen in the game.
* Whether the Avalonia app should also become the Windows installer later (one UI)
  is out of scope here.
