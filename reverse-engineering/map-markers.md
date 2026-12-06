# Area map markers: what KMRP writes, byte for byte

> **Documentation standard.** This document follows
> [`docs/documentation-standard.md`](../docs/documentation-standard.md). Read it before editing
> this file, and check the result still meets it — measured claims only, every
> site tabulated, rejected alternatives and corrections kept visible, and
> anything untested labelled as untested.


The icons drawn *on* the area map — map notes, party members and the player
arrow. `map-scaling.md` covers the map surface itself and the coordinate chain
that decides *where* a marker goes; this covers *what is drawn there* and how big
it is.

Everything below was disassembled from the clean executable or read out of gold
and a patcher-produced executable. Where something is untested it says so.

> **Where these bytes are written (note of 2026-10-08, read from the source).**
> Until 2026-09-29 KMRP's installer wrote everything below into `swkotor.exe`.
> It no longer does: the same bytes are applied in memory each time the game
> starts, by the module of `KMRP.kpatch` under KOTOR Patch Manager's runtime
> (`src/controller-native/K1KpmApplier.cpp`, `K1RuntimeEngine.cpp`), from a
> recipe built from source (`src/engine/windows-sites.json`,
> `tools/build_windows_engine.py`, `tools/build_native_engine.py`,
> `tools/build_map_note_table.py`), each write after its original bytes are
> checked. Three things follow for a reader:
>
> - *Addresses from `0x0086D000` up are the patched image's* (the wrappers, the
>   hit test, `.kmn` at `0x00876000`). The appended sections are one block in
>   memory the module allocates, and every reference to it is moved by the
>   difference. In a running game add the block's base less `0x0086D000`; the
>   base is in the `applied:` line of `kmrp-kpm.log`, written while the patch's
>   `debug-logs` option is on. The breakpoint at `0x0086D112` in the last
>   section is such an address.
> - *The fourteen per-resolution values are computed in the game*, for the size
>   it runs at, and written again when the size is changed in the game
>   (`FieldValue`, kinds 10 and 11, with the same cap at `127 / 16`).
>   `ResolutionPatch` makes them for `--apply`.
> - *The map-note switch is the patch's `map-notes` option*, read from
>   `configs\kmrp.ini` (`OptionalFeatures`): the recipe carries the `.kmn` flag
>   cleared, and the module sets it while the option is on. The installer's *Area
>   Map Marker Fixes* setting writes that option; a file offset `0x3E4000` exists
>   only in an `--apply` output.
>
> So this document, byte for byte, describes the image the installer's `--apply`
> writes to a new file, which is still the reference
> ([`docs/kpm-edition.md`](../docs/kpm-edition.md)).

## The build this describes

Clean `swkotor.exe`, 4,042,752 bytes, SHA-256 `761F9466…C49E9886`. Gold v21
(`9ACE4502…`), 4,083,712 bytes — 4,096 longer than gold v20, which is the `.kmn`
section section 7 adds. Everything in sections 1-6 is length-neutral.

Re-read on 2026-09-24 in gold v24 (`9DD81A75…`, 4,087,808 bytes; v22-v24 added
the LAA bit, the movie operands and `.kmv`, none of them here) and in the
executables the installer (`ECA3DE4B…`) writes with `--apply`: the fourteen
sites, the wrappers, the hit test and the `.kmn` header, table and lookup are as
described below. The per-resolution values are in
[`../docs/universal-resolution-math.md`](../docs/universal-resolution-math.md),
*Executable fields*.

Sections 1-4 are in-place immediate rewrites and use `FILE = VA − 0x400000`.
Sections 5 to 7 involve the injected `.kui` and `.kmn` sections, where the
convention is **`FILE = VA − 0x492000`** — mixing the two produces offsets that
land nowhere.

Scope note: this is the whole marker subsystem — how big a marker is drawn
(§1-4), where it is drawn (§5), where it can be clicked (§6), and correcting
where the game thinks it belongs in the first place (§7). The map
*surface* those three sit on is
[`area-map-surface.md`](area-map-surface.md); the per-resolution domain
derivation is [`map-scaling.md`](map-scaling.md).

## 1. Three markers, four draw paths

