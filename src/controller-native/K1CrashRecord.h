#pragma once
// A record of a crash: when the game stops on an exception nothing handles, what it was,
// where, the return addresses on the crashing thread's stack and the modules loaded, in
// KMRP\logs\kmrp-crash.log, with a minidump beside it (K1CrashRecord.cpp). kmrp.dll only;
// always on, and nothing is written until the game crashes.
#include <cstdint>

// Installed once, from DllMain.
void KmrpInstallCrashRecord();

// Put back in first place when a module loaded after KMRP has set a crash handler of its
// own; that one is then called after the record, as the one KMRP replaced was. From every
// movie window (NativeMovieWindowOpenK1).
void KmrpKeepCrashRecord();

// KMRP's engine block, copied wherever it could go (K1KpmApplier.cpp), so that an address in
// it is named by the address it has in KMRP's standalone swkotor.exe.
void KmrpCrashRecordBlock(const void* block, std::uint32_t size, std::uint32_t standaloneVa);
