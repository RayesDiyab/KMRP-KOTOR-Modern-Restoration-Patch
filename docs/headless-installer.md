# The installer's command line: unattended installs for modpacks and scripts

> **Reference.** What the Windows installer's command line does now, held to
> [the documentation standard](documentation-standard.md). It covers the commands,
> their options, the JSON config file, the exit codes, the JSON output, how it decides
> between KMRP's own runtime and KOTOR Patch Manager, and what it writes. The window
> and the install it makes are described in [kpm-edition.md](kpm-edition.md) and the
> README's "What the installer touches"; the executables in
> [translated-executables.md](translated-executables.md) and
> [build-514081.md](build-514081.md).

Every example here was run against the installer built from this tree on
2026-12-08 (KMRP 1.6.1-beta.1), on Windows 11 with PowerShell 7.7, Windows
PowerShell 5.1 and cmd, on throwaway game folders. `testing/regression/Test-HeadlessInstaller.ps1` runs the
same commands and checks their results; section 10 says what was not tested.

## Getting started

The command line comes with the Windows installer from 1.6.1 on; 1.6.0 does not have
it. There is nothing else to download: `KMRP-Windows-<version>.exe` opens its window
when double-clicked and runs without one when given a command.

1. Open a terminal where the installer is: in File Explorer, right-click the empty
   space of its folder and choose **Open in Terminal** (Windows 11), or type `cmd` in
   the folder's address bar and press Enter.
