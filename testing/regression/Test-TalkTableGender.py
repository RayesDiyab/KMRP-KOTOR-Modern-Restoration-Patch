#!/usr/bin/env python3
"""The female talk table, dialogF.tlk, on the supported executables (issue 129).

1. The eight hooks of kotor1-native-runtime.hooks.toml's talk table section are there, each
   simple one a whole instruction turned into as many NOPs, each detour's function declared in
   K1TalkTableGender.h, defined in K1TalkTableGender.cpp and given its parameters in
   tools/build_native_kpatch.py.
2. Their original bytes are the executable's, in the CD 1.03 file (build-inputs/swkotornopatch.exe)
   and GOG's (build/controller-standalone/game-gog/swkotor.exe), each checked when it is there.
3. The translations' own executables, the European build 514081 (GameExecutable.European and
   .Russian, src/patcher/InstallCore.cs), are supported executables of their own: four hashes, none
   another entry's, named elsewhere only by the 514081 map and the tool that makes it (never by
   KPM's tables or the kpatch tools), the map's executables the same four, and
   docs/translated-executables.md listing each. With KMRP_TRANSLATED_EXES naming copies of them
   (separated by ';'), each file's hash and its hash with the 4 GB flag set are required to be a
   listed pair.
4. The Abilities step's "Points Remaining" (K1TranslatedLabels): its detour is checked as in 1
   and 2 against K1TranslatedLabels.h and .cpp, and in each executable the instruction before
   it pushes 0x00759CD4, which holds "Points Remaining", the label the detour replaces.
No game runs. Run: python testing/regression/Test-TalkTableGender.py
"""
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import sys
import tomllib

ROOT = Path(__file__).resolve().parents[2]
NATIVE = ROOT / "src/controller-native"
sys.path.insert(0, str(ROOT / "tools"))
import build_native_kpatch as native  # noqa: E402

NOPS = {0x0041E566: 3, 0x0041E944: 4, 0x005EE3BE: 3, 0x0062E197: 3}
DETOURS = {
    0x0041E305: "KmrpTalkFallbackDoneK1",
    0x005AFF3C: "KmrpTalkGenderStatsK1",
    0x006DBA14: "KmrpTalkGenderPickedK1",
    0x006F07DF: "KmrpTalkGenderClearedK1",
}
# The label hook, its source's base name, and the push it follows: the instruction's address,
# its bytes (push 0x00759CD4), the string's address and the string.
LABELS = {0x006F83AF: ("KmrpAbilityPointsLabelK1", "K1TranslatedLabels")}
LABEL_PUSH = (0x006F83A1, bytes.fromhex("68D49C7500"), 0x00759CD4, b"Points Remaining\0")
EXECUTABLES = (ROOT / "build-inputs/swkotornopatch.exe", ROOT / "build/controller-standalone/game-gog/swkotor.exe")
HASH = re.compile(r'"([0-9A-F]{64})"')

failures = []


def fail(message):
    failures.append(message)
    print("FAIL", message)


def file_offset(image, address):
    pe = struct.unpack_from("<I", image, 0x3C)[0]
    count = struct.unpack_from("<H", image, pe + 6)[0]
    optional = struct.unpack_from("<H", image, pe + 20)[0]
    base = struct.unpack_from("<I", image, pe + 24 + 28)[0]
    table = pe + 24 + optional
    for i in range(count):
        size, rva, raw_size, raw = struct.unpack_from("<IIII", image, table + i * 40 + 8)
        if rva <= address - base < rva + max(size, raw_size):
            return address - base - rva + raw
    return None


def check_hooks():
    hooks = {h["address"]: h for h in tomllib.loads(
        (NATIVE / "kotor1-native-runtime.hooks.toml").read_text(encoding="utf-8"))["hooks"]}
    found = []
    for address, length in NOPS.items():
        hook = hooks.get(address)
        if hook is None or hook["type"] != "simple":
            fail(f"no simple hook at {address:#010x}")
            continue
        if len(hook["original_bytes"]) != length or hook["replacement_bytes"] != [0x90] * length:
            fail(f"{address:#010x} is not {length} bytes turned into NOPs")
        found.append(hook)
    detours = {address: (function, "K1TalkTableGender") for address, function in DETOURS.items()}
    detours.update(LABELS)
    for address, (function, unit) in detours.items():
        hook = hooks.get(address)
        if hook is None or hook["type"] != "detour" or hook.get("function") != function:
            fail(f"no detour to {function} at {address:#010x}")
            continue
        if len(hook["original_bytes"]) < 5:
            fail(f"{function}'s detour replays {len(hook['original_bytes'])} bytes, under a jump's 5")
        header = (NATIVE / f"{unit}.h").read_text(encoding="utf-8")
        source = (NATIVE / f"{unit}.cpp").read_text(encoding="utf-8")
        if not re.search(r"\b" + function + r"\(", header):
            fail(f"{function} is not declared in {unit}.h")
        if not re.search(r"__cdecl\s+" + function + r"\(", source):
            fail(f"{function} is not defined in {unit}.cpp")
        wanted = [(p["source"], p["type"]) for p in hook.get("parameters", [])]
        if native.PARAMETERS.get(function) != wanted:
            fail(f"{function}'s parameters {wanted} are not build_native_kpatch.py's "
                 f"{native.PARAMETERS.get(function)}")
        found.append(hook)
    return found


