# Handoff to the Windows side, 2026-12-08: optimizations

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md). It says what was read and measured
> on the Mac, and marks what is a guess about Windows as a guess.

**Kind: handoff.** A list of eleven optimization candidates, "KMRP Confirmed Optimization
Candidates", written against `1ddbe8b`, was brought by the maintainer on 2026-12-08. Each claim
was read again in the source at `1ddbe8b`, on the Mac, and the proposed fixes checked against
their callers. This file is the part that asks something of Windows' code or of the tools both
builds share. The whole check, with the Mac's parts and every dropped proposal, is items 192 to
202 of [macos-handoff-1.6-to-1.6.1.md](macos-handoff-1.6-to-1.6.1.md); the numbers here are those.

**Nothing in it was changed, built or run on Windows** when it was written, and no Windows source
was edited. None of it is a correctness bug. Timings marked *measured* were taken on the Mac with
Python on 2026-12-08; every other cost is an estimate from how often the code runs, and the runtime
ones should be measured before they are changed.

**Windows' answer, the same day.** Every item was read again on Windows against `54eaeba` and
192 to 199 were made, each under its item as **Windows, 2026-12-08**. Three things in the list
were wrong and are corrected where they stand (196's keystrokes, 199's step 4a, and the claim just
above that none of it is a correctness bug: 199 found the module step's cache broken since
2026-12-07, and 198 a write that could drop bytes silently). Four more copies of the costs were
found beyond those named (192 twice, 197 once, 199's licence). 200 to 202 were left as they are.
How it was checked: a full build from new resources compared file by file with the `1ddbe8b`
build (2,888 files, every resource and the glyph bank the same bytes), the quick test group
(57 passed; `check_links` fails on the git-ignored audit report, as it did before), the art
helpers against the C# and against their `1ddbe8b` selves byte for byte, `Test-BuildCache`
(22 of 25: its three failures are one older fault, the modules not built the same twice, under
199), the Linux installer built, and the installer's refresh timed before and after. All of that
was committed and pushed as `2341383`.

**Then, the same evening:** the older fault was found and fixed (under 199: the link's PDB grew
an age every build), `Test-BuildCache` passed 25 of 25, and the installer built from it was
played in a test copy of the game: 192, 193, 196 and 197 seen working (**In the game** below).
The link check, which failed on a git-ignored report on this PC only, now reads what git
carries.

Each item is one of:

- **port**: Windows has the cost, and the fix is safe as given;
- **shared**: a tool or C file both builds use; Windows' side changes it, and the Mac takes it by
  merge;
- **profile first**: real, but small or unmeasured; change it only if a measurement says so.

## Summary

| # | Change | For Windows | Where | Windows, 2026-12-08 |
| --- | --- | --- | --- | --- |
| 192 | One `VirtualQuery` per letter in the caption ink | **port** | `K1CaptionInk.h` | done, in four loops, not two |
| 193 | Early returns: HUD page preload, controller GUI preload, swoop prompt (amended guard) | **port**, small | `K1HudOptions.cpp`, `K1ControllerPreload.cpp`, `K1NativeJoystick.cpp` | done as amended; seen in a race |
| 194 | `kmrp-glyphs.bin` written twice | **shared** | `tools/build_controller_assets.py` | done; same bytes |
| 195 | Font atlas read whole; a GUI fix that must still write the first pass | **shared** | `tools/hd_font_sizes.py`, `tools/scale_listbox_padding.py` | done as amended; same bytes |
| 196 | One installer refresh hashes `swkotor.exe` 7 to 9 times | **port** (Windows and Linux installers) | `KmrpPatcher.cs`, `MainWindow.cs` | done; *measured* 127 to 28 ms; no debounce (wrong premise) |
| 197 | The art helpers read the whole 111 MB texture pack | **shared** | `macos/tools/kmrp-abilityicons.c`, `kmrp-gameart.c` | done, with `KmrpReadPreloadTexture` too; same bytes, 1.7x faster |
| 198 | `kmrp-2da.h` growth and column lookups | **shared**, optional | `macos/tools/kmrp-2da.h` | done, and a silent byte loss fixed; dedupe left |
| 199 | Build: SDL3 and OpenAL extracted every build; `kmrp-reference.exe` rebuilt every build | **port** | `tools/prepare_sdl3.ps1`, `tools/prepare_openal.ps1`, `build_kmrp.ps1` | done, with step 4a; the module cache was broken: 10 s builds again; modules the same bytes twice again |
| 200 | The main interface swept every frame; 16-letter keys | **profile first** | `K1XboxControls.cpp`, `K1PictureKey.h` | left |
| 201 | Text draw: two lookups, two hashes, temporary resref strings | **profile first** | `K1TextLayout.cpp` | left |
| 202 | MSAA resolves the whole frame for every read | **profile first** | `K1OffscreenFrame.cpp` | left |

## 192. One `VirtualQuery` per letter (port)

`Letters` and `CaptionWidth` (`src/controller-native/K1CaptionInk.h:247`, lines 267 and 288) call
`IsReadableK1(chars + i, 1)` for each letter, up to 4,096 and 256. Callers: `ShowK1BadgeOverlay`
(`K1XboxControls.cpp:3193`), `updateDialogBadges` (`K1ControllerLayout.cpp:463`), Pazaak's
`SetupTextWidthK1` (`K1NativeJoystick.cpp:5639`). Under Proton `VirtualQuery` costs more. The list
proposed a probe per page; `IsReadableK1` (`K1EngineMemory.h:61`) already has the region, so
**one query per region**, scanning to `BaseAddress + RegionSize`, keeping the caps.

**Windows, 2026-12-08: done, in four loops.** `ReadableSpanK1(p, cap)` (`K1EngineMemory.h`) says
how many bytes from `p`, up to `cap`, are readable, with one `VirtualQuery` per region, and a loop
stops at that span as it stopped at the first unreadable letter. The handoff named two loops; a
search for the same pattern found two more of the same kind: `controlTextWidth`
(`K1GuiControls.h`, 256 letters) and `K1CaptionSignature` (`K1XboxControls.cpp`, 96 letters, every
frame for every badge). All four use it. Every other `IsReadableK1` inside a loop checks one
object a pass (a row, a panel, a node), not letters, and was left. Covered by the quick group
(`Test-FontInfo`, `Test-TextOptions` and the harnesses that compile these headers); not timed.
Seen in play the same evening: every badge beside its caption (**In the game** below).

## 193. Early returns (port, small)

All three run every GUI frame and save under a microsecond each; they are tidy, not fast.

- `KmrpPreloadHudPagesK1` (`K1HudOptions.cpp:899`): `preloadNext` is never reset (declared at
  `:473`, only incremented), so `if (preloadNext > count) return;` at the top is safe.
  `wglGetCurrentContext` is reached only when the controller's queue is missing.
- `KmrpControllerGuiPreloadFrameK1` (`K1ControllerPreload.cpp:163`): keep
  `KmrpControllerGuiMovieK1()` and `KmrpGuiModelsPendingK1()` first, then check `readyTextures`
  under `stateLock` before asking for the GL context; cache `wglGetCurrentContext` in a static
  (opengl32.dll is never unloaded). `stateLock` is held only briefly (lines 68, 77, 90, 97, 153).
- `UpdateSwoopPromptK1` (`K1NativeJoystick.cpp:8481`). **The list's guard,
  `InputClassK1() != K1_CLASS_MINIGAME && !original`, is wrong.** `original` is a function static,
  assigned at `:8502` through `K1_ASSIGN_TEXTURE_REF` and never cleared: after the first race
  `!original` stays false and the guard never returns again. **Instead:** a static `swapped`, set
  when a glyph is assigned, cleared when `original` is put back or the material is null; guard
  with `InputClassK1() != K1_CLASS_MINIGAME && !swapped`, after the statics, so the restore path
  still runs once after a race.

**Windows, 2026-12-08: done as amended.** The HUD preload returns at the top once `preloadNext`
is past the last piece. The controller preload checks `readyTextures` under `stateLock` after
the two calls named, and keeps `wglGetCurrentContext` in a static, asked again while
`opengl32.dll` is not yet loaded (the static stays empty until then, so an early frame cannot fix
a null). The swoop prompt uses the amended guard, with one addition: `swapped` is also cleared
when the material holds a texture that is neither `original`, a glyph nor an `abutton` (something
else owns the picture, so there is nothing of ours to put back), and is set from the texture
actually there after the known check (`current != original`), not only when a glyph is assigned,
so that it follows the material rather than only KMRP's own assignments. `Test-SwoopPrompt`
passes. Seen in a race the same evening: the gear meter's A shows the pad's glyph (**In the
game** below).

## 194. `kmrp-glyphs.bin` written twice (shared)

`tools/build_controller_assets.py`, `make()`: `glyph_bank.write_bytes(pack_glyphs())` at L263,
then `glyph_bank.write_bytes(pack_glyphs(scenes))` at L311. Nothing between reads the file (the
`files` loop takes names; `scenes_for` skips all but `.tga`), and the first differs only in an
empty `SCEN` section; the outline checks run in both. **Delete L263, keep
`prompts.append(glyph_bank)` at L264.** *Measured* about 1 s a build. Windows runs it from
`build_controller_standalone.cmd:27`, the Mac from `macos/tools/make_controller_assets.py:104`.

**Windows, 2026-12-08: done as given.** The first write is gone, with a comment where it was;
the bank is written once, at the `pack_glyphs(scenes)` line. After a full rebuild every file under
`build/controller-standalone` but the module and its map (whose source changed) is the same bytes
as the `1ddbe8b` build's, the glyph bank among them.

## 195. Font atlas and GUI writes in the resource build (shared)

**a. Optional.** `hd_font_sizes.shared_font_txi` (L112) reads a whole atlas (16 MB, 64 MB for
`dialogfont32x32`) for its width. *Measured:* 18 calls 0.02 to 0.06 s warm against 0.0004 s for
headers; under 1 s of wall time a build in the pool. If changed, read 18 bytes through
`hd_original()`, which makes `fnt_galahad14` when missing. Callers: `prepare_universal_resources.py:1473`,
`build_native_assets.py:179`, and the tests `Test-NativeAssetsBank.py`, `Test-TextOptions.py`,
`Test-OverrideFontMetrics.py`.

**b. The list's fix would change shipped bytes.** `scale_listbox_padding` (L118) always writes.
The list's "copy the source when nothing changed" is wrong for the first pass
(`prepare_universal_resources.py:1257`), which also receives upstream and gold files untouched:
*measured* on 200 upstream GUIs, 3 change bytes in pykotor's round trip (a second trip changes
nothing). Copying would ship the unnormalised bytes and break the sets' hashes and the blend
helper's byte-for-byte match. **Instead:** the first pass always writes; when `source == dest`
(L1260 and the `HAND_TUNED_GUTTERS` loop) return if nothing changed. *Measured* 0.12 s a pass per
set.

