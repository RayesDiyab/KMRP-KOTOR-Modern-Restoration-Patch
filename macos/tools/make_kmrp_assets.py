#!/usr/bin/env python3
"""Pack everything KMRP gives the game into its art pack, kmrp-assets.pack, which the installer
writes beside kmrp.dylib.

The Mac counterpart of tools/build_native_assets.py, which does this for Windows' module, and the
same format (tools/kmrp_pack.py, write_pack). The module unpacks the pack to a cache of its own and
registers it with the game's resource manager (macos/patches/kmrp-assets/assets.cpp); nothing is
written to the game's override folder. Until 2026-11-03 this was a bank linked into the module,
KMAST002; the maintainer, 2026-10-19: "Mac must adapt this new bank and whole process as well."

What goes in, from the package macos/build.sh has already laid out:

    override/             KMRP's artwork, and the third-party art it bundles
    bundled-override.txt  which of those files are the third-party art, which yields to a file
                          the player already has
    layouts.zip           every resolution's menu set, pooled (index/<W>x<H>.txt names each
                          file's object, objects/<first 16 hex digits of its SHA-256>)
    gui-blend.bin         the table kmrp-guiblend blends any other size from

The groups: (0, 0) is KMRP's own artwork; (0, 1) the bundled third-party art; (0, 2), since
2026-10-08, the part of that art that is the HD icon pack (--hd-icons), which the module leaves out
when the patch's hd-icons option is off; (0, 3), since 2026-11-03, the fonts' sources
(--texture-pack), which the module fits at run time (kmrp-assets/fonts.cpp) and which are never given
to the game by these names; every other group is the set for that size. Each object is stored once,
whatever names it has in however many groups.

Since 2026-10-08, with --helper (macos/build.sh passes the kmrp-guiblend it has just built), the
bank leaves out what the module can make itself, as Windows' bank does since 2026-10-05
(tools/build_native_assets.py, whose rule this is): the module carries the blend helper, which
writes a size's layouts, badges, prompt manifest and HUD box from gui-blend.bin, and for most
listed sizes what it writes is the build's own set, byte for byte. The helper is run here for
every set, as x86_64 code like the module's copy, and an object is stored only when some file
that needs it is not what the helper writes: a font, a file of a set outside the blend, a file
the blend makes differently than the build did, or one of the two files the helper reads. A
set's entries still name every file with its SHA-256; an entry whose object the bank does not
hold is the module's to make and to hold against that hash (assets.cpp, BuildSet). Measured on
the build of 2026-10-08: 216,600,987 bytes with every object (32,135 objects), 104,605,483
like this (3,865 objects; 59,285 of the sets' 64,482 files left to the module); 45 sets are
rebuilt whole, 20 in part and 1280x1080, outside the blend, is stored whole.

Since 1.6.1 a set's entries leave out what the module never takes from a set, as Windows' pack
does (tools/build_native_assets.py, whose two lists these are): the 73 screens Live Adaptive
Layout makes at run time from the game's file or a mod's (LIVE_LAYOUTS, read from
kmrp-livelayout-table.h; Windows since 2026-10-30, handoff item 191 A), and the seven HUD files the
game never loads with KMRP's sets (UNLOADED_HUD; Windows since 2026-12-05, handoff item 158). The
module deletes the blend helper's copies of both (assets.cpp, BuildSet). layouts.zip still holds
them: it is the build's record of every size, which measure_list_rows.py and the tests read.

Since 2026-11-03, with --texture-pack (the game's swpc_tex_gui.erf, which macos/build.sh has), the
fonts' sources, one set per style under the private names Windows' art pack gives them
(tools/build_native_assets.py): kmrfogNN.tga and .txi the game's own atlases, kmrfhoNN.tga and
.txi HD Font (assets/hd-original-fonts, whose fnt_galahad14 is made from the game's letters at
every build, never committed), and kmrf50NN.txi, kmrf51NN, kmrf53NN, kmrf54NN and kmrf57NN HD
Font's TXI for Windows-1250, 1251, 1253, 1254 and 1257 with the same atlas
(assets/hd-original-fonts/cpNNNN; tools/hd_font_sizes.py, CODE_PAGE_PREFIX; handoff item 155),
which fonts.cpp picks by the game's dialog.tlk. Every style's size reference is a table in fonts.cpp
(kFontSizeReference, tools/hd_font_sizes.py's FONT_SIZE_REFERENCE); until 2026-12-08 the group
also carried kmrfhdNN.txi, the retired HD font's metrics, for it (handoff item 150). NN is the
place in FONT_RESREFS, which is fonts.cpp's kNames. Without it the group is
empty and the module keeps the sets' fonts, with the sizes by their metrics alone.

    python macos/tools/make_kmrp_assets.py --package DIR --out FILE [--helper KMRP-GUIBLEND]
        [--texture-pack ERF]
"""
from __future__ import annotations

import argparse
import hashlib
import shutil
import subprocess
import sys
import tempfile
import zipfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

