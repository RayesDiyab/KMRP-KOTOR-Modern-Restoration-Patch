#include "K1ControllerBackend.h"
#include "KmrpOptions.h"
#include <SDL3/SDL.h>
#if defined(KMRP_NATIVE_RUNTIME) || defined(KMRP_CONTROLLER_STANDALONE)
#include "K1RuntimeAssets.h"
#endif
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#include <cstdlib>
#include <cstring>

namespace {
#define SDL_FUNCTIONS(X) \
    X(SDL_SetMainReady) X(SDL_SetHint) X(SDL_InitSubSystem) X(SDL_SetGamepadEventsEnabled) \
    X(SDL_SetJoystickEventsEnabled) X(SDL_UpdateGamepads) X(SDL_GetGamepads) \
    X(SDL_OpenGamepad) X(SDL_CloseGamepad) X(SDL_GamepadConnected) \
    X(SDL_GetGamepadAxis) X(SDL_GetGamepadButton) X(SDL_GetGamepadType) \
    X(SDL_GetGamepadVendor) X(SDL_GetGamepadProduct) X(SDL_GetGamepadName)     X(SDL_RumbleGamepad) X(SDL_free)
#define DECLARE(name) decltype(&name) p##name = nullptr;
SDL_FUNCTIONS(DECLARE)
#undef DECLARE

struct Device {
    bool connected = false;
    SDL_JoystickID id = 0;
    SDL_Gamepad* pad = nullptr;
    XINPUT_STATE state{};
    XINPUT_GAMEPAD previous{};
};
Device devices[20]; // four XInput slots, up to sixteen SDL gamepads
int active = -1;
DWORD nextScan = 0;
bool scanned = false, sdlReady = false, attempted = false;
unsigned long generation = 0;
DWORD motorTick = 0;
DWORD motors = 0;
bool motorAccepted = true;

// XInput by name, at run time. Until 2026-10-11 the two calls below were linked
// against xinput.lib, which names xinput1_4.dll: a library of Windows 8 and later,
// so on Windows 7 the controller module could not be loaded at all (issue 41, read
// from the module's import table; no Windows 7 machine was at hand). The same
// library is still the first asked for, so nothing changes where it exists;
// xinput1_3.dll comes with the DirectX runtime, and xinput9_1_0.dll with Windows
// since Vista. From the system folder by its full path, never the cwd or PATH,
// and without LOAD_LIBRARY_SEARCH_SYSTEM32, which an unpatched Windows 7 rejects.
using XInputGetStateFn = DWORD (WINAPI*)(DWORD, XINPUT_STATE*);
using XInputSetStateFn = DWORD (WINAPI*)(DWORD, XINPUT_VIBRATION*);
XInputGetStateFn pXInputGetState = nullptr;
XInputSetStateFn pXInputSetState = nullptr;

// debug-logs=2 (issue 71, 2026-10-27): what Windows itself says about HID devices
// arriving and leaving. SDL's HIDAPI layer rescans only when its hidden window gets
// WM_DEVICECHANGE on the thread that started it (SDL_hidapi.c, ControllerWndProc);
// a DualSense on Bluetooth switched off by Steam's idle timer stayed unseen after it
// came back, the log ending at "SDL lists 0 gamepad(s)". This asks Windows directly
// with CM_Register_Notification (what SDL's own Windows joystick driver uses since
// 2021), so the log shows whether Windows announced the pad again at all. Event
// driven: Windows calls back on its own thread, which only counts and keeps the
// device's path; the game's poll writes the line. Types written out here, as SDL
// does, because cfgmgr32.h hides them below Windows 8 and the module also loads on
// Windows 7, where cfgmgr32 has no such call and nothing is registered.
struct CmNotifyFilter {
    DWORD cbSize, Flags;
    int FilterType; // 0: a device interface class
    DWORD Reserved;
    union { GUID ClassGuid; WCHAR InstanceId[200]; } u;
};
struct CmNotifyEventData {
    int FilterType;
    DWORD Reserved;
    GUID ClassGuid;
    WCHAR SymbolicLink[1];
};
using CmCallback = DWORD (CALLBACK*)(HANDLE, PVOID, int, CmNotifyEventData*, DWORD);
using CmRegisterFn = DWORD (WINAPI*)(CmNotifyFilter*, PVOID, CmCallback, HANDLE*);
volatile LONG hidArrived = 0, hidRemoved = 0;
SRWLOCK hidLock = SRWLOCK_INIT;
char hidLast[128] = {};
DWORD sdlThread = 0;

DWORD CALLBACK HidChanged(HANDLE, PVOID, int action, CmNotifyEventData* data, DWORD)
{
    if (action != 0 && action != 1) return ERROR_SUCCESS; // arrival, removal
    char name[128] = {};
    if (data) {
        int n = 0;
        for (const WCHAR* c = data->SymbolicLink; *c && n < 127; ++c) name[n++] = *c < 128 ? static_cast<char>(*c) : '?';
    }
    AcquireSRWLockExclusive(&hidLock);
    strcpy_s(hidLast, name);
    ReleaseSRWLockExclusive(&hidLock);
    InterlockedIncrement(action == 0 ? &hidArrived : &hidRemoved);
    return ERROR_SUCCESS;
}

void WatchHidDevices()
{
    HMODULE cm = LoadLibraryExW(L"cfgmgr32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    const auto reg = cm ? reinterpret_cast<CmRegisterFn>(GetProcAddress(cm, "CM_Register_Notification")) : nullptr;
    if (!reg) {
        ControllerLogK1("Windows HID notifications: not available here");
        return;
    }
    CmNotifyFilter filter{};
    filter.cbSize = sizeof(filter);
    filter.u.ClassGuid = {0x4D1E55B2, 0xF16F, 0x11CF, {0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}}; // HID
    HANDLE handle = nullptr;
    const DWORD result = reg(&filter, nullptr, HidChanged, &handle);
    char line[96];
    wsprintfA(line, "Windows HID notifications: %s (%lu)", result == 0 ? "registered" : "FAILED", result);
    ControllerLogK1(line);
}

// The poll's side: a line whenever Windows reported a HID device arriving or leaving
// since the last poll, with the thread that polls and the one SDL was started on.
void ReportHidChanges()
{
    static LONG seenArrived = 0, seenRemoved = 0;
    const LONG arrived = hidArrived, removed = hidRemoved;
    if (arrived == seenArrived && removed == seenRemoved) return;
    seenArrived = arrived;
    seenRemoved = removed;
    char last[128];
    AcquireSRWLockShared(&hidLock);
    strcpy_s(last, hidLast);
    ReleaseSRWLockShared(&hidLock);
    char line[320];
    wsprintfA(line, "Windows: HID devices arrived %ld, removed %ld so far; last %s; polled on thread %lu, SDL started on %lu",
              arrived, removed, last, GetCurrentThreadId(), sdlThread);
    ControllerLogK1(line);
}

void InitXInput()
{
    static bool tried = false;
    if (tried) return;
    tried = true;
    wchar_t folder[MAX_PATH];
    const UINT length = GetSystemDirectoryW(folder, MAX_PATH);
    if (!length || length + 20 >= MAX_PATH) return;
    static const wchar_t* const names[] = { L"\\xinput1_4.dll", L"\\xinput1_3.dll", L"\\xinput9_1_0.dll" };
    for (const wchar_t* name : names) {
        wchar_t path[MAX_PATH];
        wcscpy_s(path, folder);
        wcscat_s(path, name);
        const HMODULE library = LoadLibraryW(path);
        if (!library) continue;
        pXInputGetState = reinterpret_cast<XInputGetStateFn>(GetProcAddress(library, "XInputGetState"));
        pXInputSetState = reinterpret_cast<XInputSetStateFn>(GetProcAddress(library, "XInputSetState"));
        if (pXInputGetState && pXInputSetState) return;
        pXInputGetState = nullptr;
        pXInputSetState = nullptr;
        FreeLibrary(library);
    }
}

void InitSdl()
{
    if (attempted) return;
    attempted = true;
    // Resolve only our owned adjacent library, never a DLL from the cwd/PATH.
    HMODULE self = nullptr;
    wchar_t path[MAX_PATH];
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&InitSdl), &self)) return;
    DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash || slash - path + 16 >= MAX_PATH) return;
    if (!KmrpSetFileName(path, slash, L"kmrp-sdl3.dll")) return;
    HMODULE lib = LoadLibraryExW(path, nullptr,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    // Under KOTOR Patch Manager's runtime -- KPM's own or the one KMRP's installer
    // installs -- this module sits in the patches folder, and KMRP's installer puts
    // SDL beside the game. Still an owned, absolute path -- never the cwd or PATH.
    if (!lib) {
        length = GetModuleFileNameW(nullptr, path, MAX_PATH);
        slash = (length && length < MAX_PATH) ? wcsrchr(path, L'\\') : nullptr;
        if (slash && slash - path + 16 < MAX_PATH) {
            if (!KmrpSetFileName(path, slash, L"kmrp-sdl3.dll")) return;
            lib = LoadLibraryExW(path, nullptr,
                LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        }
    }
#if defined(KMRP_NATIVE_RUNTIME) || defined(KMRP_CONTROLLER_STANDALONE)
    // The standalone module has no installer to put SDL beside the game: it carries
    // the library and unpacks it with its other files. Still an owned, absolute path.
    if (!lib) {
        const std::wstring cached = KmrpRuntimeAssetDirectory() + L"\\kmrp-sdl3.dll";
        if (cached.size() < MAX_PATH) {
            lib = LoadLibraryExW(cached.c_str(), nullptr,
                LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        }
    }
#endif
    if (!lib) return; // Xbox remains available if SDL is absent or rejected.
    // All or none: a library missing one function leaves no pointer into it once it is freed
    // (audit F-14). Every call is behind sdlReady as well, which stays false then.
    bool resolved = true;
#define RESOLVE(name) p##name = reinterpret_cast<decltype(&name)>(GetProcAddress(lib, #name)); resolved = resolved && p##name;
#define CLEAR(name) p##name = nullptr;
    SDL_FUNCTIONS(RESOLVE)
    if (!resolved) {
        SDL_FUNCTIONS(CLEAR)
        FreeLibrary(lib);
        return;
    }
#undef CLEAR
#undef RESOLVE
    pSDL_SetHint(SDL_HINT_TIMER_RESOLUTION, "0");
    pSDL_SetHint(SDL_HINT_XINPUT_ENABLED, "0");
    pSDL_SetHint(SDL_HINT_JOYSTICK_RAWINPUT, "0");
    pSDL_SetHint(SDL_HINT_JOYSTICK_DIRECTINPUT, "0");
    pSDL_SetHint(SDL_HINT_JOYSTICK_WGI, "0");
    pSDL_SetHint(SDL_HINT_JOYSTICK_GAMEINPUT, "0");
    // SDL owns no window here. KMRP filters focus against the game's process.
    pSDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    pSDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_XBOX, "0");
    pSDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "1");
    pSDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAM, "1");
    pSDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_STEAMDECK, "1");
    pSDL_SetHint(SDL_HINT_JOYSTICK_ENHANCED_REPORTS, "auto");
    pSDL_SetMainReady();
    sdlReady = pSDL_InitSubSystem(SDL_INIT_GAMEPAD);
    if (sdlReady) {
        // No SDL window or message pump; the engine owns both. State polling
        // needs neither an event queue nor a timer-resolution request.
        pSDL_SetGamepadEventsEnabled(false);
        pSDL_SetJoystickEventsEnabled(false);
        sdlThread = GetCurrentThreadId();
        if (KmrpDebugLevel() >= 2) {
            char line[64];
            wsprintfA(line, "SDL started on thread %lu", sdlThread);
            ControllerLogK1(line);
            WatchHidDevices();
        }
    }
}

