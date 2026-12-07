// Display Mode: Fullscreen, Borderless Window or Windowed, chosen on Advanced Graphics
// (issue 95; the maintainer, 2026-12-07: an arrow row like Anti-aliasing's, between
// Anisotropy and Frame Buffer Effects).
//
// What the game has (read in the GOG 1.03 executable, 2026-12-07):
// - No such option in any menu. Windowed play is two keys in swkotor.ini's
//   [Graphics Options]: AllowWindowedMode (read once at start into 0x007A3A30, 0x005F873F)
//   and FullScreen (0x005F8E44). Without AllowWindowedMode=1 the game is always full screen.
// - Its window is framed: the render setup gives a windowed game the style 0x02CF0000
//   (title bar, frame, system menu: `mov esi, 0x02CF0000` at 0x0044DC0C) and a full-screen
//   one 0x82000000.
// - The mode switch (CClientExoAppInternal::SetVideoMode, 0x005F1830) makes a window only
//   when the size is smaller than the desktop in both directions (0x005F198A); at the
//   desktop's own size, the size a player wants, it went full screen anyway.
//
// So KMRP keeps the mode in the game's own keys, plus one of its own for Borderless
// ([KMRP Display] Borderless=1 beside FullScreen=0 and AllowWindowedMode=1; without KMRP that
// is the game's framed window). The style's immediate at 0x0044DC0D is written for the mode
// (0x90000000, WS_POPUP | WS_VISIBLE, for Borderless: the bytes KOTOR Patch Manager's
// Borderless Fullscreen writes into the executable, which a Steam copy cannot take), the
// desktop-size test is skipped by the patch's hook at 0x005F1956, and in Borderless every
// mode switch takes the desktop's size (KmrpDisplayModeSizeK1, from KmrpModeSwitchK1).
//
// The row: the Anisotropy row's three buttons cloned below it, the three checkboxes under it
// moved down one row, laid out again every GUI frame from the live screen's rectangles, so it
// follows every skin and resolution. Its value changes only on the screen; OK applies it
// through the game's own mode switch, as choosing a resolution does, and Cancel forgets it, as
// the game's own rows. Default leaves it, as it leaves the resolution.
#include "K1DisplayMode.h"
#include "K1EngineAddresses.h"
#include "K1EngineMemory.h"
#include "K1Rect.h"
#include "K1RuntimeAssets.h"
#include "K1RuntimeEngine.h"
#include "K1RuntimeLayout.h"
#include "K1RuntimeResolution.h"
#include "KmrpOptions.h"
#include <cstdio>
#include <cstring>
#include <map>

