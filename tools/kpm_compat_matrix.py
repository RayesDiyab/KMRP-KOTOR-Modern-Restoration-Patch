#!/usr/bin/env python3
"""Measure every KOTOR Patch Manager patch for KOTOR 1 on Windows against what KMRP installs.

For docs/kpm-compatibility.md (issue 127). Reads KPM's patch sources (its `Patches` folder,
one folder a patch with `manifest.toml` and `*hooks.toml`), and compares each patch that
supports a Windows KOTOR 1 1.03 executable (CD, GOG or Steam) with:

  KMRP                 every byte KMRP's patch changes or hooks: the engine recipe's runs,
                       the large-address flag and every hook site, the module's own sites
                       among them (tools/check_kpm_overlaps.py, kmrp_footprint)
  Controller           the hooks of "KOTOR 1 Native Controller Mod + Xbox HUD.kpatch"
  High FPS Fixes, K1 Marked Empty Containers, K1 Modern Driver Compatibility
                       the hooks of the three patches KMRP's installer bundles

and prints one Markdown row a patch: which KMRP part it shares bytes with (an overlap:
KPM's own checks catch only two hooks at the SAME address, so an overlap passes install
and fails at run time), which it comes within --near bytes of (a hook next to another in
the same routine may still disagree with it: for a reviewer), and the conflicts either
side declares. It measures bytes, not behaviour: "no shared bytes" is not "tested".

KPM 0.8 runs a patch's hooks for each executable listed in a hooks file's
`[metadata] target_versions`, or every executable of the manifest when the file names
none. Addresses are the same in the CD, GOG and Steam 1.03 executables (KMRP's own hooks
file is tagged with all three).

Usage:
    python tools/kpm_compat_matrix.py <KPM Patches folder> [--kpatches build/kmrp/kpm-patches]
                                      [--near 32] [--json FILE]

Documentation standard: see `docs/documentation-standard.md`.
"""
from __future__ import annotations

import argparse
import json
import sys
import tomllib
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import build_native_kpatch                              # noqa: E402
import check_kpm_overlaps                               # noqa: E402

WINDOWS_K1 = {
    "9C10E0450A6EECA417E036E3CDE7474FED1F0A92AAB018446D156944DEA91435": "GOG",
    "34E6D971C034222A417995D8E1E8FDD9F8781795C9C289BD86C499A439F34C88": "Steam",
    "761F9466F456A83909036BAEBB5C43167D722387BE66E54617BA20A8C49E9886": "CD",
}
INCLUDED = ROOT / "third_party" / "Included"
BUNDLED = {
    "High FPS Fixes": INCLUDED / "HighFpsFixes-1.0.1 by D3M0" / "HighFpsFixes.kpatch",
    "Empty Containers": INCLUDED / "K1MarkedEmptyContainers-1.0.0 by ShaeMyName" / "K1MarkedEmptyContainers.kpatch",
    "Driver Compatibility": INCLUDED / "k1-modern-driver-compatibility-2.0.1 by Synchro" / "k1-modern-driver-compatibility.kpatch",
}
CONTROLLER = "KOTOR 1 Native Controller Mod + Xbox HUD.kpatch"


def windows_builds(manifest: dict) -> list[str]:
    hashes = {str(v).upper() for v in manifest.get("supported_versions", {}).values()}
    return [name for h, name in WINDOWS_K1.items() if h in hashes]


def hooks_of(files: dict[str, bytes], manifest: dict) -> list[tuple[int, int, str]]:
    """[(start, end, type)] of the hooks KPM runs on a Windows KOTOR 1 1.03 executable."""
    spans = []
    builds = {h for h in WINDOWS_K1 if h in {str(v).upper() for v in manifest.get("supported_versions", {}).values()}}
    for name, raw in files.items():
        data = tomllib.loads(raw.decode("utf-8"))
        targets = {t.upper() for t in data.get("metadata", {}).get("target_versions", [])}
        if not (targets & set(WINDOWS_K1) if targets else builds):
            continue
        for hook in data.get("hooks", []):
            start = int(hook["address"])
            length = len(hook.get("original_bytes", [])) or 1
            spans.append((start, start + length, hook.get("type", "detour")))
    return spans


