/*
  KMRP for macOS: the Advanced Sound Options page, as Windows has it (src/controller-native/
  K1SoundOptions.cpp, whose comments give the maintainer's requirements): EAX as one On/Off switch,
  and while it is on two rows under it, Environmental Reverb (Standard or KMRP) and Headphones 3D
  (Off, Auto or On), with the description box's words for each. reverb.cpp does what they choose.

  The Mac's Sound Options has no Advanced Options of its own: its constructor (0x1002CDD46) binds
  neither the file's BTN_ADVANCED nor anything of optsoundadv, which the game's files still carry.
  So, as the HUD Size page is built (hud_options.cpp): a button on Sound Options where the file
  has Advanced Options (its rectangle read by loading optsound into a scratch panel, so it follows
  every set and resolution), and a page loaded from optsoundadv with the game's own title, EAX row
  and arrows, Default, OK and Cancel. The rows are the EAX row's three buttons cloned a row apart,
  the first where Force Software stands (the Mac has no software mode to force), so with EAX off
  the page is the game's with one row.

  As on Windows: left and right (the arrows, the keys, the pad) step a row's value, and a row of
  its own (A, or a click on its value) steps it on, round to the first; OK and the pad's B keep
  the choices, Cancel and the pad's X forget them, Default and the pad's Y set the defaults (EAX
  on, KMRP, Auto). The choices are kept while EAX is off. Headphones 3D offers all three always:
  Apple's HRTF works on any stereo output (reverb.cpp).

  The engine on the Mac (KOTOR_Exe 1.4.0), beyond hud_options.cpp's:
      Sound Options   vtable 0x1005AC490; the description's label +0xF80 (its CSWGuiText +0x1090,
                      their params +0x10B0) and list +0x12B0, filled by 0x1002CEBEC(panel, strref)
                      as below with text in place of the strref
      0x1004A7DFC CSWGuiListBox::ClearItems, 0x1004A9D86 its items set (list, items, count, 0, 0,
      0), 0x1004A94BE its selection set (list, item, 0); 0x1004A56F0 CSWGuiLabel::SetExtent;
      0x1004A3E08 CSWGuiText::GetFontHeight; CSWGuiText's vtable +0x18, the text's height
      CSWGuiSlider::HandleInputEvent (0x1004A694C): left is 0x2F, 0x3F and 0x1F4, right 0x30,
      0x40 and 0x1F5
*/
#include "sound_options.h"
#include "hud_options.h"
#include "options_pad.h"
#include "panels.h"
#include "reverb.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <map>
#include <new>
#include <vector>