SHORT UpPositive(Sint16 value)
{
    return value == -32768 ? 32767 : static_cast<SHORT>(-value);
}

void ReadSdl(Device& d)
{
    XINPUT_GAMEPAD& g = d.state.Gamepad;
    g = {};
    // SDL buttons are positions, not printed letters. Do not swap Nintendo
    // a second time here; glyph selection already maps these positions.
    const SDL_GamepadButton buttons[] = {
        SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN,
        SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
        SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_BACK,
        SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
        SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
        SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST,
        SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH
    };
    const WORD masks[] = {1,2,4,8,16,32,64,128,256,512,4096,8192,16384,32768};
    for (int i = 0; i < 14; ++i)
        if (pSDL_GetGamepadButton(d.pad, buttons[i])) g.wButtons |= masks[i];
    g.sThumbLX = pSDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_LEFTX);
    g.sThumbLY = UpPositive(pSDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_LEFTY));
    g.sThumbRX = pSDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_RIGHTX);
    g.sThumbRY = UpPositive(pSDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_RIGHTY));
    const int lt = pSDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    const int rt = pSDL_GetGamepadAxis(d.pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    g.bLeftTrigger = static_cast<BYTE>(lt > 0 ? lt * 255 / 32767 : 0);
    g.bRightTrigger = static_cast<BYTE>(rt > 0 ? rt * 255 / 32767 : 0);
}

