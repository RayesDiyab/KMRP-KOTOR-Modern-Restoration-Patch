#!/usr/bin/env python3
"""Compile and run KMRP Reverb's blend at doorways (macos/tools/kmrp-doorway-blend.h) on the
Dantooine Enclave's doorways; no game required (docs/eax-openal-soft.md, section 9.4)."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402


def main():
    out = ROOT / 'build/doorway-blend-check'
    out.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = out / 'doorway-blend.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/doorway_blend_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    subprocess.run([str(exe)], cwd=out, check=True)


if __name__ == '__main__':
    main()
