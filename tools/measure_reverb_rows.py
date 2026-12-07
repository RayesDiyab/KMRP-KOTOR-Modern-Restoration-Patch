#!/usr/bin/env python3
"""Measures each of the game's indoor EAX rows on OpenAL Soft: its reverb's energy against the direct
sound, with its room level at 0 mB, over the whole range and below 250 Hz (EAX 3's LF reference in
every row of the game). K1ReverbRow.h keeps both as kRowEnergy and kRowEnergyLow; this is how they
were made, and how to check them against another OpenAL Soft.

    python tools/measure_reverb_rows.py [--exe SWKOTOR] [--dll SOFT_OAL] [--check]

--check: instead, two rooms of the game (m02af_01a, a Living Room; m08aa_10a, an Auditorium) as
the game sends them, as KMRP Reverb sent them before HUM-1 and HUM-2, and as it sends them now
(K1ReverbRow.h's Apply), with the source 4 m away (full volume) and 16 m away (12 dB down):
the reverb against the direct sound at 4 m, whole and below 250 Hz, and the room's aim. Writes
build/reverb-rows/check.md.

SWKOTOR: an unwrapped 1.03 swkotor.exe for the rows (default: the GOG copy the controller build
keeps); SOFT_OAL: the 32-bit OpenAL Soft (default: build/deps/kmrp-openal.dll, the one KMRP
installs). Renders offline through ALC_SOFT_loopback (tools/measure_reverb_rows.cpp): no sound
device, the same samples every run. Writes build/reverb-rows/energy.md and prints the table."""
from pathlib import Path
import argparse
import importlib.util
import os
import subprocess
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402

RATE = 48000
LOW = 250.0   # Hz
ROWS = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 21]
NAMES = {1: 'Padded cell', 2: 'Room', 3: 'Bathroom', 4: 'Living room', 5: 'Stone room', 6: 'Auditorium',
         7: 'Concert hall', 8: 'Cave', 9: 'Arena', 10: 'Hangar', 11: 'Carpeted hallway', 12: 'Hallway',
         13: 'Stone corridor', 21: 'Sewer pipe'}


