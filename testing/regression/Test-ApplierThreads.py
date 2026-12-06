#!/usr/bin/env python3
"""The applier's thread pause (OtherThreads, src/controller-native/K1KpmApplier.cpp) with a
thread waiting in a function that a run's code called, as on Steam, where the game is running
when KMRP's module applies its runs; no game required.

Built x86, as the module is, from testing/regression/applier_threads_harness.cpp, which
includes the applier's source. The thread must be seen by its return address when the run
changes the bytes it returns to, and let be when the run changes only bytes before them
(audit F-02, 2026-12-05)."""
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402

OUT = ROOT / 'build/applier-threads-check'


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = OUT / 'applier_threads_harness.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/MT', '/W3',
            '/I' + str(ROOT / 'src/controller-native'),
            str(ROOT / 'testing/regression/applier_threads_harness.cpp'),
            '/Fo' + str(OUT / 'harness.obj'), '/Fe' + str(exe), '/link', 'user32.lib']
    cmd = OUT / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    return subprocess.run([str(exe)], cwd=OUT, timeout=120).returncode


if __name__ == '__main__':
    sys.exit(main())
