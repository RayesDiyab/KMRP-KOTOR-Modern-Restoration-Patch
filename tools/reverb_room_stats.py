#!/usr/bin/env python3
"""Statistics of KMRP Reverb against the game's own reverb, over every room of every area.

For every area of the game (each module's .are and .git, its layout from chitin.key), every room
is taken with the preset type the area gives it (EnvAudio) and, from the reverb map
(macos/tools/kmrp-reverb-map.h), its shape and the placeables the area puts in it, as the module
counts them when the area is entered (creatures left out: they move). Each indoor room KMRP
Reverb changes is rendered through OpenAL Soft offline as KMRP Reverb sends it, and each indoor
preset as the game sends it (tools/measure_reverb_rows.cpp --room: K1ReverbRow.h's own FromRoom
and Apply, a click 4 m away, ALC_SOFT_loopback). From each render: the decay time measured (T20
of the reverb's Schroeder curve), the early decay time, and the reverb against the direct sound,
whole, below 250 Hz and in the 10 to 210 ms after the sound, at the game's own send (0.6).

    python tools/reverb_room_stats.py [--game GAME] [--exe SWKOTOR] [--dll SOFT_OAL]
                                      [--save-baseline] [--jobs N]

Writes docs/reverb-room-statistics.md and build/reverb-room-stats/rooms.csv; compares with the
baseline saved in testing/benchmarks/reverb-room-stats-baseline.json when there is one, and with
--save-baseline makes this run the baseline, so a later change to KMRP Reverb shows what it moved.

GAME: the game's folder, only read (default: the Steam copy); only the game's own files are read
(modules\\*.rim and chitin.key), never Override. SWKOTOR, SOFT_OAL: as tools/measure_reverb_rows.py.
"""
from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import os
import re
import struct
import subprocess
import sys

import numpy as np
from scipy import signal

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import measure_reverb_rows as mrr  # noqa: E402

RATE = 48000
SEND_DB = 20 * np.log10(0.6)   # the game's effects level on every 3D sound (K1ReverbRow.h kEffectsLevel)
# Hz: the octave the decay is measured in. With it 13 of the game's 14 indoor rows measure within
# 3% of the decay they set; Living Room 0.28 s of 0.50 (OpenAL Soft's own rendering of it).
MID = (500.0, 1000.0)
MID_FILTER = signal.butter(4, MID, btype='bandpass', fs=RATE, output='sos')
OUT = ROOT / 'build/reverb-room-stats'
REPORT = ROOT / 'docs/reverb-room-statistics.md'
BASELINE = ROOT / 'testing/benchmarks/reverb-room-stats-baseline.json'
MAP = ROOT / 'macos/tools/kmrp-reverb-map.h'
ROW_CODE = ROOT / 'src/controller-native/K1ReverbRow.h'
STEAM = Path(r'C:\Program Files (x86)\Steam\steamapps\common\swkotor')

TYPE_ARE, TYPE_GIT, TYPE_UTP, TYPE_LYT, TYPE_2DA = 2012, 2023, 2044, 3000, 2017
INDOOR = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 21]
PRESETS = ['Generic', 'Padded cell', 'Room', 'Bathroom', 'Living room', 'Stone room', 'Auditorium', 'Concert hall',
           'Cave', 'Arena', 'Hangar', 'Carpeted hallway', 'Hallway', 'Stone corridor', 'Alley', 'Forest', 'City',
           'Mountains', 'Quarry', 'Plain', 'Parking lot', 'Sewer pipe', 'Underwater', 'Drugged', 'Dizzy',
           'Psychotic']
PLANETS = {'end': 'Endar Spire', 'tar': 'Taris', 'danm': 'Dantooine', 'kas': 'Kashyyyk', 'manm': 'Manaan',
           'tat': 'Tatooine', 'korr': 'Korriban', 'ebo': 'Ebon Hawk', 'lev': 'Leviathan', 'unk': 'Unknown World',
           'sta': 'Star Forge', 'liv': 'Yavin Station'}
# The rooms of the maintainer's play log, 2026-12-07 (kmrp-kpm.log), shown each on its own.
VISITED = ['m13aa_03a', 'm13aa_04a', 'm02af_01a', 'm08aa_10a', 'm08aa_09b']


# ---- the game's files -----------------------------------------------------------------------------

