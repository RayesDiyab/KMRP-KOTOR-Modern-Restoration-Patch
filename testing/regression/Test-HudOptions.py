#!/usr/bin/env python3
"""Compile and run the HUD Size page's rules (K1HudOptionsPolicy.h) and the mouse and keyboard
HUD's placing (K1PcHudLayout.h); check that its table is what tools/build_pc_hud.py writes and
that lbl_mileftbot.tga is drawn from the same HUD (tools/build_menubg_texture.py) and
lbl_mimidbot.tga's shapes are centred on its action slots (tools/fit_action_strip_texture.py).
No game required; needs pykotor (run with plain `python`)."""
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from vcvars import vcvarsall  # noqa: E402



def main():
    subprocess.run([sys.executable, str(ROOT / 'tools/build_pc_hud.py'), '--check'], cwd=ROOT, check=True)
    # The combat queue in the game's order (issue 125): the next action beside the current
    # one, the later ones further left, as the game's own mipc28x6.gui has them (QUEUE0 418,
    # 1 386, 2 368, 3 350). The 3440x1440 HUD had 1 and 3 swapped until 2026-12-06.
    table = (ROOT / 'src/controller-native/K1PcHudLayout.inc').read_text(encoding='utf-8')
    left = {int(m[1]): int(m[2]) for m in re.finditer(r'\{"LBL_QUEUE(\d)", \d+, \w+, \{(\d+),', table)}
    if sorted(left) != [0, 1, 2, 3] or not left[0] > left[1] > left[2] > left[3]:
        raise SystemExit(f'FAIL: the combat queue is not in the game\'s order: {left}')
    print(f'PASS: the combat queue steps left from the current action: {left}')
    # The boxes behind the menu buttons, drawn from the same HUD as the table, so they sit
    # under the buttons as the table places them at every size (build_menubg_texture.py).
    subprocess.run([sys.executable, str(ROOT / 'tools/build_menubg_texture.py'), '--check'],
                   cwd=ROOT / 'tools', check=True)
    # The same for the shapes behind the four action slots (fit_action_strip_texture.py,
    # issue 128): centred on the slots of that HUD.
    subprocess.run([sys.executable, str(ROOT / 'tools/fit_action_strip_texture.py'), '--check'],
                   cwd=ROOT / 'tools', check=True)
    out = ROOT / 'build/hud-options-check'
    out.mkdir(parents=True, exist_ok=True)
    vc = vcvarsall()
    exe = out / 'hud-options.exe'
    args = ['cl', '/nologo', '/O2', '/std:c++17', '/EHsc', '/W4', '/WX',
            str(ROOT / 'testing/regression/hud_options_harness.cpp'),
            '/Fo' + str(out) + '/', '/Fe' + str(exe)]
    cmd = out / 'build.cmd'
    cmd.write_text('@echo off\ncall "' + vc + '" x86 >nul\nif errorlevel 1 exit /b %errorlevel%\n'
                   + subprocess.list2cmdline(args) + '\nexit /b %errorlevel%\n', newline='\r\n')
    subprocess.run(['cmd', '/d', '/c', str(cmd)], cwd=ROOT, check=True)
    subprocess.run([str(exe)], cwd=out, check=True)


if __name__ == '__main__':
    main()
