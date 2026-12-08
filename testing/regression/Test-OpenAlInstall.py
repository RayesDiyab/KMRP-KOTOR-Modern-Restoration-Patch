#!/usr/bin/env python3
"""OpenAL Soft's files in KMRP's folder through the installer's own code (OpenAlInstallSelfTest.cs,
compiled with src/patcher's sources as build_kmrp.ps1 compiles the installer): written and
recorded, a player's own soft_oal.dll kept and never removed, one replaced after install left in
place, a failed install undone, a file in use at removal; in a throwaway folder under build/, with
no game and none of the player's settings.

Also, from the source: Install writes them in both routes, KMRP's own engine and a game KOTOR
Patch Manager already manages (until 2026-12-07 only the first, docs/audio-audit-1.6.1.md KPM-1).
That part reads KpmEdition.cs; the whole Install is not run here, as it reads the player's own
KMRP and KPM settings (Test-InstallerPatch, settings group)."""
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
CSC = Path(r'C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe')
SOURCES = ['KmrpPatcher.cs', 'AbilityIconGenerator.cs', 'GameArtGenerator.cs', 'ControllerPromptGenerator.cs',
           'AssemblyInfo.cs', 'KpmEdition.cs', 'GuiBlend.cs', 'InstallCore.cs', 'InstallPlatform.cs',
           'InstallPlatform.Windows.cs', 'ArtPreparation.cs', 'ArtProgress.cs', 'LightField.cs',
           'HeadlessOperations.cs', 'CommandLine.cs']
DLL = ROOT / 'build/deps/kmrp-openal.dll'
LICENCE = ROOT / 'build/deps/kmrp-openal-LICENSE.txt'


def both_routes():
    """The two writes sit in Install's try block, before `if (engine)`, and nowhere else."""
    text = (ROOT / 'src/patcher/KpmEdition.cs').read_text(encoding='utf-8')
    calls = [m.start() for m in re.finditer(r'WriteOwnedUnlessTheirs\(folder, KmrpFolder\.OpenAl(License)?,', text)]
    assert len(calls) == 2, f'expected the two OpenAL writes once each, found {len(calls)}'
    start = text.index('InstallJournal records = new InstallJournal(targetPath, width, height);')
    # The `if (engine)` that opens InstallEngine's block: since 2026-12-08 (issue 129) a
    # one-line `if (engine)` for K1DC's run files comes first in the try block.
    engine = text.index('                if (engine)\n                {\n', start)   # read_text gives \n line ends
    deliver = text.index('kpatchFolder = DeliverKpatches(', start)
    for at in calls:
        assert start < at < engine < deliver, 'an OpenAL write is not in Install before `if (engine)`'
        line_start = text.rindex('\n', 0, at) + 1
        assert text[line_start:at] == ' ' * 16, 'an OpenAL write is not at the try block\'s level'
    body = text[text.index('private static void InstallEngine('):]
    body = body[:body.index('\n        }\n')]
    assert 'KmrpFolder.OpenAl' not in body, 'InstallEngine still writes OpenAL Soft (KMRP\'s own engine only)'
    print('Install writes OpenAL Soft in both routes', flush=True)


def main():
    for needed in (CSC, DLL, LICENCE):
        if not needed.is_file():
            raise SystemExit(f'{needed} is missing (tools/prepare_openal.ps1 makes the OpenAL Soft files)')
    both_routes()
    out = ROOT / 'build/openal-install-check'
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    exe = out / 'OpenAlInstallSelfTest.exe'
    args = [str(CSC), '/nologo', '/target:exe', '/platform:anycpu', '/main:Kmrp.OpenAlInstallSelfTest',
            '/out:' + str(exe), '/reference:System.dll', '/reference:System.Core.dll', '/reference:System.Drawing.dll',
            '/reference:System.IO.Compression.dll', '/reference:System.IO.Compression.FileSystem.dll',
            '/reference:System.Windows.Forms.dll',
            f'/resource:{DLL},Kmrp.openal.dll', f'/resource:{LICENCE},Kmrp.openal.license']
    args += [str(ROOT / 'src/patcher' / name) for name in SOURCES]
    args.append(str(ROOT / 'testing/regression/OpenAlInstallSelfTest.cs'))
    built = subprocess.run(args, capture_output=True, text=True, errors='replace')
    if built.returncode:
        print(built.stdout[-4000:])
        raise SystemExit('the self-test did not compile')
    subprocess.run([str(exe), str(out / 'games')], cwd=out, check=True)


if __name__ == '__main__':
    main()