2. List the commands and options:
   * PowerShell (Windows Terminal's default): `.\KMRP-Windows-1.6.1.exe --help | Out-Host`
   * Command Prompt: `KMRP-Windows-1.6.1.exe --help`
3. Check the game, then install:

```powershell
.\KMRP-Windows-1.6.1.exe detect --game-dir "C:\Games\KOTOR" | Out-Host
.\KMRP-Windows-1.6.1.exe install --game-dir "C:\Games\KOTOR" --preset recommended | Out-Host
```

PowerShell needs the `.\` before a program in the current folder and the `| Out-Host`
(section 2); a Command Prompt and a batch file need neither. `uninstall` takes the
install out again. The rest of this document is the reference: every option, the
config file, the JSON, the exit codes and a modpack example.

## 1. One installer, two ways in

The command line is the same program as the window, `KMRP-Windows-<version>.exe`,
and runs the same operations:

| Command | Runs | The window's |
| --- | --- | --- |
| `install` on a game without KMRP, over an older build, or to repair | `PatchOperations.ApplyInPlace`, which is `KpmEditionOperations.Install` | Install, Upgrade, Repair |
| `install` when only settings differ from the install | `PatchOperations.ApplySettings` | Apply New Settings |
| `uninstall` | `PatchOperations.Restore` | Restore Original |
| `detect`, `verify`, `--dry-run` | read only: `KpmEditionOperations.Detect`, `Verify`, `PlanInstall`, `PlanRestore` (`src/patcher/HeadlessOperations.cs`) | the status line, the Repair offer |

Every refusal an install can make is in one place, `KpmEditionOperations.CheckInstall`
(`src/patcher/KpmEdition.cs`), which the install, the dry run and `detect` all call,
so the command line cannot say yes where the install would say no. Each refusal is
tagged with its kind where it is thrown (`Failure.Tag`, `src/patcher/InstallCore.cs`),
without changing its type or its message, and the kind picks the exit code. The
executable is recognised by `GameExecutable.Identify` alone, by length and SHA-256,
as everywhere else in the installer; the command line has no recognition of its own.

The parsing, the config file, the JSON and the exit codes are
`src/patcher/CommandLine.cs`. `Program.Main` hands it any argument list that starts
with a command name, `--help` or `--version`; the older switches (`--in-place`,
`--restore`, `--apply-settings` and the test switches) are unchanged.

## 2. Running it: it is a Windows program

The installer is built as a Windows (GUI subsystem) program so that double-clicking
it opens the window without a console. A shell starts such a program and, unless it
reads its output, does not wait for it. Measured on 2026-12-08:

| How it is started | Waits, and gives the exit code | Output |
| --- | --- | --- |
| A batch file (`.cmd`, `.bat`): `"KMRP-Windows-1.6.1.exe" install ...` | yes, `%ERRORLEVEL%` | in the console |
| PowerShell, output piped: `& $kmrp install ... \| Out-Host`, or `\| ConvertFrom-Json` | yes, `$LASTEXITCODE` | through the pipe |
| PowerShell: `Start-Process -Wait -PassThru -NoNewWindow ...` | yes, `.ExitCode` | in the console, or the file `-RedirectStandardOutput` names |
| PowerShell, not piped: `& $kmrp install ...` | **no**: the prompt comes back at once and `$LASTEXITCODE` is not set | appears later, under the prompt |
| A program: `CreateProcess` then wait (.NET `Process.Start` with `UseShellExecute = false` and `WaitForExit`, Python `subprocess.run`) | yes | the pipes it redirects |

So in PowerShell, always pipe it. Where the output is not redirected the installer
attaches to the console of the program that started it (`AttachConsole`) and writes
with `WriteConsoleW`, so paths in any language show as they are. Redirected output is
UTF-8 without a byte order mark. The JSON document is ASCII: everything outside it is
written as `\u` escapes, so it reads the same in any console code page.

It never asks anything and never opens a window: there is no prompt to answer, and
`--non-interactive` is accepted for scripts that pass it, and changes nothing.

## 3. Commands and options

```
KMRP-Windows-1.6.1.exe detect    (--game-dir DIR | --exe FILE) [--json] [--quiet]
KMRP-Windows-1.6.1.exe install   (--game-dir DIR | --exe FILE) [--preset recommended|saved|installed]
                                 [--config FILE.json] [--FEATURE on|off ...] [--resolution auto|WxH]
                                 [--dry-run] [--force] [--json] [--quiet] [--non-interactive]
KMRP-Windows-1.6.1.exe verify    (--game-dir DIR | --exe FILE) [--preset ...] [--config FILE.json]
                                 [--FEATURE on|off ...] [--json] [--quiet]
KMRP-Windows-1.6.1.exe uninstall (--game-dir DIR | --exe FILE) [--dry-run] [--json] [--quiet]
KMRP-Windows-1.6.1.exe help [COMMAND]      (also --help, -h, /?, and COMMAND --help)
KMRP-Windows-1.6.1.exe version [--json]    (also --version)
```

| Option | Meaning |
| --- | --- |
| `--game-dir DIR` | The game folder; `swkotor.exe` in it is found in any letter case. |
| `--exe FILE` | The executable itself, for a game whose executable is named otherwise. Exactly one of the two. |
| `--json` | One JSON document on stdout (section 6); the installer's messages go to stderr. |
| `--quiet` | No messages; errors still go to stderr. |
| `--dry-run` | `install` and `uninstall`: make every check, say what would be done, write nothing. |
| `--force` | `install`: install this build again even when it is installed whole with the same settings. |
| `--preset NAME` | Where the settings start (section 4). |
| `--config FILE` | A JSON config file (section 5). |
| `--FEATURE on\|off` | One setting, by its key in the table below. `--high-fps` also takes `auto`. `true` and `false` are accepted for `on` and `off`. |
| `--resolution auto\|WxH` | The size `swkotor.ini` starts the game at. `auto`, the default, is the window's choice: the display's current size where KMRP covers it. A size KMRP does not cover is refused. An install over KMRP keeps the size already in `swkotor.ini` either way, as the window does. |

An option is written `--name value` or `--name=value`. The command line is checked
before anything is read: an unknown command or option, an option given twice, one the
command does not take (`--resolution` for `detect`), a missing value or a value that is
not one of those listed all stop it with exit code 2, and nothing is read or written.

The features are the window's Advanced Settings, by the keys the install's own record
uses (the `settings` row of `KMRP\kpm.manifest`):

| Key | Advanced Settings name | Shipped default | On build 514081 |
| --- | --- | --- | --- |
| `controller` | Native Controller Support | on | installed |
| `driver-compatibility` | Modern Driver Compatibility | on | left out |
| `map-notes` | Area Map Marker Fixes | on | installed |
| `hd-icons` | HD Item Icons | on | installed |
| `high-fps` | High FPS Fix | auto: on where the display reports above 60 Hz (62 Hz or more) | left out |
| `empty-containers` | Marked Empty Containers | on | left out |
| `female-talk-table` | dialogF.tlk Support | on | accepted, no effect: the executable reads `dialogf.tlk` for a female player itself, and the eight hooks are left out |
| `debug-logs` | Debug Logs | off | installed |

The defaults are `KmrpSettings`' constants (`src/patcher/InstallCore.cs`); the command
line has none of its own. EAX, fonts, text, icon and HUD sizes are options in the
game, not in the installer, and the command line does not set them.

## 4. Presets and how settings are chosen

The settings of a run are, in this order, each overriding the one before:

1. the preset: `--preset`, else the config file's `"preset"`, else `recommended`;
2. the config file's `"features"`;
3. the `--FEATURE` options.

| Preset | Starts from |
| --- | --- |
| `recommended` | The shipped defaults in the table above, whatever this PC's saved settings say. The default, so that a modpack installs the same everywhere. |
| `saved` | The Advanced Settings saved on this PC (`%LOCALAPPDATA%\KMRP\settings.json`), as the window would install. |
| `installed` | The settings the install in this game was made with, from its record. For a repair or an upgrade that keeps them. Refused (exit 2) where nothing is installed or the install does not record them (installs before 2026-11-10). |

Settings chosen on the command line hold for that run only: the settings file is
never written (`KmrpSettings.ForThisRunOnly`, `UseDefaultsForThisRun`). A modpack's
install does not change what the player's window shows.

A feature that is left out on this executable (the table above, build 514081) and is
asked for explicitly, by `--FEATURE on` or as `true` in the config file, is refused with
exit code 2, since the install could not do what was asked. Left out by a preset, it is
skipped and said, as the window does.

## 5. The config file

UTF-8, with or without a byte order mark, at most 64 KB, one JSON object (RFC 8259):

```json
{
  "schemaVersion": 1,
  "preset": "recommended",
  "resolution": "auto",
  "features": {
    "controller": true,
    "high-fps": "auto",
    "debug-logs": false
  }
}
```

| Name | Required | Value |
| --- | --- | --- |
| `schemaVersion` | yes | `1`. A file of another version is refused rather than half understood. |
| `preset` | no | `"recommended"`, `"saved"` or `"installed"`. |
| `resolution` | no | `"auto"` or `"WxH"`, as `--resolution`. |
| `features` | no | An object of feature keys (section 3), each `true` or `false`; `high-fps` also `"auto"`. |

The file is data from somewhere else, so it is read strictly: any other name, a
duplicate name, a wrong type, a comment, a trailing comma, text after the object or
nesting deeper than 32 levels is refused with exit code 2 and a message giving the
character. It cannot name a game folder or a path: where KMRP installs is always
given on the command line.

## 6. JSON output

With `--json` stdout holds one line, one object, with these fields in this order:

| Field | Value |
| --- | --- |
| `schemaVersion` | `1`. A field may be added in a later version; none is removed or changes meaning within version 1. |
| `command` | The command as given. |
| `ok` | `true` exactly when `exitCode` is 0. |
| `exitCode` | The process's exit code (section 7). |
| `status` | The outcome, below; `"error"` when the run stopped with an error. |
| `installer` | `{"version": "1.6.1-beta.1", "build": "2026-12-08T03:10:00+02:00"}`: this installer. |
| `gameDir` | The game folder as a full path, or `null` before one was found. |
| `dryRun` | Whether `--dry-run` was given. |
| `result` | What the command found or did, below, or `null` after an error. |
| `messages` | The installer's messages in order: the lines the window's log shows. |
| `error` | `null`, or `{"kind": ..., "message": ...}`, the kind as in section 7. |

`status` and `result` by command:

| Command | `status` | `result` holds |
| --- | --- | --- |
| `detect` | `ready`, `installed`, `older-install`, `newer-install`, `needs-repair`, `damaged-record`, `legacy-install`, `unsupported`, `not-found` | `executable` (`file`, `size`, `sha256`, `recognized`, `edition`, `description`, `build` `"514077"` or `"514081"`, `largeAddressAware`), `prerequisites` (`swkotorIni`, `binkw32`), `route` (`kmrp-runtime` or `kpm-managed`), `kpmFile`, `installed` (`kind`, `version`, `build`, `comparedToInstaller`, `kpmManaged`, `resolution`, `features`, `needsRepair`), `installBlocked` (`null`, or the `kind` and `message` an install would refuse with now), `features` (each `key`, `name`, `default`, `available`, `note`), `warnings` |
| `install` | `installed`, `settings-applied`, `unchanged`, `planned` (dry run), `verification-failed` | `action` (`install`, `upgrade`, `repair`, `reinstall`, `replace-legacy`, `apply-settings`, `unchanged`), `route`, `installed` (as `detect`'s), `verification` (as `verify`'s result). A dry run: `action`, `route`, `kpmFile`, `resolution`, `features`, `patches`, `writes` (`gameFolder`, `outside`), `notes` |
| `verify` | `ok`, `failed`, `not-installed` | `executable`, `installed`, `checkedFiles`, `problems`, `warnings` |
| `uninstall` | `restored`, `not-installed`, `planned` (dry run) | `action`; after a restore `after`, `detect`'s status now. A dry run: `route`, `kpmTookOver`, `kpmRuntimeRemoved`, `remove`, `keepChanged`, `putBack`, `largeAddressAwareCleared`, `kpatchesRemoved` |

Messages are shown with the user profile's path written as `%USERPROFILE%`, on the
screen, in `messages` and in the install log, so output pasted into a bug report
does not carry the player's account name. `gameDir` is the path as it is, since a
script needs it.

## 7. Exit codes

| Code | `error.kind` | Meaning | Examples |
| --- | --- | --- | --- |
| 0 | | Success | Installed, settings applied, already installed (`unchanged`), uninstalled, nothing to uninstall, a dry run that would succeed, `detect` on a supported game, `verify` whole |
| 1 | `installation-error` | The install or restore failed after it began; what it changed was undone | A file in use, a full disk, no permission |
| 2 | `invalid-arguments` | The command line or the config file is wrong, or asks for something this game cannot have | An unknown option, a bad config, `--high-fps on` on build 514081, `--preset installed` with nothing installed |
| 3 | `unsupported-executable` | Not an executable KMRP installs on; nothing was changed | A modified or unknown `swkotor.exe`; since 2026-12-08, a folder or file in the Microsoft Store (Xbox) edition, which has no `swkotor.exe` and is told by its `MicrosoftGame.config` |
| 4 | `conflict` | Something in the game folder or on the PC stops it; nothing was changed | Another KMRP installer on this folder, the game running from it, a newer KMRP build installed, a damaged install record, KOTOR Patch Manager managing a build 514081 game |
| 5 | `missing-prerequisite` | A file the game needs is missing; nothing was changed | `swkotor.exe`, `swkotor.ini` (start the game once), `binkw32.dll` |
| 6 | `verification-failed` | `verify` found the install not whole or not there, or an install did not verify afterwards | A deleted module, the game's `binkw32.dll` put back by Steam |
| 7 | `rollback-incomplete` | A failed install could not undo everything; the message says what to do | A file that stayed locked during the rollback |

`detect` exits 0 for a game it could read, 3 for an unsupported executable and 5
where there is no executable; its `status` says the rest. `uninstall` with nothing
installed is 0, so it can be run unconditionally. A code never changes meaning.

## 8. What an install does, by route

Before anything is written, `install` makes every check of the window's install
(`CheckInstall`): the executable, the install record, `swkotor.ini`, `binkw32.dll`,
KOTOR Patch Manager's files, and the guard against a second installer or the
running game. A refusal changes nothing. After that, a failure undoes what was
written (`RollBack`), and the exit code is 1, or 7 when the undo was incomplete.
When it succeeds, it verifies the result (section 9) before it exits 0.

The route is decided by the game folder alone, as in the window: a
`binkw32Hooked.dll`, `KotorPatcher.dll`, `patch_config.toml` or
`kpm_install_state.json` that KMRP's record does not account for is KOTOR Patch
Manager's.

| Route | What KMRP writes |
| --- | --- |
| `kmrp-runtime` (no KPM files) | KOTOR Patch Manager's runtime as KPM lays it out (`binkw32.dll` proxy, the game's own kept as `binkw32Hooked.dll`, `KotorPatcher.dll`, `patch_config.toml`, `patches\*.dll`), `configs\kmrp.ini`, the art pack, `swkotor.ini` display keys, the 4 GB flag in `swkotor.exe` (not Steam's), and `KMRP\` with the record, licences, OpenAL Soft, logs and the `swkotor.ini` backup |
| `kpm-managed` (KPM's files present) | KMRP's `.kpatch` files in KPM's patch folder (from `%APPDATA%\KPatchLauncher\settings.json`), or in `KPM patches\` in the game folder; the art pack, `swkotor.ini` and `KMRP\`. KPM's own files are left to it; the player ticks KMRP in KPM and presses Apply. Refused (exit 4) on build 514081, which KPM's app does not support. |

Outside the game folder, either route sets the Windows high-DPI setting for this
`swkotor.exe` under `HKCU\Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers`
and fills the art cache in `%LOCALAPPDATA%\KMRP\cache`; `uninstall` takes both out.
`install --dry-run` lists all of it for the game at hand (`writes`).

Nothing of the player's is overwritten: a file the install would write that is
already there and not KMRP's is refused or left alone, as in the window. Talk tables
(`dialog.tlk`, `dialogf.tlk`), the `Override` folder, fonts, saves and every other
file KMRP did not write are not touched; the test checks each of them byte for byte.
A `dialogf.tlk` that does not belong with `dialog.tlk` is warned about (`warnings`),
not changed.

Run again:

| The game has | `install` does |
| --- | --- |
| No KMRP | installs (`install`) |
| This build, whole, the same settings | nothing (`unchanged`, exit 0); `--force` installs again (`reinstall`) |
| This build, other settings | changes only what the settings own (`apply-settings`), or installs again where that cannot be done, as the window's Apply New Settings |
| An older build, or one installed by the standalone installer | upgrades (`upgrade`, `replace-legacy`) with the settings chosen now |
| An install that needs repair | installs again (`repair`) |
| A newer build | refuses, exit 4: restore it first with that build's installer, or `uninstall` |

## 9. Verify

`verify` reads; it changes nothing. The install is whole when its record is readable
and finished, every file it recorded is there, the game's own `binkw32.dll` is still
aside where KMRP's runtime is used, `patch_config.toml` loads KMRP's patch and the
controller patch as recorded, and the executable is one KMRP knows. A file that
changed since install is a warning, not a failure: KOTOR Patch Manager's Apply
rewrites them, and a player's edits are theirs. With `--preset`, `--config` or
`--FEATURE` options it also checks that the install was made with those settings.

## 10. What was tested, and what was not

`Test-HeadlessInstaller.ps1` (`python testing/run_regression.py --only Test-HeadlessInstaller`)
builds throwaway game folders from `build-inputs/swkotornopatch.exe` (CD 1.03,
SHA-256 `761F9466...9886`) with spaces and letters outside ASCII in every path, a
fake `binkw32.dll`, talk tables, an Override mod, a font and a save, and checks:

| Area | Checked |
| --- | --- |
| Parsing and help | 17 argument errors exit 2 with a JSON error; `--help`, `install --help`, `--version`, `version --json`; `--quiet` |
| `detect` | a clean executable, one byte changed (exit 3), no executable (exit 5), `--exe`, the hash reported, nothing written |
| Presets, overrides, config | the recommended patches; config then options; 12 bad config files refused; a byte order mark accepted |
| `install` | first install, its record and log; the same again `unchanged` with the folder byte for byte as it was; a setting changed in place; `--preset installed`; `--force` |
| Failure and rollback | an install that fails halfway: exit 1, the folder file for file as before |
| Refusals | a newer build and a damaged record (exit 4, dry run too), no `swkotor.ini` or `binkw32.dll` (exit 5), all writing nothing |
| `verify` | against features; a deleted module found (exit 6), then repaired by `install` |
| `uninstall` | the dry run writes nothing; then every file as before the install but the kept `swkotor.ini` backup and log; again: `not-installed` |
| KPM | a game with KPM's `patch_config.toml`: `kpm-managed`, KPM's file untouched, `KMRP.kpatch` delivered and removed |
| Parity with the window | the older `--in-place` switch (the window's Install) and `install --preset saved` make the same folder, file for file but for the game path and time in two records |
| JSON | every document: one line, ASCII, the fields in order, `exitCode` equal to the process's |
| Build 514081 | with `KMRP_TRANSLATED_EXES` set: `detect`, the left-out features, `--high-fps on` refused, the recommended dry run |

Tried by hand on 2026-12-08, with the installer built that day:

| Area | What was done | Result |
| --- | --- | --- |
| Games played after a command-line install | GOG's executable with Allard's Russian files, the Polish translation on the European executable, Allard's 1.72: `install --debug-logs on`, new female and male characters, saves loaded (build-514081.md, translated-executables.md), then `uninstall` | each played as installed; each folder as before but `KMRP\logs`, `KMRP\backups` and the game's own files |
| GOG's executable | the same install, a start to the main menu, `uninstall --dry-run`, `uninstall` | Modern Driver Compatibility's `K1DriverCompat.ini` and log listed under `remove` and removed |
| Steam's executable (`34E6D971...`), from Windows PowerShell 5.1 | `detect`, `install --dry-run`, `install`, `verify` (JSON and plain), `uninstall`, `uninstall` again | `ready`, `planned`, `installed` with the executable byte for byte Steam's, `ok`, `restored`, `not-installed`; the folder as before |
| The game running from the folder | `install`, `detect` | exit 4, "KOTOR is running from this folder"; `detect` reports the block; nothing changed |
| A second installer during an install | `install` a second after another `install` started | the second exits 4, "Another KMRP installer is working on this game folder"; the first finishes and verifies |

Not tested: a game KOTOR Patch Manager's app has applied patches to, as opposed to
one with its `patch_config.toml`; KOTORganizer's virtual folders; Wine and Proton; a
modpack installer calling it (KGMP's own scripts). The Linux AppImage and the Mac
app have no unattended command line of this kind: the AppImage's `find`, `sizes`,
`inspect`, `install` and `restore` and the Mac's `kmrp-mac.sh install --yes` take no
presets, no config file and no `--json`, and do not use these exit codes.

## 11. Examples

All of these were run as written, with the paths changed.

PowerShell, a whole install with checks:

```powershell
$kmrp = "C:\Downloads\KMRP-Windows-1.6.1.exe"
$game = "C:\Games\Star Wars Knights of the Old Republic"
$detect = & $kmrp detect --game-dir $game --json | ConvertFrom-Json
if ($detect.status -notin "ready", "installed", "older-install", "needs-repair") {
    throw "KMRP cannot install here: $($detect.status) $($detect.result.installBlocked.message)"
}
$install = & $kmrp install --game-dir $game --preset recommended --non-interactive --json | ConvertFrom-Json
if ($LASTEXITCODE -ne 0) { throw "KMRP install failed ($LASTEXITCODE): $($install.error.message)" }
```

PowerShell, the plain text, waited for:

```powershell
& $kmrp install --game-dir $game --dry-run | Out-Host
& $kmrp verify --game-dir $game | Out-Host; "exit $LASTEXITCODE"
```

A batch file:

```bat
@echo off
set "KMRP=C:\Downloads\KMRP-Windows-1.6.1.exe"
set "GAME=C:\Games\Star Wars Knights of the Old Republic"
"%KMRP%" install --game-dir "%GAME%" --preset recommended --controller off --non-interactive
if errorlevel 1 (
    echo KMRP did not install, exit code %ERRORLEVEL%
    exit /b %ERRORLEVEL%
)
"%KMRP%" verify --game-dir "%GAME%" --controller off
```

With a config file, and the JSON kept:

```bat
"%KMRP%" install --game-dir "%GAME%" --config "%~dp0kmrp.json" --json > "%TEMP%\kmrp-install.json"
```

### A modpack: KGMP

KGMP 1.1 ships the European executable, build 514081 (SHA-256 `F96AC62B...8137`;
its 4 GB-flagged form `BEAB0276...1ED3`), on which KMRP installs its own two patches
and leaves out High FPS Fix, Marked Empty Containers and Modern Driver Compatibility
(build-514081.md). A modpack installer that runs KMRP after its own files are in
place:

```bat
@echo off
rem KGMP's files are in %GAME% by now. KMRP last, so its install record sees them.
set "KMRP=%~dp0KMRP-Windows-1.6.1.exe"
"%KMRP%" detect --game-dir "%GAME%" --json > "%TEMP%\kmrp-detect.json"
if errorlevel 1 goto :kmrp_skip
"%KMRP%" install --game-dir "%GAME%" --preset recommended --non-interactive --json > "%TEMP%\kmrp-install.json"
if errorlevel 1 goto :kmrp_failed
"%KMRP%" verify --game-dir "%GAME%" --quiet
if errorlevel 1 goto :kmrp_failed
echo KMRP installed.
goto :eof
:kmrp_skip
echo This game's swkotor.exe is not one KMRP supports; KMRP was not installed.
goto :eof
:kmrp_failed
echo KMRP did not install (exit code %ERRORLEVEL%); see %TEMP%\kmrp-install.json.
exit /b 1
```

On KGMP, `--high-fps on`, `--empty-containers on` or `--driver-compatibility on` is
refused with exit 2; leave them out. If the player has let KOTOR Patch Manager manage
the game, the install refuses with exit 4 and says how to hand the game back.
Uninstall is `"%KMRP%" uninstall --game-dir "%GAME%"`, which also exits 0 when KMRP
is not there.

## 12. Upgrade, reinstall, uninstall

* **Upgrade:** run the new installer's `install`. It replaces the older build with the
  settings given; add `--preset installed` to keep the ones the old install had.
* **Reinstall or repair:** `install` repairs an install that needs it by itself;
  `install --force` installs the same build again.
* **Uninstall:** `uninstall`, as Restore Original: KMRP's files go, the game's
  `binkw32.dll`, `swkotor.ini` keys and the 4 GB flag come back. A file KMRP wrote
  that changed since is left in place and said. Modern Driver Compatibility's
  `K1DriverCompat.ini` and `logs\K1DriverCompat.log`, which it writes while the game
  runs, go too, unless they were there before KMRP; a dry run lists them under `remove`.
  The `swkotor.ini` backup and the install log stay in `KMRP\backups` and `KMRP\logs`.

## 13. Troubleshooting

| Symptom | Cause and fix |
| --- | --- |
| PowerShell prints nothing and `$LASTEXITCODE` is empty | It was not piped: section 2. Add `\| Out-Host`. |
| PowerShell: "The term 'KMRP-Windows-1.6.1.exe' is not recognized" | PowerShell does not run a program from the current folder by its name alone: write `.\KMRP-Windows-1.6.1.exe`, or the full path. |
| Exit 3 | `swkotor.exe` is not one of the executables in section 14, often a cracked or otherwise patched one. Put the original back. |
| Exit 3, "Microsoft Store (Xbox) edition" | The folder is the Store's KOTOR: the original Xbox game in Microsoft's emulator, which KMRP cannot patch. Install the PC game from Steam or GOG and point the installer at that. |
| Exit 4, "Another KMRP installer" or "KOTOR is running" | Close the other installer or the game. |
| Exit 4, "newer build" | A newer KMRP is installed; use its installer, or `uninstall` with it first. |
| Exit 4, "damaged" | `KMRP\kpm.manifest` cannot be trusted; restore the game's files (Steam: Verify integrity), delete it, install again. |
| Exit 5 | Start the game once (it writes `swkotor.ini`), or restore `binkw32.dll` (Steam: Verify integrity). |
| Exit 6 after Steam verified the game | Steam put its `binkw32.dll` back; `install` repairs it. |
| Exit 7 | Close KOTOR and anything using its files, then run `uninstall` to finish. |

The install log is `KMRP\logs\install.log` in the game folder; the command line's
lines in it start with `Command line`.

## 14. Supported executables

From `GameExecutable` (`src/patcher/InstallCore.cs`), each unmodified or with the
4 GB flag set:

| Edition | Length | SHA-256 | With the 4 GB flag |
| --- | --- | --- | --- |
| CD 1.03, editable | 4,042,752 | `761F9466F456A83909036BAEBB5C43167D722387BE66E54617BA20A8C49E9886` | `CA9D22EACB5BDFA8E2AD3F8935B0E8E2FED72DA8132D0622D576A650AA7E1889` |
| GOG | 4,042,752 | `9C10E0450A6EECA417E036E3CDE7474FED1F0A92AAB018446D156944DEA91435` | `01B808251B3EE85F86F4C893FD4EE1A0448F94D9316FE9B09BD8B222C2B4132F` |
| Steam | 4,395,008 | `34E6D971C034222A417995D8E1E8FDD9F8781795C9C289BD86C499A439F34C88` | never set: Steam refuses a changed executable |
| European, build 514081 (Polish translation, KGMP 1.1) | 4,042,752 | `F96AC62BEE256DAC66B3F7DA3ED62DA4005B4710868E33FD0DB51164015D8137` | `BEAB02769EBD83FAAE4BC8105D545FE736163808D937FAB7B45774080CF11ED3` |
| Russian, build 514081 (Allard's 1.72) | 4,042,752 | `7B961A140667336D22B06686CBDCBE2DDDF8A0EA13C20A27B63BDC57A75D7628` | `ECF6FA433068E361674A26091C7AE1CD686AC6FEB15BCE2892C20E015AD13E76` |

An executable installed by the standalone KMRP installer (before 2026-09-29) is also
recognised, and `install` replaces it (`replace-legacy`).

## 15. What is deliberately not changed

* **The window.** It runs exactly as before; the command line only calls what its
  buttons call. The older switches keep their arguments and exit codes.
* **Recognition.** No hash was added and none loosened; the command line asks
  `GameExecutable`, which the window asks.
* **Defaults.** The `recommended` preset is the window's shipped defaults; the
  command line has no defaults of its own.
* **The player's settings file.** Never written by the command line.
* **KOTOR Patch Manager.** Its runtime and app are untouched; no injector of KMRP's
  own. KMRP installs for it exactly as the window does.

## 16. Verifying by hand

```powershell
$kmrp = (& .\tools\kmrp_version.ps1 -WindowsInstaller)
& $kmrp --help | Out-Host
& $kmrp detect --game-dir "C:\path\to\a copy of the game" --json | Out-Host
python testing/run_regression.py --only Test-HeadlessInstaller
```

The checks that catch this subsystem's mistakes: that the exit code PowerShell sees
is the one in the JSON (section 2: an unpiped call gives none); that a dry run's
folder listing is unchanged; that an `uninstall` leaves the folder as before the
install, file for file, but `KMRP\backups` and `KMRP\logs`.
