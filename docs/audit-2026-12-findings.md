# The 2026-12 engineering audit: findings to work through

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md).

**Kind: working record (tracker).** A read-only audit of the repository ran on 2026-12-05.
An independent review of that audit followed, and every finding below was checked again
against the source afterwards. Each row says how it was checked. Work through the list in
the order of [the work order](#work-order), and set each finding's **Status** as it changes.

This list does not repeat the 1.6 audit. Its findings and where they stand are in
[`cleanup-audit-1.6-disposition.md`](cleanup-audit-1.6-disposition.md). Where a finding here
touches one of those, it names it.

## The build this describes

| | |
| --- | --- |
| Commit | `master` at `46481a69d1a1e0eb1a30ea12b9b323dffd710929` ("A crash record in KMRP\logs") |
| Working tree | 30 uncommitted changes when checked, none read as part of a finding |
| Game addresses | `VA` (image base 0x400000), as in the hook tables |
| Line numbers | at that commit; recheck them before editing, as the files move |

**How it was checked.** Every finding was confirmed by reading the source at that commit,
by `git`, or by `grep` and `wc` over the tracked files. **Nothing was built, run, or tried in
the game.** Wherever a finding needs a build or the game to confirm it, that is said.

**State on 2026-12-06.** Every change this document called "uncommitted" on 2026-12-05 was
committed on 2026-12-06 in `bb285a9` ("Fixes from the December 2026 code audit (F-01 to
F-17)"), together with this document, and none of it is pushed yet. The labels below were
updated on 2026-12-06 to name that commit; nothing else about any finding changed. Checked
by `git show --stat bb285a9`, which lists each file the fixes name, and by reading the
current source: the later commits `48bafb0` and `8f03248` touch `K1RuntimeAssets.cpp` and
`run_regression.py`, but the background sweep (F-01), the 64-bit size checks in `FitAtlas`
and `UnfilterTga` (F-16) and the three new runner rows (F-17) are all still there.

**Status values:** **Open** (confirmed, not fixed) · **In progress** · **Fixed** (the commit
and the test named) · **Kept** (left as it is on purpose, with the reason) · **Disproven**.

## Work order

| # | ID | Title | Sev | Status |
| --- | --- | --- | --- | --- |
| 1 | F-17 | `run_regression.py` stops at once on HEAD: Test-CrashRecord has no row | P2 | Fixed (`bb285a9`) |
| 2 | F-06 | Native build: no warning level, no `/analyze`, no PDB | P3 | PDB fixed (`bb285a9`); warning report pending |
| 3 | F-02 | Steam path checks where paused threads are, not where they will return | P3 | Fixed (`bb285a9`, not seen in game) |
| 4 | F-13 | Crash-handler chaining can skip the handler from before KMRP | P4 | Fixed (`bb285a9`) |
| 5 | F-03 | KPM keeps hooks it already wrote when a later one fails partway | P3 | Narrowed; rollback proposed (KPM fork) |
| 6 | F-01 | Heavy work in `kmrp.dll`'s `DllMain` under the loader lock | P2 | Partly fixed (`bb285a9`, not seen in game) |
| 7 | F-16 | Pack TGA filter: 32-bit size overflow before the bounds check | P4 | Fixed (`bb285a9`) |
| 8 | F-07 | CI compiles no C, C++ or C# and runs no test | P3 | Fixed (`bb285a9`, CI job not yet run) |
| 9 | F-05 | Offscreen frame: two copies and three GL queries a frame, cost unmeasured | P3 | Open: needs PresentMon in the game |
| 10 | F-12 | 64 KB stack arrays in a function called every frame | P4 | Fixed (`bb285a9`) |
| 11 | F-14 | SDL partial load leaves stale function pointers | P4 | Fixed (`bb285a9`) |
| 12 | F-09 | controller-native README: obsolete `vendor/` text and module hash history | P3 | Fixed (`bb285a9`) |
| 13 | F-08 | 17 one-off patch builders in `tools/` used by nothing but docs | P3 | Kept: part of the 1.6 cleanup plan; one is live |
| 14 | F-15 | A scan of the printed Xbox manual is tracked in the repository | P4 | Open (decision) |
| 15 | F-04 | In-place geometry edits, then guessing whose value it is | P2 | Tests added (`bb285a9`); shared record proposed |
| 16 | F-11 | Windows and Mac copies of platform-neutral logic | P3 | Deferred to after the Mac handoff (rechecked) |
| 17 | F-10 | Oversized files and functions | P3 | Kept for now (1.6 audit S-1, S-3 to S-5) |

Severity: **P2** reliability or meaningful risk, **P3** maintainability or gaps, **P4**
optional. No P0 or P1 finding was found: no confirmed crash, memory corruption or leak in the
code that was read.

---

## F-17: the regression runner stops at once on HEAD

| | |
| --- | --- |
| Severity / kind | P2 · confirmed defect · very high confidence |
| Where | `testing/run_regression.py:158-160` (`unlisted`), :200-203 (`main`); `testing/regression/Test-CrashRecord.py` |
| Checked by | `git ls-files testing/regression/Test-CrashRecord.py` lists it (added in `46481a6`); `grep -n Test-CrashRecord testing/run_regression.py` finds nothing; `unlisted()` collects every `Test-*` with suffix `.py`, `.ps1`, `.cmd` or `.cpp` |

`unlisted()` returns `Test-CrashRecord`, and `main` prints "These tests have no row" and
returns 2 before any test runs. So `python testing/run_regression.py` and
`build_kmrp.ps1 -Test` cannot run on this commit. The newest saved results are older:
`build/test-results/20261113-195506` (39 of 39 passed, at `7011d6a`) and
`release-1.6-c5ae24d` (58 logs). HEAD is 17 commits after `c5ae24d`.

**Fix.** Add a row for Test-CrashRecord (its group: it compiles a harness, so check what
it needs before choosing `quick`). Then run the full and settings groups on HEAD, alone, as
[`AGENTS.md`](../AGENTS.md) and the settings rule require.
**Verify.** `python testing/run_regression.py --group quick` starts and writes a summary.

**Status: Fixed (2026-12-05; committed in `bb285a9`).** Rechecked first: `unlisted()` returned
`Test-CrashRecord` and a second test, `Test-LinuxDisplay` (added in `58b0fcb`), so the runner
stopped on both. Test-CrashRecord now has a `quick` row (it compiles its harness with the same
`cl` as the other harness tests). Test-LinuxDisplay has a `full` row that needs the AppImage
the test itself would pick (`linux_appimage()` asks the test's `default_appimage()`, so the
version is read in one place), and is skipped until `tools/build_linux_installer.ps1` made it.
`unlisted()` now returns `[]`. The same pattern elsewhere: `testing/controller/Test-SdlBackend`
is outside `testing/regression/`, so `unlisted()` never sees it; it is a manual test run with
`cmd /c testing\controller\Test-SdlBackend.cmd` ([`controller-sdl-backend.md`](controller-sdl-backend.md)),
left as it is.

## F-06: native build without warnings, analysis or symbols

| | |
| --- | --- |
| Severity / kind | P3 · confirmed gap · very high confidence |
| Where | `src/controller-native/build_native_runtime.cmd`, `src/controller-native/build_controller_standalone.cmd` |
| Checked by | reading both: `cl /nologo /MP /Brepro /std:c++17 /O2 /fp:strict /EHsc /MT /LD`, link `/Brepro ... /INCREMENTAL:NO /MAP:...`; no `/W`, `/analyze`, `/Zi`, `/DEBUG` or `/guard:cf`. `find dist releases -name "*.pdb"` finds none; one map is kept, `dist/test-builds/kmrp-1.6.0-crash-record.map` |

The crash record (`46481a6`, [`crash-record.md`](crash-record.md)) writes minidumps.
Without a PDB for the exact DLL a player ran, they can only be read by hand against a map.
The compiler also runs at its default warning level, so truncation and sign warnings are
never seen.

**Fix.** Add `/Zi` to compiling and `/DEBUG /OPT:REF /OPT:ICF` to linking; keep the PDB and
map of every released DLL with the release. Add `/W4` without `/WX` and read the output
once. Run `/analyze` once, as a report.
**Risk.** The linker options change the DLL's layout, so the full suite runs again.
**Verify.** A test crash from `crash_record_harness.cpp` opens in WinDbg with function names.

**Status: PDB part fixed (2026-12-05; committed in `bb285a9`); the warning and `/analyze` report is
still to do.** Rechecked: still no `/Z*` or `/DEBUG` in either build. Both module builds now
compile every source with `/Z7` and link with `/DEBUG /OPT:REF /OPT:ICF /PDBALTPATH:%%_PDB%%`
(the doubled `%` because it is a batch file). `/OPT:REF /OPT:ICF` are what the linker did
without `/DEBUG`, and `/PDBALTPATH` keeps the build folder out of the DLL, so `/Brepro` still
applies. `build_kmrp.ps1` lists both PDBs and maps among the module step's outputs and copies
them to `dist\symbols\<version>\` on every build, cached or not. The same pattern elsewhere:
the KPM runtime (`src/kpm-runtime/build.cmd`) is a third party's code built by its own script;
left. To check after the build: the PDBs exist, two builds give the same DLL, and the crash
harness's minidump opens with names.

**Corrected 2026-12-08: two builds did not give the same DLL.** `Test-BuildCache` failed three
checks on it (first run on 2026-12-08, [windows-handoff-2026-12-08.md](windows-handoff-2026-12-08.md),
item 199). The link finds the last build's PDB beside the DLL and updates it rather than writing
a new one, raising its age each time; the age is in the DLL's CodeView record, and with it the
GUID, the debug directory's stamps and the PE header's stamp, which `/Brepro` derives from the
whole image. Both `:module` steps now delete the old PDB before the link, and the C helpers are
compiled with `/Brepro` too. Two builds since: both `kmrp-native.dll` (514077 and 514081),
`kmrp-controller.dll`, their maps and both `.kpatch` files the same bytes; `Test-BuildCache` 25
of 25.

## F-02: the Steam path checks where paused threads are, not where they return

| | |
| --- | --- |
| Severity / kind | P3 · potential risk, needs a test · medium confidence |
| Where | `src/controller-native/K1KpmApplier.cpp:243-298` (`OtherThreads::Suspend`), :486-495 |
| Checked by | reading: the only test is `context.Eip > range.first && context.Eip < range.first + range.second` (:273) |

On Steam, KPM applies KMRP about 460 ms after the game started (the comment at :43-49),
with the game's threads running. A thread paused inside a function that was called from
inside a run has its return address inside that run. Once the run is rewritten, it returns
into new bytes, perhaps in the middle of an instruction. `CommitEngineAt`
(`K1RuntimeEngine.cpp:151`) writes only immediate values, so size changes are not affected.
Likelihood is low: the runs are mostly menu and layout code.

**Fix.** While each thread is paused, read up to about 16 KB of its stack (as `CopyStack`
does in `K1NativeJoystick.cpp`, under SEH) and treat any value strictly inside a run as busy.
No heap use while paused, as now.
**Verify.** A harness thread parked in a callee of a run; the applier retries instead of writing.

**Status: Fixed (2026-12-05; committed in `bb285a9`), not yet seen in a Steam game.** Rechecked: real.
`Suspend` now also takes the runs being applied and, for each paused thread, scans its stack
from `Esp` to the top of the committed region (`ReturnsIntoRun`, under SEH, no heap). A value
counts as a return into a run only if it is strictly inside the run, the bytes just before it
are a call (`E8`, or `FF /2` in any length: `AfterCall`), and the run changes bytes from that
offset on. The last two conditions keep stale stack data and runs that change only the call's
own operand from causing retries. The 200-attempt limit and "Nothing applied" are as before; the
log line now names the thread and the address. `CommitEngineAt` still passes no runs: it writes
immediates only, which a return address cannot point inside. Test: `Test-ApplierThreads`
(quick, new) builds `applier_threads_harness.cpp` x86 with a real thread waiting in a function
called from a stand-in run; it is seen by its return address, let be when only earlier bytes
change, and let be with no runs given (the old check). The same pattern elsewhere, other code
written while game threads run: `HotPatch` (`K1OffscreenFrame.cpp`) is the two-byte
`mov edi, edi` hot patch, written in one store by design; `WriteSize`
(`K1RuntimeResolution.cpp`, from `DllMain`) and the joystick dead zone (`K1NativeJoystick.cpp`)
write only immediates and data, never instruction boundaries; left as they are. **To check in
game:** a Steam start with `kmrp.log` showing "applied" and no new "stayed inside" line.

## F-13: crash-handler chaining can skip the handler from before KMRP

| | |
| --- | --- |
| Severity / kind | P4 · probable defect, minor · medium confidence |
| Where | `src/controller-native/K1CrashRecord.cpp:497-510` (`KmrpKeepCrashRecord`), :455-480 (`RecordCrash`) |
| Checked by | reading |

`KmrpInstallCrashRecord` keeps the filter that was there first in `g_previous`. When a later
module sets its own, `KmrpKeepCrashRecord` takes first place back and puts that module's
filter in `g_previous`, losing the first one. If the later filter calls the one it replaced,
which is KMRP's, the re-entry test at :458-462 returns `EXCEPTION_CONTINUE_SEARCH`, and the
filter from before KMRP is never called.

**Fix.** Keep the first filter in its own variable and call it when `RecordCrash` is entered
again on the recording thread.
**Verify.** A chain of three filters in `crash_record_harness.cpp`; all three run once.

**Status: Fixed (2026-12-05; committed in `bb285a9`).** Rechecked: real, and wider than written. Besides
the re-entry returning at once, `g_previous` held only the newest replacer, so a second module
that replaced KMRP's (B, then C) would have lost B as well. Now `g_replaced` keeps every
replaced filter (the one from before KMRP and each one `KmrpKeepCrashRecord` took first place
from, up to eight, no repeats), and `CallReplaced` calls them newest first, each once,
stopping at the first that does not return `EXCEPTION_CONTINUE_SEARCH`. A re-entry on the
recording thread calls the next one down. No other module of KMRP's sets a filter
(`SetUnhandledExceptionFilter` and `AddVectoredExceptionHandler` appear nowhere else in `src/`,
`macos/` or `tools/`). Test: a new `chained` case in Test-CrashRecord (a filter before KMRP's,
two after it that each call the one they replaced): all three run, each once. Run against the
old `K1CrashRecord.cpp` it fails with "before-filter was not called"; with the fix every case
passes. [`crash-record.md`](crash-record.md) updated.

## F-03: KPM keeps hooks it already wrote when a later one fails partway

| | |
| --- | --- |
| Severity / kind | P3 · potential risk · medium confidence |
| Where | `third_party/Kotor-Patch-Manager/src/KotorPatcher/src/core/patcher.cpp:181-188` (`ApplyPatches`), :223-280 (`ApplyPatch`) |
| Checked by | reading the fork; the same structure in the 0.7.1 release (`build/research/kpm-0.7.1`, `patcher.cpp:134`, :148, :181) |

`InitializePatcher` first checks the original bytes of every hook (`AllHookSitesReadable`,
:134). If any differ, it waits up to 30 s for SteamStub and then leaves the game unpatched:
nothing is written. After that check passes, `ApplyPatches` applies hooks one by one and
stops at the first failure, keeping the ones already written. Failures that can still
happen there: a patch DLL that will not load, an export that is missing
(`Function not found`, :259-262), a failed wrapper allocation or jump write, or bytes changed
between the check and the write by a patch DLL loaded earlier in the same loop. KMRP's own
DLL applies its in-memory runs from `DllMain` at that point; whether any run overlaps a later
hook site of another patch has **not** been checked.

KMRP's per-object maps (`K1TextLayout.cpp:108, 307, 316, 440, 627`; `K1TextRows.cpp:100, 132,
243, 253`; `K1RuntimeLayout.cpp:51, 359`) are emptied only by the destroy hooks
(`kotor1-native-runtime.hooks.toml:148, 157, 273`). If those are among the hooks not written,
a freed object's address stays in a map, and a new object at the same address takes its state.

**Fix, one of:** in the KPM fork, roll back the hooks of a patch that fails partway; or, at
KMRP's first GUI frame, check that each destroy hook's site holds a jump and turn the
stateful layout off, with a log line, if not. Checking all overlaps of KMRP's runs with the
bundled patches' hook sites (High FPS Fixes, K1DC, Marked Empty Containers) belongs here too.
**Verify.** A configuration with a missing export in the middle of a patch: nothing of that
patch stays written, or KMRP reports it.

*Corrected 2026-12-05.* The audit said each hook's bytes are checked "only when that hook is
reached", and gave a patch changed beforehand by another patcher as the trigger. That is
wrong: the check before `ApplyPatches` refuses that case and writes nothing. It was written
from `ApplyPatches` alone, without reading `InitializePatcher`. The independent review that
found it also said the 0.7.1 release lacks the early check; that is wrong too: 0.7.1 has it
at the same place. Severity lowered from P2 to P3.

**Status: narrowed (2026-12-05; committed in `bb285a9`); the rollback is a proposal for the KPM fork.**
Rechecked in the fork's `ApplyPatch`: each detour loads its DLL, finds its export and checks
its bytes one at a time, so a failure leaves the earlier hooks written. In KMRP's table the
map-filling hooks come before the ones that empty them (`KmrpPanelLayoutStartK1` and
`KmrpPanelControlK1` before `KmrpPanelDestroyedK1` and `KmrpControlDestroyedK1`;
`KmrpTextStringCreatedK1` before `KmrpTextStringDestroyedK1`), so the stale-map case is real if
a failure lands between them. What each trigger looks like now:

| Trigger | Now |
| --- | --- |
| An export the table names is missing | refused at build: `build_native_kpatch.py`, `build_controller_kpatch.py` and `build_bundled_kpatch_config.py` each compare the table with the module's export table before packaging |
| A run of KMRP's shares bytes with a later hook | **already refused at build**, so not a trigger: `build_native_engine.py:75` stops on any run that overlaps a hook of KMRP's patch, `build_bundled_kpatch_config.py:90-133` holds each bundled `.kpatch` (High FPS Fixes, Marked Empty Containers, K1DC) against both of KMRP's patches and every run, and Test-ControllerKpatch (item 2) keeps the controller patch off the recipe's sites. A one-off scan on 2026-12-05 agreed: 82 runs, 131 sites, no shared byte. *Correction:* the audit said this overlap "has **not** been checked"; it is checked on every build. A test written for it today was removed again as a second check of the same thing |
| The module does not load | every detour of that patch fails from its first hook, so none of KMRP's map hooks is written; no stale state |
| Wrapper allocation or jump write fails | not reachable in practice (out of memory at start); left |

Not done, and why: a KMRP-side check of the destroy-hook sites at the first GUI frame would
change the layout path for a case the rows above now make unreachable, with no way to see it
in game here. Rolling back a patch's hooks when one fails is the real fix, and it belongs in
the KPM fork (`third_party/Kotor-Patch-Manager`, branch `kmrp`): a submodule change, so left
for the maintainer to decide. Found on the way: `tools/check_module_exports.py` says it is run
by `Test-ControllerSupport.ps1`, which was deleted in `35f1c77`; nothing runs it now, and the
three builders do its job. Listed under F-08.

## F-01: heavy work in `DllMain` under the loader lock

| | |
| --- | --- |
| Severity / kind | P2 · potential risk, needs the game · medium confidence |
| Where | `src/controller-native/K1RuntimeEngine.cpp:202-224` (`DllMain`), :101 (`InitializeEngine`); `K1KpmApplier.cpp:486-495`; `K1RuntimeAssets.cpp:268-300` (`Initialize`); `K1RuntimeResolution.cpp:268` (`KmrpSettleSavedDisplayMode`) |
| Checked by | reading the calls made from `DLL_PROCESS_ATTACH` |

At process attach, `kmrp.dll` opens and parses the art pack, creates its cache folders and
deletes old caches (`RemoveStale`, `KmrpRemoveStaleCaches`), pauses the other threads with up
to 200 retries of `Sleep(1)`, calls `EnumWindows` and `EnumDisplaySettingsA`, may write
`swkotor.ini`, and patches import tables (`KmrpInstallOffscreenFrame`). The loader lock is held
throughout. On Steam, KPM loads the module from a worker thread with the game running.

Already in place: no heap use and no logging while threads are paused; `KMRP_PREPARE` skips
it all for the installer's workers; it ships and is played.

**Fix.** Keep the engine application and the display-mode settling where they are (they must
come before the game reads its settings). Move the old-cache removal and other housekeeping
to the first frame or a worker. Cap the retry loop's total time.
**Verify.** Application Verifier (Locks) on the CD and Steam games; start with the Steam
overlay, RivaTuner and ReShade loaded.

**Status: partly fixed (2026-12-05; committed in `bb285a9`), not seen in game.** Rechecked: real. The
deletion is the unbounded part: `Initialize` (reached from `DllMain` through
`InitializeEngine` and `KmrpRuntimeAssetsCovers`) removed a whole earlier build's cache and the
old `%TEMP%\KMR*.tmp` folders on the first start after an update. Both now run on a thread of
their own at background priority (`SweepStaleLater`), started after this run's lock file
exists, so the sweep sees this run as running; a thread made in `DllMain` only starts once the
loader lock is let go. Nothing waits for it, and a sweep cut short by the game ending is
finished by the next start. If no thread can be made it runs in place, as before. The same
pattern elsewhere: the controller module's sweep (`KmrpRemoveStaleCaches(..., L"KMC*.tmp"`,
`K1ControllerStandalone.cpp`) runs at its first asset use, not in `DllMain` (that `DllMain`
only calls `DisableThreadLibraryCalls`); left. Kept in `DllMain` on purpose, because each must
come before the game reads its settings or makes its window: the engine application, the
display-mode settling (writes `swkotor.ini`), the import patches and the start size. Not
changed: the 200-attempt retry. Its worst case depends on the timer (`Sleep(1)` is up to
15.6 ms on a default timer, so about 3 s), and it only loops while a thread is inside a run;
capping it would turn some slow starts into "Nothing applied". Left, with this note. Compiled
and run in `Test-OverrideFontMetrics` and `Test-ResourceFolder`, which include the source. **To
check in game:** after an update, `%LOCALAPPDATA%\KMRP\cache` keeps only the current build's
folder once the game has run a minute.

## F-16: pack TGA filter, 32-bit size overflow before the bounds check

| | |
| --- | --- |
| Severity / kind | P4 · confirmed defect, needs a tampered pack · high confidence |
| Where | `src/controller-native/K1AssetPack.cpp:48-75` (`UnfilterTga`); `K1RuntimeAssets.cpp:357-358` |
| Checked by | reading; the module is 32-bit, so `std::size_t` is 32 bits |

`row` is at most 65,535 × 4; `row * height` can reach about 1.7 × 10^10 and wraps in 32
bits. A wrapped value can pass `row * height > size - start`, and the loops then write past
the buffer. `Unfilter` runs before the object's SHA-256 is compared
(`K1RuntimeAssets.cpp:357-358`), so the hash does not stop it. A file can be up to
`kLargestFile`, 256 MB (`K1AssetPack.h:33`). Reaching it needs a changed
`patches\kmrp-assets.pack`, which KMRP's installer writes.

**Fix.** Do the multiplication in 64 bits (`std::uint64_t`) and compare against `size - start`.
**Verify.** `asset_pack_harness.cpp` with a header of 65535 × 65535 × 32 bits.

*Added 2026-12-05* from the independent review. The audit had said the pack parser "checks
every size it reads"; this is the exception.

**Status: Fixed (2026-12-05; committed in `bb285a9`).** Rechecked: still there. A header of 65535 x 65535
does not wrap to a small value (it wraps to about 4.29 x 10^9), but 32768 x 32768 x 4 is
exactly 2^32 and wraps to 0, which passes the old check on a 20-byte file. A search of every
`width * height` and TGA header read in `src/` and `macos/` found **a second copy**:
`FitAtlas` (`K1RuntimeAssets.cpp`) made the same product in `size_t`, and it is given files a
player can put in Override (`OverrideFontFitted`), not only the pack. Both now multiply in 64
bits. `FitAtlas` also refuses a new size past the header's 16 bits a side, which would have been
written truncated, or a new atlas over 64 MB (the largest atlas built is 2048 x 2048, 16 MB).
Not affected: the textures read back from OpenGL (`K1CaptionInk::ReadUploaded`, capped at 8192 a
side) and everything sized from them or from the screen (class select, Pazaak, badges, text
layout). The Mac copy of `FitAtlas` (`macos/patches/kmrp-assets/fonts.cpp`) is built only for
x86_64 and arm64 (`macos/build.sh`), where `size_t` is 64 bits, so it cannot wrap; left alone.
Tests: `asset_pack_harness.cpp` (run by Test-NativeAssetsBank) and
`override_font_metrics_harness.cpp` (Test-OverrideFontMetrics) both try the 32768 x 32768 header;
both harnesses are built x86. Test-OverrideFontMetrics passes.

## F-07: CI compiles no C, C++ or C# and runs no test

| | |
| --- | --- |
| Severity / kind | P3 · confirmed gap · very high confidence |
| Where | `.github/workflows/` (one workflow: `compileall` of `tools/` and `check_links.py`) |
| Checked by | reading the workflow; the 1.6 audit's TST-01 notes the same |

What stands in the way of running tests in CI, each checked:

| Blocker | Files |
| --- | --- |
| `vcvarsall.bat` at a fixed `E:\Microsoft Visual Studio\2022\BuildTools\...` | `testing/regression/Test-AssetPack.cmd`, `Test-WindowsKeyboardNavigation.cmd`, `Test-Xpress.cmd`; `src/controller-native/build_native_runtime.cmd`, `build_controller_standalone.cmd` |
| Quick tests that need built files | Test-ControllerKpatch (`dist/controller/...kpatch`), Test-EngineFields (`kmrp-reference.exe`), Test-KpatchSource (`KMRP.kpatch`), Test-ResolutionGate (`kmrp-native.dll`, `kmrp-assets.pack`) |
| Quick test that needs game files | Test-OverrideFontMetrics (a CD 1.03 or GOG executable and the game's font TXIs) |
| The art pack | built from the game's textures, which cannot be in the repository |

Test-DriverCompatImports reads only committed files and can run in CI as it is.

**Fix.** Find the Visual Studio install with `vswhere` instead of a fixed path. Add a CI
group of the tests that need only the source, and a Windows job that runs it.
**Verify.** The job runs green on a clean runner and fails when a harness test is broken on purpose.

**Status: fixed (2026-12-05; committed in `bb285a9`); the CI job has not run yet (`bb285a9` is not pushed).**
The fixed path was in more places than the table above: both module builds,
`tools/toolchain_identity.cmd`, `src/kpm-runtime/build.cmd`, four test `.cmd` files
(`Test-AssetPack`, `Test-WindowsKeyboardNavigation`, `Test-Xpress`,
`testing/controller/Test-SdlBackend`), `tools/build_linux_installer.ps1`, and 29 Python tests that
read it out of a `set VC=` line. Now one file knows it: `tools/find_vcvars.cmd` (in order:
`KMRP_VCVARS`, the maintainer's E: Build Tools, then vswhere). The scripts call it, and
`tools/vcvars.py` and the Linux installer's script run it with `print`, so the path is not
written twice. The E: path comes before vswhere on purpose: on this PC vswhere finds a newer
Visual Studio (18), which would change the compiler and every build's bytes. All three
orders were tried. Then 25 quick tests were run in a copy of the repository with no `build/`
or `dist/`: all 25 need only the source and the compiler (six failures there came from the
copy leaving out `assets/` and `third_party/Included/`, and from the antivirus refusing a new
`.exe` in `%TEMP%`; none in the real tree). They are `SOURCE_ONLY` in `run_regression.py`,
`--group ci` runs them, and a `windows-tests` job in `.github/workflows/ci.yml` runs that group on
`windows-latest` and prints the failing logs.

*Corrected 2026-12-05.* The audit proposed running `--group quick` in CI as it is. It cannot:
the blockers above. The review listed Test-DriverCompatImports among the tests that need
built files; it does not.

## F-05: offscreen frame cost never measured

| | |
| --- | --- |
| Severity / kind | P3 · intentional, cost unmeasured · medium confidence |
| Where | `src/controller-native/K1OffscreenFrame.cpp:154` (`Ours`), :552 (`Show`), :576 (`SwapForGame`) |
| Checked by | reading |

Each swap copies the whole offscreen buffer into the window before `SwapBuffers` and again
after it (the second keeps an early present finished, issue 14). It also asks the driver
three times (`glGetIntegerv` of the draw binding once, `glIsEnabled(GL_SCISSOR_TEST)` once per
copy), and `Ours()` calls `wglGetCurrentContext` twice. With NVIDIA's threaded optimisation a
`glGet` can wait for the driver's thread. At 3440x1440 with 8 samples each copy moves about
160 MB. The 1.6 audit's GFX-06 (resolves on reads) is the related deferred item.

**Fix, after measuring.** The binding could be tracked in the wrappers that already see each
bind (`BindForGame`, `BindForGameExt`, `MakeCurrentForGame`), as long as nothing else binds
framebuffers outside them, which an overlay might. Keep the second copy unless it is shown
to cost real frame time.
**Verify.** PresentMon frame times with `window-drawn=1` against the default, at 1080p and
3440x1440, anti-aliasing off and 8, on NVIDIA, AMD and Intel.

**Status: Open (rechecked 2026-12-05), nothing changed.** The code is as described: `SwapForGame`
(line 576) asks `glGetIntegerv` for the draw binding, `Show` (line 552) asks `glIsEnabled` for
the scissor test on each of its two calls, and `Ours()` (line 154), which calls
`wglGetCurrentContext`, runs twice in `SwapForGame` before the swap, with one more
`currentContext()` after it. Searched for the same queries elsewhere: `ReadPlain` (line 375)
adds two binding queries and a scissor query, but only when the game reads its own picture
back, not every frame, and `DrawBufferForGame` one binding query per back or front buffer
request. None of it is changed without a measurement, as the fix above says: the queries are
what make the redirect safe against anything else binding framebuffers. It needs the game
and PresentMon, so it is for the maintainer's next play-test session.

## F-12: 64 KB stack arrays in a function called every frame

| | |
| --- | --- |
| Severity / kind | P4 · insignificant cost, stack headroom · high confidence |
| Where | `src/controller-native/K1ControllerPreload.cpp:71-110` (`KmrpControllerGuiMovieK1`: `classPath[32768]`, and `live[32768] = {}` in the loop), :32 (`GameDirectory`), :40 (`CoreAssets`); called each frame from :156 |
| Checked by | reading |

MSVC reserves the whole frame, about 128 KB, and probes it page by page on every call, even
when the function returns early at :78. The time is negligible; the stack use is not small
on the game's main thread.

**Fix.** Move the work after the early returns into a helper that holds the arrays.
**Verify.** The preload harness passes; `dumpbin /disasm` shows no large `__chkstk` in the frame function.

**Status: Fixed (2026-12-05; committed in `bb285a9`).** Rechecked: real. A new `CorePath` helper holds the
32,768-character path on the heap and replaces all four arrays (`classPath`, `live`,
`CoreAssets`'s and, the same way, `GameDirectory`'s, which runs for every queued texture).
Behaviour is the same: an empty path when KMRP's module or the file is not there, as the
untouched zeroed buffer gave before. The same pattern elsewhere: no other local array of 16 KB
or more in `src/controller-native/` runs per frame; the 64 KB read buffer in `FindK1Glyph`
runs once (`std::call_once`) and `g_text` in the crash record is a global. The Mac copies
(`macos/patches/kmrp-assets/assets.cpp`, `fonts.cpp`) hold 64 KB file buffers in load-time
functions, not per frame. The `dumpbin` check is still to do, after the build.

## F-14: SDL partial load leaves stale function pointers

| | |
| --- | --- |
| Severity / kind | P4 · not reachable today · high confidence |
| Where | `src/controller-native/K1ControllerBackend.cpp:199` (`RESOLVE`) |
| Checked by | reading; every later call checks `sdlReady` or `d.pad`, which is set only when SDL started |

A missing export frees the library but leaves the pointers resolved before it set.
**Fix.** Clear them all before returning.

**Status: Fixed (2026-12-05; committed in `bb285a9`).** Rechecked: still unreachable, as written; every
call is behind `sdlReady` (lines 418-423, 562), which stays false, and `attempted` stops a
second load. Now every function is looked up, and on any miss all the pointers are cleared
before the library is freed. The XInput loader just above already cleared both of its
pointers. The Mac copy (`macos/patches/kmrp-controller/backend_sdl.cpp:111`) has the same
pattern, also unreachable (behind `loaded`); changed the same way, syntax-checked only, and
handed over as Mac handoff item 149.

## F-09: controller-native README out of date

| | |
| --- | --- |
| Severity / kind | P3 · confirmed (documentation) · very high confidence |
| Where | `src/controller-native/README.md`: lines 20-80 (history of `kmrp-controller.module` hashes), 108-111 and 135 (`vendor/`) |
| Checked by | `ls src/controller-native/vendor` is empty and untracked; the vendor files are at the folder root; `build_native_runtime.cmd` does not list `K1KpmApplier.cpp`, which comes in through `#include` at `K1RuntimeEngine.cpp:6` |

The README itself says `build.cmd` went on 2026-10-04, so it is not wrong about the files'
existence; it describes a layout and a module that are gone.
**Fix.** Say where the vendor files are now, move the hash history to `docs/history/`, and say
how `K1KpmApplier.cpp` is built.

**Status: Fixed (2026-12-05; committed in `bb285a9`).** Rechecked: as written, and one more stale
reference: `testing/controller/select_controller_path.py`, which the history paragraph named,
is gone. The paragraph moved word for word to
[`docs/history/controller-module-hashes.md`](history/controller-module-hashes.md), marked as a
lab record. The README now says the five vendor files sit in the folder itself since `4db596f`
(2026-11-01), that `K1KpmApplier.cpp` is compiled through `K1RuntimeEngine.cpp`'s `#include`,
and gives the hook counts measured today (38 and 38) beside the table's 2026-10-08 ones.
`check_links.py` passes (1,381 links).

## F-08: one-off patch builders in `tools/`

| | |
| --- | --- |
| Severity / kind | P3 · confirmed redundancy · high confidence |
| Where | `tools/build_*_candidate.py` (10 files, 981 lines); `build_listbox_growth_fix.py`, `build_listbox_top_inset.py`, `build_marker_scale_fix.py`, `build_minimap_zoom_wrapper.py`, `build_movie_resolution_fix.py`, `build_area_fog_fix.py`, `build_hotfix_art.py` (7 files, 898 lines) |
| Checked by | a scan of every tracked file outside `third_party/` for each tool's name: 44 of 134 top-level tools are named only in Markdown; these 17 are among them |

None is run by the build or a test. Those that write the executable check what they read
first, by the input's SHA-256 (for example `build_movie_resolution_fix.py`) or by the bytes
expected at each site (`build_area_fog_fix.py`, `build_marker_scale_fix.py`);
`build_hotfix_art.py` makes art. Other tools named only in documents must stay where they
are, for example `build_binary_inventory.py`, which [`AGENTS.md`](../AGENTS.md) requires.

**Fix.** Move the 17 to `reverse-engineering/experiments/tools/` with a line each in a README,
and update the links. **Verify.** `python .github/scripts/check_links.py` passes.

*Corrected 2026-12-05.* The audit said these tools "check their input SHA-256"; some check the
expected bytes per site instead.

**Status: Kept (2026-12-05), with two corrections.** Rechecked each tool's name across the
code. (1) `build_minimap_split_candidate.py` is **not** one-off: `build_windows_engine.py:25`
imports it, so every build runs it; it must stay in `tools/`. That makes 16, not 17, and the
"None is run by the build" above was wrong for it. (2) These tools are already ruled on, in a
wider list, by the 1.6 cleanup review
([`cleanup-1.6/reviews/installer-tools.md`](cleanup-1.6/reviews/installer-tools.md)): the gold
chain, the candidates, the release art and the one-off asset rewrites, all "move". It keeps the
gold chain where it is until section 2 of [`cleanup-audit-1.6.md`](cleanup-audit-1.6.md) is done,
because that audit's "first named in" column cites them by path (for example
`tools/build_listbox_growth_fix.py:54`). Moving 16 of them now would cut across that plan and
break those citations, so the move belongs to that plan, done in one piece. Found on the way and
also in that review: `tools/check_module_exports.py` ("remove"), whose docstring names
`Test-ControllerSupport.ps1`, deleted in `35f1c77`. The review's condition for removing it,
"check first that `kmrp.dll` is covered too", holds now: `build_native_kpatch.py:319-322`
refuses a module that lacks an export its hooks name. Left for the maintainer, since removing a
tracked tool is that plan's step.

## F-15: a scan of the printed Xbox manual is tracked

| | |
| --- | --- |
| Severity / kind | P4 · decision for the maintainer |
| Where | `docs/reference/kotor-xbox-manual.pdf` (added in `489c4d0`) |

A scan of LucasArts' 2003 printed manual. [`AGENTS.md`](../AGENTS.md) forbids committing the
game's proprietary resources; whether a scanned manual in a public repository falls under
that is the maintainer's call.

*Corrected 2026-12-05.* The audit also asked for the bundled K1DC Windows 7 files
(`standalone-win7/dinput8.dll` and `.asi`) to be pinned by hash at build, as SDL is. They
are committed, not downloaded, and Test-DriverCompatImports already checks both against
reviewed SHA-256 values (`WINDOWS7_REVIEWED`, lines 51-55). That half is withdrawn.

**Status: Open, the maintainer's decision (rechecked 2026-12-05).** `git ls-files` still lists
`docs/reference/kotor-xbox-manual.pdf`. Nothing was changed: removing it from the tree would
not remove it from the history, and whether it stays is not a code question.

## F-04: in-place geometry edits, then guessing whose value it is

| | |
| --- | --- |
| Severity / kind | P2 · architectural, a recurring class of bug · high confidence |
| Where | `src/controller-native/K1TextRows.cpp:241-263` (`departed`, `OwnHeight`), :350 (`StretchAll`, "undo a native layout pass's reset"), :366-385 |
| Checked by | reading, and the history: `227ff74` (issue 106), and GUI-4 and GUI-9 in the 1.6 disposition |

KMRP writes its sizes into the game's own control extents. The game then hands them back as
its own (it saves extents, restores them, and refills lists with the same objects), and KMRP
decides by equality whether a value is its own (`OwnHeight`). Issue 106 grew equipment rows
by about 25 px a visit this way. A size the game authored that happens to equal KMRP's would
be read as KMRP's.

**Fix (targeted).** One shared record of each object's authored extent, taken the first time
KMRP sees it, keyed by address and vtable and cleared by the destroy hooks, read by
K1TextRows, K1TextLayout and K1RuntimeLayout. An "applied N times equals applied once" test
for each transform in the existing harnesses.
**Verify.** Those tests; in the game, the equipment, inventory and abilities screens cycled
20 times at Text Size 100%.

**Status: tests for all three transforms (one added 2026-12-05; committed in `bb285a9`); the shared
record is proposed, not built.** Rechecked which transforms write into the game's extents and
whether each has an "applied again changes nothing" test. Two already did:
`NativeTextRowsHarness.cpp` refills the equipment list six times and checks the row height
(line 344, added with issue 106), and `native_text_layout_harness.cpp` checks that the next
frame changes nothing (line 133). `K1RuntimeLayout.cpp` had none: `runtime_relayout_harness.cpp`
now goes 1280x720, 1920x1080, back, and 1920x1080 again, and checks that the second 1920x1080
pass puts every control and panel where the first did. It passes. (The same size twice in a
row would prove nothing, because `KmrpRuntimeLayoutDimensions` returns at once for it.) The
shared authored-extent record is a change to three files that hook the game's screens, and
what it fixes, a game size that happens to equal KMRP's, has not been seen; it should be built
when it can be tried on those screens in the game, not blind.

## F-11: Windows and Mac copies of platform-neutral logic

| | |
| --- | --- |
| Severity / kind | P3 · architectural · high confidence |
| Where | for example `src/controller-native/K1Rumble.cpp` and `macos/patches/kmrp-controller/rumble.cpp` (1,292 lines each); `K1TextRows.cpp` and `macos/patches/kmrp-layout/text_rows.cpp` |
| Checked by | `diff --strip-trailing-cr`: 716 of the 1,292 lines of `K1Rumble.cpp` have an identical line in the Mac file; `227ff74` changed both text-row files ("not built there") |

The pure parts (BioWare's rumble table, KMRP's patterns, the mixer, text-row decisions, HUD
tables) are kept twice and fixed twice. The existing `*Policy.h` headers and the
`macos/tools/*.c` files compiled into the Windows module show the way to share them;
addresses and hook glue stay per platform.

*Corrected 2026-12-05.* The audit said `diff` found no shared lines. The Mac file has CRLF
line endings and the Windows file LF; with line endings ignored, more than half are the same.

**Status: deferred to after the Mac handoff (rechecked 2026-12-05).** Both rumble files are
still 1,292 lines. Sharing them means the Mac build compiling Windows sources, which nobody
can build or run here; the 1.6 plan already puts that after the Mac handoff. One case of the
reverse was found and handed to the Mac: the SDL partial-load pattern fixed in F-14 is also in
`macos/patches/kmrp-controller/backend_sdl.cpp` (Mac handoff item 149).

## F-10: oversized files and functions

| | |
| --- | --- |
| Severity / kind | P3 · architectural · high confidence |
| Checked by | `wc -l`; function lengths by a brace-matching script over the C, C++ and C# sources (approximate) |

`K1NativeJoystick.cpp` 8,357 lines, `KmrpPatcher.cs` 5,551, `K1XboxControls.cpp` 5,063;
`FillNativeJoystickBufferK1` about 532 lines, the `MainForm` constructor 493, `KmrpXboxHudK1`
482. **Kept for now:** the 1.6 audit deferred these splits (S-1, S-3, S-4, S-5) until the Mac
handoff, so that open fixes do not lose their places. Split along existing seams when that
time comes.

**Status: kept (rechecked 2026-12-05).** The three file sizes are unchanged (8,357, 5,551 and
5,063 lines).

---

## What is deliberately not on this list

These were read and found sound; changing them is not recommended.

- `K1KpmApplier.cpp`: every original byte checked before any write, all or nothing, written
  runs put back on failure, no heap use while threads are paused.
- `K1CrashRecord.cpp`'s design: a helper thread to write, the loader-lock test, three dumps
  kept, the log rotated at 1 MB, `dbghelp.dll` only from System32.
- Library loading: SDL only from owned absolute paths with restricted search; XInput,
  cfgmgr32 and dbghelp only from System32.
- `K1AssetPack.cpp`'s index parser (counts, offsets, names that cannot leave the folder);
  F-16 is the one exception, in the filter, not the index.
- The hook-table approach with original bytes and target hashes; the offscreen frame's
  switches (`window-drawn`, `import-slots`); the K1DC workarounds until K1DC fixes them.
- Process-lifetime allocations (the engine block, kept textures): intentional and bounded.

## Not covered

About 7,000 of some 147,000 first-party code lines were read closely, chosen by risk, and
`src/controller-native` was searched as a whole for allocation, unsafe string calls, unbounded
`wsprintf`, divisions, threads, locks, library loading and global containers. Not read
closely: most of the controller sources (K1ControllerLayout, K1Rumble, K1Xpress,
K1ButtonRemap), K1TextOptions, K1HudOptions, K1PcHud, the popup and party sources, most of the
installers, the macOS patches and tools, and the Python tools. No compiler warnings, static
analysis, sanitizer output or coverage exists to read. Nothing was tried in the game.

## Verifying by hand

```powershell
git -C "E:\KMRP - KOTOR Modern Restoration Patch" log -1 --format=%H
```

```powershell
Select-String -Path testing\run_regression.py -Pattern "Test-CrashRecord"
```

```powershell
Select-String -Path testing\regression\*.cmd, src\controller-native\*.cmd -SimpleMatch "E:\Microsoft Visual Studio"
```

```powershell
git diff --no-index --ignore-cr-at-eol --stat src\controller-native\K1Rumble.cpp macos\patches\kmrp-controller\rumble.cpp
```

Each finding's **Checked by** row names the lines to read.
