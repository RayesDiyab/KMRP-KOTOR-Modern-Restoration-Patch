#!/usr/bin/env python3
"""Checks on the standalone controller patch, dist/controller/KOTOR 1 Native Controller Mod + Xbox HUD.kpatch.

What it proves, from the built files and the sources (it starts no game):

  1. The package is what tools/build_controller_kpatch.py would write from the
     sources: its hooks, its manifest, its licences, and a module that exports every
     callback a hook names.
  2. It is a controller patch and nothing else: no hook of KMRP's core (the engine
     recipe's sites, the keyboard navigation, the memory and movie fixes), no static
     hook; it requires nothing and does not conflict with KMRP's own patch.
  3. No hook of it overlaps a hook of KMRP's own patch at a different address span:
     every site it holds, KMRP holds identically or not at all.
  4. The file bank holds exactly the layout files the controller changes and the
     art, in all four controller families, and nothing a controller does not need.
  5. Badge shape: for every badged button of the game's own layouts, the badge
     texture maps to a round badge in the area that button's border really fills,
     normal and focused, and a focused-state texture exists exactly where the two
     borders fill different areas (docs/controller-standalone.md, section 3).
  6. The Xbox-style HUD: the table the module lays the live HUD out from
     (K1XboxHudLayout.inc) is what tools/build_xbox_hud.py writes; every piece is a
     control of the game's own HUD layouts, of the class the table says; and on
     screens of several sizes and shapes, the game's own and others, the six places
     are one row at one pitch, the groups do not run into each other and every
     piece is on the screen. No layout file of the HUD's is in the bank for it.

Needs the built package (src/controller-native/build_controller_standalone.cmd and
tools/build_controller_kpatch.py) and build-inputs/vanilla-gui.

Documentation standard: see `docs/documentation-standard.md`.
"""
from __future__ import annotations

import logging
import re
import struct
import sys
import tomllib
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
logging.disable(logging.DEBUG)

from pykotor.resource.formats.gff import read_gff          # noqa: E402

import build_controller_assets as assets                    # noqa: E402
import build_controller_kpatch as package                   # noqa: E402
import build_controller_prompt_textures as prompts          # noqa: E402
import build_native_kpatch as kmrp                          # noqa: E402
import build_xbox_hud as xbox_hud                           # noqa: E402
import build_xbox_hud_art                                   # noqa: E402
import kmrp_controller                                      # noqa: E402

PACKAGE = ROOT / "dist/controller" / package.NAME
FILES = ROOT / "build/controller-standalone/files"
FAMILIES = "psnd"
failures = []


def check(condition: bool, text: str) -> None:
    print(("ok    " if condition else "FAIL  ") + text)
    if not condition:
        failures.append(text)


def alpha_box(tga: bytes):
    """Bounding box of the non-transparent pixels of a bottom-up 32-bit TGA, in
    texture pixels from the top left: (left, top, width, height), or None."""
    width, height = struct.unpack_from("<HH", tga, 12)
    pixels = tga[18:18 + width * height * 4]
    xs, ys = [], []
    for y in range(height):
        row = pixels[y * width * 4:(y + 1) * width * 4]
        hit = [x for x in range(width) if row[x * 4 + 3] > 96]
        if hit:
            xs += (hit[0], hit[-1])
            ys.append(height - 1 - y)
    if not xs:
        return None
    return min(xs), min(ys), max(xs) - min(xs) + 1, max(ys) - min(ys) + 1


def gff_fields(value, path=""):
    """A layout's every field as {path: value}, list items by index."""
    from pykotor.resource.formats.gff import GFFList, GFFStruct
    if isinstance(value, GFFStruct):
        out = {f"{path}#id": value.struct_id}
        for label, _kind, field in value:
            out.update(gff_fields(field, f"{path}.{label}"))
        return out
    if isinstance(value, GFFList):
        out = {f"{path}#len": len(value)}
        for i, item in enumerate(value):
            out.update(gff_fields(item, f"{path}[{i}]"))
        return out
    return {path: value}


