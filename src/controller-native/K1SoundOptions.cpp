// Advanced Sound Options: EAX as one On/Off switch, with two rows under it while it is on,
// Environmental Reverb (Standard or KMRP, K1RoomReverb.cpp) and Headphones 3D (HRTF: Off, Auto,
// On, K1Miles3D.cpp and K1HrtfPolicy.h), and the description box's words for all three.
//
// The maintainer's requirements (2026-12-07): "EAX is the master setting, with only On / Off.
// When EAX is On, show two additional settings directly underneath it, in this order: 1.
// Environmental Reverb: Standard / KMRP 2. Headphones 3D (HRTF): Auto / On / Off, with the
// available choices determined by actual device capabilities. When EAX is Off, hide both
// additional rows completely and restore the original menu layout without empty gaps." Both
// choices are kept while EAX is off, and the best EAX version is used when it is on.
//
// What the game has (CSWGuiOptionsSoundAdvanced, read in the GOG 1.03 executable, 2026-12-07):
// its constructor (0x006E20A0) binds CB_FORCESOFTWARE at +0x64, BTN_EAX at +0x31C, BTN_EAXRIGHT
// at +0x4E0, BTN_EAXLEFT at +0x6A4, the description's one label at +0x868, its list box LB_DESC
// at +0xAE8 and BTN_DEFAULT at +0xF8C. The EAX level being chosen is at +0x318, Force Software at
// +0x1314, the changed flag at +0x1318, the Cancel flag at +0x131C.
// - The arrows step the level one at a time (0x006DFBB0 left, 0x006DFBF0 right, up to the 3D
//   provider's best, at most 3: CExoSound 0x005D6460 on the sound object, K1_EXO_SOUND); each then
//   sets the value's strref (0x006DDD70: 0xBDBD "EAX Disabled", 0xBDBE "EAX", 0xBDBF "EAX 2",
//   0xBDC0 "EAX 3"), hides the left arrow at 0 and the right at the best, plays the GUI sound and
//   sets the changed flag. Both are bound to events 0x27 and 0x2D of each arrow (12-byte entries
//   at control +0x38, count +0x3C: panel, handler, event).
// - Default (0x006E1270) sets the best level and reads every option back (0x006DFC90).
// - EnableEAXControls (0x006DDF40) greys the row: SetEnabled (vtable +0x88) on each button and the
//   value's text colour 0x007A2408 (0x007A23B4 when enabled).
// - SetDescription (0x006DDE50) sets the label's text, empties the list (0x00419A90), makes the
//   label as tall as its text (the text's vtable +0x08), and puts it back in the list
//   (0x0041C2C0, 0x0041C160); with a strref only, so KMRP's words go through the same steps here.
// - Its input (0x006E0F80, vtable +0x3C) stores the level on OK and Back (0x28, 0x2E) unless
//   Cancel set its flag, and only when the changed flag is set; it reopens the 3D sound with it.
//
// So: KMRP's handlers take the arrows' places (Off: level 0; On: the best level), the value says
// "EAX: On" or "EAX: Off" in place of the game's strrefs, and a level of 1 or 2 left from before
// is raised to the best. The rows are the EAX row's three buttons cloned one and two rows below
// it (the distance from Force Software to EAX), laid out every GUI frame from the live screen's
// rectangles, as Display Mode's row is (K1DisplayMode.cpp); hidden and taken out of the up and
// down order while EAX is off. Left and right (the arrows, the keys, the pad) step a value. OK and
// Back keep a changed choice, Cancel forgets it, Default sets both rows' defaults. The pad's B is
// Back here (0x2E), so it keeps a change as the game's own EAX row does (seen in game 2026-12-07).
#include "K1SoundOptions.h"
#include "K1EngineAddresses.h"
#include "K1EngineMemory.h"
#include "K1HrtfPolicy.h"
#include "K1Miles3D.h"
#include "K1Rect.h"
#include "K1RoomReverb.h"
#include "K1RuntimeEngine.h"
#include "K1RuntimeLayout.h"
#include "KmrpOptions.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>

