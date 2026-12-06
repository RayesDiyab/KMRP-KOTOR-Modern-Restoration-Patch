// A record of a crash, for reports from play (2026-11-15).
//
// Until now KMRP's logs said nothing when the game crashed: a player's KMRP\logs folder
// showed when each session ended but not why, and the cause had to be asked for again from
// Windows' Event Viewer. So kmrp.dll sets a top-level exception filter
// (SetUnhandledExceptionFilter), which Windows calls when an exception reaches the end of a
// thread with nothing to handle it, which is a crash, and before Windows ends the process.
// It writes:
//
//   KMRP\logs\kmrp-crash.log   one record per crash, appended (a new file past 1 MB): the
//                              exception and its address, named as module+offset; the
//                              crashing thread, where it started and its windows; the
//                              registers and the code bytes there; the return addresses a
//                              scan of its stack finds; and every module loaded, with its
//                              base, size, link stamp and file;
//   KMRP\logs\kmrp-crash-YYYYMMDD-HHMMSS.dmp
//                              a minidump of the process (every thread's stack and the
//                              memory it points to; a few MB), the newest three kept.
//
// Then it calls the filter it replaced, if any, or lets Windows go on as before, so Windows
// Error Reporting and Event Viewer's Application Error entry are unchanged.
//
// It is written by a thread of its own while the crashing thread waits, so a stack overflow
// still has a stack to write with. A crash inside a DLL's start or end holds the loader lock,
// which a new thread cannot start without and MiniDumpWriteDump waits on forever: the crashing
// thread then writes the record itself, without the minidump, and says so. The same after 30 s
// with a helper that did not finish. A second thread that crashes while the first is being
// recorded waits for it.
//
// Not recorded: a process that ends itself without an exception, such as a C runtime's
// abort or invalid-parameter handler, __fastfail, or heap corruption that Windows reports
// straight to Windows Error Reporting; and nothing at all while a debugger is attached,
// which Windows hands the exception to instead.
//
// A module loaded after kmrp.dll may set a filter of its own. KmrpKeepCrashRecord, at every
// movie window, takes first place back and keeps that one to call after the record, with the
// one from before KMRP (g_replaced); the record says which module it was.
#include "K1CrashRecord.h"
#include "KmrpOptions.h"

#include <windows.h>
#include <tlhelp32.h>
#include <dbghelp.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace {

#define NL "\r\n"

LONG WINAPI RecordCrash(EXCEPTION_POINTERS* info);

// The filters KMRP's has replaced, oldest first: the one before KMRP's (KmrpInstallCrashRecord)
// and each that took first place since (KmrpKeepCrashRecord). After the record they are called
// newest first, each once (CallReplaced). A filter that calls the one it replaced, which is
// KMRP's, reaches KMRP's again on the crashing thread, which then calls the next one down.
// Until 2026-12-05 only the newest was kept, and that second call returned at once, so a
// filter from before KMRP was never called once another had replaced KMRP's (audit F-13).
constexpr LONG kReplacedSize = 8;
LPTOP_LEVEL_EXCEPTION_FILTER g_replaced[kReplacedSize] = {};
LONG g_replacedCount = 0;
LONG g_replacedToCall = 0;   // during a crash: how many of g_replaced are still to be called
volatile LONG g_installed = 0;
volatile LONG g_recording = 0;    // a crash is being recorded
volatile LONG g_written = 0;      // the record has been taken, by the helper or by the crashing thread
DWORD g_recordingThread = 0;
const std::uint8_t* g_block = nullptr;
std::uint32_t g_blockSize = 0, g_blockVa = 0;
wchar_t g_replacedBy[MAX_PATH];   // a module whose filter replaced KMRP's, taken back at a movie

EXCEPTION_POINTERS* g_info = nullptr;
DWORD g_thread = 0;
std::uintptr_t g_stackBase = 0;

char g_text[96 * 1024];
std::size_t g_length = 0;

