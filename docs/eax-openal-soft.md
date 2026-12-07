# EAX without DSOAL: findings and plan (issue 117)

**Kind:** plan, from research done on 2026-12-07. Steps 1 and 2 are built (sections 7 and 8), on master since 2026-12-07 as an
experimental feature: off by default and no installer ships `soft_oal.dll`. The maintainer heard it working
on 2026-12-07 (section 8). Each claim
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
- The player gets one file, a 32-bit `soft_oal.dll` (about 1.5 MB), in `KMRP\`, loaded by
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

**Not done or not checked.**

- **Heard working, not compared.** The maintainer listened on 2026-12-07 in the same GOG
  test game (dist build of 2912b20, `soft_oal.dll` 1.25.2, `EAX=3`, both keys on, normal
  volumes) on the Dantooine save and reported "eax works". Not done: a side-by-side with
  DSOAL, and other areas than Dantooine (section 6 step 3).
- The Advanced Sound panel's EAX row was not opened; the ini value was set by hand.
- IMA ADPCM files fail to load (logged); none were met in these scenes.
- Obstruction's scale and Miles's own distance falloff are guesses.
- The 2D voices (music, dialogue, interface) stay on Miles, so two sound engines share the
  device. Fine in these runs; not measured for latency.
- Shipping needs `soft_oal.dll` in the installer and its LGPL notice (section 3), and a
  setting for players. The Mac build has none of this.