class Keyed:
    """chitin.key's resources, each read from its BIF on demand."""

    def __init__(self, game: Path):
        self.game = game
        key = (game / 'chitin.key').read_bytes()
        if key[:8] != b'KEY V1  ':
            sys.exit(f'{game}: no chitin.key')
        bif_count, key_count, bif_table, key_table = struct.unpack_from('<4I', key, 8)
        self.bifs = []
        for i in range(bif_count):
            _, at, length, _ = struct.unpack_from('<IIHH', key, bif_table + 12 * i)
            self.bifs.append(key[at:at + length].rstrip(b'\0').decode('ascii').replace(chr(92), '/'))
        self.ids = {}
        for i in range(key_count):
            at = key_table + 22 * i
            name = key[at:at + 16].rstrip(b'\0').decode('latin-1').lower()
            kind, rid = struct.unpack_from('<HI', key, at + 16)
            self.ids[(name, kind)] = rid

    def read(self, name: str, kind: int) -> bytes | None:
        rid = self.ids.get((name.lower(), kind))
        if rid is None:
            return None
        with open(self.game / self.bifs[rid >> 20], 'rb') as bif:
            head = bif.read(20)
            bif.seek(struct.unpack_from('<I', head, 16)[0] + 16 * (rid & 0xFFFFF))
            _, offset, size, _ = struct.unpack('<IIII', bif.read(16))
            bif.seek(offset)
            return bif.read(size)


def rim(path: Path) -> dict[tuple[str, int], bytes]:
    data = path.read_bytes()
    if data[:8] != b'RIM V1.0':
        return {}
    count, table = struct.unpack_from('<II', data, 12)
    out = {}
    for i in range(count):
        at = table + 32 * i
        name = data[at:at + 16].rstrip(b'\0').decode('latin-1').lower()
        kind, _, offset, size = struct.unpack_from('<IIII', data, at + 16)
        out[(name, kind)] = data[offset:offset + size]
    return out


def gff(data: bytes) -> dict:
    """GFF V3.2, whole: the top struct as a dict (lists as lists of dicts)."""
    (s_off, s_count, f_off, f_count, l_off, l_count, d_off, d_size, fi_off, fi_size, li_off,
     li_size) = struct.unpack_from('<12I', data, 8)

    def field(index):
        kind, label, value = struct.unpack_from('<III', data, f_off + 12 * index)
        name = data[l_off + 16 * label:l_off + 16 * label + 16].rstrip(b'\0').decode('latin-1')
        raw = struct.pack('<I', value)
        if kind in (0, 2, 4):
            v = value
        elif kind == 1:
            v = struct.unpack('<b', raw[:1])[0]
        elif kind == 3:
            v = struct.unpack('<h', raw[:2])[0]
        elif kind == 5:
            v = struct.unpack('<i', raw)[0]
        elif kind == 8:
            v = struct.unpack('<f', raw)[0]
        elif kind == 10:
            length = struct.unpack_from('<I', data, d_off + value)[0]
            v = data[d_off + value + 4:d_off + value + 4 + length].decode('latin-1')
        elif kind == 11:
            length = data[d_off + value]
            v = data[d_off + value + 1:d_off + value + 1 + length].decode('latin-1')
        elif kind == 14:
            v = struct_(value)
        elif kind == 15:
            count = struct.unpack_from('<I', data, li_off + value)[0]
            v = [struct_(i) for i in struct.unpack_from(f'<{count}I', data, li_off + value + 4)]
        else:
            v = None   # 64-bit values, doubles, localised strings, void: not needed here
        return name, v

    def struct_(index):
        _, value, count = struct.unpack_from('<III', data, s_off + 12 * index)
        indices = [value] if count == 1 else list(struct.unpack_from(f'<{count}I', data, fi_off + value)) if count else []
        return dict(field(i) for i in indices)

    if data[:4] not in (b'ARE ', b'GIT ', b'UTP ') or data[4:8] != b'V3.2':
        return {}
    return struct_(0)


def two_da(data: bytes, column: str) -> list[str]:
    """A binary 2DA's (V2.b) column COLUMN, row by row."""
    if data[:8] != b'2DA V2.b':
        return []
    end = data.index(b'\0', 9)
    columns = data[9:end].decode('latin-1').split('\t')[:-1]
    at = end + 1
    rows = struct.unpack_from('<I', data, at)[0]
    at += 4
    for _ in range(rows):
        at = data.index(b'\t', at) + 1
    cells = struct.unpack_from(f'<{rows * len(columns)}H', data, at)
    at += 2 * rows * len(columns) + 2
    c = columns.index(column)
    out = []
    for r in range(rows):
        start = at + cells[r * len(columns) + c]
        out.append(data[start:data.index(b'\0', start)].decode('latin-1'))
    return out


def layout(text: str) -> list[tuple[str, tuple[float, float, float]]]:
    rooms, left = [], 0
    for line in text.splitlines():
        word = line.split()
        if len(word) == 2 and word[0] == 'roomcount':
            left = int(word[1])
            continue
        if left <= 0 or len(word) < 4:
            continue
        try:
            place = tuple(round(struct.unpack('<f', struct.pack('<f', float(v)))[0], 3) for v in word[1:4])
        except ValueError:
            continue
        left -= 1
        rooms.append((word[0].lower(), place))
    return rooms


# ---- the map ----------------------------------------------------------------------------------------