void Add(const char* format, ...)
{
    if (g_length + 1 >= sizeof g_text) return;
    va_list args;
    va_start(args, format);
    const int n = _vsnprintf_s(g_text + g_length, sizeof g_text - g_length, _TRUNCATE, format, args);
    va_end(args);
    g_length = n < 0 ? sizeof g_text - 1 : g_length + static_cast<std::size_t>(n);
}

const char* Utf8(const wchar_t* text, char* out, int size)
{
    if (!WideCharToMultiByte(CP_UTF8, 0, text, -1, out, size, nullptr, nullptr)) out[0] = 0;
    return out;
}

constexpr DWORD kReadable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                            PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
constexpr DWORD kExecutable = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;

// Whether `size` bytes at `address` can be read without a fault: asked of Windows, not tried.
bool Readable(std::uintptr_t address, std::size_t size)
{
    while (size) {
        MEMORY_BASIC_INFORMATION m;
        if (!VirtualQuery(reinterpret_cast<const void*>(address), &m, sizeof m) || m.State != MEM_COMMIT ||
                (m.Protect & PAGE_GUARD) || !(m.Protect & kReadable))
            return false;
        const std::uintptr_t end = reinterpret_cast<std::uintptr_t>(m.BaseAddress) + m.RegionSize;
        if (end <= address) return false;
        if (end - address >= size) return true;
        size -= end - address;
        address = end;
    }
    return true;
}

bool Executable(std::uintptr_t address)
{
    MEMORY_BASIC_INFORMATION m;
    return VirtualQuery(reinterpret_cast<const void*>(address), &m, sizeof m) && m.State == MEM_COMMIT &&
           !(m.Protect & PAGE_GUARD) && (m.Protect & kExecutable);
}

// An address named: "swkotor.exe+0x1A2B3C", KMRP's engine block with the address it has in
// the standalone executable, or the allocation it is in.
void Name(std::uintptr_t address, char* out, std::size_t size)
{
    if (g_block && address - reinterpret_cast<std::uintptr_t>(g_block) < g_blockSize) {
        const std::uint32_t offset = static_cast<std::uint32_t>(address - reinterpret_cast<std::uintptr_t>(g_block));
        _snprintf_s(out, size, _TRUNCATE, "KMRP's engine block+0x%X (0x%08X in KMRP's standalone swkotor.exe)",
                    offset, g_blockVa + offset);
        return;
    }
    HMODULE module = nullptr;
    wchar_t path[MAX_PATH];
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(address), &module) &&
            GetModuleFileNameW(module, path, MAX_PATH)) {
        const wchar_t* slash = std::wcsrchr(path, L'\\');
        char name[MAX_PATH * 3];
        _snprintf_s(out, size, _TRUNCATE, "%s+0x%X", Utf8(slash ? slash + 1 : path, name, sizeof name),
                    static_cast<unsigned>(address - reinterpret_cast<std::uintptr_t>(module)));
        return;
    }
    MEMORY_BASIC_INFORMATION m;
    if (VirtualQuery(reinterpret_cast<const void*>(address), &m, sizeof m) && m.State == MEM_COMMIT)
        _snprintf_s(out, size, _TRUNCATE, "outside any module, in memory allocated at 0x%08X%s",
                    static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(m.AllocationBase)),
                    (m.Protect & kExecutable) ? ", executable" : "");
    else
        _snprintf_s(out, size, _TRUNCATE, "no memory there");
}

const char* ExceptionName(DWORD code)
{
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION: return "an access violation";
    case EXCEPTION_IN_PAGE_ERROR: return "an in-page error (memory that could not be read in)";
    case EXCEPTION_STACK_OVERFLOW: return "a stack overflow";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "an integer division by zero";
    case EXCEPTION_INT_OVERFLOW: return "an integer overflow";
    case EXCEPTION_FLT_DIVIDE_BY_ZERO: return "a floating-point division by zero";
    case EXCEPTION_FLT_INVALID_OPERATION: return "an invalid floating-point operation";
    case EXCEPTION_FLT_OVERFLOW: return "a floating-point overflow";
    case EXCEPTION_FLT_UNDERFLOW: return "a floating-point underflow";
    case EXCEPTION_FLT_STACK_CHECK: return "a floating-point stack fault";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "an illegal instruction";
    case EXCEPTION_PRIV_INSTRUCTION: return "a privileged instruction";
    case EXCEPTION_BREAKPOINT: return "a breakpoint";
    case EXCEPTION_DATATYPE_MISALIGNMENT: return "a misaligned access";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "an array bounds check";
    case 0xE06D7363: return "a C++ exception nothing caught";
    case 0xC0000409: return "a security check failure";
    case 0xC0000374: return "heap corruption";
    default: return "an exception";
    }
}