namespace {
enum Mode { Fullscreen, Borderless, Windowed, ModeCount };
const char* const kNames[ModeCount] = {"Fullscreen", "Borderless Window", "Windowed"};
const char* const kDescription =
    "Fullscreen: the game takes over the screen and can change its resolution.\n\n"
    "Borderless Window: a window without a frame that covers the whole screen, always at "
    "the desktop's resolution. Alt-Tab to other programs is quicker.\n\n"
    "Windowed: a window with a title bar, at the resolution chosen in Graphics Options.\n\n"
    "The change is made when you press OK.";

// The render setup's `mov esi, <style>` for a windowed game, and the style each mode puts there.
constexpr std::uintptr_t kStyleSite = 0x0044DC0C;
constexpr DWORD kFramed = 0x02CF0000, kBorderless = 0x90000000;
constexpr std::uintptr_t kWindowedAllowed = 0x007A3A30;   // AllowWindowedMode, as read at start
constexpr std::uintptr_t kSetVideoMode = 0x005F1830;      // __thiscall (internal, mode, flags), ret 8
constexpr unsigned kVideoModeIndex = 0x1A0;               // CClientExoAppInternal's current mode
// CSWGuiOptionsGraphicsAdvanced (its constructor, 0x006E16E0): the Anisotropy row, the three
// checkboxes under it, the description label and the Cancel flag.
constexpr unsigned kAnisotropy = 0x0DE0, kAnisotropyLower = 0x0FA4, kAnisotropyRaise = 0x1168;
constexpr unsigned kAntiAlias = 0x132C;
constexpr unsigned kChecks[3] = {0x05C4, 0x0878, 0x0B2C};   // Frame Buffer Effects, Soft Shadows, V-Sync
constexpr unsigned kDescriptionLabel = 0x64, kDiscard = 0x232C;
constexpr unsigned long kSizedLike = 0xBB63;   // Anti-aliasing's description, the tallest the box shows
constexpr std::uintptr_t kInputSlot = K1_OPTIONS_GRAPHICS_ADVANCED_PANEL_VTABLE + 0x3C;
constexpr std::uintptr_t kGameInput = 0x006E01C0;           // the screen's own HandleInputEvent

Mode g_mode = Fullscreen;   // the mode the game is in

bool IniPath(wchar_t (&path)[MAX_PATH]) { return KmrpGamePath(path, L"swkotor.ini"); }

// The style operand at the site, or 0 when the instruction is not there to read (a Steam
// copy's code before its wrapper has unpacked it, or another patch's code).
DWORD StyleAtSite()
{
    const auto* site = reinterpret_cast<const unsigned char*>(kStyleSite);
    MEMORY_BASIC_INFORMATION info{};
    if (!VirtualQuery(site, &info, sizeof info) || info.State != MEM_COMMIT ||
        (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || site[0] != 0xBE) return 0;
    DWORD style = 0;
    std::memcpy(&style, site + 1, 4);
    return style;
}

Mode ReadMode()
{
    wchar_t ini[MAX_PATH];
    if (!IniPath(ini)) return Fullscreen;
    const bool full = GetPrivateProfileIntW(L"Graphics Options", L"FullScreen", 1, ini) != 0;
    const bool allowed = GetPrivateProfileIntW(L"Graphics Options", L"AllowWindowedMode", 0, ini) != 0;
    if (full || !allowed) return Fullscreen;
    const int borderless = static_cast<int>(GetPrivateProfileIntW(L"KMRP Display", L"Borderless", -1, ini));
    if (borderless >= 0) return borderless ? Borderless : Windowed;
    // No key of KMRP's yet: a game whose executable already holds the borderless style (KOTOR
    // Patch Manager's Borderless Fullscreen writes it there) was playing borderless, and stays so.
    // Read at start, before WriteStyle has touched the site.
    return StyleAtSite() == kBorderless ? Borderless : Windowed;
}

// Only the keys whose value differs are written, so a game already in this mode keeps its
// file as it was.
void WriteMode(Mode mode)
{
    wchar_t ini[MAX_PATH];
    if (!IniPath(ini)) return;
    const auto put = [&](const wchar_t* section, const wchar_t* key, int value, int absent) {
        if (static_cast<int>(GetPrivateProfileIntW(section, key, absent, ini)) == value) return;
        WritePrivateProfileStringW(section, key, value ? L"1" : L"0", ini);
    };
    put(L"Graphics Options", L"FullScreen", mode == Fullscreen, 1);
    put(L"Graphics Options", L"AllowWindowedMode", mode != Fullscreen, 0);
    put(L"KMRP Display", L"Borderless", mode == Borderless, 0);
}

void Log(const char* text)
{
    char line[240];
    std::snprintf(line, sizeof line, "[KMRP] display mode: %s", text);
    KmrpRuntimeLog(line);
}

// The style immediate, written only over the game's own instruction or over a style this
// module wrote: anything else (another patch's) is left, and said.
bool WriteStyle(Mode mode)
{
    auto* site = reinterpret_cast<unsigned char*>(kStyleSite);
    const DWORD now = StyleAtSite();
    if (!now) return false;
    if (now != kFramed && now != kBorderless) {
        static bool said = false;
        if (!said) { said = true; Log("the window style at 0x0044DC0C is another patch's; left as it is"); }
        return false;
    }
    const DWORD style = mode == Borderless ? kBorderless : kFramed;
    if (now == style) return true;
    DWORD old = 0;
    if (!VirtualProtect(site, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    std::memcpy(site + 1, &style, 4);
    VirtualProtect(site, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), site, 5);
    return true;
}

// The desktop's own size, as Windows keeps it: while the game is full screen at another
// size, the current mode is the game's, not the desktop's.
bool DesktopSize(int& width, int& height)
{
    DEVMODEW mode{};
    mode.dmSize = sizeof mode;
    if (!EnumDisplaySettingsW(nullptr, ENUM_REGISTRY_SETTINGS, &mode) &&
        !EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode)) return false;
    width = static_cast<int>(mode.dmPelsWidth);
    height = static_cast<int>(mode.dmPelsHeight);
    return KmrpRuntimeDimensions(width, height) && KmrpRuntimeAssetsCovers(width, height);
}

void* ClientInternal()
{
    void* const root = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    if (!IsReadableK1(root, 8)) return nullptr;
    void* const app = At<void*>(root, 4);
    if (!IsReadableK1(app, 8)) return nullptr;
    void* const internal = At<void*>(app, 4);
    return IsReadableK1(internal, kVideoModeIndex + 4) ? internal : nullptr;
}

// The display's mode, by index as the mode switch takes it, for the size and rate chosen in
// Graphics Options (swkotor.ini, which the Resolution dialog writes); in Borderless the
// desktop's. The index the game keeps (+0x1A0) cannot be used: it is the 640x480 mode of the
// start movies, which the switch back from them (0x00403DE0) never updates, and a Fullscreen
// switch on it put the display at 640x480 (play-tested 2026-12-07).
DWORD ModeIndex(Mode mode)
{
    wchar_t ini[MAX_PATH];
    int width = 0, height = 0, rate = 0;
    if (mode == Borderless) {
        DEVMODEW desktop{};
        desktop.dmSize = sizeof desktop;
        if (EnumDisplaySettingsW(nullptr, ENUM_REGISTRY_SETTINGS, &desktop)) {
            width = static_cast<int>(desktop.dmPelsWidth);
            height = static_cast<int>(desktop.dmPelsHeight);
            rate = static_cast<int>(desktop.dmDisplayFrequency);
        }
    } else if (IniPath(ini)) {
        width = static_cast<int>(GetPrivateProfileIntW(L"Graphics Options", L"Width", 0, ini));
        height = static_cast<int>(GetPrivateProfileIntW(L"Graphics Options", L"Height", 0, ini));
        rate = static_cast<int>(GetPrivateProfileIntW(L"Graphics Options", L"RefreshRate", 0, ini));
    }
    if (width <= 0 || height <= 0) {
        width = *reinterpret_cast<const int*>(K1_SCREEN_WIDTH);
        height = *reinterpret_cast<const int*>(K1_SCREEN_HEIGHT);
    }
    DWORD sized = 0xFFFFFFFFu;
    DEVMODEA each{};
    each.dmSize = sizeof each;
    for (DWORD i = 0; EnumDisplaySettingsA(nullptr, i, &each); ++i) {
        if (each.dmBitsPerPel != 32 || static_cast<int>(each.dmPelsWidth) != width ||
            static_cast<int>(each.dmPelsHeight) != height) continue;
        if (rate > 0 && static_cast<int>(each.dmDisplayFrequency) == rate) return i;
        if (sized == 0xFFFFFFFFu || (rate <= 0 && each.dmDisplayFrequency == 60)) sized = i;
    }
    return sized;
}

// The windows as the switch left them, for the log.
void LogWindows()
{
    char line[200];
    for (const std::uintptr_t slot : {K1_OUTER_WINDOW, K1_MAIN_WINDOW}) {
        const HWND window = *reinterpret_cast<const HWND*>(slot);
        RECT rect{};
        if (!window || !GetWindowRect(window, &rect)) continue;
        std::snprintf(line, sizeof line, "window %p style %08lX at (%ld, %ld) size %ldx%ld", static_cast<void*>(window),
                      static_cast<unsigned long>(GetWindowLongW(window, GWL_STYLE)), rect.left, rect.top,
                      rect.right - rect.left, rect.bottom - rect.top);
        Log(line);
    }
}

// The game's own mode switch, for the mode it is already in: its "same mode" test is passed by
// forgetting the mode first. It gives the size to the GUI, lays the screens out again and makes
// the window afresh, as choosing a resolution does.
void Apply(Mode mode)
{
    void* const internal = ClientInternal();
    if (!internal) { Log("no game to switch"); return; }
    const DWORD index = ModeIndex(mode);
    if (index == 0xFFFFFFFFu) { Log("the display has no mode of the chosen size; nothing switched"); return; }
    const Mode was = g_mode;
    g_mode = mode;
    WriteMode(mode);
    WriteStyle(mode);
    *reinterpret_cast<int*>(kWindowedAllowed) = mode != Fullscreen;
    At<DWORD>(internal, kVideoModeIndex) = 0xFFFFFFFFu;
    const int switched = EngineFn<int(__thiscall*)(void*, DWORD, unsigned char)>(kSetVideoMode)(
        internal, index, static_cast<unsigned char>(mode == Fullscreen ? 2 : 1));
    char line[200];
    std::snprintf(line, sizeof line, "%s to %s (mode %lu, %dx%d, %s)", kNames[was], kNames[mode], index,
                  *reinterpret_cast<const int*>(K1_SCREEN_WIDTH), *reinterpret_cast<const int*>(K1_SCREEN_HEIGHT),
                  switched ? "switched" : "the switch failed");
    Log(line);
    LogWindows();
}

// One Advanced Graphics screen's row.
struct Row {
    void* value = nullptr;
    void* lower = nullptr;
    void* raise = nullptr;
    int pending = Fullscreen;
    int shown = -1;
    void* described = nullptr;
    bool failed = false;
    KmrpRect placed[3]{};     // where this module last put each checkbox
    KmrpRect original[3]{};   // where the screen had it
};
std::map<void*, Row> g_rows;

void Text(void* button, const char* text)
{
    void* string[2]{};
    EngineFn<void(__thiscall*)(void*, const char*)>(K1_EXOSTRING_CTOR)(string, text);
    EngineFn<void(__thiscall*)(void*, void*)>(K1_TEXT_SET_TEXT)(static_cast<char*>(button) + 0x16C, string);
    EngineFn<void(__thiscall*)(void*)>(K1_EXOSTRING_DTOR)(string);
}
void LabelText(void* label, const char* text)
{
    void* string[2]{};
    EngineFn<void(__thiscall*)(void*, const char*)>(K1_EXOSTRING_CTOR)(string, text);
    EngineFn<void(__thiscall*)(void*, void*)>(K1_TEXT_SET_TEXT)(static_cast<char*>(label) + 0xE8, string);
    EngineFn<void(__thiscall*)(void*)>(K1_EXOSTRING_DTOR)(string);
}
bool AddControl(void* panel, void* control)
{
    const int count = At<int>(panel, 0x24);
    if (count < 0 || count >= 512) return false;
    At<int>(control, 0x50) = count;
    EngineFn<void(__thiscall*)(void*, void*)>(0x40B9A0)(panel, control);
    return At<int>(panel, 0x24) == count + 1 && At<void**>(panel, 0x20)[count] == control;
}
void DestroyControl(void* c)
{
    if (c) reinterpret_cast<void*(__thiscall*)(void*, unsigned)>((*static_cast<void***>(c))[0])(c, 1);
}
// A copy of one of the screen's buttons: its art, font, colours, sound and the flags that
// make it selectable and shown (CSWGuiButton's copy, 0x00418D80, as K1HudOptions.cpp).
void* CloneButton(void* panel, void* prototype)
{
    if (!prototype || At<std::uintptr_t>(prototype, 0) != K1_GUI_BUTTON_VTABLE) return nullptr;
    void* c = EngineFn<void*(__cdecl*)(unsigned)>(K1_OPERATOR_NEW)(0x1C4);
    if (!c) return nullptr;
    EngineFn<void*(__thiscall*)(void*)>(0x41C0F0)(c);
    const KmrpRect rect = At<KmrpRect>(prototype, 4);
    EngineFn<void(__thiscall*)(void*, const KmrpRect*, void*)>(0x418D80)(c, &rect, prototype);
    At<unsigned>(c, 0x44) = (At<unsigned>(c, 0x44) & ~0x2Eu) | (At<unsigned>(prototype, 0x44) & 0x2Eu);
    if (!AddControl(panel, c)) { DestroyControl(c); return nullptr; }
    return c;
}
void Shown(void* control, bool shown)
{
    unsigned& flags = At<unsigned>(control, 0x44);
    flags = shown ? (flags | 2u) : (flags & ~2u);
}
KmrpRect Below(const KmrpRect& r, int by) { return {r.left, r.top + by, r.width, r.height}; }
bool Same(const KmrpRect& a, const KmrpRect& b) { return !std::memcmp(&a, &b, sizeof a); }
void Place(void* control, const KmrpRect& rect)
{
    if (!Same(At<KmrpRect>(control, 4), rect)) KmrpSetExtent(control, rect);
}

// A step left or right, as the game's own arrows step Anti-aliasing (0x006E0520): the value on
// the screen only, and the GUI's step sound. A press arrives going down and again coming up
// (the pad's A, the arrows' own click); only the press going down steps.
void Step(void* panel, void* control, int by)
{
    if (!control || !At<int>(control, 0x4C)) return;
    const auto found = g_rows.find(panel);
    if (found == g_rows.end()) return;
    Row& row = found->second;
    const int next = row.pending + by;
    if (next < 0 || next >= ModeCount) return;
    row.pending = next;
    void* const manager = At<void*>(panel, 0x18);
    if (manager) EngineFn<void(__thiscall*)(void*, int)>(K1_PLAY_GUI_SOUND)(manager, 1);
}
void __fastcall StepDown(void* panel, void*, void* control) { Step(panel, control, -1); }
void __fastcall StepUp(void* panel, void*, void* control) { Step(panel, control, 1); }

// OK and Back (0x28) and the pad's B (0x2E) close the screen and keep its changes, unless
// Cancel set the flag that discards them (0x006E01C0). The game's own handling runs first, so
// its settings are stored before the switch makes the window afresh.
void __fastcall Input(void* panel, void*, int event, int down)
{
    const bool closing = down && (event == 0x28 || event == 0x2E);
    const bool discard = closing && At<int>(panel, kDiscard) != 0;
    EngineFn<void(__thiscall*)(void*, int, int)>(kGameInput)(panel, event, down);
    if (!closing) return;
    const auto found = g_rows.find(panel);
    if (found == g_rows.end()) return;
    const int wanted = found->second.pending;
    found->second.pending = g_mode;
    if (!discard && wanted != g_mode) Apply(static_cast<Mode>(wanted));
}

void InstallInput()
{
    static bool done = false;
    if (done) return;
    done = true;
    auto* slot = reinterpret_cast<std::uintptr_t*>(kInputSlot);
    DWORD old = 0;
    if (*slot != kGameInput) { Log("Advanced Graphics' input is another patch's; the row cannot apply"); return; }
    if (!VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) return;
    *slot = reinterpret_cast<std::uintptr_t>(&Input);
    VirtualProtect(slot, sizeof *slot, old, &old);
}

void Build(void* panel, Row& row)
{
    char* const p = static_cast<char*>(panel);
    row.value = CloneButton(panel, p + kAnisotropy);
    row.lower = CloneButton(panel, p + kAnisotropyLower);
    row.raise = CloneButton(panel, p + kAnisotropyRaise);
    if (!row.value || !row.lower || !row.raise) {
        // Left on the screen, hidden, and forgotten with it (KmrpDisplayModeDestroyedK1).
        for (void* c : {row.value, row.lower, row.raise}) if (c) Shown(c, false);
        row.failed = true;
        return;
    }
    using Event = void(__thiscall*)(void*, int, void*, void*);
    const auto add = [panel](void* control, int event, void* handler) {
        EngineFn<Event>(0x41AB20)(control, event, panel, handler);
    };
    add(row.lower, 0x27, reinterpret_cast<void*>(&StepDown));
    add(row.raise, 0x27, reinterpret_cast<void*>(&StepUp));
    // Left and Right on the value itself: the pad's (0x2F, 0x30) and the keyboard's (0x3F, 0x40).
    for (const int event : {0x2F, 0x3F}) add(row.value, event, reinterpret_cast<void*>(&StepDown));
    for (const int event : {0x30, 0x40}) add(row.value, event, reinterpret_cast<void*>(&StepUp));
    row.pending = g_mode;
    InstallInput();
}

void Navigation(void* c, void* up, void* down)
{
    At<void*>(c, 0x5C) = up;
    At<void*>(c, 0x64) = down;
}

void Layout(void* panel, Row& row)
{
    char* const p = static_cast<char*>(panel);
    const KmrpRect anisotropy = At<KmrpRect>(p + kAnisotropy, 4);
    const int pitch = anisotropy.top - At<KmrpRect>(p + kAntiAlias, 4).top;
    if (pitch <= 0) return;
    Place(row.value, Below(anisotropy, pitch));
    Place(row.lower, Below(At<KmrpRect>(p + kAnisotropyLower, 4), pitch));
    Place(row.raise, Below(At<KmrpRect>(p + kAnisotropyRaise, 4), pitch));
    // Each checkbox one row lower than the screen has it; a rectangle other than the one put
    // there is the screen's own again (laid out for a new size) and is taken as the original.
    for (int i = 0; i < 3; ++i) {
        void* const check = p + kChecks[i];
        const KmrpRect now = At<KmrpRect>(check, 4);
        if (!Same(now, row.placed[i])) {
            row.original[i] = now;
            row.placed[i] = Below(now, pitch);
        }
        Place(check, row.placed[i]);
    }
    void* const below = p + kChecks[0];
    if (At<void*>(row.value, 0x64) != below) {
        Navigation(row.value, p + kAnisotropy, below);
        Navigation(row.lower, p + kAnisotropyLower, below);
        Navigation(row.raise, p + kAnisotropyRaise, below);
        At<void*>(p + kAnisotropy, 0x64) = row.value;
        At<void*>(below, 0x5C) = row.value;
    }
}

void Show(Row& row)
{
    if (row.shown == row.pending) return;
    row.shown = row.pending;
    Text(row.value, kNames[row.pending]);
    Shown(row.lower, row.pending > 0);
    Shown(row.raise, row.pending < ModeCount - 1);
}

// The description box, on a change of focus to the row: the game's own call lays the box out
// for Anti-aliasing's words, the tallest, and these replace them.
void Describe(void* panel, Row& row)
{
    void* const active = At<void*>(panel, 0x1C);
    if (active == row.described) return;
    row.described = active;
    if (active != row.value && active != row.lower && active != row.raise) return;
    EngineFn<void(__thiscall*)(void*, unsigned long)>(0x6DF390)(panel, kSizedLike);
    LabelText(static_cast<char*>(panel) + kDescriptionLabel, kDescription);
}
}  // namespace

void KmrpDisplayModeStartK1()
{
    g_mode = ReadMode();
    WriteMode(g_mode);
    const bool styled = WriteStyle(g_mode);
    char line[120];
    std::snprintf(line, sizeof line, "%s at start%s", kNames[g_mode],
                  g_mode == Borderless && !styled ? ", but the window style could not be written" : "");
    Log(line);
}

void KmrpDisplayModeSizeK1()
{
    if (g_mode != Borderless) return;
    int width = 0, height = 0;
    if (!DesktopSize(width, height)) return;
    *reinterpret_cast<int*>(K1_SCREEN_WIDTH) = width;
    *reinterpret_cast<int*>(K1_SCREEN_HEIGHT) = height;
}

void KmrpDisplayModeFrameK1(void*)
{
    for (void* panel : KmrpRuntimePanelsK1("optgraphicsadv")) {
        if (At<std::uintptr_t>(panel, 0) != K1_OPTIONS_GRAPHICS_ADVANCED_PANEL_VTABLE) continue;
        Row& row = g_rows[panel];
        if (row.failed) continue;   // a build that failed is not tried again
        if (!row.value) Build(panel, row);
        if (row.failed || !row.value) continue;
        Layout(panel, row);
        Show(row);
        Describe(panel, row);
    }
}

void KmrpDisplayModeDestroyedK1(void* panel)
{
    const auto found = g_rows.find(panel);
    if (found == g_rows.end()) return;
    // The screen destroys the controls it bound, not these: they leave its list and go.
    void** const list = At<void**>(panel, 0x20);
    for (void* c : {found->second.value, found->second.lower, found->second.raise}) {
        if (!c) continue;
        for (int i = 0; list && i < At<int>(panel, 0x24); ++i) if (list[i] == c) list[i] = nullptr;
        DestroyControl(c);
    }
    g_rows.erase(found);
}
