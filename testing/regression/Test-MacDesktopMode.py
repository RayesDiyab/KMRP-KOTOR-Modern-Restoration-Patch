"""Check the Steam Mac desktop detour and its handler without a game or display."""
import ctypes
from pathlib import Path
import subprocess
import sys
import tempfile
import tomllib

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "macos/patches/kmrp-assets"


def check_detour():
    with (ASSETS / "kotor1-steam-aspyr-macos.hooks.toml").open("rb") as source:
        hooks = tomllib.load(source)["hooks"]
    site = 0x10001DF0D
    name = "KmrpAddDesktopMode"
    matches = [h for h in hooks if h["address"] == site or h.get("function") == name]
    assert len(matches) == 1, f"expected one desktop detour, found {matches}"
    hook = matches[0]
    assert hook["address"] == site and hook["type"] == "detour" and hook["function"] == name, hook
    assert bytes(hook["original_bytes"]) == bytes.fromhex("c7 45 b0 00 04 00 00"), hook
    # Replay the instruction that sets the width of Aspyr's 1024x768 preset.
    assert not hook.get("skip_original_bytes", False), hook
    assert hook["parameters"] == [
        {"source": register, "type": "pointer"} for register in ("r14", "rbx", "r13")
    ], hook
    return hook["function"]


if __name__ == "__main__":
    handler = check_detour()
    with tempfile.TemporaryDirectory() as folder:
        # The C++ harness calls the function directly. Check the loader can find it by name too.
        library = Path(folder) / "desktop-mode.so"
        link = "-dynamiclib" if sys.platform == "darwin" else "-shared"
        subprocess.run(["c++", "-std=c++17", "-O2", "-fPIC", "-fvisibility=hidden", link,
                        ASSETS / "desktop_mode.cpp", "-o", library], check=True)
        getattr(ctypes.CDLL(str(library)), handler)

        exe = Path(folder) / "desktop-mode"
        subprocess.run(["c++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                        Path(__file__).with_suffix(".cpp"), "-o", exe], check=True)
        subprocess.run([exe], check=True)
