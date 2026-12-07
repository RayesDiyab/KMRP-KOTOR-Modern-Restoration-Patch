#!/usr/bin/env python3
"""KMRP Reverb's measure of a room (macos/tools/kmrp-roomreverb.c), compiled as the module compiles
it, on synthetic rooms written here as Override files: boxes from a closet to a hangar, a ceiling
on a turned node, a storey and an outer shell above the ceiling, a mezzanine, broken and empty
walkmeshes, NaN and infinite vertices, the 1.5 m and quarter-cover thresholds. Then every row of
the map (kmrp-reverb-map.h) against bounds a room can have. No game required
(docs/audio-audit-1.6.1.md, RM-1, RM-2, RM-4)."""
from pathlib import Path
import math
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402

OUT = ROOT / 'build' / 'room-model-check'
OVERRIDE = OUT / 'game' / 'Override'


def bwm(tris, materials, transitions=None):
    """A walkmesh: TRIS (three (x, y, z) each), a surface material per face, {edge: room}."""
    verts, faces = [], []
    for t in tris:
        face = []
        for v in t:
            face.append(len(verts))
            verts.append(v)
        faces.append(face)
    edges = sorted((transitions or {}).items())
    vo = 136
    fo = vo + 12 * len(verts)
    mo = fo + 12 * len(faces)
    eo = mo + 4 * len(faces)
    data = bytearray(eo + 8 * len(edges))
    data[0:8] = b'BWM V1.0'
    struct.pack_into('<I', data, 8, 1)
    struct.pack_into('<II', data, 72, len(verts), vo)
    struct.pack_into('<II', data, 80, len(faces), fo)
    struct.pack_into('<I', data, 88, mo)
    struct.pack_into('<II', data, 120, len(edges), eo)
    for i, v in enumerate(verts):
        struct.pack_into('<3f', data, vo + 12 * i, *v)
    for i, f in enumerate(faces):
        struct.pack_into('<3I', data, fo + 12 * i, *f)
    for i, m in enumerate(materials):
        struct.pack_into('<I', data, mo + 4 * i, m)
    for k, (edge, to) in enumerate(edges):
        struct.pack_into('<Ii', data, eo + 8 * k, edge, to)
    return bytes(data)


def normal(a, b, c):
    u = [b[i] - a[i] for i in range(3)]
    v = [c[i] - a[i] for i in range(3)]
    n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]
    length = math.sqrt(sum(x * x for x in n))
    return [x / length for x in n] if length and math.isfinite(length) else [0.0, 0.0, 0.0]


def mdl(meshes):
    """A model: a root node with one mesh node per entry (texture, tris, position, orientation w x y z)."""
    d = bytearray(0x100)
    root = len(d)
    d += bytearray(0x50)
    kids = len(d)
    d += bytearray(4 * len(meshes))
    struct.pack_into('<H', d, root, 0x01)
    struct.pack_into('<4f', d, root + 0x1C, 1, 0, 0, 0)
    struct.pack_into('<II', d, root + 0x2C, kids, len(meshes))
    struct.pack_into('<I', d, 0x28, root)
    for k, m in enumerate(meshes):
        node = len(d)
        d += bytearray(0x50 + 0x14C)
        struct.pack_into('<I', d, kids + 4 * k, node)
        struct.pack_into('<H', d, node, 0x21)
        struct.pack_into('<3f', d, node + 0x10, *m.get('position', (0, 0, 0)))
        struct.pack_into('<4f', d, node + 0x1C, *m.get('orientation', (1, 0, 0, 0)))
        mesh = node + 0x50
        texture = m['texture'].encode()[:31]
        d[mesh + 0x58:mesh + 0x58 + len(texture)] = texture
        d[mesh + 0x139] = 1
        verts, faces = [], []
        for t in m['tris']:
            base = len(verts)
            verts += t
            faces.append((normal(*t), base, base + 1, base + 2))
        vo = len(d)
        for v in verts:
            d += struct.pack('<3f', *v)
        fo = len(d)
        for n, a, b, c in faces:
            rec = bytearray(32)
            struct.pack_into('<3f', rec, 0, *n)
            struct.pack_into('<3H', rec, 26, a, b, c)
            d += rec
        struct.pack_into('<II', d, mesh + 0x08, fo, len(faces))
        struct.pack_into('<H', d, mesh + 0x130, len(verts))
        struct.pack_into('<I', d, mesh + 0x148, vo)
    return struct.pack('<3I', 0, len(d), 0) + bytes(d)


def quad(a, b, c, d):
    return [[a, b, c], [a, c, d]]


def ceiling(x0, y0, x1, y1, z):   # faces down
    return quad((x0, y0, z), (x0, y1, z), (x1, y1, z), (x1, y0, z))


def box(w, d, h, wall='metal_wall', top=True, floor='metal_flr', z0=0.0):
    walls = (quad((0, 0, z0), (0, 0, z0 + h), (w, 0, z0 + h), (w, 0, z0)) +
             quad((w, 0, z0), (w, 0, z0 + h), (w, d, z0 + h), (w, d, z0)) +
             quad((w, d, z0), (w, d, z0 + h), (0, d, z0 + h), (0, d, z0)) +
             quad((0, d, z0), (0, d, z0 + h), (0, 0, z0 + h), (0, 0, z0)))
    out = [dict(texture=floor, tris=quad((0, 0, z0), (w, 0, z0), (w, d, z0), (0, d, z0))), dict(texture=wall, tris=walls)]
    if top:
        out.append(dict(texture=wall, tris=ceiling(0, 0, w, d, z0 + h)))
    return out


