# KMRP Reverb, room by room: statistics

Made by `tools/reverb_room_stats.py` on 2026-12-07; do not edit by hand, run it
again. It reads the game's own areas (every module's `.are` and `.git` in `modules`, its layout
from `chitin.key`, never `Override`) and the reverb map, so it covers every room of the game,
with the preset type its area gives it and the placeables its area file puts in it (a save
game's can differ: in `m08aa_10a` the play log counted 32 placeables absorbing 9.9 m2, the
area file 30 absorbing nothing, 28 of them invisible markers); creatures are left out, as
they move (each person absorbs 0.5 m2 more in the game). Each indoor room KMRP
Reverb changes is rendered through OpenAL Soft 1.25.2 offline as KMRP Reverb sends it, and
each indoor preset as the game sends it (`tools/measure_reverb_rows.cpp --room`: the module's own
`K1ReverbRow.h`), a click 4 m away, where the game's 3D sounds are still at full volume.

What each figure is:

- **Decay**: the reverb's decay time measured on the render, in seconds, in the mids (500 Hz
  to 1 kHz, where EAX sets it; T20 of the Schroeder curve, through a Butterworth band-pass);
  **EDT** the early decay time, how long the first 10 dB take, times 6, which is closer to how
  long a room sounds while sounds keep coming. The highs die sooner, by each row's HF ratio;
  the lows as the mids (every row's LF ratio is 1).
- **Level**: the reverb's energy against the direct sound, dB, at the game's own send (0.6,
  -4.4 dB), over every frequency of the click alike, so a row that cuts the highs reads
  quieter here than it sounds on the game's sounds, which have little of them; **mids** the
  same from 500 Hz to 1 kHz, **lows** below 250 Hz, where a room's hum is; **early** every
  frequency in the 10 to 210 ms after the sound, which is heard as part of the sound (KMRP aims
  to keep it 6 dB under the sound).
- Ranges are the median, then the 10th to the 90th percentile of the rooms.

Code measured: `K1ReverbRow.h` 882efa144fec, map 231f63f524dd.

## The rooms

106 areas, 1207 rooms. KMRP Reverb works out
617 of them; the others keep the game's own reverb, as Standard does:

| Kept as the game sends it | Rooms |
| --- | ---: |
| an outdoor preset, or none (the game plays the room dry) | 414 |
| a ceiling over less than a quarter of the floor | 90 |
| its files give nothing to measure (no walkable floor) | 86 |

Placeables counted in the rooms KMRP works out: 1737.

## By preset type

Standard is the game's one row for every room of the type; KMRP is each room's own.

| Type | Rooms | Decay, Standard | Decay, KMRP | EDT, Standard | EDT, KMRP |
| --- | ---: | ---: | ---: | ---: | ---: |
| Padded cell | 1 | 0.16 | 1.34 | 0.24 | 1.20 |
| Room | 151 | 0.40 | 1.26 (0.74 to 2.75) | 0.31 | 1.02 (0.49 to 2.51) |
| Living room | 72 | 0.28 | 0.29 (0.27 to 0.77) | 0.39 | 0.51 (0.42 to 0.69) |
| Stone room | 19 | 2.33 | 2.39 (1.71 to 4.47) | 1.88 | 1.93 (1.30 to 4.06) |
| Auditorium | 9 | 4.33 | 2.84 (1.61 to 6.12) | 3.66 | 2.31 (1.09 to 5.51) |
| Concert hall | 1 | 3.94 | 1.61 | 3.75 | 1.28 |
| Cave | 14 | 2.92 | 2.08 (0.60 to 3.50) | 1.82 | 1.22 (0.47 to 2.46) |
| Hangar | 6 | 9.87 | 0.49 (0.32 to 6.49) | 9.67 | 0.48 (0.44 to 6.21) |
| Carpeted hallway | 35 | 0.21 | 0.27 (0.26 to 0.50) | 0.53 | 0.52 (0.44 to 0.60) |
| Hallway | 219 | 1.50 | 1.24 (0.72 to 2.59) | 1.30 | 1.00 (0.54 to 2.33) |
| Stone corridor | 59 | 2.73 | 2.11 (1.23 to 3.28) | 2.52 | 1.82 (0.98 to 3.05) |
| Sewer pipe | 31 | 2.70 | 0.46 (0.22 to 1.64) | 2.50 | 0.51 (0.44 to 1.24) |

| Type | Level, Standard | Level, KMRP | Mids, Standard | Mids, KMRP |
| --- | ---: | ---: | ---: | ---: |
| Padded cell | -32.5 | -21.9 | -37.3 | -15.8 |
| Room | -19.4 | -8.7 (-9.1 to -7.9) | -13.5 | -2.7 (-3.2 to -1.6) |
| Living room | -43.3 | -26.3 (-26.7 to -24.7) | -48.0 | -18.1 (-18.8 to -16.6) |
| Stone room | -16.9 | -6.9 (-8.1 to -5.9) | -12.0 | -1.8 (-3.3 to -0.7) |
| Auditorium | -21.3 | -9.4 (-13.8 to -7.5) | -14.6 | -3.2 (-6.8 to -1.0) |
| Concert hall | -20.3 | -11.4 | -13.6 | -4.8 |
| Cave | -15.6 | -5.3 (-7.1 to -4.8) | -15.2 | -5.0 (-6.6 to -4.5) |
| Hangar | -18.4 | -13.5 (-17.0 to -13.2) | -9.0 | -4.8 (-7.5 to -4.3) |
| Carpeted hallway | -44.4 | -16.8 (-17.0 to -15.6) | -34.7 | -3.4 (-3.8 to -2.3) |
| Hallway | -14.2 | -8.0 (-8.3 to -7.0) | -8.8 | -3.2 (-3.9 to -1.6) |
| Stone corridor | -14.4 | -6.5 (-7.4 to -5.7) | -10.0 | -2.2 (-3.5 to -0.9) |
| Sewer pipe | -10.2 | -12.4 (-12.8 to -11.3) | -0.4 | -3.5 (-4.1 to -1.9) |

| Type | Lows, Standard | Lows, KMRP | Early, Standard | Early, KMRP |
| --- | ---: | ---: | ---: | ---: |
| Padded cell | -12.9 | -4.1 | -33.1 | -23.0 |
| Room | -12.9 | -6.0 (-6.5 to -4.9) | -20.0 | -8.9 (-10.1 to -8.6) |
| Living room | -23.7 | -9.6 (-10.3 to -8.0) | -44.0 | -26.6 (-27.2 to -25.0) |
| Stone room | -12.0 | -4.1 (-6.1 to -3.1) | -17.4 | -7.4 (-8.7 to -6.8) |
| Auditorium | -14.6 | -6.2 (-9.7 to -3.9) | -22.4 | -9.9 (-15.5 to -8.5) |
| Concert hall | -13.1 | -7.9 | -22.0 | -11.8 |
| Cave | -15.1 | -6.3 (-8.0 to -5.4) | -16.0 | -5.8 (-7.5 to -5.3) |
| Hangar | -8.7 | -8.5 (-11.3 to -8.0) | -21.9 | -13.6 (-20.0 to -13.5) |
| Carpeted hallway | -27.8 | -9.1 (-9.3 to -7.8) | -45.2 | -16.9 (-17.3 to -15.6) |
| Hallway | -9.0 | -5.7 (-6.3 to -4.0) | -14.5 | -8.1 (-8.4 to -7.7) |
| Stone corridor | -9.6 | -4.7 (-6.0 to -3.4) | -15.3 | -7.0 (-7.4 to -6.7) |
| Sewer pipe | -0.5 | -7.2 (-7.7 to -5.6) | -11.0 | -12.5 (-13.0 to -11.4) |

| All rooms KMRP works out | Standard | KMRP | KMRP against Standard, room by room |
| --- | ---: | ---: | ---: |
| Decay, s | 1.50 (0.28 to 2.73) | 1.20 (0.28 to 2.76) | 1.03x (0.46x to 3.70x) |
| EDT, s | 1.30 (0.31 to 2.52) | 0.95 (0.48 to 2.48) | 1.04x (0.39x to 3.72x) |
| Level, dB | -14.4 (-43.3 to -14.2) | -8.3 (-25.0 to -6.6) | +8.4 (+5.9 to +17.3) |
| Mids, dB | -10.0 (-48.0 to -8.8) | -3.1 (-17.0 to -1.5) | +8.6 (+4.9 to +30.1) |
| Lows, dB | -9.6 (-23.7 to -9.0) | -6.0 (-9.3 to -4.1) | +5.7 (+2.7 to +14.5) |
| Early, dB | -15.3 (-44.0 to -14.5) | -8.5 (-25.2 to -7.1) | +8.4 (+6.1 to +17.6) |

## Checks

**The decay heard against the decay sent**, in the mids: the game's row as it is, and KMRP's
room by room against the decay `FromRoom` works out. Where a row keeps very few highs (its
decay HF ratio, at 5 kHz), OpenAL Soft rings the mids shorter than the decay sent too, and the
more so the shorter the decay.

| Type | HF ratio | Standard | KMRP |
| --- | ---: | ---: | ---: |
| Padded cell | 0.10 | 0.93x | 0.58x |
| Room | 0.83 | 1.01x | 1.02x (1.01x to 1.04x) |
| Living room | 0.10 | 0.56x | 0.34x (0.25x to 0.60x) |
| Stone room | 0.64 | 1.01x | 1.01x (1.00x to 1.01x) |
| Auditorium | 0.59 | 1.00x | 1.01x (0.99x to 1.01x) |
| Concert hall | 0.70 | 1.00x | 1.01x |
| Cave | 1.30 | 1.00x | 1.00x (0.90x to 1.00x) |
| Hangar | 0.23 | 0.98x | 0.66x (0.57x to 0.99x) |
| Carpeted hallway | 0.10 | 0.69x | 0.32x (0.26x to 0.53x) |
| Hallway | 0.59 | 1.01x | 1.02x (1.01x to 1.04x) |
| Stone corridor | 0.79 | 1.01x | 1.01x (1.01x to 1.02x) |
| Sewer pipe | 0.14 | 0.96x | 0.44x (0.30x to 0.78x) |

**The reverb right after a sound.** KMRP lowers 548 of the 617 rooms' reverb to keep its
10 to 210 ms under the sound by 6 dB (`kAfterSoundMost`, worked out from the decay). Measured on
the click, 9 rooms land above -6 dB, at most -4.9 dB (`m34aa_07c`, `m34aa_07b`, `m34aa_01b`, `m14ae_02a`, `m34aa_02a`, ...): the level is made up by `kRowEnergy`, measured on another test sound.

## By size

Floor area of the room, and its height (the median of each group).

| Floor | Rooms | Height, m | Absorbs, m2 | Decay, KMRP | Level, KMRP | Level against Standard |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 to 30 m2 | 18 | 3.8 | 24 | 0.62 (0.28 to 0.70) | -8.8 (-17.2 to -8.4) | +10.4 (+5.8 to +27.2) |
| 30 to 60 m2 | 46 | 3.7 | 42 | 0.68 (0.28 to 0.91) | -8.6 (-26.0 to -8.0) | +6.2 (+5.4 to +16.7) |
| 60 to 120 m2 | 157 | 4.5 | 66 | 1.00 (0.27 to 2.08) | -8.3 (-26.1 to -6.5) | +7.8 (+5.9 to +16.8) |
| 120 to 250 m2 | 273 | 4.5 | 92 | 1.21 (0.28 to 2.75) | -8.4 (-25.5 to -6.6) | +10.5 (+6.0 to +20.3) |
| 250 to 500 m2 | 76 | 4.8 | 145 | 1.45 (0.81 to 2.89) | -7.9 (-11.7 to -6.4) | +8.5 (+6.3 to +12.4) |
| over 500 m2 | 47 | 7.7 | 386 | 2.84 (1.23 to 7.59) | -8.8 (-14.9 to -6.0) | +7.9 (+3.4 to +10.6) |

## By place

| Place | Rooms | KMRP works out | Decay, Standard | Decay, KMRP | Level against Standard |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dantooine | 78 | 38 | 1.50 (0.28 to 1.50) | 0.96 (0.28 to 1.83) | +6.8 (+6.0 to +16.7) |
| Ebon Hawk | 18 | 0 | | | |
| Endar Spire | 20 | 9 | 0.40 (0.40 to 0.40) | 0.98 (0.90 to 1.07) | +10.6 (+10.5 to +10.6) |
| Kashyyyk | 66 | 4 | 0.28 (0.28 to 0.37) | 0.75 (0.53 to 1.06) | +16.6 (+11.9 to +18.8) |
| Korriban | 99 | 79 | 2.73 (2.33 to 2.92) | 2.31 (1.45 to 3.71) | +8.5 (+7.7 to +10.8) |
| Leviathan | 97 | 94 | 1.50 (0.28 to 1.50) | 1.09 (0.28 to 1.48) | +6.3 (+6.0 to +16.9) |
| Manaan | 186 | 109 | 1.50 (0.21 to 1.50) | 1.34 (0.38 to 2.53) | +7.4 (+5.9 to +28.0) |
| Star Forge | 56 | 33 | 0.40 (0.40 to 1.50) | 2.75 (1.38 to 3.41) | +8.0 (+6.3 to +12.3) |
| Taris | 308 | 206 | 1.50 (0.28 to 2.70) | 0.98 (0.26 to 2.18) | +10.4 (-1.8 to +17.7) |
| Tatooine | 92 | 10 | 0.28 (0.28 to 0.29) | 0.27 (0.26 to 0.65) | +16.3 (+15.6 to +18.0) |
| Unknown World | 118 | 11 | 2.73 (2.73 to 2.73) | 1.15 (0.89 to 1.38) | +6.9 (+6.2 to +7.3) |
| Yavin Station | 2 | 0 | | | |
| other | 67 | 24 | 0.40 (0.40 to 9.87) | 0.68 (0.46 to 1.67) | +10.4 (+5.1 to +10.8) |

## Rooms played

The rooms of the maintainer's play log of 2026-12-07; each pair is Standard / KMRP.

| Room | Type | Floor, m2 | Height, m | Placeables | Absorbs, m2 | Decay, s | Level, dB | Lows, dB | Early, dB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m13aa_03a` | Room | 382 | 12.0 | 5 | 161 | 0.40 / 4.17 | -19.4 / -6.6 | -12.9 / -3.1 | -20.0 / -8.4 |
| `m13aa_04a` | Room | 794 | 9.4 | 1 | 277 | 0.40 / 3.83 | -19.4 / -8.9 | -12.9 / -5.5 | -20.0 / -10.5 |
| `m02af_01a` | Living room | 217 | 10.9 | 4 | 107 | 0.28 / 2.07 | -43.3 / -22.8 | -23.7 / -5.9 | -44.0 / -23.8 |
| `m08aa_10a` | Auditorium | 2192 | 12.8 | 30 | 767 | 4.33 / 5.81 | -21.3 / -13.4 | -14.6 / -9.2 | -22.4 / -15.0 |
| `m08aa_09b` | Hallway | 142 | 5.2 | 0 | 83 | 1.50 / 1.31 | -14.2 / -7.9 | -9.0 / -5.5 | -14.5 / -8.0 |

## The five rooms of longest decay, KMRP

| Room | Type | Floor, m2 | Height, m | Placeables | Absorbs, m2 | Decay, s | Level, dB | Lows, dB | Early, dB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m40ac_42a` | Hallway | 3600 | 30.0 | 1 | 1007 | 1.50 / 15.32 | -14.2 / -13.8 | -9.0 / -8.2 | -14.5 / -20.7 |
| `m45aa_02a` | Room | 1543 | 38.6 | 10 | 656 | 0.40 / 14.09 | -19.4 / -11.9 | -12.9 / -6.6 | -20.0 / -18.9 |
| `m39aa_07` | Stone room | 828 | 22.1 | 4 | 294 | 2.33 / 8.64 | -16.9 / -8.0 | -12.0 / -4.0 | -17.4 / -9.9 |
| `m45aa_04a` | Hangar | 799 | 77.5 | 5 | 1153 | 9.87 / 8.03 | -18.4 / -17.1 | -8.7 / -11.3 | -21.9 / -20.8 |
| `m45ac_07a` | Hallway | 3157 | 17.5 | 58 | 1059 | 1.50 / 7.95 | -14.2 / -14.2 | -9.0 / -9.7 | -14.5 / -17.3 |

## The five rooms of shortest decay, KMRP

| Room | Type | Floor, m2 | Height, m | Placeables | Absorbs, m2 | Decay, s | Level, dB | Lows, dB | Early, dB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m05ab_11c` | Sewer pipe | 103 | 4.0 | 0 | 105 | 2.70 / 0.21 | -10.2 / -12.6 | -0.5 / -7.7 | -11.0 / -13.0 |
| `m05aa_06b` | Sewer pipe | 55 | 3.8 | 0 | 61 | 2.70 / 0.22 | -10.2 / -12.7 | -0.5 / -7.8 | -11.0 / -13.1 |
| `m05aa_09b` | Sewer pipe | 92 | 4.1 | 1 | 89 | 2.70 / 0.22 | -10.2 / -12.9 | -0.5 / -7.5 | -11.0 / -13.0 |
| `m05ab_14b` | Sewer pipe | 104 | 4.0 | 0 | 91 | 2.70 / 0.22 | -10.2 / -12.7 | -0.5 / -7.6 | -11.0 / -13.0 |
| `m05ab_12a` | Sewer pipe | 77 | 4.0 | 3 | 69 | 2.70 / 0.23 | -10.2 / -12.7 | -0.5 / -7.7 | -11.0 / -13.0 |

## The five rooms of loudest reverb, KMRP

| Room | Type | Floor, m2 | Height, m | Placeables | Absorbs, m2 | Decay, s | Level, dB | Lows, dB | Early, dB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m34aa_01b` | Cave | 118 | 3.7 | 0 | 168 | 2.92 / 0.35 | -15.6 / -4.8 | -15.1 / -6.3 | -16.0 / -5.4 |
| `m34aa_07b` | Cave | 366 | 4.2 | 0 | 292 | 2.92 / 0.75 | -15.6 / -4.8 | -15.1 / -6.2 | -16.0 / -5.3 |
| `m34aa_07c` | Cave | 201 | 4.7 | 0 | 173 | 2.92 / 0.78 | -15.6 / -4.8 | -15.1 / -6.1 | -16.0 / -4.9 |
| `m34aa_03a` | Cave | 723 | 10.7 | 7 | 307 | 2.92 / 3.67 | -15.6 / -5.0 | -15.1 / -5.3 | -16.0 / -5.6 |
| `m35aa_22` | Stone room | 378 | 10.3 | 11 | 120 | 2.33 / 4.76 | -16.9 / -5.0 | -12.0 / -2.0 | -17.4 / -6.2 |

## The five rooms of quietest reverb, KMRP

| Room | Type | Floor, m2 | Height, m | Placeables | Absorbs, m2 | Decay, s | Level, dB | Lows, dB | Early, dB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `m23ad_01a` | Living room | 526 | 14.4 | 4 | 560 | 0.28 / 0.48 | -43.3 / -28.4 | -23.7 / -11.7 | -44.0 / -28.6 |
| `m20aa_00g` | Living room | 87 | 3.4 | 1 | 109 | 0.28 / 0.26 | -43.3 / -27.2 | -23.7 / -10.5 | -44.0 / -27.6 |
| `m20aa_00e` | Living room | 130 | 3.4 | 0 | 135 | 0.28 / 0.27 | -43.3 / -27.0 | -23.7 / -10.3 | -44.0 / -27.0 |
| `m20aa_00i` | Living room | 106 | 3.6 | 0 | 144 | 0.28 / 0.27 | -43.3 / -27.0 | -23.7 / -10.4 | -44.0 / -27.0 |
| `m20aa_00f` | Living room | 141 | 3.5 | 4 | 182 | 0.28 / 0.27 | -43.3 / -27.0 | -23.7 / -10.4 | -44.0 / -27.0 |

## Against the baseline

This run is the baseline (`testing/benchmarks/reverb-room-stats-baseline.json`): a later run shows here what a change to KMRP Reverb moved, room by room.

Every room's figures: `build/reverb-room-stats/rooms.csv` (made with this page).