| marker | texture | verified from |
| --- | --- | --- |
| player arrow | `mm_barrow` | `push 0x0075472C` at `0x0069404C` |
| party member, and unselected notes | `lbl_mapcircle` | `push 0x0075471C` at `0x006940CD` |
| selected map note | `whitetarget` | `push 0x00754710` at `0x006947CD`, `0x006947DE` |

The texture names were read out of the image, not taken from another project's
notes.

**A map note has two draw paths, not one.** This is the thing that makes the
subsystem easy to half-fix:

```asm
006946F4  call 0x00578E00        ; world -> map pixel (KMRP redirects this)
006946F9  test eax, eax
006946FB  je   0x006949C2        ; off the map: draw nothing
00694701  mov  edx, [esp+0x48]   ; this note's index
00694705  cmp  edx, [ebx+0x23C]  ; the selected note's index
0069470B  jne  0x0069475A        ; ---> UNSELECTED path, its own rectangle
0069470D  ...                    ;      SELECTED path, its own rectangle
```

Each side has its own size immediate and its own pair of centring offsets. Scale
only the selected side and every other note on the map stays vanilla-sized —
which is exactly what KMRP shipped in gold v16 and v17 before this was found.

## 2. How a marker rectangle is built

Identical in shape on all four paths. The converted pixel is the marker's
*centre*, so the rectangle's origin is the centre minus half the size:

```asm
; selected note, 0x0069470D onward
0069470D  mov  eax, [esp+0x20]   ; X from the conversion
00694711  mov  ecx, [esp+0x10]   ; Y
00694718  add  eax, -0x0A        ; X - size/2
00694724  add  ecx, -0x0A        ; Y - size/2
0069471F  mov  eax, 0x14         ; size 20
00694727  mov  [esp+0x2C], eax   ; width
0069472B  mov  [esp+0x30], eax   ; height
0069471B  mov  [esp+0x24], eax   ; left
00694736  mov  [esp+0x28], ecx   ; top
```

**The invariant is `offset = −size / 2` on every path.** A size changed without
its offsets moves the icon off the point it marks by half the difference.

## 3. Every byte KMRP writes

Fourteen sites. All are per-resolution (`ResolutionPatch`); gold holds the
3440×1440 values.

**Sizes** — `mov r32, imm32`, so any value fits:

| VA | FILE | vanilla | gold | what |
| --- | --- | --- | --- | --- |
| `0x0069471F` | `0x294720` | 20 | 40 | map note, **selected** |
| `0x00694762` | `0x294763` | 14 | 28 | map note, **unselected** |
| `0x00694A12` | `0x294A13` | 16 | 32 | party marker |
| `0x00694AC3` | `0x294AC4` | 32 | 64 | player arrow |
| `0x0069405A` | `0x29405B` | 32 | 64 | `mm_barrow` control extent |
| `0x006940DB` | `0x2940DC` | 16 | 32 | `lbl_mapcircle` control extent |

**Centring offsets** — `add r32, imm8`, three bytes, range −128..127:

| VA | FILE | vanilla | gold | what |
| --- | --- | --- | --- | --- |
| `0x00694718` | `0x29471A` | −10 | −20 | note X, selected |
| `0x00694724` | `0x294726` | −10 | −20 | note Y, selected |
| `0x00694775` | `0x294777` | −7 | −14 | note X, **unselected** |
| `0x00694778` | `0x29477A` | −7 | −14 | note Y, **unselected** |
| `0x00694A51` | `0x294A53` | −8 | −16 | party X |
| `0x00694A54` | `0x294A56` | −8 | −16 | party Y |
| `0x00694ACE` | `0x294AD0` | −16 | −32 | arrow Y |
| `0x00694AD2` | `0x294AD4` | −16 | −32 | arrow X |

The last two sizes are **control extents**, set once when the marker control is
constructed rather than per frame, and they have no paired offset. The two of
them sit in parallel constructions a few instructions apart — finding one and not
the other is the second way this subsystem gets half-fixed.

## 4. The scale rule

