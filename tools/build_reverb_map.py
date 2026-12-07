"""Make macos/tools/kmrp-reverb-map.h: KMRP Reverb's map of the game's rooms and placeable models.

Every room of every layout in chitin.key, with its doorways, and every model placeables.2da names
is measured once, by macos/tools/kmrp-roomreverb.c's own code (built here with gcc, with
tools/reverb_map_main.c),
from the game's own files alone: Override is never read, so a mod's rooms are measured in the
game instead. The module reads the map directly (docs/eax-openal-soft.md, section 9).

The header records the SHA-256 of kmrp-roomreverb.c, of this script and of KmrpRoomShape's
definition in kmrp-embedded.h (the rows fill it by position);
testing/regression/Test-ReverbMap.py fails when either changed since. Run it again then.
chitin.key is the same in every 1.03 release (Steam and GOG).

usage: python tools/build_reverb_map.py GAME_FOLDER
"""
import hashlib
import pathlib
import re
import shutil
import struct
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "macos" / "tools" / "kmrp-roomreverb.c"
MAIN = ROOT / "tools" / "reverb_map_main.c"
OUT = ROOT / "macos" / "tools" / "kmrp-reverb-map.h"
WORK = ROOT / "build" / "reverb-map"


def stamp(path):
    return hashlib.sha256(path.read_bytes().replace(b"\r\n", b"\n")).hexdigest()


EMBEDDED = ROOT / "macos" / "tools" / "kmrp-embedded.h"
SHAPE = re.compile(r"typedef struct \{[^{}]*?\} KmrpRoomShape;", re.S)


def shape_stamp():
    """The map's rows fill KmrpRoomShape by position: its definition's text, stamped, so a change
    to its fields makes the map stale (docs/audio-audit-1.6.1.md, missing tests)."""
    found = SHAPE.search(EMBEDDED.read_text(encoding="utf-8").replace("\r\n", "\n"))
    if not found:
        sys.exit("no KmrpRoomShape in kmrp-embedded.h")
    return hashlib.sha256(found.group(0).encode("utf-8")).hexdigest()


def layout_rooms(key_path):
    """Every room of every layout in chitin.key, read here apart from the maker: (name, place)
    with the place rounded as the map's rows are told apart. The map must have each one (the
    maintainer, 2026-12-07: "account for every single room in the prebuilt table")."""
    key = key_path.read_bytes()
    if key[:8] != b"KEY V1  ":
        sys.exit(f"{key_path} is not a KEY V1 file")
    bif_count, key_count, bif_table, key_table = struct.unpack_from("<4I", key, 8)
    bifs = []
    for i in range(bif_count):
        _, name_at, name_length, _ = struct.unpack_from("<IIHH", key, bif_table + 12 * i)
        bifs.append(key[name_at:name_at + name_length].rstrip(b"\0").decode("ascii").replace(chr(92), "/"))
    rooms = set()
    for i in range(key_count):
        at = key_table + 22 * i
        kind, rid = struct.unpack_from("<HI", key, at + 16)
        if kind != 3000:   # LYT
            continue
        with open(key_path.parent / bifs[rid >> 20], "rb") as bif:
            head = bif.read(20)
            bif.seek(struct.unpack_from("<I", head, 16)[0] + 16 * (rid & 0xFFFFF))
            _, offset, size, _ = struct.unpack("<IIII", bif.read(16))
            bif.seek(offset)
            text = bif.read(size).decode("latin-1")
        left = 0
        for line in text.splitlines():
            word = line.split()
            if len(word) == 2 and word[0] == "roomcount":
                left = int(word[1])
                continue
            if left <= 0 or len(word) < 4:
                continue
            try:   # as the maker reads it, a float, then rounded as below
                place = tuple(round(struct.unpack("<f", struct.pack("<f", float(v)))[0], 3) for v in word[1:4])
            except ValueError:
                continue
            left -= 1
            rooms.add((word[0].lower(), place))
    return rooms


