#!/usr/bin/env python3
"""The load screen's text stays where it is first drawn: measured on the running game.

Issue 130: the hint and "Loading" moved a few pixels while the load screen was up (measured
2026-12-07 at 3440x1440: the hint down 6 px and "Loading" down 3 px, 3.1 s after they were first
drawn). KMRP puts a caption on the middle of the art behind it (ArtCaptions, K1TextLayout.cpp),
and looked at that art again only in a GUI frame; the load screen is placed on its .gui's picture,
the game then shows the area's own, and the whole load is one frame, so the captions stood on the
first picture's bars until the load ended. Since then a caption looks at its art at each draw.

Each trial boots the game (Session.boot: the movies skipped with the pad), opens Load Game, loads
the newest save, and reads every caption string's top (+0x08), height (+0x10) and text (+0x14) on
the load screen's panel every few milliseconds, from the moment the panel exists until it is gone.
A place may change within `--settle` ms of the panel appearing or a caption's text being set (the
hint's text is set just before the screen's first draw, and its letters' place follows the
letters); any other change is the defect. On 2026-12-07 a recording of the fixed build showed
the caption area unchanged but for the progress bar from the screen's first frame to its last.

Needs the virtual pad, a save in the test game, the game in the foreground and nobody at the PC:
it starts the game full screen.

    python testing/controller/trial_load_screen_text.py --repeat 2

Writes `build/verify/load-screen-text.json`. Documentation standard:
`docs/documentation-standard.md`.
"""
from __future__ import annotations

import argparse
import ctypes
import json
import struct
import threading
import time

from live_harness import VERIFY, wait_for
from live_session import Session

kernel32 = ctypes.windll.kernel32
LOAD_SCREEN_PANEL = 0x00752DC0   # CSWGuiLoadScreen
LABEL = 0x0073E5B8               # CSWGuiLabel; its text at +0xD0, the string pointer 0x14 into it


def i32(game, address: int):
    raw = game.read(address, 4)
    return struct.unpack("<i", raw)[0] if raw and len(raw) == 4 else None


def captions(game, panel: int) -> list[tuple[int, int]]:
    array = game.u32(panel + 0x20) or 0
    count = i32(game, panel + 0x24) or 0
    found = []
    for i in range(min(max(count, 0), 32)):
        control = game.u32(array + 4 * i) if array else None
        if control and game.u32(control) == LABEL:
            string = game.u32(control + 0xD0 + 0x14)
            if string:
                found.append((i, string))
    return found


def trial(settle_ms: int) -> dict:
    session = Session()
    try:
        game = session.game
        session.boot()
        game.press("dpad down 0.1", "wait 0.5", "tap A 0.1")
        if not wait_for(lambda: game.top() == "save-load", 10):
            return {"error": f"Load Game did not open: {game.panel_names()}"}
        time.sleep(1.5)
        threading.Thread(target=lambda: game.press("tap A 0.1"), daemon=True).start()
        pressed = kernel32.GetTickCount()
        panel, labels, seen, history, last = 0, [], None, [], None
        texts, text_set, moves = {}, [0], []
        deadline = time.time() + 60
        while time.time() < deadline:
            if not panel:
                for p in game.panels():
                    if game.u32(p) == LOAD_SCREEN_PANEL:
                        panel, labels, seen = p, captions(game, p), kernel32.GetTickCount()
                        break
            elif game.u32(panel) != LOAD_SCREEN_PANEL:
                break
            if panel:
                now = kernel32.GetTickCount() - seen
                for i, s in labels:
                    text = game.u32(s + 0x14)
                    if texts.get(i, text) != text:
                        text_set.append(now)
                    texts[i] = text
                row = [(i, i32(game, s + 0x08), i32(game, s + 0x10)) for i, s in labels]
                if row != last:
                    history.append([now, row])
                    if last is not None:
                        moves.append([now, row])
                    last = row
            time.sleep(0.002)
        if not panel:
            return {"error": "the load screen was not seen", "pressed_tick": pressed}
        # The text and the place it gives are written a moment apart and read a moment apart, so a
        # move on either side of a text being set, within `settle_ms`, is the panel being set up.
        late = [move for move in moves if all(abs(move[0] - t) > settle_ms for t in text_set)]
        return {"captions": [i for i, _ in labels], "shown_after_press_ms": seen - pressed,
                "text_set_ms": text_set, "history": history, "moved_after_settling": late}
    finally:
        session.close()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--settle", type=int, default=200, help="ms after the panel appears in which values may settle")
    parser.add_argument("--repeat", type=int, default=1)
    args = parser.parse_args()
    results, failed = [], 0
    for number in range(args.repeat):
        result = trial(args.settle)
        bad = "error" in result or bool(result["moved_after_settling"])
        failed += bad
        result["passed"] = not bad
        results.append(result)
        print(f"trial {number + 1}: {'passed' if not bad else 'FAILED'} {json.dumps(result)}", flush=True)
    VERIFY.mkdir(parents=True, exist_ok=True)
    (VERIFY / "load-screen-text.json").write_text(json.dumps(results, indent=2))
    print(f"{args.repeat - failed} of {args.repeat} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
