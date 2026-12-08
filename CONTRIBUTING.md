# Contributing to KMRP

> **Documentation standard.** This document follows
> [`docs/documentation-standard.md`](docs/documentation-standard.md). Read it before editing
> this file, and check the result still meets it — measured claims only, every
> site tabulated, rejected alternatives and corrections kept visible, and
> anything untested labelled as untested.

Thanks for looking. This document covers how to build the project, and the
working rules it holds itself to — most of which exist because breaking them
already cost a day at some point.

## Ground rules

**Never commit game binaries or game resources.** `swkotor.exe`, `.erf`, `.bif`,
`.key`, `.rim`, `.mod` and save files are blocked in `.gitignore` and must stay
blocked. The gold snapshots live only on build machines; what the repository
records is the *chain of hashes* that identifies them, in
[docs/font-scaling.md](docs/font-scaling.md), so any of them can be rebuilt and
verified from a clean executable.

**Preserve the original before executable experiments.** Work on a named copy,
or on the live file when authorized, after copying it aside and recording its
length and SHA-256. Keep the verified backup the patcher makes. The maintainer
lifted the blanket live-file restriction; [AGENTS.md](AGENTS.md) carries the
current authorization, reporting and rollback rules.

**Measure; do not judge by eye.** "It looks about right" has been wrong here
often enough to be a rule. Read the value back out of the file, capture the
screen and compare pixel counts, or set a breakpoint — then say what you
measured. Several fixes in this repository were only found because a number
disagreed with an impression.

**Record what was disproved.** The reverse-engineering notes deliberately keep
theories that turned out to be wrong, with the evidence that killed them —
`spacingR` having no effect on the message popup, the minimap duplication not
being a sampler wrap. This is not clutter; it is what stops the same dead end
being explored twice. If you disprove something, write it down next to the thing
it disproves.

**Documentation has a standard, and it is written down.** Before creating or
updating any document, read [docs/documentation-standard.md](docs/documentation-standard.md).
It defines what counts as a measured claim, how offsets are tabulated, why
rejected alternatives and corrections stay visible, and the checklist to run
before committing. The benchmark is `reverse-engineering/map-scaling.md`.

**Corrections belong in the document, not only in the commit.** If a document
states something that later proves wrong, correct the document *and* say what
the earlier reading was and why it was wrong.

## Building

### Prerequisites

| | |
| --- | --- |
| .NET Framework 4.x | `csc.exe` from `C:\Windows\Microsoft.NET\Framework\v4.0.30319` |
| Python 3 | with the packages in `requirements.txt`; the resource build itself needs `Pillow` |
| MSVC, x86 | Visual Studio Build Tools, for `src\controller-native\build_native_runtime.cmd` (KMRP's module) and `src\kpm-runtime\build.cmd`, which `build_kmrp.ps1` runs |
| The KPM submodule | `git submodule update --init` (or clone with `--recursive`): `third_party/Kotor-Patch-Manager`, the runtime's source |
| Network, once | `tools/prepare_sdl3.ps1` downloads the pinned SDL 3 SDK into `build/deps` |
| Game files | `swpc_tex_gui.erf` and, for the controller patch, the game's 84 layout files in `vanilla-gui\` (`python tools\build_controller_assets.py --extract <game folder>`), both in [`build-inputs/`](build-inputs/README.md); no executable is required |

**The project folder is self-contained**: the texture pack and the extracted
layout files are its only required game-derived inputs, and `.gitignore` keeps
them out of the repository. (Until 2026-10-08 this named the texture pack alone;
the layout files became a build input on 2026-10-05, with the controller patch.)
The Windows engine recipe is assembled by `tools/build_windows_engine.py` from
tracked sites and assembly emitters. `build_kmrp.ps1` also compiles KMRP's module,
the controller patch's module (`src\controller-native\build_controller_standalone.cmd`)
and KPM's runtime; see *Build from source* in the [README](README.md). (Optional
per-resolution font sets from `tools/build_font_scale_sets.py` were an input until
2026-12-06, when that tool and the old HD font were deleted.)

*Corrected 2026-10-01:* a separate editable clean 1.03 executable and a generated
gold snapshot were build prerequisites before the source recipe migration.
They remain useful for historical binary comparisons, and are not build inputs.

Override the texture path with `-TexturePack`, `KMRP_TEXTURE_PACK`, or the
ignored `build.local.ps1` (copy `build.local.example.ps1`).

### Commands

```powershell
# Full build: regenerate all 66 resource archives, pool them, then compile the patcher.
.\build_kmrp.ps1

# Reuse the resource archives from the previous run: pool them again and compile.
.\build_kmrp.ps1 -ReuseResources
```