// Whether the bytes before `r` end in a call, so that `r` can be a return address. The x86
// forms of call: E8 rel32, and FF /2 with each kind of operand.
bool AfterCall(std::uintptr_t r)
{
    if (r < 0x10000 || !Executable(r) || !Executable(r - 7) || !Readable(r - 7, 7)) return false;
    const std::uint8_t* const b = reinterpret_cast<const std::uint8_t*>(r);
    auto callModRm = [](std::uint8_t modrm, std::uint8_t mod, std::uint8_t rm) {
        return (modrm & 0x38) == 0x10 && (modrm >> 6) == mod && (rm == 0xFF || (modrm & 7) == rm);
    };
    if (b[-5] == 0xE8) return true;                                          // call rel32
    if (b[-2] == 0xFF && callModRm(b[-1], 3, 0xFF)) return true;             // call reg
    if (b[-2] == 0xFF && callModRm(b[-1], 0, 0xFF) && (b[-1] & 7) != 4 && (b[-1] & 7) != 5) return true;  // call [reg]
    if (b[-3] == 0xFF && callModRm(b[-2], 0, 4)) return true;                // call [sib]
    if (b[-3] == 0xFF && callModRm(b[-2], 1, 0xFF) && (b[-2] & 7) != 4) return true;  // call [reg+disp8]
    if (b[-4] == 0xFF && callModRm(b[-3], 1, 4)) return true;                // call [sib+disp8]
    if (b[-6] == 0xFF && (callModRm(b[-5], 0, 5) || (callModRm(b[-5], 2, 0xFF) && (b[-5] & 7) != 4))) return true;  // call [abs], [reg+disp32]
    if (b[-7] == 0xFF && callModRm(b[-6], 2, 4)) return true;                // call [sib+disp32]
    return false;
}