SHAPE_FIELDS = ['floor_area', 'floor_z', 'box', 'cover', 'ceiling', 'height', 'volume', 'surface', 'absorption',
                'openings', 'closed', 'floor', 'wall']


def read_map():
    text = MAP.read_text(encoding='ascii')
    number = r'(-?[0-9.e+-]+)f?'
    room = re.compile(r'^    \{ "([^"]+)", \{ ' + ', '.join([number] * 3) + r' \}, \{ ' + ', '.join([number] * 2)
                      + r', \{ ' + ', '.join([number] * 4) + r' \}, ' + ', '.join([number] * 7) + r', (\d+), (\d+), (\d+) \}, (\d+), (\d+) \},$', re.M)
    rooms = {}
    for m in room.finditer(text):
        g = m.groups()
        at = tuple(round(float(v), 3) for v in g[1:4])
        f = [float(v) for v in g[4:17]]
        rooms[(g[0], at)] = dict(floor_area=f[0], floor_z=f[1], box=f[2:6], cover=f[6], ceiling=f[7], height=f[8],
                                 volume=f[9], surface=f[10], absorption=f[11], openings=f[12], closed=int(g[17]),
                                 floor=int(g[18]), wall=int(g[19]))
    count = int(re.search(r'#define KMRP_REVERB_MAP_ROOMS (\d+)', text).group(1))
    if len(rooms) != count:
        sys.exit(f'read {len(rooms)} of the map\'s {count} rooms')
    models = {m[0]: float(m[1]) for m in re.findall(r'^    \{ "([^"]+)", (-?[0-9.e+-]+)f?, \d+ \},$', text, re.M)}
    return rooms, models


def inside(s, x, y, z):   # K1RoomReverb.cpp's Inside
    b = s['box']
    return b[0] <= x <= b[1] and b[2] <= y <= b[3] and s['floor_z'] - 1.5 <= z <= s['ceiling'] + 1.0


# ---- the rooms ------------------------------------------------------------------------------------

def gather(game: Path):
    keyed = Keyed(game)
    map_rooms, models = read_map()
    placeable_models = [m.lower() for m in two_da(keyed.read('placeables', TYPE_2DA) or b'', 'modelname')]
    rooms, seen_areas = [], set()
    for path in sorted((game / 'modules').glob('*.rim')):
        if path.stem.lower().endswith('_s'):
            continue
        main = rim(path)
        extra = rim(path.with_name(path.stem + '_s.rim')) if path.with_name(path.stem + '_s.rim').exists() else {}
        are = next(((n, d) for (n, k), d in main.items() if k == TYPE_ARE), None)
        if not are:
            continue
        area, area_data = are
        if area in seen_areas:
            continue
        seen_areas.add(area)
        lyt = keyed.read(area, TYPE_LYT)
        if not lyt:
            continue
        places = layout(lyt.decode('latin-1'))
        are_rooms = gff(area_data).get('Rooms') or []
        git = gff(main.get((area, TYPE_GIT), b''))
        placed = []
        for p in git.get('Placeable List') or []:
            template = (p.get('TemplateResRef') or '').lower()
            utp = extra.get((template, TYPE_UTP)) or main.get((template, TYPE_UTP)) or keyed.read(template, TYPE_UTP)
            row = gff(utp).get('Appearance') if utp else None
            model = placeable_models[row] if row is not None and 0 <= row < len(placeable_models) else ''
            if model in ('', '****'):
                continue
            placed.append((p.get('X', 0.0), p.get('Y', 0.0), p.get('Z', 0.0), model))
        planet = next((v for k, v in PLANETS.items() if path.stem.lower().startswith(k)), 'other')
        used = set()
        for r in are_rooms:
            name = (r.get('RoomName') or '').lower()
            env = r.get('EnvAudio', 0)
            # The layout's place of this room: the first of its name not yet taken.
            index = next((i for i, (n, _) in enumerate(places) if n == name and i not in used), None)
            if index is None:
                continue
            used.add(index)
            at = places[index][1]
            shape = map_rooms.get((name, at))
            entry = dict(area=area, module=path.stem.lower(), planet=planet, room=name, type=env,
                         preset=PRESETS[env] if 0 <= env < len(PRESETS) else str(env))
            if shape is None:
                entry['kept'] = 'not in the map'
            elif env not in INDOOR:
                entry['kept'] = 'outdoor or dry preset'
            elif shape['floor_area'] == 0:
                entry['kept'] = 'nothing to measure'
            elif not shape['closed']:
                entry['kept'] = 'open'
            else:
                things = [m for (x, y, z, m) in placed if inside(shape, x, y, z)]
                still = sum(min(models.get(m, 0.0), 100.0) for m in things)
                entry.update(kept='', floor_area=shape['floor_area'], height=shape['height'], volume=shape['volume'],
                             surface=shape['surface'], empty=shape['absorption'] + shape['openings'],
                             placeables=len(things), placeable_absorption=still,
                             absorption=shape['absorption'] + shape['openings'] + still,
                             unknown_models=sum(1 for m in things if m not in models))
            rooms.append(entry)
    return rooms


