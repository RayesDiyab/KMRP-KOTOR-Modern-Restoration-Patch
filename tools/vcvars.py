"""The vcvarsall.bat that KMRP's native builds and tests use, for Python.

Asks tools/find_vcvars.cmd, the one place that knows the order (KMRP_VCVARS, the
maintainer's Build Tools, then vswhere), so the path is not written down twice. Until
2026-12-05 about thirty tests read it out of a `set VC=` line in
src/controller-native/build_native_runtime.cmd (audit F-07).

    sys.path.insert(0, str(ROOT / "tools"))
    from vcvars import vcvarsall
"""
from functools import lru_cache
from pathlib import Path
import subprocess

FIND = Path(__file__).resolve().parent / "find_vcvars.cmd"


@lru_cache(maxsize=1)
def vcvarsall() -> str:
    result = subprocess.run(["cmd", "/d", "/c", str(FIND), "print"], capture_output=True, text=True)
    lines = [line.strip() for line in result.stdout.splitlines() if line.strip()]
    if result.returncode != 0 or not lines or not Path(lines[-1]).is_file():
        raise SystemExit(result.stderr.strip() or "tools/find_vcvars.cmd found no vcvarsall.bat")
    return lines[-1]


if __name__ == "__main__":
    print(vcvarsall())
