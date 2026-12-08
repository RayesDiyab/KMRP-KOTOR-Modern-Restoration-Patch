# The crash record: what KMRP writes when the game crashes

> **Documentation standard.** This document follows
> [`documentation-standard.md`](documentation-standard.md): measured claims only,
> anything untested labelled as untested.

From 2026-11-15, KMRP's module (`patches\kmrp.dll`, source
[`src/controller-native/K1CrashRecord.cpp`](../src/controller-native/K1CrashRecord.cpp))
writes a record when the game crashes. It is always on, whatever `debug-logs` says. Nothing
is written unless the game crashes.

**Why.** On 2026-11-15 a player's `KMRP\logs` folder, sent for crashes in cinematics and at
a computer terminal, showed when each game session ended but not why. None of KMRP's logs
recorded a crash, so the cause had to be asked for a second time, from Windows' Event
Viewer.

**Not yet seen in the game.** Everything below was measured with
`testing/regression/Test-CrashRecord.py`, which builds the same source into a program that
crashes on purpose. No game has crashed with it installed yet.

## 1. What it writes

Both files go in `KMRP\logs` in the game folder, beside the other logs. A player who sends
that folder sends the record with it.

| File | What | Kept |
| --- | --- | --- |
| `kmrp-crash.log` | one text record per crash, appended | started afresh once it passes 1 MB |
| `kmrp-crash-YYYYMMDD-HHMMSS.dmp` | a minidump of the process at the crash | the newest three |

The record, as the test program writes it for a read through a null pointer (module list
shortened):

```text
==== KMRP crash record, 2026-11-15 14:48:21 ====
The game stopped on an access violation (C0000005), reading 0x00000000
at 0x004D1674  crash_record_harness.exe+0x1674
Thread: 50384, started at 0x004D2EC2 crash_record_harness.exe+0x2EC2
Its windows: none
KMRP's module: crash_record_harness.exe at 0x004D0000, link stamp 6AF9B824
KMRP's engine block: not applied

EAX=00000000 EBX=00000002 ECX=004E9A5C EDX=00000000 ESI=00A1B8C9 EDI=7548D330
EBP=008FF840 ESP=008FF7E0 EIP=004D1674 EFLAGS=00010246
Code at EIP-8: CC CC CC CC 8B 44 24 04 [8B] 00 40 C3 CC CC CC CC CC CC CC CC 83 EC 1C 53

Return addresses on its stack, nearest first (from a scan: some can be left over from earlier calls):
  esp+0x0000  0x004D1339  crash_record_harness.exe+0x1339
  esp+0x0008  0x004D2AEB  crash_record_harness.exe+0x2AEB
  ...

Modules loaded (base, size, link stamp, file; .\ is the game's folder):
  004D0000 00040000 6AF9B824 .\crash_record_harness.exe
  76F20000 001C4000 177828DE C:\WINDOWS\SYSTEM32\ntdll.dll
  ...

Minidump: kmrp-crash-20261115-144821.dmp
```

