#!/usr/bin/env python3
"""The installer's handling of a translation (issue 129) through its own code
(TranslatedExecutableSelfTest.cs, compiled with src/patcher's sources as build_kmrp.ps1 compiles the
installer): the translations' executables, the European build 514081, known by hash as supported
executables of their own, what the installer's second step calls them, and the warning for a
dialogf.tlk that does not belong with dialog.tlk. In a throwaway folder under build/, with no game file and none of the player's
settings. Run: python testing/regression/Test-TranslatedExecutable.py"""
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
    out = ROOT / 'build/translated-executable-check'
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    exe = out / 'TranslatedExecutableSelfTest.exe'
    args = [str(CSC), '/nologo', '/target:exe', '/platform:anycpu', '/main:Kmrp.TranslatedExecutableSelfTest',
            '/out:' + str(exe), '/reference:System.dll', '/reference:System.Core.dll', '/reference:System.Drawing.dll',
            '/reference:System.IO.Compression.dll', '/reference:System.IO.Compression.FileSystem.dll',
            '/reference:System.Windows.Forms.dll']
    args += [str(ROOT / 'src/patcher' / name) for name in SOURCES]
    args.append(str(ROOT / 'testing/regression/TranslatedExecutableSelfTest.cs'))
    built = subprocess.run(args, capture_output=True, text=True, errors='replace')
    if built.returncode:
        print(built.stdout[-4000:])
        raise SystemExit('the self-test did not compile')
    return subprocess.run([str(exe), str(out / 'work')], cwd=out).returncode


if __name__ == '__main__':
    sys.exit(main())
