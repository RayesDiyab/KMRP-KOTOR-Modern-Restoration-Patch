#!/usr/bin/env python3
"""The mouse is taken at once at the main menu after start-up: measured on the running game.

Issue 132: with a pad connected, the game started on the pad's badges, and a mouse moved as the
main menu came up was not taken for a second and more. The mouse filter (MouseIsBeingUsedK1,
K1XboxControls.cpp) passes over every move for 1.5 s after the screen's size changes, and took
the first size it saw for a change: the first move the game reported, during the movies or as
the main menu opened. Measured 2026-12-07 at 3440x1440 with debug logs off, the mouse moved as
the menu came up: 441 ms after the movies were skipped with the pad and 593 ms after a click;
fixed, 31 to 42 ms.

Each trial starts the game, skips the intro movies with the pad (a press or a click during the
movies leaves the pad's badges up, so either is how a player meets this), waits `--idle` seconds
at the main menu (none by default) and moves the mouse 200 times by 6 px, 16 ms apart. A trial
fails when the change comes later than `--limit` ms after the first move, or when the game
changes to the mouse before the mouse moved (`--idle` with `--no-mouse` checks that alone). With
the movies left to play the menu's first frames are slow (about 0.7 s, the game drawing nothing
at all), which is why the movies are skipped here.

Needs `debug-logs=2` under `[Patch Options]` in the game's `configs\\kmrp-controller.ini` (the
change is read from `KMRP\\logs\\kmrp-controller-events.log`), the virtual pad, the game in the
foreground and nobody at the PC: it starts the game full screen and moves the real pointer.

    python testing/controller/trial_menu_mouse.py --repeat 3

Writes `build/verify/menu-mouse.json`. Documentation standard: `docs/documentation-standard.md`.
"""
from __future__ import annotations

import argparse
import ctypes
import json
import time
from pathlib import Path

from live_harness import VERIFY, Game, Pad, game_folder, wait_for

user32 = ctypes.windll.user32
kernel32 = ctypes.windll.kernel32
SWITCH = "the game goes to keyboard and mouse"


def events(folder: Path) -> list[str]:
    try:
        return (folder / "KMRP" / "logs" / "kmrp-controller-events.log").read_text(errors="replace").splitlines()
    except OSError:
        return []


def trial(game: Game, idle: float, move: bool) -> dict:
    (game.folder / "KMRP" / "logs" / "kmrp-controller-events.log").unlink(missing_ok=True)
    game.start()
    try:
        # Each movie skipped with the pad half a second after it starts; the same player object
        # can serve the next movie, so it is looked at afresh after each press.
        skips, seen, since = 0, 0, None
        deadline = time.time() + 120
        while time.time() < deadline and game.top() != "main-menu":
            player = game.movie_player()
            if player and player != seen:
                seen, since = player, time.time()
            if since and skips < 6 and time.time() - since > 0.5:
                game.press("tap A 0.08")
                skips, seen, since = skips + 1, 0, None
                time.sleep(1.0)
            time.sleep(0.02)
        if not wait_for(lambda: game.top() == "main-menu", 5):
            return {"error": f"no main menu: {game.panel_names()}", "skips": skips}
        menu = kernel32.GetTickCount()
        time.sleep(idle)
        first = None
        if move:
            if not game.bring_forward():
                return {"error": "the game is not in front; nothing sent", "skips": skips}
            first = kernel32.GetTickCount()
            for _ in range(200):
                if not game.in_front():
                    return {"error": "the game left the foreground while the mouse moved", "skips": skips}
                user32.mouse_event(0x0001, 6, 0, 0, 0)
                time.sleep(0.016)
        time.sleep(1.0)
        switches = [int(line.split()[0]) for line in events(game.folder) if SWITCH in line]
        early = [t for t in switches if first is None or t < first]
        later = [t for t in switches if first is not None and t >= first]
        return {"skips": skips, "idle": idle, "menu_tick": menu, "first_move_tick": first,
                "switch_after_menu_ms": [t - menu for t in switches],
                "switch_after_move_ms": later[0] - first if later else None,
                "switched_before_the_mouse_moved": bool(early)}
    finally:
        game.stop()
        Pad.send("reset")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--idle", type=float, default=0.0, help="seconds at the main menu before the mouse moves")
    parser.add_argument("--limit", type=int, default=150, help="most ms from the first move to the change")
    parser.add_argument("--no-mouse", action="store_true", help="only check that nothing changes by itself")
    parser.add_argument("--repeat", type=int, default=1)
    args = parser.parse_args()
    game = Game(game_folder())
    results, failed = [], 0
    for number in range(args.repeat):
        result = trial(game, args.idle, not args.no_mouse)
        bad = ("error" in result or result["switched_before_the_mouse_moved"] or
               (not args.no_mouse and (result["switch_after_move_ms"] is None or
                                       result["switch_after_move_ms"] > args.limit)))
        failed += bad
        result["passed"] = not bad
        results.append(result)
        print(f"trial {number + 1}: {'passed' if not bad else 'FAILED'} {json.dumps(result)}", flush=True)
    VERIFY.mkdir(parents=True, exist_ok=True)
    (VERIFY / "menu-mouse.json").write_text(json.dumps(results, indent=2))
    print(f"{args.repeat - failed} of {args.repeat} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