| Line | What it says | How it is found |
| --- | --- | --- |
| The game stopped on | the exception, by name and code; for an access violation, whether it was reading, writing or running code, and at which address | the exception record |
| at | where it happened, named | see "Reading an address" below |
| Thread | the crashing thread's id and where it started | `NtQueryInformationThread`, class 9 (the Win32 start address) |
| Its windows | the classes of that thread's top-level windows, such as `SWMovieWindow` for the movie window | `EnumThreadWindows` |
| KMRP's module | the module's file and link stamp. KMRP builds with `/Brepro`, so the stamp is a hash of the build, the same for the same build (from `bb285a9` to 2026-12-08 it was not: the PDB's age changed it, see audit F-06) | the PE header |
| KMRP's engine block | where the block landed in this run | `KmrpCrashRecordBlock`, from `InitializeEngineAt` |
| Another module set a crash handler | only when one did (see section 2) | `KmrpKeepCrashRecord` |
| Registers, code bytes | the crashing thread's registers, and 24 bytes around `EIP`, the faulting one in brackets | the exception's context |
| Return addresses | up to 48 values on the stack that point just after a call instruction, nearest first, each named | see below |
| Modules | every module loaded: base, size, link stamp, path. A path in the game folder starts `.\` | a Toolhelp snapshot |
| Minidump | the dump's file name, or why there is none | |

**Reading an address.**

- `swkotor.exe+0x1A2B3C`: the game's image is always at `0x400000`, so this is the address
  `0x005A2B3C` in Ghidra.
- `kmrp.dll+0x1234`: look the offset up in `build/native-runtime/kmrp-native.map` of the
  build with the same link stamp.
- **From a build 514081 game** (since 2026-12-08: the European executable, Allard's Russian
  1.72): `swkotor.exe+` is an address in 514081, which differs from 514077's; find the
  514077 address it translates from in `src/engine/514081-map.json` before reading it in
  Ghidra against 514077. A `kmrp.dll+` offset is the second build's: its map is
  `build/native-runtime-514081/kmrp-native.map`, its symbols `symbols\<version>\514081`
  ([build-514081.md](build-514081.md)).
- `KMRP's engine block+0x10 (0x0086D010 in KMRP's standalone swkotor.exe)`: KMRP's executable
  sections, copied to wherever memory was free (`K1KpmApplier.cpp`). The second address is
  where that code is in the gold executable, so
  [`binary-inventory.md`](../reverse-engineering/binary-inventory.md) names it.
- `outside any module, in memory allocated at ...`: code KOTOR Patch Manager or another
  patch allocated, such as a hook's trampoline.
- `no memory there`: a call through a bad pointer.

**The stack scan.** The game's code does not keep a frame-pointer chain, so the stack is
read value by value instead of walked. A value counts when it points into executable memory
and the bytes before it are a call: `E8`, or `FF /2` in each of its address forms
(`AfterCall`). A value left over from an earlier call passes the same test, which is why the
heading says so. The minidump gives a proper walk.

**The minidump** holds every thread's stack, the memory those stacks point to, the module
list including modules already unloaded, and thread information. It is written with
`MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithUnloadedModules | MiniDumpWithThreadInfo`.
If Windows' dbghelp refuses those flags, it is written again as `MiniDumpNormal`. dbghelp is
loaded from the system folder only, never from the game folder. WinDbg, Visual Studio and
x64dbg open the file.

**What a player sends with it.** Both files stay on the player's PC: nothing is uploaded.
The module list gives full paths for modules outside the game folder, and a path under
`C:\Users\` includes the Windows user name. The minidump holds memory of the game's
process, which can include paths and other text. A player sends the files only by choice.

## 2. How it is installed

| When | What | Where |
| --- | --- | --- |
| The module loads | `SetUnhandledExceptionFilter`, first thing in `DllMain`, keeping the filter it replaces | `KmrpInstallCrashRecord`, `K1RuntimeEngine.cpp` |
| KMRP's engine block is applied | the block's address and size, to name addresses in it | `KmrpCrashRecordBlock`, `InitializeEngineAt` |
| Every movie window opens | `SetUnhandledExceptionFilter` again. If another module's filter has taken first place, KMRP's goes back in front and keeps that one to call after the record | `KmrpKeepCrashRecord`, `NativeMovieWindowOpenK1` |

Windows calls the top-level filter when an exception reaches the end of a thread with
nothing to handle it, which is a crash, before it ends the process. After the record, KMRP
calls the filters it replaced, newest first, each once: the one from before KMRP and every one
that took first place since (up to eight). It stops at the first that returns anything but
`EXCEPTION_CONTINUE_SEARCH`, and returns `EXCEPTION_CONTINUE_SEARCH` when there is none left.
Windows Error Reporting and Event Viewer's "Application Error" entry are therefore unchanged.

The game's own C runtime has a filter too: LIBCMT's `__CxxUnhandledExceptionFilter`
(`0x007058A8` in the 1.03 executable). It handles uncaught
C++ exceptions and passes everything else to the filter it replaced. On Steam, KOTOR Patch
Manager loads KMRP after the game's runtime has started, so KMRP's filter comes first and
calls the runtime's. On a CD install KMRP loads before the runtime starts, so the runtime's
filter replaces KMRP's and calls it. The first movie then puts KMRP's back in front, and
the record says "Another module set a crash handler after KMRP's: ...swkotor.exe". A filter
that calls KMRP's in turn reaches it again on the same thread. That second call does not
record again; it calls the next replaced filter down. Until 2026-12-05 it returned at once,
and only the newest replaced filter was kept, so the filter from before KMRP was never called
once another had replaced KMRP's (audit F-13, the `chained` case below). The order on a CD
install was worked out from the code; it has not been watched in a CD game.

**Who writes.** The record is written by a new thread while the crashing thread waits, up
to 30 s. That way a stack overflow still has stack to write with. Two cases change this:

- **The crashing thread holds the loader lock** (a crash inside a DLL's `DllMain`). A new
  thread cannot start then, and `MiniDumpWriteDump` would wait for the lock forever, so the
  game would hang instead of ending. This was seen in the test. KMRP checks the lock's owner
  (the PEB's `LoaderLock` at `+0xA0`, 32-bit). If the crashing thread holds it, that thread
  writes the text record itself, at once, with no minidump, and the record says so.
- **The helper thread does not finish within 30 s.** The crashing thread writes the text
  record itself, with no minidump.

A second thread that crashes while the first crash is being recorded waits up to 30 s,
then lets Windows end the game.

**Not recorded:**

- a process that ends itself without an exception: a C runtime's `abort` or
  invalid-parameter handler, `__fastfail`, or heap corruption that Windows reports straight
  to Windows Error Reporting;
- anything while a debugger is attached, because Windows gives the exception to the
  debugger instead;
- a stack overflow on a thread that also holds the loader lock.

## 3. Verifying

`python testing/regression/Test-CrashRecord.py` builds
`testing/regression/crash_record_harness.cpp`, which includes `K1CrashRecord.cpp`, as a
32-bit program. It crashes the program once per case, each in a folder of its own. For each
case it checks:

- the exit code is the exception's code;
- the record names the exception and the place;
- the module list holds the program and `ntdll.dll`;
- the minidump starts `MDMP`, and its exception stream holds the same exception code and the
  same thread id as the record.

Measured on 2026-11-15 (Windows 11, 32-bit build, VS 2022 Build Tools):

| Case | Checks besides the above | Time to end | Minidump |
| --- | --- | --- | --- |
| `read`: a read through a null pointer, two calls deep | "reading 0x00000000"; return addresses in the program | 0.3 s | 111 KB |
| `write`: a write to `0x10` | "writing 0x00000010" | 0.3 s | 100 KB |
| `thread`: the same read on a second thread | its start named in the program | 0.3 s | 103 KB |
| `overflow`: unbounded recursion | "a stack overflow" | 0.6 s | 1,133 KB |
| `replaced`: another filter set after KMRP's, then `KmrpKeepCrashRecord` | the record names it, and it ran afterwards (it writes a file) | 0.3 s | 98 KB |
| `chained` (2026-12-05): a filter set before KMRP's, then two set after it, each followed by `KmrpKeepCrashRecord`; both later ones call the filter they replaced | all three ran, each once (each appends a byte to its own file). Against the code before 2026-12-05 the one from before KMRP did not run | 0.3 s | 98 KB |
| `block`: a crash 16 bytes into a stand-in engine block | "KMRP's engine block+0x10 (0x0086D010 in KMRP's standalone swkotor.exe)" | 0.4 s | 103 KB |
| `execute`: a call to address 0 | "running code at 0x00000000", "no memory there" | 0.3 s | 103 KB |
| `loader-lock`: the read while holding the loader lock (`LdrLockLoaderLock`) | the record written, no minidump, and the reason given | 0.0 s | none |
| Four `read` crashes in one folder | four records, three minidumps | | |

**Corrections.** The first build waited 30 s for the helper thread with the loader lock
held. It then wrote the minidump on the crashing thread, which hung until the test killed
it after 120 s. It now checks the lock first and writes no minidump there.

**Untested:**

- a crash in the game itself;
- the size of a minidump of the game's process. The test program's is 100 KB to 1.1 MB, and
  the game's will be larger: more threads, and more memory referenced from their stacks;
- a filter set by another module in a real game, and the CD order described in section 2;
- Windows 7 and Wine or Proton.
