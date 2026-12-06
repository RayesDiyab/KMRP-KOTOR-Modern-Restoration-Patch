# Crash audit of the native modules, December 2026: findings and fixes

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md).

**Kind: working record (tracker).** A player's game crashed five times in KMRP 1.6. It was
traced to the Xbox-style HUD writing -1 into a byte of the game's target action menu (C-01
below). On 2026-12-06 the code of both native modules (`kmrp.dll` and
`kmrp-controller.dll`, all of `src/controller-native/`) was read again for bugs of the same
kind: code that is safe only because of how memory happens to be laid out, or because of the
game's state at the time. Each finding names its trigger and how it was checked. Set its
**Status** as it changes.

This list does not repeat [`audit-2026-12-findings.md`](audit-2026-12-findings.md) (the
engineering audit of 2026-12-05), which is about the build, tests and structure.

## The build this describes

| | |
| --- | --- |
| Commit | `master` at `fcb4828b7dcf68f8ba4c7ff812873c9b854e4ae3`; the fixes below are in the commit after it |
| Working tree | the issue 122 font work was uncommitted (assets, `tools/`); no finding touches it |
| Game addresses | `VA` (image base 0x400000), as in the hook tables |
| Executable read | GOG `swkotor.exe`, 4,042,752 bytes, SHA-256 `9C10E045...DEA91435` (`build/controller-standalone/game-gog/`) |
| Player's crash | `kmrp-controller.dll` build stamp `0x1D93424F`, SHA-256 `2F586BE3...DCDA5587A` (the same file is in `build/verify/steam/patches/`) |
| Line numbers | at that commit; recheck them before editing, as the files move |

**How it was checked.** Five read-only reviews ran side by side, one for each group of
source files. Each read every line of its files and checked each engine call it suspected
against the maintainer's own private reverse engineering of the game (the matching
reconstruction, whose functions are byte-identical to the executable, and the raw
reconstruction). Every finding below was then checked again by reading the source and the
engine code it names before it was changed. **Nothing was tried in the game.** The two
modules were compiled after the fixes, and the 39 tests of the quick group pass
(`run_regression.py`, run by name: the untracked `Test-CodePage` of the issue 122 work has no
runner row yet). A first run had `Test-TextOptions` fail on `fnt_d10x10b` while another build
was remaking the asset pack in the same folder; run again alone, it passed. A separate scripted check compared engine calls with
the game's `ret N` (see [that check](#the-argument-count-check)).

**Status values:** **Open** (confirmed, not fixed) · **Fixed** (compiled and committed; not
seen in game unless said) · **Kept** (left as it is on purpose, with the reason) ·
**Disproven**.

## Work order

| ID | Title | Verdict | Status |
| --- | --- | --- | --- |
| C-01 | Xbox HUD names slot -1 in the target action menu: the crash of 2026-11-26 | Confirmed, the player's crash | Fixed |
| C-02 | D-pad on the Abilities screen with an empty Powers or Feats list | Plausible | Fixed |
| C-03 | Device count raised one frame before the pad's state block exists | Plausible | Fixed |
| C-04 | Background prebuild empties a size's folder the game is reading | Confirmed in code; needs a failed art helper | Fixed |
| C-05 | Out of memory in the asset code throws out of a hook or a thread | Plausible | Fixed |
| C-06 | Badge overlay files a label into a panel already destroyed | Plausible | Fixed |
| C-07 | Font reload after a size change can free the glyph data every font uses | Confirmed in the engine; needs a missing `.txi` | Fixed |
| C-08 | Rumble calls the engine on a cached player pointer during load screens | Plausible | Fixed |
| C-09 | Controller patch's first unpack runs on two threads at once | Plausible | Fixed |
| D-01 | Panel controls freed before the engine's `RemovePanel` | Disproven | Disproven |

## C-01: the Xbox HUD names slot -1 in the target action menu

**What the player saw.** Five crashes on 2026-11-26, between 3 and 82 minutes into a
session, all identical: `ACCESS_VIOLATION` at `0x00685840`, `mov dl, [ecx+0x208]`, reading
a page that is reserved but not committed. K1 Crash Logger blamed `kmrp.dll`, from a weak
stack hit; the real caller was `kmrp-controller.dll`.