# What the blend helper reads from a set (its caption widths and its font's metrics): kept in the
# bank even where the helper writes them back unchanged.
HELPER_INPUTS = ("kmrp_prompts.txt", "dialogfont16x16.txi")
COMMON, BUNDLED, ICONS, FONTS = (0, 0), (0, 1), (0, 2), (0, 3)
# The size HD Font is baked at (tools/build_native_assets.py, HD_BAKE_SCALE).
HD_BAKE_SCALE = 6.0
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from kmrp_pack import write_pack  # noqa: E402
# The names no set carries (above): Windows' two lists, so the platforms cannot drift apart.
from build_native_assets import LIVE_LAYOUTS, UNLOADED_HUD  # noqa: E402
NOT_IN_SETS = LIVE_LAYOUTS | UNLOADED_HUD


def fail(message: str) -> None:
    raise SystemExit(f"make_kmrp_assets: {message}")


def font_sources(texture_pack: Path) -> list[tuple[str, bytes]]:
    """The fonts' sources by their private names, as tools/build_native_assets.py packs them."""
    import build_original_fonts
    from build_scaled_fonts import FONT_RESREFS
    from hd_font_sizes import CODE_PAGE_PREFIX
    made = ("fnt_galahad14",)      # no font to draw it from: the game's own letters, enlarged
    files: list[tuple[str, bytes]] = []
    with tempfile.TemporaryDirectory() as work:
        originals, enlarged = Path(work) / "original", Path(work) / "enlarged"
        build_original_fonts.build(texture_pack, originals)
        for name in made:
            build_original_fonts.enlarged(originals, name, enlarged, HD_BAKE_SCALE)
        for index, name in enumerate(FONT_RESREFS):
            hd = enlarged if name in made else ROOT / "assets/hd-original-fonts"
            for extension in (".tga", ".txi"):
                files.append((f"kmrfog{index:02d}{extension}", (originals / f"kmrfog{index:02d}{extension}").read_bytes()))
                files.append((f"kmrfho{index:02d}{extension}", (hd / (name + extension)).read_bytes()))
            # HD Font's TXI for the other code pages, the same atlas (handoff item 155; Windows'
            # pack the same, tools/hd_font_sizes.py hd_original_code_page): fnt_galahad14, the
            # game's own letters, holds Windows-1252 alone, so its TXI is the same in every one.
            for encoding, prefix in CODE_PAGE_PREFIX.items():
                txi = enlarged / (name + ".txi") if name in made else \
                    ROOT / "assets/hd-original-fonts" / encoding / (name + ".txi")
                files.append((f"{prefix}{index:02d}.txi", txi.read_bytes()))
    return files


