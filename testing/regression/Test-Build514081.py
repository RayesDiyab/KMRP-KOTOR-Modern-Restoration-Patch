#!/usr/bin/env python3
"""KMRP on the European build 514081 (issue 129): Allard's Russian translation 1.72, KGMP and the
Polish translation install it in place of the game's swkotor.exe, and KMRP's build translates
everything it knows about build 514077 through src/engine/514081-map.json (tools/kmrp_514081.py).

Without any game file (and so in CI):
1. Every game address in the module sources is in the map or a recorded non-address, and the
   sources translate (into a throwaway folder under build/).
2. Every hook translates, KMRP's and the controller patch's: KMRP's 514081 hooks are its 514077
   hooks less the eight of `female-talk-table`, which the map lists as left out, no option file
   is written for that option, no two hooks overlap, and each simple hook stays its length.
3. The engine recipe translates: the same runs, fields and block size as 514077's, each run
   moved to its guard's address.
4. With build-inputs/swkotornopatch.exe (CD 1.03) here, each guard's 514077 bytes are that
   file's.

With KMRP_TRANSLATED_EXES naming copies of the two 514081 executables (separated by ';'), for
each file (its 4 GB flag cleared, as the map is made):
5. Each guard's 514081 bytes are the file's, every translated hook's original bytes, every
   translated engine run's guard bytes, the module's byte comparisons (K1PartyPortraits.cpp,
   K1RuntimeResolution.cpp) at their translated addresses, and the two vtable slots
   K1RuntimeLayout.cpp writes, which must hold the translated functions.
6. With --full too, tools/build_514081_map.py --check: both files give the committed map.

No game runs. Run: python testing/regression/Test-Build514081.py [--full]
"""
from __future__ import annotations

import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import kmrp_514081 as k  # noqa: E402
import build_native_kpatch as native  # noqa: E402
import build_controller_kpatch as controller  # noqa: E402
import build_native_engine as engine  # noqa: E402

BASE = 0x400000
REFERENCE = ROOT / "build-inputs/swkotornopatch.exe"
# Byte comparisons of the module against game code: address, the bytes it expects.
COMPARED = [
    (0x004F8370, bytes.fromhex("8b81740a0000")),                 # K1PartyPortraits.cpp, the creature getter
    (0x005F0FB2, bytes.fromhex("c70720030000c70258020000")),     # K1RuntimeResolution.cpp, `read`
    (0x005F5B84, bytes.fromhex("68580200006820030000")),         # K1RuntimeResolution.cpp, `nearest`
]
# Vtable slots the module rewrites (K1RuntimeLayout.cpp, InstallIconRows): table, slot, function.
SLOTS = [(0x00755ED0, 4, 0x006AB8E0), (0x007578A8, 4, 0x006CCE30)]

failures = []


def fail(message):
    failures.append(message)
    print("FAIL", message)


def file_offset(image, va):
    pe = struct.unpack_from("<I", image, 0x3C)[0]
    count = struct.unpack_from("<H", image, pe + 6)[0]
    table = pe + 24 + struct.unpack_from("<H", image, pe + 20)[0]
    for i in range(count):
        size, rva, raw_size, raw = struct.unpack_from("<IIII", image, table + i * 40 + 8)
        if rva <= va - BASE < rva + max(size, raw_size):
            return va - BASE - rva + raw
    return None


def read(image, va, n):
    at = file_offset(image, va)
    return None if at is None else bytes(image[at:at + n])


def check_sources(amap):
    out = ROOT / "build/514081-check/src-514081"
    if out.parent.exists():
        shutil.rmtree(out.parent)
    try:
        count = k.translate_sources(out, amap)
    except k.MapError as error:
        fail(f"the sources do not translate: {error}")
        return 0
    missing = [value for value in k.source_addresses()
               if value not in amap.addresses and value not in amap.not_addresses and not k.BLOCK[0] <= value < k.BLOCK[1]]
    for value in missing:
        fail(f"{value:#010x} is in the sources but not the map")
    translated = sorted(out.iterdir())
    if len(translated) != len(k.source_files()):
        fail(f"{len(translated)} translated files for {len(k.source_files())} sources")
    return count


def check_hooks(amap):
    native_hooks = native.option_hooks()
    talk = [h for h, when in native_hooks if when == k.OPTION_NATIVE_TO_514081]
    if len(talk) != 8:
        fail(f"{len(talk)} hooks under female-talk-table, not 8")
    omitted = {int(va, 16) for va in amap.data["omitted_hooks"]}
    if omitted != {h["address"] for h in talk}:
        fail("the map's omitted hooks are not the female-talk-table hooks")
    try:
        files = native.config_files_514081()
        controller_files = controller.config_files_514081()
    except k.MapError as error:
        fail(f"the hooks do not translate: {error}")
        return [], 0
    if any(k.OPTION_NATIVE_TO_514081 in name for name in files):
        fail("a hook file is written for female-talk-table on 514081")
    if set(files) != {name.replace("kmrp.hooks", "kmrp-514081.hooks") for name in native.config_files()
                      if k.OPTION_NATIVE_TO_514081 not in name}:
        fail(f"KMRP's 514081 hook files {sorted(files)} are not its 514077 files less the talk table's")
    if list(controller_files) != ["kmrp-controller-514081.hooks.toml"]:
        fail(f"the controller patch's 514081 hook files are {sorted(controller_files)}")
    translated = [k.translate_hook(h, amap) for h, when in native_hooks if when != k.OPTION_NATIVE_TO_514081]
    translated += [k.translate_hook(h, amap) for h in controller.hooks()]
    expected = len(native_hooks) - len(talk) + len(controller.hooks())
    if len(translated) != expected:
        fail(f"{len(translated)} translated hooks, not {expected}")
    spans = sorted((h["address"], h["address"] + len(h["original_bytes"])) for h in translated)
    for (a, b), (c, d) in zip(spans, spans[1:]):
        if c < b:
            fail(f"translated hooks overlap at {a:#010x} and {c:#010x}")
    for h in translated:
        if h["type"] == "simple" and len(h["replacement_bytes"]) != len(h["original_bytes"]):
            fail(f"the simple hook at {h['address']:#010x} changes length")
        if not k.IMAGE[0] <= h["address"] < k.TEXT_END:
            fail(f"a translated hook at {h['address']:#010x} is outside the code")
    text = "".join(files.values()) + "".join(controller_files.values())
    if text.count("[[patches.hooks]]") != expected:
        fail(f"the 514081 hook files hold {text.count('[[patches.hooks]]')} hooks, not {expected}")
    return translated, len(talk)


