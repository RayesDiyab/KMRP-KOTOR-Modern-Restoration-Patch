// The applier's thread pause (OtherThreads in src/controller-native/K1KpmApplier.cpp), built
// into a program with a thread stopped where the Steam path meets it: in a function that a
// run's code called. For Test-ApplierThreads.py.
//
// A page of code stands in for a run: `call Blocker` then `ret 4`. A second thread starts
// there and waits inside Blocker, so its instruction pointer is in the system, outside the
// run, and the return address page+5 is on its stack. Prints PASS or what failed.
#include "../../src/controller-native/K1KpmApplier.cpp"

#include <cstdio>

namespace harness {

HANDLE g_release = nullptr;
volatile LONG g_waiting = 0;

DWORD WINAPI Blocker()
{
    InterlockedExchange(&g_waiting, 1);
    WaitForSingleObject(g_release, INFINITE);
    return 0;
}

int Fail(const char* what)
{
    std::printf("FAIL %s\n", what);
    return 1;
}

}  // namespace harness

int main()
{
    using namespace harness;
    auto* page = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!page) return Fail("no page");
    std::memset(page, 0xCC, 0x1000);
    page[0x100] = 0xE8;   // call Blocker
    const std::int32_t rel = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(&Blocker) -
                                                       reinterpret_cast<std::uintptr_t>(page + 0x105));
    std::memcpy(page + 0x101, &rel, 4);
    page[0x105] = 0xC2; page[0x106] = 0x04; page[0x107] = 0x00;   // ret 4
    FlushInstructionCache(GetCurrentProcess(), page, 0x1000);
    const std::uint32_t va = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(page + 0x100));

    g_release = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE thread = CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(page + 0x100), nullptr, 0, nullptr);
    if (!g_release || !thread) return Fail("no thread");
    for (int i = 0; i < 5000 && !g_waiting; ++i) Sleep(1);
    Sleep(50);   // into the wait itself
    if (!g_waiting) return Fail("the thread never reached Blocker");

    std::uint8_t original[8], changedAfter[8], changedBefore[8];
    std::memcpy(original, page + 0x100, 8);
    std::memcpy(changedAfter, original, 8);
    changedAfter[5] = 0x90;                  // the bytes the thread returns to change
    std::memcpy(changedBefore, original, 8);
    changedBefore[1] ^= 0x01;                // only the call's own operand changes
    const std::vector<std::pair<std::uint32_t, std::uint32_t>> ranges{{va, 8}};
    Run after{1, va, 8, original, std::vector<std::uint8_t>(changedAfter, changedAfter + 8)};
    Run before{1, va, 8, original, std::vector<std::uint8_t>(changedBefore, changedBefore + 8)};
    const std::vector<const Run*> returnsInto{&after}, returnsPast{&before};

    int failures = 0;
    {
        OtherThreads others;
        const bool free = others.Suspend(ranges);
        others.Resume();
        if (!free) failures += Fail("instruction pointers only: the thread waiting outside the run was counted busy");
    }
    {
        OtherThreads others;
        const bool free = others.Suspend(ranges, &returnsInto);
        others.Resume();
        if (free) failures += Fail("a thread that returns into changed bytes was not seen");
        else if (others.BusyAt() != va + 5 || others.BusyThread() != GetThreadId(thread))
            failures += Fail("the busy thread or its return address is not the one expected");
    }
    {
        OtherThreads others;
        const bool free = others.Suspend(ranges, &returnsPast);
        others.Resume();
        if (!free) failures += Fail("a run that changes only bytes before the return address was refused");
    }

    SetEvent(g_release);
    WaitForSingleObject(thread, 5000);
    if (failures) return 1;
    std::printf("PASS: a thread paused in a function a run called is seen by its return address; "
                "changes only before that address, or no runs given, let it be.\n");
    return 0;
}
