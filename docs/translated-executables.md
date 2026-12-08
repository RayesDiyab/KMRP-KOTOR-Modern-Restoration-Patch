# Translated executables and the female talk table (issue 129)

> Held to [the documentation standard](documentation-standard.md). **Reference**: what
> KMRP does now. The investigation that led here is issue 129's thread; no lab record.

Two translations, the Polish one and Allard's Russian one, ship a second talk table,
`dialogf.tlk`, with the lines that change with the player's sex ("Spadłeś" / "Spadłaś").
To use it they also replace `swkotor.exe` with a European build of the game. KMRP and
KOTOR Patch Manager cannot patch that build. Since 1.6.1 KMRP gives the supported
executables the European build's talk table rule itself, so a translation's tables work
on the original `swkotor.exe`. KMRP also installs on the European build itself, through a
second build of its modules translated by an address map
([build-514081.md](build-514081.md)), so a player who keeps the translation's or KGMP's
`swkotor.exe` installs KMRP directly.

The Polish translation's executable is not its own: the KotOR Global Mod Pack (KGMP 1.1,
fanssciw, 2021), which carries Allard's Russian talk tables, installs the same file byte for
byte (measured 2026-12-08 on a scratch GOG game). It is the European build 514081 as a no-CD
release left it, so the installer calls it the European executable and names both.

## The builds

| build | file | SHA-256 | length | KMRP |
| --- | --- | --- | --- | --- |
| 514077, CD 1.03 (editable) | `build-inputs/swkotornopatch.exe` | `761F9466F456A83909036BAEBB5C43167D722387BE66E54617BA20A8C49E9886` | 4,042,752 | supported |
| 514077, GOG | GOG's `swkotor.exe` | `9C10E0450A6EECA417E036E3CDE7474FED1F0A92AAB018446D156944DEA91435` | 4,042,752 | supported |
| 514077, Steam | Steam's `swkotor.exe` | `34E6D971C034222A417995D8E1E8FDD9F8781795C9C289BD86C499A439F34C88` | 4,395,008 | supported |
| 514081, the European executable: the Polish translation's and KGMP 1.1's | their `swkotor.exe` | `F96AC62BEE256DAC66B3F7DA3ED62DA4005B4710868E33FD0DB51164015D8137` | 4,042,752 | supported, build 514081 |
| the same, 4 GB flag set | | `BEAB02769EBD83FAAE4BC8105D545FE736163808D937FAB7B45774080CF11ED3` | 4,042,752 | supported, build 514081 |
| 514081, Allard's Russian translation | its `swkotor.exe` | `7B961A140667336D22B06686CBDCBE2DDDF8A0EA13C20A27B63BDC57A75D7628` | 4,042,752 | supported, build 514081 |
| the same, 4 GB flag set | | `ECF6FA433068E361674A26091C7AE1CD686AC6FEB15BCE2892C20E015AD13E76` | 4,042,752 | supported, build 514081 |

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

The eight hooks are the patch option `female-talk-table`, "dialogF.tlk Support" in the
installer's Advanced Settings, on by default (the maintainer, 2026-12-08). Each carries
`option = "female-talk-table"` in `kotor1-native-runtime.hooks.toml`, so the package puts them
in `kmrp.hooks.female-talk-table.toml` with `when = "female-talk-table"`, and the installer
writes them into `patch_config.toml` only with the option on. Off, the game is the original
executable again: male lines for every player. KOTOR Patch Manager 0.7.1, which has no patch
options, installs every hook, so the option is on there.

### Not changed, on purpose

- **TLKTABLEGENDER.** 514081 writes the gender into the save and reads it before the
  player's creature loads. KMRP neither writes nor reads it: the player's stats load in the
  same save load and set the gender before any dialogue. Saves stay the same as 514077's.
- **KOTOR Patch Manager's tables.** The translated executables are supported by KMRP's own
  build for them ([build-514081.md](build-514081.md)), not by adding their hashes where KOTOR
  Patch Manager looks: AGENTS.md, rule "do not weaken executable validation merely to accept
  more inputs". Their hashes appear in `src/patcher/InstallCore.cs` (`GameExecutable.European`
  and `.Russian`), the address map and the tool that makes it, and the documents only.
- **The talk table hooks on build 514081.** Not installed there: it keeps the gender
  itself, which is what the hooks give 514077. The "dialogF.tlk Support" tile changes nothing
  on 514081.

### The Abilities step's "Points Remaining"