namespace {
// Short, in the game's own manner (Force Software's: "ON: ..." and "OFF: ..."); the maintainer,
// 2026-12-07: "the description on the right needs to be much shorter, similar in how kotor
// describes things". The full story is in docs/eax-openal-soft.md, sections 9 and 11.
const char* const kEaxDescription =
    "Room reverb and sounds muffled behind walls, through OpenAL Soft with EAX 3.\n\n"
    "ON: Use environmental audio. Environmental Reverb and Headphones 3D appear below.\n\n"
    "OFF: Do not use environmental audio.\n\n"
    "Force Software must be off.";
const char* const kReverbDescription =
    "How sound echoes in each room.\n\n"
    "STANDARD: The game's original reverb.\n\n"
    "KMRP: Reverb shaped by each room's size, materials and contents, blending between rooms at "
    "doorways.\n\n"
    "F8 switches between the two in the game.";
const char* const kHrtfDescription =
    "3D sound for headphones: sounds are heard in front, behind, above and below.\n\n"
    "AUTO: Used when Windows reports headphones. Speakers keep their layout.\n\n"
    "ON: Always used, in stereo. Headphones only; turn off your headset's own virtual surround.\n\n"
    "OFF: Never used. Best for speakers.";

// ---- What a row chooses ---------------------------------------------------------------------

struct Choice {
    const char* noneName;              // the value shown when nothing can be chosen (greyed)
    int (*offered)(int* values);       // the values that can be chosen now, left to right
    const char* (*name)(int value);
    int (*shownFor)();                 // the value in force for the saved choice
    void (*choose)(int value);         // keeps a new one
    int (*saved)();                    // the choice kept (may differ from shownFor: On where On cannot be)
    bool (*visible)();                 // the row can be shown at all (with EAX on)
    int byDefault;
};

constexpr int kStandard = 0, kKmrp = 1;
int ReverbOffered(int* values)
{
    values[0] = kStandard;
    values[1] = kKmrp;
    return 2;
}
const char* ReverbName(int value)
{
    return value == kKmrp ? "Environmental Reverb: KMRP" : "Environmental Reverb: Standard";
}
int ReverbShown() { return KmrpRoomReverbChosenK1() ? kKmrp : kStandard; }
void ReverbChoose(int value) { KmrpRoomReverbChooseK1(value == kKmrp); }

int HrtfOffered(int* values)
{
    const auto c = static_cast<kmrp_hrtf::Capability>(KmrpMilesHrtfCapabilityK1());
    int n = 0;
    for (const int mode : {kmrp_hrtf::kOff, kmrp_hrtf::kAuto, kmrp_hrtf::kOn})
        if (kmrp_hrtf::Offered(mode, c)) values[n++] = mode;
    return n;
}
const char* HrtfName(int value)
{
    return value == kmrp_hrtf::kOn ? "Headphones 3D: On" : value == kmrp_hrtf::kOff ? "Headphones 3D: Off"
                                                                                    : "Headphones 3D: Auto";
}
int HrtfShown()
{
    return kmrp_hrtf::Effective(KmrpMilesHrtfSavedK1(), static_cast<kmrp_hrtf::Capability>(KmrpMilesHrtfCapabilityK1()));
}
bool HrtfVisible() { return KmrpMilesHrtfCapabilityK1() != kmrp_hrtf::kHidden; }

const Choice kReverb = {"Environmental Reverb", &ReverbOffered, &ReverbName, &ReverbShown, &ReverbChoose,
                        &ReverbShown, &KmrpMilesEaxUsableK1, kKmrp};
const Choice kHrtf = {"Headphones 3D: Not available", &HrtfOffered, &HrtfName, &HrtfShown, &KmrpMilesHrtfChooseK1,
                      &KmrpMilesHrtfSavedK1, &HrtfVisible, kmrp_hrtf::kAuto};

// ---- The game's screen ----------------------------------------------------------------------

constexpr unsigned kForce = 0x64, kEax = 0x31C, kEaxRight = 0x4E0, kEaxLeft = 0x6A4, kDefault = 0xF8C;
constexpr unsigned kDescriptionItem = 0x868, kDescriptionList = 0xAE8, kDescriptionText = 0x938;
constexpr unsigned kEaxLevel = 0x318, kForceSoftware = 0x1314, kChanged = 0x1318, kDiscard = 0x131C;
constexpr unsigned kTextParams = 0x16C, kStrRef = kTextParams + 0x08;
constexpr std::uintptr_t kInputSlot = K1_OPTIONS_SOUND_ADVANCED_PANEL_VTABLE + 0x3C;
constexpr std::uintptr_t kGameInput = 0x006E0F80;
constexpr std::uintptr_t kGameEaxLeft = 0x006DFBB0, kGameEaxRight = 0x006DFBF0, kGameDefault = 0x006E1270;
constexpr std::uintptr_t kSetEaxText = 0x006DDD70, kBestSoundQuality = 0x005D6460;
constexpr std::uintptr_t kEnabledColour = 0x007A23B4, kDisabledColour = 0x007A2408;

struct Row {
    const Choice* kind = nullptr;
    void* value = nullptr;
    void* lower = nullptr;
    void* raise = nullptr;
    int initial = 0;     // the value shown when the screen took it
    int pending = 0;
    bool touched = false;   // stepped or Default pressed: OK keeps the value if the row is shown
    int shown = -1;      // what is drawn: value, enabled, visible (-1: not yet)
    int enabled = -1;
    int visible = -1;
    bool Has(void* c) const { return c && (c == value || c == lower || c == raise); }
};
constexpr int kRows = 2;
struct Panel {
    Row rows[kRows];
    void* below = nullptr;      // what was under EAX
    void* described = nullptr;
    long describedVersion = -1;
    long version = -1;          // the HRTF and Reverb choice versions the rows were checked against
    int eaxShown = -1;          // "EAX: On" (1) or "EAX: Off" (0) drawn
    bool eaxOwned = false;      // KMRP's handlers on the EAX arrows
    bool fresh = true;          // the screen opened: the rows take the saved choices again
    bool failed = false;
};
std::map<void*, Panel> g_panels;

void Log(const char* text)
{
    char line[240];
    std::snprintf(line, sizeof line, "[KMRP] sound options: %s", text);
    KmrpRuntimeLog(line);
}

void Text(void* button, const char* text)
{
    void* string[2]{};
    EngineFn<void(__thiscall*)(void*, const char*)>(K1_EXOSTRING_CTOR)(string, text);
    EngineFn<void(__thiscall*)(void*, void*)>(K1_TEXT_SET_TEXT)(static_cast<char*>(button) + kTextParams, string);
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
// A copy of one of the screen's buttons (CSWGuiButton's copy, 0x00418D80, as K1DisplayMode.cpp).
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
// The value's box between the two arrows. The game's BTN_EAX reaches under its arrows, which
// "EAX: On" never meets; "Environmental Reverb: Standard" does at small sizes (seen at 800x600 on
// 2026-12-07: the text ran into the left arrow). Between the arrows, KMRP's text fitting
// (K1TextLayout.cpp) keeps the words inside the box, smaller where they do not fit.
KmrpRect Between(const KmrpRect& value, const KmrpRect& lower, const KmrpRect& raise)
{
    const int left = std::max(value.left, lower.left + lower.width);
    const int right = std::min(value.left + value.width, raise.left);
    if (right - left < value.width / 2) return value;   // arrows not beside the value: as the game has it
    return {left, value.top, right - left, value.height};
}
void Place(void* control, const KmrpRect& rect)
{
    if (std::memcmp(&At<KmrpRect>(control, 4), &rect, sizeof rect)) KmrpSetExtent(control, rect);
}
void Enable(void* control, int enabled)
{
    reinterpret_cast<void(__thiscall*)(void*, int)>((*static_cast<void***>(control))[0x88 / 4])(control, enabled);
}
void PlayGuiSound(void* panel)
{
    void* const manager = At<void*>(panel, 0x18);
    if (manager) EngineFn<void(__thiscall*)(void*, int)>(K1_PLAY_GUI_SOUND)(manager, 1);
}

// ---- EAX: On or Off -------------------------------------------------------------------------

// The 3D provider's best EAX level, at most 3, as the game's own right arrow takes it.
int BestEax()
{
    void* const sound = *reinterpret_cast<void**>(K1_EXO_SOUND);
    if (!sound) return 0;
    const int best = static_cast<int>(EngineFn<unsigned(__thiscall*)(void*)>(kBestSoundQuality)(sound));
    return best > 3 ? 3 : best < 0 ? 0 : best;
}

// "EAX: On" or "EAX: Off" in place of the strref the game set (or the text drawn last).
void EaxText(void* panel, Panel& s)
{
    char* const p = static_cast<char*>(panel);
    const int on = At<int>(panel, kEaxLevel) > 0 ? 1 : 0;
    if (s.eaxShown == on && At<int>(p + kEax, kStrRef) == -1) return;
    s.eaxShown = on;
    Text(p + kEax, on ? "EAX: On" : "EAX: Off");
}

// LEVEL chosen as the game's arrows choose one: the arrows and the text again, the GUI sound (when
// SOUND), the changed flag (so OK stores it and reopens the 3D sound).
void SetEax(void* panel, int level, bool sound = true)
{
    At<int>(panel, kEaxLevel) = level;
    EngineFn<void(__thiscall*)(void*)>(kSetEaxText)(panel);
    const auto found = g_panels.find(panel);
    if (found != g_panels.end()) EaxText(panel, found->second);
    if (sound) PlayGuiSound(panel);
    At<int>(panel, kChanged) = 1;
}

// The handlers in the arrows' places (and on the value's keys): Off and On. A handler of the game
// is called for a press and for a release; only the press (control +0x4C) does anything.
void __fastcall EaxOff(void* panel, void*, void* control)
{
    if (control && !At<int>(control, 0x4C)) return;
    if (At<int>(panel, kEaxLevel) > 0) SetEax(panel, 0);
}
void __fastcall EaxOn(void* panel, void*, void* control)
{
    if (control && !At<int>(control, 0x4C)) return;
    const int best = BestEax();
    if (best <= 0 || At<int>(panel, kEaxLevel) == best) return;
    if (!KmrpMilesEaxReadyK1()) KmrpMilesHrtfProbeK1();   // KMRP's sound not open: what the output can do, for the row
    SetEax(panel, best);
}

// Default: the game's (EAX at its best, every option read back), then both rows' defaults.
void __fastcall Default(void* panel, void*, void* control)
{
    EngineFn<void(__thiscall*)(void*, void*)>(kGameDefault)(panel, control);
    if (control && !At<int>(control, 0x4C)) return;
    const auto found = g_panels.find(panel);
    if (found == g_panels.end()) return;
    // The game's Default turns EAX on: with KMRP's sound not open yet, what the output can do,
    // so Headphones 3D is shown and offers Auto (UI-1; EaxOn does the same).
    if (At<int>(panel, kEaxLevel) > 0 && !KmrpMilesEaxReadyK1()) KmrpMilesHrtfProbeK1();
    for (Row& row : found->second.rows) {
        if (!row.kind) continue;
        int values[kmrp_hrtf::kModes];
        const int n = row.kind->offered(values);
        for (int i = 0; i < n; ++i)
            if (values[i] == row.kind->byDefault) { row.pending = row.kind->byDefault; row.touched = true; }
    }
    EaxText(panel, found->second);
}

// The game's handler HANDLER replaced by MINE wherever CONTROL's events name it. True when found.
bool Rebind(void* control, std::uintptr_t handler, void* mine)
{
    char* const events = At<char*>(control, 0x38);
    const int count = At<int>(control, 0x3C);
    bool found = false;
    for (int i = 0; events && i < count && i < 64; ++i) {
        std::uintptr_t& entry = *reinterpret_cast<std::uintptr_t*>(events + i * 12 + 4);
        if (entry == handler) { entry = reinterpret_cast<std::uintptr_t>(mine); found = true; }
    }
    return found;
}

// ---- The rows -------------------------------------------------------------------------------

// Whether ROW is shown: EAX on, as the screen has it (not yet stored), and the row's own need.
bool Visible(void* panel, const Row& row)
{
    return At<int>(panel, kEaxLevel) > 0 && row.kind->visible();
}
// Whether it can be changed: shown, Force Software off, and something to choose.
bool Changeable(void* panel, const Row& row, int offered)
{
    return Visible(panel, row) && At<unsigned>(panel, kForceSoftware) == 0 && offered > 0;
}

// The saved choices taken again: when the screen opens, after OK or Cancel.
void TakeSaved(Panel& s)
{
    for (Row& row : s.rows) {
        if (!row.kind) continue;
        row.initial = row.pending = row.kind->shownFor();
        row.touched = false;
        row.shown = -1;
    }
}

// The output's capability or the Reverb choice (F8) changed while the screen is open: an untouched
// row shows the value in force again, a touched one keeps its value if it is still offered (else
// the one in force).
void Recheck(Panel& s)
{
    for (Row& row : s.rows) {
        if (!row.kind) continue;
        int values[kmrp_hrtf::kModes];
        const int n = row.kind->offered(values);
        bool offered = false;
        for (int i = 0; i < n; ++i) offered = offered || values[i] == row.pending;
        const int inForce = row.kind->shownFor();
        // A choice the output no longer offers is not the player's any more: untouched, so OK
        // does not save the value in force over the one saved (second audit of 1.6.1).
        if (!offered) row.touched = false;
        if (!row.touched) row.pending = inForce;
        row.initial = inForce;
        row.shown = -1;
    }
}

void Step(void* panel, void* control, int by)
{
    if (!control || !At<int>(control, 0x4C)) return;
    const auto found = g_panels.find(panel);
    if (found == g_panels.end()) return;
    for (Row& row : found->second.rows) {
        if (!row.Has(control)) continue;
        int values[kmrp_hrtf::kModes];
        const int n = row.kind->offered(values);
        if (!Changeable(panel, row, n)) return;
        int at = -1;
        for (int i = 0; i < n; ++i) if (values[i] == row.pending) at = i;
        const int next = at < 0 ? 0 : at + by;
        if (next < 0 || next >= n || next == at) return;
        row.pending = values[next];
        row.touched = true;
        PlayGuiSound(panel);
        return;
    }
}
void __fastcall StepDown(void* panel, void*, void* control) { Step(panel, control, -1); }
void __fastcall StepUp(void* panel, void*, void* control) { Step(panel, control, 1); }

// OK and Back (0x28) and the pad's B (0x2E) keep a changed choice unless Cancel set its flag.
// The rows' choices go first: OK may reopen the 3D sound, which then opens with them. A row kept
// is one shown (a row hidden by EAX Off keeps what was saved, UI-2) and touched, whose value is
// not the one saved: a deliberate Auto is kept where On was saved and cannot be had (UI-3).
void __fastcall Input(void* panel, void*, int event, int down)
{
    const bool closing = down && (event == 0x28 || event == 0x2E);
    const auto found = closing ? g_panels.find(panel) : g_panels.end();
    if (found != g_panels.end() && !At<int>(panel, kDiscard)) {
        for (Row& row : found->second.rows)
            if (row.kind && row.touched && Visible(panel, row) && row.pending != row.kind->saved())
                row.kind->choose(row.pending);
    }
    EngineFn<void(__thiscall*)(void*, int, int)>(kGameInput)(panel, event, down);
    if (found == g_panels.end()) return;
    TakeSaved(found->second);
    found->second.fresh = true;
    found->second.described = nullptr;   // the words again next time: "Right now" may have changed
}

void InstallInput()
{
    static bool done = false;
    if (done) return;
    done = true;
    auto* slot = reinterpret_cast<std::uintptr_t*>(kInputSlot);
    DWORD old = 0;
    if (*slot != kGameInput) { Log("Advanced Sound's input is another patch's; the KMRP rows cannot keep a choice"); return; }
    if (!VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old)) return;
    *slot = reinterpret_cast<std::uintptr_t>(&Input);
    VirtualProtect(slot, sizeof *slot, old, &old);
}

void Navigation(void* c, void* up, void* down)
{
    At<void*>(c, 0x5C) = up;
    At<void*>(c, 0x64) = down;
}

// A copy's left (+0x60) and right (+0x68) as its original's, within its own row: a link to the
// EAX value or an EAX arrow becomes the row's own (the copies had the originals' links, so a key
// could take the focus from a row onto EAX, UI-7).
void Sideways(void* panel, const Row& row)
{
    char* const p = static_cast<char*>(panel);
    const struct { void* original; void* copy; } pairs[] = {
        {p + kEax, row.value}, {p + kEaxLeft, row.lower}, {p + kEaxRight, row.raise}};
    for (const auto& pair : pairs) {
        for (const unsigned link : {0x60u, 0x68u}) {
            void* to = At<void*>(pair.original, link);
            for (const auto& other : pairs) if (to == other.original) to = other.copy;
            At<void*>(pair.copy, link) = to;
        }
    }
}

void Build(void* panel, Panel& s)
{
    char* const p = static_cast<char*>(panel);
    s.rows[0].kind = &kReverb;
    s.rows[1].kind = &kHrtf;
    for (Row& row : s.rows) {
        row.value = CloneButton(panel, p + kEax);
        row.lower = CloneButton(panel, p + kEaxLeft);
        row.raise = CloneButton(panel, p + kEaxRight);
        if (!row.value || !row.lower || !row.raise) s.failed = true;
    }
    if (s.failed) {
        for (Row& row : s.rows) for (void* c : {row.value, row.lower, row.raise}) if (c) Shown(c, false);
        Log("the Environmental Reverb and Headphones 3D rows could not be made");
        return;
    }
    using Event = void(__thiscall*)(void*, int, void*, void*);
    const auto add = [panel](void* control, int event, void* handler) {
        EngineFn<Event>(0x41AB20)(control, event, panel, handler);
    };
    for (Row& row : s.rows) {
        add(row.lower, 0x27, reinterpret_cast<void*>(&StepDown));
        add(row.raise, 0x27, reinterpret_cast<void*>(&StepUp));
        for (const int event : {0x2F, 0x3F}) add(row.value, event, reinterpret_cast<void*>(&StepDown));
        for (const int event : {0x30, 0x40}) add(row.value, event, reinterpret_cast<void*>(&StepUp));
    }
    // EAX as On and Off: KMRP's handlers in the arrows' places. Only when both are found: another
    // patch's arrows are left as they are, with the game's levels.
    const bool left = Rebind(p + kEaxLeft, kGameEaxLeft, reinterpret_cast<void*>(&EaxOff));
    const bool right = Rebind(p + kEaxRight, kGameEaxRight, reinterpret_cast<void*>(&EaxOn));
    s.eaxOwned = left && right;
    if (s.eaxOwned) {
        for (const int event : {0x2F, 0x3F}) add(p + kEax, event, reinterpret_cast<void*>(&EaxOff));
        for (const int event : {0x30, 0x40}) add(p + kEax, event, reinterpret_cast<void*>(&EaxOn));
        if (!Rebind(p + kDefault, kGameDefault, reinterpret_cast<void*>(&Default)))
            Log("Advanced Sound's Default is another patch's; it leaves the KMRP rows as they are");
    } else {
        if (left) Rebind(p + kEaxLeft, reinterpret_cast<std::uintptr_t>(&EaxOff), reinterpret_cast<void*>(kGameEaxLeft));
        if (right) Rebind(p + kEaxRight, reinterpret_cast<std::uintptr_t>(&EaxOn), reinterpret_cast<void*>(kGameEaxRight));
        Log("Advanced Sound's EAX arrows are another patch's; EAX keeps the game's levels");
    }
    s.below = At<void*>(p + kEax, 0x64);
    TakeSaved(s);
    InstallInput();
}

// The rows placed one and two rows under EAX, and the up and down order through the ones shown:
// EAX, the rows, then what was under EAX (the game may set EAX's down again).
void Layout(void* panel, Panel& s)
{
    char* const p = static_cast<char*>(panel);
    const KmrpRect eax = At<KmrpRect>(p + kEax, 4);
    const int pitch = eax.top - At<KmrpRect>(p + kForce, 4).top;
    if (pitch <= 0) return;
    Row* shown[kRows];
    int n = 0;
    for (Row& row : s.rows) {
        if (row.visible != 1) continue;
        const int by = pitch * (n + 1);
        Place(row.value, Below(Between(eax, At<KmrpRect>(p + kEaxLeft, 4), At<KmrpRect>(p + kEaxRight, 4)), by));
        Place(row.lower, Below(At<KmrpRect>(p + kEaxLeft, 4), by));
        Place(row.raise, Below(At<KmrpRect>(p + kEaxRight, 4), by));
        shown[n++] = &row;
    }
    for (int i = 0; i < n; ++i) {
        Row& row = *shown[i];
        const Row* up = i ? shown[i - 1] : nullptr;
        const Row* down = i + 1 < n ? shown[i + 1] : nullptr;
        Navigation(row.value, up ? up->value : p + kEax, down ? down->value : s.below);
        Navigation(row.lower, up ? up->lower : p + kEaxLeft, down ? down->lower : s.below);
        Navigation(row.raise, up ? up->raise : p + kEaxRight, down ? down->raise : s.below);
        Sideways(panel, row);
    }
    void* const last = n ? shown[n - 1]->value : p + kEax;
    At<void*>(p + kEax, 0x64) = n ? shown[0]->value : s.below;
    if (s.below) {
        void*& up = At<void*>(s.below, 0x5C);
        bool ours = up == p + kEax;
        for (const Row& row : s.rows) ours = ours || up == row.value;
        if (ours) up = last;
    }
}

void Show(void* panel, Row& row)
{
    int values[kmrp_hrtf::kModes];
    const int n = row.kind->offered(values);
    const int visible = Visible(panel, row) ? 1 : 0;
    const int enabled = Changeable(panel, row, n) ? 1 : 0;
    if (row.shown == row.pending && row.enabled == enabled && row.visible == visible) return;
    row.shown = row.pending;
    row.enabled = enabled;
    row.visible = visible;
    if (!visible) {
        for (void* c : {row.value, row.lower, row.raise}) Shown(c, false);
        return;
    }
    int at = -1;
    for (int i = 0; i < n; ++i) if (values[i] == row.pending) at = i;
    Shown(row.value, true);
    Text(row.value, n ? row.kind->name(row.pending) : row.kind->noneName);
    Shown(row.lower, n && at > 0);
    Shown(row.raise, n && at >= 0 && at < n - 1);
    for (void* c : {row.value, row.lower, row.raise}) Enable(c, enabled);
    EngineFn<void(__thiscall*)(void*, const void*)>(K1_TEXT_SET_COLOUR)(static_cast<char*>(row.value) + kTextParams,
        reinterpret_cast<const void*>(enabled ? kEnabledColour : kDisabledColour));
}

// SetDescription's steps (0x006DDE50) with KMRP's words in place of a strref.
void Describe(void* panel, const char* text)
{
    char* const p = static_cast<char*>(panel);
    void* const item = p + kDescriptionItem;
    void* const list = p + kDescriptionList;
    void* const words = p + kDescriptionText;
    void* string[2]{};
    EngineFn<void(__thiscall*)(void*, const char*)>(K1_EXOSTRING_CTOR)(string, text);
    EngineFn<void(__thiscall*)(void*, void*)>(K1_TEXT_SET_TEXT)(static_cast<char*>(item) + 0xE8, string);
    EngineFn<void(__thiscall*)(void*)>(K1_EXOSTRING_DTOR)(string);
    EngineFn<void(__thiscall*)(void*)>(0x419A90)(list);
    KmrpRect extent = At<KmrpRect>(item, 4);
    extent.height = reinterpret_cast<int(__thiscall*)(void*)>((*static_cast<void***>(words))[2])(words);
    KmrpSetExtent(item, extent);
    void* items[1] = {item};
    EngineFn<void(__thiscall*)(void*, void**, int, int, int, int)>(0x41C2C0)(list, items, 1, 0, 0, 0);
    EngineFn<void(__thiscall*)(void*, void*, int)>(0x41C160)(list, item, 0);
}

// On a change of focus: a row's words, or KMRP's in place of the game's for EAX. Headphones 3D's
// end with what the sound is doing now (from the state OpenAL Soft gave back last), written again
// when that changes.
void DescribeFocus(void* panel, Panel& s, long version)
{
    char* const p = static_cast<char*>(panel);
    void* const active = At<void*>(panel, 0x1C);
    const bool hrtf = s.rows[1].Has(active);
    if (active == s.described && (!hrtf || version == s.describedVersion)) return;
    s.described = active;
    s.describedVersion = version;
    if (s.rows[0].Has(active)) Describe(panel, kReverbDescription);
    else if (hrtf) {
        char now[400];
        KmrpMilesHrtfSentenceK1(now, sizeof now);
        static char text[2560];
        std::snprintf(text, sizeof text, "%s\n\n%s", kHrtfDescription, now);
        Describe(panel, text);
    } else if (s.eaxOwned && (active == p + kEax || active == p + kEaxLeft || active == p + kEaxRight)) {
        Describe(panel, kEaxDescription);
    }
}
}  // namespace

