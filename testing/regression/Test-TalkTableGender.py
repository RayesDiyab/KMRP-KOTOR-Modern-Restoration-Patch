#!/usr/bin/env python3
"""The female talk table, dialogF.tlk, on the supported executables (issue 129).

1. The eight hooks of kotor1-native-runtime.hooks.toml's talk table section are there, each
   simple one a whole instruction turned into as many NOPs, each detour's function declared in
   K1TalkTableGender.h, defined in K1TalkTableGender.cpp and given its parameters in
   tools/build_native_kpatch.py.
2. Their original bytes are the executable's, in the CD 1.03 file (build-inputs/swkotornopatch.exe)
   and GOG's (build/controller-standalone/game-gog/swkotor.exe), each checked when it is there.
3. The translations' own executables (TranslatedExecutable, src/patcher/InstallCore.cs) are
   recognised, never supported: their hashes are none of GameExecutable's, appear in no other
   source file (KPM's tables, the kpatch tools), and docs/translated-executables.md lists each.
   With KMRP_TRANSLATED_EXES naming copies of them (separated by ';'), each file's hash and its
   hash with the 4 GB flag set are required to be the ones listed.
No game runs. Run: python testing/regression/Test-TalkTableGender.py
"""
import hashlib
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
    header = (NATIVE / "K1TalkTableGender.h").read_text(encoding="utf-8")
    source = (NATIVE / "K1TalkTableGender.cpp").read_text(encoding="utf-8")
    found = []
    for address, length in NOPS.items():
        hook = hooks.get(address)
        if hook is None or hook["type"] != "simple":
            fail(f"no simple hook at {address:#010x}")
            continue
        if len(hook["original_bytes"]) != length or hook["replacement_bytes"] != [0x90] * length:
            fail(f"{address:#010x} is not {length} bytes turned into NOPs")
        found.append(hook)
    for address, function in DETOURS.items():
        hook = hooks.get(address)
        if hook is None or hook["type"] != "detour" or hook.get("function") != function:
            fail(f"no detour to {function} at {address:#010x}")
            continue
        if len(hook["original_bytes"]) < 5:
            fail(f"{function}'s detour replays {len(hook['original_bytes'])} bytes, under a jump's 5")
        if not re.search(r"\b" + function + r"\(", header):
            fail(f"{function} is not declared in K1TalkTableGender.h")
        if not re.search(r"__cdecl\s+" + function + r"\(", source):
            fail(f"{function} is not defined in K1TalkTableGender.cpp")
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
        checked += 1
    return checked


def translated_hashes():
    text = (ROOT / "src/patcher/InstallCore.cs").read_text(encoding="utf-8")
    start = text.index("internal sealed class TranslatedExecutable")
    end = text.index("internal static class GoldPatch", start)
    translated = HASH.findall(text[start:end])
    supported = set(HASH.findall(text[:start])) | set(HASH.findall(text[end:]))
    return translated, supported


def check_translated():
    translated, supported = translated_hashes()
    if len(translated) != 4:
        fail(f"TranslatedExecutable lists {len(translated)} hashes, not 4 (two files, each with the 4 GB flag)")
    for value in translated:
        if value in supported:
            fail(f"{value[:16]} is a translation's and a supported executable's")
    for folder in ("src", "tools", "testing/reference"):
        for path in (ROOT / folder).rglob("*"):
            if path.suffix.lower() not in (".cs", ".py", ".toml", ".json", ".cpp", ".h", ".ps1", ".swift"):
                continue
            if path.name == "InstallCore.cs":
                continue
            text = path.read_text(encoding="utf-8", errors="replace").upper()
            for value in translated:
                if value in text:
                    fail(f"{path.relative_to(ROOT)} names the translated executable {value[:16]}")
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
    print(f"PASS {len(hooks)} talk table hooks, their bytes in {executables} executables; "
          f"{translated} translated executable hashes recognised, none supported")
    return 0


if __name__ == "__main__":
    sys.exit(main())
