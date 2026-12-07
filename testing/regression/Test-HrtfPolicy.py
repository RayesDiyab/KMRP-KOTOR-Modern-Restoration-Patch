#!/usr/bin/env python3
"""Compile and run Headphones 3D's policy (src/controller-native/K1HrtfPolicy.h) on a fake OpenAL:
the request for Auto, On and Off, a missing ALC_SOFT_HRTF or ALC_SOFT_output_mode, a missing
alcResetDeviceSOFT, a failed reset, stereo, 7.1 and refusing outputs, the capability probe and the
choices it offers, a saved On kept while it runs as Auto, the words shown and the choice kept in an
INI file. No game, no sound device (docs/eax-openal-soft.md, section 11)."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402


def build(out):
    """The harness built as 32-bit, as the game and soft_oal.dll are; its path."""
    out.mkdir(parents=True, exist_ok=True)
    exe = out / 'hrtf-policy.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/hrtf_policy_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vcvarsall() + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    return exe


def main():
    out = ROOT / 'build/hrtf-policy-check'
    exe = build(out)
    subprocess.run([str(exe), 'fake'], cwd=out, check=True)


if __name__ == '__main__':
    main()