Allard's executable differs from the Polish one in 16 bytes: the string at `0x00759CD4`,
"Points Remaining", which Allard translated to "Осталось очков". It is the points label of
the Abilities step of character creation and level-up (`abchrgen.gui`; the panel's
constructor `0x006F6FA0`), pushed once, at `0x006F83A1`, into a CExoString at `[esp+0x1C]`.
The talk table has the same phrase, StrRef 210: "Remaining Points" in English, "Pozostałe
punkty" in Polish, "Осталось очков" in Allard's Russian.

`src/controller-native/K1TranslatedLabels.cpp`, one detour at `0x006F83AF` (replayed bytes
`8D 44 24 1C 50`, parameter `esp+28`, the label's CExoString; the site is not a branch
target), reads line 210 with the game's own `0x005EDEB0` and, when it is not empty and not
the English one, assigns it to the label (`0x005E5C50`). With the English table the label
keeps the executable's words. With debug logs on, it writes `ability points label:` to
`KMRP\logs\kmrp-kpm.log`.

## The installer

`GameExecutable.European` and `GameExecutable.Russian` (`src/patcher/InstallCore.cs`) know
the four hashes above. For a file with one of them:

- the second step reads "The European executable (the Polish translation's and KGMP's)
  detected." (or "The Russian translation's executable (Allard's 1.72) detected."; both the
  Windows and the Linux installer);
- an install, from the window or from `--in-place`, installs KMRP's build for 514081, as
  [build-514081.md](build-514081.md) describes: its own modules and hooks, without the
  talk table hooks, and none of the patches made by others for 514077.
- after the game version line, the install log names a `dialogf.tlk` that does not belong
  with `dialog.tlk`: another language number, or more lines than it
  (`KpmEditionOperations.TalkTableMismatch`, `src/patcher/KpmEdition.cs`). That is what a
  verify leaves when the translation was not copied in again: its female table beside the
  English `dialog.tlk`, so a female player would read the translation's lines and a male
  one English. A `dialog.tlk` longer than `dialogf.tlk` is fine (a mod's added lines fall
  back to male).

## Verified, and what is not

- **In play, GOG with the 4 GB flag** (`01B80825...`, the KPM test game), the Polish
  `dialog.tlk` and `dialogf.tlk` (language 5, 49,265 entries, 4,629 lines that differ):
  - Trask's first line (StrRef 10314) female for a female save, male for a male one;
  - a female character picked at character creation, then the choice cancelled: female,
    then male;
  - loading a female save after a male one, and back;
  - a `dialogf.tlk` cut short before StrRef 32777: the male line shown, the byte still 1;
  - the GUI string cache emptied on each change; Polish letters drawn (Windows-1250).
- **KMRP on build 514081**, installed, played and uninstalled on scratch games with
  Allard's tables and with KGMP's: [build-514081.md](build-514081.md), *Verified*.
- **Allard's Russian tables on 514077** (2026-12-08, GOG's `9C10E045...` with Allard's 1.72
  files, installed with the command line): the Russian menus and character creation, the
  Abilities step's "Осталось очков", and Trask's StrRef 10314 with "упала ... ударилась" for
  a new female character (the log: `talk table: female lines (character creation)`), "упал
  ... ударился" for a male one; restored afterwards with every file as before but the logs,
  the backups and what the game wrote while playing.
- **Not seen in play**: Steam's executable. Steam's is the same program behind SteamStub, so
  the same VAs and bytes; KPM applies the hooks in memory there too.

## Verifying by hand

```
python testing/regression/Test-TalkTableGender.py
```

checks the eight hooks against the header, the source and the parameter table, their
original bytes in `build-inputs/swkotornopatch.exe` and GOG's file when present, and that
the four translated hashes are listed here, are the address map's, and appear in no source
file but `InstallCore.cs`, the map and the tool that makes it. With
`KMRP_TRANSLATED_EXES` set to copies of the two translated files (`;` between them), it
also recomputes each file's pair of hashes.

To see the four NOP sites: disassemble `swkotornopatch.exe` at FILE `0x01E566`,
`0x01E944`, `0x1EE3BE` and `0x22E197`; each must be the store to `[esi+0x3C]` in the table
above. To see the rule work, play with debug logs on (`configs\kmrp.ini`,
`debug-logs=1`) and a translation's two tables in the game folder, and read the
`talk table:` lines in `KMRP\logs\kmrp-kpm.log`.