**Windows, 2026-12-08: both done as amended.** (a) `shared_font_txi` reads the TGA's 18-byte
header through `hd_original()` and takes the width from bytes 12 and 13. (b) `scale_listbox_padding`
returns before `write_gff` only when nothing changed and the source and destination resolve to the
same file; the first pass (`prepare_universal_resources.py:1257`, to a different file) always
writes. The resources were then made again from nothing for all 66 sets and compared with the
`1ddbe8b` build: of 2,888 files under `build/kmrp/resources`, `gui-blend.bin`,
`resolution-layouts.zip` and `build/controller-standalone`, none differs but the resource step's
own fingerprint and the controller module (194). Not timed on its own.

## 196. The installer's refresh (port; Windows and Linux)

One `MainForm.RefreshStatus` (`src/patcher/KmrpPatcher.cs:4851`) calls `Inspect`, `CanRestore`
(which inspects twice), `CompareInstalled` (which calls `NeedsRepair`, `KpmEdition.cs:291`),
`NeedsRepair` again (L4881), `ChangedSettings`, `UpdateGameStep` (`GameExecutable.Identify`),
`TryReadInstalledResolution` up to twice (each through `IsStandaloneInstall`) and
`InstalledBuild`. Each inspection runs `GoldPatch.HashFile` and then reads the file whole again in
`IsSupportedSourceFile`; each `NeedsRepair` hashes every runtime file in the manifest
(`RuntimeChangedSinceInstall`). By reading: about 7 to 9 whole reads of a 4 MB executable, the
runtime DLLs twice and the manifest several times, on the UI thread, on every `Activated` and on
every keystroke in the path box (`TextChanged`, L3317). `src/installer-linux/MainWindow.cs:1066`
(`Refresh`) does the same, without `ChangedSettings`.