def rebuilt_names(helper: Path, table: Path, size: str, files: dict[str, bytes], work: Path) -> tuple[set, int]:
    """The names of the set's files that the helper writes exactly as the set has them, and how
    many it writes differently (-1: the size is outside the blend, and the set keeps every file).
    The helper is run as the module runs its copy of it: the x86_64 code, which the game is."""
    width, height = size.split("x")
    inputs, out = work / f"in-{size}", work / f"out-{size}"
    inputs.mkdir()
    for name in HELPER_INPUTS:
        (inputs / name).write_bytes(files[name])
    done = subprocess.run(["arch", "-x86_64", str(helper), str(table), width, height, str(out), str(inputs)],
                          stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    shutil.rmtree(inputs)
    if done.returncode == 2:
        return set(), -1
    if done.returncode:
        fail(f"{size}: the helper failed: {done.stderr.strip()}")
    same, different = set(), 0
    for path in out.iterdir():
        if path.name.lower() in NOT_IN_SETS:
            continue                # no set carries it: the module deletes the helper's copy
        if path.name not in files:
            fail(f"{size}: the helper wrote {path.name}, which the set does not have")
        if path.read_bytes() == files[path.name]:
            same.add(path.name)
        else:
            different += 1
    shutil.rmtree(out)
    return same, different


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--package", type=Path, required=True, help="the installer's payload folder")
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--hd-icons", type=Path, required=True,
                        help="the HD icon pack's folder: the bundled files of these names are a group of their own")
    parser.add_argument("--texture-pack", type=Path,
                        help="the game's swpc_tex_gui.erf: the fonts' sources are made from it and carried")
    parser.add_argument("--helper", type=Path,
                        help="kmrp-guiblend, built: what it writes for a set exactly as the set has it is left out")
    args = parser.parse_args()
    package: Path = args.package

    objects: dict[bytes, bytes] = {}

    def add(data: bytes) -> bytes:
        key = hashlib.sha256(data).digest()
        if key not in objects:
            if not data:
                fail("an empty file cannot be stored")
            objects[key] = data
        return key

    bundled = {line.strip().lower() for line in (package / "bundled-override.txt").read_text().splitlines() if line.strip()}
    groups: list[tuple[tuple[int, int], list[tuple[str, bytes]]]] = [(COMMON, []), (BUNDLED, []), (ICONS, []), (FONTS, [])]
    # By name without its kind: the pack's .tga files are bundled as .tpc.
    pack = {p.stem.lower() for p in args.hd_icons.iterdir() if p.is_file()}
    icons = {name for name in bundled if name.rsplit(".", 1)[0] in pack}
    if not pack or {name.rsplit(".", 1)[0] for name in icons} != pack:
        fail(f"{args.hd_icons} is not the icon pack the package bundles")
    art = sorted(p for p in (package / "override").iterdir() if p.is_file())
    if not art:
        fail(f"no artwork in {package / 'override'}")
    for path in art:
        lower = path.name.lower()
        groups[2 if lower in icons else 1 if lower in bundled else 0][1].append((path.name, add(path.read_bytes())))
    missing = bundled - {name.lower() for name, _ in groups[1][1] + groups[2][1]}
    if missing:
        fail(f"bundled-override.txt names files the package does not carry: {sorted(missing)[:5]}")

    if args.texture_pack:
        groups[3][1].extend((name, add(data)) for name, data in font_sources(args.texture_pack))

    # Every set's files first, then what the module can make of them itself (--helper), and only
    # then the objects: one is stored when some file that needs it is not what the helper writes.
    sets: list[tuple[str, dict[str, bytes]]] = []
    with zipfile.ZipFile(package / "layouts.zip") as layouts:
        pooled: dict[str, bytes] = {}
        sizes = sorted((name[len("index/"):-len(".txt")] for name in layouts.namelist()
                        if name.startswith("index/") and name.endswith(".txt")),
                       key=lambda s: tuple(map(int, s.split("x"))))
        if not sizes:
            fail("layouts.zip holds no set")
        for size in sizes:
            files: dict[str, bytes] = {}
            for line in layouts.read(f"index/{size}.txt").decode().replace("\r", "").splitlines():
                if not line:
                    continue
                name, short = line.split("\t")
                if short not in pooled:
                    data = layouts.read(f"objects/{short}")
                    if hashlib.sha256(data).hexdigest()[:16].upper() != short.upper():
                        fail(f"layouts.zip: objects/{short} does not match its name")
                    pooled[short] = data
                files[name] = pooled[short]
            sets.append((size, files))

    made: dict[str, set] = {}
    if args.helper:
        with tempfile.TemporaryDirectory() as work:
            with ThreadPoolExecutor(max_workers=8) as pool:
                results = list(pool.map(
                    lambda item: rebuilt_names(args.helper, package / "gui-blend.bin", item[0], item[1], Path(work)), sets))
        whole = part = outside = 0
        for (size, files), (same, different) in zip(sets, results):
            made[size] = same - set(HELPER_INPUTS)
            whole, part, outside = whole + (different == 0), part + (different > 0), outside + (different < 0)
            if different:
                print(f"  {size}: " + ("outside the blend, every file stored" if different < 0 else
                                       f"the helper rebuilds {len(same)} files, {different} differ and are stored"))
        print(f"{whole} sets rebuilt whole by the module, {part} in part, {outside} stored whole")

    left_out: set[bytes] = set()
    files_left = files_all = 0
    for size, files in sets:
        width, height = map(int, size.split("x"))
        entries = []
        for name, data in files.items():
            if name.lower() in NOT_IN_SETS:
                continue            # made at run time (LIVE_LAYOUTS) or never loaded (UNLOADED_HUD)
            files_all += 1
            if name in made.get(size, ()):
                key = hashlib.sha256(data).digest()
                left_out.add(key)
                files_left += 1
            else:
                key = add(data)
            entries.append((name, key))
        groups.append(((width, height), entries))

    table = add((package / "gui-blend.bin").read_bytes())

    for _, entries in groups:
        for name, _ in entries:
            if not name.isascii() or not name or len(name) > 255 or "/" in name or "\\" in name or ".." in name:
                fail(f"unsafe file name {name!r}")
    # The same inputs make the same pack: compressing takes minutes, so a pack already made from
    # them stands. The record of what it was made from is beside it.
    made_from = hashlib.sha256(repr((sorted(objects), groups, table)).encode()).hexdigest()
    record = args.out.with_suffix(".inputs")
    args.out.parent.mkdir(parents=True, exist_ok=True)
    if args.out.is_file() and record.is_file() and record.read_text() == made_from:
        build = args.out.read_bytes()[8:40].hex()
        print(f"{args.out.name}: the inputs have not changed")
    else:
        record.unlink(missing_ok=True)
        build = write_pack(args.out, groups, objects, table)
        record.write_text(made_from)
    if args.helper:
        print(f"{len(left_out - set(objects))} objects left to the module to make "
              f"({files_left} of the sets' {files_all} files)")
    print(f"{args.out.name}: {len(groups) - 4} sets, {len(groups[0][1])} files of KMRP's, "
          f"{len(groups[1][1])} bundled, {len(groups[2][1])} of the HD icon pack and {len(groups[3][1])} of the fonts' "
          f"sources, {len(objects)} objects, {args.out.stat().st_size} bytes, build {build[:16]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