bool Activity(const XINPUT_GAMEPAD& g, const XINPUT_GAMEPAD& prev)
{
    if (g.wButtons & ~prev.wButtons) return true;
    if ((g.bLeftTrigger > 30 && prev.bLeftTrigger <= 30) ||
        (g.bRightTrigger > 30 && prev.bRightTrigger <= 30)) return true;
    const SHORT axes[] = {g.sThumbLX,g.sThumbLY,g.sThumbRX,g.sThumbRY};
    const SHORT old[] = {prev.sThumbLX,prev.sThumbLY,prev.sThumbRX,prev.sThumbRY};
    for (int i=0; i<4; ++i)
        if (std::abs(static_cast<int>(axes[i])) > 8000 &&
            (std::abs(static_cast<int>(old[i])) <= 8000 ||
             std::abs(static_cast<int>(axes[i])-old[i]) > 4000)) return true;
    return false;
}

// Nothing pressed and both sticks near the centre, by Activity's own thresholds.
bool Idle(const XINPUT_GAMEPAD& g)
{
    if (g.wButtons || g.bLeftTrigger > 30 || g.bRightTrigger > 30) return false;
    const SHORT axes[] = {g.sThumbLX,g.sThumbLY,g.sThumbRX,g.sThumbRY};
    for (SHORT axis : axes)
        if (std::abs(static_cast<int>(axis)) > 8000) return false;
    return true;
}