Output lands in `dist/`. The script prints the engine template and installer
hashes. The source build reference and regression are in
[docs/windows-engine-source.md](docs/windows-engine-source.md).

## Patching the executable

Read [reverse-engineering/exe-patching.md](reverse-engineering/exe-patching.md)
before touching the binary. It exists because these invariants were learned by
breaking them:

- **In-place edits must not change the file length.** A `bytearray` slice
  assignment of a different length *inserts* rather than overwrites, sliding
  every later section and every offset with it. Assert the length afterwards.
- **Verification must re-read every `.k??` section**, not just the one you
  touched. A fault in a section you did not edit means offsets have shifted.
- **Assume there is a second copy — and a third.** Height caps, row pitch, rect
  builders and width caps have each turned out to have two or three sites.
  Patching one and leaving the others is the most common failure mode in this
  codebase. **Finding a site means the search is incomplete, not finished:**
  disassemble the whole enclosing function, follow *every conditional branch*,
  and look for parallel constructions. The map markers took three attempts — a
  map note has separate selected and unselected draw paths, and two marker
  textures each carry their own control extent — ending at fourteen sites, with
  each missed layer found only after a play-test said the change had not worked.
  Report the count and how you established it, not just the change.
- **Disassemble stubs from the raw bytes** you wrote, not from the assembly you
  intended to write.
- **A new game address needs its build 514081 twin.** Every address is written for
  514077, and the build translates each through `src/engine/514081-map.json` for the
  European executable; one the map lacks stops the build (`tools/kmrp_514081.py`).
  Remake the map with `tools/build_514081_map.py`, which needs both executables, and run
  `python testing/regression/Test-Build514081.py`
  ([docs/build-514081.md](docs/build-514081.md)).
- **Write the site up before you call it done.** Run

  ```bash
  python tools/build_binary_inventory.py       build-inputs/swkotornopatch.exe build/kmrp/<your gold snapshot>.exe
  ```

  It diffs the clean executable against gold, groups the differences into runs,
  and exits non-zero if any run is not named by a Markdown document. Add
  `--installed` with `build/kmrp/kmrp-reference.exe`'s output at every resolution to
  cover the bytes the patcher writes where gold keeps vanilla (the
  inventory's §2). This is the
  only check organised by *bytes* rather than by subject, so it is the only one
  that notices a patch site nobody documented — its first run found six. CI
  cannot run it, because neither the clean executable nor a gold snapshot can be
  committed, so it is on you. See
  [reverse-engineering/binary-inventory.md](reverse-engineering/binary-inventory.md).

The current engine build assembles guarded writes and relocatable pages without
reading a game executable. Run `Test-WindowsEngineSource.py` and
`Test-KpatchSource.py` as described in [the source reference](docs/windows-engine-source.md).
The inventory command above additionally compares an optional clean/gold fixture;
it is not a normal build prerequisite. Record that comparison as untested when
the historical fixtures are unavailable.

Historically, new engine code went into its own PE section (`.kui`, `.klb`, `.kfs`, `.kwl`,
`.ksc`, `.kgs`, `.ktn`, `.kmz`, `.kfg`, `.kmn`, `.kmv` so far) via a builder in `tools/`; simple
constant changes were in-place `imm32` rewrites. The runtime pages retain those
names and logical addresses. Each builder verifies the bytes
it expects to find before writing anything, and refuses to proceed otherwise —
keep that pattern.

## Resolution scaling

Anything sized in pixels must scale by `max(1.0, height / 720)`, the same rule
used by the font metrics (`font_scale_for` in
`tools/prepare_universal_resources.py`) and by the executable constants
(`ScaleForHeight` in `src/patcher/KmrpPatcher.cs`). **If you change one
side, change the other**: a `.gui` layout and the executable constants that
interact with it must be generated from the same scale or they drift apart at
every resolution except the one you tested.

Verify across the range, not just your own monitor. The practical check is to
build, run `build/kmrp/kmrp-reference.exe` at several resolutions, and read the values back out of the
resulting executables and archives.

## Pull requests

- One subject per pull request.
- Say what you **measured**, and how. Include the numbers.
- Note anything you could not verify, and say so plainly rather than implying
  coverage you do not have.
- Update the affected document(s) in `docs/` or `reverse-engineering/` in the
  same change. If the change touches the executable,
  `tools/build_binary_inventory.py` must still exit 0.
- Add a `CHANGELOG.md` entry under `## [Unreleased]`.

Commit messages in this repository are long-form on purpose: they explain the
cause, not just the change. Follow that where it helps.

## Reporting problems

Open an issue using the templates in `.github/ISSUE_TEMPLATE`. For anything
touching backups, restore, or an executable that will not patch, include your
resolution, the patcher version from the executable's Properties → Details tab,
and the relevant hashes. Please do not attach game executables.