void KmrpSoundOptionsStartK1()
{
    // EAX on by default where KMRP's EAX is on (configs\kmrp.ini [Sound] openal-eax, on by
    // default), once: the game's own default is EAX off, for the sound cards it was made for. A
    // player's choice after that is the player's. EAX is On or Off from 2026-12-07: a level of 1
    // or 2 left from before is the fullest, 3.
    wchar_t options[MAX_PATH], ini[MAX_PATH];
    if (!KmrpGamePath(options, L"configs\\kmrp.ini") || !KmrpGamePath(ini, L"swkotor.ini")) return;
    if (!GetPrivateProfileIntW(L"Sound", L"openal-eax", 1, options)) return;
    const int eax = static_cast<int>(GetPrivateProfileIntW(L"Sound Options", L"EAX", 0, ini));
    const bool once = !GetPrivateProfileIntW(L"KMRP Sound", L"EaxDefault", 0, ini);
    if ((once && eax < 3) || eax == 1 || eax == 2) {
        WritePrivateProfileStringW(L"Sound Options", L"EAX", L"3", ini);
        char line[120];
        std::snprintf(line, sizeof line, "EAX %d set to 3 (%s)", eax, once ? "once: EAX on by default" : "EAX is On or Off");
        Log(line);
    }
    if (once) WritePrivateProfileStringW(L"KMRP Sound", L"EaxDefault", L"1", ini);
}

