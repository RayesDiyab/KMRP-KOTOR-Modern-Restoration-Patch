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

**Nothing in it was changed, built or run on Windows**, and no Windows source was edited. None
of it is a correctness bug. Timings marked *measured* were taken on the Mac with Python on
2026-12-08; every other cost is an estimate from how often the code runs, and the runtime ones
should be measured before they are changed.

Each item is one of:

- **port**: Windows has the cost, and the fix is safe as given;
- **shared**: a tool or C file both builds use; Windows' side changes it, and the Mac takes it by
  merge;
- **profile first**: real, but small or unmeasured; change it only if a measurement says so.

## Summary

| # | Change | For Windows | Where |
| --- | --- | --- | --- |
| 192 | One `VirtualQuery` per letter in the caption ink | **port** | `K1CaptionInk.h` |
| 193 | Early returns: HUD page preload, controller GUI preload, swoop prompt (amended guard) | **port**, small | `K1HudOptions.cpp`, `K1ControllerPreload.cpp`, `K1NativeJoystick.cpp` |
| 194 | `kmrp-glyphs.bin` written twice | **shared** | `tools/build_controller_assets.py` |
| 195 | Font atlas read whole; a GUI fix that must still write the first pass | **shared** | `tools/hd_font_sizes.py`, `tools/scale_listbox_padding.py` |
| 196 | One installer refresh hashes `swkotor.exe` 7 to 9 times | **port** (Windows and Linux installers) | `KmrpPatcher.cs`, `MainWindow.cs` |
| 197 | The art helpers read the whole 111 MB texture pack | **shared** | `macos/tools/kmrp-abilityicons.c`, `kmrp-gameart.c` |
| 198 | `kmrp-2da.h` growth and column lookups | **shared**, optional | `macos/tools/kmrp-2da.h` |
| 199 | Build: SDL3 and OpenAL extracted every build; `kmrp-reference.exe` rebuilt every build | **port** | `tools/prepare_sdl3.ps1`, `tools/prepare_openal.ps1`, `build_kmrp.ps1` |
| 200 | The main interface swept every frame; 16-letter keys | **profile first** | `K1XboxControls.cpp`, `K1PictureKey.h` |
| 201 | Text draw: two lookups, two hashes, temporary resref strings | **profile first** | `K1TextLayout.cpp` |
| 202 | MSAA resolves the whole frame for every read | **profile first** | `K1OffscreenFrame.cpp` |

## 192. One `VirtualQuery` per letter (port)

`Letters` and `CaptionWidth` (`src/controller-native/K1CaptionInk.h:247`, lines 267 and 288) call
`IsReadableK1(chars + i, 1)` for each letter, up to 4,096 and 256. Callers: `ShowK1BadgeOverlay`
(`K1XboxControls.cpp:3193`), `updateDialogBadges` (`K1ControllerLayout.cpp:463`), Pazaak's
`SetupTextWidthK1` (`K1NativeJoystick.cpp:5639`). Under Proton `VirtualQuery` costs more. The list
proposed a probe per page; `IsReadableK1` (`K1EngineMemory.h:61`) already has the region, so
**one query per region**, scanning to `BaseAddress + RegionSize`, keeping the caps.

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

## 194. `kmrp-glyphs.bin` written twice (shared)

`tools/build_controller_assets.py`, `make()`: `glyph_bank.write_bytes(pack_glyphs())` at L263,
then `glyph_bank.write_bytes(pack_glyphs(scenes))` at L311. Nothing between reads the file (the
`files` loop takes names; `scenes_for` skips all but `.tga`), and the first differs only in an
empty `SCEN` section; the outline checks run in both. **Delete L263, keep
`prompts.append(glyph_bank)` at L264.** *Measured* about 1 s a build. Windows runs it from
`build_controller_standalone.cmd:27`, the Mac from `macos/tools/make_controller_assets.py:104`.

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

## 198. `kmrp-2da.h` (shared, optional)

`kmrp_2da_put` (`:245`) reallocates on every 1 to 4 byte append; `kmrp_2da_find` (`:386`) finds
key columns by name on every row; `kmrp_2da_write_binary`'s dedupe (`:273`) is quadratic.
A `capacity` field with doubling and the column found once before the loop are safe. The only
table written at run time is the small `tutorial.2da`, once a set: lowest priority.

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
