#!/usr/bin/env python3
"""Compile and run Advanced Sound Options' row state (src/controller-native/K1SoundOptionsState.h,
the code the module compiles) on fake outputs: Default, Cancel, OK, rows hidden by EAX Off,
Headphones 3D modes the output cannot give, a change of output with the screen open (second audit
S-1) and EAX 1 or 2 raised to 3 at the start; no game (docs/audio-audit-1.6.1.md)."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402


def main():
    out = ROOT / 'build/sound-options-state-check'
    out.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = out / 'sound-options-state.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/sound_options_state_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe), 'kernel32.lib']
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    subprocess.run([str(exe)], cwd=out, check=True)


if __name__ == '__main__':
    main()