def walk(w, d, z0=0.0):
    return quad((0, 0, z0), (w, 0, z0), (w, d, z0), (0, d, z0))


def write(name, wok, model):
    (OVERRIDE / f'{name}.wok').write_bytes(wok)
    (OVERRIDE / f'{name}.mdl').write_bytes(model)


def rooms():
    OVERRIDE.mkdir(parents=True, exist_ok=True)
    for name, (w, d, h) in {'closet': (1, 1, 2), 'office': (5, 5, 3), 'hall': (20, 20, 8), 'hangar': (100, 100, 30)}.items():
        write(name, bwm(walk(w, d), [10, 10]), mdl(box(w, d, h)))
    write('outdoor', bwm(walk(50, 50), [3, 3]), mdl(box(50, 50, 10, wall='rock_cliff', top=False)))
    write('degenerate', bwm([[(0, 0, 0), (1, 0, 0), (2, 0, 0)]], [4]), mdl(box(5, 5, 3)))
    write('empty', bwm([], []), mdl(box(5, 5, 3)))
    write('small', bwm(walk(0.99, 1), [10, 10]), mdl(box(0.99, 1, 2)))
    nan, inf = float('nan'), float('inf')
    for name, bad in (('nanroom', nan), ('infroom', inf)):
        m = box(5, 5, 3)
        m.append(dict(texture='metal_x', tris=[[(1, 1, 2.5), (bad, 1, 2.5), (1, 2, 2.5)]]))
        write(name, bwm(walk(5, 5) + [[(0, 0, 0), (bad, 0, 0), (0, 1, 0)]], [10, 10, 10]), mdl(m))
    # RM-1: the ceiling drawn facing up in a node turned 180 degrees about x (y and z flipped) and
    # placed 3 m up: the engine draws it at z = 3 over the floor, facing down. Unturned it would
    # face up over y -5 to 0, beside the room, and the room would measure open.
    m = box(5, 5, 3, top=False)
    m.append(dict(texture='metal_wall', tris=quad((0, 0, 0), (0, -5, 0), (5, -5, 0), (5, 0, 0)),
                  position=(0, 0, 3), orientation=(0, 1, 0, 0)))
    write('turned', bwm(walk(5, 5), [10, 10]), mdl(m))
    # RM-2: a 3 m office under a storey (an underside at 6 m) and an outer shell at 40 m, a little
    # wider (81 m2 against the ceiling's 25: it won the old median).
    m = box(5, 5, 3)
    m.append(dict(texture='metal_wall', tris=ceiling(0, 0, 5, 5, 6)))
    m.append(dict(texture='metal_wall', tris=ceiling(-2, -2, 7, 7, 40)))   # its faces' centres over the room
    write('shelled', bwm(walk(5, 5), [10, 10]), mdl(m))
    # A hall 4 m high over half its floor and 20 m over the other half (a shaft).
    m = box(10, 10, 20, top=False)
    m.append(dict(texture='metal_wall', tris=ceiling(0, 0, 10, 5, 4)))
    m.append(dict(texture='metal_wall', tris=ceiling(0, 5, 10, 10, 20)))
    write('shaft', bwm(walk(10, 10), [10, 10]), mdl(m))
    # A 10 x 10 room 8 m high, a 10 x 5 mezzanine at 4 m (its top walkable, its underside drawn).
    m = box(10, 10, 8)
    m.append(dict(texture='metal_flr', tris=quad((0, 5, 4), (10, 5, 4), (10, 10, 4), (0, 10, 4))))
    m.append(dict(texture='metal_flr', tris=ceiling(0, 5, 10, 10, 3.9)))
    write('mezzanine', bwm(walk(10, 10) + quad((0, 5, 4), (10, 5, 4), (10, 10, 4), (0, 10, 4)), [10] * 4), mdl(m))
    # One walkable face of 50 m2 under a ceiling that does not reach over its centre.
    m = box(10, 10, 6, top=False)
    m.append(dict(texture='metal_wall', tris=ceiling(0, 0, 10, 3, 3)))
    write('bigface', bwm([[(0, 0, 0), (10, 0, 0), (0, 10, 0)]], [10]), mdl(m))
    for h in (1.45, 1.55):
        write(f'height{int(h * 100)}', bwm(walk(5, 5), [10, 10]), mdl(box(5, 5, h)))
    for c in (0.20, 0.30):
        m = box(10, 10, 4, top=False)
        m.append(dict(texture='metal_wall', tris=ceiling(0, 0, 10, 10 * c, 4)))
        write(f'cover{int(c * 100)}', bwm(walk(10, 10), [10, 10]), mdl(m))


def main():
    rooms()
    vc = vcvarsall()
    exe = OUT / 'room-model.exe'
    args = ['cl', '/nologo', '/O2', '/fp:strict', '/TC', '/DKMRP_EMBEDDED', '/D_CRT_SECURE_NO_WARNINGS', '/W3', '/WX',
            '/I' + str(ROOT / 'macos/tools'), str(ROOT / 'testing/regression/room_model_harness.c'),
            '/Fo' + str(OUT / 'harness.obj'), '/Fe' + str(exe)]
    cmd = OUT / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    subprocess.run([str(exe), str(OUT / 'game')], cwd=OUT, check=True)


if __name__ == '__main__':
    main()