void AddThread(DWORD thread)
{
    using QueryThread = LONG(NTAPI*)(HANDLE, int, void*, ULONG, ULONG*);
    const auto query = reinterpret_cast<QueryThread>(
        reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread")));
    std::uintptr_t start = 0;
    if (HANDLE handle = OpenThread(THREAD_QUERY_INFORMATION, FALSE, thread)) {
        if (query) query(handle, 9 /* ThreadQuerySetWin32StartAddress */, &start, sizeof start, nullptr);
        CloseHandle(handle);
    }
    char name[400];
    Name(start, name, sizeof name);
    Add("Thread: %lu, started at 0x%08X %s" NL, thread, static_cast<unsigned>(start), start ? name : "(unknown)");
    struct Windows { char text[512]; std::size_t length; int count; } windows{};
    EnumThreadWindows(thread, [](HWND window, LPARAM context) -> BOOL {
        auto* w = reinterpret_cast<Windows*>(context);
        wchar_t cls[128];
        char utf8[400];
        if (!GetClassNameW(window, cls, 128)) return TRUE;
        const int n = _snprintf_s(w->text + w->length, sizeof w->text - w->length, _TRUNCATE, "%s%s%s",
                                  w->count ? ", " : "", Utf8(cls, utf8, sizeof utf8),
                                  IsWindowVisible(window) ? "" : " (hidden)");
        if (n < 0) return FALSE;
        w->length += static_cast<std::size_t>(n);
        return ++w->count < 8;
    }, reinterpret_cast<LPARAM>(&windows));
    Add("Its windows: %s" NL, windows.count ? windows.text : "none");
}

void AddStack(const CONTEXT& c)
{
    Add(NL "Return addresses on its stack, nearest first (from a scan: some can be left over from earlier calls):" NL);
    const std::uintptr_t esp = c.Esp;
    std::uintptr_t end = g_stackBase && g_stackBase > esp ? g_stackBase : esp + 0x10000;
    if (end - esp > 0x20000) end = esp + 0x20000;
    int found = 0;
    std::uintptr_t page = 0;
    bool pageReadable = false;
    for (std::uintptr_t at = esp & ~static_cast<std::uintptr_t>(3); at + 4 <= end && found < 48; at += 4) {
        if ((at & ~0xFFFu) != page) { page = at & ~0xFFFu; pageReadable = Readable(page, 0x1000); }
        if (!pageReadable) { at = page + 0x1000 - 4; continue; }
        const std::uintptr_t value = *reinterpret_cast<const std::uint32_t*>(at);
        if (!AfterCall(value)) continue;
        char name[400];
        Name(value, name, sizeof name);
        Add("  esp+0x%04X  0x%08X  %s" NL, static_cast<unsigned>(at - esp), static_cast<unsigned>(value), name);
        ++found;
    }
    if (!found) Add("  none found" NL);
}

void AddModules()
{
    wchar_t game[MAX_PATH];
    const std::size_t gameLength = KmrpGameFolder(game) ? std::wcslen(game) : 0;
    Add(NL "Modules loaded (base, size, link stamp, file; .\\ is the game's folder):" NL);
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, 0);
    if (snapshot == INVALID_HANDLE_VALUE) { Add("  could not be listed (error %lu)" NL, GetLastError()); return; }
    MODULEENTRY32W entry{};
    entry.dwSize = sizeof entry;
    for (BOOL more = Module32FirstW(snapshot, &entry); more; more = Module32NextW(snapshot, &entry)) {
        const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(entry.modBaseAddr);
        DWORD stamp = 0;
        if (Readable(base, sizeof(IMAGE_DOS_HEADER))) {
            const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
            const std::uintptr_t nt = base + static_cast<std::uintptr_t>(dos->e_lfanew);
            if (dos->e_magic == IMAGE_DOS_SIGNATURE && Readable(nt, sizeof(IMAGE_NT_HEADERS32)))
                stamp = reinterpret_cast<const IMAGE_NT_HEADERS32*>(nt)->FileHeader.TimeDateStamp;
        }
        const wchar_t* path = entry.szExePath;
        bool inGame = gameLength && _wcsnicmp(path, game, gameLength) == 0 && path[gameLength] == L'\\';
        char utf8[MAX_PATH * 3];
        Add("  %08X %08lX %08lX %s%s" NL, static_cast<unsigned>(base), entry.modBaseSize, stamp, inGame ? "." : "",
            Utf8(inGame ? path + gameLength : path, utf8, sizeof utf8));
    }
    CloseHandle(snapshot);
}

bool LogsFolder(wchar_t (&path)[MAX_PATH])
{
    if (!KmrpGamePath(path, L"KMRP")) return false;
    CreateDirectoryW(path, nullptr);
    if (!KmrpAppendPath(path, L"\\logs")) return false;
    CreateDirectoryW(path, nullptr);
    return true;
}

