#!/usr/bin/env python3
"""KMRP Reverb's map (macos/tools/kmrp-reverb-map.h) is what tools/build_reverb_map.py makes from
the code that is here now: the SHA-256s of kmrp-roomreverb.c, of the maker and of KmrpRoomShape's
definition recorded in the map are theirs, and the map has rooms, doorways and models, and every
room of every layout. No game required; when this fails, run
python tools/build_reverb_map.py GAME_FOLDER and keep the new map."""
from pathlib import Path
import hashlib
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
MAP = ROOT / "macos" / "tools" / "kmrp-reverb-map.h"
SOURCES = {
    "KMRP_REVERB_MAP_SOURCE": ROOT / "macos" / "tools" / "kmrp-roomreverb.c",
    "KMRP_REVERB_MAP_MAKER": ROOT / "tools" / "build_reverb_map.py",
}


def stamp(path: Path) -> str:
    # As the maker takes it: line endings made LF, so a CRLF checkout counts the same.
    return hashlib.sha256(path.read_bytes().replace(b"\r\n", b"\n")).hexdigest()


def main() -> int:
    text = MAP.read_text(encoding="ascii")
    failures = []
    # The rows fill KmrpRoomShape by position: its definition must be the one the map was made for.
    shape = re.search(r"typedef struct \{[^{}]*?\} KmrpRoomShape;", (ROOT / "macos" / "tools" / "kmrp-embedded.h")
                      .read_text(encoding="utf-8").replace("\r\n", "\n"), re.S)
    recorded = re.search(r'#define KMRP_REVERB_MAP_SHAPE "([0-9a-f]{64})"', text)
    if not shape or not recorded:
        failures.append(f"{MAP.name} records no KMRP_REVERB_MAP_SHAPE, or kmrp-embedded.h has no KmrpRoomShape")
    elif recorded.group(1) != hashlib.sha256(shape.group(0).encode("utf-8")).hexdigest():
        failures.append("KmrpRoomShape (kmrp-embedded.h) changed since the map was made")
    for name, path in SOURCES.items():
        found = re.search(r'#define %s "([0-9a-f]{64})"' % name, text)
        if not found:
            failures.append(f"{MAP.name} records no {name}")
        elif found.group(1) != stamp(path):
            failures.append(f"{path.relative_to(ROOT)} changed since the map was made")
    for name in ("KMRP_REVERB_MAP_ROOMS", "KMRP_REVERB_MAP_MODELS"):
        count = re.search(r"#define %s (\d+)" % name, text)
        if not count or int(count.group(1)) < 100:
            failures.append(f"{name} is missing or under 100")
    table = re.search(r"kReverbMapRooms\[[A-Z_]+\] = \{\n(.*?)\n\};", text, re.S)
    rows = len(re.findall(r'^    \{ "', table.group(1), re.M)) if table else 0
    rooms = re.search(r"#define KMRP_REVERB_MAP_ROOMS (\d+)", text)
    if rooms and rows != int(rooms.group(1)):
        failures.append(f"{rows} room rows, {rooms.group(1)} counted")
    # Every room of every layout in chitin.key (the maintainer, 2026-12-07: "account for every
    # single room in the prebuilt table"): the maker counts them apart from the rows it writes,
    # and stops when one is missing; a map made before then records no count.
    layout = re.search(r"#define KMRP_REVERB_MAP_LAYOUT_ROOMS (\d+)", text)
    if not layout:
        failures.append(f"{MAP.name} records no KMRP_REVERB_MAP_LAYOUT_ROOMS")
    elif rooms and int(layout.group(1)) != int(rooms.group(1)):
        failures.append(f"the map has {rooms.group(1)} rooms of the layouts' {layout.group(1)}")
    # The doorways (section 9.4): every room row's run of them lies inside the table.
    doors = re.search(r"#define KMRP_REVERB_MAP_DOORWAYS (\d+)", text)
    if not doors or int(doors.group(1)) < 100:
        failures.append("KMRP_REVERB_MAP_DOORWAYS is missing or under 100")
    elif table:
        runs = [(int(a), int(b)) for a, b in re.findall(r", (\d+), (\d+) \},$", table.group(1), re.M)]
        if len(runs) != rows or any(a + b > int(doors.group(1)) for a, b in runs):
            failures.append("a room's doorways run past the doorway table, or a room row has none recorded")
    for failure in failures:
        print("FAIL " + failure)
    if failures:
        print("Run: python tools/build_reverb_map.py GAME_FOLDER")
        return 1
    print("PASS the reverb map is the current code's")
    return 0


if __name__ == "__main__":
    sys.exit(main())