Since 2026-12-06: **`(height // 2) / 256`**, the map's height over the game's 256, so
every marker keeps the game's share of the map's height, at the maintainer's request
("the same map to arrow and points ratio as vanilla"). 1.40625× at 720p, 2.109375× at
1080p, **2.8125× at 1440p**, 4.21875× at 2160p, below 1 under 512 lines (the map is then
smaller than the game's too). Written in `K1EngineFields.h` (`KmrpMapMarkerScale`), with
copies in `testing/reference/ResolutionPatch.cs` (`MarkerScaleForHeight`) and the Mac's
`area_map.cpp` (`MarkerScale`). The map's width is not part of it: the picture is half
the screen's width wide and stays stretched on screens wider than 16:9 (section 8).

| resolution | factor | note sel | note unsel | party | arrow | offsets |
| --- | --- | --- | --- | --- | --- | --- |
| *vanilla* | 1 | 20 | 14 | 16 | 32 | −10 / −7 / −8 / −16 |
| 640×480 | 0.9375 | 19 | 13 | 15 | 30 | −9 / −7 / −8 / −15 |
| 800×600 | 1.171875 | 23 | 16 | 19 | 38 | −12 / −8 / −9 / −19 |
| 1280×720 | 1.40625 | 28 | 20 | 22 | 45 | −14 / −10 / −11 / −22 |
| 1920×1080 | 2.109375 | 42 | 30 | 34 | 68 | −21 / −15 / −17 / −34 |
| 3440×1440 | 2.8125 | 56 | 39 | 45 | 90 | −28 / −20 / −22 / −45 |
| 3840×2160 | 4.21875 | 84 | 59 | 68 | 135 | −42 / −30 / −34 / −68 |
| 7680×4320 | 7.9375 | 159 | 111 | 127 | 254 | clamped from 4064 lines, see below |

Until 2026-12-06 the rule was `max(1, height / 720)`, the same `ScaleForHeight` the
fonts, list rows and message popup use: 2.00× at 1440p (notes 40 and 28, party 32, arrow
64), the game's own sizes at 720p and below. Against the map, which is half the screen's
height tall, that is 0.71 of the game's share at every height above 720.

**A rejected alternative, recorded so it is not retried.** The first attempt
scaled by the marker overlay's own factor, `overlayWidth / 440` = `screenWidth /
1024`, on the reasoning that it preserves vanilla's *fraction of the map* — 4.5%
of map width at every resolution, measured 4.53–4.65% across the range. It is
defensible arithmetic and it **play-tested too large**: 3.36× at 3440×1440 gives
67 px notes and a 107 px arrow. The map is read at a glance, not studied, so the
font rule wins. The proportional rule is not wrong, it is answering a question
nobody asked.

*2026-12-06:* the question was asked. The rule now in force follows the map's height,
not its width: the width is stretched on wide screens, so the width rule gave markers
larger than the game's share of the map's height (3.36× against 2.8125× at 3440×1440).
If the new sizes play too large as well, that is the record to compare with.

## 5. Where a marker goes: the coordinate chain

Size and position are separate problems with separate fixes. The engine converts
a world position into a marker position in three steps:

```asm
006946F4  call 0x00578E00        ; world -> map pixel, map notes      (redirected)
00694A39  call 0x005791B0        ; world -> map pixel, party members  (redirected)
00694AAC  call 0x005791B0        ; world -> map pixel, player arrow   (redirected)
```

All three return an **integer in vanilla's 440x256 space**, because the area's
`MapPt1/2` calibration is baked into that space by the `.are` loader. On an
enlarged map that answer is 3.9x too small.

KMRP redirects those three call sites into two wrappers in `.kui`. Each calls the
untouched vanilla routine and rescales only a successful result:

```asm
call 0x578E00 / 0x5791B0   ; the vanilla routine, unmodified
test eax, eax
je   skip                  ; off the map: leave the values alone
imul eax, [ebx+0x0C]       ; x live overlay width
add  eax, 0xDC             ; +220, half of 440, so it rounds
idiv 0x1B8                 ; / 440
imul eax, [ebx+0x10]       ; x live overlay height
add  eax, 0x80             ; +128, half of 256
idiv 0x100                 ; / 256
```

| VA | FILE | original target | redirected to | purpose |
| --- | --- | --- | --- | --- |
| `0x006946F4` | `0x2946F4` | `0x00578E00` | `0x0086D000` | world objects and map notes |
| `0x00694A39` | `0x294A39` | `0x005791B0` | `0x0086D080` | party markers |
| `0x00694AAC` | `0x294AAC` | `0x005791B0` | `0x0086D080` | player arrow |

**The scale factors are read from the object at run time**, not written per
resolution, which is why one gold binary serves all 49. `[ebx+0x0C]` is the
marker overlay width — **measured live with x64dbg at 1478 under gold v19 and
1720 under gold v20**, not 1720-at-v19 as `map.md`'s field table used to claim.

This costs precision, because the vanilla routine rounds to an integer in 440x256
space *before* the wrapper runs. The resulting lattice is
`overlayWidth / 440` by `overlayHeight / 256`, i.e. 3.9 x 2.8 px at 3440x1440
under gold v20 — constant in proportion at 1/440 of the map's width, so the
worst-case error is 0.11% either way. `map-scaling.md` §6 records why that trade
was taken and what removing it would cost.

## 6. Clicking a marker: the hit test

A marker you can see but cannot click is only half-fixed, and this half broke
twice.

The area map has a custom hit test at `0x00693300`, reached through vtable slot
`0x0075477C`. The engine hands it **window** mouse coordinates while drawing the
map into a canvas that is inset within that window, so the two disagree. KMRP
redirects the slot to a wrapper at `0x0086D100` (FILE `0x3DB100`) that subtracts
the inset and tail-jumps into the original.

| VA | FILE | original | redirected to |
| --- | --- | --- | --- |
| `0x0075477C` | `0x35477C` | `0x00693300` | `0x0086D100` |

Gold v20:

```asm
0086D100  mov  eax, [ecx+0x34]     ; the owning CUIMap
0086D103  test eax, eax
0086D105  je   0x0086D128          ; no map: pass the coordinates through
0086D107  mov  edx, [eax+0x0C]     ; window width, 3440
0086D10A  sar  edx, 1              ; 1720
0086D10C  sar  edx, 1              ; 860   = LBL_Map.left
0086D112  sub  [esp+4], edx        ; mouse x
0086D116  mov  edx, [eax+0x10]     ; window height, 1440
0086D119  sub  edx, [eax+0x1090]   ; - canvas height, 720
0086D11F  sar  edx, 1              ; 360
0086D121  add  edx, 0x0E           ; +14, the renderer's top inset
0086D124  sub  [esp+8], edx        ; mouse y  = 374 = LBL_Map.top
0086D128  jmp  0x00693300
```

**Why X and Y are computed differently.** The inset is `LBL_Map.left` and
`LBL_Map.top`, and those are placed by the **overlay**, not the canvas. Vertically
the overlay and canvas heights are equal (`screenHeight // 2`), so centring on
either gives the same number and the original `(window − canvas) / 2` form is
still correct. Horizontally they differ — the canvas is wider and `LBL_Map` crops
the overhang — so that form is wrong. Since
[`area-map-surface.md`](area-map-surface.md) fixes `overlay = screenWidth // 2`,
the X inset collapses to `(W − W/2) / 2 = W / 4`, two shifts and no field lookup.
It is exact at odd widths too: 1366 -> 683 -> 341, and
`(1366 − 683) / 2 = 341`.

**Correction, gold v20.** Through gold v19 the X half read

```asm
0086D107  mov edx, [eax+0x0C]      ; 3440
0086D10A  sub edx, [eax+0x108C]    ; - CANVAS width 2001
0086D110  sar edx, 1               ; = 719, but LBL_Map.left is 860
```

which assumed the canvas is centred in the window. That held until
`area-map-surface.md`'s Option D set `centringX = screenWidth`, putting the canvas
origin at `LBL_Map.left` instead. **Measured live:** a click at screen
(1445, 913) reached the wrapper as (1651, 766) and left as (932, 392) — an inset
of 719, against the 860 required. Clicks landed **141 px** to the right of the
pointer, exactly `(canvas − overlay) / 2 = (2001 − 1720) / 2`. Eleven bytes were
replaced by eleven (`tools/build_hit_test_center_fix.py`), so the wrapper did not
move and the vtable slot was not touched. **Re-measured after the fix: `edx` =
860.**

Note that `[eax+0x0C]` on *this* object is the **window** width, not the overlay —
a different field from the `[ebx+0x0C]` of §5, which is the overlay on the icon
container. An earlier version of this document's sibling described `+0x0C` as one
thing in both places; they are different objects.

## 7. Correcting where a note *should* be: the 250-entry table

Sections 5 and 6 put a marker where the game says it goes. This one is about the
game saying the wrong thing.

BioWare shipped **250 map notes whose stored world position does not match their
subject**, so the marker sits beside the door, terminal or container it points
at. It is a 2003 content bug, present in every unmodded install, and nothing to
do with resolution — it is equally wrong at 640x480.

**The corrections are not ours.** They were measured by hand by **Derslok** for
*K1 Area Map Fixes*, GPL-3.0, and are used with his permission. KMRP takes the
data and nothing else: no code, and none of his scaling work, which would fight
[`area-map-surface.md`](area-map-surface.md)'s. See
[`../THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md).

### 7.1 The table

`note_table.bin`, 250 entries of 16 bytes, SHA-256
`880a325d982d74df496b02782faefdd3ae3802efbba030b9fbccc967cc0ccaa5`. Each entry
is four little-endian floats:

| offset | meaning |
| --- | --- |
| `+0x00` | the note's shipped world X — the lookup key |
| `+0x04` | the note's shipped world Y — the lookup key |
| `+0x08` | the corrected X |
| `+0x0C` | the corrected Y |

Keyed on world position rather than module or index, which is what lets it
survive mods that edit module files. Derslok verified it against KOTOR 1
Community Patch 1.10.0; that check is his, recorded in his `TECHNICAL.txt`, and
**we have not repeated it**.

### 7.2 Where it lives

A new `.kmn` section, because his own patcher reserves VA `0x0086D000` for the
table and **that is exactly where KMRP's `.kui` already is** — the one real
collision between the two projects.

| VA | FILE | size | contents |
| --- | --- | --- | --- |
| `0x00876000` | `0x003E4000` | 4 | enable flag; non-zero applies the corrections |
| `0x00876004` | `0x003E4004` | 4 | entry count, so code and documentation cannot drift |
| `0x00876008` | `0x003E4008` | 8 | `KMRPNOTE` |
| `0x00876010` | `0x003E4010` | 4000 | the table |
| `0x00876FB0` | `0x003E4FB0` | 78 | the lookup |

`FILE = VA − 0x492000` for `.kmn`, as for every appended section.

### 7.3 Why there is no new hook

Derslok's patcher hooks `0x006946EF` and assembles a match routine into a code
cave at `0x0073C1D0`. KMRP does not need to: it already redirects the **very next
instruction**. The world position is built as a three-float vector on the stack
immediately before the call §5 already owns:

```asm
006946DF  sub  esp, 0xC          ; room for the vector
006946E2  mov  edx, esp
006946E4  mov  [edx], ecx        ; X, from [esi]
006946E9  mov  [edx+4], ecx      ; Y, from [esi+4]
006946EF  mov  [edx+8], ecx      ; Z          <- where his patcher hooks
006946F2  mov  ecx, eax          ; this
006946F4  call 0x00578E00        <- where KMRP already hooks (see section 5)
```

By the time the wrapper at `0x0086D000` runs, that vector is its own first two
arguments, `[ebp+8]` and `[ebp+0x0C]`; the wrapper's `ret 0x14` confirms the five
dwords. So the substitution happens inside code KMRP already owns.

**Consequences worth stating:** no vanilla byte outside the wrapper changes, his
code cave at `0x0073C1D0` is never written, and there is no second hook. Both
were verified against gold: KMRP changes 0 of the 218 bytes of that cave and 0 of
the 5 bytes at `0x006946EF`.

The wrapper gains nine bytes and stays inside its 128-byte slot:

```asm
0086D000  push ebp
0086D001  mov  ebp, esp
0086D003  push esi
0086D004  lea  eax, [ebp+8]      ; &vector          <- added
0086D007  push eax               ;                  <- added
0086D008  call 0x00876FB0        ; the lookup       <- added
0086D00D  push [ebp+0x18]        ; ... unchanged from here on
```

### 7.4 The lookup

```asm
00876FB0  push ebp / mov ebp,esp / push ebx / push esi / push edi / push ecx
00876FB7  mov  esi, [ebp+8]          ; &vector
00876FBA  cmp  dword ptr [0x876000], 0
00876FC1  je   0x876FF6              ; disabled: return untouched
00876FC7  mov  edi, 0x876010         ; the table
00876FCC  mov  ecx, 0xFA             ; 250
00876FD1  mov  eax, [esi]            ; key X
00876FD3  mov  ebx, [esi+4]          ; key Y
00876FD6  cmp  eax, [edi]            ; scan:
00876FD8  jne  0x876FEC
00876FDA  cmp  ebx, [edi+4]
00876FDD  jne  0x876FEC
00876FDF  mov  edx, [edi+8]  / mov [esi], edx        ; corrected X
00876FE4  mov  edx, [edi+0xC] / mov [esi+4], edx     ; corrected Y
00876FEA  jmp  0x876FF6
00876FEC  add  edi, 0x10             ; advance:
00876FEF  dec  ecx
00876FF0  jne  0x876FD6
00876FF6  pop ecx / pop edi / pop esi / pop ebx / pop ebp / ret 4
```

**`ecx` is preserved deliberately.** The call site loads it with the `this`
pointer at `0x006946F2` and the vanilla routine still needs it; clobbering it is
the obvious way to break this. `ebx`, `esi` and `edi` are saved because the
wrapper's own body uses them. Only `eax` and `edx` are lost, and the wrapper
reloads both.

**Matching is bitwise**, on the two key floats as dwords. The value compared was
loaded from the same module field the table was measured from, so equality is
exact; an epsilon would only add the risk of matching a neighbouring note. A note
that is not in the table is left exactly as it was, so this is inert for
everything it does not correct.

**Cost:** up to 250 iterations of a 6-instruction loop per note per draw. Notes
are drawn a handful at a time on a screen the player has explicitly opened.

### 7.5 The toggle

Gold always carries the table and the lookup. The **flag** decides whether the
lookup does anything, and `ResolutionPatch` clears it when the user turns *Area
Map Marker Fixes* off under Advanced Settings. Turning it off leaves the data
present and inert rather than absent, so the two builds differ by one byte and
nothing else has to move.

Verified by patching the same clean source twice:

```
markerFixes on    flag=1   table sha256 880a325d982d74df   len 4083712
markerFixes off   flag=0   table sha256 880a325d982d74df   len 4083712
bytes differing between the two executables: 1, at FILE 0x3E4000
```

### 7.6 A correction, and what caught it

The first build had the loop-back displacement as `-34` where it should be `-32`,
which sent `jne` two bytes **into** `mov ebx, [esi+4]` — a jump into the middle of
an instruction, which would have executed garbage the moment a note was drawn.

It never ran. `tools/build_map_note_table.py` disassembles the routine it just
assembled and prints it, and the target read `0x876FD4` where the scan block
starts at `0x876FD6`. Hand-assembled displacements are worth this check every
time: the wrong one is not obviously wrong to read.

### 7.7 Play-test status

**Confirmed working in play**, by the author, on 2026-09-04, at 3440x1440 on the
shipped v2.10.0 build. Map notes appear on their subjects. This replaces an
earlier note in this document saying nothing here had been confirmed in play;
that was accurate when written and is superseded.

What that does and does not establish:

| | |
| --- | --- |
| the mechanism works end to end | **yes** — the flag, table, lookup and wrapper splice do what §7.1–7.5 describe, in a running game |
| all 250 corrections are individually right | **not established** — a play-test sees the notes encountered, not the whole table |
| the corrections were re-derived by us | **no** — they are Derslok's hand measurements, taken on trust |
| tested at other resolutions | **no** — the lookup is resolution-independent by construction (it substitutes world coordinates before any scaling), so this is expected to hold, but it has not been checked |

The bytes were already verified independently of play: section, flag, table hash,
wrapper splice and the assembled routine, all in §7.1–7.5.

## 8. Two limits, both measured

**The imm8 ceiling.** Sizes are `imm32` and unbounded, but every centring offset
is `add r32, imm8`. The largest is the arrow's `size/2`, so the factor is clamped
at `127 / 16 = 7.9375`, i.e. heights above ~5715 px. Of the 49 shipped
resolutions that is **15360×8640 alone**, which gets markers about two thirds of
the ideal size, still correctly centred. Lifting it means widening those three
`add`s into `imm32` in a stub — the same shape as the stack-count label fix in
gold v10 — which is not worth a section for one resolution nobody has.

**Half-pixel asymmetry.** When a scaled size is odd, `−size/2` is not an integer,
so the rectangle sits half a pixel off centre. Unavoidable with integer
rectangles, and it disappears again at even sizes.

**Measured in game, 2026-12-06** (the KPM edition's test game, the Ebon Hawk, the Map
screen, pixels counted in screenshots):

| | 3440x1440 (21:9) | 1280x720 (16:9) |
| --- | --- | --- |
| the map's drawn height, over the screen's height | 0.469 | 0.469 |
| the map's drawn width, over the screen's height | 0.640 | 0.476 |
| the selected note's ring (yellow pixels) | 34 px | 18 px |
| the ring over the map's height | 0.050 | 0.053 |

So the markers keep their share of the map's height at both sizes (the 1 px is the
ring's rounding). **The map's picture does not keep its shape:** its width follows the
screen's width and its height the screen's height (the canvas `round(W//2 x 512/440)` by
`H//2`, [`area-map-surface.md`](area-map-surface.md) section 2), so its width over its
height is the screen's aspect ratio. The ratio of the two widths above is 1.343, the
ratio of the two screens' aspects (2.389 over 1.778). The map's own picture is 440 by 256
(1.72), so on a 21:9 screen it is drawn about 1.39 times as wide as its shape, on 16:9
1.03 times, and on 4:3 0.78 times. The markers stay square. The map's shape was kept
so by the maintainer on 2026-12-06 ("no one complained"); the markers were then moved to
the game's share of the map's height (section 4), 0.0703 for the selected note (20 of 256)
where the table above has 0.050.

## 9. What is deliberately not changed

* **The textures themselves.** `mm_barrow`, `lbl_mapcircle` and `whitetarget` are
  drawn stretched into the scaled rectangle. The engine draws GUI textures one
  texel per pixel *for GUI controls*, but these go through the map's own draw and
  scale cleanly, so no texture regeneration is needed. Confirmed in play at
  3440×1440.
* **`0x00694A39` / `0x00694AAC`** — the party and arrow coordinate calls. Those
  are redirected to KMRP's `.kui` wrapper for *position*; this document is only
  about size.
* **The note icon's 20×20 aspect.** All four rectangles are square in vanilla and
  stay square.

## 10. Verifying by hand

```powershell
& (& .\tools\kmrp_version.ps1 -WindowsInstaller) --apply `
    .\build-inputs\swkotornopatch.exe .\out.exe 1920x1080
```

Then read the fourteen FILE offsets above. The check that catches the mistakes
this subsystem invites is not "did the size change" but:

1. every size equals `round(vanilla × (height // 2) / 256)`, clamped at 7.9375;
2. **every offset equals `−size/2`** for its own marker;
3. both note paths moved, not just the selected one;
4. both control extents moved, not just `mm_barrow`'s.

Measured in play at 3440×1440: the unselected note marker went from **17×15 px**
on screen to **24×24**, and the selected from 34×34 in a 40 px rect — the ring
art does not reach its rectangle's edges, so on-screen is always smaller than the
rect.

**Untested:** every resolution other than 3440×1440 has been verified by reading
the bytes back, not by looking at the game.

Check the hit-test inset, which is the one number that silently breaks when the
map surface moves:

```
x64dbg: bp 0x0086D112, open the area map, click anywhere on it, read edx
```

At 3440x1440 under gold v20 it must be **860** (`= LBL_Map.left = screenWidth/4`).
719 means the wrapper is still centring on the canvas and clicks are 141 px right
of the pointer. Attaching steals focus, so click once to give it back to the game
before the click you want to measure.

Check the map-note table survived the build, and that the toggle is the only
difference between an enabled and a disabled install:

```bash
python -c "import struct,hashlib; d=open('swkotor.exe','rb').read(); print(struct.unpack_from('<I',d,0x003E4000)[0], hashlib.sha256(d[0x003E4010:0x003E4010+4000]).hexdigest())"
```

The flag is 1 when *Area Map Marker Fixes* is on and 0 when it is off; the table
hash is `880a325d982d74df496b02782faefdd3ae3802efbba030b9fbccc967cc0ccaa5` either
way. Patch the same clean source twice with the setting flipped and the two
executables must differ by exactly one byte, at `0x3E4000`.

`tools/build_map_note_table.py` disassembles the lookup it assembles and prints
it; read that output rather than trusting the displacements.
