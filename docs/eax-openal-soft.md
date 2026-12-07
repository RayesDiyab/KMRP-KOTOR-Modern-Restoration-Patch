# EAX without DSOAL: findings and plan (issue 117)

**Kind:** plan, from research done on 2026-12-07. Steps 1 and 2 are built (sections 7 and 8), on master since 2026-12-07. The maintainer heard it working
on 2026-12-07 (section 8), and asked the same day for EAX on by default, KMRP Reverb and an
Reverb row on Advanced Sound Options: built, not yet tried in the game (section 9); then a
Headphones 3D (HRTF) setting, built and tested without sound, not yet heard (section 11). Each claim
says how it was found: **read** (in a game file, the executable or a web page named on the
same line), **measured** (by a script, named), or **inferred** (reasoning from what was
read, not tested). Held to [`documentation-standard.md`](documentation-standard.md).

**The request.** Issue 117 asks for the game's EAX room reverb without DSOAL, the
`dsound.dll` wrapper players install today, which breaks easily (section 4).

**Build.** Addresses are the GOG `swkotor.exe` 1.03, 4,042,752 bytes, SHA-256
`9C10E0450A6EECA417E036E3CDE7474FED1F0A92AAB018446D156944DEA91435`
(`build/controller-standalone/game-gog/swkotor.exe`; the Steam executable is wrapped and
reads badly). The Miles files are the Steam game's.

## 1. How the game makes 3D sound and decides its EAX level

### 1.1 Miles and its provider files (read)