def game_rows(exe):
    spec = importlib.util.spec_from_file_location('reverb_row', ROOT / 'testing/regression/Test-ReverbRow.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.game_rows(exe)


def row_energy():
    """K1ReverbRow.h's kRowEnergy: each row's reverb against the direct sound, the level the whole is
    made up to (measured once with the test sound of docs/eax-openal-soft.md section 9.2)."""
    text = (ROOT / 'src/controller-native/K1ReverbRow.h').read_text(encoding='utf-8')
    body = text.split('constexpr int kRowEnergy[24] = {', 1)[1].split('};', 1)[0]
    values = [int(v) for v in body.replace(',', ' ').split()]
    assert len(values) == 24, values
    return dict(enumerate(values))


def energies(path):
    """Energy over the whole range and below LOW, both channels summed."""
    x = np.fromfile(path, dtype='<f4').astype(np.float64).reshape(-1, 2)
    spectrum = np.abs(np.fft.rfft(x, axis=0)) ** 2
    freqs = np.fft.rfftfreq(x.shape[0], 1.0 / RATE)
    return spectrum.sum(), spectrum[freqs < LOW].sum()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--exe', type=Path, default=ROOT / 'build/controller-standalone/game-gog/swkotor.exe')
    parser.add_argument('--dll', type=Path, default=ROOT / 'build/deps/kmrp-openal.dll')
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    rows = game_rows(args.exe)
    if not rows:
        sys.exit(f'{args.exe}: not the unwrapped 1.03 swkotor.exe; its rows cannot be read')
    out = ROOT / 'build/reverb-rows'
    out.mkdir(parents=True, exist_ok=True)
    (out / 'rows.bin').write_bytes(rows)

    exe = out / 'measure-reverb-rows.exe'
    cl = subprocess.list2cmdline(['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX', '/D_CRT_SECURE_NO_WARNINGS',
                                  str(ROOT / 'tools/measure_reverb_rows.cpp'), '/Fo' + str(out / 'measure.obj'),
                                  '/Fe' + str(exe), 'kernel32.lib'])
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vcvarsall() + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + cl + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)

    # A settings file of its own, so nothing in the player's makes a difference that it can hide.
    conf = out / 'measure.ini'
    conf.write_text('[general]\nchannels = stereo\nstereo-encoding = basic\n', encoding='ascii')
    env = dict(os.environ, ALSOFT_CONF=str(conf), ALSOFT_LOGLEVEL='1')
    if args.check:
        run = subprocess.run([str(exe), str(args.dll), str(out / 'rows.bin'), str(out), '--check'], env=env,
                             check=True, capture_output=True, text=True)
        aims = {line.split()[0]: int(line.split()[2]) for line in run.stdout.splitlines() if ' aim ' in line}
        lines = ['| Room | Sent as | Source at | Reverb, whole, dB | Reverb below 250 Hz, dB |',
                 '| --- | --- | ---: | ---: | ---: |']
        for room, aim in aims.items():
            for way in ('standard', 'before', 'lf-only', 'rolloff-only', 'after'):
                # Both against the direct sound at 4 m (full volume), in its own band.
                ref_all, ref_low = energies(out / f'{room}-{way}-4-dry.raw')
                for metres in (4, 16):
                    wet_all, wet_low = energies(out / f'{room}-{way}-{metres}-wet.raw')
                    dry_all, dry_low = energies(out / f'{room}-{way}-{metres}-dry.raw')
                    lines.append(f'| {room} (aim {aim / 100:+.1f}) | {way} | {metres} m | '
                                 f'{10 * np.log10((wet_all - dry_all) / ref_all):+.1f} | '
                                 f'{10 * np.log10((wet_low - dry_low) / ref_low):+.1f} |')
        for raw in out.glob('*.raw'):
            raw.unlink()
        text = '\n'.join(lines) + '\n'
        (out / 'check.md').write_text(text, encoding='utf-8')
        print(text)
        return
    def measure(row, room_lf):
        """The row's reverb against the direct sound at room level 0 with ROOM_LF: whole and low, mB."""
        subprocess.run([str(exe), str(args.dll), str(out / 'rows.bin'), str(out), '--lf', str(row), str(room_lf)],
                       env=env, check=True)
        wet_all, wet_low = energies(out / 'lf-wet.raw')
        dry_all, dry_low = energies(out / 'lf-dry.raw')
        return (1000 * np.log10((wet_all - dry_all) / dry_all), 1000 * np.log10((wet_low - dry_low) / dry_low))

    aims = row_energy()
    lines = ['| Row | Name | Whole range, mB | Below 250 Hz, mB | kRowEnergy, mB | Room LF, mB | Below 250 Hz with it, mB |',
             '| --- | --- | ---: | ---: | ---: | ---: | ---: |']
    whole, low, room_lf = {}, {}, {}
    for row in ROWS:
        w, lo = measure(row, 0)
        whole[row], low[row] = round(w), round(lo)
        # The room LF (EAX 3: -10000 to 0) that brings the lows down to kRowEnergy, the level the
        # whole is made up to: the lows fall monotonically as it falls; halved to within 5 mB.
        hi, lo_lf, got = 0, -10000, lo
        if lo > aims[row]:
            while hi - lo_lf > 5:
                mid = (hi + lo_lf) // 2
                _, at = measure(row, mid)
                if at > aims[row]:
                    hi = mid
                else:
                    lo_lf = mid
            got = measure(row, hi)[1]
        room_lf[row] = hi
        lines.append(f'| {row} | {NAMES[row]} | {whole[row]} | {low[row]} | {aims[row]} | {hi} | {round(got)} |')
        print(lines[-1], flush=True)
    for raw in out.glob('*.raw'):
        raw.unlink()
    as_array = lambda d: '{' + ', '.join(str(d.get(i, 0)) for i in range(24)) + '}'  # noqa: E731
    text = ('\n'.join(lines) + '\n\nkRowEnergyLow ' + as_array(low) + '\nkRoomLF       ' + as_array(room_lf) + '\n')
    (out / 'energy.md').write_text(text, encoding='utf-8')
    print(text)


if __name__ == '__main__':
    main()
