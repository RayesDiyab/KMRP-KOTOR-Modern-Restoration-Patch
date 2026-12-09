# Headless Mode: install KMRP from a script

> **Guide.** The short version of [headless-installer.md](headless-installer.md), the full
> reference. Held to [the documentation standard](documentation-standard.md). Every command
> here is one the reference ran on throwaway game folders with the 1.6.1 installer.

Headless Mode installs, checks and removes KMRP without the installer's window, for
modpacks, scripts and anyone who prefers a terminal. It is part of the Windows installer
from **1.6.1** on (`KMRP-Windows-1.6.1.exe`); there is nothing else to download. The Linux
AppImage has a smaller command line of its own (`install <game folder>`, `restore <game
folder>`, `--help` lists it), without the options, presets and exit codes below; the Mac
package has none.

## 1. Open a terminal beside the installer

In File Explorer, open the folder that holds `KMRP-Windows-1.6.1.exe`, right-click its empty
space and choose **Open in Terminal**. (Or type `cmd` in the folder's address bar and press
Enter for a Command Prompt.)

## 2. Install

Replace the game folder with yours.

**PowerShell** (Windows Terminal's default):

```powershell
.\KMRP-Windows-1.6.1.exe install --game-dir "C:\Games\KOTOR" | Out-Host
```

**Command Prompt or a `.bat` file:**

```bat
KMRP-Windows-1.6.1.exe install --game-dir "C:\Games\KOTOR"
```

In PowerShell, always end the line with `| Out-Host`. The installer is a window program,
and without the pipe PowerShell neither waits for it nor shows its output.

That is all. The install is the same as the window's **Start Patching** with its default
settings.

## 3. The four commands

| Command | What it does | Changes files |
| --- | --- | --- |
| `detect` | Says what is in the game folder: which `swkotor.exe`, whether KMRP is installed | no |
| `install` | Installs, upgrades or repairs KMRP | yes |
| `verify` | Checks that the install is whole | no |
| `uninstall` | Puts the original files back, as **Restore Original** does | yes |

Every command needs the game: `--game-dir "<folder>"`, or `--exe "<path to swkotor.exe>"`.

## 4. Choosing the settings

Each Advanced Setting of the window is an option, `on` or `off`:

| Option | Setting | Default |
| --- | --- | --- |
| `--controller` | Native Controller Support | on |
| `--driver-compatibility` | Modern Driver Compatibility | on |
| `--map-notes` | Area Map Marker Fixes | on |
| `--hd-icons` | HD Item Icons | on |
| `--high-fps` | High FPS Fix (`on`, `off` or `auto`: on above 60 Hz) | auto |
| `--empty-containers` | Marked Empty Containers | on |
| `--female-talk-table` | dialogF.tlk Support | on |
| `--debug-logs` | Debug Logs | off |

For example, without controller support:

```bat
KMRP-Windows-1.6.1.exe install --game-dir "C:\Games\KOTOR" --controller off
```

Where the settings start:

* `--preset recommended`, the default: the defaults above, the same on every PC.
* `--preset saved`: the Advanced Settings saved on this PC, as the window would install.
* `--preset installed`: the settings the current install was made with, for an upgrade
  that keeps them.

Settings given on the command line hold for that run only. They never change what the
window shows the player next time.

## 5. Did it work? Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Success |
| 1 | The installation failed |
| 2 | The command line or config file is wrong |
| 3 | This `swkotor.exe` is not supported (or it is the Microsoft Store edition) |
| 4 | Something is in the way: the game or another installer is running, a newer KMRP is installed, or KOTOR Patch Manager manages the game |
| 5 | Something is missing: start the game once so `swkotor.ini` exists, or let Steam verify the game |
| 6 | `verify`: the install is not whole, or not there |
| 7 | An undo did not finish: close the game and run `uninstall` |

A batch file reads it with `if errorlevel 1`; PowerShell with `$LASTEXITCODE` after
`| Out-Host`. What happened is also written to `KMRP\logs\install.log` in the game folder.

## 6. A modpack script

Run KMRP after the modpack's own files are in place:

```bat
@echo off
set "KMRP=%~dp0KMRP-Windows-1.6.1.exe"
set "GAME=C:\Games\KOTOR"

"%KMRP%" detect --game-dir "%GAME%" --quiet
if errorlevel 1 (
    echo This swkotor.exe is not one KMRP supports; KMRP was not installed.
    goto :eof
)
"%KMRP%" install --game-dir "%GAME%" --non-interactive
if errorlevel 1 (
    echo KMRP did not install, exit code %ERRORLEVEL%.
    exit /b 1
)
"%KMRP%" verify --game-dir "%GAME%" --quiet
if errorlevel 1 exit /b 1
echo KMRP installed.
```

## 7. More

* **Try first:** add `--dry-run` to `install` or `uninstall` to see what it would do.
* **For a program to read:** add `--json` for one JSON document on the output.
* **Many settings at once:** `--config kmrp.json`.
* **Upgrade:** run the new installer's `install`; add `--preset installed` to keep the old
  settings.
* **Help:** `KMRP-Windows-1.6.1.exe --help`, or `help install` for one command.

JSON output, config files, translations' executables and every message are in the full
reference, [headless-installer.md](headless-installer.md).
