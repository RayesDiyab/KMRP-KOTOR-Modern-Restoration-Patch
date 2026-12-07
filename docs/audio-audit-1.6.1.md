# Audio audit for KMRP 1.6.1: findings, fixes and release checks

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md).

**Kind: working record (tracker).** Issue 117 brought EAX 3 through OpenAL Soft 1.25.2, KMRP
Reverb (reverb measured from each room) and Headphones 3D (HRTF) into KMRP after 1.6.0. Before
1.6.1 ships, every part of that sound code was read again for crashes, hangs, wrong values,
wasted work and gaps in the tests. This file holds the baseline findings, then what was done
about each. Set each finding's **Status** as it changes. The design itself is in
[`eax-openal-soft.md`](eax-openal-soft.md); this file does not repeat it.

## The build this describes

| | |
| --- | --- |
| Commit | `master` at `ead158654fbc5a2b15f17a8d5f4acb05461dadbe` |
| Working tree | one uncommitted change: the Advanced Sound rows' value boxes end at their arrows (`Between()` in `K1SoundOptions.cpp`, 800x600 overlap) |
| Fixes | uncommitted on top of that, 2026-12-07; the section **What was done** lists them |
| Game addresses | `VA` (image base 0x400000), as in the hook tables |
| Executables read | GOG `swkotor.exe` (`build/controller-standalone/game-gog/`) and the Steam one; the 26 Miles 3D imports and the room table at 0x0074C610 are the same in both |
| OpenAL Soft | 1.25.2, `bin/Win32/soft_oal.dll` of the official binary archive, SHA-256 `606CF8B4...`, 4,071,950 bytes |
| Line numbers | at that commit; recheck them before editing |
| Tests before any change | `run_regression.py --group ci`: 28 of 28 passed (`build/test-results/20261207-151934`) |

## The code read

| File | Lines | What it is |
| --- | ---: | --- |
| `src/controller-native/K1Miles3D.cpp`, `.h` | 1366, 30 | the 26 Miles 3D calls taken over; OpenAL Soft loaded, opened, closed, moved to a new output; sounds as OpenAL sources; EAX rooms sent |
| `src/controller-native/K1HrtfPolicy.h` | 383 | Headphones 3D: what an output can do, the request for each choice, the sentence shown |
| `src/controller-native/K1RoomReverb.cpp`, `.h` | 900, 21 | KMRP Reverb at run time: which room, its measured shape, creatures and placeables, the blend at doorways, the worker thread, F8 |
| `src/controller-native/K1SoundOptions.cpp` | 626 | the Advanced Sound rows: EAX On/Off, Environmental Reverb, Headphones 3D |
| `macos/tools/kmrp-roomreverb.c` | 684 | the acoustic model shared by the DLL and the map maker: model faces, floor, ceiling, surfaces, materials |
| `macos/tools/kmrp-doorway-blend.h` | 72 | the doorway weights |
| `tools/build_reverb_map.py`, `tools/reverb_map_main.c` | 122, 15 | the reverb map compiled into the DLL (969 rooms) |
| `tools/prepare_openal.ps1` | 29 | the OpenAL Soft archive fetched, checked and unpacked |
| `src/patcher/KpmEdition.cs`, `InstallCore.cs` | | the installer's writing and removal of `KMRP\soft_oal.dll` |
| `testing/regression/` | | `hrtf_policy_harness.cpp`, `doorway_blend_harness.cpp`, `Test-ReverbMap.py`, `Test-HrtfOpenAL.py` |

**How it was checked.** Four read-only reviews ran side by side, one for each part:

1. the reverb's run time (worker thread, caches, doorway blend);
2. OpenAL Soft's lifecycle, the WAV path and Headphones 3D;
3. the acoustic model and the map;
4. the installer and the options screen.

Each read every line of its files. The second compared every AL, ALC and EAX constant with OpenAL Soft 1.25.2's headers and read the game's WAV files' headers. The third compiled the real
`kmrp-roomreverb.c` into a test program and ran synthetic rooms and every room of the game
through it. Every finding marked confirmed below was then read again in the source before it
was listed.

**Severity:** **Critical**: a crash, hang or loss of data reachable in ordinary play.
**High**: a likely audible or functional fault, or a crash in rarer real situations.
**Medium** and **Low** as the words say.

**Status values:** **Open** · **Fixed** (compiled, tested as said; not seen in game unless
said) · **Kept** (left on purpose, with the reason) · **Disproven**.

## How the sound runs (the lifecycle)

| Stage | What happens | Where |
| --- | --- | --- |
| DllMain | with EAX wanted (`configs\kmrp.ini` [Sound] `openal-eax`, on by default) the 26 Miles 3D import slots are pointed at KMRP's functions, before `CExoSound::CExoSound` (0x005D5BC0) runs | `K1Miles3D.cpp` |
| Game start | `KmrpSoundOptionsStartK1` sets the game's EAX level to 3 once (`[KMRP Sound] EaxDefault`), and raises a saved 1 or 2 to 3 | `K1SoundOptions.cpp` |
| Provider choice | `CExoSoundInternal::Initialize` (0x005DA8A0) opens and closes every provider; KMRP names three ("Creative Labs EAX", "EAX 2", "EAX 3"), each open is an OpenAL Soft device and context opened with EAX 3 tried, and closed again; the last that matches the EAX level wins | `T_enumerate`, `T_open_provider`, `al::Open`, `al::Close` |
| Playing | each 3D voice is an OpenAL source; the game's WAV image (already decoded by the engine from MP3 and IMA ADPCM) becomes a buffer; positions, volume, obstruction and the effects level become source properties and EAX source sends | `T_set_file`, `LoadWav`, `T_position` ... |
| Each frame | updates are deferred and handed over once a frame (`al::Process` from `KmrpMilesRoomFadeK1`), or by the next call when 50 ms old | `al::Upkeep` |
| Rooms | the game's room row (0x70 bytes, laid out as EAXREVERBPROPERTIES) is sent whole; KMRP Reverb changes it for the room measured and blends it at doorways, faded over 0.5 s | `SendRoom`, `KmrpRoomReverbAdjustK1` |
| Measuring | a worker thread reads the room's model and walkmesh once per room, and the placeables' models; the game thread adds the creatures in the room each time | `K1RoomReverb.cpp` `Queue`, `Work` |
| Output change | OpenAL Soft's system event marks a new default output; the next call reopens the device on it (`alcReopenDeviceSOFT`) with the Headphones 3D request; a sound that stops as it starts means the device went away, and it is reopened at most once a second | `al::Upkeep`, `al::Recover` |
| Options | OK or Back saves the rows and, when the EAX level changed, the game reinitializes its 3D sound (providers closed and opened again); a Headphones 3D change resets the open device at once | `Input`, `KmrpMilesHrtfChooseK1` |
| Quit | `CExoSoundInternal::ShutDown` closes the provider; `al::Close` destroys the context and closes the device so OpenAL Soft's threads end before the process does; the DLL stays loaded | `al::Close` |

