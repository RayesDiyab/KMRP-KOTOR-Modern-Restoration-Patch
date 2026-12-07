# Translated executables and the female talk table (issue 129)

> Held to [the documentation standard](documentation-standard.md). **Reference**: what
> KMRP does now. The investigation that led here is issue 129's thread; no lab record.

Two translations, the Polish one and Allard's Russian one, ship a second talk table,
`dialogf.tlk`, with the lines that change with the player's sex ("Spadłeś" / "Spadłaś").
To use it they also replace `swkotor.exe` with a European build of the game. KMRP and
KOTOR Patch Manager cannot patch that build. Since 1.6.1 KMRP gives the supported
executables the European build's talk table rule itself, so a translation's tables work
on the original `swkotor.exe`. The installer recognises the two translated executables,
refuses them with a message that names the translation, and keeps a copy.

## The builds

| build | file | SHA-256 | length | KMRP |
| --- | --- | --- | --- | --- |
| 514077, CD 1.03 (editable) | `build-inputs/swkotornopatch.exe` | `761F9466F456A83909036BAEBB5C43167D722387BE66E54617BA20A8C49E9886` | 4,042,752 | supported |
| 514077, GOG | GOG's `swkotor.exe` | `9C10E0450A6EECA417E036E3CDE7474FED1F0A92AAB018446D156944DEA91435` | 4,042,752 | supported |
| 514077, Steam | Steam's `swkotor.exe` | `34E6D971C034222A417995D8E1E8FDD9F8781795C9C289BD86C499A439F34C88` | 4,395,008 | supported |
| 514081, Polish translation | its `swkotor.exe` | `F96AC62BEE256DAC66B3F7DA3ED62DA4005B4710868E33FD0DB51164015D8137` | 4,042,752 | recognised, refused |
| the same, 4 GB flag set | | `BEAB02769EBD83FAAE4BC8105D545FE736163808D937FAB7B45774080CF11ED3` | 4,042,752 | recognised, refused |
| 514081, Allard's Russian translation | its `swkotor.exe` | `7B961A140667336D22B06686CBDCBE2DDDF8A0EA13C20A27B63BDC57A75D7628` | 4,042,752 | recognised, refused |
| the same, 4 GB flag set | | `ECF6FA433068E361674A26091C7AE1CD686AC6FEB15BCE2892C20E015AD13E76` | 4,042,752 | recognised, refused |

The two 4 GB hashes were computed, not observed: the file with
`IMAGE_FILE_LARGE_ADDRESS_AWARE` (0x0020) set in the header's Characteristics, at FILE
0x926 in both translated files as in the 514077 ones (0x010F unmodified). The same method
reproduces the known CD 1.03 4 GB hash, `CA9D22EA...`, from `swkotornopatch.exe`.

**The two translated files differ in 16 bytes only**, measured by a byte compare: FILE
0x359CEC (VA 0x00759CEC, `.rdata`), the label "Points Remaining" in the Polish file and
" Осталось очков " (Windows-1251) in Allard's. Against 514077 they differ in 3,942
ranges (3,606,727 bytes): a different compile, its code moved by a varying amount, so no
514077 address carries over to them.

**Address convention.** Every address here is a VA. In `.text` of both builds,
`FILE = VA - 0x400000`; KMRP's hooks are applied in memory by KOTOR Patch Manager, so no
file offset of KMRP's is written.

## What 514077 already has, and what it lacks

Read from the disassembly of `swkotornopatch.exe`, and checked against the game running
with the Polish tables (below).

- The talk table opens `dialogf.tlk` beside `dialog.tlk` (the name with "F" added). With
  no such file the female slot holds `dialog.tlk` again, so an English game reads the same
  line either way.
- `CTlkTable::FetchInternal` (0x0041E1A0) reads the female table when the table's gender
  byte, `+0x3C`, is 1 (0x0041E209, 0x0041E221, 0x0041E2DA), and falls back to the male one
  when the female table lacks the line.

What it lacks is **when the gender byte is set**. 514077 sets it on each fetch, from the
caller, almost always male. 514081 sets it from the player and keeps it.