def check_engine(amap):
    parts = engine.parts()
    try:
        moved = k.translate_engine(parts, amap)
    except k.MapError as error:
        fail(f"the engine recipe does not translate: {error}")
        return None
    if len(moved["runs"]) != len(parts["runs"]) or len(moved["fields"]) != len(parts["fields"]):
        fail("the 514081 engine recipe has other runs or fields than 514077's")
    if len(moved["block"]) != len(parts["block"]):
        fail("the 514081 engine block is another size")
    for feature, va, old, new in parts["runs"]:
        new_va, guard = amap.guard(va, old, "engine run")
        if not any(r[1] == new_va and r[2] == guard for r in moved["runs"]):
            fail(f"the engine run at {va:#010x} did not move to its guard at {new_va:#010x}")
    data, fields = engine.serialize(moved)
    data77, fields77 = engine.build()
    if len(data) != len(data77) or len(fields) != len(fields77):
        fail("the serialized 514081 recipe is another size than 514077's")
    return moved


def check_reference(amap):
    if not REFERENCE.exists():
        print(f"skip {REFERENCE.relative_to(ROOT)}: not here")
        return 0
    image = REFERENCE.read_bytes()
    for va, (_, recorded, _) in amap.guards.items():
        if read(image, va, len(recorded)) != recorded:
            fail(f"the map's 514077 bytes at {va:#010x} are not CD 1.03's")
    return len(amap.guards)


def without_flag(path):
    image = bytearray(Path(path).read_bytes())
    at = struct.unpack_from("<I", image, 0x3C)[0] + 22
    struct.pack_into("<H", image, at, struct.unpack_from("<H", image, at)[0] & ~0x20)
    return bytes(image)


def check_executable(path, amap, hooks, moved):
    image = without_flag(path)
    name = Path(path).name + " (" + Path(path).parent.name + ")"
    # SizeOfImage, 56 bytes into the optional header (K1KpmApplier.cpp checks it at run time).
    if struct.unpack_from("<I", image, struct.unpack_from("<I", image, 0x3C)[0] + 24 + 56)[0] != amap.size_of_image:
        fail(f"{name}: SizeOfImage is not the map's {amap.size_of_image:#x}")
    for va, (new_va, _, current) in amap.guards.items():
        if read(image, new_va, len(current)) != current:
            fail(f"{name}: the guard of {va:#010x} at {new_va:#010x} is not the file's")
    for h in hooks:
        if read(image, h["address"], len(h["original_bytes"])) != bytes(h["original_bytes"]):
            fail(f"{name}: the hook at {h['address']:#010x} does not find its original bytes")
    for feature, va, guard, new in moved["runs"]:
        if read(image, va, len(guard)) != guard:
            fail(f"{name}: the engine run at {va:#010x} does not find its guard")
    for va, expected in COMPARED:
        if read(image, amap.address(va), len(expected)) != expected:
            fail(f"{name}: the module's comparison at {va:#010x} ({amap.address(va):#010x}) fails")
    for table, offset, function in SLOTS:
        slot = read(image, amap.address(table) + offset, 4)
        if slot is None or struct.unpack("<I", slot)[0] != amap.address(function):
            fail(f"{name}: the vtable slot {table:#010x}+{offset} does not hold {function:#010x}'s counterpart")
    return 1


def main():
    full = "--full" in sys.argv[1:]
    amap = k.AddressMap.load()
    literals = check_sources(amap)
    hooks, talk = check_hooks(amap)
    moved = check_engine(amap)
    reference = check_reference(amap)
    exes = [p for p in os.environ.get("KMRP_TRANSLATED_EXES", "").split(";") if p]
    checked = 0
    if moved is not None:
        for path in exes:
            checked += check_executable(path, amap, hooks, moved)
    if not exes:
        print("skip the 514081 executables: KMRP_TRANSLATED_EXES names none")
    if full and len(exes) >= 1 and REFERENCE.exists():
        args = [sys.executable, str(ROOT / "tools/build_514081_map.py"), "--exe", exes[0], "--check"]
        for other in exes[1:]:
            args += ["--also", other]
        result = subprocess.run(args, capture_output=True, text=True, errors="replace")
        print(result.stdout.strip().splitlines()[-1] if result.stdout.strip() else result.stderr[-400:])
        if result.returncode:
            fail("tools/build_514081_map.py --check: " + (result.stderr.strip()[-400:] or result.stdout.strip()[-400:]))
    if failures:
        return 1
    print(f"PASS build 514081: {literals} source addresses, {len(hooks)} hooks ({talk} left out), "
          f"{len(moved['runs'])} engine runs translated; {reference} guards held to CD 1.03; "
          f"{checked} executables checked")
    return 0


if __name__ == "__main__":
    sys.exit(main())
