# Room reverb and Headphones 3D on macOS

**Kind:** reference, with a measurement record (sections 4 and 6). Built from 2026-12-08 to
2026-12-09. Each claim says how it was found: **read** (in the executable or a file named on the
same line), **measured** (by a tool, named), **seen** (in the game, by screenshot or log) or
**inferred** (reasoning, not tested). Held to
[`documentation-standard.md`](documentation-standard.md). Windows' side is
[`eax-openal-soft.md`](eax-openal-soft.md) and [`reverb-room-statistics.md`](reverb-room-statistics.md).

**Build.** Steam `KOTOR_Exe` 1.4.0 (176481), 6,333,424 bytes, SHA-256
`C1FCB8D37C702849882A17751C63EE0AF7C2B9CBBC3B31B98A5F0EDBC27C6D71`; addresses are virtual
addresses as `otool` shows them (`__TEXT` at `0x100000000`, file offset `VA − 0x100000000`). The
App Store build gets every address translated by `macos/tools/appstore/` like the rest of KMRP.
Measured on macOS 27.2, Apple silicon, the game and the tools under Rosetta (x86_64).

## 1. What the player gets

The same three settings as Windows, on the page Windows has them, with the same `swkotor.ini`
keys ([KMRP Sound] `Reverb`, `Headphones3D`; the game's own `EAX`).

| Setting | Choices | Default | Where |
| --- | --- | --- | --- |
| EAX | On, Off | On | Options, Sound, **Advanced Options** |
| Environmental Reverb | Standard, KMRP | KMRP | the same page, shown only while EAX is on |
| Headphones 3D | Off, Auto, On | Auto | the same page, shown only while EAX is on |
| F8 in the game | KMRP ↔ Standard | | a notice in the game's bark box says which (fn+F8 on most Mac keyboards) |

No tile in the installer (the maintainer's decision, 2026-12-08). The page's descriptions are
Windows' text where it holds on the Mac; the EAX one says the reverb is macOS's own, Auto says it
follows what macOS reports, and the Reverb one names F8 and fn+F8.

**Seen in the game (2026-12-09, 1512x982, Steam):** the page opens from the Sound screen's new
Advanced Options entry; each arrow steps its row; EAX Off hides the two rows below it and the
other arrow; OK writes `EAX=0` and `Headphones3D=Off` to `swkotor.ini` and the module logs
"EAX off", "reverb off"; reopening shows the saved values; the left key steps the focused row;
hovering a row shows its description; Cancel drops what was changed, Default brings back On, KMRP and Auto; F8 in the Temple catacombs (m13aa) switched the reverb
and showed "Standard Reverb" in the bark box; Headphones3D=On in the ini put Apple's HRTF on
("Headphones 3D: on (On)" in `~/Library/Logs/KMRP/reverb.log`).

**With a scripted pad (2026-12-09, Steam):** Up and Down go round the rows; Left and Right step
EAX Off and On, Standard and KMRP, and Headphones 3D through Auto, On, Auto, Off; X closes
without keeping. *Corrected the same day:* Left and Right first moved the focus instead, because
the controller patch's navigation found the neighbouring row. Now each row's value button takes
0x2F/0x3F and 0x30/0x40 (`ValueLeft`, `ValueRight` in `sound_options.cpp`), and the controller
patch hands Left and Right to a button that has its own (`ButtonHandlesEvent` in
`kmrp-controller/gui.cpp`, Windows' `ButtonHandlesEventK1`).

**In the App Store game (2026-12-09, 3024x1964, scripted pad):** the Sound screen's entry and
its description, the page, Left on the Reverb row stepping KMRP to Standard, X dropping it;
`reverb.log` read "ASA reverb found; EAX on, KMRP Reverb, Headphones 3D Auto". The preset files
go to the sandboxed game's own `TMPDIR`.

**Heard by the maintainer (2026-12-09, Steam, the Enclave):** KMRP and Standard Reverb told apart
on footsteps after the Play hook (section 3.1), "works perfectly now".

**Not seen:** Auto with real headphones plugged in (with the speakers it read "off (Auto)"); a
real pad.

## 2. Why Apple's OpenAL

The Mac game plays through Apple's `OpenAL.framework` (**read**: its imports are plain `al*`/`alc*`;
Aspyr's Miles shim is `N5Miles12DriverOpenAL`). Apple's OpenAL has no EAX and no EFX, but has
`ALC_EXT_ASA`: an AUMatrixReverb behind the 3D mixer, set through `alcASASetListener` and
`alcASASetSource`. And `alcMacOSXRenderingQuality(HIGH)` is Apple's HRTF.

| Rejected | Appealing because | Killed by |
| --- | --- | --- |
| OpenAL Soft with EFX, as Windows | the same reverb as Windows, figure for figure | replacing the framework the game links means replacing Aspyr's sound path; Windows had DSOAL's `dsound.dll` route to take, the Mac has none |
| AVAudioEngine | Apple's current audio API, not deprecated | the game's sound does not go through it; KMRP would have to replace the game's whole mixer |
| Keeping the game dry | nothing to build | the maintainer asked for Windows' settings, 2026-12-08 |

OpenAL is deprecated on macOS since 10.15 but present and working on macOS 27.2 (**measured**:
`work/eax-asa/asa_probe.c`, `hrtf_probe.c`). If Apple removes it, the game itself stops making
sound, not just KMRP's reverb (**inferred**).

## 3. How it works

`macos/patches/kmrp-assets/reverb.cpp` (the module), `sound_options.cpp` (the page),
`macos/tools/kmrp-asa-reverb.h` (what to send Apple's reverb for a target),
`kmrp-asa-reverb-table.h` (the measured grid), `kmrp-asa-targets.h` (Windows' figures as targets).

### 3.1 Hooks (in `kotor1-steam-aspyr-macos.hooks.toml`)

| VA | Bytes stolen | Handler | Purpose | Windows |
| --- | --- | --- | --- | --- |
| `0x10005271c` | `55 48 89 E5 41 56 53` | `KmrpSoundStart` (rdi) | `SampleOpenAL::Play` (the vtable's slot at `0x10058f060`), how every sound starts: its AL source is tracked, with its send and its HRTF quality set before it starts | `K1Miles3D.cpp` |
| `0x1000527a4` | `55 48 89 E5 41 56 53` | `KmrpSoundPlay` (rdi, esi) | `SampleOpenAL::Pause(bool)` (slot `0x10058f070`), esi 0 goes on: the same, for a paused sound | `K1Miles3D.cpp` |
| `0x100269b7a` | `31 D2 48 89 DF 4C 89 F6` | `KmrpRoomPosition` (r14) | `CClientExoAppInternal::UpdateRoom`, before `GetRoomIndex`: the player's position, for the doorway blend | `0x005EE860` |
| `0x100269bc3` | `49 8B 3E F3 0F 10 43 38` | `KmrpRoomAmbience` (rbx), consumed, exit `0x100269b6f` | the same routine's tail call of `CExoSound::SetDesiredAmbientScale` (`0x100178ac0`): the handler makes it, with KMRP Reverb's doorway blend | `0x005EE8D8` |

A sound is 3D while its source is not listener-relative: the sample's reset (`0x100052658`) makes
it relative, and SetPosition (`0x1000529a8`) with a position other than 0 sets `+0x50` and makes
it world-placed, also after it starts. Every frame `UpdateSends` gives a tracked source the send
for where it is now, and none while it is relative (a 2D sound, as the game's 2D samples have no
room effect on Windows).

*Corrected 2026-12-09:* until then only `Pause(bool)` was hooked, and only a sample with `+0x50`
already set was tracked. The only two places the game starts a source are these two
(`alSourcePlay` in `0x10005271c` and `0x1000527a4`), and sounds start through Play: footsteps and
nearly every other sound had no send, so no reverb, and KMRP and Standard Reverb sounded the same
(the maintainer, in the Dantooine Enclave). Found by walking with a scripted pad and logging each
source's start: after the change the player's footsteps start 1.8 m away, one every 0.39 s, with a
send of 0.0163 under KMRP Reverb (the nearer-drier rule from 2 m). Heard by the maintainer after
the change: "works perfectly now".

Every frame (`kmrp::reverb::Frame`, from the module's frame hook) reads the room the game set:
`CExoSound` at `0x100677cd0`, its internal's int `+0x20` is the environment row
`CExoSound::SetEnvironment` (`0x100178aae`) was given, 0 to 23 (**read** in the disassembly;
**correction:** until 2026-12-08 the module read the byte at `+0x10`, always 0, so every room got row 0).

**Made on first use, never destroyed** (2026-12-09). The measurements' tables, their lock and the
measuring thread's queue are each made the first time they are used and kept until the process
ends, and the game's functions the module calls are empty constant objects (`Fn<type, address>`),
so `reverb.cpp` has no load-time initialiser but `ReadChoices`, which reads the options from
`swkotor.ini` before the game does. Until then they were C++ globals: made at load in an order
nothing sets, and destroyed at quit while the detached measuring thread (`K1JobQueue.h`) could
still wait on the queue. `Test-MacAssets.py` (section 4) found it; it counts three constructors now.
After the change the Enclave's two rooms measured the same (0.83 s and 1.88 s heard) and the game
quit cleanly.

### 3.2 From a target to Apple's controls

A **target** is what Windows measures on a click 4 m away (`tools/reverb_room_stats.py`): the
decay (T20 in the mids), the reverb against the direct sound in the mids, below 250 Hz and
broadband, the game's send included, and the reflections delay.

| Apple's control | What it moves (**measured**, `asa_measure.m`) | Used for |
| --- | --- | --- |
| Preset: path, size, density | density the decay; size the onset (15 ms + small size, 33 ms + large size) | decay, reflections |
| Preset: the path's brightness | the highs against the mids (table 3.3) | broadband level against mids |
| EQ at 30 Hz, 4 octaves | lows against mids, −5 to +20 dB | lows |
| Global level | the reverb alone, dB for dB, −20 to +40 dB | mids |
| Send per source | equal-power crossfade: direct at 1 − send, reverb at send | fixed at 0.02 (the direct sound loses 0.09 dB) |

Loading a preset cuts a ringing tail dead (**measured**), so the module loads one only when the
decay or brightness really changes (`SamePreset`); a doorway blend moves only the EQ and level.
The EQ reaches a ringing tail at once; the level reaches sounds that start after it.

### 3.3 Brightness (2026-12-09)

**Measured** (`takes/brightG.jsonl`, three small sizes and two large): what moving the path's
brightness from Apple's default does. The rows hold at every size of a path to 0.3 dB and 3%.

| Small path | Δ broadband − mids (dB) | Δ mids (dB) | decay × |
| --- | --- | --- | --- |
| 0.30 | −5.93 | −0.50 | 0.896 |
| 0.35 | −4.63 | −0.23 | 0.945 |
| 0.40 | −3.63 | −0.13 | 0.967 |
| 0.50 | −2.13 | −0.03 | 0.985 |
| 0.60 | −1.10 | −0.03 | 0.989 |
| 0.75 (Apple's) | 0 | 0 | 1 |
| 0.90 | +0.83 | 0 | 1 |
| 1.00 | +1.30 | 0 | 1 |

| Large path | Δ broadband − mids (dB) | Δ mids (dB) | decay × |
| --- | --- | --- | --- |
| 0.30 | −3.65 | −0.55 | 0.903 |
| 0.35 | −2.50 | −0.25 | 0.958 |
| 0.40 | −1.70 | −0.15 | 0.979 |
| 0.50 | −0.65 | −0.05 | 0.993 |
| 0.6405 (Apple's) | 0 | 0 | 1 |
| 0.80 | +0.50 | −0.05 | 1 |
| 1.00 | +0.75 | −0.05 | 1.002 |

Below 0.3 the decay collapses (to 40% at 0.2); the lows do not move. `Fit` chooses the
brightness that moves the broadband level onto the target's, then `Choose` takes the density
again for the decay divided by the brightness's factor. `BrightFloor` keeps it at 0.5 or more for
decays up to 0.5 s, falling to 0.35 at 1 s and over (section 4 says why).

## 4. Against Windows (measurement record)

`work/eax-asa/validate.py` sends 46 cases as the module sends them (`asa_settings.cpp`, compiled
from the module's own headers), records each through Apple's OpenAL (`asa_measure.m`: the
process's own output through a muted Core Audio process tap, no permission needed) and measures
it as Windows does (`asa_stats.py`). The cases: per preset type the shortest, middle and
longest decay KMRP Reverb works out (32), and the 14 Standard rows Windows measured. The other 10
Standard rows (outdoor, Generic, Underwater) Windows never measured: their targets are estimated
from each row's EAX fields (`rowfit.py`), and nothing measured on Windows checks them.

Error, Mac minus Windows; median, then the 90th percentile of the absolute error:

| Round (date) | Cases | Decay | Mids | Lows | Broadband level |
| --- | --- | --- | --- | --- | --- |
| 1, no brightness (2026-12-08) | KMRP 32 | +0.2% \| 38.9% | +0.0 \| 0.8 dB | −0.0 \| 0.7 dB | +5.3 \| 8.0 dB |
| | Standard 14 | +0.1% \| 1.0% | +0.0 \| 0.0 dB | −0.0 \| 3.5 dB | +4.8 \| 8.5 dB |
| 2, brightness down to 0.3 | KMRP 32 | +1.1% \| **57.8%** | −0.1 \| 1.9 dB | +0.3 \| 1.0 dB | +0.3 \| 3.1 dB |
| | Standard 14 | +1.5% \| 3.7% | +0.0 \| 0.1 dB | +0.2 \| 3.6 dB | +0.3 \| 2.8 dB |
| **3, with `BrightFloor` (shipped)** | KMRP 32 | +1.3% \| 38.6% | −0.0 \| 0.7 dB | +0.1 \| 0.6 dB | +1.5 \| 5.1 dB |
| | Standard 14 | +1.2% \| 2.0% | +0.0 \| 0.1 dB | +0.1 \| 3.5 dB | +0.9 \| 4.7 dB |

Round 2 matched the level best, but at 0.3 the short decays (under 0.6 s) came out up to a third
shorter than in round 1: the sweep was taken at density 0.85, and at the low densities short
rooms use the brightness costs more decay than it showed. Round 3 keeps the decay of round 1 and
most of round 2's level.

**Where the decay misses (round 3).** Against its own targets the Mac's decay is within 4% in all
46 cases. The 8 KMRP cases more than 10% from Windows (m02af_01a −54%, m03ad_06a +42%, m20aa_00i
−39%, m26ab_19a −34%, m05aa_06b −32%, m26ab_18b −31%, and two more within 20%) are cases where
the target, a fit per preset type of Windows' figures against the decay KMRP works out for the
room (`winfit.py`), does not match Windows' own figure for that room. Apple's reverb gives what
it is asked for; the fit is what misses (**measured**: target against Windows within 10% in 24 of
32, Mac against target in 32 of 32). A target per room would need Windows' render of every room
on the Mac, which the module does not have at run time.

**The broadband level** is still 1.5 dB over Windows at the median: the rest of the highs could
only come off with less brightness, which costs short rooms their decay (round 2).

**The early decay time** (EDT) reads 6 to 11% longer than Windows at the median: Apple's reverb
builds up more slowly than OpenAL Soft's. No control of ASA's changes the build-up separately
(**measured**: size moves only the onset).

## 5. Headphones 3D

Apple's HRTF, `alcMacOSXRenderingQuality(ALC_MAC_OSX_SPATIAL_RENDERING_QUALITY_HIGH)` with each
source's quality set at play. It takes effect only once the context is current (set before, it
reads back LOW: **measured**, `hrtf_probe.c`), and it works on any stereo output, so all three
choices are always offered (Windows greys On where OpenAL Soft has no HRTF). Auto uses it when
macOS reports headphones: the default output's data source is headphones, or the device is
Bluetooth. It works with the ASA reverb at the same time (**measured**). Off and On were seen in
the log; how it sounds was heard on 2026-12-08 in the probe, not in the game.

## 6. The Advanced Sound Options page

The game's data has `optsoundadv.gui` (**read**, `chitin.key`), which the Mac's Sound screen never
opens (its constructor `0x1002CDD46` binds no `BTN_ADVANCED`). KMRP draws the page from that file:
`LBL_TITLE`, `BTN_EAX` with `BTN_EAXLEFT` and `BTN_EAXRIGHT` for each of the three rows,
`BTN_DEFAULT`, `BTN_CANCEL`, `BTN_BACK` (OK), and the description in `LB_DESC`'s place, laid out
by KMRP's live layout like the other screens. The Sound screen gets an Advanced Options entry
under Movie Volume, a clone of its `BTN_BACK` at `optsound`'s `BTN_ADVANCED` rectangle.

**A crash found and fixed while building it (2026-12-09).** The arrows' entries name a parent,
`Obj_ParentID` 5 (`BTN_EAX`). The control's load (`0x1004A4B78`) takes the panel's control at
that index (`CSWGuiPanel::GetControl`) and adds itself to its children. KMRP binds controls in
its own order, so index 5 was out of the panel's array and the game stopped. Each arrow is now
loaded with its row's `BTN_EAX` standing at index 5 for the moment it loads, and is then taken
off the parent's child list (`sound_options.cpp`, `BindChild`).

## 7. Not done, deliberately

| Left | Why |
| --- | --- |
| Outdoor and Generic rows against Windows | Windows never measured them; the Mac's targets are estimates (section 4) |
| A target per room | in the game the module knows a room only by what KMRP works out for it, as Windows' module does; Windows' own figure for that room exists only in its offline renders (section 4) |
| An installer tile | the maintainer's decision, 2026-12-08 |
| The measuring tools in the repository | they are in the working folder `kmrp-macos/work/eax-asa/`, outside the repository; not moved yet |