// One pad can be here twice: as an XInput pad and, through SDL, as the device
// behind it. A translator that leaves the real pad visible does that (PadForge,
// DS4Windows, reWASD), and so can Steam Input. Until 2026-10-11 whichever of the
// two showed new activity became the pad read, at once, and every change blanks
// the input for a frame, restarts rumble and changes the button pictures. Measured
// that day with PadForge presenting an Xbox pad as a Steam Controller: 77 changes
// of family in 202 seconds of play, walking in stutters, against none in two
// sessions with the Xbox pad alone (kmrp-native-joystick.log, gly=).
//
// So another pad takes over only when the one being read has been at rest, and
// stays at rest for kTakeOverMs after the other moved: the second view of the same
// pad moves with the first and never qualifies, and a pad really picked up instead
// waits that long, once.
constexpr DWORD kTakeOverMs = 80;
int pending = -1;
DWORD pendingTick = 0;
DWORD heldTick = 0;

// For the debug log: every pad there is and which one is read, written whenever
// either changes. An XInput pad is "x" and its slot; one of SDL's is "s", its place,
// its USB vendor and product, SDL's type for it and the name SDL gives it.
void ReportPads(const char* why)
{
    if (!KmrpDebugLogs()) return;
    char line[512];
    int at = wsprintfA(line, "pads, %s: reading %d;", why, active);
    for (int i=0; i<20 && at < 400; ++i) {
        const Device& d = devices[i];
        if (!d.connected) continue;
        if (i < 4) { at += wsprintfA(line + at, " x%d", i); continue; }
        const char* name = d.pad ? pSDL_GetGamepadName(d.pad) : nullptr;
        char shortName[32] = {};
        if (name) strncpy_s(shortName, name, _TRUNCATE);
        at += wsprintfA(line + at, " s%d=%04X:%04X type %d \"%s\"", i,
                        d.pad ? pSDL_GetGamepadVendor(d.pad) : 0, d.pad ? pSDL_GetGamepadProduct(d.pad) : 0,
                        d.pad ? static_cast<int>(pSDL_GetGamepadType(d.pad)) : 0, shortName);
    }
    ControllerLogK1(line);
}