namespace {

namespace pad = kmrp::pad;
namespace reverb = kmrp::reverb;

template <typename T> T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename F> F Fn(std::uintptr_t address) { return reinterpret_cast<F>(address); }

bool LooksLikePointer(const void* p) {
    const auto v = reinterpret_cast<std::uintptr_t>(p);
    return v >= 0x100000 && v < 0x800000000000ULL;
}
std::uintptr_t VtableOf(void* object) { return LooksLikePointer(object) ? At<std::uintptr_t>(object, 0) : 0; }

struct Rect { int left, top, width, height; };

const std::size_t kPanelManager = 0x20, kPanelActive = 0x28, kPanelControls = 0x30, kPanelCount = 0x38;
const std::size_t kPanelFlags = 0x5c, kPanelSize = 0x80;
const std::size_t kExtent = 0x08, kCtlFlags = 0x68, kCtlValue = 0x70, kCtlId = 0x74;
const std::size_t kNavUp = 0x88, kNavLeft = 0x90, kNavDown = 0x98, kNavRight = 0xa0;
const std::uint8_t kVisible = 2, kSelectable = 8;
const std::size_t kVtSetExtent = 0x10, kVtDeleting = 0x08;
const std::size_t kLabelSize = 0x198, kButtonSize = 0x240;
const std::uintptr_t kLabelCtor = 0x1004a54aaUL, kButtonCtor = 0x1004a5e8eUL, kButtonTable = 0x1005b47b8UL;
const std::uintptr_t kSoundTable = 0x1005ac490UL, kBasePanelTable = 0x1005b3730UL;
const int kBasePanelSlots = 28;
const std::size_t kLabelText = 0x110, kLabelTextParams = 0x130, kButtonTextParams = 0x1d8;
const std::size_t kTextColour = 0x28, kBaseFont = 0x45;
const std::size_t kListBarWidth = 0x168;
const std::size_t kManagerButtons = 0x10;
const std::size_t kSoundLabel = 0xf80, kSoundList = 0x12b0;
const int kEventEnter = 0x00, kEventLeave = 0x01, kEventA = 0x27, kEventB = 0x28, kEventX = 0x29, kEventY = 0x2a;

using AddEventFn = void (*)(void* control, int event, void* receiver, void* handler, long adjust);
const auto StringCtor = Fn<void (*)(void*, const char*)>(0x10034cca8UL);
const auto StringDtor = Fn<void (*)(void*)>(0x10034cdf2UL);
const auto SetText = Fn<void (*)(void*, void*)>(0x1004a3714UL);
const auto SetColor = Fn<void (*)(void*, const float*)>(0x1004a380eUL);
const auto SetAlignment = Fn<void (*)(void*, unsigned char)>(0x1004a37a2UL);
const auto ResetFont = Fn<void (*)(void*)>(0x1004a3670UL);
const auto AddEvent = Fn<AddEventFn>(0x1004a4c5aUL);
const auto AddControlTo = Fn<void (*)(void*, void*)>(0x10049e5e2UL);
const auto CopyButton = Fn<void (*)(void*, const Rect*, void*)>(0x1004a5ab2UL);
const auto InitControl = Fn<void (*)(void*, void*, void*, int)>(0x10049e476UL);
const auto PanelCtor = Fn<void (*)(void*, void*)>(0x10049d7f8UL);
const auto PanelDtor = Fn<void (*)(void*)>(0x10049d8c8UL);
const auto ResRefCtor = Fn<void (*)(void*, const char*)>(0x100367b62UL);
const auto StartLoad = Fn<void (*)(void*, const void*)>(0x10049dfe4UL);
const auto StopLoad = Fn<void (*)(void*)>(0x10049d986UL);
const auto AddPanel = Fn<void (*)(void*, void*, int, int)>(0x10049ecaeUL);
const auto PanelExists = Fn<int (*)(void*, void*)>(0x10049d9ceUL);
const auto RemovePanel = Fn<int (*)(void*, void*)>(0x10049da14UL);
const auto SetActive = Fn<void (*)(void*, void*, int)>(0x10049de24UL);
const auto PanelInput = Fn<void (*)(void*, int, int)>(0x10049dc72UL);
const auto ClearItems = Fn<void (*)(void*)>(0x1004a7dfcUL);
const auto SetItems = Fn<void (*)(void*, void**, int, int, int, int)>(0x1004a9d86UL);
const auto SelectItem = Fn<void (*)(void*, void*, int)>(0x1004a94beUL);
const auto LabelSetExtent = Fn<void (*)(void*, const Rect*)>(0x1004a56f0UL);
const auto FontHeight = Fn<int (*)(void*)>(0x1004a3e08UL);

// The descriptions: short, in the game's manner (Windows' words, for what the Mac does).
const char* const kEaxDescription =
    "Room reverb, through macOS's own audio.\n\n"
    "ON: Use environmental audio. Environmental Reverb and Headphones 3D appear below.\n\n"
    "OFF: Do not use environmental audio.";
const char* const kReverbDescription =
    "How sound echoes in each room.\n\n"
    "STANDARD: The game's original reverb.\n\n"
    "KMRP: Reverb shaped by each room's size, materials and contents, blending between rooms at "
    "doorways.\n\n"
    "F8 switches between the two in the game (fn+F8 on most Mac keyboards).";
const char* const kHrtfDescription =
    "3D sound for headphones: sounds are heard in front, behind, above and below.\n\n"
    "AUTO: Used when macOS reports headphones. Speakers keep their layout.\n\n"
    "ON: Always used, in stereo. Headphones only; turn off your headset's own virtual surround.\n\n"
    "OFF: Never used. Best for speakers.";
const char* const kUnavailableDescription =
    "Room reverb, through macOS's own audio.\n\n"
    "This Mac's audio has no room reverb, so EAX cannot be turned on.";
const char* const kEntryDescription = "Change EAX, Environmental Reverb and Headphones 3D.";

// The rows and what each offers, left to right.
enum RowKind { kEaxRow, kReverbRow, kHrtfRow, kRowCount };
int Offered(int row, int* values) {
    if (row == kEaxRow) { values[0] = 0; values[1] = 1; return reverb::Available() ? 2 : 0; }
    if (row == kReverbRow) { values[0] = 0; values[1] = 1; return 2; }
    values[0] = reverb::kOff; values[1] = reverb::kAuto; values[2] = reverb::kOn;
    return 3;
}
const char* Caption(int row, int value) {
    if (row == kEaxRow) return !reverb::Available() ? "EAX: Not available" : value ? "EAX: On" : "EAX: Off";
    if (row == kReverbRow) return value ? "Environmental Reverb: KMRP" : "Environmental Reverb: Standard";
    return value == reverb::kOn ? "Headphones 3D: On" : value == reverb::kOff ? "Headphones 3D: Off" : "Headphones 3D: Auto";
}
const int kDefaults[kRowCount] = {1, 1, reverb::kAuto};

struct Row { void* value = nullptr; void* left = nullptr; void* right = nullptr; };
struct Entry { void* button = nullptr; int badged = -1; char family = 0; Rect place{}; bool placed = false; };

// Allocated once and never freed, as the HUD page's (hud_options.cpp, P).
struct Page {
    std::map<void*, Entry> entries;
    void* pending = nullptr;
    void* current = nullptr;
    void* parent = nullptr;
    void* returnFocus = nullptr;
    std::uintptr_t table[kBasePanelSlots + 2] = {};
    std::vector<void*> owned;
    Row rows[kRowCount];
    void* description = nullptr;
    void* defaultsButton = nullptr;
    void* cancelButton = nullptr;
    void* okButton = nullptr;
    pad::Glyph defaultsGlyph, cancelGlyph, okGlyph;
    int values[kRowCount] = {};
    int shown[kRowCount] = {-1, -1, -1};
    int shownEax = -1;
    void* described = nullptr;
    int releasedFrames = 2;
    bool blockReopen = false;
};
Page& P() {
    static Page* page = new Page;
    return *page;
}

bool KeyHeld(unsigned short key) {
    using KeyState = bool (*)(int, unsigned short);
    static KeyState state = [] {
        void* cg = dlopen("/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics", RTLD_LAZY | RTLD_LOCAL);
        return cg ? reinterpret_cast<KeyState>(dlsym(cg, "CGEventSourceKeyState")) : nullptr;
    }();
    return state && state(0, key);
}
bool ConfirmHeld(void* manager) {
    return pad::ConfirmHeld() || (At<std::uint8_t>(manager, kManagerButtons) & 1) || KeyHeld(36) || KeyHeld(49);
}
bool Armed() { return P().releasedFrames >= 2; }
bool Pressed(void* control) { return !control || At<int>(control, kCtlValue) != 0; }

void Extent(void* control, const Rect& rect) {
    reinterpret_cast<void (*)(void*, const Rect*)>(*reinterpret_cast<std::uintptr_t*>(VtableOf(control) + kVtSetExtent))(control, &rect);
}
void DestroyControl(void* control) {
    if (!LooksLikePointer(control)) return;
    reinterpret_cast<void (*)(void*)>(*reinterpret_cast<std::uintptr_t*>(VtableOf(control) + kVtDeleting))(control);
}
void TextOf(void* params, const char* text) {
    void* string[2] = {nullptr, nullptr};   // CExoString
    StringCtor(string, text);
    SetText(params, string);
    StringDtor(string);
}
void Text(void* control, const char* text, bool button = false) {
    TextOf(static_cast<char*>(control) + (button ? kButtonTextParams : kLabelTextParams), text);
}
bool AddControl(void* panel, void* control) {
    const int count = At<int>(panel, kPanelCount);
    if (count < 0 || count >= 512) return false;
    At<int>(control, kCtlId) = count;
    AddControlTo(panel, control);
    return At<int>(panel, kPanelCount) == count + 1 && At<void**>(panel, kPanelControls)[count] == control;
}
// A control bound from the layout being loaded into PANEL; added to it (ADD) or only made.
void* Make(void* panel, const char* tag, std::size_t size, std::uintptr_t ctor, bool add) {
    void* c = ::operator new(size, std::nothrow);
    if (!c) return nullptr;
    std::memset(c, 0, size);
    Fn<void (*)(void*)>(ctor)(c);
    At<int>(c, kCtlId) = -1;
    void* name[2] = {nullptr, nullptr};
    StringCtor(name, tag);
    InitControl(panel, c, name, 0);
    StringDtor(name);
    if (At<int>(c, kCtlId) < 0 || (add && !AddControl(panel, c))) { DestroyControl(c); return nullptr; }
    return c;
}
void* Bind(void* panel, const char* tag, std::size_t size, std::uintptr_t ctor) {
    void* c = Make(panel, tag, size, ctor, true);
    if (c) P().owned.push_back(c);
    return c;
}
// A button whose entry in the file names a parent (Obj_ParentID): CSWGuiControl's load
// (0x1004A4B78) takes the panel's control at that index as its parent and joins its children
// (+0x18 the parent, the parent's +0x20 list). The game binds each control at its file's index; this
// page binds them in its own order, so the parent stands at that index only while the child loads,
// and the child is then let go of it, a control of the page like the others.
const int kArrowsParent = 5;   // optsoundadv: BTN_EAX's index, the arrows' Obj_ParentID
const std::size_t kCtlParent = 0x18, kCtlChildren = 0x20, kListCount = 0x08;
void* BindChild(void* panel, const char* tag, void* parent) {
    if (At<int>(panel, kPanelCount) <= kArrowsParent) return nullptr;
    void** array = At<void**>(panel, kPanelControls);
    void* const kept = array[kArrowsParent];
    array[kArrowsParent] = parent;
    void* c = Make(panel, tag, kButtonSize, kButtonCtor, false);
    At<void**>(panel, kPanelControls)[kArrowsParent] = kept;
    if (!c) return nullptr;
    if (At<void*>(c, kCtlParent) == parent) {
        void** children = At<void**>(parent, kCtlChildren);
        int& count = At<int>(parent, kCtlChildren + kListCount);
        for (int i = 0; i < count; ++i)
            if (children[i] == c) {
                for (int j = i + 1; j < count; ++j) children[j - 1] = children[j];
                --count;
                break;
            }
    }
    At<void*>(c, kCtlParent) = nullptr;
    if (!AddControl(panel, c)) { DestroyControl(c); return nullptr; }
    P().owned.push_back(c);
    return c;
}
void* BindLabel(void* panel, const char* tag) { return Bind(panel, tag, kLabelSize, kLabelCtor); }
void* BindButton(void* panel, const char* tag) { return Bind(panel, tag, kButtonSize, kButtonCtor); }
void* CloneButton(void* owner, void* prototype) {
    if (VtableOf(prototype) != kButtonTable) return nullptr;
    void* c = ::operator new(kButtonSize, std::nothrow);
    if (!c) return nullptr;
    std::memset(c, 0, kButtonSize);
    Fn<void (*)(void*)>(kButtonCtor)(c);
    const Rect rect = At<Rect>(prototype, kExtent);
    CopyButton(c, &rect, prototype);
    At<std::uint8_t>(c, kCtlFlags) = (At<std::uint8_t>(c, kCtlFlags) & ~0x2Eu) | (At<std::uint8_t>(prototype, kCtlFlags) & 0x2Eu);
    if (!AddControl(owner, c)) { DestroyControl(c); return nullptr; }
    return c;
}
void Shown(void* control, bool shown) {
    if (!control) return;
    std::uint8_t& flags = At<std::uint8_t>(control, kCtlFlags);
    flags = shown ? (flags | kVisible) : (flags & ~kVisible);
}
void Navigation(void* c, void* up, void* down) {
    At<void*>(c, kNavUp) = up; At<void*>(c, kNavDown) = down;
    At<void*>(c, kNavLeft) = nullptr; At<void*>(c, kNavRight) = nullptr;
}
Rect RectOf(void* panel, const char* tag) {
    void* c = kmrp::panels::ControlByTag(panel, tag);
    return c ? At<Rect>(c, kExtent) : Rect{};
}

// ---- the page --------------------------------------------------------------------------------

void Close() {
    void* current = P().current;
    if (current) {
        std::uint16_t& flags = At<std::uint16_t>(current, kPanelFlags);
        flags = static_cast<std::uint16_t>((flags & ~0x700u) | 0x400u);
    }
}
void TakeSaved() {
    Page& p = P();
    p.values[kEaxRow] = reverb::EaxOn() ? 1 : 0;
    p.values[kReverbRow] = reverb::KmrpChosen() ? 1 : 0;
    p.values[kHrtfRow] = reverb::HrtfSaved();
}
void Keep() {
    Page& p = P();
    if (reverb::Available()) reverb::SetEax(p.values[kEaxRow] != 0);
    reverb::ChooseKmrp(p.values[kReverbRow] != 0);
    reverb::ChooseHrtf(p.values[kHrtfRow]);
}
int RowOf(void* control) {
    const Page& p = P();
    for (int r = 0; r < kRowCount; ++r)
        if (control && (control == p.rows[r].value || control == p.rows[r].left || control == p.rows[r].right)) return r;
    return -1;
}
// One step BY of row R; ROUND: past the end to the other end. False when it does not move.
bool Step(int r, int by, bool round) {
    Page& p = P();
    int values[3];
    const int n = Offered(r, values);
    if (n <= 0) return false;
    int at = -1;
    for (int i = 0; i < n; ++i) if (values[i] == p.values[r]) at = i;
    int next = at < 0 ? 0 : at + by;
    if (round) next = (next % n + n) % n;
    if (next < 0 || next >= n || next == at) return false;
    p.values[r] = values[next];
    return true;
}

// The rows shown (the two under EAX only while EAX is on), their captions and arrows (the left
// hidden at the first value, the right at the last, as the game's own EAX row has them), and
// the up and down order over the rows shown, round.
void UpdateRows() {
    Page& p = P();
    const bool eax = p.values[kEaxRow] != 0 && reverb::Available();
    std::vector<void*> order;
    for (int r = 0; r < kRowCount; ++r) {
        const Row& row = p.rows[r];
        const bool visible = r == kEaxRow || eax;
        int values[3];
        const int n = Offered(r, values);
        int at = -1;
        for (int i = 0; i < n; ++i) if (values[i] == p.values[r]) at = i;
        Shown(row.value, visible);
        Shown(row.left, visible && n > 1 && at > 0);
        Shown(row.right, visible && n > 1 && at < n - 1);
        if (visible) order.push_back(row.value);
        if (p.shown[r] != p.values[r] || p.shownEax != int(eax)) Text(row.value, Caption(r, p.values[r]), true);
        p.shown[r] = p.values[r];
    }
    p.shownEax = eax;
    for (std::size_t i = 0; i < order.size(); ++i)
        Navigation(order[i], order[(i + order.size() - 1) % order.size()], order[(i + 1) % order.size()]);
    // The focus off a row just hidden: onto EAX.
    void* active = At<void*>(p.current, kPanelActive);
    const int r = RowOf(active);
    if (r > kEaxRow && !eax) SetActive(p.current, p.rows[kEaxRow].value, 0);
}
// The description of the row CONTROL is on (the mouse over it, or the focus moved onto it: its
// enter event, as the game's own rows describe themselves). Default, OK and Cancel leave the last
// row's words.
void Describe(void* control) {
    Page& p = P();
    const int r = RowOf(control);
    if (r < 0 || !p.description) return;
    const char* text = r == kReverbRow ? kReverbDescription : r == kHrtfRow ? kHrtfDescription
                     : reverb::Available() ? kEaxDescription : kUnavailableDescription;
    if (p.described == text) return;
    p.described = const_cast<char*>(text);
    Text(p.description, text);
}
void Changed() {
    UpdateRows();
    P().releasedFrames = 0;
}

void RowStep(int by, void* control) {
    const int r = RowOf(control);
    if (r >= 0 && Step(r, by, false)) Changed();
}
void LeftArrow(void*, void* control) { if (Armed() && Pressed(control)) RowStep(-1, control); }
void RightArrow(void*, void* control) { if (Armed() && Pressed(control)) RowStep(1, control); }
// Left and Right on a row's value button, from the controller patch (its path for a button with
// Left and Right of its own, Windows' ButtonHandlesEventK1): one press, so no pressed flag to read.
void ValueLeft(void*, void* control) { if (Armed()) RowStep(-1, control); }
void ValueRight(void*, void* control) { if (Armed()) RowStep(1, control); }
void RowPress(void*, void* control) {
    const int r = RowOf(control);
    if (Armed() && Pressed(control) && r >= 0 && Step(r, 1, true)) Changed();
}
void RowEnter(void*, void* control) { Describe(control); }
void RowEvent(void*, void*) {}
void Defaults(void*, void* control) {
    if (!Armed() || !Pressed(control)) return;
    Page& p = P();
    for (int r = 0; r < kRowCount; ++r) p.values[r] = kDefaults[r];
    if (!reverb::Available()) p.values[kEaxRow] = 0;
    Changed();
}
void Ok(void*, void* control) { if (Armed() && Pressed(control)) { Keep(); Close(); } }
void Cancel(void*, void* control) { if (Armed() && Pressed(control)) Close(); }
void Open(void* owner, void* control) {
    Page& p = P();
    if (Pressed(control) && !p.current && !p.pending && !p.blockReopen) p.pending = owner;
}

bool Left(int event) { return event == 0x2f || event == 0x3f || event == 0x1f4; }
bool Right(int event) { return event == 0x30 || event == 0x40 || event == 0x1f5; }
// B keeps and closes, X forgets and closes, Y sets the defaults, wherever the focus is; left and
// right step the row that has the focus. The panel's slot +0x80, HandleInputEvent.
void Input(void* self, int event, int value) {
    if (event == kEventB) { if (value) { Keep(); Close(); } return; }
    if (event == kEventX) { if (value) Close(); return; }
    if (event == kEventY) { if (value) Defaults(nullptr, nullptr); return; }
    const int r = RowOf(At<void*>(self, kPanelActive));
    if (r >= 0 && (Left(event) || Right(event))) {
        if (value && Step(r, Left(event) ? -1 : 1, false)) Changed();
        return;
    }
    PanelInput(self, event, value);
}
void Destroy(void* self) {
    Page& p = P();
    void* manager = At<void*>(self, kPanelManager);
    if (LooksLikePointer(manager) && PanelExists(manager, self)) RemovePanel(manager, self);
    SetActive(self, nullptr, 0);
    void** array = At<void**>(self, kPanelControls);
    for (int i = 0; LooksLikePointer(array) && i < At<int>(self, kPanelCount); ++i) array[i] = nullptr;
    for (void* c : {p.defaultsButton, p.cancelButton, p.okButton, p.rows[0].left, p.rows[0].right, p.rows[1].left,
                    p.rows[1].right, p.rows[2].left, p.rows[2].right})
        pad::SkipFocus(c, false);
    for (void* c : p.owned) DestroyControl(c);
    p.owned.clear();
    for (Row& row : p.rows) row = Row{};
    p.description = p.defaultsButton = p.cancelButton = p.okButton = nullptr;
    p.defaultsGlyph = p.cancelGlyph = p.okGlyph = pad::Glyph{};
    p.described = nullptr;
    PanelDtor(self);
    p.current = nullptr;
    if (p.parent && LooksLikePointer(manager) && PanelExists(manager, p.parent)) SetActive(p.parent, p.returnFocus, 0);
    p.parent = p.returnFocus = nullptr;
    p.blockReopen = true;
    p.releasedFrames = 0;
}
void DestroyComplete(void* self) { Destroy(self); }
void DestroyDeleting(void* self) {
    Destroy(self);
    ::operator delete(self);
}

void MakeScreen(void* manager, void* owner) {
    Page& s = P();
    for (const char* tag : {"LBL_TITLE", "LB_DESC"}) if (!kmrp::panels::ControlByTag(owner, tag)) return;
    void* p = ::operator new(kPanelSize, std::nothrow);
    if (!p) return;
    std::memset(p, 0, kPanelSize);
    PanelCtor(p, manager);
    std::memcpy(s.table, reinterpret_cast<const void*>(kBasePanelTable - 16), sizeof s.table);
    s.table[2 + 0] = reinterpret_cast<std::uintptr_t>(&DestroyComplete);
    s.table[2 + 1] = reinterpret_cast<std::uintptr_t>(&DestroyDeleting);
    s.table[2 + 16] = reinterpret_cast<std::uintptr_t>(&Input);   // HandleInputEvent, +0x80
    At<std::uintptr_t*>(p, 0) = &s.table[2];
    s.current = p;
    s.parent = owner;
    s.returnFocus = At<void*>(owner, kPanelActive);
    s.owned.clear();
    char resref[32] = {};
    ResRefCtor(resref, "optsoundadv");
    StartLoad(p, resref);
    void* title = BindLabel(p, "LBL_TITLE");
    for (Row& row : s.rows) row.value = BindButton(p, "BTN_EAX");
    s.description = BindLabel(p, "LBL_TITLE");
    void* defaults = BindButton(p, "BTN_DEFAULT");
    void* cancel = BindButton(p, "BTN_CANCEL");
    void* ok = BindButton(p, "BTN_BACK");
    void* marks[3];
    for (void*& mark : marks) mark = BindLabel(p, "LBL_TITLE");
    // The arrows last, each with its row's value as the parent the file names.
    for (Row& row : s.rows) {
        if (!row.value) continue;
        row.left = BindChild(p, "BTN_EAXLEFT", row.value);
        row.right = BindChild(p, "BTN_EAXRIGHT", row.value);
    }
    StopLoad(p);
    bool complete = title && s.description && defaults && cancel && ok && marks[0] && marks[1] && marks[2];
    for (const Row& row : s.rows) complete = complete && row.value && row.left && row.right;
    if (!complete) { DestroyDeleting(p); return; }
    s.defaultsButton = defaults;
    s.cancelButton = cancel;
    s.okButton = ok;
    // Where the page stands: the Sound screen's place, the page's controls moved with it (the two
    // titles share a rectangle in the two files).
    const Rect ownTitle = At<Rect>(title, kExtent), theirTitle = RectOf(owner, "LBL_TITLE");
    const int dx = theirTitle.left - ownTitle.left, dy = theirTitle.top - ownTitle.top;
    Extent(p, At<Rect>(owner, kExtent));
    const auto moved = [&](void* c, int down) {
        Rect r = At<Rect>(c, kExtent);
        r.left += dx;
        r.top += dy + down;
        Extent(c, r);
    };
    // The rows a row apart (the file's: Force Software's top to EAX's), the first where Force
    // Software stands.
    const int step = At<Rect>(s.rows[0].value, kExtent).height;
    for (int r = 0; r < kRowCount; ++r)
        for (void* c : {s.rows[r].value, s.rows[r].left, s.rows[r].right}) moved(c, (r - 1) * step);
    for (void* c : {title, defaults, cancel, ok}) moved(c, 0);
    // The description inside the frame round the list, as the Text Size page's column (item 70).
    {
        Rect desc = RectOf(owner, "LB_DESC");
        const int bar = At<int>(kmrp::panels::ControlByTag(owner, "LB_DESC"), kListBarWidth);
        const int inset = desc.width / 32;
        const int margin = (std::max)(2, desc.height / 48);
        desc.left += inset;
        desc.width -= inset + (bar > 0 && bar < desc.width / 2 ? bar + inset : inset);
        desc.top += margin;
        desc.height -= 2 * margin;
        Extent(s.description, desc);
        char* const params = static_cast<char*>(s.description) + kLabelTextParams;
        std::memset(params + kBaseFont, 0, 17);
        std::strncpy(params + kBaseFont, "fnt_d16x16", 16);
        ResetFont(params);
        SetAlignment(params, 9);   // from the top left, as the file's list item
        // The list item's colour, the buttons' captions' (the file's 0, 0.659, 0.98).
        SetColor(params, &At<float>(defaults, kButtonTextParams + kTextColour));
    }
    for (Row& row : s.rows) {
        At<std::uint8_t>(row.value, kCtlFlags) |= kSelectable;
        for (void* c : {row.left, row.right}) { At<std::uint8_t>(c, kCtlFlags) |= kSelectable; pad::SkipFocus(c, true); }
        AddEvent(row.value, kEventEnter, p, reinterpret_cast<void*>(&RowEnter), 0);
        AddEvent(row.value, kEventLeave, p, reinterpret_cast<void*>(&RowEvent), 0);
        for (void* arrow : {row.left, row.right}) AddEvent(arrow, kEventEnter, p, reinterpret_cast<void*>(&RowEnter), 0);
        AddEvent(row.value, kEventA, p, reinterpret_cast<void*>(&RowPress), 0);
        for (const int event : {0x2F, 0x3F}) AddEvent(row.value, event, p, reinterpret_cast<void*>(&ValueLeft), 0);
        for (const int event : {0x30, 0x40}) AddEvent(row.value, event, p, reinterpret_cast<void*>(&ValueRight), 0);
        AddEvent(row.left, kEventA, p, reinterpret_cast<void*>(&LeftArrow), 0);
        AddEvent(row.right, kEventA, p, reinterpret_cast<void*>(&RightArrow), 0);
    }
    for (void* button : {defaults, cancel, ok}) { At<std::uint8_t>(button, kCtlFlags) |= kSelectable; pad::SkipFocus(button, true); }
    AddEvent(defaults, kEventA, p, reinterpret_cast<void*>(&Defaults), 0);
    AddEvent(cancel, kEventA, p, reinterpret_cast<void*>(&Cancel), 0);
    AddEvent(ok, kEventA, p, reinterpret_cast<void*>(&Ok), 0);
    for (void* mark : marks) { Text(mark, ""); Shown(mark, false); }
    s.defaultsGlyph = pad::Glyph{}; s.defaultsGlyph.label = marks[0]; s.defaultsGlyph.button = defaults; s.defaultsGlyph.code = 'y';
    s.cancelGlyph = pad::Glyph{}; s.cancelGlyph.label = marks[1]; s.cancelGlyph.button = cancel; s.cancelGlyph.code = 'x';
    s.okGlyph = pad::Glyph{}; s.okGlyph.label = marks[2]; s.okGlyph.button = ok; s.okGlyph.code = 'b';
    TakeSaved();
    for (int& v : s.shown) v = -1;
    s.shownEax = -1;
    s.described = nullptr;
    UpdateRows();
    SetActive(p, s.rows[kEaxRow].value, 0);
    Describe(s.rows[kEaxRow].value);
    s.releasedFrames = 0;
    {
        const bool padInUse = pad::PadInUse();
        const char family = pad::Family();
        for (pad::Glyph* glyph : {&s.defaultsGlyph, &s.cancelGlyph, &s.okGlyph}) pad::Update(*glyph, padInUse, family);
    }
    AddPanel(manager, p, 3, 1);
}

// ---- the entry on Sound Options --------------------------------------------------------------

// Where optsound has Advanced Options, at this size: the file loaded into a scratch panel.
bool AdvancedPlace(void* manager, Rect& out) {
    void* t = ::operator new(kPanelSize, std::nothrow);
    if (!t) return false;
    std::memset(t, 0, kPanelSize);
    PanelCtor(t, manager);
    char resref[32] = {};
    ResRefCtor(resref, "optsound");
    StartLoad(t, resref);
    void* b = Make(t, "BTN_ADVANCED", kButtonSize, kButtonCtor, false);
    void* title = Make(t, "LBL_TITLE", kLabelSize, kLabelCtor, false);
    StopLoad(t);
    bool got = false;
    if (b) { out = At<Rect>(b, kExtent); got = true; }
    // Kept against the file's title: the live screen's title places it (UpdateEntry).
    Rect scratchTitle = title ? At<Rect>(title, kExtent) : Rect{};
    DestroyControl(b);
    DestroyControl(title);
    PanelDtor(t);
    ::operator delete(t);
    out.left -= scratchTitle.left;
    out.top -= scratchTitle.top;
    return got && title;
}
void SoundDescription(void* owner, const char* text) {
    char* const label = static_cast<char*>(owner) + kSoundLabel;
    TextOf(label + kLabelTextParams, text);
    void* const list = static_cast<char*>(owner) + kSoundList;
    ClearItems(list);
    Rect r = At<Rect>(label, kExtent);
    void* const textObject = label + kLabelText;
    int height = reinterpret_cast<int (*)(void*)>(*reinterpret_cast<std::uintptr_t*>(VtableOf(textObject) + 0x18))(textObject);
    if (height < 1) height = FontHeight(textObject);
    r.height = height;
    LabelSetExtent(label, &r);
    void* items[1] = {label};
    SetItems(list, items, 1, 0, 0, 0);
    SelectItem(list, label, 0);
}
void EntryEnter(void* owner, void*);
void UpdateEntry(void* manager, void* owner, Entry& e) {
    void* const prototype = kmrp::panels::ControlByTag(owner, "BTN_BACK");
    if (VtableOf(prototype) != kButtonTable) return;
    if (!e.placed) {
        e.placed = true;
        if (!AdvancedPlace(manager, e.place)) e.place = Rect{};
    }
    if (e.place.width <= 0) return;
    if (!e.button) {
        e.button = CloneButton(owner, prototype);
        if (!e.button) return;
        Text(e.button, "Advanced Options", true);
        AddEvent(e.button, kEventA, owner, reinterpret_cast<void*>(&Open), 0);
        AddEvent(e.button, kEventEnter, owner, reinterpret_cast<void*>(&EntryEnter), 0);
    }
    const Rect title = RectOf(owner, "LBL_TITLE");
    const Rect wanted{title.left + e.place.left, title.top + e.place.top, e.place.width, e.place.height};
    if (std::memcmp(&At<Rect>(e.button, kExtent), &wanted, sizeof wanted)) Extent(e.button, wanted);
    // Under Movie Volume in the up and down order, as the file has it.
    void* const above = kmrp::panels::ControlByTag(owner, "SLI_MOVIE");
    if (above && At<void*>(above, kNavDown) != e.button) {
        void* const after = At<void*>(above, kNavDown);
        At<void*>(e.button, kNavUp) = above;
        At<void*>(e.button, kNavDown) = after && after != e.button ? after : nullptr;
        At<void*>(e.button, kNavLeft) = At<void*>(e.button, kNavRight) = nullptr;
        At<void*>(above, kNavDown) = e.button;
        if (after && after != e.button && At<void*>(after, kNavUp) == above) At<void*>(after, kNavUp) = e.button;
    }
}
void EntryBadge(void* owner, Entry& e, bool padInUse, char family) {
    if (!e.button) return;
    const bool want = padInUse && !P().current && At<void*>(owner, kPanelActive) == e.button;
    if (int(want) == e.badged && (!want || family == e.family)) return;
    pad::EntryBadge(e.button, want);
    e.badged = want;
    e.family = family;
}
// The entry's enter event (the mouse over it, or the focus moved onto it), as the screen's
// sliders describe themselves (0x1002CE8B2).
void EntryEnter(void* owner, void*) { SoundDescription(owner, kEntryDescription); }

}  // namespace

