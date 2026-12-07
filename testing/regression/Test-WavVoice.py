#!/usr/bin/env python3
"""A voice given sounds on the real OpenAL Soft that KMRP ships (build/deps/kmrp-openal.dll, made by
tools/prepare_openal.ps1), through src/controller-native/K1WavVoice.h, the code the module
compiles: a good sound, broken ones each leaving the voice silent with its old buffer gone, a good
sound again, and 20,000 loads leaving no buffer behind (docs/audio-audit-1.6.1.md, OA-1).

On OpenAL Soft's null output (ALSOFT_DRIVERS=null): nothing is played on a sound device. The
test's own settings file (ALSOFT_CONF, in the build folder) is read after the player's
%APPDATA%\\alsoft.ini, which is never written."""
from pathlib import Path
import os
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402

DLL = ROOT / 'build/deps/kmrp-openal.dll'


def main():
    if not DLL.is_file():
        raise SystemExit(f'{DLL} is missing: run tools/prepare_openal.ps1 (the build does)')
    out = ROOT / 'build/wav-voice-check'
    out.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = out / 'wav-voice.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/wav_voice_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe), 'kernel32.lib', 'psapi.lib']
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    conf = out / 'test.ini'
    conf.write_text('[general]\nchannels = stereo\nstereo-encoding = basic\n', encoding='ascii')
    env = dict(os.environ, ALSOFT_DRIVERS='null', ALSOFT_CONF=str(conf), ALSOFT_LOGLEVEL='1')
    subprocess.run([str(exe), str(DLL)], cwd=out, env=env, check=True)


if __name__ == '__main__':
    main()