**Fix:** time `RefreshStatus` first (a guess: tens to a few hundred milliseconds). Then a memo
that lives for one refresh only, of `HashFile`, `IsSupportedSourceFile` and the manifest reads by
full path, cleared at the end; never kept between refreshes, because `Activated` is there to see
outside changes (Steam putting `binkw32.dll` back). This leaves `KpmEditionOperations`' API, which
headless mode and Linux share, as it is. Debounce the `TextChanged` refresh. Keep
`KpmEdition.WriteWhole`'s readback hash. **Not worth doing:** caching `ResolutionCatalog`, whose
`Find` runs once per install (`InstallCore.cs:415`).

**Windows, 2026-12-08: done; one premise was wrong.**

- **Corrected: there are no keystrokes.** The paragraph above says a refresh runs "on every
  keystroke in the path box". On Windows `pathBox` (`KmrpPatcher.cs:3157`) is a data holder that
  is never added to the form ("the path is shown in step 1's subtitle"); nobody can type in it.
  Its `TextChanged` (L3317) fires only when the code sets it: at start-up (L3756) and after
  Browse (L4782). So there is nothing to debounce, and no debounce was added. The mistake came
  from reading the handler without its control. The Linux installer refreshes on `Activated`
  (`MainWindow.cs:917`) and has no such handler. One small leftover, left as it is: start-up
  refreshes twice, through `TextChanged` at L3756 and the explicit `RefreshStatus()` at L3757.