def check_run_time_cues(cued: list, made: Path) -> None:
    """The module's KmrpControllerCues (macos/tools/kmrp-guiadapt.c) on the game's own layouts
    gives the files the build's steps make, field for field: the same screens, and a file
    that already has its cues is left alone."""
    import subprocess
    import tempfile
    sys.path.insert(0, str(ROOT / "testing/regression"))
    import native_helpers
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        helper = next(iter(native_helpers.build(ROOT / "macos/tools/kmrp-guiadapt.c", tmp, "kmrp-guiadapt").values()))
        listed = subprocess.run([str(helper), "cuescreens"], capture_output=True, text=True).stdout.split()
        check(sorted(listed) == cued, f"the module cues the same {len(listed)} screens the build does")
        donor = native_helpers.arg(FILES / "kmrplayout.gui")
        wrong, again = [], []
        for name in cued:
            out = tmp / name
            subprocess.run([str(helper), "cues", native_helpers.arg(assets.VANILLA_GUI / name), name,
                            native_helpers.arg(out), "-", donor], capture_output=True)
            if not out.exists():
                wrong.append(f"{name}: not written")
                continue
            ours, theirs = gff_fields(read_gff(out).root), gff_fields(read_gff(made / name).root)
            for key in sorted(ours.keys() | theirs.keys()):
                a, b = ours.get(key), theirs.get(key)
                if a == b:
                    continue
                # The travelling A's label has no text to colour: its TEXT.COLOR is
                # kmrplayout.gui's LBL_TITLE's, 0.98, where the build's clone has 250/255,
                # as Test-LiveLayout.py allows for the same label.
                if key.endswith(".TEXT.COLOR") and a is not None and b is not None and all(
                        abs(getattr(a, c) - getattr(b, c)) < 1 / 255 for c in "xyz"):
                    continue
                wrong.append(f"{name} {key}: {a} != {b}")
            twice = tmp / ("again-" + name)
            subprocess.run([str(helper), "cues", native_helpers.arg(out), name, native_helpers.arg(twice), "-", donor],
                           capture_output=True)
            if twice.exists():
                again.append(name)
        check(not wrong, f"the module's cues on the game's {len(cued)} screens are the build's, field for field"
              + ("" if not wrong else f": {wrong[:4]}"))
        check(not again, "a screen that has its cues is given none again" + ("" if not again else f": {again}"))