# ---- rendering and measuring -------------------------------------------------------------------

def build(exe_rows: Path):
    rows = mrr.game_rows(exe_rows)
    if not rows:
        sys.exit(f'{exe_rows}: not the unwrapped 1.03 swkotor.exe; its rows cannot be read')
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'rows.bin').write_bytes(rows)
    exe = OUT / 'measure-reverb-rows.exe'
    cl = subprocess.list2cmdline(['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX', '/D_CRT_SECURE_NO_WARNINGS',
                                  str(ROOT / 'tools/measure_reverb_rows.cpp'), '/Fo' + str(OUT / 'measure.obj'),
                                  '/Fe' + str(exe), 'kernel32.lib'])
    cmd = OUT / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + mrr.vcvarsall() + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + cl + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True, capture_output=True)
    conf = OUT / 'measure.ini'   # as measure_reverb_rows.py: nothing of the player's settings
    conf.write_text('[general]\nchannels = stereo\nstereo-encoding = basic\n', encoding='ascii')
    return exe, dict(os.environ, ALSOFT_CONF=str(conf), ALSOFT_LOGLEVEL='1')


def schroeder_time(edc_db, t, top, bottom, scale):
    """The time the curve takes from TOP to BOTTOM dB, by a straight fit, times SCALE; None if it never gets there."""
    pick = (edc_db <= top) & (edc_db >= bottom)
    if pick.sum() < 10 or edc_db[-1] > bottom:
        return None
    slope = np.polyfit(t[pick], edc_db[pick], 1)[0]
    return float(-60.0 / slope) if slope < 0 else None


def measure_render(work: Path):
    wet = np.fromfile(work / 'room-wet.raw', dtype='<f4').astype(np.float64).reshape(-1, 2)
    dry = np.fromfile(work / 'room-dry.raw', dtype='<f4').astype(np.float64).reshape(-1, 2)
    rev = wet - dry
    e_dry = (dry ** 2).sum()
    start = int(np.argmax(np.abs(dry).sum(axis=1)))   # the direct sound's arrival
    freqs = np.fft.rfftfreq(rev.shape[0], 1.0 / RATE)
    rev_f, dry_f = np.fft.rfft(rev, axis=0), np.fft.rfft(dry, axis=0)

    def band(lo, hi):
        pick = (freqs >= lo) & (freqs < hi)
        return float(10 * np.log10((np.abs(rev_f[pick]) ** 2).sum() / (np.abs(dry_f[pick]) ** 2).sum()) + SEND_DB)
    # The decay in the mids, 500 Hz to 1 kHz, where EAX's decay time is set (its HF ratio applies
    # at 5 kHz and its LF ratio at 250 Hz); the broadband curve follows the highs, which most rows
    # cut fast, and reads short. A Butterworth band-pass (4th order each side), not a cut of the
    # spectrum: that one rings over the whole render and lays a floor under the curve 40 to 60 dB
    # down, which read the Living Room's 0.5 s as 1,800 s.
    mids = signal.sosfilt(MID_FILTER, rev, axis=0)
    power = (mids ** 2).sum(axis=1)[start:]
    edc = np.cumsum(power[::-1])[::-1]
    edc_db = 10 * np.log10(np.maximum(edc / edc[0], 1e-30))
    t = np.arange(edc.size) / RATE
    a, b = start + int(0.010 * RATE), start + int(0.210 * RATE)
    return dict(rt60=schroeder_time(edc_db, t, -5, -25, 1), edt=schroeder_time(edc_db, t, 0, -10, 1),
                level=float(10 * np.log10((rev ** 2).sum() / e_dry) + SEND_DB),
                mids=band(*MID), lows=band(0, mrr.LOW),
                early=float(10 * np.log10((rev[a:b] ** 2).sum() / e_dry) + SEND_DB))


def render(exe, env, dll, work: Path, row, volume=0.0, surface=0.0, absorption=0.0):
    work.mkdir(parents=True, exist_ok=True)
    run = subprocess.run([str(exe), str(dll), str(OUT / 'rows.bin'), str(work), '--room', str(row), f'{volume:.6g}',
                          f'{surface:.6g}', f'{absorption:.6g}'], env=env, check=True, capture_output=True, text=True)
    result = measure_render(work)
    if absorption > 0:
        decay, size, reflections, reverb, level, after = run.stdout.split()
        result.update(set_decay=float(decay), size=float(size), reflections_ms=1000 * float(reflections),
                      reverb_ms=1000 * float(reverb), level_mb=int(level), held=int(after) > -600)
    return result