def check_bytes(hooks):
    checked = 0
    for path in EXECUTABLES:
        if not path.exists():
            print(f"skip {path.relative_to(ROOT)}: not here")
            continue
        image = path.read_bytes()
        for hook in hooks:
            offset = file_offset(image, hook["address"])
            want = bytes(hook["original_bytes"])
            if offset is None or image[offset:offset + len(want)] != want:
                fail(f"{path.name} {hook['address']:#010x}: not the hook's original bytes")
        at, push, string_at, string = LABEL_PUSH
        offset, text = file_offset(image, at), file_offset(image, string_at)
        if offset is None or image[offset:offset + len(push)] != push:
            fail(f"{path.name} {at:#010x}: not the push of {string_at:#010x}")
        if text is None or image[text:text + len(string)] != string:
            fail(f"{path.name} {string_at:#010x}: not {string[:-1].decode()!r}")
        checked += 1
    return checked


def translated_hashes():
    text = (ROOT / "src/patcher/InstallCore.cs").read_text(encoding="utf-8")
    start = text.index("internal static readonly GameExecutable European")
    end = text.index("private static readonly GameExecutable[] All", start)
    translated = HASH.findall(text[start:end])
    begin = text.index("internal sealed class GameExecutable")
    others = set(HASH.findall(text[begin:start])) | set(HASH.findall(text[end:]))
    return translated, others


# The files that may name build 514081's executables besides InstallCore.cs: the map, which
# records the executables it was made from, and the tool that makes it.
NAMES_514081 = {"514081-map.json", "build_514081_map.py"}


def check_translated():
    translated, others = translated_hashes()
    if len(translated) != 4:
        fail(f"GameExecutable lists {len(translated)} hashes for build 514081, not 4 (two files, each with the 4 GB flag)")
    for value in translated:
        if value in others:
            fail(f"{value[:16]} is build 514081's and another executable's")
    amap = json.loads((ROOT / "src/engine/514081-map.json").read_text(encoding="utf-8"))
    if set(amap["target"]["executables"]) != set(translated):
        fail("src/engine/514081-map.json was made from other executables than GameExecutable's 514081 entries")
    for folder in ("src", "tools", "testing/reference"):
        for path in (ROOT / folder).rglob("*"):
            if path.suffix.lower() not in (".cs", ".py", ".toml", ".json", ".cpp", ".h", ".ps1", ".swift"):
                continue
            if path.name == "InstallCore.cs" or path.name in NAMES_514081:
                continue
            text = path.read_text(encoding="utf-8", errors="replace").upper()
            for value in translated:
                if value in text:
                    fail(f"{path.relative_to(ROOT)} names the 514081 executable {value[:16]}")
    doc = ROOT / "docs/translated-executables.md"
    listed = doc.read_text(encoding="utf-8").upper() if doc.exists() else ""
    for value in translated:
        if value not in listed:
            fail(f"docs/translated-executables.md does not list {value[:16]}")
    for name in filter(None, os.environ.get("KMRP_TRANSLATED_EXES", "").split(";")):
        image = bytearray(Path(name).read_bytes())
        pe = struct.unpack_from("<I", image, 0x3C)[0] + 22
        if pe != 0x926:
            fail(f"{name}: Characteristics at {pe:#x}, not 0x926")
        plain, laa = bytearray(image), bytearray(image)
        flags = struct.unpack_from("<H", image, pe)[0]
        struct.pack_into("<H", plain, pe, flags & ~0x20)
        struct.pack_into("<H", laa, pe, flags | 0x20)
        pair = [hashlib.sha256(b).hexdigest().upper() for b in (plain, laa)]
        if not any(translated[i:i + 2] == pair for i in range(0, len(translated), 2)):
            fail(f"{name}: {pair[0][:16]} with the flag {pair[1][:16]} is not a listed pair")
    return len(translated)


def main():
    hooks = check_hooks()
    executables = check_bytes(hooks)
    translated = check_translated()
    if failures:
        return 1
    print(f"PASS {len(hooks)} talk table and label hooks, their bytes in {executables} executables; "
          f"{translated} hashes of build 514081 supported, named only where they belong")
    return 0


if __name__ == "__main__":
    sys.exit(main())