bool Rumble(int index, WORD low, WORD high)
{
    if (index < 0 || !devices[index].connected) return false;
    if (index < 4) {
        XINPUT_VIBRATION v = {low, high};
        InitXInput();
        return pXInputSetState && pXInputSetState(index, &v) == ERROR_SUCCESS;
    }
    // Finite lease: SDL stops the motors if game polling stalls or exits.
    return pSDL_RumbleGamepad(devices[index].pad, low, high, 1500);
}
}

// The game in front when it starts.
//
// The pad is read only while a window of the game is the foreground one (below), as
// the keyboard is by Windows itself. Windows does not always make a newly started
// program's window the foreground one: where the program that started it did not
// hand the foreground over, the game drew its intro movies full screen and was not
// in front. Measured 2026-10-09, the scratch game started by a script: full screen
// for 45 seconds with another program's window the foreground one throughout, and
// the maintainer reported the same from play (the pad would not skip a movie until
// the mouse had been clicked, "like the window isnt focused but its fullscreen").
//
// So, until the game has been in front once and for its first 20 seconds only, its
// visible window is brought to the front. Never after that: a player who switches
// away is left alone. The thread is attached to the foreground window's for the
// call, which is what lets a window that is not in front bring itself there.
BOOL CALLBACK FindGameWindowK1(HWND window, LPARAM result)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    RECT rect{};
    if (pid != GetCurrentProcessId() || !IsWindowVisible(window) || GetWindow(window, GW_OWNER) ||
        !GetClientRect(window, &rect) || rect.right < 320 || rect.bottom < 240) return TRUE;
    *reinterpret_cast<HWND*>(result) = window;
    return FALSE;
}

void TakeForegroundAtStartK1(bool focused)
{
    static bool done = false;
    static DWORD first = 0, next = 0;
    if (done) return;
    if (focused) { done = true; return; }
    const DWORD now = GetTickCount();
    if (!first) first = now ? now : 1;
    if (now - first > 20000) { done = true; return; }
    if (static_cast<LONG>(now - next) < 0) return;
    next = now + 500;
    HWND ours = nullptr;
    EnumWindows(FindGameWindowK1, reinterpret_cast<LPARAM>(&ours));
    if (!ours || IsIconic(ours)) return;
    HWND front = GetForegroundWindow();
    const DWORD frontThread = front ? GetWindowThreadProcessId(front, nullptr) : 0, here = GetCurrentThreadId();
    const bool attached = frontThread && frontThread != here && AttachThreadInput(here, frontThread, TRUE);
    BringWindowToTop(ours);
    SetForegroundWindow(ours);
    if (attached) AttachThreadInput(here, frontThread, FALSE);
}

// SDL is started on the game's main thread, from the module's first hook (issue 71,
// 2026-10-27). SDL's HIDAPI layer learns that a pad came back only from WM_DEVICECHANGE
// sent to a hidden window it makes on the thread that starts it (SDL_hidapi.c,
// ControllerWndProc), and that message is handled only while that thread handles
// messages. Until now SDL started on whichever thread read the pad first: the movie
// worker (CExoMoviePlayerInternal::ThreadProc, 0x00405B30) during the intro, which
// handles messages only while a movie plays and otherwise waits on an event. So a
// DualSense on Bluetooth switched off by Steam's idle timer was never seen again:
// Windows reported it removed and arrived again, SDL kept listing 0 pads (the
// maintainer's Steam game, measured with debug-logs=2). The main thread handles
// messages all session, so SDL's own notification works as designed.
void StartControllerSdlK1()
{
    InitSdl();
}