def game_row_fields(rows: bytes, row: int):
    p = rows[row * 0x70:(row + 1) * 0x70]
    return dict(set_decay=struct.unpack_from('<f', p, 0x18)[0], size=struct.unpack_from('<f', p, 0x04)[0],
                reflections_ms=1000 * struct.unpack_from('<f', p, 0x28)[0],
                reverb_ms=1000 * struct.unpack_from('<f', p, 0x3C)[0])


# ---- statistics ---------------------------------------------------------------------------------

def pct(values, q):
    values = [v for v in values if v is not None]
    return float(np.percentile(values, q)) if values else None


def spread(values, fmt='{:.2f}'):
    """median (10th to 90th percentile)"""
    values = [v for v in values if v is not None]
    if not values:
        return 'n/a'
    if len(values) < 3:
        return fmt.format(float(np.median(values)))
    return f'{fmt.format(pct(values, 50))} ({fmt.format(pct(values, 10))} to {fmt.format(pct(values, 90))})'


def signed(v, digits=1):
    return 'n/a' if v is None else f'{v:+.{digits}f}'


def sha(path: Path):
    return hashlib.sha256(path.read_bytes().replace(b'\r\n', b'\n')).hexdigest()[:12]


def write_report(rooms, standard, rows, baseline, args):
    changed = [r for r in rooms if not r['kept']]
    lines = [
        '# KMRP Reverb, room by room: statistics',
        '',
        f'Made by `tools/reverb_room_stats.py` on {datetime.date.today().isoformat()}; do not edit by hand, run it',
        'again. It reads the game\'s own areas (every module\'s `.are` and `.git` in `modules`, its layout',
        'from `chitin.key`, never `Override`) and the reverb map, so it covers every room of the game,',
        'with the preset type its area gives it and the placeables its area file puts in it (a save',
        'game\'s can differ: in `m08aa_10a` the play log counted 32 placeables absorbing 9.9 m2, the',
        'area file 30 absorbing nothing, 28 of them invisible markers); creatures are left out, as',
        'they move (each person absorbs 0.5 m2 more in the game). Each indoor room KMRP',
        'Reverb changes is rendered through OpenAL Soft 1.25.2 offline as KMRP Reverb sends it, and',
        'each indoor preset as the game sends it (`tools/measure_reverb_rows.cpp --room`: the module\'s own',
        '`K1ReverbRow.h`), a click 4 m away, where the game\'s 3D sounds are still at full volume.',
        '',
        'What each figure is:',
        '',
        '- **Decay**: the reverb\'s decay time measured on the render, in seconds, in the mids (500 Hz',
        '  to 1 kHz, where EAX sets it; T20 of the Schroeder curve, through a Butterworth band-pass);',
        '  **EDT** the early decay time, how long the first 10 dB take, times 6, which is closer to how',
        '  long a room sounds while sounds keep coming. The highs die sooner, by each row\'s HF ratio;',
        '  the lows as the mids (every row\'s LF ratio is 1).',
        '- **Level**: the reverb\'s energy against the direct sound, dB, at the game\'s own send (0.6,',
        '  -4.4 dB), over every frequency of the click alike, so a row that cuts the highs reads',
        '  quieter here than it sounds on the game\'s sounds, which have little of them; **mids** the',
        '  same from 500 Hz to 1 kHz, **lows** below 250 Hz, where a room\'s hum is; **early** every',
        '  frequency in the 10 to 210 ms after the sound, which is heard as part of the sound (KMRP aims',
        '  to keep it 6 dB under the sound).',
        '- Ranges are the median, then the 10th to the 90th percentile of the rooms.',
        '',
        f'Code measured: `K1ReverbRow.h` {sha(ROW_CODE)}, map {sha(MAP)}.',
        '',
        '## The rooms',
        '',
        f'{len({r["area"] for r in rooms})} areas, {len(rooms)} rooms. KMRP Reverb works out',
        f'{len(changed)} of them; the others keep the game\'s own reverb, as Standard does:',
        '',
        '| Kept as the game sends it | Rooms |',
        '| --- | ---: |',
    ]
    reasons = {}
    for r in rooms:
        if r['kept']:
            reasons[r['kept']] = reasons.get(r['kept'], 0) + 1
    explain = {'outdoor or dry preset': 'an outdoor preset, or none (the game plays the room dry)',
               'open': 'a ceiling over less than a quarter of the floor',
               'nothing to measure': 'its files give nothing to measure (no walkable floor)',
               'not in the map': 'not in the map'}
    for reason, count in sorted(reasons.items(), key=lambda kv: -kv[1]):
        lines.append(f'| {explain.get(reason, reason)} | {count} |')
    unknown = sum(r.get('unknown_models', 0) for r in changed)
    lines += ['', f'Placeables counted in the rooms KMRP works out: {sum(r["placeables"] for r in changed)}'
              + (f' ({unknown} of a model the map lacks, counted as nothing)' if unknown else '') + '.', '']

    lines += ['## By preset type', '',
              'Standard is the game\'s one row for every room of the type; KMRP is each room\'s own.', '',
              '| Type | Rooms | Decay, Standard | Decay, KMRP | EDT, Standard | EDT, KMRP |',
              '| --- | ---: | ---: | ---: | ---: | ---: |']
    for t in INDOOR:
        group = [r for r in changed if r['type'] == t]
        if not group:
            continue
        s = standard[t]
        lines.append(f'| {PRESETS[t]} | {len(group)} | {s["rt60"]:.2f} | {spread([r["kmrp"]["rt60"] for r in group])} | '
                     f'{s["edt"]:.2f} | {spread([r["kmrp"]["edt"] for r in group])} |')
    for pair in (('level', 'mids'), ('lows', 'early')):
        names = {'level': 'Level', 'mids': 'Mids', 'lows': 'Lows', 'early': 'Early'}
        lines += ['', f'| Type | {names[pair[0]]}, Standard | {names[pair[0]]}, KMRP | {names[pair[1]]}, Standard | '
                  f'{names[pair[1]]}, KMRP |', '| --- | ---: | ---: | ---: | ---: |']
        for t in INDOOR:
            group = [r for r in changed if r['type'] == t]
            if not group:
                continue
            s = standard[t]
            lines.append(f'| {PRESETS[t]} | ' + ' | '.join(
                f'{s[k]:+.1f} | {spread([r["kmrp"][k] for r in group], "{:+.1f}")}' for k in pair) + ' |')
    every = changed
    lines += ['', '| All rooms KMRP works out | Standard | KMRP | KMRP against Standard, room by room |',
              '| --- | ---: | ---: | ---: |']
    for key, label, fmt in (('rt60', 'Decay, s', '{:.2f}'), ('edt', 'EDT, s', '{:.2f}'), ('level', 'Level, dB', '{:+.1f}'),
                            ('mids', 'Mids, dB', '{:+.1f}'), ('lows', 'Lows, dB', '{:+.1f}'),
                            ('early', 'Early, dB', '{:+.1f}')):
        diffs = [r['kmrp'][key] - standard[r['type']][key] for r in every
                 if r['kmrp'][key] is not None and standard[r['type']][key] is not None]
        if key in ('rt60', 'edt'):
            diffs = [r['kmrp'][key] / standard[r['type']][key] for r in every
                     if r['kmrp'][key] is not None and standard[r['type']][key]]
            change = spread(diffs, '{:.2f}x')
        else:
            change = spread(diffs, '{:+.1f}')
        lines.append(f'| {label} | {spread([standard[r["type"]][key] for r in every], fmt)} | '
                     f'{spread([r["kmrp"][key] for r in every], fmt)} | {change} |')

    unmeasured = sum(1 for r in every if r['kmrp']['rt60'] is None)
    lines += ['', '## Checks', '',
              '**The decay heard against the decay sent**, in the mids: the game\'s row as it is, and KMRP\'s',
              'room by room against the decay `FromRoom` works out. Where a row keeps very few highs (its',
              'decay HF ratio, at 5 kHz), OpenAL Soft rings the mids shorter than the decay sent too, and the',
              'more so the shorter the decay' + (f'; {unmeasured} rooms whose decay the render could not follow '
                                                 '25 dB down are left out' if unmeasured else '') + '.', '',
              '| Type | HF ratio | Standard | KMRP |', '| --- | ---: | ---: | ---: |']
    for t in INDOOR:
        group = [r['kmrp']['rt60'] / r['kmrp']['set_decay'] for r in every if r['type'] == t and r['kmrp']['rt60']]
        if not group:
            continue
        hf_ratio = struct.unpack_from('<f', rows, t * 0x70 + 0x1C)[0]
        lines.append(f'| {PRESETS[t]} | {hf_ratio:.2f} | {standard[t]["rt60"] / standard[t]["set_decay"]:.2f}x | '
                     f'{spread(group, "{:.2f}x")} |')
    over = [r for r in every if r['kmrp']['early'] > -6.0]
    held = sum(1 for r in every if r['kmrp'].get('held'))
    lines += ['', f'**The reverb right after a sound.** KMRP lowers {held} of the {len(every)} rooms\' reverb to keep its',
              '10 to 210 ms under the sound by 6 dB (`kAfterSoundMost`, worked out from the decay). Measured on',
              f'the click, {len(over)} rooms land above -6 dB'
              + (f', at most {max(r["kmrp"]["early"] for r in over):+.1f} dB ('
                 + ', '.join(f'`{r["room"]}`' for r in sorted(over, key=lambda r: -r['kmrp']['early'])[:5])
                 + (', ...' if len(over) > 5 else '') + '): the level is made up by `kRowEnergy`, measured on another '
                 'test sound' if over else '') + '.']
    lines += ['', '## By size', '', 'Floor area of the room, and its height (the median of each group).', '',
              '| Floor | Rooms | Height, m | Absorbs, m2 | Decay, KMRP | Level, KMRP | Level against Standard |',
              '| --- | ---: | ---: | ---: | ---: | ---: | ---: |']
    for lo, hi in ((0, 30), (30, 60), (60, 120), (120, 250), (250, 500), (500, 1e9)):
        group = [r for r in changed if lo <= r['floor_area'] < hi]
        if not group:
            continue
        label = f'{lo} to {hi} m2' if hi < 1e9 else f'over {lo} m2'
        lines.append(f'| {label} | {len(group)} | {np.median([r["height"] for r in group]):.1f} | '
                     f'{np.median([r["absorption"] for r in group]):.0f} | {spread([r["kmrp"]["rt60"] for r in group])} | '
                     f'{spread([r["kmrp"]["level"] for r in group], "{:+.1f}")} | '
                     f'{spread([r["kmrp"]["level"] - standard[r["type"]]["level"] for r in group], "{:+.1f}")} |')

    lines += ['', '## By place', '',
              '| Place | Rooms | KMRP works out | Decay, Standard | Decay, KMRP | Level against Standard |',
              '| --- | ---: | ---: | ---: | ---: | ---: |']
    for planet in sorted({r['planet'] for r in rooms}):
        everything = [r for r in rooms if r['planet'] == planet]
        group = [r for r in changed if r['planet'] == planet]
        if not group:
            lines.append(f'| {planet} | {len(everything)} | 0 | | | |')
            continue
        lines.append(f'| {planet} | {len(everything)} | {len(group)} | {spread([standard[r["type"]]["rt60"] for r in group])} | '
                     f'{spread([r["kmrp"]["rt60"] for r in group])} | '
                     f'{spread([r["kmrp"]["level"] - standard[r["type"]]["level"] for r in group], "{:+.1f}")} |')

    def row_line(r):
        k, s = r['kmrp'], standard[r['type']]
        return (f'| `{r["room"]}` | {r["preset"]} | {r["floor_area"]:.0f} | {r["height"]:.1f} | {r["placeables"]} | '
                f'{r["absorption"]:.0f} | {s["rt60"]:.2f} / {k["rt60"]:.2f} | {s["level"]:+.1f} / {k["level"]:+.1f} | '
                f'{s["lows"]:+.1f} / {k["lows"]:+.1f} | {s["early"]:+.1f} / {k["early"]:+.1f} |')
    head = ['| Room | Type | Floor, m2 | Height, m | Placeables | Absorbs, m2 | Decay, s | Level, dB | Lows, dB | Early, dB |',
            '| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |']
    lines += ['', '## Rooms played', '',
              'The rooms of the maintainer\'s play log of 2026-12-07; each pair is Standard / KMRP.', ''] + head
    for name in VISITED:
        for r in changed:
            if r['room'] == name:
                lines.append(row_line(r))
                break
    for title, key, reverse in (('longest decay', 'rt60', True), ('shortest decay', 'rt60', False),
                                ('loudest reverb', 'level', True), ('quietest reverb', 'level', False)):
        ranked = sorted((r for r in changed if r['kmrp'][key] is not None), key=lambda r: r['kmrp'][key], reverse=reverse)
        lines += ['', f'## The five rooms of {title}, KMRP', ''] + head + [row_line(r) for r in ranked[:5]]

    if args.save_baseline:
        lines += ['', '## Against the baseline', '',
                  f'This run is the baseline (`{BASELINE.relative_to(ROOT).as_posix()}`): a later run shows here what '
                  'a change to KMRP Reverb moved, room by room.']
    elif baseline:
        lines += ['', '## Against the baseline', '',
                  f'The baseline: {baseline["made"]}, `K1ReverbRow.h` {baseline["row_code"]}, map {baseline["map"]}. '
                  'KMRP now against KMRP then, room by room (the rooms both have).', '',
                  '| Type | Rooms | Decay, now against then | Level, dB | Mids, dB | Lows, dB | Early, dB |',
                  '| --- | ---: | ---: | ---: | ---: | ---: | ---: |']
        then = baseline['rooms']

        def moved(group, key, ratio):
            out = []
            for r in group:
                old = then.get(r['key'], {}).get(key)
                if old is None or r['kmrp'][key] is None:
                    continue
                out.append(r['kmrp'][key] / old if ratio else r['kmrp'][key] - old)
            return out
        for t in INDOOR + [None]:
            group = [r for r in changed if (t is None or r['type'] == t) and r['key'] in then]
            if not group:
                continue
            lines.append(f'| {"all" if t is None else PRESETS[t]} | {len(group)} | {spread(moved(group, "rt60", True), "{:.2f}x")} | '
                         f'{spread(moved(group, "level", False), "{:+.1f}")} | {spread(moved(group, "mids", False), "{:+.1f}")} | '
                         f'{spread(moved(group, "lows", False), "{:+.1f}")} | '
                         f'{spread(moved(group, "early", False), "{:+.1f}")} |')
        gone = len(set(then) - {r['key'] for r in changed})
        new = len([r for r in changed if r['key'] not in then])
        if gone or new:
            lines += ['', f'{new} rooms worked out now that the baseline did not, {gone} the other way.']
    else:
        lines += ['', '## Against the baseline', '', 'No baseline saved yet: `--save-baseline` makes this run it.']
    lines += ['', 'Every room\'s figures: `build/reverb-room-stats/rooms.csv` (made with this page).', '']
    REPORT.write_text('\n'.join(lines), encoding='utf-8', newline='\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--game', type=Path, default=STEAM)
    parser.add_argument('--exe', type=Path, default=ROOT / 'build/controller-standalone/game-gog/swkotor.exe')
    parser.add_argument('--dll', type=Path, default=ROOT / 'build/deps/kmrp-openal.dll')
    parser.add_argument('--save-baseline', action='store_true')
    parser.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 4) - 2))
    args = parser.parse_args()
    rooms = gather(args.game)
    for r in rooms:
        r['key'] = f'{r["area"]}/{r["room"]}'
    exe, env = build(args.exe)
    rows = (OUT / 'rows.bin').read_bytes()
    changed = [r for r in rooms if not r['kept']]
    print(f'{len(rooms)} rooms, {len(changed)} for KMRP Reverb; rendering', flush=True)

    def standard_of(t):
        result = render(exe, env, args.dll, OUT / f'work-standard-{t}', t)
        result.update(game_row_fields(rows, t))
        return t, result

    def kmrp_of(i_r):
        i, r = i_r
        r['kmrp'] = render(exe, env, args.dll, OUT / f'work-{i % args.jobs}', r['type'], r['volume'], r['surface'],
                           r['absorption'])
        return i

    with ThreadPoolExecutor(args.jobs) as pool:
        standard = dict(pool.map(standard_of, INDOOR))
        # One work folder per batch: each batch's rooms render one after another into its own.
        batches = [[(i, r) for i, r in enumerate(changed) if i % args.jobs == s] for s in range(args.jobs)]

        def run_batch(batch):
            for item in batch:
                kmrp_of(item)
            return len(batch)
        list(pool.map(run_batch, batches))
    for folder in OUT.glob('work-*'):
        for raw in folder.glob('*.raw'):
            raw.unlink()

    fields = ['area', 'module', 'planet', 'room', 'type', 'preset', 'kept', 'floor_area', 'height', 'volume', 'surface',
              'empty', 'placeables', 'placeable_absorption', 'absorption']
    measured = ['rt60', 'edt', 'level', 'mids', 'lows', 'early']
    with open(OUT / 'rooms.csv', 'w', encoding='utf-8', newline='\n') as csv:
        csv.write(','.join(fields + [f'standard_{m}' for m in measured] + [f'kmrp_{m}' for m in measured]
                           + ['kmrp_set_decay', 'kmrp_level_mb', 'kmrp_held']) + '\n')
        for r in rooms:
            s = standard.get(r['type'], {}) if not r['kept'] else {}
            k = r.get('kmrp', {})
            cells = [r.get(f, '') for f in fields] + [s.get(m, '') for m in measured] + [k.get(m, '') for m in measured]
            cells += [k.get('set_decay', ''), k.get('level_mb', ''), k.get('held', '')]
            csv.write(','.join('' if c is None else (f'{c:.4g}' if isinstance(c, float) else str(c)) for c in cells) + '\n')

    baseline = json.loads(BASELINE.read_text(encoding='utf-8')) if BASELINE.exists() else None
    write_report(rooms, standard, rows, baseline, args)
    if args.save_baseline:
        BASELINE.parent.mkdir(parents=True, exist_ok=True)
        BASELINE.write_text(json.dumps({
            'made': datetime.date.today().isoformat(), 'row_code': sha(ROW_CODE), 'map': sha(MAP),
            'standard': {str(t): {m: standard[t][m] for m in measured} for t in INDOOR},
            'rooms': {r['key']: {m: (None if r['kmrp'][m] is None else round(r['kmrp'][m], 4)) for m in measured}
                      for r in changed}}, indent=1, sort_keys=True) + '\n', encoding='utf-8', newline='\n')
        print(f'baseline saved: {BASELINE.relative_to(ROOT)}')
    print(f'{REPORT.relative_to(ROOT)}: {len(rooms)} rooms, {len(changed)} rendered')


if __name__ == '__main__':
    main()