```
514077  CTlkTable::FetchInternal, the fallback
0041E2FC  mov byte [ebx+0x3C], 0     ; male, to read the male table
0041E300  call 0x0041E1A0            ; read it again
0041E305  lea ecx, [esp+0x20]        ; ...and the byte stays male
0041E309  mov esi, eax

514081 (Polish)  the same place
0041E350  mov byte [ebx+0x3C], 0
0041E354  call 0x0041E1F0
0041E359  lea ecx, [esp+0x20]
0041E35D  mov esi, eax
0041E35F  mov byte [ebx+0x3C], 1     ; female again: the one instruction 514077 lacks here
```

### The four per-fetch writes 514081 removed

Each is one whole instruction in 514077. Found by sweeping `.text` of both builds for byte
stores to `[reg+0x3C]` (419 in 514077, 414 in 514081) and reading each one on the talk
table's paths; the four below exist in 514077 only.

| VA | FILE | size | 514077 bytes | KMRP | instruction, function |
| --- | --- | --- | --- | --- | --- |
| `0x0041E566` | `0x01E566` | 3 | `88 46 3C` | `90 90 90` | `mov [esi+3C], al`, CTlkTable::Fetch: the caller's gender |
| `0x0041E944` | `0x01E944` | 4 | `C6 46 3C 00` | `90 90 90 90` | `mov byte [esi+3C], 0`, CTlkTable::GetSimpleString: male |
| `0x005EE3BE` | `0x1EE3BE` | 3 | `88 46 3C` | `90 90 90` | `mov [esi+3C], al`, CSWTlkTable::Fetch: the object's gender |
| `0x0062E197` | `0x22E197` | 3 | `88 46 3C` | `90 90 90` | the same, inline in another caller |

None is a branch target, and nothing after any of them reads AL or the byte before
FetchInternal does.

### Where 514081 sets the gender

Its setter is `0x005EE4A0` (a thunk, `mov ecx, [ecx+4]` and a jump to `0x005FC1B0`).
`0x005FC1B0` frees the client's GUI string cache (CClientExoAppInternal `+0x358` array,
`+0x35C` count, `+0x360` capacity) and stores the gender at `+0x3C`. Its callers, by a scan
for calls and jumps to both addresses in the Polish file:

| 514081 call | what sets it | KMRP on 514077 |
| --- | --- | --- |
| `0x005B018C` | the creature's stats load from GFF, when IsPC (`+0x6C`) is set: the stored Gender (`+0x64`) | detour `0x005AFF3C`, KmrpTalkGenderStatsK1 |
| `0x006CB188`, `0x006CB32C` | a save's load: TLKTABLEGENDER, a save field 514081 adds (`[edi+0x1D6]`) | none: the player's stats load during the same load and set it |
| `0x006CB5BF` | a third path in the same load function | none; not traced further |
| `0x006DBA51` | character creation, a character picked: `[[creature+0x2F8]+0x31]` | detour `0x006DBA14`, KmrpTalkGenderPickedK1 |
| `0x006F08F1` | character creation, the choice cleared: male | detour `0x006F07DF`, KmrpTalkGenderClearedK1 |
| `0x005FCCC1` | the client's start: male (`[0x73ECD0]`) | none: the byte starts male |

And the fallback restore above: detour `0x0041E305`, KmrpTalkFallbackDoneK1.

## KMRP's change

`src/controller-native/K1TalkTableGender.cpp`, hooks in
`src/controller-native/kotor1-native-runtime.hooks.toml` (eight: the four NOP sites and
four detours), parameters in `tools/build_native_kpatch.py`.

| VA | type | replayed bytes | registers | does |
| --- | --- | --- | --- | --- |
| `0x0041E305` | detour | `8D 4C 24 20 8B F0` | EBX the table | gender byte 1 again after the male fallback |
| `0x005AFF3C` | detour | `8A 96 88 00 00 00` | ESI the stats, EAX the gender | the player's gender, when IsPC is set |
| `0x006DBA14` | detour | `68 DC 22 00 00` | EDX the picked creature | that character's gender |
| `0x006F07DF` | detour | `8B 46 44 25 FF FC FF FF` | none | male |

