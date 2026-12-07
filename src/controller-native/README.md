# The KMRP controller module

This directory is the **canonical, authoritative source** for KMRP's module.
Project sources are tracked here; SDL headers come from a hash-verified SDK
under ignored `build/deps`.

**Since 2026-10-05 two modules are built from this directory, one for each patch
KMRP ships** (both run under KOTOR Patch Manager's runtime, and neither needs the
other):

| Module | Built by | Goes into | What |
| --- | --- | --- | --- |
| `build\native-runtime\kmrp-native.dll` | `build_native_runtime.cmd` (`KMRP_NATIVE_RUNTIME`) | `KMRP.kpatch`, id `kmrp` (`tools/build_native_kpatch.py`), 28 hooks | these sources with the `K1Runtime*.cpp` files (the engine applier's embedded recipe, the resource bank, the resolution switch, the panel layout, the NVIDIA step), `K1KpmApplier.cpp`, `K1KeyboardNavigation.cpp`, the two popup files and the macOS C tools for the blended sizes. No controller source since 2026-10-31 (issue 82, F1): KMRP's own frame, movie, save and mipmap work is in `K1CoreFrames.cpp`, and what both modules need is in the shared files below. Until then the controller sources were compiled in as well, for those few functions and with about 20 KB of their data, though the patch has installed no controller hook since 2026-10-05 |
| `build\controller-standalone\kmrp-controller.dll` | `build_controller_standalone.cmd` (`KMRP_CONTROLLER_STANDALONE`) | `KOTOR 1 Native Controller Mod + Xbox HUD.kpatch`, id `kmrp-controller` (`tools/build_controller_kpatch.py`), 36 hooks | the controller sources, `K1XboxHud.cpp` and `K1ControllerStandalone.cpp` with its own file bank; none of the `K1Runtime*.cpp` files ([`docs/controller-standalone.md`](../../docs/controller-standalone.md)) |

`build_kmrp.ps1` runs both scripts and embeds both patches in the installer, whose
Controller Support switch decides whether the second is installed. (From
2026-10-04 to 2026-10-05 there was one module, `kmrp-native.dll`, with controller
support as an option of the one patch.) The hook counts in the table are what the two
tools returned on 2026-10-08; on 2026-12-05 `build_native_kpatch.all_hooks()` returns 38
and `build_controller_kpatch.hooks()` 38.

`K1KpmApplier.cpp`, the in-memory engine applier, is not named in
`build_native_runtime.cmd`: `K1RuntimeEngine.cpp` includes it (line 6), so it is compiled
as part of that file, with the engine data that file supplies.

Until 2026-10-04 there was a third module, `kmrp-controller.module`, of the four-patch
edition, built by `build.cmd`, which went with that edition. Its size and SHA-256 in each
installer that carried it are in
[`docs/history/controller-module-hashes.md`](../../docs/history/controller-module-hashes.md).
The SDL backend is described in
[the hybrid backend reference](../../docs/controller-sdl-backend.md). The
reverse engineering behind the native path is in
`reverse-engineering/retained-xbox-gui-events.md`; the architecture and the full
mapping are in `docs/controller-native-path.md`.

| File | Whose | What |
| --- | --- | --- |
| `K1ControllerStandalone.cpp` | KMRP | only in the standalone controller patch (`build_controller_standalone.cmd`, `KMRP_CONTROLLER_STANDALONE`; `docs/controller-standalone.md`): its embedded files unpacked and registered, the default settings file, the module entry point. No engine change |
| `K1ControllerBackend.cpp` / `.h` | KMRP | XInput and SDL/HIDAPI state normalization, active-device selection and rumble |
| `K1ControllerLayout.cpp` / `.h` | KMRP | Options → Gameplay entry, modal Controller Layout panel, live glyph refresh, callbacks and explicit control ownership |
| `K1NativeJoystick.cpp` / `.h` | KMRP | the native path: supplies the joystick device KOTOR's retained console input system expects, so the engine's own handlers drive movement, buttons, menus, camera and free look |
| `K1XboxHud.cpp` | KMRP | only in the standalone controller patch: the Xbox-style HUD's runtime half, two hooks (`CSWGuiMainInterface::DrawMap`, `CSWGuiTargetActionMenu::Draw`) that lay the live HUD out as the Xbox one while the pad is in use, from `K1XboxHudLayout.inc` (written by `tools/build_xbox_hud.py`), put the game's own back for mouse and keyboard, and draw the first slot and the party's bars (`docs/controller-xbox-hud.md`) |
| `K1Rumble.cpp` / `.h` | KMRP | rumble: BioWare's 22-row `rumble.2da`, KMRP's `KMRP_…` patterns, the mixer that plays both, and the hooks that feed it (`docs/controller-rumble.md`) |
| `K1CoreFrames.cpp` | KMRP | only in KMRP's module: its GUI and movie frame hooks (`KmrpCoreGuiWorkK1`, `KmrpCoreMovieWorkK1`), the save-game buffer fix and the hardware mipmap correction (from `K1NativeJoystick.cpp`, 2026-10-31) |
| `K1EngineMemory.h` | KMRP | both modules: `FieldAt`, `EngineFn`, `LooksLikePointerK1`, `IsReadableK1`, inline (from `K1NativeJoystick.cpp`) |
| `K1GuiControls.h` | KMRP | both modules: a control's fields, extent and text width, the layout log, inline (from `K1ControllerLayout.cpp`) |
| `K1MovieWindow.cpp` / `.h` | KMRP | both modules: the movie window blacked, its bars painted, the player followed (from `K1NativeJoystick.cpp`) |
| `K1CursorConfinement.cpp` / `.h` | KMRP | both modules: the mouse kept inside a fullscreen window, issue 20 (from `K1NativeJoystick.cpp`) |
| `K1StatusSummary.cpp` / `.h` | KMRP | both modules: the status summary laid out for the drawn text; its A badge is the controller's (`StatusSummaryBadgeK1`) (from `K1ControllerLayout.cpp`) |
| `K1PartyPortraits.cpp` | KMRP | both modules: the Party Roster Limit 32 portraits repaired; in KMRP's module it finds no bindings and does nothing (F1 report) (from `K1NativeJoystick.cpp`) |
| `K1PopupFit.cpp` | KMRP | the message popup fitted to its contents, the Mac's `popup_fit.cpp` on Windows' offsets (2026-09-30; `docs/windows-changes-from-macos.md`, item 1). Not controller code: part of KMRP's patch, not of the controller patch |
| `K1GrantedPopup.cpp` | KMRP | the granted popup's rows like the inventory's, the Mac's `granted_popup.cpp` on Windows' offsets (2026-09-30; item 10). Not controller code either |
| `K1XboxControls.cpp` | Saul0097, modified by KMRP | movie skipping, the action bar, focus fixes, cursor and device-switch policy |
| `K1InputDevice.cpp` / `.h` | Saul0097, modified by KMRP | XInput reading and the last-input-device state the prompts depend on |
| `exports.def` | Saul0097, modified by KMRP | not linked: kept for the upstream diff below. The two modules link export lists made from their hook tables at build time (`build/controller-standalone/controller-exports.def`, `build/native-runtime/native-exports.def`), and `tools/check_controller_drift.py` checks every name in them is defined |
| `kotor1.hooks.toml` | Saul0097, modified by KMRP | hook addresses, including the native entries |

The files that came from Saul0097's project (`K1XboxControls.cpp`, `K1InputDevice.cpp`
and `.h`, `exports.def`, `kotor1.hooks.toml`) sit in this folder beside KMRP's own. Until
2026-11-01 they were in a `vendor/` subfolder (`4db596f`, which also cut the XInput file
down to `K1InputDevice`). That name said where the files came from, not whose most of the
module is: by the measurement in `THIRD_PARTY_NOTICES.md` (2026-09-29), 74% of the module's
C++ (9,986 of 13,563 lines) and 38 of its 44 hooks were KMRP's, and even inside the
three vendor files 1,843 of 5,420 lines were KMRP additions.

