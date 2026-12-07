#!/usr/bin/env python3
"""Compile and run the WAV image reader of KMRP's OpenAL Soft sounds
(src/controller-native/K1WavImage.h) on good, odd and broken files, each fenced by a page that
cannot be read; no game required (docs/audio-audit-1.6.1.md, OA-1 to OA-3)."""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402


def main():
    out = ROOT / 'build/wav-image-check'
    out.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = out / 'wav-image.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/wav_image_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    subprocess.run([str(exe)], cwd=out, check=True)


if __name__ == '__main__':
    main()
