// K1CrashRecord.cpp built into a program that crashes on purpose, one way per run, for
// Test-CrashRecord.py. Its record lands in KMRP\logs beside the program, as the game's does
// beside swkotor.exe.
#include "../../src/controller-native/K1CrashRecord.cpp"

#include <cstring>

namespace harness {

__declspec(noinline) int ReadNull(volatile int* p) { return *p + 1; }
__declspec(noinline) int Deeper(volatile int* p) { return ReadNull(p) * 3; }

__declspec(noinline) int Recurse(int n)
{
    volatile char pad[512];
    pad[0] = static_cast<char>(n);
    if (n < 0) return 0;
    return Recurse(n + 1) + pad[0];
}

DWORD WINAPI Crasher(void*)
{
    return static_cast<DWORD>(Deeper(nullptr));
}

// Another module's handler, set after KMRP's: it must still be called, after the record.
LONG WINAPI OtherFilter(EXCEPTION_POINTERS*)
{
    wchar_t path[MAX_PATH];
    if (KmrpGamePath(path, L"other-filter.txt")) {
        HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

// Filters for "chained": one set before KMRP's, and two set after it that each call the one
// they replaced, as the C runtime's does. All three must be called, each once, after the record.
LPTOP_LEVEL_EXCEPTION_FILTER g_beforeLater = nullptr, g_beforeLast = nullptr;

void Touch(const wchar_t* name)
{
    wchar_t path[MAX_PATH];
    if (!KmrpGamePath(path, name)) return;
    // Appended, so a filter called twice leaves two bytes.
    HANDLE file = CreateFileW(path, FILE_APPEND_DATA, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD wrote = 0;
    WriteFile(file, "x", 1, &wrote, nullptr);
    CloseHandle(file);
}

LONG WINAPI BeforeFilter(EXCEPTION_POINTERS*)
{
    Touch(L"before-filter.txt");
    return EXCEPTION_CONTINUE_SEARCH;
}

LONG WINAPI LaterFilter(EXCEPTION_POINTERS* info)
{
    Touch(L"later-filter.txt");
    return g_beforeLater ? g_beforeLater(info) : EXCEPTION_CONTINUE_SEARCH;
}

LONG WINAPI LastFilter(EXCEPTION_POINTERS* info)
{
    Touch(L"last-filter.txt");
    return g_beforeLast ? g_beforeLast(info) : EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace harness

int main(int argc, char** argv)
{
    // No "has stopped working" window: the exception still reaches the filter first.
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    const char* const mode = argc > 1 ? argv[1] : "";
    if (!std::strcmp(mode, "chained")) SetUnhandledExceptionFilter(harness::BeforeFilter);
    KmrpInstallCrashRecord();
    if (!std::strcmp(mode, "read")) {
        return harness::Deeper(nullptr);
    } else if (!std::strcmp(mode, "write")) {
        *reinterpret_cast<volatile int*>(0x10) = 1;
    } else if (!std::strcmp(mode, "thread")) {
        HANDLE thread = CreateThread(nullptr, 0, harness::Crasher, nullptr, 0, nullptr);
        if (thread) WaitForSingleObject(thread, INFINITE);
    } else if (!std::strcmp(mode, "overflow")) {
        return harness::Recurse(argc);
    } else if (!std::strcmp(mode, "replaced")) {
        SetUnhandledExceptionFilter(harness::OtherFilter);
        KmrpKeepCrashRecord();
        return harness::Deeper(nullptr);
    } else if (!std::strcmp(mode, "chained")) {
        harness::g_beforeLater = SetUnhandledExceptionFilter(harness::LaterFilter);
        KmrpKeepCrashRecord();
        harness::g_beforeLast = SetUnhandledExceptionFilter(harness::LastFilter);
        KmrpKeepCrashRecord();
        return harness::Deeper(nullptr);
    } else if (!std::strcmp(mode, "block")) {
        // A stand-in for KMRP's engine block: 16 nops, then mov eax, [0].
        auto* block = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!block) return 2;
        std::memset(block, 0x90, 16);
        const std::uint8_t load[] = {0x8B, 0x05, 0, 0, 0, 0, 0xC3};
        std::memcpy(block + 16, load, sizeof load);
        KmrpCrashRecordBlock(block, 0x1000, 0x0086D000);
        reinterpret_cast<void (*)()>(block)();
    } else if (!std::strcmp(mode, "execute")) {
        reinterpret_cast<void (*)()>(static_cast<std::uintptr_t>(argc - 2))();
    } else if (!std::strcmp(mode, "loader-lock")) {
        // A crash while this thread holds the loader lock, as inside a DLL's DllMain: the helper
        // thread cannot start, and the crashing thread writes the record itself.
        using Lock = LONG(NTAPI*)(ULONG, ULONG*, ULONG_PTR*);
        const auto lock = reinterpret_cast<Lock>(
            reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "LdrLockLoaderLock")));
        ULONG_PTR cookie = 0;
        if (!lock || lock(0, nullptr, &cookie) != 0) return 3;
        return harness::Deeper(nullptr);
    }
    return 1;
}