- **Measured first, as asked.** A harness calling one refresh's read-only calls through
  reflection on the built installer, against a test game's gold executable (never the Steam
  game), 20 warm rounds after a cold one: **127.18 ms** a refresh on the `1ddbe8b` installer
  (`CanRestore` 30.0, `CompareInstalled` 24.8, `Inspect` 15.4, `TryReadInstalledResolution`
  15.2 twice, `NeedsRepair` 9.5 twice, `Identify` 7.0). Above the handoff's guess of "tens", so
  worth doing.
- **The memo.** `FileReadMemo` (`InstallCore.cs`): one refresh's memo of `GoldPatch.HashFile` and
  `IsSupportedSourceFile`, `[ThreadStatic]`, keyed by full path, length and last-write time, made
  by `FileReadMemo.Begin()` and dropped when the outermost scope ends; with no scope open nothing
  is remembered, so installs, headless mode and every other caller read as before.
  `MainForm.RefreshStatus` and Linux's `Refresh` each run their old body inside one scope
  (`RefreshStatusOnce`, `RefreshOnce`); the API `KpmEditionOperations` shares is unchanged, and
  `WriteWhole`'s readback hash is outside any scope. The manifest reads were **not** memoised:
  they are small text files and did not show in the timing.
- **After: 28.22 ms** a refresh, the same harness and game (`Inspect` 15.4, the one real hash;
  `CompareInstalled` 10.1, the runtime files hashed once; everything else under 1 ms). The state
  read was the same with and without the memo. The Linux installer builds with it; it was not
  run.

## 197. The art helpers read the whole texture pack (shared)