// The newest two of the earlier dumps kept, so that with this one there are three.
void RemoveOldDumps(const wchar_t* folder)
{
    wchar_t pattern[MAX_PATH] = {};
    if (_snwprintf_s(pattern, MAX_PATH, _TRUNCATE, L"%s\\kmrp-crash-*.dmp", folder) < 0) return;
    static wchar_t names[64][64];
    int count = 0;
    WIN32_FIND_DATAW found;
    HANDLE find = FindFirstFileW(pattern, &found);
    if (find == INVALID_HANDLE_VALUE) return;
    do {
        if (std::wcslen(found.cFileName) < 64 && count < 64) wcscpy_s(names[count++], found.cFileName);
    } while (FindNextFileW(find, &found));
    FindClose(find);
    // The names sort by their date and time: oldest first.
    for (int i = 1; i < count; ++i)
        for (int j = i; j > 0 && std::wcscmp(names[j - 1], names[j]) > 0; --j) {
            wchar_t swap[64];
            wcscpy_s(swap, names[j]); wcscpy_s(names[j], names[j - 1]); wcscpy_s(names[j - 1], swap);
        }
    for (int i = 0; i + 2 < count; ++i) {
        wchar_t path[MAX_PATH];
        if (_snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\%s", folder, names[i]) >= 0) DeleteFileW(path);
    }
}

bool WriteText(const wchar_t* folder)
{
    wchar_t path[MAX_PATH];
    if (_snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\kmrp-crash.log", folder) < 0) return false;
    HANDLE file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(file, &size) && size.QuadPart > 1024 * 1024) {
        CloseHandle(file);
        file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) return false;
    }
    DWORD written = 0;
    const BOOL ok = WriteFile(file, g_text, static_cast<DWORD>(g_length), &written, nullptr);
    CloseHandle(file);
    return ok && written == g_length;
}

// The minidump, with Windows' own dbghelp.dll (never one in the game's folder). The error, or 0.
DWORD WriteDump(const wchar_t* path)
{
    wchar_t dbghelp[MAX_PATH];
    const UINT n = GetSystemDirectoryW(dbghelp, MAX_PATH);
    if (!n || n >= MAX_PATH || _snwprintf_s(dbghelp + n, MAX_PATH - n, _TRUNCATE, L"\\dbghelp.dll") < 0) return ERROR_PATH_NOT_FOUND;
    HMODULE module = LoadLibraryW(dbghelp);
    if (!module) return GetLastError();
    const auto write = reinterpret_cast<decltype(&MiniDumpWriteDump)>(
        reinterpret_cast<void*>(GetProcAddress(module, "MiniDumpWriteDump")));
    if (!write) return ERROR_PROC_NOT_FOUND;
    HANDLE file = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return GetLastError();
    MINIDUMP_EXCEPTION_INFORMATION exception{g_thread, g_info, FALSE};
    const auto full = static_cast<MINIDUMP_TYPE>(MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithUnloadedModules |
                                                 MiniDumpWithThreadInfo);
    BOOL ok = write(GetCurrentProcess(), GetCurrentProcessId(), file, full, &exception, nullptr, nullptr);
    if (!ok) {   // an old dbghelp without the thread information
        SetFilePointer(file, 0, nullptr, FILE_BEGIN);
        SetEndOfFile(file);
        ok = write(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal, &exception, nullptr, nullptr);
    }
    const DWORD error = ok ? 0 : GetLastError();
    CloseHandle(file);
    if (!ok) DeleteFileW(path);
    return ok ? 0 : (error ? error : ERROR_GEN_FAILURE);
}