bool ReadControllerK1(XINPUT_STATE& state)
{
    InitXInput();
    InitSdl();
    DWORD foregroundPid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &foregroundPid);
    TakeForegroundAtStartK1(foregroundPid == GetCurrentProcessId());
    foregroundPid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &foregroundPid);
    const bool focused = foregroundPid == GetCurrentProcessId();
    const DWORD now = GetTickCount();
    const bool scan = !scanned || static_cast<LONG>(now - nextScan) >= 0;
    if (sdlReady) pSDL_UpdateGamepads();
    if (sdlReady && KmrpDebugLevel() >= 2) ReportHidChanges();
    if (scan) {
        scanned = true;
        nextScan = now + 1000;
        if (sdlReady) {
            int count = 0;
            SDL_JoystickID* ids = pSDL_GetGamepads(&count);
            // debug-logs=2: what SDL lists, each time the list changes, so a pad that
            // comes back and is not seen (issue 54) shows which side missed it.
            if (KmrpDebugLevel() >= 2) {
                static int lastCount = -1;
                static SDL_JoystickID lastFirst = 0;
                const SDL_JoystickID first = ids && count > 0 ? ids[0] : 0;
                if (count != lastCount || first != lastFirst) {
                    lastCount = count;
                    lastFirst = first;
                    char line[96];
                    wsprintfA(line, "SDL lists %d gamepad(s), first id %lu", count,
                              static_cast<unsigned long>(first));
                    ControllerLogK1(line);
                }
            }
            for (int j=0; ids && j<count; ++j) {
                int empty = -1;
                bool found = false;
                for (int i=4; i<20; ++i) {
                    if (devices[i].pad && devices[i].id == ids[j]) found = true;
                    if (!devices[i].pad && empty < 0) empty = i;
                }
                if (!found && empty >= 0) {
                    devices[empty].pad = pSDL_OpenGamepad(ids[j]);
                    devices[empty].id = ids[j];
                    if (KmrpDebugLevel() >= 2) {
                        char line[96];
                        wsprintfA(line, "SDL gamepad id %lu opened in slot %d: %s",
                                  static_cast<unsigned long>(ids[j]), empty,
                                  devices[empty].pad ? "yes" : "FAILED");
                        ControllerLogK1(line);
                    }
                }
            }
            pSDL_free(ids);
        }
    }
    int chosen = active;
    int other = -1;
    bool activeMoved = false;
    for (int i=0; i<20; ++i) {
        Device& d = devices[i];
        if (i < 4) {
            if (d.connected || scan)
                d.connected = pXInputGetState && pXInputGetState(i, &d.state) == ERROR_SUCCESS;
        } else if (d.pad) {
            d.connected = pSDL_GamepadConnected(d.pad);
            if (d.connected) ReadSdl(d);
            else {
                pSDL_CloseGamepad(d.pad);
                d.pad = nullptr;
                d.previous = {};
            }
        }
        if (focused && d.connected && Activity(d.state.Gamepad, d.previous)) {
            if (i == active) activeMoved = true;
            else other = i;
        }
        d.previous = d.connected ? d.state.Gamepad : XINPUT_GAMEPAD{};
    }
    const bool activeHeld = active >= 0 && devices[active].connected &&
        (activeMoved || !Idle(devices[active].state.Gamepad));
    if (activeHeld && focused) heldTick = now ? now : 1;
    if (active < 0 || !devices[active].connected) {
        // Nothing is being read: the pad that moved, else the first one there.
        pending = -1;
        chosen = other;
    } else if (activeHeld) {
        pending = -1;                   // the same pad seen a second time, or a second pad waiting
    } else if (other >= 0 && pending != other) {
        pending = other;
        pendingTick = now;
    }
    const char* why = "pads came or went";
    if (active < 0) why = "the first pad";
    else if (!devices[active].connected) why = "the pad read went away";
    if (pending >= 0) {
        if (!devices[pending].connected) pending = -1;
        else if (now - pendingTick >= kTakeOverMs) {
            chosen = pending; pending = -1;
            why = "another pad moved while this one was at rest";
        }
    }
    if (chosen < 0 || !devices[chosen].connected) {
        // SDL's before XInput's: where one pad is here both ways, SDL's is the
        // device itself and names it, and XInput's is the copy.
        chosen = -1;
        for (int i=4; i<20; ++i) if (devices[i].connected) { chosen=i; break; }
        for (int i=0; i<4 && chosen<0; ++i) if (devices[i].connected) chosen=i;
    }
    // The pads there are, as one number, so a change of any of them is reported once.
    unsigned present = 0;
    for (int i=0; i<20; ++i) if (devices[i].connected) present |= 1u << i;
    static unsigned reported = 0;
    static int reportedActive = -2;
    const bool changed = present != reported || chosen != reportedActive;
    reported = present;
    reportedActive = chosen;
    if (chosen != active) {
        Rumble(active, 0, 0);
        active = chosen;
        ReportPads(why);
        motors = 0;
        motorAccepted = true;
        ++generation;
        // Release old-device edges before exposing a new device's held input.
        state = {};
        return active >= 0;
    }
    if (changed) ReportPads(why);
    if (!focused && motors) {
        Rumble(active, 0, 0);
        motors = 0;
    }
    // debug-logs=2: the pad read, each time anything on it changes.
    if (KmrpDebugLevel() >= 2 && active >= 0 && focused) {
        static XINPUT_GAMEPAD last{};
        const XINPUT_GAMEPAD& g = devices[active].state.Gamepad;
        if (std::memcmp(&g, &last, sizeof g) != 0) {
            last = g;
            char line[160];
            wsprintfA(line, "pad %d L=%d,%d R=%d,%d buttons=%04X triggers=%d,%d", active, g.sThumbLX, g.sThumbLY,
                      g.sThumbRX, g.sThumbRY, g.wButtons, g.bLeftTrigger, g.bRightTrigger);
            ControllerLogK1(line);
        }
    }
    state = focused && active >= 0 ? devices[active].state : XINPUT_STATE{};
    return active >= 0;
}