def c_float(text):
    value = float(text)
    return repr(value) + "f" if "." in repr(value) or "e" in repr(value) else repr(value) + ".0f"


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    key = pathlib.Path(sys.argv[1]) / "chitin.key"
    if not key.is_file():
        sys.exit(f"no chitin.key in {sys.argv[1]}")
    gcc = shutil.which("gcc")
    if not gcc:
        sys.exit("gcc is needed to build the map's maker")
    WORK.mkdir(parents=True, exist_ok=True)
    exe = WORK / "reverb_map.exe"
    subprocess.run([gcc, "-O2", "-DKMRP_REVERB_MAP_BUILDING", "-I", str(SOURCE.parent), str(MAIN), str(SOURCE),
                    "-o", str(exe), "-lm"], check=True)
    run = subprocess.run([str(exe), str(key)], check=True, capture_output=True, text=True)
    rooms, models, doorways, seen_rooms, seen_models = [], [], [], set(), set()
    unmeasured = 0   # rooms whose files give nothing to measure: a zeroed shape
    room = None   # the room the next "D" lines belong to; None for a room already in the map
    for line in run.stdout.splitlines() + ["E"]:
        part = line.split()
        if part[0] != "D" and room:
            rooms.append(room[0] + f", {room[1]}, {len(doorways) - room[1]} }},")
            room = None
        if part[0] == "R" and len(part) == 21:
            name = part[1].lower()
            at = tuple(round(float(v), 3) for v in part[2:5])
            if (name, at) in seen_rooms:
                room = False
                continue
            seen_rooms.add((name, at))
            unmeasured += float(part[5]) == 0
            f = [c_float(v) for v in part[5:18]]
            closed, floor, wall = part[18], part[19], part[20]
            room = (f'    {{ "{name}", {{ {c_float(part[2])}, {c_float(part[3])}, {c_float(part[4])} }}, '
                    f'{{ {f[0]}, {f[1]}, {{ {f[2]}, {f[3]}, {f[4]}, {f[5]} }}, {f[6]}, {f[7]}, {f[8]}, {f[9]}, '
                    f'{f[10]}, {f[11]}, {f[12]}, {closed}, {floor}, {wall} }}', len(doorways))
        elif part[0] == "D" and len(part) == 6:
            if room:
                d = [c_float(v) for v in part[1:5]]
                doorways.append(f"    {{ {{ {d[0]}, {d[1]} }}, {{ {d[2]}, {d[3]} }}, {int(part[5])} }},")
        elif part[0] == "M" and len(part) == 4:
            name = part[1].lower()
            if name in seen_models:
                continue
            seen_models.add(name)
            models.append(f'    {{ "{name}", {c_float(part[3])}, {part[2]} }},')
    if not rooms or not models or not doorways:
        sys.exit("the maker measured nothing")
    layout = layout_rooms(key)
    missing = sorted(layout - seen_rooms)
    if missing:
        sys.exit(f"{len(missing)} layout rooms are not in the map, the first {missing[:5]}")
    text = "\n".join([
        "/* Generated by tools/build_reverb_map.py from chitin.key's own files; do not edit.",
        " * testing/regression/Test-ReverbMap.py fails when the code that measured it changed since.",
        " * Read by kmrp-roomreverb.c: rooms by layout name and place, placeable models by name. */",
        "#ifndef KMRP_REVERB_MAP_H",
        "#define KMRP_REVERB_MAP_H",
        "",
        f'#define KMRP_REVERB_MAP_SOURCE "{stamp(SOURCE)}"',
        f'#define KMRP_REVERB_MAP_MAKER "{stamp(pathlib.Path(__file__))}"',
        f'#define KMRP_REVERB_MAP_SHAPE "{shape_stamp()}"',
        f"#define KMRP_REVERB_MAP_ROOMS {len(rooms)}",
        "/* every room of every layout in chitin.key, counted apart from the maker; of the map's rooms,",
        " * those whose files give nothing to measure (a zeroed shape: the game's reverb) */",
        f"#define KMRP_REVERB_MAP_LAYOUT_ROOMS {len(layout)}",
        f"#define KMRP_REVERB_MAP_UNMEASURED {unmeasured}",
        f"#define KMRP_REVERB_MAP_MODELS {len(models)}",
        f"#define KMRP_REVERB_MAP_DOORWAYS {len(doorways)}",
        "",
        "typedef struct { const char *room; float at[3]; KmrpRoomShape shape; int door, doors; } KmrpReverbMapRoomRow;",
        "typedef struct { const char *model; float absorption; unsigned char material; } KmrpReverbMapModelRow;",
        "",
        "/* room, place; floor area, floor z, box, cover, ceiling, height, volume, surface, absorption,",
        " * openings, closed, floor material, wall material; its first doorway, how many */",
        "static const KmrpReverbMapRoomRow kReverbMapRooms[KMRP_REVERB_MAP_ROOMS] = {",
        *rooms,
        "};",
        "",
        "/* the rooms' doorways: one end (x, y), the other, the layout's index of the room across */",
        "static const KmrpDoorway kReverbMapDoorways[KMRP_REVERB_MAP_DOORWAYS] = {",
        *doorways,
        "};",
        "",
        "/* model, absorption (m2), commonest material */",
        "static const KmrpReverbMapModelRow kReverbMapModels[KMRP_REVERB_MAP_MODELS] = {",
        *models,
        "};",
        "",
        "#endif",
        "",
    ])
    OUT.write_text(text, encoding="ascii", newline="\n")
    print(f"{OUT.relative_to(ROOT)}: {len(rooms)} rooms of {len(layout)} in the layouts ({unmeasured} with nothing "
          f"to measure), {len(doorways)} doorways, {len(models)} placeable models")


if __name__ == "__main__":
    main()
