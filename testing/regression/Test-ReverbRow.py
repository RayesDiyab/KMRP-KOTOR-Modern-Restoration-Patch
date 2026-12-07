#!/usr/bin/env python3
"""Compile and run KMRP Reverb's row arithmetic (src/controller-native/K1ReverbRow.h, the code the
module compiles) against EAX 3's limits: Standard Reverb leaves the game's 24 rows exactly as they
are, every room of the map and 200,000 blends of rooms stay inside EAX 3's ranges, with weights
and measures no game gives. The game's own rows are read from an unwrapped swkotor.exe when one
is in the build folder (KMRP_GAME_EXE, or the GOG copy the controller build keeps); without one,
synthetic rows inside EAX 3's ranges (docs/audio-audit-1.6.1.md)."""
from pathlib import Path
import os
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402

TABLE_VA = 0x0074C610   # K1_ROOM_REVERB_TABLE: 24 rows of 0x70 bytes
TABLE_SIZE = 24 * 0x70


def game_rows(exe):
    """The 24 rows from EXE's sections, or None when it is not the game's 1.03 executable."""
    data = exe.read_bytes()
    if data[:2] != b'MZ':
        return None
    pe = struct.unpack_from('<I', data, 0x3C)[0]
    if data[pe:pe + 4] != b'PE\0\0':
        return None
    count = struct.unpack_from('<H', data, pe + 6)[0]
    optional = struct.unpack_from('<H', data, pe + 20)[0]
    base = struct.unpack_from('<I', data, pe + 24 + 28)[0]
    rva = TABLE_VA - base
    for i in range(count):
        _, vsize, va, rsize, raw = struct.unpack_from('<8sIIII', data, pe + 24 + optional + 40 * i)
        if va <= rva and rva + TABLE_SIZE <= va + min(vsize, rsize):
            rows = data[raw + rva - va:raw + rva - va + TABLE_SIZE]
            # The game's row 0 is the generic preset: environment 0, size 7.5 m.
            env, size = struct.unpack_from('<If', rows, 0)
            return rows if env == 0 and abs(size - 7.5) < 1e-3 else None
    return None


def main():
    out = ROOT / 'build/reverb-row-check'
    out.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = out / 'reverb-row.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX', '/D_CRT_SECURE_NO_WARNINGS',
            str(ROOT / 'testing/regression/reverb_row_harness.cpp'),
            '/Fo' + str(out / 'harness.obj'), '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)

    run = [str(exe)]
    candidates = [os.environ.get('KMRP_GAME_EXE'), ROOT / 'build/controller-standalone/game-gog/swkotor.exe']
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            rows = game_rows(Path(candidate))
            if rows:
                (out / 'rows.bin').write_bytes(rows)
                run.append(str(out / 'rows.bin'))
                break
    subprocess.run(run, cwd=out, check=True)


if __name__ == '__main__':
    main()