## Why the vendor files are copied in rather than referenced

They used to be compiled straight out of a clone of Saul0097's repository under
`build/research/KPM-Xbox-Controls-K1/`, which is ignored by this repository's
`.gitignore`. That meant the build's real inputs were untracked: roughly 900
lines of KMRP's own module, and about 840 lines of KMRP modifications to
Saul0097's files, existed only as working-tree edits inside somebody else's
checkout, with his GitHub as the only remote in reach. A `git clean -xfd`, or
simply re-cloning, would have destroyed all of it.

The upstream project is MIT, and KMRP ships it as an Advanced Settings
component -- opt-in until 2026-09-24, on by default since -- with full
attribution; see `THIRD_PARTY_NOTICES.md`. So the modified sources are tracked
here, and the delta against upstream stays readable as
`third_party/Included/KPM-Xbox-Controls-K1-1.2 by Saul0097/KMRP-CONTROLLER-MODULE.diff`,
the convention this repository already used for its changes to that project.

The clone under `build/research/` is left pristine and is **not** part of the
build. **Regenerate the diff whenever the five files change**, not only after an
upstream update: copy upstream's `K1XboxControls.cpp`,
`K1InputDevice.cpp`, `K1InputDevice.h`, `exports.def` and
`kotor1.hooks.toml` into an empty git repository and commit them, copy ours over
the top (the five files from this folder), and write `git diff` to that file.
Applying it to a checkout of upstream commit `78e7eaa` must reproduce all five
exactly.

Two traps, both hit on 2026-09-25. Write the diff with `git diff
--output=<file>`, never through a PowerShell pipe or `$(...)`: PowerShell strips
the carriage returns from captured lines, and the result no longer applies.
And leave `core.autocrlf` at this machine's `true` in the scratch repository:
forcing it off changes every upstream blob hash in the diff's `index` lines,
because upstream's files are CRLF, and turns line endings into content changes.
With `true`, the round trip writes `exports.def` with CRLF where the tracked copy
is LF, so compare that one file with line endings ignored.

*Corrected 2026-09-24:* this section named `KMRP-RUNTIME-PATCH.diff` as the
vendor delta. That file is the KOTOR Patch Manager runtime's 16-line
`SelfModuleDir` patch; commit `2f2206c` had overwritten it with the vendor delta,
which was never regenerated after and had fallen hundreds of lines behind these
files. The runtime patch is restored, and the vendor delta has its own file,
regenerated and checked to reproduce the five files.