**Shared state and its locks.**

- `K1Miles3D.cpp`: every call into KMRP's sound takes the critical section `g_lock` (`Guard`). The device-changed event only sets an interlocked flag.
- `K1RoomReverb.cpp`: the measurements are under `std::mutex g_lock` and the worker's queue under `g_jobLock`. Jobs are queued with `g_lock` held. A job takes `g_lock` only after the queue's lock is let go.
- Across the two files, Miles's lock comes before the reverb's `g_sentLock`.

No cycle was found.

## Baseline findings

IDs: **OA** OpenAL and WAV, **RV** reverb run time, **RM** reverb model and map, **UI**
options screen, **IN** installer and licence.

### Confirmed defects

| ID | Sev. | Where | Fault | Trigger | Status |
| --- | --- | --- | --- | --- | --- |
| RM-1 | High | `kmrp-roomreverb.c` `model_faces` | Node rotations ignored: only the node's position (+0x10) is added, never its orientation (+0x1C, w x y z); vertices and face normals stay unrotated | 28,477 of 72,204 nodes in 631 of 1,219 room models are rotated; re-measured with rotation, 68 placements change from open to closed and 96 closed rooms change decay by over 10% | Fixed |
| RM-2 | High | `kmrp-roomreverb.c` `measure_room` | The ceiling is the area-weighted median of every downward face above floor + 1.5 m in the room's box, with no limit: outer shells and upper storeys win | `m45aa_04a` (Star Forge) measures 77.8 m high, 8.7 s; 343 of 718 closed rooms have cover above 1.5 | Fixed |
| RM-3 | Medium | `K1RoomReverb.cpp` `KmrpRoomReverbAdjustK1` | Blended float fields can land one step past EAX's maximum (weights normalised in float sum to 1.0000001); OpenAL Soft then refuses the whole room set and the last good room stays | echo time 0.25000003 at 1.8% of positions with three rooms in reach, 4.4% with four | Fixed (no test) |
| RV-1 | Medium | `kmrp-doorway-blend.h` `kmrp_doorway_pulls` | The blend jumps where a third room's doorway is near: a room is pulled only through a doorway of the room the player is in | Enclave, corner of 02g and 02f before 04a: 02f's share falls from 0.40 to 0 in one step | Fixed |
| OA-1 | Medium | `K1Miles3D.cpp` `LoadWav` | A WAV it cannot load leaves the voice's previous buffer: every refusal returns before `Unload`, the engine ignores set_file's result and resumes, and the old sound plays | a mod's mono WAV as WAVE_FORMAT_EXTENSIBLE, MP3-in-WAV, 24-bit or float (no game file does this) | Fixed |
| UI-1 | Medium | `K1SoundOptions.cpp` `Default` | Default turns EAX on but never probes the output, so Headphones 3D stays hidden and is not reset to Auto | EAX Off at start, Advanced Sound, Default | Fixed, seen in game |
| IN-1 | Medium | `THIRD_PARTY_NOTICES.md`, `prepare_openal.ps1` | No LGPL source offer from the same place as the binary; the installed licence file does not say what it covers | every release with the DLL | Fixed in part: the release step is left |
| OA-2 | Low | `LoadWav` | The chunk walk is 32-bit: a chunk size of 0xFFFFFFF8 leaves the position where it was and the loop never ends, under the sound lock; the fmt fields are read without checking they fit | a corrupt WAV the engine passes on | Fixed |
| OA-3 | Low | `LoadWav` | Data not a whole number of frames is refused by OpenAL Soft (AL_INVALID_VALUE): silence, where Miles plays it | a truncated or odd-length 16-bit file | Fixed |
| OA-4 | Low | `K1Miles3D.cpp` `g_hrtfRestart` | Set when a reset could not apply the choice, never cleared: "Takes effect when the game starts again." stays after OK or a device move has applied it | change Headphones 3D where the reset fails, then OK with an EAX change | Fixed |
| RV-2 | Low | `K1RoomReverb.cpp` `Work` | The "in ROOM ..." line is written to `kmrp-kpm.log` (always on, open and close per line) whenever the creature count changes, from the game thread | busy rooms: up to once a second, about 0.5 MB an hour | Fixed |
| RM-4 | Low | `kmrp-roomreverb.c` `texture_material` | "riverbed" matches "bed" (cloth, 0.50) before rock (0.05) | `LDA_riverbed01`, 11,727 m2 in 95 models | Fixed |
| IN-2 | Low | docs | Five statements disagree with the code: `docs/README.md` "Plan, not built"; the DLL "about 1.5 MB" (it is 4.07 MB); "Default leaves the Reverb choice" (it sets KMRP); "the Windows installer ships" (the Linux one does too); Mac handoff rows "not committed yet" | | Fixed |

### Potential defects (plausible, need the game to prove)