Each sets the byte at `[0x007A3A0C]+0x3C` only when it changes, and then sets the GUI
string cache's count (`[[[0x007A39FC]+4]+4]+0x35C`) to 0. 514081 frees the cache's array
instead. A count of 0 is enough on 514077: its insert, `0x005F7D00`, assigns into slots the
array has already constructed, and the array keeps its storage. With debug logs on, each
change writes `talk table: female lines (...)` to `KMRP\logs\kmrp-kpm.log`.

The fallback restore also keeps a mod's new lines readable with a female player: a line
added to `dialog.tlk` alone is past the end of `dialogf.tlk` and falls back to male.

### Not changed, on purpose

- **TLKTABLEGENDER.** 514081 writes the gender into the save and reads it before the
  player's creature loads. KMRP neither writes nor reads it: the player's stats load in the
  same save load and set the gender before any dialogue. Saves stay the same as 514077's.
- **The translated executables.** They are recognised so the refusal can be precise,
  never accepted: AGENTS.md, rule "do not weaken executable validation merely to accept
  more inputs". Their hashes appear in `src/patcher/InstallCore.cs`
  (TranslatedExecutable) and this document only, never in KOTOR Patch Manager's tables.
- **Allard's "Points Remaining" label** stays the game's English one on the original
  executable. A translation can carry it in its own talk table; issue 129's follow-up
  decides.

## The installer

`TranslatedExecutable` (`src/patcher/InstallCore.cs`) knows the four hashes above. For a
file with one of them:

- the second step reads "This swkotor.exe is the Polish translation's own. Restore the
  game's original swkotor.exe (Steam: Verify integrity; GOG: Repair), then install." (both
  the Windows and the Linux installer);
- an install, from the window or from `--in-place`, copies the file to
  `KMRP\backups\swkotor-polish-514081.exe` (or `-russian-`), unless the same file is there
  already, then refuses with the full message: the build, that KMRP shows the
  translation's female lines on the original executable, how to restore it on Steam and
  GOG, and where the copy is. Nothing else in the game folder changes.

## Verified, and what is not

- **In play, GOG with the 4 GB flag** (`01B80825...`, the KPM test game), the Polish
  `dialog.tlk` and `dialogf.tlk` (language 5, 49,265 entries, 4,629 lines that differ):
  - Trask's first line (StrRef 10314) female for a female save, male for a male one;
  - a female character picked at character creation, then the choice cancelled: female,
    then male;
  - loading a female save after a male one, and back;
  - a `dialogf.tlk` cut short before StrRef 32777: the male line shown, the byte still 1;
  - the GUI string cache emptied on each change; Polish letters drawn (Windows-1250).
- **Installer refusal**: built from these sources and run with `--in-place` on copies of
  the Polish file and of Allard's with the 4 GB flag: the message, the copy's hash equal to
  the file's, `swkotor.exe` and `swkotor.ini` unchanged, a second run keeping the one copy.
- **Not seen in play**: Allard's Russian tables (their fonts are issues 122 and 123), and
  Steam's executable. Steam's is the same program behind SteamStub, so the same VAs and
  bytes; KPM applies the hooks in memory there too.

## Verifying by hand

```
python testing/regression/Test-TalkTableGender.py
```

checks the eight hooks against the header, the source and the parameter table, their
original bytes in `build-inputs/swkotornopatch.exe` and GOG's file when present, and that
the four translated hashes are listed here and nowhere but `InstallCore.cs`. With
`KMRP_TRANSLATED_EXES` set to copies of the two translated files (`;` between them), it
also recomputes each file's pair of hashes.

To see the four NOP sites: disassemble `swkotornopatch.exe` at FILE `0x01E566`,
`0x01E944`, `0x1EE3BE` and `0x22E197`; each must be the store to `[esi+0x3C]` in the table
above. To see the rule work, play with debug logs on (`configs\kmrp.ini`,
`debug-logs=1`) and a translation's two tables in the game folder, and read the
`talk table:` lines in `KMRP\logs\kmrp-kpm.log`.
