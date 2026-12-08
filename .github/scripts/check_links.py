#!/usr/bin/env python3
"""Fail if a Markdown link to a file inside this repository does not resolve.

Only relative links are checked -- external URLs are left alone, because a link
checker that reaches the network turns an unrelated outage into a red build.
Anchors and query strings are stripped before the path is tested.
"""

from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parents[2]
SKIP_DIRS = {".git", "third_party", "build", "dist", "logs", "tmp", "__pycache__"}
LINK = re.compile(r"\[[^\]]*\]\(([^)]+)\)")


def markdown_files() -> list[Path]:
    """The Markdown files git would carry: tracked, and new ones not yet added, but none that
    git ignores. A checkout on CI has only those; walking the disk also read a maintainer's
    git-ignored notes (ignored\\, .git/info/exclude), whose table text such as `vtable[0](1)`
    failed the check on one PC and never on CI (2026-12-08). Without git, every file on disk."""
    try:
        listed = subprocess.run(
            ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", "*.md"],
            cwd=ROOT, capture_output=True, check=True).stdout
    except (OSError, subprocess.CalledProcessError):
        return sorted(ROOT.rglob("*.md"))
    names = {name for name in listed.decode("utf-8").split("\0") if name}
    return sorted(ROOT / name for name in names if (ROOT / name).is_file())


def main() -> int:
    broken: list[str] = []
    checked = 0
    for path in markdown_files():
        if any(part in SKIP_DIRS for part in path.relative_to(ROOT).parts):
            continue
        for target in LINK.findall(path.read_text(encoding="utf-8", errors="replace")):
            target = target.strip()
            if target.startswith(("http://", "https://", "mailto:", "#")):
                continue
            target = unquote(target.split("#", 1)[0].split("?", 1)[0])
            if not target:
                continue
            checked += 1
            if not (path.parent / target).exists():
                broken.append(f"{path.relative_to(ROOT)} -> {target}")
    print(f"checked {checked} relative links")
    for item in broken:
        print(f"  BROKEN  {item}")
    return 1 if broken else 0

if __name__ == "__main__":
    sys.exit(main())