// The record; with `dumpWanted`, the minidump too. Not on a thread that may hold the loader
// lock: MiniDumpWriteDump then waits for it forever, and the game hangs instead of ending
// (seen in Test-CrashRecord.py's loader-lock case, 2026-11-15).
void RecordOnce(bool dumpWanted)
{
    if (InterlockedExchange(&g_written, 1)) return;
    const EXCEPTION_RECORD& e = *g_info->ExceptionRecord;
    const CONTEXT& c = *g_info->ContextRecord;
    SYSTEMTIME now;
    GetLocalTime(&now);
    g_length = 0;
    char where[400], text[400];
    const std::uintptr_t at = reinterpret_cast<std::uintptr_t>(e.ExceptionAddress);
    Name(at, where, sizeof where);
    Add("==== KMRP crash record, %04u-%02u-%02u %02u:%02u:%02u ====" NL, now.wYear, now.wMonth, now.wDay,
        now.wHour, now.wMinute, now.wSecond);
    Add("The game stopped on %s (%08lX)", ExceptionName(e.ExceptionCode), e.ExceptionCode);
    if ((e.ExceptionCode == EXCEPTION_ACCESS_VIOLATION || e.ExceptionCode == EXCEPTION_IN_PAGE_ERROR) &&
            e.NumberParameters >= 2) {
        const ULONG_PTR kind = e.ExceptionInformation[0];
        Add(", %s 0x%08X", kind == 0 ? "reading" : kind == 1 ? "writing" : kind == 8 ? "running code at" : "touching",
            static_cast<unsigned>(e.ExceptionInformation[1]));
    }
    Add(NL "at 0x%08X  %s" NL, static_cast<unsigned>(at), where);
    AddThread(g_thread);

    HMODULE self = nullptr;
    wchar_t selfPath[MAX_PATH];
    char utf8[MAX_PATH * 3];
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&RecordCrash), &self) && GetModuleFileNameW(self, selfPath, MAX_PATH)) {
        const wchar_t* slash = std::wcsrchr(selfPath, L'\\');
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(self);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(reinterpret_cast<const std::uint8_t*>(self) + dos->e_lfanew);
        Add("KMRP's module: %s at 0x%08X, link stamp %08lX" NL, Utf8(slash ? slash + 1 : selfPath, utf8, sizeof utf8),
            static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(self)), nt->FileHeader.TimeDateStamp);
    }
    if (g_block)
        Add("KMRP's engine block: 0x%08X-0x%08X, which is 0x%08X-0x%08X in KMRP's standalone swkotor.exe" NL,
            static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(g_block)),
            static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(g_block) + g_blockSize - 1), g_blockVa,
            g_blockVa + g_blockSize - 1);
    else
        Add("KMRP's engine block: not applied" NL);
    if (g_replacedBy[0])
        Add("Another module set a crash handler after KMRP's: %s. KMRP took first place back and called it after this record." NL,
            Utf8(g_replacedBy, utf8, sizeof utf8));

    Add(NL "EAX=%08lX EBX=%08lX ECX=%08lX EDX=%08lX ESI=%08lX EDI=%08lX" NL, c.Eax, c.Ebx, c.Ecx, c.Edx, c.Esi, c.Edi);
    Add("EBP=%08lX ESP=%08lX EIP=%08lX EFLAGS=%08lX" NL, c.Ebp, c.Esp, c.Eip, c.EFlags);
    Add("Code at EIP-8:");
    for (int i = -8; i < 16; ++i) {
        const std::uintptr_t byte = static_cast<std::uintptr_t>(c.Eip) + static_cast<std::intptr_t>(i);
        const char* const before = i == 0 ? " [" : i == 1 ? "] " : " ";
        if (Readable(byte, 1)) Add("%s%02X", before, *reinterpret_cast<const std::uint8_t*>(byte));
        else Add("%s??", before);
    }
    Add(NL);
    AddStack(c);
    AddModules();

    wchar_t folder[MAX_PATH], dump[MAX_PATH];
    if (!LogsFolder(folder)) return;
    const bool named = dumpWanted && _snwprintf_s(dump, MAX_PATH, _TRUNCATE, L"%s\\kmrp-crash-%04u%02u%02u-%02u%02u%02u.dmp",
                                                  folder, now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute,
                                                  now.wSecond) >= 0;
    if (named) {
        RemoveOldDumps(folder);
        const wchar_t* slash = std::wcsrchr(dump, L'\\');
        Add(NL "Minidump: %s" NL, Utf8(slash ? slash + 1 : dump, text, sizeof text));
    } else {
        Add(NL "No minidump: the crash came while the loader lock was held (a DLL starting or ending), "
               "where writing one would hang the game" NL);
    }
    Add(NL);
    WriteText(folder);   // before the dump, which takes longer and is likelier to fail
    if (named) {
        if (const DWORD error = WriteDump(dump)) {
            g_length = 0;
            Add("The minidump could not be written: error %lu" NL NL, error);
            WriteText(folder);
        }
    }
}