namespace kmrp {
namespace sound {

bool PageOpen() { return P().current != nullptr; }

void PageDestroyed(void* panel) {
    Page& p = P();
    const auto found = p.entries.find(panel);
    if (found != p.entries.end()) {
        void* button = found->second.button;
        void** array = At<void**>(panel, kPanelControls);
        for (int i = 0; button && LooksLikePointer(array) && i < At<int>(panel, kPanelCount); ++i)
            if (array[i] == button) array[i] = nullptr;
        p.entries.erase(found);
        DestroyControl(button);
    }
    if (p.pending == panel) p.pending = nullptr;
    if (p.parent == panel) { p.parent = p.returnFocus = nullptr; Close(); }
}

void PageFrame(void* manager) {
    if (!LooksLikePointer(manager)) return;
    Page& p = P();
    if (!Armed()) {
        if (ConfirmHeld(manager)) p.releasedFrames = 0;
        else ++p.releasedFrames;
    }
    if (p.blockReopen && Armed()) p.blockReopen = false;
    const bool padInUse = pad::PadInUse();
    const char family = pad::Family();
    static std::vector<void*>* screens = new std::vector<void*>;
    screens->clear();
    panels::WithVtable(kSoundTable, manager, *screens);
    for (void* panel : *screens) {
        Entry& e = p.entries[panel];
        UpdateEntry(manager, panel, e);
        EntryBadge(panel, e, padInUse, family);
    }
    if (p.pending) {
        void* owner = p.pending;
        p.pending = nullptr;
        if (!p.current && PanelExists(manager, owner)) MakeScreen(manager, owner);
    }
    if (p.current) {
        for (pad::Glyph* glyph : {&p.defaultsGlyph, &p.cancelGlyph, &p.okGlyph}) pad::Update(*glyph, padInUse, family);
    }
}

}  // namespace sound
}  // namespace kmrp