| ID | Sev. | Where | Fault | Status |
| --- | --- | --- | --- | --- |
| RV-3 | Medium | `K1RoomReverb.cpp` `Creatures` | The placeable list is kept per area pointer: a new area at the same address keeps the old list; a list made during loading stays partial; placeables spawned by scripts are never added | Fixed in part |
| RM-5 | Medium | `kmrp-roomreverb.c` | Meshes textured "NULL" count as walls and ceilings (64 models; the Ebon Hawk `m12aa_01f` ceiling is such a plane) | Kept |
| OA-5 | Low-Med. | quit | OpenAL Soft's WASAPI backend keeps a detached watcher thread waiting on a static condition variable; the 2026-12-07 quit crash had that pattern. `al::Close` ends the device's threads, but no record of a clean quit after the fix was found | Open: not tested |
| UI-2 | Low | `K1SoundOptions.cpp` `Input` | A row changed and then hidden (EAX turned Off) is still saved on OK | Fixed, seen in game |
| UI-3 | Low | `Input`, `TakeSaved` | A deliberate Auto is not saved when the saved value is On on an output that cannot do On (initial shows Auto, so nothing differs) | Fixed, not seen |
| UI-4 | Low | `K1RoomReverb.cpp` `ToggleKey` | F8 says "EAX is off (Options, Sound, Advanced)" when KMRP's EAX cannot work at all | Fixed, not seen |
| UI-5 | Low | F8 | F8 while Advanced Sound is open leaves the Reverb row showing the old value | Fixed, seen in game |
| UI-6 | Low | `K1RoomReverb.cpp` | A non-numeric `Reverb` value reads as 0 (Standard), not the default KMRP | Fixed, seen in game |
| UI-7 | Low | `K1SoundOptions.cpp` `Layout` | The cloned arrows' left and right links are the originals', so a key from one may move focus onto the original EAX row | Fixed, not seen |
| OA-6 | Low | `al::Upkeep`, `al::Recover` | The new output's capability is stored before the reopen; when the reopen fails the old output is described by the new one's | Fixed |
| OA-7 | Low | `K1HrtfPolicy.h` `Sentence` | Under Auto with alsoft.ini `stereo-encoding=basic` or `uhj` the row says "no headphones reported" | Kept |
| OA-8 | Low | `al::Recover` | With every output gone, one log line a second | Fixed |
| RV-4 | Low | `K1RoomReverb.cpp` `Queue` | `g_working` is set before `std::thread` is made: a failed start leaves no worker for good, and the exception crosses an `extern "C"` hook | Fixed |
| RV-5 | Low | hooks | `bad_alloc` from std containers in `KmrpAmbientScaleK1` and `KmrpRoomReverbFrameK1` would cross `extern "C"` | Fixed |
| RV-6 | Low | `K1RoomReverb.cpp` | `g_room` and the doorway pulls are not cleared when the area changes: up to a frame of the old area's room | Kept |
| IN-3 | Low | `K1Miles3D.cpp` `Load` | `LoadLibraryW` by full path is right, but the DLL's own imports (AVRT, WINMM) are looked for in the game folder first | Fixed |
| IN-4 | Low | `prepare_openal.ps1` | A download that fails its hash is kept, so every later build fails until it is deleted by hand | Fixed |
| IN-5 | Low | `KpmEdition.cs` `WriteOwnedUnlessTheirs` | A `soft_oal.dll` already in `KMRP\` before install is kept for ever, even an older one | Kept |

### Design limitations (kept unless said)

- **The KPM app route never installs `soft_oal.dll`.** A game KPM already manages takes this route. The module still sets EAX to 3, the game finds no level 3 provider and falls back to Off, and nothing says why. **Fixed later the same day as KPM-1** (see **Follow-up** below).
- **No fallback to Miles per sound.** Once KMRP's provider is chosen, a sound it cannot load is silent.
- **The 50 ms flush has no timer of its own.** It runs on the next call into the sound.
- **Only Windows' default output is followed.**
- **Doorways absorb everything, with their height capped at 3 m** (`kmrp-roomreverb.c`). In 140 of 718 closed rooms the openings absorb more than all surfaces. Seams between two models of one hall count as open air.
- **The 200 ms after a sound sets the level in 607 of 718 closed rooms.** The 4/A rule then no longer decides it, and +1000 mB is never reached.
- **Environment size is cbrt(V), at least 3.26 m for every mapped room.** OpenAL Soft's echo density (size cubed over 16, at most 1) is then always 1. The indoor presets have 1.4 to 2.5 m.
- **The late reverb starts at reflections delay plus reverb delay in OpenAL Soft.** The model takes the reverb delay alone (RM-P2 of the review).
- **Floors on several levels are summed into the volume.** Materials change only the broadband decay, not its HF and LF ratios.
- **Sabine, not Eyring.** Sabine is up to 27% long at the highest mean absorption in the map (0.404), and 3 to 11% long in typical rooms.
- **At most four rooms pulled at a doorway, the first four found.** Creatures are counted by the room's box, with 1.5 m margins.
- **Environment index and flags switch at the doorway's midpoint.** Rows 8, 17 and 20 lack DECAYHFLIMIT.
- **The new rows sit at fixed places under EAX.** A GUI mod with controls there would be overlapped.
- **F8 is fixed, not bound through the game's keys.**
- **Never run under Wine or Proton.** The Linux AppImage installs the DLL, but nothing claims it works there. Nothing is claimed for the Mac.

### Missing tests

- Nothing runs `LoadWav`: formats, odd and zero sizes, chunk sizes that wrap, truncation, the stale buffer of OA-1.
- Nothing runs `K1RoomReverb.cpp`'s arithmetic (`Work`, `Apply`, `KmrpRoomReverbAdjustK1`) against EAX's limits. A blend sweep would have found RM-3.
- Nothing checks that Standard Reverb leaves the game's row byte for byte.
- `measure_room` is not run on synthetic geometry (rotated nodes, NaN, empty, several floors).
- The map has no plausibility bounds (height, cover, mean absorption). These would have caught RM-2.
- The doorway harness checks only the two rooms of a doorway (RV-1).
- `texture_material`'s classification is not tested.
- The options screen's state (Default, Cancel, hiding, focus) and the EAX 1 or 2 migration are not tested.
- The quit is not tested on the real WASAPI output (OA-5).
- No installer case keeps a player's own `soft_oal.dll`.
- `Test-ReverbMap.py` does not stamp `KmrpRoomShape`'s layout, on which the map's initialisers depend.

### Checked and found right

- **Every AL, ALC, EAX and HRTF constant** matches OpenAL Soft 1.25.2's headers, in every copy: `K1Miles3D.cpp`, `K1HrtfPolicy.h` and the harnesses.
- **The 0x70 room row is EAXREVERBPROPERTIES.** The table at 0x0074C610 is identical in the GOG and Steam games, and the `< 24` bound is right.
- **Attribute lists are always zero terminated.**
- **Every failure in `al::Open` closes and falls back to Miles.**
- **No sources or buffers leak.**
- **The event callback only sets a flag.**
- **The 26 import slots are exactly the game's Miles 3D imports.**
- **The engine refuses non-mono 3D sounds** and decodes MP3 and IMA ADPCM before KMRP sees the data. The game's own 3D files are all PCM.
- **The worker thread is detached and never waited on.** Nothing waits under the loader lock. Its lock order has no cycle. Results are keyed by content, not by area, so a result cannot land in the wrong area.
- **Every engine pointer the reverb reads is checked readable**, and its offsets agree with the engine.
- **With Standard or EAX off, the game's row is sent unchanged.**
- **Every output of the acoustic model is finite and clamped after its last step.** That holds for synthetic closets to hangars, empty and NaN geometry, and every room of the map with any placeables and creatures.
- **The OpenAL Soft archive is fetched over HTTPS from the official release**, pinned by SHA-256 in three agreeing places, and checked to be 32-bit.
- **Uninstall removes only files whose recorded hash still matches.** It never touches `OpenAL32.dll`, `dsound.dll` or `alsoft.ini`.
- **Cancel discards, and Force Software greys the rows.** Hidden rows leave the navigation order.

## What was done

All of it on 2026-12-07, uncommitted. The counts in the baseline sections above (718 closed
rooms, 140 rooms whose openings absorb most, and so on) are the baseline map's; the map made
again after RM-1 and RM-2 is described under **The map made again**.

### Fixes

| Finding | What changed | Where | How it was checked |
| --- | --- | --- | --- |
| RM-1 | Each node's orientation (quaternion w x y z at +0x1C) is normalised, composed with its parent's, and turns the node's position, vertices and normals; a norm outside 0.5 to 1.5 counts as no turn | `kmrp-roomreverb.c` `model_faces` | `Test-RoomModel` "turned": a ceiling drawn facing up on a node turned 180 degrees is found 3 m up; it fails on the baseline code |
| RM-2 | The ceiling is found per point of the floor: each walkable face is cut into pieces of about 1 m2 (at most 64 x 64 per face), and over each piece the lowest face down more than 1.5 m up counts. Faces down are put in a grid of 2 m cells first. Height is the area-weighted median; volume adds the air under each piece | `kmrp-roomreverb.c` `measure_room`, `floor_points` | `Test-RoomModel` "shelled", "shaft", "mezzanine", "bigface", the 1.45/1.55 m and 20/30% cases; the grid gave the same results as a brute-force search on four game rooms |
| RM-3 | The blend's weights are summed in double, and each mixed field is held between the smallest and largest of the values mixed, so it cannot pass a limit the inputs keep | `K1RoomReverb.cpp` `KmrpRoomReverbAdjustK1` | Code read; no automated test (see below) |
| RM-4 | "riverbed" is rock, not cloth | `texture_material` | `Test-RoomModel` material cases |
| RV-1 | The doorways of each room pulled are searched too (one step on), and the shares are made symmetric: the room the player is in counts 1 less the heaviest pull | `kmrp-doorway-blend.h` (`kmrp_doorway_add`, `kmrp_doorway_normalise`), `K1RoomReverb.cpp` `AmbientScale` | `Test-DoorwayBlend`: the Enclave corner of 02g, 02f and 04a, walked across the doorway, never jumps by 0.02 or more in one step |
| RV-2 | The "in ROOM" line is written when the room or its key changes; creature count changes only with debug logs on | `K1RoomReverb.cpp` `Work` | Code read |
| RV-3 | The placeables of an area are counted at every scan; when the count differs from the list, the list is made again | `K1RoomReverb.cpp` `Creatures` | Code read. Still missed: a placeable swapped for another (same count), and a new area at the old address with the same count |
| RV-4 | The worker is started inside `try`, and `g_working` is set only once it runs | `K1RoomReverb.cpp` `Queue` | Code read |
| RV-5 | Both hooks catch anything thrown: the ambience falls back to the room's own volume, the reverb to the game's row | `KmrpAmbientScaleK1`, `KmrpRoomReverbFrameK1` | Code read |
| OA-1, OA-2, OA-3 | A WAV is read by `KmrpReadWavImage` (new `K1WavImage.h`): a 64-bit chunk walk bounded by the bytes there, `fmt` read only when it fits, WAVE_FORMAT_EXTENSIBLE with a PCM subformat accepted, data cut to whole frames. `LoadWav` unloads the voice's old buffer first, so a refused file is silent, never the previous sound; the RIFF size is checked readable and at most 256 MB | `K1WavImage.h`, `K1Miles3D.cpp` `LoadWav` | `Test-WavImage`: page-fenced buffers, every format case, wrapping sizes, truncation and fuzzing |
| OA-4 | "Takes effect when the game starts again" is cleared when KMRP's sound opens and after every reopen that applied the choice | `K1Miles3D.cpp` | Code read |
| OA-6 | The capability, probe and device name are kept before a reopen and put back when it fails | `K1Miles3D.cpp` `ProbeKept` | Code read |
| OA-8 | With every output gone, one log line per outcome, not one a second | `al::Recover` | Code read |
| UI-1 | Default probes the output when it turns EAX on and KMRP's sound is not open, so Headphones 3D is shown and set to Auto | `K1SoundOptions.cpp` `Default` | Seen in game (below) |
| UI-2 | OK keeps a row's change only while the row is shown | `Input` | Seen in game |
| UI-3 | A row keeps a value the player stepped to or Default set (`touched`) when it differs from the one saved, not from the one shown: a deliberate Auto now replaces a saved On that the output cannot do | `Input`, `Step`, `Default`, `Choice::saved` | Code read; needs an output where On is not offered to be seen |
| UI-4 | F8 says "Reverb: EAX is not available" when KMRP's EAX cannot work (turned off in `configs\kmrp.ini`, or OpenAL Soft would not open) | `K1RoomReverb.cpp` `ToggleKey` | Code read |
| UI-5 | The Reverb choice has a version (`KmrpRoomReverbChoiceVersionK1`); an open Advanced Sound shows a change made by F8 | `K1RoomReverb.cpp`, `K1SoundOptions.cpp` | Seen in game |
| UI-6 | `[KMRP Sound] Reverb` is read as text: a number is a number (0 Standard), anything else is the default, KMRP | `KmrpRoomReverbChosenK1` | Seen in game (`Reverb=abc`) |
| UI-7 | The copies' left and right links are the originals', moved into their own row | `K1SoundOptions.cpp` `Sideways` | Code read; Left on a row moves the focus to that row's own arrow, as on the game's EAX row (seen) |
| IN-1 | The installed licence file starts with a header naming the file it covers, its build and hash, and where its source is | `tools/prepare_openal.ps1`, `THIRD_PARTY_NOTICES.md` | The file made by the build read. **Left for the release:** attach the upstream 1.25.2 tag's source archive to KMRP's own release, so the source comes from the same place as the binary (the upstream release has no source archive of its own; the follow-up names the file, LIC-1) |
| IN-2 | `docs/README.md` (built, not a plan; this file listed), the DLL's size (4,071,950 bytes), Default's effect on Reverb, both installers named, the Mac handoff rows given commit 0b829cd | docs | Read again |
| IN-3 | `soft_oal.dll` is loaded with `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR` and `SYSTEM32`, so its own imports never come from the game folder; an unpatched Windows 7 that refuses the flags gets the plain load | `K1Miles3D.cpp` `Load` | Built; it loaded in the game (the HRTF lines in the log) |
| IN-4 | A download that fails its hash is deleted before the build stops | `tools/prepare_openal.ps1` | Run once with the good archive |
| Missing test | The map records the SHA-256 of `KmrpRoomShape`'s definition (`KMRP_REVERB_MAP_SHAPE`); `Test-ReverbMap` fails when the struct changes and the map was not made again | `tools/build_reverb_map.py`, `Test-ReverbMap.py` | Run |

### The map made again

`python tools/build_reverb_map.py <game>` (about 3 s, 969 rooms, 2,998 doorways, 215 placeable
models; the placeable models did not change).

| | Baseline map | New map |
| --- | --- | --- |
| Closed rooms | 718 | 693 |
| Median decay (T60) of closed rooms | 1.41 s | 1.27 s |
| Tallest room | 77.8 m | 77.5 m (`m45aa_04a`) |
| Median absorption | 85.0 m2 | 85.9 m2 |
| Closed rooms by walls: metal, stone, rock, wood | 512, 124, 65, 17 | 535, 116, 36, 6 |
| Decay: 10% of closed rooms under, 10% over | 0.71 s, 3.31 s | 0.71 s, 2.86 s |

53 rooms went from open to closed and 78 from closed to open, most of them outdoors (`m22`,
`m23`, `m44`, `m19`, `m24`, the Enclave courtyard); `m02ac_02a` has no ceiling in its model.
The median absorption is still about 85 m2, so the level's reference (`kMiddleAbsorption`,
85 m2) stays. `m45aa_04a` still measures 77.5 m high and 8.2 s: the first surface over most
of its floor is that high in its model; whether that is a real ceiling was not looked at in
the game. Of the 640 rooms closed in both maps, 201 changed decay by more than 10%. Examples:

| Room | Baseline T60 | New T60 |
| --- | --- | --- |
| Enclave `m13aa_02g` | 0.69 s | 0.54 s |
| Enclave `m13aa_03a` | 4.65 s | 4.23 s |
| Enclave `m13aa_04a` | 4.66 s | 3.82 s |
| Ebon Hawk `m12aa_01f` | 0.78 s | 0.82 s |
| `m45aa_01a` | 3.20 s | 2.61 s |

**Not heard.** These are measured numbers; whether the rooms sound better is for the listening
check below.

### Kept, with the reason

| Finding | Why it stays |
| --- | --- |
| RM-5 | Faces textured "NULL" are the only ceiling some rooms have (the Ebon Hawk `m12aa_01f`); leaving them out would open closed rooms. To be decided by ear |
| OA-7 | A player who sets `stereo-encoding` in `alsoft.ini` has chosen it; only the row's wording is off |
| RV-6 | At most one frame of the old area's room, inside a loading screen |
| IN-5 | A `soft_oal.dll` KMRP did not write is the player's own build, which `THIRD_PARTY_NOTICES.md` says a player may use |
| The design limitations above | Unchanged; each is a tuning or scope choice, not a defect |

### Tests

New: `Test-WavImage` (the WAV reader), `Test-RoomModel` (27 checks on synthetic rooms and
every row of the map; 8 of them fail on the baseline code and map). Changed: `Test-DoorwayBlend`
(the corner, the heaviest four of five, a zero-length doorway, NaN), `Test-ReverbMap` (the
struct stamp). `python testing/run_regression.py --group ci`: **30 passed** on `ead1586` with
these changes, after `build_native_runtime.cmd` built the module without warnings.

Still without a test: RM-3's limits (the blend runs inside `K1RoomReverb.cpp`), Standard Reverb
leaving the game's row byte for byte, the options screen's states, the quit on a real WASAPI
output (OA-5), and an installer case that keeps a player's own `soft_oal.dll`.

### Measured cost

A scratch timing program, not kept (it compiles `kmrp-roomreverb.c` with the map and
`kmrp-doorway-blend.h`, `/O2`, x86, on the maintainer's PC):

| What | Result |
| --- | --- |
| `KmrpMeasureRoom`, 10 largest and 10 middle rooms, from the game's files | 4.1 ms mean, 14.3 ms worst (`m12ab_01a`, a walkmesh of 15.5 km2); on the worker thread, only for rooms not in the map |
| The doorway blend, own doorways and one step on, 187,000 calls | 0.053 microseconds a call |
| The whole map | about 3 s for 969 rooms, at build time |

Not measured: frame time in the game with KMRP Reverb on.

### Seen in the game

The isolated test copy (`build/party-roster-kpm-check/game`), module SHA-256 `873F9C98...`
(`patches\kmrp.dll`, the old one kept in `KMRP\backups\audio-audit-20261207`, manifest row
updated), driven by the virtual pad and keys:

| Case | Size | Result |
| --- | --- | --- |
| EAX Off at start, Advanced Sound | 3440x1440 | EAX: Off, the two rows hidden, no gap |
| Default from there | 3440x1440 | EAX: On, Environmental Reverb: KMRP, Headphones 3D: Auto; the probe logged; after OK `Headphones3D=Auto` saved |
| F8 with Advanced Sound open | 3440x1440 | the row went from KMRP to Standard with its arrows, `Reverb=0` saved; F8 again put it back |
| `Reverb=abc` in `swkotor.ini` | 1920x1080 windowed | the row shows KMRP |
| Reverb stepped to Standard, then EAX Off, then OK | 1920x1080 windowed | `Reverb=abc` kept, `EAX=0` saved |

Not seen with this build: 800x600 (the value box's fit was seen on the earlier build), the mouse,
Cancel, Force Software, the EAX 1 or 2 migration, UI-3, UI-4, a room's reverb, the doorway
corner, a sound from a mod WAV. 640x480 cannot be tested: KMRP refuses sizes under 800x600.

### Listening check (not done)

Nobody has listened to these changes. A check that would settle them, on headphones, in a
save at each place:

1. Options, Sound, Advanced: EAX On, Headphones 3D Off (so only the reverb changes).
2. Stand still in the room, let a creature talk or fire, and press F8 every few seconds:
   Standard, KMRP, Standard. Note whether KMRP's tail is longer or shorter, and whether either
   sounds wrong for the room.
3. Places: the Ebon Hawk's cockpit (`m12aa_01f`, a NULL ceiling, RM-5), the Jedi Enclave's
   halls (`m13aa_03a`, `m13aa_04a`, decay down about 10 to 18%), an Enclave corner where 02g,
   02f and 04a meet (walk slowly through it: no jump in the ambience, RV-1), the Star Forge
   (`m45aa_01a`, `m45aa_04a`), and an outdoor area that the old map called closed.
4. Then Headphones 3D Auto and On with the same save, for HRTF, which has never been heard.

Write down the place, the setting and what was heard; a jump, a click or silence matters most.

### Second audit

The whole change was read again by a separate reviewer who was given the code and the
findings' IDs, not these conclusions. Each of its findings was checked against the code
before anything was changed:

| # | Finding | Severity | Done |
| --- | --- | --- | --- |
| S-1 | `Recheck` set a row no longer offered to the value in force but left it touched, so OK saved that value over the saved one: a saved On, stepped away and back, then an output without stereo HRTF while the screen is open, became Auto in `swkotor.ini`. A regression of the UI-3 change | Medium | Fixed: such a row is untouched again (`K1SoundOptions.cpp` `Recheck`) |
| S-2 | OA-8 was incomplete: each failed `Recover` still probed and wrote the capability line, one line a second with every output gone | Medium | Fixed: while the last try has failed and been written down, the probe is not logged; when the output comes back, its capability is written then (`K1Miles3D.cpp` `Recover`, `HrtfProbe`) |
| S-3 | `IsReadableK1` returned true for a range past the top of the address space (the end wrapped below the start, so nothing was checked); `LoadWav` relies on it for the RIFF size | Low to medium | Fixed for every caller: such a range is not readable, as `IsBadReadPtr` said (`K1EngineMemory.h`) |
| S-4 | The ceiling grid cast floats to int before its size check (undefined for a mod's huge coordinates), and on 32 bits the links' allocation size could overflow | Low | Fixed: sized and clamped in double before any cast (`cell_index`), at most 16 million links (`kmrp-roomreverb.c`). The map made again is the same, row for row |
| S-5 | One step on is not symmetric for a fourth room: from room A, a room D whose doorway is near A's neighbour C is pulled; from B, across A's doorway, it is not, so D's share can jump where the game moves the player from A to B | Low | Kept as a design limitation: no such place is known in the game's layouts, and two steps would pull rooms that cannot be heard. The harness covers the three-room corner only |
| S-6 | When a worker thread cannot be made, the room stays marked as being measured; it is measured only when a later room starts the worker | Low | Kept: it needs Windows to refuse a thread, and the room keeps the game's own reverb meanwhile |

The reviewer found nothing wrong in: the WAV reader (every read inside the bytes there, the
walk always moves on), the quaternions (Hamilton product, children placed by the parent's
turn; the test has one level only), the grid's two passes and every freeing path, the
probe's restore on every failed reopen, the version sum, the copied arrows' links, the
threads (the Reverb choice is only touched on the game thread), the clamp in
`KmrpRoomReverbAdjustK1` and the map's stamps.

After these fixes: `run_regression.py --group ci` **30 passed**; the module built without
warnings; the new module (SHA-256 `AB5B9929...`, swapped into the test copy with its
manifest row) booted to the main menu and showed Advanced Sound right at 3440x1440. The
in-game cases in the table above were run on the build before these fixes (`873F9C98...`);
none of the four fixes touches what they showed.

## Follow-up (release hardening)

On top of `80ae467` (this report's first version), 2026-12-07, uncommitted. No new sound
features and no retuning: the room map, the coefficients and Standard Reverb are as above.

### Fixed

| ID | What changed | Where | How it was checked |
| --- | --- | --- | --- |
| KPM-1 | OpenAL Soft (`KMRP\soft_oal.dll` and `KMRP\openal-soft-LICENSE.txt`) was written only when the installer put in KMRP's own engine. In a game Kotor Patch Manager already manages, the game found no EAX 3 provider and fell back to Off. Both routes now write it, through the same journal: a `soft_oal.dll` the player put there is kept and never recorded, a failed install rolls it back, Restore removes only files whose recorded hash still matches | `src/patcher/KpmEdition.cs` `Install` (moved out of `InstallEngine`) | `Test-OpenAlInstall`: fresh, the player's own DLL, the player's DLL swapped in after install, twice, rollback, a DLL in use; and a source check that both routes write it (fails on `80ae467`). The Linux installer compiles the same file and was built |
| RR-1 | A room measure that is not a finite positive number (a mod's broken geometry) gave NaN or infinite fields, which OpenAL Soft refuses for the whole room. Such a room keeps the game's row | `K1ReverbRow.h` `FromRoom` | `Test-ReverbRow` odd measures; a copy without the guard fails |
| RR-2 | A doorway pull whose weight is not finite is left out of the blend, and the loop never reads past the four pulls the array holds | `K1ReverbRow.h` `Adjust` | `Test-ReverbRow`; a copy without it fails |
| LIC-1 | The installed licence header and `THIRD_PARTY_NOTICES.md` name the source archive attached to the KMRP release, so the source is offered from the same place as the binary (LGPL 2, section 4). The upstream release has only the binary archive; its source is the tag | `tools/prepare_openal.ps1`, `THIRD_PARTY_NOTICES.md`, item 16 of the release checklist in `patcher-ui-build.md` | Read. **The attaching is the maintainer's** |

To test the code the module runs rather than copies of it, four parts moved unchanged into
headers that the module and the tests both compile: the reverb rows (`K1ReverbRow.h`), the
Advanced Sound rows' state (`K1SoundOptionsState.h`), the WAV voice (`K1WavVoice.h`) and the
measuring thread's queue (`K1JobQueue.h`, the hand-written thread of `K1RoomReverb.cpp`). A
second reviewer compared each moved function with `80ae467` line by line and found the same
behaviour, apart from RR-1 and RR-2 and two harmless differences in `K1SoundOptions.cpp`: OK now
asks each row whether it is shown before asking whether it was touched (same result, one more
call into the capability per untouched row), and Step asks for the offered values twice.

### Tests

| Test | What it runs | Checks | A broken copy fails |
| --- | --- | --- | --- |
| `Test-ReverbRow` | the game's own 24 rows (read from the GOG `swkotor.exe` when there, else synthetic), Standard byte for byte, every closed room of the map, odd measures, two pulls of 0.5000001 with echo 0.25 (RM-3), 200,000 random blends, every field against EAX's limits compared as floats; since the hum fix, what `Apply` writes, field by field | 5,729,231 | 8 of 8 |
| `Test-SoundOptionsState` | Default, Cancel, rows hidden by EAX Off, HRTF modes the output does not offer, S-1, the EAX 1 or 2 migration | all | 5 of 6; the sixth is equivalent with the real choices |
| `Test-WavVoice` | `LoadWav` on the real `soft_oal.dll` (null output): refused files leave silence, recovery, 20,000 loads | 6,695; +0 KB | 3 of 3 |
| `Test-OpenAlInstall` | the installer's own functions, compiled from `src/patcher` | all | the source check fails on `80ae467` |
| `Test-JobQueue` | order, one thread, a thread Windows refuses, a job that throws, 2,000 wake-ups, the module's lock held while queueing | all | 4 of 4 |

`run_regression.py --group quick --group ci`: 51 passed; `Test-KpatchSource` and
`Test-ControllerKpatch` failed only because the packages built before held the old
`THIRD_PARTY_NOTICES.md`, and passed after `build_kmrp.ps1` built them again; `check_links`
failed only on files in the git-ignored `ignored\` folder (0 broken links in tracked files).
`build_native_runtime.cmd` and `build_controller_standalone.cmd` built without warnings.

Not covered by a test: `Test-SoundOptionsState` drives the header's functions through loops of
its own, so a mistake in how `K1SoundOptions.cpp` calls them (two bools swapped in
`Changeable`, say) would pass it; the source check in `Test-OpenAlInstall` reads the text of
`Install`. OpenAL Soft also reads a player's `%APPDATA%\alsoft.ini`, which no variable hides
(there is none on this PC).

### Measured

`python testing/benchmarks/Bench-Audio.py` (not in the regression suite) writes
`build/audio-bench/results.md`. Each part alone in a loop, x86 `/O2`, on the maintainer's PC;
two runs agreed. **Synthetic, not the game's frame time**, which was not measured.

| What | Result |
| --- | --- |
| `KmrpMeasureRoom`, 10 largest rooms, files cached | 0.65 to 0.87 ms mean, 1.0 to 5.1 ms worst (`m12ab_01a`); on the worker thread, only for rooms not in the map |
| `FromRoom` | 159 to 167 ns a room |
| `Adjust`: Standard, one room, four pulls | 17 ns, 22 ns, 306 to 332 ns |
| Doorway blend | 42 to 44 ns a call |
| Rooms resent while walking through a doorway, 60 frames a second | 5.6 a second at 1.4 m/s, 19.8 at 5 m/s |
| Queue | 84 to 88 ns a call; 1 million jobs in 93 to 109 ms; queued to running 1 us median, 42 us worst |
| Queue memory | +7 to 14 MB after the first million jobs (the heap keeps the peak queue), then +0 and +0 |
| OpenAL Soft open and close | 1.2 to 1.4 ms each; the first 50 cycles +6 handles and about 420 KB, the next 50 +0 threads, +0 handles, about 8 KB |
| `EAXSet` of a whole row; a deferred set and process | 0.6 us; 0.3 us |
| `LoadWav` of 1 s | 5 to 6 us; 20,000 loads +0 KB, +0 handles |

The comment in `K1RoomReverb.cpp` that the room is resent "about ten times a second walking"
depends on the speed: 5.6 to 19.8 measured.

### Lifecycle, read again

| Risk | Found |
| --- | --- |
| The detached worker at exit | Shutdown is as before: the thread is never waited on and ends with the process. In principle a worker killed while it holds `g_lock` or changes the result map could meet a static destructor; not seen, not fixed (it would need an architectural change) |
| Locks | One order everywhere: the Miles lock, then `g_sentLock`; the reverb side lets `g_sentLock` go before it resends; `g_lock` then the queue's lock, and a job takes `g_lock` only after the queue's lock is let go. `Test-JobQueue` runs the last |
| Output unplugged and back | The device callback only sets a flag; the reopen runs on the game's thread (OA-6, OA-8, S-2). **Not run on real hardware** |
| Quit on WASAPI | The device is closed through the game's `close_provider`; a voice used after that makes harmless calls with no context. **Not run on real WASAPI** (OA-5) |
| The log | Opened per line; two threads writing at once can lose a line, never crash |

### Heard in the game: the hum

The maintainer installed this build in the Steam game (2026-12-07, 17:42) and heard the hum of
rooms too loud with KMRP Reverb, in `m08aa_10a` and `m02af_01a` by the log, and chose to fix
both causes ("Fix both."). What the code and OpenAL Soft's source showed:

| ID | Finding | Evidence |
| --- | --- | --- |
| HUM-1 | Three of the game's rows nearly strip the reverb's highs: Padded Cell and Living Room (room HF -6000 mB), Carpeted Hallway (-4000). Their energy in `kRowEnergy` was measured with a broadband click, so most of what is missing is the highs the row removes; `Apply` makes it up by raising the reverb, which then lands on the lows, where a hum is. At the middle room (85 m2) the late reverb is raised 15 dB (Padded Cell), 26 dB (Living Room) and 27 dB (Carpeted Hallway), against -5 to +8 dB for the rows that keep their highs | the rows read from `swkotor.exe`; `K1ReverbRow.h` `Apply`; `m02af_01a` is a Living Room: its late reverb +1114 mB under KMRP against -1104 mB under Standard, 22 dB more |
| HUM-2 | The game's rows have room rolloff 0 and KMRP keeps it, so OpenAL Soft does not lower a source's reverb send with distance; only its decay-time factor applies (about 0.8 at 30 m in a 2.7 s room). Every looping hum in the area reaches the reverb nearly whole, however far away its direct sound has faded. Under Standard the reverb sits 12 to 26 dB lower, so this was not heard | OpenAL Soft 1.25.2 `alc/alu.cpp`, the wet path's distance attenuation (`roomrolloff`) and its decay transformation |

**Fixed** (`K1ReverbRow.h` `Apply`, KMRP Reverb only; Standard still sends the game's rows byte
for byte):

- **HUM-1.** Each indoor row gets a room LF (EAX 3's low shelf, at the rows' 250 Hz LF reference)
  that brings its reverb's energy below 250 Hz down to the level the whole is made up to
  (`kRoomLF`). The rest of the reverb keeps the level chosen in `eax-openal-soft.md` 9.2. The
  values were measured, not worked out: OpenAL Soft's shelf takes about 1.7 times its setting off
  that band. `tools/measure_reverb_rows.py` renders each row through the installed OpenAL Soft
  offline (`ALC_SOFT_loopback`, a click) and halves to each value; with it every row's lows land
  within 8 mB. Living Room -870 mB, Carpeted Hallway -787, Padded Cell -714, the others -70 to
  -265.
- **HUM-2.** The rows' room rolloff is 1: beyond a sound's Miles minimum distance its send falls
  with its direct sound. Inside it nothing changes (`K1Miles3D.cpp`'s nearer-sounds-drier rule).

`python tools/measure_reverb_rows.py --check`, the two rooms of the log as `Apply` sends them, the
click at 4 m (full volume) and 16 m (12 dB down), the reverb against the direct sound at 4 m.
"Aim" is the level chosen, without the game's 0.6 effects level, which every case here leaves out:

| Room | Sent as | Whole at 4 m | Below 250 Hz at 4 m | Below 250 Hz at 16 m |
| --- | --- | ---: | ---: | ---: |
| `m02af_01a`, Living Room, aim +0.6 dB | Standard | -38.9 dB | -18.9 dB | -22.1 dB |
| | KMRP before | -5.8 dB | +13.7 dB | +13.1 dB |
| | KMRP now | -18.6 dB | -1.7 dB | -14.3 dB |
| `m08aa_10a`, Auditorium, aim -5.2 dB | Standard | -16.8 dB | -10.1 dB | -10.5 dB |
| | KMRP before | -8.9 dB | -1.7 dB | -2.0 dB |
| | KMRP now | -9.0 dB | -4.8 dB | -17.2 dB |

The lows of `m02af_01a` land 2.3 dB under the aim, not on it: each row's room LF was found at
the row's own decay (0.5 s for Living Room) and the room's is 2.71 s. In `m02af_01a` the whole
reverb falls 12.8 dB with its lows, because nearly all of a Living Room's reverb is lows. Its
reverb is still 20 dB louder than Standard's. `Test-ReverbRow` checks what `Apply` writes, field
by field (the room LF, the rolloff at 0x68 beside the LF reference at 0x64, every field it does
not own left as the game's); four broken copies of `Apply` fail it. **Not heard yet.**

### Seen in the game: figures that came late

The maintainer's play log (2026-12-07, 18:06 to 18:15) showed two things arriving after the
room was entered, and the maintainer asked for neither to happen ("I want no catching up";
"account for every single room in the prebuilt table"):

| ID | Finding | Evidence |
| --- | --- | --- |
| LATE-1 | `placeables.2da` was queued to the worker by the first `Work` call, and `RowAbsorption` gave 0 until it was in, so a room's first sum counted its placeables as nothing; the next sum, up to a second later, had them | `in m13aa_03a (type 2): 5 placeables absorb 0.0 m2` at 18:06:43 and 18:13:24, `2.9 m2` for the same room after |
| LATE-2 | The map maker skipped every room `measure_room` could not measure: 314 of the 1,283 rooms of the layouts (no walkmesh, an empty one, none of it walkable, and the layouts' `****` places). For those the module measured the doorways on the worker as the player came near, and would have measured the room too | `m08aa_10c (measured): 0 doorways`, `m13aa_01f`, `m14ad_05f` to `05h` and others in the log; `KmrpReverbMapWrite`'s `continue` |

**Fixed:**

- **LATE-2.** `KmrpReverbMapWrite` writes every room: one with nothing to measure gets a zeroed
  shape (floor area 0, not closed), which keeps the game's reverb, and its doorways as before
  (none, for all 314). Every model of `placeables.2da` is written too, one that cannot be read
  (6) at 0, as it counts in the game. `tools/build_reverb_map.py` counts the layouts' rooms itself
  from `chitin.key` and stops when one is missing, and records the count
  (`KMRP_REVERB_MAP_LAYOUT_ROOMS`, `KMRP_REVERB_MAP_UNMEASURED`). The map: 1,283 rooms (the
  969 it had keep the same shapes and doorways), 2,998 doorways, 221 models.
- **LATE-1.** `placeables.2da` and the models of it the map lacks are read on the worker from the
  first frame KMRP Reverb runs (`ReadAhead`, at the main menu); whatever is not in yet when a room
  needs it is read on the game's thread there and then (`RowAbsorption`), so the first sum is
  the final one, and the re-summing when a model came in is gone.
- A room or doorways the map does not have (Override has the room's files, or a mod's layout)
  are measured on the game's thread, every room of the area together on its first frame
  (`Prepare`), not on the worker when first needed. That is 4.1 ms a room on average, 14.3 ms
  at worst (measured above), once an area, and only for a mod's rooms. S-6 above no longer
  applies: rooms are not queued.

**Tests.** `Test-ReverbMap.py` fails when the map has fewer rooms than the layouts (checked
against a map one room short); `Test-RoomModel.py` holds every zeroed row to all zero, checks
the count of them against the maker's, and that such a room is found and left open (checked
against a wrong count).

### Left for the maintainer

1. Attach `openal-soft-1.25.2-source.tar.gz` to the release (checklist item 16): a release
   blocker under the LGPL.
2. Listen (above), including Headphones 3D, which nobody has heard.
3. Unplug and plug back the output while the game plays, and quit, on WASAPI.
4. Install over a game Kotor Patch Manager manages and check `KMRP\soft_oal.dll` and EAX On.
5. Frame time with KMRP Reverb on, walking through doorways.