**What the engine does.** `0x00685840` is `CSWGuiMainInterfaceAction::IsActive`. It is
called from `CSWGuiTargetActionMenu::SetTarget` (`0x00685CB0`, the routine that sets the
name above the target, called `kUpdateNameLabel` in our code):

```text
nMenu = (signed char) menu+0x1AEB                 ; m_nSelectedMenu
if (m_aActions[nMenu].IsActive() && nMenu >= 0 && m_aLists[nMenu].count > 0)
    name = the selected action's name
else
    name = target->GetDisplayName()
```

`IsActive` runs before `nMenu >= 0` is tested. `m_aActions` starts at menu+0x54 and each
action is 0x71C bytes, so slot -1 reads from menu-0x6C8 up to menu-0x18C.

**The registers prove it.** In every log `ESI = 0xFFFFFFFF` (the slot), `EAX = 0xFFFFF8E4`
(-0x71C, the slot times the stride) and `EDI` is the menu. The menu is CSWGuiMainInterface+0xBC,
and on the player's PC that object always began 8 bytes into a page whose previous page was not
committed. The game's own check that follows the read would have thrown the value away.

**What our code did.** `K1XboxHud.cpp`, the Xbox layout's frame, kept the target's name in
the name bar by writing -1 into +0x1AEB, calling `SetTarget`, and putting the byte back. The
player's own DLL, disassembled at the return address on their stack (`+0x31849`):

```text
10031830  mov  al, byte ptr [ecx+0x1aeb]    ; was = named
1003183A  mov  eax, 0x685cb0                ; SetTarget
10031840  mov  byte ptr [ecx+0x1aeb], 0xff  ; named = -1
10031847  call eax
10031849  mov  al, byte ptr [esp+0x2f]      ; <- return address in the crash log
```

**Trigger.** Controller on, Xbox-style HUD on (the default), a target selected, and the pad's
focus on one of the target's action slots. Every frame in that state makes the call. It has
been in the code since `1e10257` (2026-10-05), so 1.6.0 and 1.6.1 both have it.