| File | Size (bytes) | Version | What it holds |
| --- | --- | --- | --- |
| `Mss32.dll` (and the same file in `miles\`) | 372,736 | 6.5h, linked 2003-11-26 | Miles Sound System |
| `miles\Msseax.m3d` | 118,272 | none | "Creative Labs EAX (TM)", "Creative Labs EAX 2 (TM)", "Creative Labs EAX 3 (TM)" |
| `miles\mssds3d.m3d` | 83,456 | none | "DirectSound3D Hardware Support", "DirectSound3D Software Emulation" |
| `miles\msssoft.m3d` | 79,360 | none | "Miles Fast 2D Positional Audio" |

A provider file exports one function, `_RIB_Main@8`, and registers two interfaces ("MSS 3D
audio services" and "MSS 3D sample services") with about 55 `M3D_*` entries. `Mss32.dll`
does not import DirectSound; it loads `DSOUND.DLL` by name at run time, which is how DSOAL's
`dsound.dll` in the game folder gets in. Bink movies also play through Miles
(`_BinkOpenMiles@4`).

### 1.2 The level is "which EAX provider opened" (read in the executable)

The game imports 61 functions from `mss32.dll`, 26 of them 3D calls (measured, `pefile`,
list in section 5.1). At start:

1. `CExoSoundInternal::Initialize` (`0x005DA8A0`) starts Miles and calls
   `Enumerate3DProviders` (`0x005DA6D0`), which keeps only the providers that
   `AIL_open_3D_provider` opens, in Miles's order.
2. `LoadSoundProvider` (`0x005D9140`) matches each kept name with the `provider` column of
   `SoundProvider.2da` and keeps the highest `eax` value at internal `+0x104`.
3. `GetBestEAXAvailable` (`0x005D6460`) returns it; the Advanced Sound panel caps the row at
   `min(3, ...)` (`OnEAXRight`, `0x006DFBF0`).
4. `Initialize` then looks for the provider with `hardware = !ForceSoftware` and the chosen
   `eax`. **Its loop does not stop at the first match, so the last match wins.**

`SoundProvider.2da` (read from `data\2da.bif`; there is no copy in Steam's `Override`):

| Row | provider | eax | hardware | 2d3dbias |
| --- | --- | --- | --- | --- |
| 0 | DirectSound3D Hardware Support | 0 | 1 | 1.5 |
| 1 | Creative Labs EAX (TM) | 1 | 1 | 1.5 |
| 2 | Creative Labs EAX 2 (TM) | 2 | 1 | 1.5 |
| 3 | Creative Labs EAX 3 (TM) | 3 | 1 | 1.5 |
| 4 | Miles Fast 2D Positional Audio | 0 | 0 | 1.0 |

So without an EAX sound device none of `Msseax.m3d`'s providers opens and the level is 0;
with DSOAL, DirectSound reports EAX, they open, and the level is 3.

### 1.3 What the game sends when EAX is on (read)

**Room reverb.** A room's `EnvAudio` reaches `CExoSound::SetDesiredEnvironment`
(`0x005D6470`). The next `Render` (`0x005D9590`) calls `0x005D66D0`, which takes row `env` of
a 24-row table at **`0x0074C610`** (`0x70` bytes a row), calls `AIL_set_3D_room_type`, then
makes 21 `AIL_set_3D_provider_preference` calls, each with a pointer into the row. Each row
is laid out as EAX 3's listener structure. Measured (the table read from the executable with
`pefile` and `struct`): row 0 is EAX's Generic preset (size 7.5, diffusion 1.0, room -1000,
room HF -100, decay 1.49, decay HF ratio 0.83, reflections -2602, flags `0x3F`); rows 1 to 22
hold environments 1 to 22 in their first field (EAX's Padded Cell to Underwater), and row 23
repeats Generic.

**Three of the preference names are wrong** (read; the names are in the executable at
`0x34D188` to `0x34D1F0` of the file):

| Row offset | Field | Name the game sends |
| --- | --- | --- |
| `0x14` | room LF | "EAX3 room LF " (with a trailing space) |
| `0x1C` | decay HF ratio (a float) | "EAX2 room HF" (a second time) |
| `0x20` | decay LF ratio (a float) | "EAX3 room LF" |

There is no "decay HF ratio" name in the executable at all. Inferred: with real EAX, room HF
receives the bits of the float 0.83 and the intended damping is lost, unless Miles clamps it.
A design that reads the whole row can send the intended values.

**Per sound.** With EAX on and a room type other than 0 or -1, each 3D voice gets
`AIL_set_3D_sample_effects_level(h, internal+0x68)`, 0.6 by default (set at `0x005D8813`);
streams get `AIL_set_stream_reverb_levels(s, 1.0, internal+0x68)` (`0x005DC8D4`).
`DoObstructionWork` (`0x005DAEB0`) casts a ray from the sound to the listener and calls
`AIL_set_3D_sample_obstruction` with 0 to 1. The game never sets occlusion or exclusion.
Positions flip Z.

## 2. What exists to build on

- **Miles providers (read, RAD's history page, https://www.radgametools.com/msshist.htm):**
  Miles 6.5 shipped no OpenAL provider; OpenAL appears only in Miles 9 (2012). The provider
  format is not documented by RAD. A provider needs nothing private: `msssoft.m3d` is built on
  Miles's public 2D sample calls. An unlicensed repost of RAD's SDK source exists online;
  **KMRP must not read or copy it.**
- **Third-party providers:** none found for Miles 6.
- **OpenAL Soft (read, https://github.com/kcat/openal-soft, its ChangeLog and
  `CMakeLists.txt`):** EAX built in on Windows since 1.22.0 (2022), occlusion and obstruction
  strength fixed in 1.24.0. It exposes the extensions "EAX" to "EAX5.0" and the functions
  `EAXSet` and `EAXGet`. The CI builds 32-bit Windows (`soft_oal.dll`). Licence: GNU LGPL 2.
- **KMRP's own import redirection:** `src/controller-native/K1OffscreenFrame.cpp` already
  rewrites import slots of the game and the modules in its folder (`TakeSlots`,
  `WriteSlot`), with the old values held for undoing. The EAX work can reuse it.
- **The Mac:** Aspyr's Mac game replaced Miles with an OpenAL wrapper of its own
  (`macos/third_party/kpm-patches/K1StrayBugFixes/README.md`), with no EAX. Nothing in this
  plan applies to the Mac.

## 3. Licence (inferred, not legal advice)

KMRP is GPL-3.0 (`LICENSE`). LGPL 2 code may be used under GPL 2 or later, so OpenAL Soft
fits. Shipping it needs: its licence text and a notice in `THIRD_PARTY_NOTICES.md`, the exact
version with its source (the tag and a kept copy of the source archive), and the DLL
replaceable by the player, which loading it from a file already allows. DSOAL is LGPL 2.1 with
the same duties.

## 4. Why DSOAL breaks (read in DSOAL's `src/dsoal.cpp`, https://github.com/kcat/dsoal)

- Current DSOAL starts only if its OpenAL file (`dsoal-aldrv.dll`) has
  `ALC_EXT_direct_context`, which arrived in OpenAL Soft 1.24.0. A newer DSOAL with an
  older OpenAL file fails completely: **the player loses all game sound**, not only EAX.
- DSOAL takes `EAXSetDirect` and `EAXGetDirect` from that file, so its EAX is now OpenAL
  Soft's, passed through.
- It replaces all of DirectSound, so its faults reach music, dialogue and movies too, and
  other mods drop their own `dsound.dll` in the same folder.

## 5. Designs

In each, 2D sound, music, dialogue streams and movies stay on Miles.

### 5.1 Recommended: B, KMRP's module takes over the 26 Miles 3D imports

The 26 (measured): `AIL_3D_room_type`, `AIL_3D_sample_offset`, `AIL_3D_sample_status`,
`AIL_allocate_3D_sample_handle`, `AIL_close_3D_listener`, `AIL_close_3D_provider`,
`AIL_end_3D_sample`, `AIL_enumerate_3D_providers`, `AIL_open_3D_listener`,
`AIL_open_3D_provider`, `AIL_release_3D_sample_handle`, `AIL_resume_3D_sample`,
`AIL_set_3D_orientation`, `AIL_set_3D_position`, `AIL_set_3D_provider_preference`,
`AIL_set_3D_rolloff_factor`, `AIL_set_3D_room_type`, `AIL_set_3D_sample_distances`,
`AIL_set_3D_sample_effects_level`, `AIL_set_3D_sample_file`, `AIL_set_3D_sample_loop_count`,
`AIL_set_3D_sample_obstruction`, `AIL_set_3D_sample_offset`, `AIL_set_3D_sample_playback_rate`,
`AIL_set_3D_sample_volume`, `AIL_stop_3D_sample`.

- The redirect is in place before `CExoSound::CExoSound` (`0x005D5BC0`) runs.
- The enumerate call adds three providers after Miles's, named exactly "Creative Labs EAX
  (TM)", "Creative Labs EAX 2 (TM)" and "Creative Labs EAX 3 (TM)". They match rows 1 to 3,
  so **no game file changes**, and since the last match wins, they win even beside DSOAL or a
  real card (inferred from section 1.2).
- Calls on handles that are not KMRP's go to Miles unchanged.
- Each 3D voice is an OpenAL Soft source; the WAV is decoded with Miles's own exported
  `AIL_WAV_info` and `AIL_decompress_ADPCM`.
- Room reverb: the "EAX2 environment size" call's pointer is the row plus 4. KMRP reads the
  whole `0x70`-byte row and sends it in one
  `EAXSet(DSPROPSETID_EAX30_ListenerProperties, DSPROPERTY_EAXLISTENER_ALLPARAMETERS)`, which
  also sends the three misnamed values right.
- Obstruction goes to the source's EAX obstruction; the effects level to its room send.
- The player gets one file, a 32-bit `soft_oal.dll` (4,071,950 bytes in 1.25.2), in `KMRP\`, loaded by
  full path. Nothing in the game folder, `miles\` or `Override`.
- **Size (inferred):** 1,500 to 2,500 lines of C++. Wrong scales make sounds too loud or too
  quiet; they do not crash. To be measured, not guessed: Miles's falloff with rolloff 1.0,
  how `Msseax.m3d` turns obstruction and effects level into millibels, the status values the
  game polls, and loop and offset units.
- **Risks (inferred):** a second audio device beside Miles's DirectSound one, so 3D and 2D
  sound may drift by milliseconds; a device unplugged mid-game; no OpenAL call may run on
  Miles's timer thread. If OpenAL Soft drops its "legacy" EAX layer, EFX's
  `AL_EFFECT_EAXREVERB` takes the same values.

### 5.2 The others, in order

- **A, a KMRP `.m3d` provider on OpenAL Soft.** The same code as B plus an undocumented
  format whose calling convention changed in Miles 5.0g. Higher risk for the same result; it
  would also work in other Miles 6.5 games.
- **C, ship DSOAL pinned by hash.** Little code, much support risk (section 4). Useful only as
  a reference to listen against.
- **D, replace `Mss32.dll` with OpenAL, as Aspyr did on the Mac.** 61 game calls, about 20
  Bink calls, streams and MP3: several thousand lines.

## 6. First steps

1. **A pass-through logger.** Redirect the 26 imports to wrappers that log their arguments
   and call Miles. Record a scene with rooms and obstruction (the Endar Spire) twice: on
   Miles Fast 2D, and with DSOAL so `Msseax.m3d` opens. This gives the real call order and
   value ranges for section 5.1's open questions.
2. **The fake providers and a minimal OpenAL path.** Enumerate adds the three names; opening
   one loads `KMRP\soft_oal.dll`, opens the default device, checks
   `alIsExtensionPresent("EAX3.0")` and takes `EAXSet`. Voices map to AL sources (PCM first,
   ADPCM through Miles), listener calls to `alListener`, `AIL_3D_room_type` returns the
   stored type so the game's "not 0 and not -1" test passes, and obstruction is
   `-10000 * value` mB until step 1 gives the real scale.
3. **Done when**, in a scratch game without DSOAL: the EAX row on Advanced Sound goes to 3,
   `swkotor.ini` holds `EAX=3` after Apply, internal `+0x100` reads 3, the reverb changes
   between rooms of different `EnvAudio`, and it sounds close to the DSOAL recording.

Steps 2 and 3 need someone listening; step 1 does not.

## 7. Step 1 done: the trace (2026-12-07; first on the branch `eax-miles-trace`)

`src/controller-native/K1Miles3D.cpp` (first named `K1MilesTrace.cpp`) takes the 26 import
slots from `DllMain` when
`configs\kmrp.ini` has `[Sound] miles-trace=1`, writes the calls to
`KMRP\logs\kmrp-miles.log` and passes every argument and return value through unchanged.
Without the key nothing is installed. Run in KMRP's test game (GOG 1.03, this PC's sound
device, no DSOAL), a save on the Ebon Hawk loaded and the player walked about for 30 seconds:

| What | Measured |
| --- | --- |
| Slots taken | 26 of 26 |
| Providers | Miles listed seven. "DirectSound3D Software Emulation", "Dolby Surround" and "Miles Fast 2D Positional Audio" opened; "DirectSound3D Hardware Support" and the three "Creative Labs EAX" did not (error 8). The game kept Miles Fast 2D (EAX 0) |
| Voices | 16 allocated at start |
| Room | `AIL_set_3D_room_type(p, 0)` once at start, then the 21 preferences from row 0 of `0x0074C610`, each pointer exactly `0x0074C610 + 4 + field`; no room change while walking on this provider |
| Preference names | as section 1.3, seen live: "EAX3 room LF " (trailing space) at `+0x14`, "EAX2 room HF" at both `+0x10` and `+0x1C`, "EAX3 room LF" at `+0x20`, and "EAX decay time" at `+0x18`. Not sent as preferences: the environment at `+0x00` (it goes to `AIL_set_3D_room_type`) and the reflections and reverb pan vectors (`+0x2C` to `+0x37`, `+0x40` to `+0x4B`) |
| Listener | opened, set and closed again for each position and each orientation: four open and close pairs a frame (1,206 in 5 seconds) |
| Sound files | 68 of 68 were PCM WAV, 1 channel, 22,050 Hz, 16 bit (footsteps); no ADPCM in this scene |
| Distances | max 8, min 4 for footsteps; once max 30, min 3 |
| Loop count | 1 (play once) every time |
| Volume | a float, 0.44 to 0.60 seen |
| Playback rate | an integer in Hz, 19,863 to 28,198: the game varies the pitch of each step |
| Obstruction | a float, 0 to 0.4, set even with EAX off |
| Effects level | 0 (EAX off, as section 1.3 says) |
| Status | polled about 180 times a second; 4 while playing, 2 when done |

So for step 2: the OpenAL path needs only 16-bit mono PCM at first, a per-voice pitch
(`AL_PITCH` = rate / file rate), gain from the float volume, and distances as
`AL_REFERENCE_DISTANCE` (min) and `AL_MAX_DISTANCE` (max) until Miles's own falloff is
measured. The listener's per-frame open and close must cost nothing. The room changes and
the effects level are only sent on the EAX path, so they still need one recording with DSOAL
(or with step 2's fake providers in place).

## 8. Step 2 done: KMRP's EAX providers on OpenAL Soft (2026-12-07; first on the branch `eax-miles-trace`)

**What is built.** The same file, `src/controller-native/K1Miles3D.cpp`, with a second key:
`[Sound] openal-eax=1` in `configs\kmrp.ini`. With it, after Miles's own providers
`AIL_enumerate_3D_providers` names three more of KMRP's, called exactly as
`SoundProvider.2da` rows 1 to 3 ("Creative Labs EAX (TM)", "... EAX 2 (TM)", "... EAX 3
(TM)"). Opening one loads `KMRP\soft_oal.dll` (OpenAL Soft 1.25.2, 32-bit) from the game
folder, opens the default device, and succeeds only if `EAX3.0` is present and `EAXSet` is
found. Calls on KMRP's handles go to OpenAL; calls on Miles's handles go to Miles unchanged.

| Miles call | On KMRP's provider |
| --- | --- |
| allocate, release | one OpenAL source per voice, up to 64 |
| set file | PCM WAV only (8 or 16 bit, mono or stereo) into an OpenAL buffer; anything else fails the load and is logged |
| resume, stop, end, status | play, pause, stop; status reads the source state (playing 4, paused 8, otherwise 2) |
| offset, loop count | `AL_BYTE_OFFSET`; loop count 0 sets `AL_LOOPING` |
| playback rate, volume | `AL_PITCH` = rate / the file's rate; `AL_GAIN` = the float volume |
| distances, rolloff | `AL_REFERENCE_DISTANCE` = min, `AL_MAX_DISTANCE` = max, inverse distance clamped |
| position, orientation | the source or listener, Z negated back (the game flips it for Miles) |
| listener open and close | a fixed handle; free |
| room type | stored and returned, so the engine's "not 0 and not -1" test sees the room |
| provider preference | on "EAX2 environment size" (the row's first field sent), the whole 0x70-byte row goes to `EAXSet(EAX 3.0 listener, ALLPARAMETERS)` in one call: the row is laid out as EAX 3's reverb properties |
| effects level | the source's EAX room level, `2000 * log10(level)` mB (0 is -10000, silent) |
| obstruction | the source's EAX obstruction, `-10000 * value` mB: a first guess, not measured |

All 26 slots or none: if one is missing, the providers are not offered.

**How the engine drives the room (read in the executable).** `CExoSoundInternal::Render`
(`0x005D9590`) compares the room environment the area asked for with the one last sent and,
when they differ, sends the new table row (`0x005D66D0`). Each voice gets
`AIL_set_3D_sample_effects_level(0.6)` only when EAX is in use and the room type is neither 0
nor -1; otherwise 0. So environment 0 is dry by design, with real EAX too. Every room of the
Ebon Hawk (`ebo_m12aa`) has `EnvAudio` 0, which is why step 1 saw no room change there;
most other areas set rooms (measured by a one-off script reading every module's ARE:
Dantooine's Enclave uses 12 and 2, Taris, Tatooine and the Star Forge planet many others).

**Measured in KMRP's test game** (GOG 1.03, KMRP and the controller patch, no DSOAL,
`swkotor.ini` `EAX=3`, both keys on, music and voice volume 0):

| What | Result |
| --- | --- |
| Providers | Miles's seven as before (its three EAX ones fail, error 8); then KMRP's three open. The game took "Creative Labs EAX 3 (TM)" (`0x4B4D5003`) |
| `swkotor.ini` | still `EAX=3` after the game closed |
| Voices | 16 OpenAL sources; 41 of 41 sound loads succeeded on the Ebon Hawk, every later one on Dantooine too |
| EAX calls | no `EAXSet` failed in any run |
| Room changes | Dantooine save: row 12 sent on loading, row 19 when walking into the next room; effects level 0.6 on every voice |
| Audible output | OpenAL Soft's wave writer (`ALSOFT_CONF` naming a file with `drivers=wave`) records only what went through OpenAL. Ebon Hawk: footsteps exactly while walking (two walks, 4 s and 2 s), silence standing still, different left and right levels |
| Reverb | the same Dantooine walk twice, reverb output at -24 dB (`[reverb] boost=-24`) and normal. After the last step in room 12, the dry run fell 40 dB in 60 ms, the normal run in 610 ms; the level 0.2 to 1.0 s after the step was -62.5 dB against -37.7 dB. That ringing is the room's reverb |

**Same echo in a small and a big room (2026-12-07).** After listening, the maintainer
thought the footsteps' echo sounded the same in a small and a big room. What was found:

- **Read** (`danm13.rim`'s ARE, each room's walkmesh in the game's BIFs, by a one-off
  pykotor script): the Enclave gives its rooms by type, not by size. All 15 hallways and
  small rooms (52 to 185 m2 of floor) are type 12, Hallway (decay 1.49 s, late reverb
  +441 mB). The three large halls `m13aa_02a`, `03a` and `04a` (382 to 794 m2) are type 2,
  Room (decay 0.4 s). The outdoor courtyard `m13aa_01a` (3147 m2) is type 19, Plain (late
  reverb -1926 mB, so almost none). The rows are the game's table at `0x0074C610`; their
  values are the standard EAX presets of those names.
- **Measured** in that session's `kmrp-miles.log`: the game switched between 19 and 12
  eight times, and each switch sent its whole row.
- **Measured** (one-off script, OpenAL Soft 1.25.2 64-bit, wave writer): a 40 ms noise burst
  sent through each row exactly as the module sends it (the row as
  `EAXREVERB_ALLPARAMETERS`, the voice's EAX room at 2000 x log10(0.6) mB). After the
  burst, the level fell 40 dB below the peak in 92 ms (type 2), 356 ms (type 12) and 331 ms
  (type 0), and in 8 ms with no effect. Type 19 left only a faint late echo, 52 to 55 dB
  below the peak at 0.1 to 0.5 s; type 12 was at -27 to -35 dB there.
- **Inferred:** the module plays each room type as the game asks, and the rooms do sound
  different. But a small and a big hallway get the same row, and the Enclave's big halls
  even ring shorter than its hallways. That is the game's own data. Real EAX hardware got
  the same values from the game, so it most likely sounded the same way (not compared).

**Not done or not checked.**

- **Heard working, not compared.** The maintainer listened on 2026-12-07 in the same GOG
  test game (dist build of 2912b20, `soft_oal.dll` 1.25.2, `EAX=3`, both keys on, normal
  volumes) on the Dantooine save, on Corsair HS80 headphones, and reported "eax works". Not
  done: a side-by-side with DSOAL, and other areas than Dantooine (section 6 step 3).
- The Advanced Sound panel's EAX row was not opened; the ini value was set by hand.
- IMA ADPCM files fail to load (logged); none were met in these scenes.
- Obstruction's scale and Miles's own distance falloff are guesses.
- The 2D voices (music, dialogue, interface) stay on Miles, so two sound engines share the
  device. Fine in these runs; not measured for latency.
- Shipping needs `soft_oal.dll` in the installer and its LGPL notice (section 3), and a
  setting for players. The Mac build has none of this. (Done in section 9, but for a kept
  copy of OpenAL Soft's source archive.)

## 9. On by default, KMRP Reverb and the Reverb row (2026-12-07, built, not yet tried in the game)

**The request** (the maintainer, 2026-12-07, after listening): a row under EAX on Advanced
Sound Options, "standard Echo and KMRP Echo", available only when EAX works; EAX on by default
"because it works"; the EAX description to say what KMRP replaces; the description to explain
both choices. Then: "the amount of stuff in the room also affects the echo like in real life",
and bigger things should matter more than smaller ones. Then: "account for different
materials", "only live calculate whatever is movable", "a map of things that it reads from
directly", and "let's call it reverb, not echo": the row is "Standard Reverb" or "KMRP
Reverb", and its description says what the difference is.

**On by default.** `openal-eax` is 1 unless `configs\kmrp.ini` says 0
(`KmrpInstallMilesTrace`). KMRP's installer, with KMRP's own engine or into a game the
KOTOR Patch Manager app manages (both since 2026-12-07; the engine route only before, KPM-1
of `audio-audit-1.6.1.md`), writes OpenAL Soft 1.25.2's 32-bit
`soft_oal.dll` and its licence (`openal-soft-LICENSE.txt`: the package's `COPYING`, then its
`LICENSE-pffft`, whose BSD-style terms ask for the notice beside a binary) into `KMRP\`, from
the official release archive pinned by SHA-256 in `tools/prepare_openal.ps1`
(`67A0C4B8...5434`; the GitHub release and openal-soft.org serve the same file, measured
2026-12-07). A `soft_oal.dll` already there that KMRP did not write is kept, not a reason to
refuse the install (`WriteOwnedUnlessTheirs`, `KpmEdition.cs`): the LGPL lets a player use
a build of their own. At the first start with it, KMRP sets `[Sound Options] EAX=3` in
`swkotor.ini` once (`[KMRP Sound] EaxDefault=1` records it, `KmrpSoundOptionsStartK1`);
the player's choice after that stands.

**The Reverb row** (`src/controller-native/K1SoundOptions.cpp`). Read in the GOG executable:
CSWGuiOptionsSoundAdvanced's constructor (`0x006E20A0`) binds Force Software at `+0x64`,
BTN_EAX at `+0x31C`, its right arrow at `+0x4E0`, its left at `+0x6A4`, the description's
label at `+0x868` and list at `+0xAE8`; the EAX level chosen is at `+0x318`, Force Software
at `+0x1314`, the Cancel flag at `+0x131C`; its input is `0x006E0F80` (vtable `+0x3C`). The
EAX row's three buttons are cloned one row below EAX, as Display Mode's row is
(`K1DisplayMode.cpp`): "Standard Reverb" or "KMRP Reverb". The row is greyed as the game greys
EAX (`0x006DDF40`: SetEnabled at vtable `+0x88`, the text colour `0x007A2408`) unless
KMRP's EAX is working (OpenAL Soft open with EAX 3), the EAX row shows EAX 1 to 3 and Force
Software is off. OK and Back keep the choice (`swkotor.ini` `[KMRP Sound] Reverb`, 1 for
KMRP Reverb, the default), Cancel forgets it. The description box gets KMRP's words for the
Reverb row (Standard Reverb: a few ready-made kinds for every room, whatever its size, its
materials and how full it is; KMRP Reverb: worked out from the room, its materials, its
doorways and what is in it) and, in place of the game's "If Creative Labs EAX (TM) is
available, this specifies the version of EAX used." (strref 48578), words saying that KMRP
replaces those sound cards with OpenAL Soft; both go through SetDescription's own steps
(`0x006DDE50`), with a text in place of a strref. Since the same day the EAX row is On or Off,
and this row, renamed Environmental Reverb, is hidden while EAX is off (section 11.6).

**KMRP Reverb** (`src/controller-native/K1RoomReverb.cpp`, `macos/tools/kmrp-roomreverb.c`).

- **Which room (read).** `CClientExoAppInternal::UpdateRoom` (`0x005EE860`) has the room
  record in `esi` when it passes the record's type (`+0x30`) to `SetDesiredEnvironment` at
  `0x005EE8D3`; the record holds its position at `+0x04` and its model's name at `+0x20`
  (`0x005C7D70`). KMRP's detour at `0x005EE8C9` (`KmrpReverbRoomK1`, 9 bytes replayed:
  `mov edx, [esi+0x30]`, `mov ecx, [0x007A39EC]`) copies the three. No patch in KOTOR Patch
  Manager's 0.8.2 catalog (`760e923`, 137 hook files) has an address in `0x005EE000` to
  `0x005EEFFF`, nor does the controller patch.
- **The room's shape (measured).** From `Override` or `chitin.key` (KMRP's own reader,
  `kmrp-keyed.h`; the engine's raw reader is not used: it frees the copy it reads,
  `ServiceFromEncapsulatedRaw`). The floor is the walkmesh's walkable faces
  (`surfacemat.2da`'s Walk column), cut into pieces of about 1 m2; the ceiling over each
  piece the lowest of the model's downward faces more than 1.5 m above it (faces put in a
  grid of 2 m cells first), the height the area-weighted median of those, the surface the
  model's faces between floor and ceiling (never less than a box's), the volume the air over
  each piece of floor. The model's nodes are turned by their orientation (a quaternion at
  `+0x1C`) as well as moved. A ceiling over less than a quarter of the floor makes the room
  open, and the game's reverb stays. Until the 1.6.1 audit the nodes were not turned and the
  ceiling was the median of every downward face above the floor, so outer shells and upper
  storeys counted (`audio-audit-1.6.1.md`, RM-1 and RM-2). Rooms without a walkmesh
  (decoration models) are skipped.
- **Materials (measured, 2026-12-07).** The models' own per-face material field is not a
  material (a skybox's faces count 1 to 6 in order); the walkmesh's is, and over the game's
  1,220 room models a texture's name often says one (rock, bark, hrdwd, grate, rust, window;
  most say only wall, flr or trim). So a floor face takes the walkmesh's material; any other
  face its texture's name when the name says one; else, facing up, the room's commonest
  floor; else the room's walls, which follow the floor (metal floor, metal walls; stone,
  stone; dirt, grass, mud, sand, snow or leaves, rock; wood or carpet, wood). Sky, cloud,
  planet, star field, flare, beam and glow textures are not surfaces. Absorption
  coefficients (the mean of 500 Hz and 1 kHz from the usual published tables, rounded):
  metal 0.07, stone 0.03, rock 0.05, wood 0.10, carpet 0.30, cloth 0.50, glass 0.10, water
  0.01, grass and leaves 0.30, earth and mud 0.20, sand 0.30, snow 0.60, plants 0.40, a body
  0.40. Of the 693 closed rooms, 535 have metal walls, 116 stone, 36 rock and 6 wood.
- **Doorways (measured).** The walkmesh's perimeter edges with a transition lead into the
  layout's other rooms (the Enclave's are 6.5 m wide); their length times the room's height,
  at most 3 m, absorbs all the sound that leaves through it (alpha 1). Doors are taken as
  open, as the game leaves a door once it is passed.
- **The map (measured, read directly).** `tools/build_reverb_map.py` builds the measuring
  code itself with a small main (`tools/reverb_map_main.c`) and runs it over every room of
  every layout in `chitin.key` and every model `placeables.2da` names, from those files alone
  (never the maker's `Override`), into `macos/tools/kmrp-reverb-map.h`: all 1,283 rooms of
  the layouts (693 closed; 314 whose files give nothing to measure, no walkmesh or none of it
  walkable, and the layouts' `****` places, are in it with a zeroed shape, which keeps the
  game's reverb) and 221 models (6 that cannot be read, at 0), about 5 s. Since 2026-12-07
  every room is in it (the maintainer: "account for every single room in the prebuilt
  table"); the maker counts the layouts' rooms apart from the rows it writes and stops when
  one is missing. The module reads a room from the map when the player's `Override` has no
  `.wok` or `.mdl` of that name; otherwise, or for a room of a layout the map does not know (a
  mod's), it measures the room once, with every other room of its area, on the first frame in
  the area. `Test-ReverbMap.py` (CI) fails when the measuring code, the maker or
  `KmrpRoomShape` changed since the map was made, or when the map lacks a layout's room, and
  `Test-RoomModel.py` (CI) holds every row to what a room can be. From the map as made again
  in the 1.6.1 audit: the Enclave's 10 to 12 m tall stone halls 3.8 to 4.2 s (4.7 s before,
  1.9 to 2.1 s under the old 0.1 rule). Over the closed rooms: median 1.27 s, 10% under
  0.71 s, 10% over 2.86 s. From the map before the audit: the Ebon Hawk's cabins 0.5 to 1.6 s
  empty, Endar Spire corridors about 1 s, the Enclave's hallways 1.2 s, the Kashyyyk wood hall
  0.64 s (1.24).
- **The things in the room (read).** The server area's objects (`+0x190`) through
  `CServerExoApp::GetGameObject` (`0x004AE750`): type byte `+0x08` (5 creature, 9
  placeable), position `+0x90`. Placeables do not move: the area's are listed when the
  area is new (its pointer changes), and again when the count of placeables in it changes
  (counted at every scan since the 1.6.1 audit, so one a script makes or destroys is seen), and each room's sum is made once. A placeable absorbs its model's faces by material:
  `placeables.2da`'s label names the material first (its textures are shared: a chair is
  drawn with the bed's), then each face's texture name, else metal; from the map by model
  name, measured once in the game when `Override` has the model or the map lacks it. Nothing
  arrives late (the maintainer, 2026-12-07: "I want no catching up"): `placeables.2da`
  (`Override`'s first) and the models of it the map lacks are read on a worker thread from
  the first frame KMRP Reverb runs, the main menu, and what is not there yet when a room needs
  it is read there and then, so a room's first sum is its final one. Until then the table was
  read when the first room was worked out, and its placeables counted 0 m2 until it came in
  (seen in the game: 5 placeables 0.0 m2 in `m13aa_03a`, 2.9 m2 on the next line). From the
  map: a double bed 5.6 m2 (cloth), a footlocker 0.36 (metal), a wooden crate 0.29, a potted
  plant 3.0, a Czerka banner 11.4. Creatures are the one thing that moves, so they alone are
  counted once a second: 0.5 m2 at the hit radius of a person (0.25 m), growing with the
  square of its own (`[+0x340]+4`, set from `appearance.2da` at `0x004ED721`): a Hutt (1 m)
  8 m2, a probe droid (0.2 m) 0.3 m2.
- **The reverb (inferred: Sabine's formula, not compared with a real room).** A is the
  surfaces, the doorways, the placeables and the creatures. The row the game sends for an
  indoor type (1 to 13, 21) keeps its filters, diffusion and balance of early and late sound
  and takes: decay time 0.161 V / A, environment size the cube root of V, reflections delay
  the mean free path 4V/S over 343 m/s and the late reverb 1.5 times that (EAX's limits), and
  a level: the reverb's energy 10 log10(85 m2 / A) against the direct sound, clamped to -15
  and +10 dB (section 9.2). The reverberant sound in a room is 4/A of what the source puts
  out, and OpenAL Soft keeps the reverb's energy the same whatever the decay time or
  environment size (section 9.1), so without this a small bare room and a big hall come out
  equally loud. 85 m2 is the median of the 718 closed rooms in the map before the 1.6.1
  audit (a quarter under 62, a quarter over 142); in the map made again it is 85.9 m2 of 693
  (63 and 129), so it stays: in that room the reverb is as loud as the direct sound, the maintainer's
  choice. Type 0, which the game plays dry, and the outdoor types are sent
  as the game has them. A change of more than 2% is sent again at once
  (`KmrpMilesResendRoomK1`). The log (`[KMRP] reverb:`) says for each room whether it came
  from the map or was measured, its materials, and what its placeables and creatures absorb.

### 9.1 Why every room sounded alike (2026-12-07, second try in the game)

With footsteps back, the maintainer heard every room the same, though the log showed decays
from 0.67 s to 4.5 s. Measured offline with OpenAL Soft 1.25.2's 64-bit build and its wave
writer: a click rendered with a row, then again with the row's room level at -10000 mB (the
direct sound alone), the second subtracted from the first to leave the reverb alone.

| Row 12, size 10 m | decay set 0.5 s | 1 s | 2 s | 4 s | 8 s |
| --- | --- | --- | --- | --- | --- |
| Decay measured (T20 on the reverb alone) | 0.42 s | 0.96 s | 1.98 s | 3.84 s | 7.29 s |
| Reverb energy against the direct sound | -7.8 dB | -7.6 dB | -7.3 dB | -7.3 dB | -6.8 dB |

Environment size 2, 10 and 50 m at 1.5 s: -7.3, -7.4 and -7.4 dB. The reverb field moves it
as it should (+1000 mB gave +9.8 dB). So the decay time arrives, but OpenAL Soft spreads the
same energy over a short or a long tail; in a real room it is 4/A of the source's, so a long
decay from little absorption is also louder. A first measurement with a click that alternated
sign every sample showed decays a third of those set: all of its energy was at 22 kHz, where
the row's decay HF ratio and air absorption shorten the tail; a broadband click is right.

A first fix moved each row's levels by 10 log10(85 m2 / A) and kept the game's overall amount.
Built and tried, the maintainer heard no difference, not even outdoors ("I even went outside
and it sounds the same"). The Miles trace showed KMRP Reverb's values reaching OpenAL Soft in
every room (`openal-eax: room row N sent:`), so the reverb was arriving and too quiet to hear.

### 9.2 How loud: the game's presets, a real room, and the level chosen

The game's own rows as it sends them, same method, with the 0.6 effects level every 3D sound
gets (`2000 log10(0.6)`, -4.4 dB): the reverb's energy against the direct sound.

| Where (Dantooine walk) | Preset (row) | Reverb | Decay |
| --- | --- | --- | --- |
| Enclave side rooms | Hallway (12) | -11.7 dB | 1.47 s |
| Enclave halls | Room (2) | -16.4 dB | 0.39 s |
| Outdoors | Plain (19) | -35.2 dB | none |

Of all rows: loudest Sewer pipe (21) -4.8 dB, 2.6 s, and Bathroom (3) -6.9 dB, 1.47 s; longest
Hangar (10) -12.9 dB, 8.5 s; quietest Carpeted hallway (11) -37.4 dB, 0.27 s. Indoor rooms
differed by about 5 dB, indoors and outdoors by about 20; the Enclave's big halls got a 0.4 s
preset and rang shorter than its side rooms.

A real room: most of the game's 3D sounds keep full volume to 4 m (`AIL_set_3D_sample_distances`
max 8, min 4 on 208 of 229), and at 4 m Sabine puts the reverberant sound at 16 pi r^2 / A of
the direct, about 10 dB over it in the median room. Gears of War 4, whose reverb came from
simulated acoustics, narrowed the physical range for play (about 100 dB to 25), held the
boost small rooms give the direct sound to +3 dB of the simulated +12, and let designers keep
big spaces long and small ones short (Raghuvanshi et al., "Project Triton", The Coalition,
https://cdn.gearsofwar.com/thecoalition/publications/Raghuvanshi_Nikunj_Gears_Of_War.pdf).
Offered "as loud as direct" (the reverb equal to the direct sound in the median room) or
"fully physical" (10 dB more), the maintainer chose as loud as direct (2026-12-07).

How it is sent: each indoor row's own reverb energy at a room level of 0 mB was measured once
(below); KMRP Reverb sets the room level to 0 and moves the row's reflections and late reverb
together by what is missing to reach 10 log10(85 / A), so the row keeps its own early and late
balance and its high filters. Since 2026-12-07 it also sets each row's room LF so the reverb's
lows (below 250 Hz) reach that level too, and its room rolloff to 1, so a far sound's reverb
falls with its direct sound: HUM-1 and HUM-2 of `audio-audit-1.6.1.md`, after the maintainer heard
the rooms' hum too loud (EAX 3's limits clamp the reflections at +1000 mB and the reverb at
+2000 mB).

| Row | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 21 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Reverb at room 0, dB | -10.8 | -2.0 | +7.5 | -21.6 | -0.2 | -3.3 | -2.1 | -1.9 | -0.9 | +1.5 | -23.0 | +2.7 | +2.0 | +9.6 |

Checked the same way, as it is now sent, without the effects level (aims in brackets): the
hall `m13aa_03a` (A 164 m2) +1.7 dB (+1.6), 4.29 s; the side room `m13aa_02g` (62 m2) +5.4 dB
(+5.8), 0.60 s. In the game, with the effects level, that is -2.9 dB and +1.0 dB, against
-16.4 dB and -11.7 dB from the game's presets. Heard (2026-12-07): "now I can hear it, much
better", the reverb good, but the footstep itself "smeared ... almost doubled" (section 9.3).

### 9.3 Three of Gears of War 4's lessons (chosen by the maintainer, 2026-12-07)

The maintainer asked for the Gears team's optimisations, put to them before they were made.
Gears measured each sound's initial energy (its first 10 ms) and reflected energy (10 to
210 ms). Same method as 9.1, in the game with the effects level:

| 10 to 210 ms after a click, against it | |
| --- | --- |
| The game's Hallway (row 12, the Enclave's side rooms) | -12.2 dB |
| The game's Room (row 2, its halls) | -16.8 dB |
| KMRP Reverb, side room `m13aa_02g` (0.6 s) | +0.9 dB |
| KMRP Reverb, hall `m13aa_03a` (4.3 s) | -5.2 dB |

Nothing landed in the first 10 ms (the click's own energy rose 0.0 to 0.1 dB), and the early
reflections were not it: without them, or delayed to 10 and 15 ms, the side room gave +5.2 and
+5.3 dB (without the effects level) against +5.3. A short reverb as loud as the direct sound
puts nearly all of its sound into the 200 ms after a step: a second step. Of the talk's lessons,
already in place: the range narrowed for play (Gears 100 dB to 25; KMRP Reverb's room levels
-15 to +10 dB), small spaces short and big ones long (Sabine gives it), one reverb per room.
Chosen and built:

- **The 200 ms after a sound held 6 dB under it** (Gears: what a small room adds to a sound
  held to +3 dB of +12, the reverb kept in "a sensible dB range"). The share of the tail in 10
  to 210 ms is worked out from the decay and the reverb delay; when the level would put more
  than -6 dB there, the room's level is lowered by the excess. EAX has one late reverb, so this
  lowers the room's whole reverb: `m13aa_02g` from +1.4 to -5.7 dB, `m13aa_03a` untouched
  (-6.4 dB in the window). The room's log line says "held 6 dB under the sound" when it applies.
- **Nearer sounds drier** (Gears' wetness ratio, "sense of distance"). The game keeps a 3D sound
  at full volume up to its Miles minimum distance (4 m for most), so a sound beside the listener
  had the reverb of one at 4 m. With KMRP Reverb on, each source's EAX room send is lowered by
  20 log10(d / start) dB closer than the start, at most 18 dB, on top of the game's effects
  level; it follows the source, the listener and the minimum distance as they change. The
  trace's `AIL_resume_3D_sample` lines give each sound's distance and send. First built with
  the start at the minimum distance: heard, the footsteps were "much better" but had no long
  reverb in the big hall. The trace showed why: the listener is the camera, 1.9 m from the
  player, so the player's own steps lost 6.5 dB (send -1088 mB against -443 for the party's
  at 4.7 to 7 m), leaving the hall's 4.5 s reverb at -9.3 dB. Since then the start is the
  minimum distance but no farther than 2 m (the maintainer's choice): the player's steps get
  the room's full reverb, sounds closer than 2 m still less.
- **A fade between rooms** (Gears' smooth indoor and outdoor blend). With KMRP Reverb on, a new
  room's row is reached over 0.5 s, every field moved in a straight line (levels in mB, so in
  decibels), the environment index and the flags taken at once (`KmrpMilesRoomFadeK1`, once a
  frame). Standard Reverb switches at once, as the game did.

Not heard yet.

**F8 swaps KMRP Reverb and Standard Reverb in the game** (asked for 2026-12-07, to compare
without the options screen). The game's key table (`keymap.2da`) binds F1 to F6 and none of F7
to F12; F12 is Steam's screenshot key. The key is read once a frame while the game's window is
in front, and it changes the Reverb row's own setting (`swkotor.ini`). The notice is the game's
bark bubble with no speaker, `CClientExoApp::BarkString` (`0x005EDBB0`, the invalid object id)
into `CGuiInGame::ShowBarkBubble` (`0x0062AB30`), which shows nothing outside play; with EAX
off it says so instead. The Reverb row's description names the key.

**The ambience that goes when entering a room is the game's.** Heard 2026-12-07: "the
ambiance almost wind or hum like disappears suddenly when changing a room". It is not one of
KMRP's 3D voices (the trace has no looping 3D sound). The area file gives each room an
`AmbientScale`, which `CClientExoAppInternal::UpdateRoom` passes to
`CExoSound::SetDesiredAmbientScale` (`0x005EE8D8`); the sound update (`0x005D9590`) moves the
ambience there linearly over about a second (the frame time, at most 0.1 s a step). The
Enclave (`danm13.rim`, `m13aa.are`): `m13aa_01a` 1.0, `02a` 0.74, `01f` 0.5, `99z` 0.17,
`04a` 0.14, `02g` 0.09, every other room 0, `03a` too.

### 9.4 The ambience and the reverb blended at doorways (built 2026-12-07, fixed after the first try, not heard again)

Asked for 2026-12-07 after the ambience above; the maintainer's choices: a 4 m blend, the
reverb blended the same way, both part of KMRP Reverb (Standard Reverb keeps the game's own).
Gears of War 4 did the same with its "outdoorness", the share of a sound's energy reaching the
sky, which "changes smoothly as player approaches transition" and also drove wind and rain.

Facts it rests on (read 2026-12-07 in the GOG 1.03 code):

- `CClientExoAppInternal::UpdateRoom` (`0x005EE860`, called at `0x00603A9F`) is given a
  position: the player character's (`+0x1DC`), or the camera's in the free camera. It finds the
  room there (`0x00605610`, -1 for none, then nothing is set) and takes its record
  (`CSWCArea::GetRoom`, `0x006054F0`): `[area+0x260]` plus `0x48` times the index, an array
  made with `new[]`, so its count is the dword before it (freed at `0x006087F5`). The area is
  `[[CClientExoAppInternal+0x18]+0x48]`, and `CClientExoAppInternal` is `[CClientExoApp+4]`.
- It then sets the record's preset type (`+0x30`) with `CExoSound::SetDesiredEnvironment`
  (`0x005D6470`) and its ambience volume (`+0x34`) with `CExoSound::SetDesiredAmbientScale`
  (`0x005D6480`), which stores it at `[[0x007A39EC]]+0x24`; the sound update (`0x005D9590`)
  eases the ambience there.
- A walkmesh edge with a transition other than -1 is a doorway, and the transition is the
  index of the room on its other side in the layout, which is also its record's index:
  `m13aa_02g` opens to 2 (`02f`) and 19 (`04a`), `m13aa_03a` to 19 (`04a`) and 15 (`02e`), as
  walked in the game.

What was built:

1. **Doorways in the map.** `kmrp-roomreverb.c` joins each room's transition edges into
   straight runs, one per doorway (an edge that starts where another into the same room ends,
   running the same way, within about a degree), and keeps their two ends and the room
   across. The map has 2,998 of them for its 1,283 rooms (the 314 with nothing to measure have
   none); the Enclave's are single 6.5 m runs. Each room row of `kmrp-reverb-map.h` names its
   first doorway and how many; a room whose walkmesh is in `Override`, or of a layout the map
   does not know, is read in the game, once, with its area's others on the area's first frame.
   Until 2026-12-07 the map left out the rooms with nothing to measure, and their doorways
   were read on the worker when the player came near (`m08aa_10c (measured): 0 doorways` in
   the log). `Test-ReverbMap.py`
   checks the doorway table against the room rows.
2. **The weights** (`macos/tools/kmrp-doorway-blend.h`, plain C). From the position
   `UpdateRoom` was given: a doorway d metres away weighs 0.5 x (1 - d / 4 m) for the room
   across it, the distance to the doorway's segment (beyond its end, to the end). Half at the
   doorway, nothing from 4 m in; the same seen from either side, so nothing jumps when the
   game moves the player into the next room. A room with two doorways near counts the nearer.
   The doorways of each room pulled are searched as well, one step on, so a third room met at
   a corner is pulled from either side (RV-1 of `audio-audit-1.6.1.md`; before, its share fell
   from 0.40 to 0 in one step). Then the room the player is in counts 1 less the heaviest
   pull, and when that and the pulls come to more than 1 each is divided by their sum; the
   room the player is in has the rest. At most four rooms, the heaviest. `Test-DoorwayBlend.py` checks this on the Enclave's doorways: half at the
   doorway from either side, no step over 1% in 5 cm walking through it, a quarter 2 m in,
   nothing past 4 m, the whole shared in a crowd of doorways, and the corner of 02g, 02f and
   04a walked across with no step of 0.02 or more.
3. **The ambience.** A hook at `0x005EE8D8` (`KmrpAmbientScaleK1`) replaces `fld [esi+0x34]`,
   `push ecx`, `mov ecx, [0x007A39EC]`: KPM skips them and the callback makes the
   `SetDesiredAmbientScale` call itself, with the room's own volume, or with KMRP Reverb on and
   EAX working, the room's moved toward each room's across by its weight. It returns 1, and KPM
   leaves through the consumed exit at `0x005EE8EA` (`pop esi`, `pop ebx`, `ret 4`), with the
   stack as the skipped `push` left it; the `fstp` and the call after are not run. The
   engine's easing stays. A new hook: the patch manager must install it again, a module swap
   is not enough.

   The first try in the game (2026-12-07, the maintainer: "it sometimes cuts off harshly with
   no fading for the ambiance") showed a rule of the engine's easing. The sound update
   (`0x005D9590`) moves the ambience volume (`+0x14` of `CExoSound`'s internal object) toward
   the desired one (`+0x24`) by (desired - start) x frame time each frame, a straight one-second
   ramp from where it started (`+0x18`, the scale `[0x0073D764]` is 1.0). It sets the ambient
   sounds (types 4 and 0x15) to the volume only when it differs from that start
   (`0x005DA0C8`, `0x005DA451`), and a frame on which the desired volume changed puts the
   start at the volume. A desired volume changed on every frame, as the blend is while the
   player walks, was eased but never heard: the sounds kept their old volume until the walk
   stopped, then jumped to the new one. The callback now sends a new value at most every
   150 ms (`kAmbientSendGapMs`), and not the value the game already holds; the frames between
   carry the ramp to the sounds. Without the blend (Standard Reverb) the room's own volume is
   still sent at once.

   The same try found doorways seen from one side only: 115 of the map's 2,929 doorways in
   the game's layouts have no doorway back in the room across (that room's walkmesh edge has no
   transition), so stepping through one moved the blend from half to nothing at once. A
   room's doorways are now taken with those of the other rooms of the area that lead into it
   (their transition is its record's index), unless it has its own into that room
   (`DoorwaysBothWays`, worked out once per room and layout).
4. **The reverb.** Each frame the rooms across the doorways near (from the hook) are worked out
   as the room is (their own preset type from their record, their own shape, placeables and
   creatures; again once a second). As the row is sent (`KmrpRoomReverbAdjustK1`), each one's
   row (the game's table row for its type, changed by KMRP Reverb when it is an indoor room it
   has) is mixed into the room's by its weight, field by field as the fade moves them (levels
   in mB, so in decibels); the environment index and the flags are the heaviest room's. An
   outdoor neighbour brings the game's own outdoor row in. A weight moved by more than 0.03 is
   sent again, about ten times a second walking through a doorway, each eased by the
   half-second fade; the Miles trace's `room row N sent` line is written at most once a second
   for a row.
5. **The description** of the Reverb row says so: near a doorway, the room ahead is heard
   coming in, its reverb and its background sound growing as the player walks up to it.

To check in the game: the walk from `m13aa_02a` (ambience 0.74) into `02f` (0), where the
ambience should now fall over the 4 m on each side of the doorway rather than at the step, and
from the side room `02g` into the hall `04a`, where the hall's long reverb should come in
before the step. F8 switches to Standard Reverb, which has neither.

`openal-eax: room row N sent:` in the Miles trace gives the size, decay, reflections and
reverb levels of every row KMRP Reverb sent.

**Footsteps silent (2026-12-07, first try in the game).** The map, the hook and the reverb
ran (the log: the Enclave's halls from the map, decay 4.5 s, creatures counted), but no
footstep was heard: OpenAL Soft reported each footstep stopped the moment it was played
(`AIL_3D_sample_status` 2, done, where the session heard earlier had 4, playing), so the game
ended it. Measured offline with OpenAL Soft 1.25.2 and the game's row 2 as sent and as KMRP
Reverb changed it: sources play, the device stays connected; the reverb values are not the
cause. A source stops at once when OpenAL Soft's device is gone (`ALC_CONNECTED` 0; a
wireless headset asleep or switched, a device unplugged), which OpenAL Soft does not follow
by itself, while the game's 2D sounds play on through Miles. Since then a play that does not
start checks `ALC_CONNECTED` and reopens the device on the default output with
`alcReopenDeviceSOFT` (`ALC_SOFT_reopen_device`, keeping sources, buffers and the EAX room),
at most once a second, and plays again; it is written to `kmrp-kpm.log`. With the trace on,
OpenAL Soft's own warnings go to `KMRP\logs\openal-soft.log`. Inferred, not proven: the lost
device was not caught in the act.

**Not done or not checked.** Not heard: the reverb values, and the reopening. The coefficients are textbook values, not fitted
to the game's presets; a texture name that says nothing falls back on the floor's material.
A placeable a script makes or destroys after the area is entered is counted again when the
area's count of placeables changes (checked once a second since the 1.6.1 audit, RV-3). The
Default button sets Environmental Reverb to KMRP and Headphones 3D to Auto. OpenAL Soft's
1.25.2 source archive is not attached to a KMRP release yet: the maintainer attaches it to
each release that carries the library (item 16 of the release checklist in
`patcher-ui-build.md`). KMRP's installer writes `soft_oal.dll` in both of its routes since
2026-12-07; a game patched only with the KOTOR Patch Manager app's own `.kpatch`, without
KMRP's installer, still has none, so EAX stays off there unless the player adds one.

### 9.5 Every room measured: statistics (2026-12-07)

`tools/reverb_room_stats.py` takes every room of every area of the game with the preset type its
area gives it and the placeables its area file puts in it, renders each indoor room KMRP
Reverb works out (617 of 1,207) and each indoor preset offline through OpenAL Soft, and writes
[`reverb-room-statistics.md`](reverb-room-statistics.md): decay, early decay, and the reverb's
level whole, in the mids, in the lows and right after the sound, by preset type, size and
place, Standard against KMRP. Its saved baseline
(`testing/benchmarks/reverb-room-stats-baseline.json`) lets a later run show what a change moved.
What the first run found, not changed since: in the rows that keep very few highs (Living
Room, Carpeted Hallway, Sewer Pipe, Hangar, Padded Cell), OpenAL Soft rings the mids for a
third to two thirds of the decay KMRP sends, so those rooms sound shorter than `FromRoom`
works out; and 9 rooms land up to 1.1 dB above the 6 dB limit right after a sound.

## 10. How KMRP uses OpenAL Soft, checked against its own guidance (2026-12-07)

Read against OpenAL Soft 1.25.2's source (the version installed in `KMRP\`) and its
`alsoftrc.sample` and `docs/env-vars.txt`, after the crash on quitting (section 9.4).

Already as recommended:

- `KMRP\soft_oal.dll` is loaded by its full path, never a system `OpenAL32.dll` or router.
- Opening: the device, a context, made current. Closing, when the game closes its 3D provider
  (as it quits): every source and buffer deleted, no context current, the context destroyed,
  the device closed. Before 2026-12-07 nothing was closed, and the game crashed on every quit.
  Nothing is called from `DllMain`.
- A buffer is detached from its source (after the source is stopped) before it is deleted.
- At most 64 sources, under OpenAL Soft's default 256; a failed `alGenSources` is checked.
- `AL_INVERSE_DISTANCE_CLAMPED`, DirectSound 3D's and so Miles's model: the minimum distance is
  `AL_REFERENCE_DISTANCE`, the maximum `AL_MAX_DISTANCE`, the rolloff on every source.
- Positions and both orientation vectors have Z flipped: OpenAL is right-handed.
- 3D sounds are mono (measured), which OpenAL places; it does not place stereo.
- A lost device is opened again (`ALC_EXT_disconnect`, `ALC_SOFT_reopen_device`).
- One lock around every call; the source's EAX room send is sent again only when it moves 0.5 dB.

Changed after the check:

1. **Windows' default output is followed.** OpenAL Soft's WASAPI backend only reports a new
   default output (`OnDefaultDeviceChanged` raises an event); a device opened as the default
   stays where it was while that output is still there, so the 3D sounds could stay on the
   speakers while the game's other sounds moved to a headset. KMRP asks for that event
   (`ALC_SOFT_system_events`, `alcEventCallbackSOFT`); the callback, on OpenAL Soft's watcher
   thread, only sets a flag, and the next call into KMRP's sound (on the game's thread) opens
   the device again on the new default with `alcReopenDeviceSOFT`, keeping every source,
   buffer and the room. Written to `kmrp-kpm.log`.
2. **A sound's load is judged by its own errors.** `alGetError` returns the oldest error not yet
   read, so an error left by an earlier call made a good WAV count as failed, and the game did
   not play it. The error state is now cleared before the load, as before `alGenSources`.
3. **EAX is tried, not only named.** A player's own OpenAL Soft settings can name EAX 3 and
   still fail every `EAXSet` (fewer than the four sends EAX needs, `sends` in `alsoft.ini`; a
   default reverb). Opening now sets one room (`EAXREVERB_ENVIRONMENT`, generic); if that
   fails, KMRP's providers do not open, the game keeps Miles's own sound, and `kmrp-kpm.log`
   says why.
4. **Each frame's changes arrive together.** The context defers its updates
   (`AL_SOFT_deferred_updates`) and hands them over once a frame (`alProcessUpdatesSOFT`, from
   the GUI frame, after the reverb fade's step), so the listener and every sound move at the
   same moment rather than call by call. A sound that is played takes its own settings at
   once (OpenAL Soft's `InitVoice`); only the listener can be a frame behind. If the frame
   stops coming (a movie, a loading screen), the next call into KMRP's sound hands them over
   once they are 50 ms old.

Left as it is, on purpose: OpenAL Soft reads a player's own `alsoft.ini` (in `%APPDATA%`, then
in the game's folder, then `ALSOFT_CONF`), and KMRP does not override it. A `[reverb] boost`
there moves every room's reverb away from the levels chosen by ear in section 9.2, and
`hrtf` there decides whether headphones get HRTF under Auto (section 11); both are the player's
choice. When a player reports reverb far louder or quieter than expected, ask for that file
first.

Not checked in the game yet: all four. Built 2026-12-07.

## 11. Headphones 3D (HRTF) (built 2026-12-07; On not given in the first try, fixed, not yet heard)

**The request** (the maintainer, 2026-12-07): a setting **Headphones 3D (HRTF)** with Auto (the
default), On and Off for KMRP's OpenAL Soft, applied while the game runs, shown on Advanced
Sound Options beside EAX and Reverb, kept in an INI file, and never breaking EAX, KMRP Reverb,
speakers or a player's own OpenAL Soft settings. After the first try in the game: "When
Headphones 3D (HRTF) is set to On, KMRP should request stereo binaural HRTF output through
OpenAL Soft, even when Windows or headset software reports virtual 7.1"; then the choices
offered should follow what the output can really do; then EAX should be one On/Off switch with
both rows under it, shown only while it is on.

### 11.1 EAX and HRTF are different things

- **EAX** (sections 7 to 9) is the *room*: the reverb a sound rings with and how it is muffled
  behind walls. KMRP Reverb decides what that room is.
- **HRTF** (head-related transfer function) is the *direction*: OpenAL Soft filters each sound
  as a head and ears would, so on headphones it can be placed in front, behind, above or below,
  not only left or right. It changes how OpenAL Soft turns its mix into two channels; it does
  not change the sounds, their positions or the reverb.
- They work together: OpenAL Soft renders the reverb into its ambisonic mix, which HRTF then
  decodes for headphones (alc/panning.cpp, read). On speakers HRTF sounds wrong, which is why
  Auto leaves it to OpenAL Soft.
- Only the game's 3D sounds go through OpenAL Soft (section 8); music, menus and the other 2D
  sounds stay with Miles and are not changed by this setting. The setting has an effect only
  while KMRP's EAX providers are in use, so its row is shown only while EAX is on.

### 11.2 Why On was not given in the first try (measured 2026-12-07)

The maintainer chose On and the log said "asked for, not given, now off (the output is not
stereo)". OpenAL Soft's trace (`ALSOFT_LOGLEVEL=3`) showed the Corsair HS80 headset opened with
an 8-channel 7.1 mix format (channel mask `0x63F`). A silent probe (no source made, so nothing
heard; `hrtf_policy_harness.cpp device`, and the scratch probes before it) then showed that this
depends on the program's name:

| Program name | Windows mix format | `ALC_HRTF_SOFT = ALC_TRUE` alone | Auto | Off |
| --- | --- | --- | --- | --- |
| `swkotor.exe` | 7.1 (8 channels) | 7.1, HRTF off, status unsupported format | 7.1, off | 7.1, off |
| any other name | stereo | stereo HRTF, on | stereo HRTF, on (headphones reported) | stereo, off |

Something on that PC gives a program named `swkotor.exe` a virtual 7.1 output: the headset has
Corsair's audio effects (an APO) installed, and iCUE and Nahimic are present; Windows' own
compatibility database lists only `swkotor2.exe`. Which one does it is not confirmed, and KMRP
does not need to know: the fix asks for the layout.

### 11.3 What each choice asks (read in OpenAL Soft 1.25.2, `alc/alc.cpp`, `UpdateDeviceParams`)

| Choice | Request | What OpenAL Soft does |
| --- | --- | --- |
| Auto | `ALC_HRTF_SOFT = ALC_DONT_CARE_SOFT` | Its own decision: the player's `alsoft.ini` (`stereo-encoding`, the old `hrtf`), else HRTF when the output reports headphones and is stereo. The output's own layout |
| On | `ALC_HRTF_SOFT = ALC_TRUE`, `ALC_OUTPUT_MODE_SOFT = ALC_STEREO_HRTF_SOFT` | Stereo with HRTF: OpenAL Soft asks WASAPI for a stereo stream whatever the mix format says |
| Off | `ALC_HRTF_SOFT = ALC_FALSE` | No HRTF, the output's own layout; any other stereo encoding set in `alsoft.ini` (UHJ, basic) is kept |

- `ALC_OUTPUT_MODE_SOFT` (extension `ALC_SOFT_output_mode`, a device extension: asked of no
  device, OpenAL Soft names it nowhere, measured) sets the channels and the stereo encoding
  together; it is applied after `alsoft.ini`'s `channels`, so it wins over that too. Windows'
  shared-mode engine took the stereo stream on the HS80 named `swkotor.exe` at context creation,
  through `alcResetDeviceSOFT` and through `alcReopenDeviceSOFT` (measured). Without the
  extension, On asks `ALC_TRUE` alone, as in the first try.
- Auto and Off ask for no layout. Each call works the request out afresh, and the layout flag is
  set only when a layout is asked for, so after On they give the output's own layout back:
  measured, 7.1 again on the HS80 named `swkotor.exe`, and 5.1 kept on OpenAL Soft's null output
  set to `channels = surround51`. A real 5.1 or 7.1 speaker set is therefore unchanged by Auto
  and Off.
- Windows' speaker configuration, the headset software and the player's `alsoft.ini` are never
  written: every choice is a request through the API, for KMRP's device only.
- The attributes not given keep the device's values (`numSends` starts from
  `device->NumAuxSends`), so EAX keeps its four sends. Measured: four sends before and after
  every change.
- The request is never taken for the result. After each change KMRP reads back `ALC_HRTF_SOFT`
  (whether HRTF is on), `ALC_HRTF_STATUS_SOFT` (why not), `ALC_OUTPUT_MODE_SOFT` (the layout) and
  `ALC_HRTF_SPECIFIER_SOFT` (the data set's name; OpenAL Soft 1.25.2 has one built in,
  "Built-In HRTF", measured). On counts as given only with HRTF on *and* a stereo HRTF layout.
- **Processed twice.** With On, OpenAL Soft hands Windows a stereo stream already shaped for
  headphones. Where headset software adds its own virtual surround (Corsair's, Nahimic,
  Windows Sonic), that stereo may be processed again; no API tells KMRP whether it is. The
  description therefore asks the player to turn the headset's own virtual surround off with On.

### 11.4 What the output can do, and so which choices are offered

A reported 5.1 or 7.1 layout is not taken as a reason to refuse On (the HS80 reports 7.1 and takes
stereo HRTF). KMRP probes instead (`kmrp_hrtf::ProbeOutput`): a second device opened on the same
output by its own name (`ALC_ALL_DEVICES_SPECIFIER`), a context made on it with On's request, what
OpenAL Soft gave read back, both closed again. No source is made, so nothing is heard, and KMRP's
own device is neither reset nor touched (tested on the fake and on the real null output while a
sound played). `ALC_NUM_HRTF_SPECIFIERS_SOFT` says whether there is HRTF data at all.

| Capability | When | Choices offered |
| --- | --- | --- |
| Full | stereo HRTF made on this output | Off, Auto, On |
| Auto and Off | HRTF data, but stereo HRTF could not be made (the output refuses stereo, no `ALC_SOFT_output_mode` on a surround output, the probe's device did not open) | Off, Auto |
| Unavailable | no `ALC_SOFT_HRTF`, or no HRTF data | the row greyed, "Headphones 3D: Not available" |
| Hidden | KMRP's OpenAL Soft is not in use (`openal-eax=0`, or it failed to open with EAX 3) | no row |

- **When it is probed.** When KMRP's device opens, before its context (the request depends on
  it; the game opens and closes its 3D provider several times at start, and one probe, kept by
  the output's name, serves them all). When Windows' default output changes or a lost device is
  opened again, before the reopen, and once more after it if the output was not there yet. While
  KMRP's device is not open (EAX was off when the game started and is turned on in Advanced
  Sound), the default output is probed when EAX is switched on or the screen opens, at most
  every five seconds, and no device is left open. Never once a frame.
- **A saved On that this output cannot give** runs as Auto (`kmrp_hrtf::Effective`), the row
  shows Auto, and `swkotor.ini` keeps On: on an output that can, On is in force again. Only a
  change made by the player writes the file.
- **The row follows a change.** A counter moves with each new capability or state read back; the
  open screen then shows the value in force again (a value the player stepped to is kept if it is
  still offered), and the description's last line is written again.

### 11.5 How it is built

- `src/controller-native/K1HrtfPolicy.h`: the policy with nothing of the game in it. The request
  for each mode, the INI value, finding both extensions, the probe and the capability, the mode
  in force, applying a mode (`alcResetDeviceSOFT`), reading the state back and the words shown.
  Tested on its own (section 11.7).
- **At start** (`K1Miles3D.cpp`, `al::Open`): the choice is read once from `swkotor.ini`,
  `[KMRP Sound] Headphones3D = Auto | On | Off` (beside `Reverb`; anything else, or nothing, is
  Auto). Once the device is open, the extensions are looked for on it, `alcResetDeviceSOFT`
  through `alcGetProcAddress` (an extension's function, not a DLL export), and the output is
  probed. The request for the mode in force goes with `alcCreateContext`, so no reset is needed at
  start; should a context not be made with it, one is made without it, as before. The probe and
  the state read back go to `KMRP\logs\kmrp-kpm.log`.
- **A change in the game** (`KmrpMilesHrtfChooseK1`, on OK or Back of Advanced Sound Options
  when the row changed): the choice is saved first, then, under the sound lock, the frame's
  waiting updates are handed over and the device is reset with the request for the mode in force.
  Sources, buffers, their play state and EAX's effect slot stay (measured: a looping sound kept
  playing its buffer and `EAXSet` kept working through On, Off, Auto and back, on stereo and on
  5.1). The result is written to the log.
- **A failed reset**: tried once more with the request the device had, then by reopening it with
  that request, so the sound comes back as it was; the choice stays saved for the next start and
  the description says so.
- **No `alcResetDeviceSOFT`** (an OpenAL Soft older than 1.20 put in `KMRP\` by hand): the choice
  is saved and the description says it takes effect when the game starts again.
- **Every reopen carries the request.** A reopen without attributes works from `alsoft.ini` alone,
  so a chosen On or Off would fall back to Auto when Windows' default output changes or a lost
  device is opened again (section 10). Both reopens (`al::Upkeep`, `al::Recover`) pass the
  request and read the state back. Measured: stereo HRTF survived a reopen with the request and
  was lost in one without it.

### 11.6 Advanced Sound Options: EAX On or Off, and the two rows under it

The maintainer's requirement (2026-12-07): "EAX is the master setting, with only On / Off. When
EAX is On, show two additional settings directly underneath it, in this order: 1. Environmental
Reverb: Standard / KMRP 2. Headphones 3D (HRTF): Auto / On / Off". Built in
`K1SoundOptions.cpp`, read in the GOG executable:

- **EAX On or Off.** The game's arrows step the level 0 to 3 (`0x006DFBB0` left,
  `0x006DFBF0` right, up to `min(3, CExoSound 0x005D6460)` on the sound object at `0x007A39EC`)
  and set the value's strref (`0x006DDD70`: "EAX Disabled", "EAX", "EAX 2", "EAX 3"). KMRP puts
  its own handlers in their places in each arrow's event list (12-byte entries at control
  `+0x38`, count `+0x3C`): left sets 0, right the best level, each then calls the game's
  `0x006DDD70` (so the arrows hide as before), plays the GUI sound and sets the changed flag
  (`+0x1318`), so OK stores the level and reopens the 3D sound as the game always did. The value
  reads **EAX: On** or **EAX: Off**. A level of 1 or 2 from before is raised to 3, in
  `swkotor.ini` at start and on the screen. The keyboard's and the pad's Left and Right reach the
  same handlers (the pad presses the EAX arrows). If another patch has replaced the arrows'
  handlers, KMRP leaves them and EAX keeps the game's levels.
- **The rows.** "Environmental Reverb: Standard" or "KMRP" and "Headphones 3D: Off", "Auto" or
  "On" (only the choices the output allows, section 11.4), the EAX row's three buttons cloned one
  and two rows under EAX. While EAX shows Off both rows are hidden and taken out of the up and
  down order, so the screen is the game's own; their choices are not touched. While EAX shows On
  they appear in that order, greyed as the game greys EAX while Force Software is on. The rows
  follow the EAX value on the screen at once, before OK.
- **OK, Back, Cancel, Default.** OK and Back save a row only if the player changed it, before the
  game reopens the 3D sound, so a new Headphones 3D choice is in the device it opens. The Cancel
  button forgets the changes. The pad's B is the game's Back here (`0x2E`), so it keeps a
  change, as it does for the game's own EAX row (seen in game 2026-12-07: EAX Off then B saved
  `EAX=0`). Default (the game's, `0x006E1270`, EAX at its best) also sets the rows'
  defaults, KMRP and Auto; OK then saves them.
- **The descriptions.** Short, in the game's own manner (Force Software's "ON: ..." and
  "OFF: ..."; the maintainer, 2026-12-07: "much shorter, similar in how kotor describes
  things"). EAX: room reverb and muffling through OpenAL Soft with EAX 3, what ON and OFF do,
  that Force Software must be off. Environmental Reverb: STANDARD the game's reverb, KMRP shaped
  by each room and blended at doorways, F8 to compare. Headphones 3D: what it does, AUTO, ON
  (headphones only, headset's own virtual surround off) and OFF (best for speakers), then a last
  line **Right now:** from the state read back ("on", "off (no headphones reported)", "off. The
  output is 7.1. On headphones, choose On." and the like). The full explanation is this
  document; the screen only says what each choice does.

### 11.7 What is verified, and what is not

Verified by tests (nothing heard):

- `Test-HrtfPolicy.py` (91 checks, CI group): the request for each mode with and without
  `ALC_SOFT_output_mode`; a stereo output; a 7.1 output (On gives stereo HRTF, Auto and Off keep
  and give back 7.1); no output mode on surround (On not given); an output refusing stereo; the
  probe (its device and context closed, the game's device untouched) and every capability
  (full, Auto and Off, unavailable, hidden, the probe's device not opening); the choices offered
  for each; a saved On running as Auto and still saved as On; a missing `alcResetDeviceSOFT`; a
  failed reset; the words; the INI value.
- `Test-HrtfOpenAL.py` (60 and 61 checks, quick group, needs `build/deps/kmrp-openal.dll`): the
  real OpenAL Soft 1.25.2 on its null output, a test settings file of its own read last (the
  player's `%APPDATA%\alsoft.ini` cannot be hidden from it, so the test's file sets every key
  that would change the result). The probe (full on stereo and on 5.1), a second probe while a
  looping source plays leaving the device as it was, then On, Off, Auto, On, Auto, Off while the
  source plays with EAX: each applied as asked, the source still playing its buffer, `EAXSet`
  succeeding, four sends, no OpenAL error. With `channels = surround51`: On gives stereo HRTF,
  Off and Auto give 5.1 back. A reopen with the On request keeps stereo HRTF; one without drops
  it.
- The silent probe on the maintainer's HS80 (`hrtf_policy_harness.cpp device`, a copy named
  `swkotor.exe` and one not, 2026-12-07): both offered Auto, On and Off; named `swkotor.exe`,
  Auto gave 7.1 with HRTF off, On stereo HRTF, Off and Auto 7.1 again; under another name, Auto
  gave stereo HRTF, Off stereo.

Not verified, needs listening on the maintainer's PC:

1. On with the HS80: sounds placed in front, behind and above, nothing harsh or thin, and
   whether Corsair's own virtual surround has to be off for it to sound right.
2. Off and Auto with the headset: the game sounds as it did before this change (7.1 virtual
   surround from the headset software, as before).
3. A change while sounds play: a short gap at the reset is expected (the output stops and
   starts), but no click that stays, no sound lost, the room's reverb still there.
4. Windows' default output changed with On chosen (the log should say the probe and "on" after
   each move).
5. EAX and KMRP Reverb unchanged after several changes (F8 still switches the reverb).
6. The screen: "EAX: On" and "EAX: Off"; both rows appear under EAX and disappear without a gap;
   the texts fit their buttons at 800x600 (KMRP's smallest size) and 3440x1440
   ("Environmental Reverb: Standard" is the longest); mouse, keyboard and pad reach the rows
   and step them; Cancel forgets; Default sets KMRP and Auto; a choice survives EAX off and
   on, and a restart.
   **Seen in game on 2026-12-07** (GOG 1.03 with KPM, 3440x1440, HS80, scripted input, not
   heard): all of item 6 at 3440x1440, and Force Software greying the rows; Off, Auto and On
   offered; On gave stereo HRTF and Auto and Off 7.1, each by a reset with no reopen; with EAX
   off at start, On was still offered and OK opened the device with stereo HRTF; a save
   loaded with sound and no OpenAL Soft warning. At 800x600 windowed (the same day) the three
   descriptions fit, but "Environmental Reverb: KMRP" ran into its left arrow: the value's box
   is the game's BTN_EAX, which reaches under the arrows. The rows' value boxes now end at the
   arrows, and KMRP's text fitting wraps the words onto two lines between them there; at
   3440x1440 they stay on one line. Not checked: how any of it
   sounds (items 1 to 5 and 7).
7. A real 5.1 or 7.1 speaker set, if one is at hand: Auto and Off keep its layout.

Not claimed: the Mac. The Mac port has its own sound code (section 8) and none of this is in it.