void KmrpSoundOptionsFrameK1(void*)
{
    for (void* panel : KmrpRuntimePanelsK1("optsoundadv")) {
        if (At<std::uintptr_t>(panel, 0) != K1_OPTIONS_SOUND_ADVANCED_PANEL_VTABLE) continue;
        Panel& s = g_panels[panel];
        if (s.failed) continue;
        if (!s.rows[0].value) Build(panel, s);
        if (s.failed || !s.rows[0].value) continue;
        if (s.eaxOwned) {
            // A level of 1 or 2 (another tool's, or the game's own steps before KMRP's handlers)
            // raised to the best: EAX is On or Off.
            const int level = At<int>(panel, kEaxLevel);
            const int best = BestEax();
            if (level > 0 && level < best) SetEax(panel, best, false);
            EaxText(panel, s);
        }
        if (s.fresh) {
            s.fresh = false;
            if (At<int>(panel, kEaxLevel) > 0 && !KmrpMilesEaxReadyK1()) KmrpMilesHrtfProbeK1();
            TakeSaved(s);
        }
        // Both counters only move up: their sum moves whenever either does.
        const long version = KmrpMilesHrtfVersionK1() + KmrpRoomReverbChoiceVersionK1();
        if (version != s.version) {
            if (s.version != -1) Recheck(s);
            s.version = version;
        }
        for (Row& row : s.rows) Show(panel, row);
        Layout(panel, s);
        DescribeFocus(panel, s, version);
    }
}

void KmrpSoundOptionsDestroyedK1(void* panel)
{
    const auto found = g_panels.find(panel);
    if (found == g_panels.end()) return;
    void** const list = At<void**>(panel, 0x20);
    for (Row& row : found->second.rows) {
        for (void* c : {row.value, row.lower, row.raise}) {
            if (!c) continue;
            for (int i = 0; list && i < At<int>(panel, 0x24); ++i) if (list[i] == c) list[i] = nullptr;
            DestroyControl(c);
        }
    }
    g_panels.erase(found);
}