`kmrp-abilityicons.c` (`:169`) and `kmrp-gameart.c` (`:465`) `malloc` and read all of
`swpc_tex_gui.erf` (111,598,685 bytes, Steam's Mac copy; Windows' is expected to be the same
size, not checked) each time a resolution set is built at run time, 2 x 111 MB a set. On Windows
they run in the game (`K1RuntimeAssets.cpp:1779`, `:1791`), where one contiguous 111 MB block in
a 32-bit process can fail on its own. **Fix:** read the ERF header, then the key list and the
resource list with one `fread` each (not `KmrpReadPreloadTexture`'s seek per key), then seek to
each texture wanted. Keep `kmrp_derive.txt` open over the icon loop, with an `fclose` on every
`return 1`. Optionally share one read between the two helpers. `Test-AbilityIcons.py` and the
Mac's `Test-MacAssets.py` must still match byte for byte.

**Windows, 2026-12-08: done, in three places.** Windows' pack is the same size, 111,598,685 bytes
(`build-inputs` and the test game, compared equal), with 1,571 entries: a 37,704-byte key list
and a 12,568-byte resource list.

- A shared reader, `macos/tools/kmrp-erf.h` (new): `kmrp_erf_open` reads the 32-byte header and
  each list with one `fread`, keeping the entries a whole-file reader reached (the keys and the
  resources before the first that runs past the end of the file); `kmrp_erf_read` and
  `kmrp_erf_read_into` read one resource at its offset. `kmrp-abilityicons.c` reads each icon's
  128-byte header, then its pixels only if it is an icon to make; `kmrp-gameart.c` reads each of
  its 17 textures alone and closes the pack before the tutorial table. Neither holds the pack.
- **A third copy:** `KmrpReadPreloadTexture` (`kmrp-gameart.c`), which the handoff named only as
  the pattern not to follow, sought and read each key on its own for every texture the controller
  preloads (an `fseek` drops stdio's buffer, so each key was a fresh read). It now reads the
  lists once a call through the same reader. `Test-ControllerPreload` passes; not timed.
- `kmrp_derive.txt` is opened at the first icon made (so no icon still means no file) and kept
  open; every failure path closes it and the pack. Allocations that went unchecked (the source
  copy, the canvas) now fail with "read failed" instead of crashing.
- **Not done:** one read shared by both helpers. It would change `KmrpAbilityIcons` and
  `KmrpGameArt`, which the Mac's `assets.cpp` calls too, for 50 KB of lists a call.
- **Checked:** `Test-AbilityIcons` (10 heights, 2,704 icons) and `Test-GameArt` (9 heights) match
  the C# byte for byte; `Test-GameArtFailure` passes. Both helpers built from `54eaeba` and from
  this change made the same files at 720, 1080, 1440 and 2160 (232 to 331 files a height,
  `kmrp_derive.txt` and `tutorial.2da` included). *Measured* on those runs: 7.19 s before, 4.18 s
  after, for the two helpers at the four heights. The Mac's `Test-MacAssets.py` was not run.

## 198. `kmrp-2da.h` (shared, optional)

`kmrp_2da_put` (`:245`) reallocates on every 1 to 4 byte append; `kmrp_2da_find` (`:386`) finds
key columns by name on every row; `kmrp_2da_write_binary`'s dedupe (`:273`) is quadratic.
A `capacity` field with doubling and the column found once before the loop are safe. The only
table written at run time is the small `tutorial.2da`, once a set: lowest priority.

**Windows, 2026-12-08: done, and it held a real fault.** `Kmrp2daBytes` has `capacity` (doubling
from 256) and `failed`. **Corrected: this one is a correctness bug.** `kmrp_2da_put_text`,
`_u16` and `_u32` ignore `kmrp_2da_put`'s answer, so an append that found no memory was skipped
and the writer returned a table with bytes missing from its middle. Now the first failed append
marks the buffer, every later one does nothing, and `kmrp_2da_done` returns no table, which both
callers already answer (`kmrp-gameart.c`: "could not be written"; `kmrp-merge.c`: the mod's copy
is used). `kmrp_2da_find` finds the key column once. **Not done:** the quadratic dedupe. The
tables written are `tutorial.2da` and the run-time merges of tables KMRP itself changes (those in
`kmrp_derive.txt`), all small, and the format caps the values at 64 KB. Checked by
`Test-ModCompatibility` (844 checks) and `Test-GameArt` (its `tutorial.2da` matches the C#).
Correction to the line above, too: `tutorial.2da` is not the only table written at run time;
`KmrpMerge2da` writes merged ones.

## 199. Build caching (port)

- `tools/prepare_sdl3.ps1` (L11, L14) and `tools/prepare_openal.ps1` (L15, L20) hash the archive
  and `Expand-Archive -Force` on every build (`build_kmrp.ps1:39`, `:40`). A stamp must cover the
  **extracted** files too (`kmrp-sdl3.dll`, `kmrp-openal.dll`, the licence), since today's forced
  extraction is also what repairs a damaged `build/deps`. A few seconds.
- `kmrp-reference.exe` (`build_kmrp.ps1:745`) is compiled every build. Give it an input
  fingerprint; do not gate it on `-Test`, since `tools/build_binary_inventory.py` and tests such as
  `Test-EngineFields.py` use it.
- Step 4a (`build_gui_blend_table.py` and its gzip, L350): uncached; optional, the gzip of 3.6 MB
  takes under a second (not timed), and a stamp must cover the resource archives and the tool.
- **Not worth it:** Step 2 (`build_windows_engine.py`, *measured* 0.035 s of work) and merging the
  three `build_bundled_kpatch_config.py` runs (each 0.035 s plus a Python start-up).

**Windows, 2026-12-08: done, step 4a included, and the module cache found broken.**

- **The cache was broken, which the list did not see.** `prepare_openal.ps1` wrote
  `build/deps/kmrp-openal-LICENSE.txt` again on every build (`WriteAllText`, since `0b829cd`,
  2026-12-07), with the same text and a new time. `build_kmrp.ps1` counts the `build\deps` folder
  by size and last-write time in the module step's fingerprint (and the art pack's), so from that
  commit on the runtime, both modules, their patches and the art pack could never be kept: every
  build made them all again. The licence is now written only when its text changed. *Measured*
  after the fix: a build with nothing changed **10 s**, every step kept; one with a build script
  changed kept the art pack while the modules were made again (2 min 11 s). The before case was
  not timed again; the cause was read in the scripts and the licence's time seen moving.
- **SDL and OpenAL.** `tools/dependency_stamp.ps1` (new, dot-sourced by both): the state is the
  SHA-256 of the archive's verified hash, every extracted file by path, size and time (as
  `Get-InputFingerprint` counts a folder) and each made file (`kmrp-sdl3.dll`, `kmrp-openal.dll`,
  the licence) by content. The archive is still hashed against its pin first; the stamp is
  removed before an extraction and written after it succeeds. *Measured:* 1.55 s and 2.18 s
  before, 0.06 s and 0.07 s after. The repair still works: `SDL.h` deleted, and
  `kmrp-openal.dll` cut to 3 bytes, were each extracted again, to the same bytes.
- **`kmrp-reference.exe`:** a fingerprint of every source and resource it names (by content), its
  arguments and `csc`'s version, plus the tool's own hash so a damaged one is made again; every
  build, not only with `-Test`. Kept on a build with nothing changed.
- **Corrected: step 4a is not "under a second".** The blend table took *measured* **6.2 s** of a
  15 s build that changed nothing (the list's figure was a guess for the gzip alone; the table is
  made from every set's archives). Its file reads were traced with Python's audit hook: only the
  archives in `build\kmrp\resources` and the tools it imports. The stamp counts those (with
  `-Reach build_gui_blend_table`) and the table and its gzip by content. With it the build with
  nothing changed went from 15 s to 10 s.
- **Checked:** four builds (from new resources; nothing changed; a build script changed; nothing
  changed), the outputs compared under 195, and `Test-BuildCache`, which changes each input the
  module fingerprint must notice and compares a cached build with one made from nothing. Its
  second run: **22 checks passed, 3 failed.** Every case that must keep the module step kept it
  (nothing changed: 10 s) and every case that must run it ran it, and the cached installer
  carries the clean build's patches. Its first run stopped earlier, on one C# compile that
  failed ("KMRP compilation failed"); that case passed when run alone and in the second run, and
  its log was not kept, so the cause is not known (a guess: the new installer file locked for a
  moment, as this PC's antivirus has done before).
- **Found, not caused here, fixed the same evening: the modules were not the same bytes twice.**
  The three failures are one fault. `kmrp-native.dll` and `kmrp-controller.dll` built twice from the same
  sources differ (so do the two `.kpatch` files that hold them). Two builds compared: in each
  module 73 bytes in 8 runs differ, all link identity, no code or data. They are the PE header's
  time stamp, the debug directory's time stamps, the CodeView GUID and age, and a 32-byte hash
  after it. `build_native_runtime.cmd` has linked with `/DEBUG` and a PDB since `bb285a9`
  (2026-12-06, audit F-06), and its comment says `/Brepro` "still gives the same bytes": **that
  is not so on this PC.** That commit was checked by the build and the quick group, not by
  `Test-BuildCache`. Until it was fixed, a module made again was a new file to anything that
  hashes it (the binary inventory, the manifests).
- **The cause: the PDB's age.** The link finds the last build's `kmrp-native.pdb` beside the DLL
  and updates it instead of writing a new one, and each update raises the PDB's age by one.
  The age is in the DLL's CodeView record, and `/Brepro` derives the GUID, the debug directory's
  stamps and the PE header's stamp from the whole image, so all of them moved with it. Seen in
  the PDBs of two builds in a row: age 4 and then 5, and with it a new GUID. Not the
  objects: the C helpers had no `/Brepro` (each object holds its compile time), and compiling
  one helper twice gave different objects without it and the same with it, but with every
  helper on `/Brepro` the two modules still differed.
- **The fix,** in both `build_native_runtime.cmd` and `build_controller_standalone.cmd`: their
  `:module` step deletes the old PDB before the link, so each build writes a new one with age 1,
  and every C helper is compiled with `/Brepro`. Only these two links write a PDB (searched: no
  other `/DEBUG` in the build scripts). The PDB files themselves still differ between builds
  (they are not shipped; `dist\symbols` keeps each build's). **Checked:** two builds in a row
  gave the same bytes for `kmrp-native.dll` of 514077 and 514081, `kmrp-controller.dll`, their
  maps and both `.kpatch` files; then `Test-BuildCache` again: **25 of 25**, among them the clean
  build's 12 files the same as the cached build's and the cached installer carrying the clean
  `KMRP.kpatch` and controller `.kpatch`.

## 200. The main interface sweep (profile first)

`K1SweepRuntimePictures` (`K1XboxControls.cpp:2432`) reads 12,737 words of `CSWGuiMainInterface`
every frame in play, from `UpdateK1ControllerPrompts` (L3799, L3802), before the prompt cache's
early return: about 50 KB in order, a few microseconds. `K1PictureKey` (`K1PictureKey.h:8`) uses
`std::string`; the `kmz` names (`"kmz%c%06x%03x%03x"`, L1691) are 16 letters, one over 32-bit
MSVC's inline 15, so each drawn-picture fill allocates. If a measurement asks for it: find the
embedded controls' offsets once per process (they are fixed in the class) and each frame check
the vtable word at each, which also catches a reused address. The list's "invalidate when the
panel pointer changes" misses that. A `char[17]` key needs its own hash and `K1PictureKey`'s case
folding; `Test-PictureKey` would change with it.

## 201. Text draw (profile first)

`KmrpTextStringDrawK1` (`K1TextLayout.cpp:915`): `Apply` does `strings.find` and hashes in
`MakeKey`, the draw finds again, and `CentreLetters` hashes again; `OwnArt`/`ResRef` build a
`std::string` to test emptiness (a heap allocation for 16-letter `kmz` names); `ArtBehind` scans
back per caption every frame (`ArtCaptions`, L1086); `ArtFollows` (L824, from `ae65c31`) does two
`std::map` finds, `ArtBehind` again and a linear `PictureReady` on every draw. **Safe:** one
`strings` lookup per draw; `params[off] != 0` and in-place 16-byte compares in
`OwnArt`/`ArtBehind`; passing the hash on only with a flag that `Apply` made it (it returns before
hashing in Flow mode and when measuring) and with one cap (`MakeKey` 262,144 letters,
`CentreLetters` 4,096). **Not safe:** the list's "check the previous backing label first".
`ArtBehind` must find the nearest label behind the caption's centre, and skipping the labels
between would miss one gaining art, the fault of issue 130. The Mac makes the same change when it
ports `ArtFollows` (Mac item 190).

## 202. MSAA resolve (profile first)

`ReadPlain` (`K1OffscreenFrame.cpp:375`) blits `(0, 0, width, height)` for every
`glCopyTexImage2D`, `glCopyTexSubImage2D` and `glReadPixels` while KMRP's MSAA buffer is on.
`plain` is used only there, so resolving only the rectangle read is self-contained (source and
destination rectangles equal, clamped). It gains nothing for K1DC's brightness pass, which reads
the whole frame. Audit F-05 (and 1.6's GFX-06) already defers it: first read the level-2 log's
"reads resolved" count against swaps (`K1OffscreenFrame.cpp:600`), then PresentMon. **Dropped:**
`kmrp.dll` skipping `StatusSummaryFrameK1` when the controller is loaded (`K1CoreFrames.cpp:119`,
`K1ControllerLayout.cpp:1771`): the second pass writes nothing (`K1StatusSummary.cpp:113`), it
costs microseconds, and it would make one patch depend on the other.

## 200 to 202 on Windows, 2026-12-08

**Left as they are, deliberately.** All three are marked profile first, and no profile was taken
in this pass: nothing in them was changed, and nothing says they cost a frame. They stay open
for a measurement (for 202, the level-2 log's "reads resolved" count against swaps first).

## In the game, 2026-12-08

The installer built after the reproducibility fix (`KMRP-Windows-1.6.1-beta.1.exe`, SHA-256
`7701FD63...`) was installed with `--in-place` at 3440 x 1440 into the test copy of the Steam
game (`build/party-roster-kpm-check/game`, which carries the Russian talk table of the issue 129
tests), with its own `LOCALAPPDATA`. Its `patches\kmrp.dll` and `kmrp-controller.dll` are the
bytes just built. Driven with the virtual pad, frames by `ddagrab`:

- **197.** The install made the art cache again (6,502 files). Against a copy of the cache made
  before the change, file by file: every resolution set's icons and pictures the same bytes. 17
  files differ, none from this change: 16 font atlases and `po_pbastila3.tga`, all made before
  that day's issue 131 and 134 commits (the portrait is `022bade`'s parent's file). In play the
  Abilities screen's three views, skills, Force powers and feats, show every icon in its frame.
- **192.** Every badge sits against its caption: the main menu's A, the Options page's A, B, LT
  and RT, the galaxy map's A and B, and in Pazaak (a heartbeat fixture in a save copy) the wager
  popup's A and B and the side deck's Y, A and the two bumper glyphs, which `CaptionWidth` places.
- **193.** The swoop track (`tat_m17mg`, reached the same way): the gear meter's A slot shows the
  pad's green A, flashing with the race's own timing, over six seconds recorded. Not reached:
  leaving the race, where `swapped` makes the walk put the race's picture back; the race was not
  finished. The two preloads' early returns were seen only as the HUD and menus drawing as before.
- **196.** The installer window, opened with its settings folders redirected, found the Steam
  game, its version and resolution, and reached "Ready to patch"; closed without patching.
- No crash record and no error in the module's logs. Every save was copied aside first and
  matched its copy byte for byte afterwards; the fixtures were removed.

## For the Mac

**Reproducibility.** The PDB fault is Windows' alone: nothing under `macos/` links with `/DEBUG`.
`.github/scripts/check_links.py`, which CI and the quick group run, now checks the Markdown files git
carries (tracked, and new ones not ignored) instead of every file on disk; a Mac with git-ignored
notes holding text that reads as a link (a vtable call written as an index, then an argument in
brackets) stops failing it.

Everything in 194, 195, 197, 198 and 199's shared parts is in files both builds use:
`tools/build_controller_assets.py`, `tools/hd_font_sizes.py`, `tools/scale_listbox_padding.py`,
`macos/tools/kmrp-erf.h` (new), `kmrp-abilityicons.c`, `kmrp-gameart.c` and `kmrp-2da.h`. The Mac
takes them by merge and should run `Test-MacAssets.py`, which Windows cannot. `make_kmrp_patch.py`
compiles the helpers from `macos/tools`, so the new header needs nothing more. 196's
`FileReadMemo` is in `InstallCore.cs`, which the Mac's installer does not use (nothing under
`macos/` builds it). 192 and 193 change Windows' module only.

**Not found:** the introduction says the whole check, the Mac's parts included, is items 192 to
202 of [macos-handoff-1.6-to-1.6.1.md](macos-handoff-1.6-to-1.6.1.md). At `54eaeba`, and on
`origin/master` when this was written, that file ends at item 191. The Mac's half was not pushed
with this file; whatever it holds was not read here.