**Fix.** The named slot is set to the focused slot (0 to 2 at that point, already checked),
and that slot's list count is set to 0 for the one call, then both are put back. The test
then fails on the count, and the engine shows the target's name, as intended. Neither
`SetTarget` nor the `SetNameLabel` it calls (`0x00685AF0`) reads the lists (checked in the
matching reconstruction). The Mac copy (`macos/patches/kmrp-controller/xbox_hud.cpp`) had the
same code and has the same fix, untested on the Mac:
[handoff item 156](macos-handoff-1.6-to-1.6.1.md#156-the-xbox-huds-name-bar-no-longer-names-slot--1-windows-2026-12-06-crash-audit-c-01).

**Workaround for 1.6.0 and 1.6.1:** `[Hud] Style=PC` in `KMRP\controller.ini`, or the
`xbox-hud` option off in KOTOR Patch Manager.

**Status: Fixed** (`K1XboxHud.cpp`, Xbox frame's name bar). Not seen in game.

## C-02: D-pad on the Abilities screen with an empty list

**What the engine does.** In its Powers view (CGuiInGame+0xBC0 = 1) or Feats view (= 2), the
Abilities screen's input handler (`0x006AE5F0`) hands every direction to
`CSWGuiAbilityList::HandleInputEvent` (`0x006CDD80`) for the list at panel+0x3F78 or +0x3F88.
That routine never tests the list's count. Up on an empty list sets the page to count-1 = -1
and reads `element[-1]`, and every direction ends by reading `element[page]`.

**What our code did.** `NavigateFocusK1` (`K1NativeJoystick.cpp`) dispatches the pad's
directions straight to that handler, because the Abilities screen is in
`K1_NATIVE_DIRECTION_PANELS`. The vanilla PC never sends it these events. The engine's own X
handler refuses to switch to an empty Powers view. But nothing resets the view when the
party member changes to one whose list is empty, except for a non-Jedi in Powers view.

**Trigger (unproven).** The Powers or Feats view, then a party member with an empty list
(likely only with modded characters), then any direction. Whether vanilla content can have
an empty list was not established.

**Fix.** `AbilityChartEmptyK1` reads the view and the list's pointer and count, and the
press is spent without a dispatch when that list is empty. The record emitter's other path
sends native direction codes only when no tab strip is up, and the Abilities screen is shown
only under the in-game menu's strip.

**Status: Fixed.** Not seen in game.

## C-03: the device count is raised before the pad's state block exists

**What the engine does.** `CExoRawInputInternal::GetLastState` reads
`[rawInput+0x30] + (device-2) * 0x74` with no null check. That was the null read at
`0x005E399B` that crashed free look before, documented above `EnsurePadStateK1`.

**What our code did.** The GetEvents hook (`NativeJoystickInitK1`, at GetEvents' entry,
`0x005E24E0`) registers the pad on a new input object and raises its device count to 3.
`EnsurePadStateK1`, which allocates the block, ran only from the GUI frame and the movement
hook, so for one GetEvents call the engine could poll device 2 with no block.

**Trigger (unproven).** The first frame after the game rebuilds its input object (a movie
does), in free look with the stick pushed.

**Fix.** `NativeJoystickInitK1` calls `EnsurePadStateK1` right after registering. It
allocates only when the slot is null, so a real DirectInput pad keeps its own block.

**Status: Fixed.** Not seen in game.

## C-04: the background prebuild empties a folder the game is reading

**What our code did.** `K1RuntimeAssets.cpp`, `BuildSet`: when an art helper fails while the
game's files are present (each helper reads the 106 MB texture pack whole, which a game short
of memory can fail), the size's set is used but not sealed, so it has no `.complete`
marker. The size's folder is then given to the game as it is (`view = set`). The
background thread `Prebuild` then goes through every display size, this one included. It
finds no marker, and `Build` begins with `RemoveFlat(directory)`, emptying the folder the game
has already listed, while the game runs. The game lists a folder once; a listed file that is
gone cannot be opened (the module's own comment above `RemoveFlat`). The set holds `.gui`
layouts, `tutorial.2da` and the swoop HUD's models.

**Trigger.** A start in which an art helper fails. Confirmed by reading; not seen.

**Fix.** `givenSizes` holds every size whose set this run has made for the game. It is
filled under the build lock in the same block as `BuildSet`, so Prebuild cannot slip in
before the folder is given. Prebuild skips those sizes. The game's own thread still remakes
an unsealed set when it returns to that size, while nothing reads it.

**Status: Fixed.** Not seen in game.

## C-05: out of memory throws out of a hook or a thread

**What our code did.** `kmrp.dll` is built with `/EHsc`, so a `std::vector` that cannot be
allocated throws `std::bad_alloc`. The asset code allocates the texture pack's blocks (up to
48 MB), whole files (up to 256 MB) and font atlases (several planes up to 64 MB each) in a
32-bit process. The 2026-11 audit (THR-3) caught exceptions only in the installer's
`KmrpRuntimeAssetsPrepare`. In the game:

- an exception out of the `Prebuild` thread ends the process;
- one out of `KmrpRuntimeAssetsDimensions` or `KmrpRuntimeApplyTextPreferencesK1`, which the
  game's thread reaches from hooks, passes through the engine's frames.

**Trigger (unproven).** A size or font made in the game (a cleared cache, a new display mode,
Modded Font with a large Override atlas) in a game near its address-space limit.

**Fix.** `Unthrown` wraps both entries the game's thread calls: an exception is logged and
the call answers "not done", which every caller already handles (the size keeps the old
files, logged as `assets-failed`). In Prebuild each size has its own `try`, and one that
fails is skipped.

**Status: Fixed.** Not seen in game.

## C-06: a badge label filed into a destroyed panel

**What our code did.** `K1XboxControls.cpp`: `ShowK1BadgeOverlay` files a new badge label
into `g_k1BadgePaintPanel`, the panel painted last, with `CExoArrayList::Add`
(`0x00671C00`), which can reallocate. The button-width code reads the same panel's buttons.
Only the next paint sets that variable, and some callers run before the paint in a frame:
the layout entry's prompt, the Pazaak and class-select fills. `ForgetK1BadgeOverlays`, called
as a panel is destroyed, did not clear it.

**Trigger (unproven).** The front panel destroyed between two frames (loading a save from
Save/Load), and in the next frame, before the paint, a first badge for a button that had
none.

**Fix.** `ForgetK1BadgeOverlays` clears `g_k1BadgePaintPanel` when it is the panel being
destroyed. The callers then use the button's own parent, as they do with no paint panel.

**Status: Fixed.** Not seen in game.

## C-07: the font reload after a size change can free every font's glyph data

**What the engine does.** `0x00422AF0` loads a texture's TXI into the `CAurFontInfo` at
texture+0x38, the object every `CAurFont` of that name points at. Disassembled from the GOG
executable:

```text
00422B72  call 0x44c740            ; LoadResourceFile(name, ".txi", &size, 1)
00422B7C  test esi, esi
00422B7E  jne  0x422baf            ; found: parse it
00422B80  mov  esi, [edi+0x38]     ; not found:
00422B89  call 0x420610            ;   ~CAurFontInfo
00422B8F  call 0x6fa390            ;   free
00422B9D  mov  dword ptr [edi+0x38], 0
...
00422C19  mov  eax, [esi+0x1c]     ; parsed, but no glyph coordinates:
00422C1E  jne  0x422c37
00422C22  call 0x420610            ;   the same destroy and free
00422C30  mov  dword ptr [edi+0x38], 0
```

The game runs this once, when a texture is made.

**What our code did.** `ReloadFontMetrics` (`K1RuntimeResolution.cpp`, after every resolution
change) called it again on every live texture that has font info, in place. Where the `.txi`
cannot be found at the new size, or has no glyph coordinates, the object every font still
points at was freed, and the next text drawn read freed glyph arrays. That applies to a TPC
font whose TXI is embedded (the lookup is for a loose `.txi`), or to a size's files missing.
(Corrected 2026-12-06: the lookup asks the resource manager for a TXI, which gives a loose
`.txi` first and else the TPC's own, `0x0070C920`, as the maintainer's own reverse engineering found, so an
embedded TXI is found; a size's files missing is the case that remains.)

**Fix.** The load is given a fresh object (with +0x38 null, it makes one at `0x00422B2C`, as
at creation), and the fonts' object is kept aside. A load that gives glyphs has its contents
swapped into the fonts' object, and the fresh object, now holding the old arrays, is freed as
the engine frees it. A load that frees or skips leaves the fonts' object as it was, so the
text keeps the old size's metrics. `CAurFontInfo` is 0x30 bytes with no vtable (matching
reconstruction): floats, then the glyph arrays at +0x18 and +0x24. The log has a
`font-metrics-kept` line when a font was left as it was.

**Status: Fixed.** Not seen in game; a resolution change should look exactly as before.

**Corrected 2026-12-06.** "With +0x38 null, it makes one" holds on one of the load's two paths
only. The load reads the texture's TXI-loaded flag (texture+0xE6, vtable +0x34); every load
sets it at its end; FreeImage (`0x0041F570`) clears it, called by the texture's reset
(`0x00420670`) and by every load of its picture (`0x0041F6A0`). With the flag clear it looks the
TXI up again and makes the object as described. With it set it parses the copy of the TXI the
texture kept at that load into +0x38 as it is: a null there crashes in the first field
(`ParseField` on a null `this`, `0x0042223A`), and no coordinates can be read, because the list
reader (`0x00421FF0`) takes its lines from the resource stack, which holds no TXI on that path.
Parsing in place on the lookup path has one more fault: each coordinate list is resized by
`0x00421310`, which copies the old count of entries into a buffer of the new count. All of
this was seen in game on the second site below. A resolution change reloads every picture,
which clears the flag (and it was measured reading the new size's coordinates, 2026-10-04), so
this site took the lookup path and the fresh object was safe there; it now goes through the
same two-path routine as the second site. Checked 2026-12-06 against the maintainer's own
reconstruction of `CAurTextureBasic::Init`, `FreeImage`, `Reset` and the list resize: it
agrees on every point above.

**Second site, found and fixed 2026-12-06.** The audit stopped at the first call. The text
options page makes the same call: `ReloadFonts` in `K1TextOptions.cpp` ran `0x00422AF0` in
place on every font texture whenever the Text Size or the font style changed, so a font whose
`.txi` could not be found or had no glyph coordinates had its `CAurFontInfo` freed under every
font the same way. It was found by the check of the Mac for these risks
([handoff item 159](macos-handoff-1.6-to-1.6.1.md)), whose `fonts::Reload` is that routine's
twin. A change of font resets each font texture first, so its load takes the lookup path; a
change of size alone does not, so its load takes the stored-TXI path.

Seen in game 2026-12-06 with Original Font, in the test game at 3440x1440: the old in-place
call crashed on the third size step with a corrupt heap (freeing the old coordinate array at
`0x0042138E`, under the lookup path's line loop at `0x00422BFB`). The fresh-object swap above
crashed on a size step (`ParseField` on a null `this`). A fresh, zeroed object given on every
path stopped the crash but blanked all text: the stored-TXI path left every coordinate at zero
(read from the running game: 256 entries, all 0).

Both Windows sites now call one routine, `KmrpFontInfo::Reload` in `K1FontInfoReload.h`. A
texture with the flag set is not loaded: `KmrpFontMetricsLoadedK1`, the hook at the load's
common return (`0x00422CC1`), scales its five measures from what they are to the size in use,
which is all that path could change, and its glyph coordinates stay. A texture with the flag
clear gets the fresh-object swap, with the fresh object zeroed and taken from the engine's heap
(`0x006FA7E6`), so the resize copies nothing; the swap happens only when the load left it with
glyphs. The engine routines are passed in, so the text options harness stands in for them.
`K1_TXI_LOAD` (`0x00422AF0`) and `K1_FONT_INFO_DESTROY` (`0x00420610`) are named in
`K1EngineAddresses.h`. `text_options_harness.cpp` models both paths, the flag and the reset,
and checks in each of its 70 fixtures that the object every font reads stays the same, holds
the newest TXI after a change of font, is left as it was when the TXI cannot be read or has no
glyphs, and is only rescaled on a size step; it fails on the null-slot version and on the
always-load version and passes now. The native runtime module builds and the quick group
passes (43). **Seen in game 2026-12-06:** HD Font two size steps, Original Font, five size steps
up and down, HD Font again, two more steps: no crash, all text drawn at every step, glyph
coordinates read back from the running game correct, no marks over spaces.

## C-08: rumble calls the engine on a cached player pointer during load screens

**What the engine does.** `CClientExoAppInternal::GetPlayerCreature` (`0x005F1420`) returns a
pointer cached by object id alone. The engine's `UpdateRumble` does nothing on frames with
no frame time, a fade or a load screen.

**What our code did.** `KmrpRumbleTickK1` (`K1Rumble.cpp`) runs every frame, those frames
included, and called `GetServerCreature`, two virtual hit-point calls, `GetEquippedItemID`
and a walk of the visual effects on that pointer. `IsReadableK1` cannot tell a freed object
from a live one.

**Trigger (unproven).** A frame in a load in which the player's objects are gone but the
cached pointer is not yet replaced.

**Fix.** On those frames (`EngineSilent`, which reads only the input object and the GUI) no
engine call is made on the character, and health is taken afresh afterwards, so a change
across a load is not felt as a hit. The motors were silent on those frames already.

**Status: Fixed.** Not seen in game.

## C-09: the controller patch's first unpack on two threads at once

**What the engine does.** Movies play on a thread of their own: `0x00405B30` runs `PlayLoop`
(`0x00404C80`), and our movie-frame hook (`0x00404D96`) is inside `PlayLoop`.

**What our code did.** That hook asks for the controller patch's folder
(`KmrpControllerGuiMovieK1` calls `KmrpRuntimeAssetDirectory`), whose first call unpacks the
bank (`Unpack`, `K1ControllerStandalone.cpp`). The game's thread calls it as well (resource
lookups, SDL, the GUI preload). With no lock, two first calls could write `files` and `cache`
together. The second one's `CREATE_NEW` would fail, which marks the bank failed and loses the
button pictures.

**Trigger (unproven).** The first movie frame before the game's thread has finished its own
first unpack; most likely with `kmrp-sdl3.dll` beside the game, which skips SDL's early
unpack.

**Fix.** `Unpack` holds an SRW lock for its whole length.

**Status: Fixed.** Not seen in game.

## D-01: panel controls freed before `RemovePanel` (disproven)

**The claim.** KMRP's own buttons (class select's Select, Pazaak's Play and Flip, the GUI
cues) are freed from the hook at `0x0040CFAB` inside `CSWGuiPanel::~CSWGuiPanel`, before the
destructor calls `RemovePanel`, so the manager's mouse-over pointer would be left aimed at
freed memory.

**Why it is wrong.** `CSWGuiManager::RemovePanel` sets `m_pMouseOverControl = 0` before it
calls `HandleMouseMove`, and clears the capture control after it (matching reconstruction,
`gui_manager.cpp`). And the game's own panels destroy their member controls in the derived
destructor, before `~CSWGuiPanel` runs at all, so freeing ours at that point is the order
the engine already uses.

## The argument-count check

A wrong number of stack arguments to an engine `__thiscall` or `__stdcall` function leaves
the stack unbalanced. It shows only on the path that makes the call, as the Stealth crash of
2026-10-13 did. A script read every engine call declaration in `src/controller-native/`:
inline `reinterpret_cast`, `EngineFn<>` and `using`/`typedef` names, with a hex address or
a named constant. It compared the stack bytes they declare with the `ret N` the engine
function reaches, following jumps and tail jumps (capstone on the GOG executable).

**Result: 191 declarations, none wrong.** `0x00417EE0` (`CSWGuiSlider::SetValue`) ends in a
virtual tail jump, so its `ret` could not be read; it takes one argument in the matching
reconstruction, as declared. Calls through a vtable slot were not checked (about 170 of the
`__thiscall` and `__fastcall` uses), nor `__cdecl` calls, which the caller cleans.

## Engine fields our code must never put out of range

Found by the reviews; nothing writes them out of range today. They are listed because each
is read as an index before it is checked, like +0x1AEB in C-01.

| Field | Read unchecked by | Today |
| --- | --- | --- |
| Target menu +0x1AEB, `m_nSelectedMenu` (0 to 2) | `SetTarget` `0x00685CB0` | the constructor writes 0; C-01 fixed our write |
| Target menu +0x1AEA, `m_nSelectedRow` (0 to 3) | `DoTargetAction`, `SelectNext/PrevAction`, `PopulateMenus` | only the engine writes it; our reads test `0 <= kind < 4` |
| CSWGuiMainInterface +0x1BC4, last personal slot (0 to 5) | `UpdateMessage` `0x00686E20` | only `DoPersonalAction` writes it |
| CGuiInGame +0xBC0, ability view (0 to 2) | the Abilities screen's input handler | only the engine writes it |

## What is deliberately not on this list

- **Font glyph tables read without a count** (`K1TextLayout.cpp`): the engine's own text
  `Draw` reads the same table the same way.
- **The list box's -1 selection and last-visible writes** (`K1TextRows.cpp`): KMRP sets the
  flag (0x80) under which the engine does not index by them, and clamps the first row.
- **`KmrpPreloadGuiPathK1` reading `setView` from the movie thread** (`K1RuntimeAssets.cpp`):
  the same two threads as C-09, but `setView` changes only with the size, and no size change
  was found that can happen while a movie plays.
- **The Mac port** beyond C-01: not reviewed. Its code mirrors Windows, so a review of
  `macos/patches/` for the same classes is the next step there.

## Not covered

- Calls through a vtable slot, and `__cdecl` calls, in the argument-count check.
- The third-party code under `third_party/` (KOTOR Patch Manager, LZMA SDK) and the C#
  installer.
- The file parsers the modules link from `macos/tools/` (`kmrp-guiadapt.c`,
  `kmrp-embedded.h` and the rest), which read Override `.gui` files and `chitin.key`: the
  remaining place to look for a bad count or offset trusted from a file.
- Anything in the game: every fix above was compiled, not played.

## Verifying by hand

1. C-01: open the player's `kmrp-controller.dll` (build stamp `0x1D93424F`) and disassemble
   from `0x10031830`. The write of `0xFF` to `[ecx+0x1aeb]` must sit just before
   `call eax` with `eax = 0x685cb0`. In a build with the fix, no `0xFF` store to `+0x1aeb`
   remains: `grep -n "named = -1" src/controller-native/K1XboxHud.cpp` finds nothing.
2. The engine side of C-01: the matching reconstruction's
   `CSWGuiTargetActionMenu::SetTarget` evaluates `m_aActions[nMenu].IsActive()` before
   `nMenu >= 0`.
3. The argument-count check: run the script (kept in the session's scratch area; its logic
   is described above) against `src/controller-native` and a GOG `swkotor.exe`. A Steam
   executable is wrapped and gives nonsense `ret` values.
4. In the game, with a controller and the Xbox HUD: target an enemy, move the pad's focus
   along the target's action slots; the name bar must keep the target's name and nothing
   may crash.