def main() -> int:
    # 1. The package against its sources.
    result = package.validate(PACKAGE)
    check(result["hooks"] == len(package.hooks()) == 40, f"the package carries {result['hooks']} hooks, all from the sources")
    with zipfile.ZipFile(PACKAGE) as z:
        manifest = tomllib.loads(z.read("manifest.toml").decode())["patch"]
        packed = tomllib.loads(z.read(package.HOOKS).decode())["hooks"]

    # 2. A controller patch and nothing else.
    mine = {h["address"]: h for h in package.hooks()}
    # By what a hook does, not where: the core's two frame stand-ins sit at the
    # controller's frame sites, and this patch holds those sites with the
    # controller's own frames.
    core = [h for h in kmrp_controller.installable_hooks() if kmrp_controller.install_of(h) != "controller"]
    core_functions = {h["function"] for h in core if "function" in h}
    core_bytes = {h["address"] for h in core if "function" not in h}
    check(not (core_functions & package.functions()) and not (core_bytes & set(mine)),
          f"none of the {len(core)} core hooks (keyboard, memory, popups, movies) is in it")
    engine = kmrp._table()      # its resource hook included: this patch has a site of its own for that
    check(not any(h["address"] in mine for h in engine),
          f"none of the {len(engine)} resolution and layout hooks of KMRP's module is in it")
    check(all(h.get("type", "detour") == "detour" for h in packed), "every hook is a detour: nothing is written to the file on disk")
    check("kmrp" not in manifest["conflicts"] and not manifest["requires"], "it requires nothing, and does not conflict with KMRP")
    check(not kmrp.PATCH["requires"] and package.ID not in kmrp.PATCH["conflicts"],
          "KMRP's own patch neither requires it nor conflicts with it: each works without the other")
    shared = sorted(a for a in mine if any(h["address"] < a + len(mine[a]["original_bytes"])
                                           and a < h["address"] + len(h["original_bytes"]) for h in kmrp.all_hooks()))
    check(not shared, "no site of it overlaps a site of KMRP's patch: the two install together"
          + ("" if not shared else f": {[hex(a) for a in shared]}"))

    # 3. Its sites against KMRP's.
    # KMRP's controller hooks, as its sources define them. Its patch no longer
    # installs them (the controller is this patch, since 2026-10-05); they are what
    # this patch's sites are held against.
    theirs = {h["address"]: kmrp_controller.as_installed(h) for h in kmrp_controller.kpm_patch_hooks("kmrp-controller")}
    theirs.update({h["address"]: kmrp_controller.as_installed(h) for h in kmrp_controller.installable_hooks()
                   if h.get("function") in ("NativeGuiFrameK1", "NativeMovieFrameK1")})
    stand_ins = set()
    # the Xbox-style HUD's five (two more since 2026-10-09, on the pause box's own
    # layout, and the row's lists since 2026-10-18, which replaced Stealth's own of
    # 2026-10-13, and the target menu's use routine's two since 2026-12-06),
    # which KMRP's patch does not have, and the two that
    # stand in for KMRP's hook at StopLoadFromLayout's entry, left to other patches
    own = {package.XBOX_HUD_HOOK["address"], package.XBOX_HUD_BARS_HOOK["address"],
           package.XBOX_HUD_PAUSE_HOOK["address"], package.XBOX_HUD_PAUSE_DONE_HOOK["address"],
           package.XBOX_HUD_LISTS_HOOK["address"],
           package.XBOX_HUD_TARGET_USE_HOOK["address"], package.XBOX_HUD_TARGET_USED_HOOK["address"],
           package.MINIGAME_AXIS_HOOK["address"],
           package.PANEL_LOADED_HOOK["address"], package.PANEL_DESTROYED_HOOK["address"],
           package.RESOURCE_OWN_HOOK["address"]}
    check(package.PANEL_SITE not in mine and package.PANEL_SITE in theirs,
          "StopLoadFromLayout's entry, which KMRP's patch hooks, is left free for another patch")
    same = [a for a in mine if a in theirs and a not in stand_ins
            and kmrp_controller.normalised(mine[a]) == kmrp_controller.normalised(theirs[a])]
    check(len(same) == len(mine) - len(stand_ins) - len(own) and stand_ins <= set(theirs) and not (own & set(theirs)),
          f"{len(same)} sites are KMRP's own hooks unchanged, {len(stand_ins)} are the frame sites KMRP holds, "
          f"and {len(own)} are this patch's own (the Xbox-style HUD's seven, the minigames' one, the two panel sites and the resource site), "
          "which KMRP's patch leaves alone")

    # 4. The file bank.
    names = sorted(p.name for p in FILES.iterdir())
    # The badges and the pictures made from one glyph, made by the build but drawn by the
    # module at the size they are shown, and so not in the patch (since 2026-10-27).
    MADE = FILES.parent / "made"
    made_names = sorted(p.name for p in MADE.iterdir()) if MADE.is_dir() else []
    check(made_names and not set(made_names) & set(names),
          f"the {len(made_names)} badges and one-glyph pictures the module draws are not carried")
    guis = [n for n in names if n.endswith(".gui")]
    # The cued screens are made at run time from the file the game would load (Controller
    # Live Adaptive Layout, 2026-10-30): the patch carries only its own screen.
    check(guis == ["kmrplayout.gui"], f"{len(guis)} layout file carried: the Controller Layout screen alone")
    cued = assets.cued_screens()
    expected = sorted(list(assets.R3_CUE_SCREENS) + [assets.TAB_CUE_SCREEN, "optgameplay.gui", "confirm.gui",
                                                      "dialog.gui"]
                      + [p.name.lower() for p in assets.VANILLA_GUI.glob("mipc*.gui")])
    check(cued == expected and all((MADE / n).exists() for n in cued),
          f"the {len(cued)} cued screens are made for the tests, not carried")
    check_run_time_cues(cued, MADE)
    # Nothing prebuilt (phase 5, 2026-10-28): every picture the patch shows is drawn by its
    # module at the size it is shown, so it carries no texture and no texture's TXI. The
    # pictures are still made, into build/controller-standalone/made, for the tests and for
    # the fallback build_controller_assets.py --carry-drawn keeps in the repository.
    textures = [n for n in names if n.lower().endswith((".tga", ".tpc", ".dds", ".txi"))]
    check(not textures, "no texture carried: every picture is drawn by the module"
          + (f" (carried: {textures[:6]})" if textures else ""))
    # The Xbox HUD's frames are drawn by the module at the size each is shown since
    # 2026-10-28 (phase 4): none is carried, each is made, with its clamp setting, for the
    # tests and the fallback (build_controller_assets.py --carry-drawn).
    hud_art = sorted(n for n in names if n.startswith(build_xbox_hud_art.PREFIX))
    hud_made = sorted(n for n in made_names if n.startswith(build_xbox_hud_art.PREFIX))
    check(not hud_art and hud_made == sorted(f"{v}.{kind}" for v in build_xbox_hud_art.NAMES.values()
                                              for kind in ("tga", "txi")),
          f"{len(build_xbox_hud_art.NAMES)} Xbox HUD frames drawn by the module, none carried, each made with its clamp setting")
    check(all(n.endswith((".gui", ".tga")) or n in hud_art or n == assets.GLYPH_BANK_NAME for n in names),
          "nothing but layout files, textures and the glyphs' outlines")
    # Every glyph the table names, in every family, is in the outlines the module draws
    # the badges from at the size they are shown (issue 68): one missing would silently
    # fall back to the stretched texture.
    import struct as _struct
    bank = (FILES / assets.GLYPH_BANK_NAME).read_bytes()
    bank_names, at = set(), 8
    for _ in range(_struct.unpack_from("<I", bank, 4)[0] if bank[:4] == b"KGLY" else 0):
        length = _struct.unpack_from("<H", bank, at)[0]
        bank_names.add(bank[at + 2:at + 2 + length].decode("ascii"))
        at += 2 + length
        width, height, items = _struct.unpack_from("<III", bank, at)
        at += 12
        for _ in range(items):
            kind = bank[at + 1]
            at += 2 + (4 if kind == 0 else 8 * (3 if kind == 1 else 6))
            if kind:
                at += 4 + 8 * _struct.unpack_from("<I", bank, at)[0]
            for _ in range(_struct.unpack_from("<I", bank, (at := at + 4) - 4)[0]):
                at += 4 + 8 * _struct.unpack_from("<I", bank, at)[0]
    named = set(re.findall(r'\{"\w+", \d+, \d+, \d+, \d+, "(\w+)"',
                           assets.BADGE_SHAPES.read_text(encoding="utf-8")))
    lacking = sorted(f"{letter}/{glyph}" for glyph in named for letter in prompts.FAMILY_LETTERS.values()
                     if f"{letter}/{glyph}" not in bank_names)
    # Then what each of the other pictures shows (scenes_for): every picture made from a glyph
    # (the cues, the Controller Layout's glyphs) is there, each glyph it names in the
    # outlines, and the file read to its end.
    scenes, scene_glyphs = set(), set()
    if bank[at:at + 4] == b"SCEN":
        count = _struct.unpack_from("<I", bank, at + 4)[0]
        at += 8
        for _ in range(count):
            length = _struct.unpack_from("<H", bank, at)[0]
            scenes.add(bank[at + 2:at + 2 + length].decode("ascii"))
            at += 2 + length
            parts = _struct.unpack_from("<IIIII", bank, at)[2]
            at += 20
            for _ in range(parts):
                length = _struct.unpack_from("<H", bank, at)[0]
                scene_glyphs.add(bank[at + 2:at + 2 + length].decode("ascii"))
                at += 2 + length + 16
    # Every drawn picture that is not a badge: each must have its scene.
    badge_names = set()
    for target in prompts.PROMPT_TARGETS:
        for family in prompts.GLYPH_FAMILIES:
            resref = prompts.family_resref(target.resref, family)
            badge_names |= {resref, prompts.focus_resref(resref)}
    made = {n[:-4] for n in made_names if n.endswith(".tga")
            and n[:-4] not in badge_names and n[:-4].rstrip("0123456789") not in badge_names}
    lacking += sorted(scene_glyphs - bank_names)
    missing_scenes = sorted(made - scenes)
    check(at == len(bank) and named and not lacking and not missing_scenes,
          f"{assets.GLYPH_BANK_NAME} holds the outlines of all {len(named)} glyphs the badge table names, "
          f"in all {len(prompts.FAMILY_LETTERS)} families, and the {len(scenes)} pictures made from glyphs, "
          "each glyph they name with them" + (f": lacks {lacking[:6]}" if lacking else "")
          + (f": no picture for {missing_scenes[:6]}" if missing_scenes else ""))
    check(not any("font" in n or n.startswith(("fnt_", "kmxf")) for n in names), "no font: the game's own text is untouched")
    targets = prompts.PROMPT_TARGETS
    missing = [prompts.family_resref(t.resref, family) for t in targets for family in prompts.GLYPH_FAMILIES
               if prompts.family_resref(t.resref, family) + ".tga" not in made_names]
    check(not missing, f"all {len(targets)} badges in all {len(prompts.GLYPH_FAMILIES)} families")

    check(all((MADE / (prompts.family_resref("kmrpp_swoop", family) + ".tga")).read_bytes()
              == assets.build_swoop_prompt_tga(family) for family in prompts.GLYPH_FAMILIES),
          "the swoop shift cue shows all four confirm glyphs in Plane14's UV window (drawn by the module, made for the tests)")

    # 5. Badge shape, from the layouts the game loads and the textures in the bank.
    worst = 0.0
    wrong_focus = []
    measured = 0
    loaded = {}
    for target in targets:
        source = "mainmenu8x6.gui" if target.gui == "mainmenu.gui" else target.gui
        path = next((d / source for d in (FILES, MADE) if (d / source).exists()), assets.VANILLA_GUI / source)
        # the badges' textures are made, not carried (MADE)
        controls = loaded.setdefault(source, {c.get_string("TAG"): c for c in read_gff(path).root.get_list("CONTROLS")})
        control = controls[target.tag]
        extent = control.get_struct("EXTENT")
        width, height = extent.get_int32("WIDTH"), extent.get_int32("HEIGHT")
        normal = prompts.fill_inset(control.get_struct("BORDER"))
        focused = prompts.fill_inset(control.get_struct("HILIGHT")) if control.exists("HILIGHT") else normal
        resref = prompts.family_resref(target.resref, "xbox")
        has_focus = (MADE / (prompts.focus_resref(resref) + ".tga")).exists()
        if has_focus != (normal != focused):
            wrong_focus.append(target.resref)
        for name, inset in ((resref, normal), (prompts.focus_resref(resref) if has_focus else None, focused)):
            if name is None or target.glyph not in "ABXY" or target.backing:
                continue
            box = alpha_box((MADE / (name + ".tga")).read_bytes())
            area_w, area_h = width - 2 * inset, height - 2 * inset
            if box is None:
                if area_h >= prompts.MIN_BADGE_AREA:
                    wrong_focus.append(name + " is empty")
                continue
            drawn_w = box[2] * area_w / prompts.TEXTURE_WIDTH
            drawn_h = box[3] * area_h / prompts.TEXTURE_HEIGHT
            worst = max(worst, abs(drawn_w / drawn_h - 1.0))
            if box[1] == 0 or box[1] + box[3] >= prompts.TEXTURE_HEIGHT:
                wrong_focus.append(name + " touches the texture's edge")
            measured += 1
    check(not wrong_focus, "a focused-state texture exactly where the two borders fill different areas, none empty or cut"
          + ("" if not wrong_focus else f": {wrong_focus[:6]}"))
    check(measured > 150 and worst <= 0.08,
          f"{measured} face-button badges map to round ones in their fill area (worst {worst * 100:.1f}% off square)")

    # The shapes the badges were made for, which the module keeps them to.
    shapes = assets.BADGE_SHAPES.read_text(encoding="utf-8").replace(chr(13) + chr(10), chr(10)) if assets.BADGE_SHAPES.exists() else ""
    check(shapes == assets.badge_shapes() and shapes.count("{") > 100,
          f"{assets.BADGE_SHAPES.name} is what tools/build_controller_assets.py --badge-shapes writes "
          f"({shapes.count('{') - 1} badges)")

    # And the table by itself: the module sizes a badge by the area the table gives,
    # so a row that names another area than its texture was made for draws the badge
    # out of shape, whatever the texture. (Until 2026-10-09 the main menu's rows were
    # read from mainmenu.gui, not the file the game loads: Quit was given 206x23 for a
    # texture made for 235x24 and its A was drawn 39 wide and 43 tall.)
    table_worst, table_measured, table_wrong = 0.0, 0, []
    faces = {t.resref for t in targets if t.glyph in "ABXY" and not t.backing}
    for name, made_w, made_h in re.findall(r'\{"(\w+)", (\d+), (\d+), \d+, \d+', shapes):
        art = MADE / (name + ".tga")
        if name not in faces or not art.exists():
            continue
        box = alpha_box(art.read_bytes())
        if box is None:
            continue
        off = abs((box[2] * int(made_w) / prompts.TEXTURE_WIDTH) / (box[3] * int(made_h) / prompts.TEXTURE_HEIGHT) - 1.0)
        table_worst = max(table_worst, off)
        table_measured += 1
        # 4%: three textures measure 3.3% off by this file's box, in the fill-area check
        # above as here; Quit's row was 8% off.
        if off > 0.04:
            table_wrong.append(name)
    check(table_measured > 100 and not table_wrong,
          f"{table_measured} face-button badges are round in the area the table names for them "
          f"(worst {table_worst * 100:.1f}% off square)" + ("" if not table_wrong else f": {table_wrong[:6]}"))

    # The tab strip's two cues are the drawn arrows, for every family.
    import build_tab_arrows
    wrong = [f"{family}/{fill}" for family in prompts.GLYPH_FAMILIES for index, (_, fill, _) in enumerate(assets.TAB_CUES)
             if (MADE / (prompts.family_resref(fill, family) + ".tga")).read_bytes()
             != build_tab_arrows.arrow_tga(family, index == 1)]
    check(not wrong, "LT and RT beside the tab strip are tools/build_tab_arrows.py's arrows, in all 4 families"
          + ("" if not wrong else f": {wrong}"))

    # 6. The Xbox-style HUD's table.
    table = xbox_hud.TABLE.read_text(encoding="utf-8").replace("\r\n", "\n") if xbox_hud.TABLE.exists() else ""
    check(table == xbox_hud.table(), f"{xbox_hud.TABLE.name} is what tools/build_xbox_hud.py writes")
    pieces = xbox_hud.pieces()
    by_tag = {piece["tag"]: piece for piece in pieces}
    problems = []
    for hud in sorted(MADE.glob("mipc2*.gui")):
        kinds = {c.get_string("TAG"): c.get_int32("CONTROLTYPE") for c in read_gff(hud).root.get_list("CONTROLS")}
        problems += [f"{hud.name}: {p['tag']}" for p in pieces if kinds.get(p["tag"]) != p["kind"]]
        order = [c.get_string("TAG") for c in read_gff(hud).root.get_list("CONTROLS")]
        if not order.index("LBL_MOULDING1") < order.index("LBL_ACTIONDESC") < order.index("LBL_MOULDING3"):
            problems.append(f"{hud.name}: the action box would be drawn over its description")
    offsets = [piece["offset"] for piece in pieces]
    check(not problems and len(set(offsets)) == len(offsets),
          f"{len(pieces)} pieces, each a control of the game's four HUD layouts, of the class the table says"
          + ("" if not problems else f": {problems[:4]}"))

    problems = []
    screens = [(800, 600), (1024, 768), (1280, 960), (1600, 1200), (1280, 1024), (1280, 720), (1920, 1080),
               (2560, 1080), (3440, 1440), (3840, 2160)]
    for width, height in screens:
        at = {tag: xbox_hud.rectangle(piece, width, height) for tag, piece in by_tag.items()}
        frames = [at[f"BTN_TARGET{i}"] for i in range(3)] + [at[f"BTN_ACTION{i}"] for i in range(4)]
        row = [frames[i] for i in (3, 1, 2, 4, 5)]        # the second to sixth places, left to right
        pitches = {b[0] - a[0] for a, b in zip(row, row[1:])}
        name = f"{width}x{height}"
        if len(pitches) != 1 or min(pitches) <= 0 or len({(f[1], f[2], f[3]) for f in frames}) != 1:
            problems.append(f"{name}: the six places are not one row at one pitch")
        if frames[6] != frames[2] or frames[0] != frames[3]:
            problems.append(f"{name}: the mines' and skills' slots are not on the places they share")
        if row[0][0] - min(pitches) < 0:
            problems.append(f"{name}: no room for the first place")
        box, queue, party = at["LBL_MOULDING1"], at["LBL_COMBATBG1"], at["PB_VIT1"]
        if not box[0] + box[2] <= queue[0] or not queue[0] + queue[2] <= party[0]:
            problems.append(f"{name}: the action box, the queue and the party run into each other")
        if not at["LBL_NAMEBG"][0] + at["LBL_NAMEBG"][2] <= at["LBL_MAPBORDER"][0]:
            problems.append(f"{name}: the target's bar reaches the minimap")
        for tag, piece in by_tag.items():
            if at[tag] is None or piece["side"] == xbox_hud.RELATIVE:
                continue          # parked, or placed from its portrait's corner
            left, top, w, h = at[tag]
            if not (0 <= left and 0 <= top and left + w <= width and top + h <= height):
                problems.append(f"{name}: {tag} at {left},{top} {w}x{h} is partly off the screen")
    check(not problems,
          f"the Xbox-style HUD laid out for {len(screens)} screens from 800x600 to 3840x2160, 5:4 to 21:9: "
          "six places in a row, nothing overlapping, all on screen" + ("" if not problems else f": {problems[:4]}"))

    print()
    print(f"{PACKAGE.name}: {result['bytes']} bytes, SHA-256 {result['sha256']}")
    if failures:
        print(f"{len(failures)} check(s) failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