int ControllerXInputSlotK1() { return active >= 0 && active < 4 ? active : -1; }
// A Steam Controller or Steam Deck is among SDL's pads and the pad read is being
// held right now (300 ms). Those pads also type and move the pointer by themselves
// ("lizard mode") unless something turns that off; see KmrpNoteKeyboardK1.
bool ControllerTypesByItselfK1()
{
    if (!sdlReady || heldTick == 0 || GetTickCount() - heldTick >= 300) return false;
    for (int i=4; i<20; ++i)
        if (devices[i].connected && devices[i].pad && pSDL_GetGamepadVendor(devices[i].pad) == 0x28de) return true;
    return false;
}
unsigned long ControllerGenerationK1() { return generation; }
int ControllerSdlFamilyK1()
{
    if (active < 4) return -1;
    SDL_Gamepad* pad = devices[active].pad;
    if (pSDL_GetGamepadVendor(pad) == 0x28de) return 3;
    switch (pSDL_GetGamepadType(pad)) {
    case SDL_GAMEPAD_TYPE_PS3: case SDL_GAMEPAD_TYPE_PS4: case SDL_GAMEPAD_TYPE_PS5: return 1;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return 2;
    default: return 0;
    }
}
bool SetControllerRumbleK1(WORD low, WORD high)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId()) low = high = 0;
    const DWORD value = (static_cast<DWORD>(low) << 16) | high;
    const DWORD now = GetTickCount();
    if (value == motors && !((!motorAccepted || (active >= 4 && value)) &&
                            now - motorTick >= 1000)) return false;
    motorAccepted = Rumble(active, low, high);
    motors = value;
    motorTick = now;
    return motorAccepted;
}