DWORD WINAPI RecordOnHelper(void*)
{
    __try {
        RecordOnce(true);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return 0;
}

// Whether this thread holds the loader lock, the critical section the PEB points to at +0xA0
// (32-bit Windows, unchanged since XP): a new thread cannot start until it is released.
bool HoldsLoaderLock()
{
    const auto peb = *reinterpret_cast<const std::uintptr_t*>(reinterpret_cast<const std::uint8_t*>(NtCurrentTeb()) + 0x30);
    if (!Readable(peb + 0xA0, 4)) return false;
    const auto* lock = *reinterpret_cast<const RTL_CRITICAL_SECTION* const*>(peb + 0xA0);
    return Readable(reinterpret_cast<std::uintptr_t>(lock), sizeof *lock) &&
           reinterpret_cast<std::uintptr_t>(lock->OwningThread) == GetCurrentThreadId();
}

// The replaced filters not yet called, newest first. One that returns anything but
// EXCEPTION_CONTINUE_SEARCH has dealt with the crash, and the rest are left.
LONG CallReplaced(EXCEPTION_POINTERS* info)
{
    while (g_replacedToCall > 0) {
        const LPTOP_LEVEL_EXCEPTION_FILTER next = g_replaced[--g_replacedToCall];
        if (!next || next == RecordCrash) continue;
        const LONG result = next(info);
        if (result != EXCEPTION_CONTINUE_SEARCH) return result;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

LONG WINAPI RecordCrash(EXCEPTION_POINTERS* info)
{
    const DWORD thread = GetCurrentThreadId();
    if (InterlockedCompareExchange(&g_recording, 1, 0) != 0) {
        // Reached again from this thread: a filter KMRP calls after the record called KMRP's
        // in turn, so the next one down is called. From another: a second crash while the
        // first is recorded; give it time.
        if (thread == g_recordingThread) return CallReplaced(info);
        Sleep(30000);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    g_recordingThread = thread;
    g_replacedToCall = g_replacedCount;
    g_info = info;
    g_thread = thread;
    g_stackBase = reinterpret_cast<std::uintptr_t>(reinterpret_cast<NT_TIB*>(NtCurrentTeb())->StackBase);
    bool recorded = false;
    if (!HoldsLoaderLock()) {
        if (HANDLE helper = CreateThread(nullptr, 256 * 1024, RecordOnHelper, nullptr, 0, nullptr)) {
            recorded = WaitForSingleObject(helper, 30000) == WAIT_OBJECT_0;
            CloseHandle(helper);
        }
    }
    // This thread holds the loader lock, or the helper could not start or did not finish
    // (another thread holding it): the record without the minidump, written here, unless this
    // thread has no stack left to write with.
    if (!recorded && info->ExceptionRecord->ExceptionCode != EXCEPTION_STACK_OVERFLOW) {
        __try {
            RecordOnce(false);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    return CallReplaced(info);
}

// `filter` kept to be called after the record, once, unless it is KMRP's or already kept.
// Past kReplacedSize the newest takes the last place: the record names it either way.
void KeepReplaced(LPTOP_LEVEL_EXCEPTION_FILTER filter)
{
    if (!filter || filter == RecordCrash) return;
    for (LONG i = 0; i < g_replacedCount; ++i)
        if (g_replaced[i] == filter) return;
    if (g_replacedCount < kReplacedSize) g_replaced[g_replacedCount++] = filter;
    else g_replaced[kReplacedSize - 1] = filter;
}

}  // namespace

void KmrpInstallCrashRecord()
{
    if (InterlockedExchange(&g_installed, 1)) return;
    KeepReplaced(SetUnhandledExceptionFilter(RecordCrash));
}

void KmrpKeepCrashRecord()
{
    if (!g_installed) return;
    const LPTOP_LEVEL_EXCEPTION_FILTER current = SetUnhandledExceptionFilter(RecordCrash);
    if (!current || current == RecordCrash) return;
    KeepReplaced(current);
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(current), &module) ||
            !GetModuleFileNameW(module, g_replacedBy, MAX_PATH))
        _snwprintf_s(g_replacedBy, MAX_PATH, _TRUNCATE, L"code at 0x%08X outside any module",
                     static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(current)));
}

void KmrpCrashRecordBlock(const void* block, std::uint32_t size, std::uint32_t standaloneVa)
{
    g_block = static_cast<const std::uint8_t*>(block);
    g_blockSize = size;
    g_blockVa = standaloneVa;
}
