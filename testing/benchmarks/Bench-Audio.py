#!/usr/bin/env python3
"""Synthetic timings and resource growth of KMRP's audio code (testing/benchmarks/audio_bench.cpp):
room measuring, a room's reverb, the row blend, the doorway blend, how often the room is resent,
the measuring thread, and on the real OpenAL Soft (null output) EAXSet, sound loads and device
open/close cycles. Each part alone in a loop outside the game: not the game's frame time.

    python testing/benchmarks/Bench-Audio.py [--game FOLDER]

FOLDER: a KOTOR folder with chitin.key for the room measuring (default: the GOG copy the
controller build keeps, build/controller-standalone/game-gog, when it is there). The game's room
rows come from that folder's swkotor.exe when it is the unwrapped 1.03 one. The table is printed
and written to build/audio-bench/results.md. Not part of run_regression.py: timings are not pass
or fail."""
from pathlib import Path
import argparse
import importlib.util
import os
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402

DLL = ROOT / 'build/deps/kmrp-openal.dll'


def game_rows(exe):
    spec = importlib.util.spec_from_file_location('reverb_row', ROOT / 'testing/regression/Test-ReverbRow.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.game_rows(exe)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--game', type=Path, default=ROOT / 'build/controller-standalone/game-gog')
    args = parser.parse_args()
    out = ROOT / 'build/audio-bench'
    out.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = out / 'audio-bench.exe'
    c = subprocess.list2cmdline(['cl', '/nologo', '/O2', '/c', '/TC', '/W3', '/D_CRT_SECURE_NO_WARNINGS',
                                 str(ROOT / 'macos/tools/kmrp-roomreverb.c'), '/Fo' + str(out / 'roomreverb.obj')])
    cpp = subprocess.list2cmdline(['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W3', '/D_CRT_SECURE_NO_WARNINGS',
                                   str(ROOT / 'testing/benchmarks/audio_bench.cpp'), str(out / 'roomreverb.obj'),
                                   '/Fo' + str(out / 'bench.obj'), '/Fe' + str(exe), 'kernel32.lib', 'psapi.lib'])
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + c + '\nif errorlevel 1 exit /b %errorlevel%\n' + cpp + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)

    run = [str(exe)]
    if (args.game / 'chitin.key').is_file():
        run += ['--game', str(args.game)]
        if (args.game / 'swkotor.exe').is_file():
            rows = game_rows(args.game / 'swkotor.exe')
            if rows:
                (out / 'rows.bin').write_bytes(rows)
                run += ['--rows', str(out / 'rows.bin')]
    if DLL.is_file():
        run += ['--openal', str(DLL)]
    conf = out / 'test.ini'
    conf.write_text('[general]\nchannels = stereo\nstereo-encoding = basic\n', encoding='ascii')
    env = dict(os.environ, ALSOFT_DRIVERS='null', ALSOFT_CONF=str(conf), ALSOFT_LOGLEVEL='1')
    result = subprocess.run(run, cwd=out, env=env, capture_output=True, text=True, check=True)
    print(result.stdout)
    (out / 'results.md').write_text(result.stdout, encoding='utf-8')


if __name__ == '__main__':
    main()