def read_folder(folder: Path):
    manifest = tomllib.loads((folder / "manifest.toml").read_text(encoding="utf-8"))["patch"]
    files = {p.name: p.read_bytes() for p in folder.iterdir() if p.name.lower().endswith("hooks.toml")}
    return manifest, files


def read_kpatch(path: Path):
    with zipfile.ZipFile(path) as z:
        manifest = tomllib.loads(z.read("manifest.toml").decode("utf-8"))["patch"]
        files = {n: z.read(n) for n in z.namelist() if n.lower().endswith("hooks.toml")}
    return manifest, files


def kmrp_parts(kpatches: Path):
    """{part: (ids, declared conflicts, [(start, end, what)])}"""
    parts = {"KMRP": ({"kmrp"}, set(build_native_kpatch.PATCH["conflicts"]), check_kpm_overlaps.kmrp_footprint())}
    for label, path in [("Controller", kpatches / CONTROLLER), *BUNDLED.items()]:
        manifest, files = read_kpatch(path)
        spans = [(s, e, f"{label} hook") for s, e, _ in hooks_of(files, manifest)]
        parts[label] = ({manifest["id"]}, set(manifest.get("conflicts", [])), spans)
    return parts


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("patches", type=Path, help="KPM's Patches folder")
    parser.add_argument("--kpatches", type=Path, default=ROOT / "build" / "kmrp" / "kpm-patches")
    parser.add_argument("--near", type=int, default=32)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()

    parts = kmrp_parts(args.kpatches)
    for label, (ids, _, spans) in parts.items():
        print(f"<!-- {label} ({', '.join(sorted(ids))}): {len(spans)} spans, {sum(e - s for s, e, _ in spans)} bytes -->")
    rows, other = [], []
    for folder in sorted(p for p in args.patches.iterdir() if (p / "manifest.toml").is_file()):
        manifest, files = read_folder(folder)
        builds = windows_builds(manifest)
        if not builds:
            other.append(manifest["id"])
            continue
        hooks = hooks_of(files, manifest)
        overlap, near, declared = {}, {}, []
        for label, (ids, conflicts, spans) in parts.items():
            if manifest["id"] in conflicts or ids & set(manifest.get("conflicts", [])):
                declared.append(label)
            for hs, he, _ in hooks:
                for ks, ke, what in spans:
                    gap = max(ks - he, hs - ke)
                    if gap < 0:
                        overlap.setdefault(label, []).append(f"{hs:#010x} on {what} {ks:#010x}")
                    elif gap < args.near:
                        near.setdefault(label, []).append(f"{hs:#010x} {gap} B from {what} {ks:#010x}")
        rows.append({
            "folder": folder.name, "id": manifest["id"], "name": manifest.get("name", ""),
            "version": manifest.get("version", ""), "builds": builds, "hooks": len(hooks),
            "requires": manifest.get("requires", []), "declared": declared,
            "overlap": overlap, "near": near,
        })

    print("| Patch | id | Version | Builds | Hooks | Shares bytes with | Within %d bytes of | Declared conflict with |" % args.near)
    print("| --- | --- | --- | --- | --- | --- | --- | --- |")
    for r in rows:
        shares = "; ".join(f"{k} ({len(v)})" for k, v in r["overlap"].items()) or "none"
        close = "; ".join(f"{k} ({len(v)})" for k, v in r["near"].items()) or "none"
        print(f"| {r['name'] or r['folder']} | `{r['id']}` | {r['version']} | {', '.join(r['builds'])} | {r['hooks']} "
              f"| {shares} | {close} | {', '.join(r['declared']) or 'none'} |")
    print(f"\nNot for KOTOR 1 on Windows ({len(other)}): " + ", ".join(f"`{i}`" for i in other))
    undeclared = [r["id"] for r in rows if set(r["overlap"]) - set(r["declared"])]
    print(f"\nOverlaps no side declares: {', '.join(undeclared) or 'none'}")
    if args.json:
        args.json.write_text(json.dumps(rows, indent=1), encoding="utf-8")
    return 1 if undeclared else 0


if __name__ == "__main__":
    raise SystemExit(main())
