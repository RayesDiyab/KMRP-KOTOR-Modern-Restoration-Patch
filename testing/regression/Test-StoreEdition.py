#!/usr/bin/env python3
"""The installers' recognition of the Microsoft Store (Xbox) edition of KOTOR (StoreEdition,
InstallCore.cs) through their own code (StoreEditionSelfTest.cs, compiled with src/patcher's sources
as build_kmrp.ps1 compiles the installer): the package description in the chosen folder, above it or
in its Content folder; another Store game, an oversized file and an empty folder not taken for it;
and the command line's exit 3 for it. In a throwaway folder under build/, with no game file and none
of the player's settings. Run: python testing/regression/Test-StoreEdition.py"""
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
CSC = Path(r'C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe')
SOURCES = ['KmrpPatcher.cs', 'AbilityIconGenerator.cs', 'GameArtGenerator.cs', 'ControllerPromptGenerator.cs',
           'AssemblyInfo.cs', 'KpmEdition.cs', 'GuiBlend.cs', 'InstallCore.cs', 'InstallPlatform.cs',
           'InstallPlatform.Windows.cs', 'ArtPreparation.cs', 'ArtProgress.cs', 'LightField.cs',
           'HeadlessOperations.cs', 'CommandLine.cs']


def main():
    if not CSC.is_file():
        raise SystemExit(f'{CSC} is missing')
    out = ROOT / 'build/store-edition-check'
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    exe = out / 'StoreEditionSelfTest.exe'
    args = [str(CSC), '/nologo', '/target:exe', '/platform:anycpu', '/main:Kmrp.StoreEditionSelfTest',
            '/out:' + str(exe), '/reference:System.dll', '/reference:System.Core.dll', '/reference:System.Drawing.dll',
            '/reference:System.IO.Compression.dll', '/reference:System.IO.Compression.FileSystem.dll',
            '/reference:System.Windows.Forms.dll']
    args += [str(ROOT / 'src/patcher' / name) for name in SOURCES]
    args.append(str(ROOT / 'testing/regression/StoreEditionSelfTest.cs'))
    built = subprocess.run(args, capture_output=True, text=True, errors='replace')
    if built.returncode:
        print(built.stdout[-4000:])
        raise SystemExit('the self-test did not compile')
    return subprocess.run([str(exe), str(out / 'work')], cwd=out).returncode


if __name__ == '__main__':
    sys.exit(main())
