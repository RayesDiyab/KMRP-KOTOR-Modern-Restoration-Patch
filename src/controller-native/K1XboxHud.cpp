// The Xbox-style HUD's runtime half.
//
// While the pad is the device in use, the game's own HUD is laid out the way the
// Xbox game's mi8x6.gui lays out its own: tools/build_xbox_hud.py writes where each
// control goes and what it wears (K1XboxHudLayout.inc), and this file applies that
// to the live controls and takes it off again for the mouse and keyboard ("The
// layout, applied to the live controls", below). That is most of the HUD. What a
// layout cannot say, this file also does, before every draw:
//
// 1. The target's name, health bar and three action slots are one object,
//    CSWGuiTargetActionMenu, which the engine draws in its own viewport and moves to
//    wherever the target is on screen. On the Xbox they never move: the name is top
//    left, the slots are the first three of the row in the action box. So the menu's
//    origin is pinned to the screen's corner with a viewport as wide as the screen,
//    and its controls are laid out in screen coordinates.
//
//    The slots still need putting back every time the name changes. SetNameLabel
//    (0x00685AF0) re-stacks the health bar and the slots under the name from two
//    offsets Initialize (0x0068BF50) stored as single bytes; top left to bottom left
//    is more than 255 pixels, so the stored offset has wrapped and the slots land in
//    the wrong place. The first personal slot is an ordinary control nothing moves,
//    and the row is one pitch apart throughout, so the target slots are placed from
//    it.
//
// 2. The Xbox drew the slot under the cursor large (a 64 px frame around a 32 px
//    icon) and the others small (41 and 21). The layout holds the small size; the
//    slot with the focus is grown about its centre here.
//
// 3. The action box is as tall as its text, the name's frame is red for a hostile
//    target, and the party's vitality bars are the Xbox HUD's curved ones; each is
//    explained where it is done.
//
// All of it runs from one hook at the entry of CSWGuiMainInterface::DrawMap
// (0x0068AB10, ecx = the HUD). CSWGuiMainInterface::Draw (0x0068B4A0) does the HUD's
// updating itself (UpdatePortraits, PopulateMenus, the slots' Update) and then calls
// DrawMap, the panel's Draw and the target menu's Draw, in that order: DrawMap's
// entry is after everything that moves or re-dresses a control and before anything
// is drawn. Two other sites were tried on 2026-10-05. The target menu's Draw
// (0x00685ED0) is after the panel has been drawn, so the vitality bars, which
// UpdatePortraits re-fills with a flat colour every frame, were always drawn flat.
// The entry of Draw is before that updating, so the name bar and the target slots
// were put back where the engine stacks them.
//
// Documentation standard: see `docs/documentation-standard.md`.
#include <windows.h>
#include "K1EngineAddresses.h"
#include "K1Rect.h"
#include "K1GlyphSize.h"
#include "K1EngineMemory.h"
#include "K1FontInfo.h"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <cstdio>

#include "KmrpOptions.h"
#include "K1HudOptionsPolicy.h"
#include "K1ButtonRemap.h"
#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#include "K1ControllerBackend.h"
#include "K1InputDevice.h"
#include "K1NativeJoystick.h"
#include "K1XboxControls.h"
#include "K1XboxHud.h"

namespace {

using Extent = KmrpRect;

// CSWGuiTargetActionMenu (size 0x1AF0), inside CSWGuiMainInterface at +0xBC.
constexpr std::ptrdiff_t kMenuActionLists = 0x00;      // CExoArrayList[3]: pointer, count, capacity
constexpr std::ptrdiff_t kMenuActions = 0x54;          // CSWGuiMainInterfaceAction[3]
constexpr std::ptrdiff_t kMenuOrigin = 0x15AC;         // x, y: where its viewport starts
constexpr std::ptrdiff_t kMenuWidth = 0x15B4;          // the viewport's width
constexpr std::ptrdiff_t kMenuHeight = 0x15B8;         // and height
constexpr std::ptrdiff_t kMenuClamp = 0x15BC;          // left, top, width, height it is kept inside
constexpr std::ptrdiff_t kMenuFlags = 0x1AEC;          // bit 0: there is a target, the menu is drawn
constexpr std::ptrdiff_t kMenuNameLabel = 0x15CC;
constexpr std::ptrdiff_t kMenuNameBackground = 0x170C;
constexpr std::ptrdiff_t kMenuHealthBackground = 0x184C;
constexpr std::ptrdiff_t kMenuHealthBar = 0x198C;
// CSWGuiMainInterface.
constexpr std::ptrdiff_t kHudTargetMenu = 0xBC;        // CSWGuiTargetActionMenu
constexpr std::ptrdiff_t kHudManager = 0x18;           // CSWGuiPanel's manager
constexpr std::ptrdiff_t kHudPersonalActions = 0x772C; // CSWGuiMainInterfaceAction[]
// Measured in the running game, 2026-10-05: the three LBL_MOULDING labels in tag
// order (the box, the curve, the box's lower strip), the action description, and in
// each of the three portrait slots the parameters of the vitality bar's fill.
constexpr std::ptrdiff_t kHudMouldings = 0x1BC8;       // CSWGuiLabel[3], 0x140 each
constexpr std::ptrdiff_t kLabelSize = 0x140;
constexpr std::ptrdiff_t kHudDescription = 0xA1D4;     // CSWGuiLabel
constexpr std::ptrdiff_t kHudDescriptionBackground = 0xA314;   // LBL_ACTIONDESCBG, which SetActionDescription sizes with it
constexpr std::ptrdiff_t kHudParty = 0x1F88;           // CSWGuiMainInterfaceChar[3], 0xEA8 each
constexpr std::ptrdiff_t kPartySize = 0xEA8;
constexpr std::ptrdiff_t kPartyVitalityFill = 0x898;   // CSWGuiBorderParams of the bar's progress
// CSWGuiMainInterfaceAction (size 0x71C): four buttons.
constexpr std::ptrdiff_t kActionSize = 0x71C;
constexpr std::ptrdiff_t kActionParts[4] = {0x000, 0x1C4, 0x388, 0x54C};   // frame, icon, up, down
// CSWGuiManager.
constexpr std::ptrdiff_t kManagerViewportWidth = 0x6C;   // short
constexpr std::ptrdiff_t kManagerViewportHeight = 0x6E;  // short
// CSWGuiControl: vtable, then the extent; SetExtent is the vtable's second entry.
constexpr std::ptrdiff_t kControlExtent = 0x04;
// A control's border parameters (CSWGuiBorderParams): in a label, measured in the
// running game (the border repeats the control's extent at +0x60, its parameters
// follow); in a button, as K1XboxControls.cpp has it. The fill's name is 16 bytes
// at +0x40 of the parameters, and CSWGuiBorderParams::SetFillImage loads another.
constexpr std::ptrdiff_t kLabelBorderParams = 0x70;
constexpr std::ptrdiff_t kButtonBorderParams = 0x80;
constexpr std::ptrdiff_t kParamsFill = 0x40;
// The name's frame for a friendly and for a hostile target, both in the game's data
// (mi8x6.gui names the first). The engine marks a hostile target by giving the
// target slots the frame lbl_miscroll_h (CSWGuiMainInterfaceAction::SetBars, 0x006859E0).
// (Since 2026-10-05 the Xbox HUD wears drawings of the game's frames, kmrx_*, made by
// tools/build_xbox_hud_art.py: the names below that begin so are those.)
constexpr char kFrameFriendly[16] = "kmrx_miindic01f";
constexpr char kFrameHostile[16] = "kmrx_miindic01e";
// The same frames in three slices, friendly then hostile: the top to row 32 of the 64,
// a plain middle that stretches, the bottom from row 32 (TARGET_BAR_SPLIT and
// target_bar_slice in tools/build_xbox_hud_art.py), for a name taller than its row.
constexpr char kFrameSlices[2][3][16] = {
    {"kmrx_miindic1ft", "kmrx_miindic1fm", "kmrx_miindic1fb"},
    {"kmrx_miindic1et", "kmrx_miindic1em", "kmrx_miindic1eb"}};
constexpr int kFrameSplit = 32;
constexpr char kSlotHostile[16] = "lbl_miscroll_h";
// The vitality bar. The PC engine fills it with a flat colour, "redfill", or
// "greenfill" for a poisoned character (CSWGuiMainInterface::UpdatePortraits); the
// Xbox HUD's bar is the curved lbl_health, and the data has lbl_healthp beside it.
constexpr char kFlatHealth[16] = "redfill";
constexpr char kFlatPoison[16] = "greenfill";
constexpr char kCurvedHealth[16] = "kmrx_health";
constexpr char kCurvedPoison[16] = "kmrx_healthp";
// The action box is as tall as its text. Measured in the reference video
// (640x480 units): with the one-line "Attack" the box's top edge is at 364 and the
// text's line ends at 385, where maininterface.gui ends LBL_ACTIONDESC; the file's
// 90 px box, top 326, is the size for three lines. The PC engine already keeps the
// description's bottom there and grows it upward with its text, so the box's top
// follows the description's: 6 above it, and a 16 px line when there is no text.
// Since 2026-10-18 the box is as tall as the tallest description of every action seen
// this session, so it does not change while the pad moves through them and never gets
// smaller (TallestDescription, and the box in KmrpXboxHudK1).
constexpr int kBoxAboveText = 6;
constexpr int kBoxEmptyLine = 16;

constexpr int kSlots = 7;
constexpr int kTargetSlots = 3;
// mi8x6.gui (and maininterface.gui, the same sizes): the small and the large slot (LBH_BORDER1B/1, LBL_ICON1B/1,
// LBH_ARROW1B/1), and LBL_INDICATE around LBL_NAME. build_xbox_hud.py has the same.
constexpr int kBaseHeight = 480;   // the Xbox drew these pixel sizes on 480 lines (build_xbox_hud.py, SCALE_H)
constexpr int kSmall[3][2] = {{41, 41}, {21, 21}, {11, 41}};   // frame, icon, arrow
// The selected slot's arrow strip is the file's 16x64 drawn at 14x56, the same shape:
// at 64 the arrowheads stood three units clear of the bracket, and on the Xbox they
// touch it and reach a little outside the box (the maintainer's photograph of the
// Xbox game, and the reference video at 21:21, where the heads are 26 from the
// slot's centre).
constexpr int kLarge[3][2] = {{64, 64}, {32, 32}, {14, 56}};
// Six places for the PC's seven slots, as the Xbox row has six. The maintainer's
// frames of the Xbox game show its rule: the right-hand places are the character's
// own and stay (out of combat: a mine, medical, items), and the left-hand ones are
// the target's when there is one (attack, feats, a Force power, grenades), the
// fourth place changing from the mine to the grenade. With the PC's lists that is,
// from the left: the target's attacks and feats; the character's skills and friendly
// powers; the target's Force powers; the target's grenades while it offers any and
// the character's mines otherwise; medical items; other items. The Xbox has the
// plain attack in the first place and the feats in the second, which the PC keeps
// in one list. The slot of the shared place that is not shown is parked off the
// screen and made invisible, so that the focus cannot land on it.
// K1XboxControls.cpp walks the focus in this order (MoveFocus).
//
// Later the same day, after more of the maintainer's frames: the Xbox's first place
// is the target's default action alone ("Attack", "Open", or "No Action" without a
// target) and is the selected one whenever nothing else is; its second place is the
// target's other actions of that kind (the feats), or the character's skills when
// the target has none. The PC has the default action and the feats in one list (the
// target's first), and no slot for the default action: it is simply what the A
// button does while no slot has the focus. So here the first place is drawn by this
// file and stands for "no slot has the focus"; the target's first slot is kept off
// its first entry and shown in the second place when it has more than that entry,
// and the character's skills are there otherwise.
//
// Corrected 2026-10-18 (issues #55 and #50), from the Xbox manual's own words (page 8,
// docs/reference/kotor-xbox-manual.pdf): "The icon on the far left is always the
// default action for the target ... The second icon shows your feats and skills. The
// third icon shows offensive Force powers like Choke and Force Lightning. The fourth
// icon is for offensive items like grenades; the fifth shows defensive Force powers
// like Heal and the icon on the far right shows defensive items like medpacs." The
// maintainer's frame of the Xbox game agrees: sword, Master Flurry, an offensive power,
// a grenade, Heal, a medpac.
//
// The "skills" above were the first personal list, and that list is the character's
// own Force powers: CSWCCreature::GetPersonalActions (0x00619DB0) fills it from
// GetSelfForcePowers (0x00616230), and the PC has no list of skills. So the
// character's own powers stood in the feats' place, and while the target had feats
// (an enemy, in combat) they were not in the row: Heal and Burst of Speed could not be
// chosen with the pad in a fight (#55). Stealth (#50), a skill, had been added to that
// same list, so it stood among the Force powers. (A first repair the same day joined
// the character's own powers to the end of the target's Force list; the manual gives
// them a place of their own, and that join was taken out.)
//
// So, with the PC's seven lists in the Xbox's six places:
//   place 1  the target's feats (its first list after the default action), with the
//            character's skills at the end; with no target, the skills alone, in the
//            third personal list, which the medical items' join below leaves free
//   place 2  the target's Force powers (offensive)
//   place 3  the target's grenades while it offers any, with the character's mines
//            joined to their end (since 2026-12-06, issue 113); the mines alone otherwise
//   place 4  the character's own Force powers (defensive: Heal, Burst of Speed)
//   place 5  the medical items (the second personal list) with the other usable items
//            (the third) joined to its end: the Xbox has one place for defensive items
// The joins and Stealth are made in the game's own lists (KmrpXboxHudListsK1, below).
// A place with no slot to show is drawn as a dim frame, as the Xbox draws one (a mine
// selected with no medical item: the sixth place a dim frame).
constexpr int kPlace[kSlots] = {1, 2, 3, 4, 5, 1, 3};
constexpr int kSharedTarget = 2;      // the grenade slot, of the seven
constexpr int kSharedPersonal = 6;    // the mines' slot
constexpr int kFeatsSlot = 0;         // the target's first slot
constexpr int kSkillsSlot = 5;        // the third personal slot, holding the skills (KmrpXboxHudListsK1)
constexpr int kRowPlaces = 5;         // the places after the first, which this file draws
// Where K1XboxHudLayout.inc puts the first two personal slots (BTN_ACTION0, 1): the
// row's geometry is read from them (ReadRow), whatever kPlace shows there now.
constexpr int kTablePlaces[2] = {1, 4};
// The target's lists (CExoArrayList<CSWGuiInterfaceAction>, three, at the menu's
// start), an entry's fields, and where the menu remembers which entry of each list
// is the chosen one: four kinds of target by three lists
// (CSWGuiTargetActionMenu::PopulateMenus, 0x00689410; DoTargetAction, 0x00689610).
constexpr std::ptrdiff_t kEntrySize = 0x38;
constexpr std::ptrdiff_t kEntryId = 0x08;
constexpr std::ptrdiff_t kEntryIcon = 0x20;
constexpr std::ptrdiff_t kMenuChosen = 0x24;           // int[4][3]
constexpr std::ptrdiff_t kMenuTargetKind = 0x1AEA;     // char
constexpr std::ptrdiff_t kMenuNamedSlot = 0x1AEB;      // char: the slot whose action the name bar shows
constexpr std::ptrdiff_t kMenuInterface = 0x15A8;      // CSWGuiMainInterface*
constexpr std::ptrdiff_t kHudTargetId = 0x64;
constexpr std::ptrdiff_t kHudPersonalLists = 0x74;     // CExoArrayList[6], as the target's
constexpr std::ptrdiff_t kActionIcon = 0x1C4;          // the slot's icon, a CSWGuiButton
// Two controls the Xbox layout has no use for, which draw the first place: the
// menu row's background label is its frame and the Messages button its icon.
constexpr std::ptrdiff_t kHudSpareLabel = 0xBE2C;      // LBL_MENUBG
constexpr std::ptrdiff_t kHudSpareButton = 0xB71C;     // BTN_MSG
constexpr std::ptrdiff_t kParamsAlpha = 0x0C;
constexpr std::uintptr_t kGetGameObject = 0x005ED580;  // CClientExoApp::GetGameObject(id)
constexpr std::uintptr_t kSetDescription = 0x00685560; // CSWGuiMainInterface::SetMessageText(CExoString*), "SetActionDescription" here
constexpr std::uintptr_t kUpdateNameLabel = 0x00685CB0;// CSWGuiTargetActionMenu::SetTarget(CSWCObject*), "UpdateNameLabel" here
constexpr std::uintptr_t kGetDefaultActions = 0x00620620;  // CClientExoAppInternal::GetDefaultActions()
constexpr std::ptrdiff_t kDefaultActions = 0x4C8;      // its list, in CClientExoAppInternal
constexpr int kNoActionString = 32236;                 // dialog.tlk: "No Action"
constexpr char kNoActionIcon[16] = "i_noaction";
constexpr int kParked = -4000;
// A target slot's frame is not the layout's art: the engine gives it lbl_miscroll_h
// (hostile, red) or lbl_miscroll_f (CSWGuiMainInterfaceAction::SetBars, 0x006859E0; its
// Update, 0x006858E0, handles only the flash).
// The Xbox game frames a target's slots like the others, in lbl_mibox01 with
// lbl_mibox02 for the selected one (reference video: "Attack", "Open"), so those
// are put back before the draw. The red frame was the PC's sign of a hostile target;
// the name bar's red frame says it here.
constexpr char kSlotEnginePrefix[] = "lbl_miscroll";
constexpr char kSlotFrame[16] = "kmrx_mibox01";
constexpr char kSlotFrameSelected[16] = "kmrx_mibox02";
constexpr char kArrows[16] = "kmrx_miarrow01";
constexpr char kArrowsSelected[16] = "kmrx_miarrow02";
constexpr std::ptrdiff_t kButtonHilightParams = 0xF4;
constexpr int kNameHeight = 26;                                // LBL_NAME
constexpr int kNameFrame[4] = {-10, -14, 271, 64};             // LBL_INDICATE, from LBL_NAME's corner
constexpr int kHealthBar[4] = {1, 26, 247, 9};                 // PB_HEALTH, from the same corner


void* Part(void* base, std::ptrdiff_t offset) { return static_cast<char*>(base) + offset; }

void SetExtent(void* control, const Extent& wanted)
{
    Extent& now = At<Extent>(control, kControlExtent);
    if (now.left == wanted.left && now.top == wanted.top && now.width == wanted.width && now.height == wanted.height)
        return;
    KmrpSetExtent(control, wanted);
}

bool SameName(const char* a, const char* b)
{
    return _strnicmp(a, b, 16) == 0;
}

void SetFill(void* params, const char name[16])
{
    // The controller patch draws its frames at the size they are shown and gives the border
    // the drawing's own name (K1XboxControls.cpp): a fill that is that drawing stands
    // for the frame asked for (KmrpLogicalFillK1), and a frame set again, after the game has
    // written its own over it, is set as the drawing already made for this border
    // (KmrpDrawnFillK1), not as the bare name, which is no texture the patch carries.
    if (SameName(KmrpLogicalFillK1(&At<char>(params, kParamsFill)), name)) return;
    using Fn = void(__thiscall*)(void*, const char*, int);
    reinterpret_cast<Fn>(K1_BORDER_SET_FILL_IMAGE)(params, KmrpDrawnFillK1(params, name), 1);
}

// A layout length on this screen, rounding half up, as build_xbox_hud.py rounds.
int Scale(int value, int height)
{
    return value >= 0 ? (2 * value * height + kBaseHeight) / (2 * kBaseHeight)
                      : -((2 * -value * height + kBaseHeight) / (2 * kBaseHeight));
}

// CSWGuiProgressBar (0x150 bytes): its greatest and current value, its border (the
// empty bar) and its fill, each a CSWGuiBorder (Draw is 0x00417F60: the border's
// draw, then the fill's). In a portrait slot the vitality bar is at +0x7A8 and the
// force bar follows it.
constexpr std::ptrdiff_t kPartyBars[2] = {0x7A8, 0x8F8};
constexpr std::ptrdiff_t kBarMost = 0x5C;
constexpr std::ptrdiff_t kBarValue = 0x60;
constexpr std::ptrdiff_t kBarBorder = 0x68;
constexpr std::ptrdiff_t kBarFill = 0xDC;
constexpr std::uintptr_t kBarSetValue = 0x00417FB0;    // CSWGuiProgressBar::SetCurValue
constexpr std::ptrdiff_t kControlFlags = 0x44;
constexpr int kControlVisible = 2;
// What CSWGuiTargetActionMenu::Draw calls to clip its own drawing to a rectangle.
constexpr std::uintptr_t kStartLayer = 0x004591B0;     // AurGUIStartLayer
constexpr std::uintptr_t kStopLayer = 0x004592B0;      // AurGUIStopLayer
constexpr std::uintptr_t kSetupViewport = 0x004592F0;  // AurGUISetupViewport(x, y, w, h, colour, 0, 1.0)
constexpr std::uintptr_t kCloseViewport = 0x00459580;  // AurGUICloseViewport
constexpr std::uintptr_t kNoColouring = 0x0078D3D8;

// The party's bar art runs to the side edge of its texture (lbl_health2: the arc's
// outline is the texture's first column), and the engine samples a GUI texture with
// wrap, so the outer edge was mixed with the texture's far side: the arc's outer
// outline came out half as thick, and a faint dark tick stood at the top and bottom
// of that edge (the maintainer saw both, 2026-10-05). Right after a bar's piece is
// drawn its texture is still the one bound, and it is told to clamp at its edges; the
// setting belongs to the texture, so it holds from the next draw on. These four
// textures are used by nothing but this HUD.
void ClampBoundTexture()
{
    using GetInteger = void(__stdcall*)(unsigned, int*);
    using TexParameter = void(__stdcall*)(unsigned, unsigned, int);
    static const HMODULE gl = GetModuleHandleW(L"opengl32.dll");
    static const GetInteger getInteger = gl ? reinterpret_cast<GetInteger>(GetProcAddress(gl, "glGetIntegerv")) : nullptr;
    static const TexParameter texParameter = gl ? reinterpret_cast<TexParameter>(GetProcAddress(gl, "glTexParameteri")) : nullptr;
    if (!getInteger || !texParameter) return;
    int bound = 0;
    getInteger(0x8069, &bound);                // GL_TEXTURE_BINDING_2D
    if (!bound) return;
    texParameter(0x0DE1, 0x2802, 0x812F);      // GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE
    texParameter(0x0DE1, 0x2803, 0x812F);      // GL_TEXTURE_WRAP_T
}

void SetBarValue(void* bar, int value)
{
    reinterpret_cast<void(__thiscall*)(void*, int)>(kBarSetValue)(bar, value);
}

// A bar emptied for the panel's draw, and the value to draw and give back.
struct Bar { void* bar = nullptr; int value = 0; };
Bar g_bars[3][2];

// The combat-mode message. On the PC it reads "COMBAT MODE engaged. Press the
// Disengage button to cancel." (dialog.tlk 48208), which names a button a pad does
// not have. The Xbox game's line is still in dialog.tlk, 42475: "COMBAT MODE
// engaged. <bbutton> to disengage.", and the PC engine draws no button for the
// token (it becomes a character the PC fonts leave blank). So while that message is up and the pad is in use, the line is the Xbox's
// with the pad's own disengage button in the token's place: the text before the
// token in the message label, right-aligned up to the button; the button, which is
// the Disengage cue label, LBL_KMRPX, showing B (K1NativeJoystick.cpp shows it while
// the message is shown; its tag is from when X disengaged, until 2026-10-19); and
// the text after it in the message's background label, left-aligned from the
// button. Any other message, and this one with the mouse in use, is the game's.
//
// CSWGuiMainInterface::SetCombatMessage (0x00687700) keeps the message's number at
// +0x7728. A label's text parameters are at +0xE8 (CSWGuiTextParams: the text, a
// number, the font, the colour at +0x1C and again at +0x2C, the opacity at +0x28,
// the alignment at +0x38; read in the running game), and its CSWGuiText at +0xD0,
// whose GetIdealWidthAndHeight (0x00414F10) gives a line's width to the nearest 10.
constexpr std::ptrdiff_t kHudMessageNumber = 0x7728;
constexpr std::ptrdiff_t kHudMessage = 0x735C;         // LBL_CMBTMODEMSG
constexpr std::ptrdiff_t kHudMessageBack = 0x749C;     // LBL_CMBTMSGBG
constexpr std::ptrdiff_t kLabelText = 0xD0;
constexpr std::ptrdiff_t kLabelTextParams = 0xE8;
constexpr std::ptrdiff_t kTextColour = 0x1C;           // three floats, opacity, three floats
constexpr std::ptrdiff_t kTextOpacity = 0x28;
constexpr unsigned kEngagedString = 48208;
constexpr int kEngagedPadString = 42475;
constexpr char kButtonCharacter = 0x11;             // what the engine makes of "<bbutton>"
constexpr std::uintptr_t kTextHeight = 0x00414EB0;     // CSWGuiText::GetIdealHeight()
constexpr int kButtonSize = 22;                        // pixels, beside a 16 px font
constexpr int kButtonGap = 9;

struct String { char* text = nullptr; unsigned length = 0; };   // CExoString; length is the buffer's size

void SetText(void* label, String* text)
{
    reinterpret_cast<void(__thiscall*)(void*, String*)>(K1_TEXT_SET_TEXT)(Part(label, kLabelTextParams), text);
}

int LineWidth(void* label)
{
    Extent measured{};
    reinterpret_cast<void(__thiscall*)(void*, Extent*)>(K1_TEXT_EXTENT)(Part(label, kLabelText), &measured);
    return measured.width;
}

Extent g_messageRow{};     // the combat-mode message's row in the Xbox layout (ApplyXbox)

// A label's font as its string is drawn (K1FontInfo.h), and its line's height in pixels.
struct LabelFont : KmrpFontK1
{
    int lineHeight = 0;
};

bool FontOfLabel(void* label, LabelFont& out)
{
    if (!KmrpFontOfStringK1(At<void*>(Part(label, kLabelText), 0x14), out)) return false;
    out.lineHeight = static_cast<int>(out.height * out.scale * 100.0f + 0.5f);
    return out.lineHeight > 0;
}

// A text's width in that font: the sum of its glyphs' widths, rounded up.
int WideIn(const LabelFont& f, const char* text)
{
    if (!text) return 0;
    float sum = 0.0f;
    for (; *text; ++text) {
        sum += f.Span(*text) * f.texels + f.spacing;
    }
    return static_cast<int>(sum * f.scale * 100.0f + 0.999f);
}

// Called before each draw while the Xbox layout is up, and once more as it is taken
// off, when the pad is no longer the device in use and the game's line comes back.
void CombatMessage(void* hud, void* client, int width)
{
    const Extent messageWas = g_messageRow, backWas = g_messageRow;
    static bool changed = false;
    static String before, after, nothing;
    static bool split = false, tried = false;
    void* message = Part(hud, kHudMessage);
    void* back = Part(hud, kHudMessageBack);
    void* button = KmrpGuiCueK1(hud, kHudMessage);
    if (!tried && client) {
        tried = true;
        String whole;
        reinterpret_cast<void*(__thiscall*)(void*, String*, int)>(K1_GET_GUI_STRING)(client, &whole, kEngagedPadString);
        // The engine has already turned the token into one character, 0x11, which is
        // the B button in the Xbox game's font (seen in the running game: "COMBAT MODE
        // engaged. [0x11] to disengage."); the PC fonts have nothing there.
        const char* token = whole.text ? std::strchr(whole.text, kButtonCharacter) : nullptr;
        if (token) {
            char left[256] = {}, right[256] = {};
            std::size_t n = static_cast<std::size_t>(token - whole.text);
            while (n > 0 && whole.text[n - 1] == ' ') --n;
            if (n < sizeof left) std::memcpy(left, whole.text, n);
            const char* rest = token + 1;
            while (*rest == ' ') ++rest;
            strncpy_s(right, rest, _TRUNCATE);
            using Make = void*(__thiscall*)(String*, const char*);
            reinterpret_cast<Make>(K1_EXOSTRING_CTOR)(&before, left);
            reinterpret_cast<Make>(K1_EXOSTRING_CTOR)(&after, right);
            reinterpret_cast<Make>(K1_EXOSTRING_CTOR)(&nothing, "");
            split = before.text && after.text;
        }
        reinterpret_cast<void(__thiscall*)(String*)>(K1_EXOSTRING_DTOR)(&whole);
    }
    const bool engaged = split && button && IsControllerInputActiveK1() &&
        At<unsigned>(hud, kHudMessageNumber) == kEngagedString &&
        (At<int>(message, kControlFlags) & kControlVisible) != 0;
    void* messageText = Part(message, kLabelTextParams);
    void* backText = Part(back, kLabelTextParams);
    if (engaged) {
        // The first half keeps its centred text in a rectangle as wide as the text,
        // which ends it at the button; the second half's label starts its text at
        // its left. (Writing the alignment into the text parameters here changed
        // nothing on screen, 2026-10-05.) The second half takes the first's colour
        // and opacity, which the engine sets per message and fades.
        SetText(message, &before);
        SetText(back, &after);
        reinterpret_cast<void(__thiscall*)(void*, void*)>(K1_TEXT_SET_COLOUR)(backText, Part(messageText, kTextColour));
        At<float>(backText, kTextOpacity) = At<float>(messageText, kTextOpacity);
        // The whole line centred: the two texts' widths, with the button between.
        // Everything from the line's own height, as the pause notice is made: the
        // picture's glyph 80% of the line, nine sixteenths of a line between it
        // and the words, and each text's width from its font, so that neither can
        // break. Until 2026-10-09 the picture was 22 px and the gaps 9, right beside a
        // 16 px font, and the widths were the engine's, to the nearest 10: at 3840x2160
        // the picture was a dot and "COMBAT MODE ENGAGED." stood on two lines (the
        // maintainer saw it on the Mac on a 4K television; tracker item 25). The engine's
        // measure is kept where it is the larger, and the old numbers where the font
        // cannot be read.
        LabelFont font;
        const bool measured = FontOfLabel(message, font);
        const int lineHeight = measured ? font.lineHeight : 16;
        // The picture's glyph 80% of the line by the one rule (K1GlyphSize.h; issue 131),
        // a square picture (SquarePictureSide); until 2026-12-08 a line and three eighths.
        const int size = measured ? KmrpGlyphSize::SquarePictureSide(lineHeight) : kButtonSize;
        const int gap = measured ? (lineHeight * 9 + 8) / 16 : kButtonGap;
        const int slack = measured ? lineHeight / 2 : 0;
        int first = LineWidth(message), second = LineWidth(back);
        if (measured) {
            const int wide = WideIn(font, before.text);
            if (wide > first) first = wide;
            LabelFont own;
            const int rest = WideIn(FontOfLabel(back, own) ? own : font, after.text);
            if (rest > second) second = rest;
        }
        const int total = first + gap + size + gap + second;
        const int joint = (width - total) / 2 + first;
        // The first text is centred in its rectangle, which has half a line to spare on
        // either side of it.
        SetExtent(message, {joint - first - slack, messageWas.top, first + 2 * slack, messageWas.height});
        SetExtent(button, {joint + gap, messageWas.top + (messageWas.height - size) / 2, size, size});
        const int from = joint + gap + size + gap;
        // The second label's text starts at its top left (the layout's alignment for
        // it, which the engine keeps), the first's is centred in its row: the second
        // is given the row the first's text is on. (Seen 2026-10-05: "to disengage."
        // eight pixels higher than "COMBAT MODE engaged.")
        const int line = reinterpret_cast<int(__thiscall*)(void*)>(kTextHeight)(Part(message, kLabelText));
        const int down = line > 0 && line < messageWas.height ? (messageWas.height - line) / 2 : 0;
        SetExtent(back, {from, messageWas.top + down, width - from, messageWas.height - down});
        changed = true;
        return;
    }
    if (button) SetExtent(button, {kParked, kParked, kButtonSize, kButtonSize});
    if (changed) {
        changed = false;
        SetExtent(message, messageWas);
        SetExtent(back, backWas);
        SetText(back, &nothing);
        // The game's own line again, if it is still this message (the mouse came back).
        if (client && At<unsigned>(hud, kHudMessageNumber) == kEngagedString) {
            String own;
            reinterpret_cast<void*(__thiscall*)(void*, String*, int)>(K1_GET_GUI_STRING)(client, &own, static_cast<int>(kEngagedString));
            SetText(message, &own);
            reinterpret_cast<void(__thiscall*)(String*)>(K1_EXOSTRING_DTOR)(&own);
        }
    }
}

// The first place, as KmrpXboxHudK1 decided it and KmrpXboxHudBarsK1 draws it.
struct FirstPlace {
    bool draw = false, selected = false;
    char icon[16] = {};
    Extent frame{}, picture{};
    int empties = 0;
    Extent empty[kRowPlaces]{};      // the places with no slot shown: a dim frame each
    int width = 0, height = 0;
} g_first;

// The name frame's three slices, for a name taller than its row, as KmrpXboxHudK1
// placed them and KmrpXboxHudBarsK1 draws them.
struct NameSlices {
    bool draw = false;
    int hostile = 0;
    Extent top{}, middle{}, bottom{};
    int width = 0, height = 0;
} g_nameSlices;

// The strip the Xbox game lays across the top of the screen in combat mode, with the
// combat-mode message on it and a thin line in the text's blue along its lower edge;
// the target's name bar and the minimap stand below it while it is there (the
// maintainer's frames of the Xbox game: the strip ends 57 units down of 480, and the
// name bar and minimap are 26 lower than without it). The PC HUD has neither. The
// strip and line are drawn before the panel with the spare label, in two plain
// textures of the game's.
constexpr int kStripHeight = 44;        // the Xbox strip is 57; the maintainer asked for less (2026-10-05)
constexpr int kStripShift = 14;         // 26 on the Xbox, under its taller strip
constexpr float kStripAlpha = 0.55f;
constexpr float kLineColour[3] = {0.32f, 0.46f, 0.92f};   // the HUD text's blue (the layout's TEXT colour)
constexpr char kStripFill[16] = "blackfill";
constexpr char kLineFill[16] = "whitefill";
constexpr std::ptrdiff_t kParamsColour = 0x10;         // three floats
constexpr std::ptrdiff_t kHudMapBorder = 0x5CC0;       // LBL_MAPBORDER
constexpr std::ptrdiff_t kHudMapButton = 0x6098;       // BTN_MINIMAP
constexpr std::ptrdiff_t kHudMapWindowTop = 0x6084;    // the rectangle the map is drawn in: left, TOP, width, height

// ---- The layout, applied to the live controls.
//
// The game always loads its own HUD layout (or whatever layout another mod put in
// its place). While the pad is the device in use, each control is moved to its Xbox
// place for the screen the game is drawing and given its Xbox art; when the mouse or
// keyboard takes over, each is put back exactly as it was. Nothing is read from a
// layout file, so the screen's size and shape do not matter, and neither does which
// file the game loaded.
//
// tools/build_xbox_hud.py makes the table. A control is found by its offset in
// CSWGuiMainInterface, where the executable builds it whatever the file says.
enum Kind : unsigned char { kLabel, kButton, kToggle, kProgress };
enum Side : unsigned char { kLeft, kRight, kCentre, kRelative };
enum Edge : unsigned char { kTop, kBottom };
enum : unsigned char { kHide = 1, kRow = 2, kSetFont = 4, kParty = 8 };
struct Piece {
    unsigned short offset;
    Kind kind;
    Side side;
    Edge edge;
    short box[4];
    signed char places;
    unsigned char flags;
    const char* fill;
    const char* hilight;
    const char* progress;
};
#include "K1XboxHudLayout.inc"
constexpr int kPieceCount = static_cast<int>(sizeof kPieces / sizeof kPieces[0]);

// A progress bar's two CSWGuiBorders are at +0x68 and +0xDC, each with its
// parameters 0x14 in. A label's font: CSWGuiTextParams keeps the name the layout
// gave at +0x3C (20 bytes) and SetBaseFont (0x00415DD0) takes a new one, adds the
// letter the engine picks for the screen's width and the player's font option
// (CSWGuiManager::GetUpdatedFontName, 0x0040B360) and loads it, as the layout's
// loader does (decompiled, 2026-10-05).
constexpr std::ptrdiff_t kBarBorderParams = 0x7C;
constexpr std::ptrdiff_t kBarFillParams = 0xF0;
constexpr std::ptrdiff_t kTextFontName = 0x3C;
constexpr std::uintptr_t kSetBaseFont = K1_TEXT_SET_BASE_FONT;   // CSWGuiTextParams::SetBaseFont(CResRef*)
// What the HUD worked out from its layout when it was built, and keeps beside the
// controls: the bottom edge the action description grows up from
// (SetActionDescription, 0x00685560, reads +0xA454), and the rectangle the map is
// drawn in (+0x6080, LBL_MAPVIEW's in the layout file).
constexpr std::ptrdiff_t kHudDescriptionBottom = 0xA454;
constexpr std::ptrdiff_t kHudMapWindow = 0x6080;       // left, top, width, height
// The player's arrow, LBL_ARROW, drawn in that rectangle and placed in it, as its
// left and top in the rectangle. The HUD's constructor (0x0068C100) centres it once,
// and nothing in the engine moves or sizes it after: DrawMap (0x0068AB10) draws it
// turned about its own extent, as it stands. So this layout sizes and centres it
// whenever it sizes the map (issue 66), at the game's share of the window: LBL_ARROW 32 in
// LBL_MAPVIEW 120 in every one of its HUD files. The picture is magnified by the window
// over 120 (KMRP's .kmz), so the arrow is the game's size among the rooms. KMRP's PC HUD
// uses the same number (K1PcHudLayout.h, kPcArrowShare); this patch keeps its own copy, as
// it uses nothing of KMRP's. The first version (2026-12-06) took the PC table's 48 in 270.
constexpr std::ptrdiff_t kHudArrow = 0x5F40;
constexpr double kArrowShare = 32.0 / 120.0;
constexpr std::ptrdiff_t kHudQueueButton = 0x6CD0;     // BTN_CLEARONE, which the Y cue follows
// The box a line of speech or a notice appears in is a panel of its own,
// CSWGuiBarkBubble, which CGuiInGame holds at +0x4C. Its Draw (0x006A9CE0) puts it
// back, before every draw, on the rectangle its constructor copied from its layout
// file to +0x1A4 (left, top, width; the height follows the text), so that rectangle
// is what is changed here.
constexpr std::ptrdiff_t kInGameBarkBubble = 0x4C;
constexpr std::ptrdiff_t kBubbleExtent = 0x1A4;
// The minimap's frame art (kmrx_minimap) is a square line from 2.6 to 4.0 of its 64.
constexpr double kMapFrameLine = 4.0;

int* BarkBubble()
{
    void* app = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    void* client = app ? At<void*>(app, 4) : nullptr;
    void* inGame = client ? reinterpret_cast<void*(__thiscall*)(void*)>(K1_GET_IN_GAME_GUI)(client) : nullptr;
    void* bubble = inGame ? At<void*>(inGame, kInGameBarkBubble) : nullptr;
    return bubble ? &At<int>(bubble, kBubbleExtent) : nullptr;
}

// The pause notice ("Paused", or why the game paused itself, and how to go on) is a
// panel of its own too, CSWGuiInGamePause, which CGuiInGame holds at +0x7C. Each time
// the game pauses, its OnPanelAdded (0x006C02F0) has the HUD place it
// (CSWGuiMainInterface::SetupPauseGuiExtent, 0x00688DB0): three pixels in from the
// screen's right edge, under the Equipment button of the PC's row of menu buttons.
// The Xbox-style HUD shows no such row and parks its buttons, so the notice went
// with them and a paused game said nothing (the maintainer saw it, 2026-10-06). The
// Xbox game has it at the top, left of the minimap ("ENEMY SIGHTED!"), so that is
// where it is put while this HUD is up: level with the minimap's frame and as far
// from it as the frame is from the screen's edge, both read from the frame as it
// stands. The panel's size and text are the game's.
constexpr std::ptrdiff_t kInGamePause = 0x7C;
// The marker on the target. CSWGuiMainInterface::UpdateIndicator (0x0068A310) draws
// one control (+0x5A2C) either as the circle on the target (friendlyreticle2,
// hostilereticle2, combatreticle) or, when the target's point on screen is outside
// the rectangle of LBL_ARROW_MARGIN (+0xBF6C), as an arrow on that rectangle's edge
// (friendlyarrow, hostilearrow), which is how the PC HUD points at a target hidden
// behind its bars. The rectangle is the layout's, made for the PC HUD's bars, and
// in KMRP's HUD for 3440x1440 (mipc210x7.gui) it is 3, 129, 2554, 501: a target in
// the lower half of the screen got the arrow, standing on its head, and no circle
// (the maintainer saw it with this HUD, 2026-10-06; on the Xbox the circle is the
// mark of the target). So while this HUD is up the rectangle is the screen between
// this HUD's own top and bottom parts: from under the target's name frame to the
// top of the action box, the screen's width less the frame's distance from the left
// edge on either side.
constexpr std::ptrdiff_t kHudArrowMargin = 0xBF6C;     // LBL_ARROW_MARGIN
// The circle's size is 16 to 64 pixels by the target's distance (UpdateIndicator's
// 0x40 less a share of the distance), whatever the screen: the Xbox's sizes on its
// 480 lines, where a target a few steps off has a circle a sixth of the screen's
// height across (the maintainer's Xbox screenshot, 2026-10-06), and a dot at
// 3440x1440. So with this HUD the circle is scaled by the screen's height over 480,
// about its middle, after the engine has placed it.
constexpr std::ptrdiff_t kHudMarker = 0x5A2C;          // the label UpdateIndicator draws the circle or the arrow on
constexpr std::ptrdiff_t kHudNameFrame = 0x17C8;       // LBL_NAMEBG, the target's name frame
constexpr std::ptrdiff_t kHudActionBox = 0x1BC8;       // LBL_MOULDING1, the action box
constexpr std::uintptr_t kSetupPauseExtent = 0x00688DB0;   // CSWGuiMainInterface::SetupPauseGuiExtent(CSWGuiExtent*)

void* PausePanel()
{
    void* app = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    void* client = app ? At<void*>(app, 4) : nullptr;
    void* inGame = client ? reinterpret_cast<void*(__thiscall*)(void*)>(K1_GET_IN_GAME_GUI)(client) : nullptr;
    return inGame ? At<void*>(inGame, kInGamePause) : nullptr;
}

// What the notice says. The panel has a label for the reason ("PAUSED"; "End of
// Combat Round"), a label under it for how to go on ("PRESS THE PAUSE BUTTON TO
// CONTINUE", pause.gui's text) and a button over both for the mouse. For two reasons
// the PC puts both lines in the first label and hides the second: "ENEMY SIGHTED!
// / Press the Pause key (<Pause> or Pause) to continue" and "MINE SIGHTED! / Press
// the Pause button to continue" (CSWGuiInGamePause::SetPauseReason, 0x006C00C0).
//
// With this HUD the notice is one line, "PAUSED. PRESS [the button] TO CONTINUE",
// the button that pauses drawn as the pad in use has it (the maintainer's wording,
// 2026-10-06). That is LB, the Xbox game's White ("White to continue"), or the
// button Pause was moved to; until 2026-10-19 it was RT, in a lighter drawing of
// the trigger made for this line. The picture is the panel's own button, which
// nothing clicks while the pad is in use (PauseNotice, below). The words are
// English and are used only where the game's own line is the English one; another
// language keeps its lines.
constexpr std::ptrdiff_t kPauseReason = 0x64;          // CSWGuiLabel
constexpr std::ptrdiff_t kPausePress = 0x1A4;          // CSWGuiLabel
constexpr std::ptrdiff_t kPauseButton = 0x2E4;         // CSWGuiButton
constexpr int kPausePressString = 48384;               // dialog.tlk: "PRESS THE PAUSE BUTTON TO CONTINUE"

void* Dress(void* control, Kind kind, int which)     // 0 the fill, 1 the focused fill, 2 a bar's filling
{
    switch (kind) {
    case kLabel: return which == 0 ? Part(control, kLabelBorderParams) : nullptr;
    case kButton: return which == 0 ? Part(control, kButtonBorderParams) : which == 1 ? Part(control, kButtonHilightParams) : nullptr;
    case kProgress: return which == 0 ? Part(control, kBarBorderParams) : which == 2 ? Part(control, kBarFillParams) : nullptr;
    default: return nullptr;
    }
}

void SetFillName(void* params, const char* name)
{
    char padded[16] = {};      // the engine reads all 16 bytes of a resource's name
    for (int i = 0; i < 16 && name[i]; ++i) padded[i] = name[i];
    SetFill(params, padded);
}

void SetFont(void* label, const char* name)
{
    char padded[16] = {};
    for (int i = 0; i < 16 && name[i]; ++i) padded[i] = name[i];
    reinterpret_cast<void(__thiscall*)(void*, const char*)>(kSetBaseFont)(Part(label, kLabelTextParams), padded);
}

// ---- The sizes of this HUD's parts, from the HUD Size page in KMRP's Graphics Options
// (K1HudOptions.cpp, since 2026-10-18): the action menu, the party, the minimap, the
// target's bar at the top left and the Disengage button, each made larger or smaller
// about its corner of the screen, 50% being the HUD as it was. The page is KMRP's, and
// this patch works without KMRP. Only while KMRP is loaded does it read the page's
// section of swkotor.ini:
// once, and again whenever the file has been written since (looked at twice a second
// at most, which costs a file's attributes), so a slider moved on the page shows on
// the HUD when the game is back. Without KMRP every part stays at the standard 50%,
// even when that INI section remains from an earlier KMRP installation.
using KmrpHudOptions::ElementCount;
using HudSizes = std::array<int, ElementCount>;
const HudSizes& Sizes()
{
    static HudSizes sizes = [] { HudSizes all; all.fill(KmrpHudOptions::Default); return all; }();
    if (!GetModuleHandleW(L"kmrp.dll")) {
        sizes.fill(KmrpHudOptions::Default);
        return sizes;
    }
    static FILETIME written{};
    static DWORD looked = 0;
    static bool once = false;
    const DWORD now = GetTickCount();
    if (once && now - looked < 500) return sizes;
    once = true;
    looked = now;
    wchar_t path[MAX_PATH];
    const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    wchar_t* slash = n && n < MAX_PATH ? wcsrchr(path, L'\\') : nullptr;
    if (!slash || !KmrpSetFileName(path, slash, L"swkotor.ini")) return sizes;
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(path, GetFileExInfoStandard, &data) || !CompareFileTime(&data.ftLastWriteTime, &written))
        return sizes;
    written = data.ftLastWriteTime;
    for (int e = KmrpHudOptions::XboxActions; e < ElementCount; ++e)
        sizes[e] = KmrpHudOptions::Percent(static_cast<int>(
            GetPrivateProfileIntW(KmrpHudOptions::IniSection, KmrpHudOptions::IniKeys[e], KmrpHudOptions::Default, path)));
    return sizes;
}

// Each part's box as the table places it on this screen, before its size, and the size
// it was placed at: what Sized and SizedHeight work from (ApplyXbox sets them).
KmrpHudOptions::Rect g_parts[ElementCount]{};
HudSizes g_placedSizes{};

KmrpHudOptions::Rect AsRect(const Extent& e) { return {e.left, e.top, e.width, e.height}; }
Extent AsExtent(const KmrpHudOptions::Rect& r) { return {r.left, r.top, r.width, r.height}; }
// A rectangle of a part, at the part's size, about the part's corner.
Extent Sized(int element, const Extent& at)
{
    return AsExtent(KmrpHudOptions::ScaleAbout(AsRect(at), g_parts[element], KmrpHudOptions::CornerOf(element),
                                               g_placedSizes[element]));
}
// The screen height a part's lengths are drawn for: the screen's, at the part's size.
// Scale(value, SizedHeight(part, height)) is a length of that part at its size.
int SizedHeight(int element, int height)
{
    return KmrpHudOptions::Round(height * KmrpHudOptions::Factor(g_placedSizes[element]));
}

// The size the mouse and keyboard HUD's minimap is shown at by KMRP (K1PcHud.cpp), or
// 50 without KMRP: the minimap here is the game's own HUD's size (ApplyXbox), and that
// is taken as it would be at 50% so that each HUD's slider sizes only its own.
int PcMinimapSize()
{
    using Applied = int(__cdecl*)(int);
    static Applied applied = [] {
        HMODULE kmrp = GetModuleHandleW(L"kmrp.dll");
        return kmrp ? reinterpret_cast<Applied>(GetProcAddress(kmrp, "KmrpHudAppliedSizeK1")) : nullptr;
    }();
    return applied ? KmrpHudOptions::Percent(applied(KmrpHudOptions::PcMinimap)) : KmrpHudOptions::Default;
}

struct Kept { Extent extent; char art[3][16]; char font[20]; };
struct Layout {
    void* hud = nullptr;
    bool xbox = false;
    int width = 0, height = 0;         // the screen the Xbox layout was applied for
    Kept kept[kPieceCount]{};
    int descriptionBottom = 0, mapWindow[4]{}, menu[8]{};
    Extent queueCue{};
    bool cues = false;
    int bubble[3]{};
    bool bubbleKept = false;
    int bubbleTop = 0;                 // the speech box's top in the Xbox layout, under the name bar
    Extent arrowMargin{};      // LBL_ARROW_MARGIN's rectangle as the layout has it
    Extent arrow{};                    // LBL_ARROW's, as the engine placed it
    bool arrowMarginKept = false;
    float spareAlpha = 1.0f;           // of LBL_MENUBG's fill, which the hooks draw with
    HudSizes sizes{};                  // the parts' sizes the Xbox layout was applied at
} g_layout;

const char* Piece::* const kArt[3] = {&Piece::fill, &Piece::hilight, &Piece::progress};

// The first sight of a HUD object, which is as its layout file and the engine made it.
void Keep(void* hud)
{
    g_layout = Layout{};
    g_layout.hud = hud;
    for (int i = 0; i < kPieceCount; ++i) {
        const Piece& piece = kPieces[i];
        void* control = Part(hud, piece.offset);
        Kept& kept = g_layout.kept[i];
        kept.extent = At<Extent>(control, kControlExtent);
        for (int which = 0; which < 3; ++which)
            if (void* params = Dress(control, piece.kind, which))
                std::memcpy(kept.art[which], &At<char>(params, kParamsFill), 16);
        if (piece.kind == kLabel) std::memcpy(kept.font, &At<char>(control, kLabelTextParams + kTextFontName), 20);
    }
    g_layout.spareAlpha = At<float>(Part(Part(hud, kHudSpareLabel), kLabelBorderParams), kParamsAlpha);
    g_layout.descriptionBottom = At<int>(hud, kHudDescriptionBottom);
    std::memcpy(g_layout.mapWindow, &At<int>(hud, kHudMapWindow), sizeof g_layout.mapWindow);
    std::memcpy(g_layout.menu, &At<int>(Part(hud, kHudTargetMenu), kMenuOrigin), sizeof g_layout.menu);
    g_layout.arrow = At<Extent>(Part(hud, kHudArrow), kControlExtent);
}

Extent Placed(const Piece& piece, const Kept& kept, int width, int height)
{
    const int x = piece.box[0], y = piece.box[1];
    const int w = Scale(piece.box[2], height), h = Scale(piece.box[3], height);
    if (piece.flags & kHide) return {kParked, kParked, kept.extent.width, kept.extent.height};
    if (piece.flags & kParty) {
        // The party's group, smaller about its bottom right corner (build_xbox_hud.py,
        // PARTY_SCALE). Lengths here need not be whole units, so they are scaled as
        // they are and rounded half up once.
        const double f = kPartyScale / 100.0;
        auto exact = [height](double units) { return static_cast<int>(units * height / kBaseHeight + 0.5); };
        const int pw = exact(piece.box[2] * f), ph = exact(piece.box[3] * f);
        if (piece.side == kRelative) return {exact(x * f), exact(y * f), pw > 0 ? pw : 1, ph > 0 ? ph : 1};
        return {width - exact(kLayoutWidth - kOutX - kPartyCorner[0] + (kPartyCorner[0] - x) * f),
                height - exact(kLayoutHeight - kOutY - kPartyCorner[1] + (kPartyCorner[1] - y) * f),
                pw > 0 ? pw : 1, ph > 0 ? ph : 1};
    }
    if (piece.flags & kRow) return {0, Scale(y, height), width, h};
    if (piece.side == kRelative) return {Scale(x, height), Scale(y, height), w > 0 ? w : 1, h > 0 ? h : 1};
    int left;
    if (piece.side == kLeft) left = Scale(x - kOutX, height);
    else if (piece.side == kRight) left = width - Scale(kLayoutWidth - x - kOutX, height);
    else left = x >= kLayoutWidth / 2 ? width / 2 + Scale(x - kLayoutWidth / 2, height)
                                       : width / 2 - Scale(kLayoutWidth / 2 - x, height);
    const int top = piece.edge == kTop ? Scale(y, height) : height - Scale(kLayoutHeight - y - kOutY, height);
    return {left + piece.places * Scale(kSlotPitch, height), top, w > 0 ? w : 1, h > 0 ? h : 1};
}

void ReadRow(void* hud, int height);

// Each portrait's frame, put around the portrait as it stands in pixels, with its two
// bars. The table's rectangles for the three frames are the Xbox layout's, in whole
// units, and no two of them hold their portrait alike: scaled, one portrait showed a
// black strip of the frame's panel under it, one beside it, and the leader's none
// (the maintainer saw it, 2026-10-05). The frame's art has lines three pixels thick
// for this (tools/build_xbox_hud_art.py), and the frame is sized and placed here, the
// same way for all three. Above and below, the portrait's edge falls in the middle of
// the frame's line. At the sides the art has a black hairline between the picture and
// each lens, running from the frame's outline at the top to its outline at the bottom
// (the maintainer asked for it from a picture of the Xbox game, 2026-10-05, and for it
// to join the arcs' own black edges), and the portrait's side edges go exactly on the
// hairlines' inner edges. The frame is a whole number of pixels wide, so of the two
// widths nearest the exact one, the one that puts those edges closest is taken.
constexpr std::ptrdiff_t kPartyFrame = 0x1FB0, kPartyPortrait = 0x25F0;   // LBL_BACK1, LBL_CHAR1
constexpr std::ptrdiff_t kPartyVitality = 0x2730, kPartyForce = 0x2880;   // PB_VIT1, PB_FORCE1
// What shares the portrait's rectangle: LBL_CHAR1, BTN_CHAR1, LBL_DEBILATATED1, LBL_LVLUPBG1, LBL_LEVELUP1.
constexpr std::ptrdiff_t kPartyPictures[] = {0x25F0, 0x2C50, 0x20F0, 0x24B0, 0x2370};

void FramePortraits(void* hud)
{
    auto nearest = [](double v) { return static_cast<int>(v + 0.5); };
    for (int member = 0; member < 3; ++member) {
        const std::ptrdiff_t at = member * kPartySize;
        Extent portrait = At<Extent>(Part(hud, kPartyPortrait + at), kControlExtent);
        void* frame = Part(hud, kPartyFrame + at);
        const Extent was = At<Extent>(frame, kControlExtent);
        if (portrait.width <= 0 || portrait.height <= 0 || was.width <= 0) continue;
        Extent now{};
        const double panel = (64.0 - 2 * kPortraitInset[0]) / 64.0;       // the picture's share of the frame's width
        const int under = static_cast<int>(std::floor(portrait.width / panel));
        double off = 4.0;
        for (int width = under; width <= under + 1; ++width) {
            const double left = portrait.left - width * kPortraitInset[0] / 64.0;
            const double miss = std::fabs(left - std::floor(left + 0.5)) + std::fabs(width * panel - portrait.width) / 2.0;
            if (miss < off) {
                off = miss;
                now.width = width;
                now.left = static_cast<int>(std::floor(left + 0.5));
            }
        }
        // The hairline is a share of the frame, and its edges seldom fall on a pixel's:
        // beside a small portrait (the two companions' at 1280x960) it came to under a
        // pixel, a grey smear on one side and nothing on the other. So the picture is
        // kept a whole pixel clear of each lens, counted from the first pixel the lens
        // does not touch: one full pixel of black shows on each side at any size, and
        // the picture gives up a pixel or two for it, in height as in width (the
        // maintainer's direction, 2026-10-05: "their pictures need to be smaller so
        // both lines are showing on both sides").
        {
            const double lens = (kPortraitInset[0] - kPortraitHairline) / 64.0;      // the lens's inner edge
            const int left = static_cast<int>(std::ceil(now.left + now.width * lens - 0.05)) + 1;
            const int right = static_cast<int>(std::floor(now.left + now.width * (1.0 - lens) + 0.05)) - 1;
            if ((left > portrait.left || right < portrait.left + portrait.width) && right - left > 8) {
                const int less = portrait.width - (right - left);
                portrait = {left, portrait.top + less / 2, right - left, portrait.height - less};
                for (const std::ptrdiff_t part : kPartyPictures) SetExtent(Part(hud, part + at), portrait);
            }
        }
        now.height = nearest(portrait.height * 64.0 / (64.0 - 2 * kPortraitInset[1]));
        now.top = nearest(portrait.top + portrait.height / 2.0 - now.height / 2.0);
        SetExtent(frame, now);
        // The bars, on the frame's two sides and as tall as it. Each is as wide as its
        // art is (16 to 64 of its height) and reaches 9/78 of the frame's width into
        // the frame, which is how the layout has the leader's. It has the companions'
        // bars wider for their height and further in, and their vitality arcs' ends
        // lay over the lens and onto the picture's corners (the maintainer saw it on
        // the second portrait, 2026-10-05), so all three are placed the leader's way.
        const int reach = nearest(now.width * 9.0 / 78.0);
        Extent bar{0, now.top, nearest(now.height * 16.0 / 64.0), now.height};
        bar.left = now.left + reach - bar.width;
        SetExtent(Part(hud, kPartyVitality + at), bar);
        bar.left = now.left + now.width - reach;
        SetExtent(Part(hud, kPartyForce + at), bar);
    }
}

// The part of the HUD a piece belongs to (K1HudOptionsPolicy.h), or -1.
int ElementOf(const Piece& piece)
{
    if (piece.flags & kHide) return -1;
    return KmrpHudOptions::XboxElementOf(piece.offset, (piece.flags & kParty) != 0, (piece.flags & kRow) != 0,
                                         piece.side == kLeft && piece.edge == kBottom);
}

void ApplyXbox(void* hud, int width, int height)
{
    // Each piece where the table puts it, then at its part's size about the part's
    // corner (since 2026-10-18). A part's box is all its pieces on the screen; the
    // portraits' combat-effect arrows, which the engine keeps relative to their
    // portrait, are sized from their own origin.
    HudSizes sizes = Sizes();
    Extent placed[kPieceCount];
    bool seen[ElementCount] = {};
    for (int i = 0; i < kPieceCount; ++i) {
        const Piece& piece = kPieces[i];
        placed[i] = Placed(piece, g_layout.kept[i], width, height);
        const int element = ElementOf(piece);
        if (element < 0 || piece.side == kRelative) continue;
        const KmrpHudOptions::Rect r = AsRect(placed[i]);
        if (!seen[element]) { g_parts[element] = r; seen[element] = true; continue; }
        KmrpHudOptions::Rect& box = g_parts[element];
        const int right = (std::max)(box.left + box.width, r.left + r.width), bottom = (std::max)(box.top + box.height, r.top + r.height);
        box.left = (std::min)(box.left, r.left);
        box.top = (std::min)(box.top, r.top);
        box.width = right - box.left;
        box.height = bottom - box.top;
    }
    // Each part at its size, or as large as the screen holds it (FittingSize).
    for (int e = KmrpHudOptions::XboxActions; e < ElementCount; ++e)
        if (seen[e]) sizes[e] = KmrpHudOptions::FittingSize(g_parts[e], KmrpHudOptions::CornerOf(e), sizes[e], width, height);
    g_placedSizes = sizes;
    for (int i = 0; i < kPieceCount; ++i) {
        const Piece& piece = kPieces[i];
        void* control = Part(hud, piece.offset);
        const int element = ElementOf(piece);
        Extent at = placed[i];
        if (element >= 0 && piece.side == kRelative) {
            const double f = KmrpHudOptions::Factor(sizes[element]);
            at = {KmrpHudOptions::Round(at.left * f), KmrpHudOptions::Round(at.top * f),
                  (std::max)(1, KmrpHudOptions::Round(at.width * f)), (std::max)(1, KmrpHudOptions::Round(at.height * f))};
        } else if (element >= 0) {
            at = Sized(element, at);
        }
        SetExtent(control, at);
        for (int which = 0; which < 3; ++which) {
            const char* name = piece.*kArt[which];
            void* params = Dress(control, piece.kind, which);
            if (name && params) SetFillName(params, name);
        }
        if (piece.flags & kSetFont) SetFont(control, kLayoutFont);
    }
    FramePortraits(hud);
    // The box's upper half down to a pixel inside its lower one (build_xbox_hud.py).
    {
        void* upper = Part(hud, kHudMouldings);
        Extent box = At<Extent>(upper, kControlExtent);
        box.height = At<Extent>(Part(upper, 2 * kLabelSize), kControlExtent).top + kSeamOverlap - box.top;
        SetExtent(upper, box);
    }
    {
        // The action description's bottom edge, which the box grows up from, with the
        // action menu at its size.
        const int bottom = height - Scale(kLayoutHeight - kDescriptionBottom - kOutY, height);
        const Extent edge = Sized(KmrpHudOptions::XboxActions, {0, bottom, 1, 1});
        At<int>(hud, kHudDescriptionBottom) = edge.top;
    }
    // The minimap is the size the game's own HUD has it, so that it does not change
    // size with the device (the maintainer's direction, 2026-10-05; the Xbox layout's
    // is smaller, 109 px against 120 at 1024x768). Its frame keeps the Xbox frame's
    // top right corner, and the button and the rectangle the map is drawn in keep
    // their places inside the frame.
    {
        void* border = Part(hud, kHudMapBorder);
        void* button = Part(hud, kHudMapButton);
        Extent wasBorder{}, wasButton{};
        for (int i = 0; i < kPieceCount; ++i) {
            if (kPieces[i].offset == kHudMapBorder) wasBorder = g_layout.kept[i].extent;
            if (kPieces[i].offset == kHudMapButton) wasButton = g_layout.kept[i].extent;
        }
        const Extent xbox = At<Extent>(border, kControlExtent);
        const int left = xbox.left + xbox.width - wasBorder.width, top = xbox.top;
        // The frame is fitted around the map, not taken from the layout: the Xbox
        // frame's art is a square line, and the PC layout's own frame control need not
        // be the map's size (beside KMRP, whose HUD is scaled, the map stood out of the
        // frame on two sides; the maintainer saw it, 2026-10-05). The map's edges go on
        // the inner edge of the line, 4 of the art's 64 in, and the whole keeps the
        // Xbox frame's top right corner.
        // The game's own HUD's map, as at 50% on KMRP's page, then at this HUD's
        // minimap size (since 2026-10-18), its button with it.
        const double mapScale = KmrpHudOptions::Factor(sizes[KmrpHudOptions::XboxMinimap]) /
                                KmrpHudOptions::Factor(PcMinimapSize());
        const int mapWidth = (std::max)(1, KmrpHudOptions::Round(g_layout.mapWindow[2] * mapScale));
        const int mapHeight = (std::max)(1, KmrpHudOptions::Round(g_layout.mapWindow[3] * mapScale));
        Extent frame{};
        frame.width = static_cast<int>(mapWidth * 64.0 / (64.0 - 2 * kMapFrameLine) + 0.5);
        frame.height = static_cast<int>(mapHeight * 64.0 / (64.0 - 2 * kMapFrameLine) + 0.5);
        frame.left = xbox.left + xbox.width - frame.width;
        frame.top = top;
        const int mapLeft = frame.left + (frame.width - mapWidth) / 2, mapTop = frame.top + (frame.height - mapHeight) / 2;
        SetExtent(border, frame);
        SetExtent(button, {mapLeft + KmrpHudOptions::Round((wasButton.left - g_layout.mapWindow[0]) * mapScale),
                           mapTop + KmrpHudOptions::Round((wasButton.top - g_layout.mapWindow[1]) * mapScale),
                           (std::max)(1, KmrpHudOptions::Round(wasButton.width * mapScale)),
                           (std::max)(1, KmrpHudOptions::Round(wasButton.height * mapScale))});
        int* map = &At<int>(hud, kHudMapWindow);
        map[0] = mapLeft;
        map[1] = mapTop;
        map[2] = mapWidth;
        map[3] = mapHeight;
        const int arrow = (std::max)(1, KmrpHudOptions::Round((std::min)(mapWidth, mapHeight) * kArrowShare));
        SetExtent(Part(hud, kHudArrow), {(mapWidth - arrow) / 2, (mapHeight - arrow) / 2, arrow, arrow});
        (void)left;
    }
    g_messageRow = {0, Scale(kMessageRow[0], height), width, Scale(kMessageRow[1], height)};
    // The pad's two cues on the HUD, labels the patch's own layout adds (they are
    // missing when another mod's layout is loaded, and then there is nothing to do).
    void* queueCue = KmrpGuiCueK1(hud, kHudQueueButton);
    void* messageCue = KmrpGuiCueK1(hud, kHudMessage);
    if (!g_layout.cues) {
        g_layout.cues = true;
        if (queueCue) g_layout.queueCue = At<Extent>(queueCue, kControlExtent);
    }
    if (queueCue)
        SetExtent(queueCue, Sized(KmrpHudOptions::XboxDisengage,
                                  {width / 2 - Scale(kLayoutWidth / 2 - kQueueCue[0], height),
                                   height - Scale(kLayoutHeight - kQueueCue[1] - kOutY, height),
                                   Scale(kQueueCue[2], height), Scale(kQueueCue[3], height)}));
    // The speech box: from just left of the target's bar, right under it.
    if (int* bubble = BarkBubble()) {
        if (!g_layout.bubbleKept) {
            g_layout.bubbleKept = true;
            std::memcpy(g_layout.bubble, bubble, sizeof g_layout.bubble);
        }
        // With the target's bar at its size: the box stays under it.
        const Extent box = Sized(KmrpHudOptions::XboxTargetBar,
                                 {Scale(kBark[0] - kOutX, height), Scale(kBark[1], height), Scale(kBark[2], height), 1});
        bubble[0] = box.left;
        bubble[1] = box.top;
        bubble[2] = box.width;
        g_layout.bubbleTop = box.top;  // KmrpXboxHudK1 moves it down with the name bar
    }
    g_layout.xbox = true;
    g_layout.width = width;
    g_layout.height = height;
    g_layout.sizes = Sizes();          // as asked, to see a change; g_placedSizes holds them as drawn
    ReadRow(hud, height);
}

struct Row {
    void* hud = nullptr;
    int height = 0;        // the viewport height the row was read at
    int nameTop = 0, mapBorderTop = 0, mapButtonTop = 0, mapWindowTop = 0;   // as the layout has them
    Extent part[4]{};      // the first personal slot, as the layout has it
    int pitch = 0;
    bool usable = false;
} g_row;

// The layout's own geometry, read from the first two personal slots: nothing in the
// engine moves those. Read again for another HUD object or another screen height.
void ReadRow(void* hud, int height)
{
    g_row = Row{};
    g_row.hud = hud;
    g_row.height = height;
    void* first = Part(hud, kHudPersonalActions);
    void* second = Part(first, kActionSize);
    for (int p = 0; p < 4; ++p) g_row.part[p] = At<Extent>(Part(first, kActionParts[p]), kControlExtent);
    // The table puts the first two personal slots three places apart (kTablePlaces).
    g_row.pitch = (At<Extent>(second, kControlExtent).left - g_row.part[0].left) / (kTablePlaces[1] - kTablePlaces[0]);
    g_row.nameTop = At<Extent>(Part(Part(hud, kHudTargetMenu), kMenuNameLabel), kControlExtent).top;
    g_row.mapBorderTop = At<Extent>(Part(hud, kHudMapBorder), kControlExtent).top;
    g_row.mapButtonTop = At<Extent>(Part(hud, kHudMapButton), kControlExtent).top;
    g_row.mapWindowTop = At<int>(hud, kHudMapWindowTop);
    // The Xbox layout has the frame at its scaled 41 px and a positive pitch. Anything
    // else is not that layout (the file was replaced, or failed to load): leave it be.
    const int frame = Scale(kSmall[0][0], SizedHeight(KmrpHudOptions::XboxActions, height));
    g_row.usable = g_row.pitch > 0 && g_row.part[0].width >= frame - 1 && g_row.part[0].width <= frame + 1 &&
                   g_row.part[0].left >= 0 && g_row.part[0].top >= 0;
}

// The minimap's frame beside another patch. Scaled Kotor (a widescreen patch for
// KOTOR Patch Manager, 1.3.1 read on 2026-10-05) puts LBL_MAPBORDER back on its PC
// place, scaled, inside CSWGuiMainInterface::DrawMap (its hook at 0x0068ABB0, after
// this file's at DrawMap's entry), and sets the map's size, but leaves where the map
// is drawn alone: the map was at the Xbox place and its frame in the opposite corner
// (seen at 1920x1080). So after the panel is drawn the frame is compared with where
// this file put it. If something moved it, the engine's frame is left without art
// while the Xbox layout is up and this file draws one around the map as it is.
// (Without art, not invisible: the engine takes the frame's visibility for "is there
// a minimap", and with none it draws the speech box across the whole screen. Seen
// at 3440x1440 by the maintainer, 2026-10-05.)
Extent g_mapBorderSet{};
bool g_mapBorderForeign = false;
constexpr char kMapFrame[16] = "kmrx_minimap";

// What the hook changes before each draw that the engine does not set again by
// itself: which slots it parked, the frames the engine last gave the target's slots,
// and the arrows it hid.
bool g_parked[7] = {};
// Until 2026-10-18 a parked slot's visibility was kept here (g_shownWhenParked) so
// that it came back as it was: the engine shows some slots while they are empty, their
// empty frame standing for the place, and a slot brought back by its contents alone
// stayed invisible and a place in the row went missing (found on the Mac on
// 2026-10-07, docs/windows-changes-from-macos.md, item 20; brought here 2026-10-09).
// It also brought back as visible a slot whose list had emptied meanwhile, which the
// pad could then choose (the maintainer, 2026-10-18). Since this file draws a dim
// frame in every place with no slot shown (issue #55), an empty slot is now never
// visible: a slot is shown exactly while its list has entries. What the PC HUD had is
// kept for RestorePc alone: whether a slot was visible when this layout hid it, so the
// mouse and keyboard HUD gets its empty frames back as the engine left them.
bool g_pcShown[7] = {};
bool g_hidden[7] = {};
void HideSlot(int slot, void* action)
{
    int& flags = At<int>(action, kControlFlags);
    if (!g_hidden[slot]) { g_pcShown[slot] = (flags & kControlVisible) != 0; g_hidden[slot] = true; }
    flags &= ~kControlVisible;
}
char g_engineFrame[3][2][16] = {};
bool g_arrowsHidden = false;

void* SlotAction(void* hud, int slot)
{
    return slot < 3 ? Part(Part(Part(hud, kHudTargetMenu), kMenuActions), slot * kActionSize)
                    : Part(Part(hud, kHudPersonalActions), (slot - 3) * kActionSize);
}

// The HUD as it was: every control back where the layout file and the engine had it,
// in its own art. `seen` is the target, or null.
void RestorePc(void* hud, void* seen)
{
    void* menu = Part(hud, kHudTargetMenu);
    for (int i = 0; i < kPieceCount; ++i) {
        const Piece& piece = kPieces[i];
        const Kept& kept = g_layout.kept[i];
        void* control = Part(hud, piece.offset);
        SetExtent(control, kept.extent);
        // Every fill, not only the ones the table changes: the hooks borrow two parked
        // controls to draw with (LBL_MENUBG, BTN_MSG), and LBL_MENUBG is the dark
        // backing of the PC HUD's menu buttons. (Left in the last art drawn with it,
        // the buttons had no backing after a swap; the maintainer saw it, 2026-10-05.)
        for (int which = 0; which < 3; ++which)
            if (void* params = Dress(control, piece.kind, which)) SetFill(params, kept.art[which]);
        if (piece.flags & kSetFont) SetFont(control, kept.font);
    }
    At<float>(Part(Part(hud, kHudSpareLabel), kLabelBorderParams), kParamsAlpha) = g_layout.spareAlpha;
    At<int>(hud, kHudDescriptionBottom) = g_layout.descriptionBottom;
    std::memcpy(&At<int>(hud, kHudMapWindow), g_layout.mapWindow, sizeof g_layout.mapWindow);
    std::memcpy(&At<int>(menu, kMenuOrigin), g_layout.menu, sizeof g_layout.menu);
    SetExtent(Part(hud, kHudArrow), g_layout.arrow);
    if (g_layout.cues) {
        if (void* cue = KmrpGuiCueK1(hud, kHudQueueButton)) SetExtent(cue, g_layout.queueCue);
    }
    if (g_layout.bubbleKept)
        if (int* bubble = BarkBubble()) std::memcpy(bubble, g_layout.bubble, sizeof g_layout.bubble);
    g_mapBorderForeign = false;        // its art came back with the other controls', above
    // The slots. The engine frames a target's slots when the target changes, and
    // shows a slot's button and arrows when its contents change, not every frame.
    for (int slot = 0; slot < 7; ++slot) {
        void* action = SlotAction(hud, slot);
        if (slot < 3) {
            if (g_engineFrame[slot][0][0]) SetFill(Part(action, kButtonBorderParams), g_engineFrame[slot][0]);
            if (g_engineFrame[slot][1][0]) SetFill(Part(action, kButtonHilightParams), g_engineFrame[slot][1]);
        }
        const int count = slot < 3 ? At<int>(menu, kMenuActionLists + slot * 0xC + 4)
                                   : At<int>(hud, kHudPersonalLists + (slot - 3) * 0xC + 4);
        // A slot this layout hid comes back as the PC HUD had it: shown if its list has
        // entries, and an empty one as the engine left it (some it shows empty).
        if (g_hidden[slot]) {
            if (count > 0 || g_pcShown[slot]) At<int>(action, kControlFlags) |= kControlVisible;
            else At<int>(action, kControlFlags) &= ~kControlVisible;
            g_hidden[slot] = false;
        }
        g_parked[slot] = false;
        if (slot == 0 && g_arrowsHidden && count > 1) {
            At<int>(Part(action, kActionParts[2]), kControlFlags) |= kControlVisible;
            At<int>(Part(action, kActionParts[3]), kControlFlags) |= kControlVisible;
        }
    }
    g_arrowsHidden = false;
    // The box's text was this file's ("Attack", "No Action"); the PC HUD has one
    // only while a slot is pointed at.
    void* nothing[2] = {};
    reinterpret_cast<void(__thiscall*)(void*, void*)>(kSetDescription)(hud, nothing);
    // The engine stacks the health bar and the slots under the name again.
    if (seen) reinterpret_cast<void(__thiscall*)(void*, void*)>(kUpdateNameLabel)(menu, seen);
    g_first = FirstPlace{};
    g_nameSlices = NameSlices{};
    for (auto& member : g_bars)
        for (Bar& held : member) held = Bar{};
    g_layout.xbox = false;
}

Extent Centred(const Extent& on, int width, int height)
{
    return {on.left + (on.width - width) / 2, on.top + (on.height - height) / 2, width, height};
}

// Centred on the box a slot's frame DRAWS, which is not the middle of the frame's
// rectangle: the art has the box two and a half of its 64 pixels above its texture's
// middle and half a pixel left (kSlotBoxCentre). In the large frame of the selected
// slot that is five screen pixels at 1280x960, and the picture and the arrows, put on
// the rectangle's middle, sat low in the box (the maintainer saw the speech icon off
// centre, 2026-10-05).
Extent OnBox(const Extent& frame, int width, int height)
{
    Extent at = Centred(frame, width, height);
    at.left += static_cast<int>(std::floor(frame.width * (kSlotBoxCentre[0] - 32.0) / 64.0 + 0.5));
    at.top += static_cast<int>(std::floor(frame.height * (kSlotBoxCentre[1] - 32.0) / 64.0 + 0.5));
    return at;
}

bool Enabled()
{
    // KOTOR Patch Manager's option when it recorded one; otherwise the setting in the
    // controller's settings, KMRP\controller.ini (the game folder's kmrp-controller.ini
    // until 2026-10-20), [Hud] Style. Xbox unless that line says otherwise: the
    // default since 2026-10-08, by the maintainer's decision (PC until then).
    static const bool on = [] {
        const int option = KmrpPatchOption(L"xbox-hud", -1);
        if (option >= 0) return option != 0;
        wchar_t path[MAX_PATH], style[16];
        if (!KmrpControllerSettingsPath(path)) return false;
        GetPrivateProfileStringW(L"Hud", L"Style", L"Xbox", style, 16, path);
        return _wcsicmp(style, L"Xbox") == 0;
    }();
    return on;
}

}  // namespace

bool KmrpXboxHudEnabledK1() { return Enabled(); }

// Whether this layout has the HUD, or takes it at its next draw: KMRP's module, which
// places the game's own HUD (K1PcHud.cpp), leaves the HUD alone while it does.
extern "C" int __cdecl KmrpXboxHudOwnsK1()
{
    return Enabled() && (g_layout.xbox || IsControllerInputActiveK1()) ? 1 : 0;
}

// K1NativeJoystick.cpp calls this as a panel is built and as it is destroyed
// (NativePanelReleaseGffK1): a HUD object at an address seen before is a new HUD.
void KmrpXboxHudForgetK1(void* panel)
{
    if (!panel || panel != g_layout.hud) return;
    g_layout = Layout{};
    g_row = Row{};
    g_first = FirstPlace{};
    g_nameSlices = NameSlices{};
    for (auto& member : g_bars)
        for (Bar& held : member) held = Bar{};
    for (bool& parked : g_parked) parked = false;
    g_mapBorderForeign = false;
    std::memset(g_engineFrame, 0, sizeof g_engineFrame);
    g_arrowsHidden = false;
}

// Hooked at the entry of CSWGuiTargetActionMenu::Draw (0x00685ED0, ecx = the menu),
// which the HUD calls right after it has drawn its panel: the filled part of each
// party bar that KmrpXboxHudK1 emptied.
//
// A bar on the Xbox empties from the top and keeps its curve: at half health the
// lower half of the red arc is there (reference video, a wounded companion). The PC's
// progress bar (CSWGuiProgressBar::SetExtent, 0x00419300) instead gives its fill the
// rectangle of the filled part and stretches the texture into it, which is invisible
// with the PC's flat colour and squeezed the whole arc into the lower part with the
// Xbox art (seen 2026-10-05). So the fill is drawn here whole, through a viewport that
// is the filled part's rectangle, the way the engine itself clips the target menu.
extern "C" void __cdecl KmrpXboxHudBarsK1(void* menu)
{
    // The name frame's three slices (KmrpXboxHudK1, a name taller than its row), drawn
    // before the menu draws the name and the health bar over them, and only while it
    // shows the frame. Drawn with LBL_MENUBG in the frame label's colour and strength.
    // Each slice's texture is told to clamp right after it is drawn (ClampBoundTexture),
    // as the party bars' are: the engine samples with wrap, so the top slice's last row
    // was mixed with its own clear first row, and the bottom's first with its clear last
    // row, and a dark line crossed the frame's sides at both joins (the maintainer's
    // capture, 2026-10-19). The setting holds from the next draw on.
    if (g_nameSlices.draw && menu) {
        const NameSlices slices = g_nameSlices;
        g_nameSlices.draw = false;
        void* hud = At<void*>(menu, kMenuInterface);
        void* own = Part(menu, kMenuNameBackground);
        if (hud && (At<int>(own, kControlFlags) & kControlVisible)) {
            void* label = Part(hud, kHudSpareLabel);
            void* fill = Part(label, kLabelBorderParams);
            const Extent was = At<Extent>(label, kControlExtent);
            float* colour = &At<float>(fill, kParamsColour);
            const float colourWas[3] = {colour[0], colour[1], colour[2]};
            const float alphaWas = At<float>(fill, kParamsAlpha);
            std::memcpy(colour, &At<float>(Part(own, kLabelBorderParams), kParamsColour), sizeof colourWas);
            At<float>(fill, kParamsAlpha) = At<float>(Part(own, kLabelBorderParams), kParamsAlpha);
            using Draw = void(__thiscall*)(void*, float);
            const Draw draw = reinterpret_cast<Draw>((*reinterpret_cast<void***>(label))[14]);
            using Viewport = int(__cdecl*)(int, int, int, int, void*, int, float);
            reinterpret_cast<void(__cdecl*)()>(kStartLayer)();
            if (reinterpret_cast<Viewport>(kSetupViewport)(0, 0, slices.width, slices.height,
                    reinterpret_cast<void*>(kNoColouring), 0, 1.0f)) {
                const Extent* const where[3] = {&slices.top, &slices.middle, &slices.bottom};
                for (int i = 0; i < 3; ++i) {
                    // Each slice a stamp, its picture drawn at the size it is drawn here
                    // (KmrpStampPictureK1): the rectangle first.
                    SetExtent(label, *where[i]);
                    KmrpStampPictureK1(label, kLabelBorderParams, kFrameSlices[slices.hostile][i]);
                    draw(label, 0.0f);
                    ClampBoundTexture();
                }
                reinterpret_cast<void(__cdecl*)()>(kCloseViewport)();
            }
            reinterpret_cast<void(__cdecl*)()>(kStopLayer)();
            std::memcpy(colour, colourWas, sizeof colourWas);
            At<float>(fill, kParamsAlpha) = alphaWas;
            SetExtent(label, was);
        }
    }
    // The first place of the action row, and without a target the dim frame of the
    // target's Force place, which the engine draws only with a target.
    if (g_first.draw && menu) {
        const FirstPlace first = g_first;
        g_first.draw = false;
        void* hud = At<void*>(menu, kMenuInterface);
        if (hud) {
            void* label = Part(hud, kHudSpareLabel);
            void* button = Part(hud, kHudSpareButton);
            void* frame = Part(label, kLabelBorderParams);
            const Extent labelWas = At<Extent>(label, kControlExtent), buttonWas = At<Extent>(button, kControlExtent);
            using Draw = void(__thiscall*)(void*, float);
            auto draw = [](void* control) {
                reinterpret_cast<Draw>((*reinterpret_cast<void***>(control))[14])(control, 0.0f);
            };
            reinterpret_cast<void(__cdecl*)()>(kStartLayer)();
            using Viewport = int(__cdecl*)(int, int, int, int, void*, int, float);
            // The minimap's frame, when another patch has taken the engine's away.
            Extent mapFrame{};
            {
                const Extent now = At<Extent>(Part(hud, kHudMapBorder), kControlExtent);
                if (!g_mapBorderForeign && (now.left != g_mapBorderSet.left || now.top != g_mapBorderSet.top ||
                                            now.width != g_mapBorderSet.width || now.height != g_mapBorderSet.height))
                    g_mapBorderForeign = true;
                Extent wasBorder{};
                for (int i = 0; i < kPieceCount; ++i)
                    if (kPieces[i].offset == kHudMapBorder) wasBorder = g_layout.kept[i].extent;
                const int* map = &At<int>(hud, kHudMapWindow);
                const int* was = g_layout.mapWindow;
                if (g_mapBorderForeign && was[2] > 0 && was[3] > 0) {
                    // Around the map as it stands now, as ApplyXbox fits it.
                    mapFrame.width = static_cast<int>(map[2] * 64.0 / (64.0 - 2 * kMapFrameLine) + 0.5);
                    mapFrame.height = static_cast<int>(map[3] * 64.0 / (64.0 - 2 * kMapFrameLine) + 0.5);
                    mapFrame.left = map[0] - (mapFrame.width - map[2]) / 2;
                    mapFrame.top = map[1] - (mapFrame.height - map[3]) / 2;
                    (void)wasBorder;
                }
            }
            if (reinterpret_cast<Viewport>(kSetupViewport)(0, 0, first.width, first.height,
                    reinterpret_cast<void*>(kNoColouring), 0, 1.0f)) {
                // Each frame a stamp of the spare label, its picture drawn at the size it
                // is drawn here (KmrpStampPictureK1): the rectangle first.
                if (mapFrame.width > 0 && mapFrame.height > 0) {
                    SetExtent(label, mapFrame);
                    KmrpStampPictureK1(label, kLabelBorderParams, kMapFrame);
                    draw(label);
                }
                if (first.empties > 0) {
                    At<float>(frame, kParamsAlpha) = 0.5f;
                    for (int i = 0; i < first.empties && i < kRowPlaces; ++i) {
                        SetExtent(label, first.empty[i]);
                        KmrpStampPictureK1(label, kLabelBorderParams, kSlotFrame);
                        draw(label);
                    }
                    At<float>(frame, kParamsAlpha) = 1.0f;
                }
                SetExtent(label, first.frame);
                KmrpStampPictureK1(label, kLabelBorderParams, first.selected ? kSlotFrameSelected : kSlotFrame);
                draw(label);
                SetFill(Part(button, kButtonBorderParams), first.icon);
                SetExtent(button, first.picture);
                draw(button);
                reinterpret_cast<void(__cdecl*)()>(kCloseViewport)();
            }
            reinterpret_cast<void(__cdecl*)()>(kStopLayer)();
            SetExtent(label, labelWas);
            SetExtent(button, buttonWas);
        }
    }
    for (auto& member : g_bars) {
        for (int kind = 0; kind < 2; ++kind) {
            Bar& held = member[kind];
            if (!held.bar) continue;
            void* bar = held.bar;
            const int value = held.value;
            held = Bar{};
            const Extent whole = At<Extent>(bar, kControlExtent);
            const int most = At<int>(bar, kBarMost);
            At<int>(bar, kControlFlags) |= kControlVisible;
            if (most <= 0 || whole.width <= 2 || whole.height <= 0) continue;
            // Drawn here whole, not by the panel: the empty bar, then its filling
            // through a viewport that is the filled part's rectangle, and each
            // texture told to clamp (ClampBoundTexture).
            // (Until later on 2026-10-05 the bar's outer edge was then drawn once more
            // beside itself, because the game's art has its outline cut by the side
            // of its texture. The bars are drawn art now, kmrx_health and the rest,
            // whose outline is whole, and the maintainer had the extra line removed.)
            const int inset = 0, trim = 0;
            const int filled = value <= 0 ? 0 : value >= most ? whole.height : whole.height * value / most;
            using Viewport = int(__cdecl*)(int, int, int, int, void*, int, float);
            using Draw = void(__thiscall*)(void*, float);
            auto part = [&](std::ptrdiff_t which, int rows) {
                if (rows <= 0) return;
                reinterpret_cast<void(__cdecl*)()>(kStartLayer)();
                if (reinterpret_cast<Viewport>(kSetupViewport)(whole.left + inset, whole.top + whole.height - rows,
                        whole.width - trim, rows, reinterpret_cast<void*>(kNoColouring), 0, 1.0f)) {
                    // The bar full, placed so that its lower `rows` rows are the viewport's.
                    SetExtent(bar, {-inset, rows - whole.height, whole.width, whole.height});
                    SetBarValue(bar, most);
                    void* piece = Part(bar, which);
                    reinterpret_cast<Draw>((*reinterpret_cast<void***>(piece))[3])(piece, 0.0f);
                    ClampBoundTexture();
                    reinterpret_cast<void(__cdecl*)()>(kCloseViewport)();
                }
                reinterpret_cast<void(__cdecl*)()>(kStopLayer)();
            };
            part(kBarBorder, whole.height);
            part(kBarFill, filled);
            SetExtent(bar, whole);
            SetBarValue(bar, value);
        }
    }
}

// Giving the box back to the mouse and keyboard as the game has it.
//
// The game lays the box out anew every time it pauses, but only in part
// (CSWGuiInGamePause::SetPauseReason, 0x006C00C0): it writes the reason, makes the
// reason's label as tall as its text, puts the second label two pixels under it and
// as tall as its own text (or hides it), makes the box end five pixels under the
// last label, and gives the button the reason's rectangle with the box's height.
// Where the labels start, how wide they and the box are, and the second label's
// text it takes as it finds them: they are the layout file's, set once.
//
// So two things are kept. From the box while nothing of this file's is in it
// (PauseCarriesOurs: the button has no trigger on it), the layout's own: the
// labels' left, top and width, the box's width, the second label's text. And from
// each time the game writes a reason: the reason, and whether the second label is
// shown. RestorePauseNotice puts the first back and then does what SetPauseReason
// does, with the game's own measuring.
//
// (Two builds on 2026-10-06 kept less. The first put nothing back: the PC's box
// read "PAUSED / TO CONTINUE". The second kept the rectangles it found when the
// game wrote a reason, which from the second pause on were this file's own narrow
// ones, since the game leaves the widths alone: the PC's box had "PAUSED" at its
// left and the second line broken in three at its right. The maintainer saw both.)
struct PauseOwn {
    bool valid = false;
    int reasonLeft = 0, reasonTop = 0, reasonWidth = 0;
    int pressLeft = 0, pressWidth = 0;
    int panelWidth = 0;
    char press[256] = {};
} g_pauseOwn;
struct PauseKept {
    bool kept = false;
    char reason[256] = {};
    bool pressShown = true;
} g_pauseKept;
bool g_pauseForget = false;        // PauseNotice is to forget what it last set
bool g_pauseStripped = false;      // KmrpXboxHudPauseReasonK1 took the picture off: the box is still this file's

// The pause button's two borders as pause.gui has them, kept while it shows the picture.
bool g_pauseButtonKept[2] = {};
float g_pauseButtonColour[2][3] = {};
unsigned g_pauseButtonFlags[2] = {};

// Whether the box carries this file's line: its button has one of the pictures
// PauseNotice puts there, whichever family's (the fourth letter of the name): the
// button Pause is on (kmr?rm<code>, KmrpRemapGlyphK1). Any button, not only the one
// Pause is on now: a layout saved while the box is up leaves the old picture in it
// until PauseNotice sets the new one, and that box is still this file's.
bool PauseCarriesOurs(void* pause)
{
    char shown[17] = {};
    std::memcpy(shown, &At<char>(Part(Part(pause, kPauseButton), kButtonBorderParams), kParamsFill), 16);
    // The picture it stands for: the controller patch gives the button its drawing's own
    // name, "kmz..." (KmrpLogicalFillK1), and read as that this test failed and the box was
    // never put back (found in the audit of 2026-10-28).
    char fill[17] = {};
    strncpy_s(fill, KmrpLogicalFillK1(shown), 16);
    if (_strnicmp(fill, "kmr", 3) != 0 || !fill[3]) return false;
    const char* const rest = fill + 4;
    if (_strnicmp(rest, "rm", 2) != 0) return false;
    for (const char* code : KmrpRemap::GlyphCodes)
        if (_stricmp(rest + 2, code) == 0) return true;
    return false;
}

// The box as the game has it; true when there was something of this file's to undo.
bool RestorePauseNotice(void* pause)
{
    if (!PauseCarriesOurs(pause)) return false;
    void* reason = Part(pause, kPauseReason);
    void* press = Part(pause, kPausePress);
    void* button = Part(pause, kPauseButton);
    if (g_pauseOwn.valid) {
        using Height = int(__thiscall*)(void*);
        // The layout's places and widths first: a text is measured in its label's width.
        Extent first = At<Extent>(reason, kControlExtent);
        first.left = g_pauseOwn.reasonLeft;
        first.top = g_pauseOwn.reasonTop;
        first.width = g_pauseOwn.reasonWidth;
        SetExtent(reason, first);
        Extent second = At<Extent>(press, kControlExtent);
        second.left = g_pauseOwn.pressLeft;
        second.width = g_pauseOwn.pressWidth;
        SetExtent(press, second);
        using Make = void*(__thiscall*)(String*, const char*);
        if (g_pauseKept.kept) {
            String text;
            reinterpret_cast<Make>(K1_EXOSTRING_CTOR)(&text, g_pauseKept.reason);
            SetText(reason, &text);
            reinterpret_cast<void(__thiscall*)(String*)>(K1_EXOSTRING_DTOR)(&text);
        }
        {
            String text;
            reinterpret_cast<Make>(K1_EXOSTRING_CTOR)(&text, g_pauseOwn.press);
            SetText(press, &text);
            reinterpret_cast<void(__thiscall*)(String*)>(K1_EXOSTRING_DTOR)(&text);
        }
        // And SetPauseReason's own steps.
        first.height = reinterpret_cast<Height>(kTextHeight)(Part(reason, kLabelText));
        SetExtent(reason, first);
        Extent last = first;
        int& shown = At<int>(press, kControlFlags);
        if (!g_pauseKept.kept || g_pauseKept.pressShown) {
            shown |= kControlVisible;
            second.top = first.top + 2 + first.height;
            second.height = reinterpret_cast<Height>(kTextHeight)(Part(press, kLabelText));
            SetExtent(press, second);
            last = second;
        } else {
            shown &= ~kControlVisible;
        }
        Extent box = At<Extent>(pause, kControlExtent);
        box.width = g_pauseOwn.panelWidth;
        box.height = last.top + 5 + last.height;
        SetExtent(pause, box);
        SetExtent(button, {first.left, first.top, first.width, box.height});
    }
    // The button without the picture, its two borders as pause.gui has them.
    const char none[16] = {};
    int which = 0;
    for (const std::ptrdiff_t border : {kButtonBorderParams, kButtonHilightParams}) {
        void* params = Part(button, border);
        SetFill(params, none);
        if (g_pauseButtonKept[which]) {
            std::memcpy(&At<float>(params, 0x10), g_pauseButtonColour[which], 3 * sizeof(float));
            At<unsigned>(params, 0x1C) = g_pauseButtonFlags[which];
            g_pauseButtonKept[which] = false;
        }
        ++which;
    }
    g_pauseKept.kept = false;
    g_pauseForget = true;
    return true;
}

// The pause notice as one line, "PAUSED. PRESS [the button] TO CONTINUE", made
// the way the combat-mode message is (CombatMessage, above): the words before the
// picture in one label, the words after it in the other, the picture between them,
// each label's rectangle as wide as its words so that where the line stands does not
// depend on how a label places its text. The maintainer asked for it so after two
// builds with the picture in a gap of spaces on a second line (2026-10-06; in the
// second the game had given the button the box's size again and the trigger was
// drawn over both lines).
//
// Called before every draw while the Xbox layout is up. The game writes the reason
// and gives the three controls their rectangles anew every time it pauses
// (SetPauseReason), so everything set here is compared with what is there and set
// again when anything differs.
// The target's name frame as drawn, with the rows a long name adds: the frame's label, not
// LBL_NAMEBG of the HUD beneath it, which is narrower and ends inside the frame.
Extent g_nameFrameDrawn{};

// ROOM is what the screen leaves for the one line left of the minimap and FRAMEWIDTH the
// target's name frame. Returns true when the line did not fit there, so the box is laid out
// in two lines, FRAMEWIDTH wide, for PlacePause to put under that frame.
bool PauseNotice(void* pause, void* client, int room, int frameWidth)
{
    static bool tried = false, english = false;
    if (!tried && client) {
        tried = true;
        String line;
        reinterpret_cast<void*(__thiscall*)(void*, String*, int)>(K1_GET_GUI_STRING)(client, &line, kPausePressString);
        english = line.text && _stricmp(line.text, "PRESS THE PAUSE BUTTON TO CONTINUE") == 0;
        reinterpret_cast<void(__thiscall*)(String*)>(K1_EXOSTRING_DTOR)(&line);
    }
    if (!english) return false;
    void* reason = Part(pause, kPauseReason);
    void* press = Part(pause, kPausePress);
    void* button = Part(pause, kPauseButton);
    const String& reasonNow = At<String>(reason, kLabelTextParams);
    const String& pressNow = At<String>(press, kLabelTextParams);
    if (!reasonNow.text) return false;
    // The layout's own, while the box has nothing of this file's in it (PauseOwn).
    // Not while KmrpXboxHudPauseReasonK1 has only taken the picture off: the labels'
    // places and words are still this file's then.
    if (!PauseCarriesOurs(pause) && !g_pauseStripped) {
        const Extent r = At<Extent>(reason, kControlExtent), p = At<Extent>(press, kControlExtent);
        g_pauseOwn.valid = true;
        g_pauseOwn.reasonLeft = r.left;
        g_pauseOwn.reasonTop = r.top;
        g_pauseOwn.reasonWidth = r.width;
        g_pauseOwn.pressLeft = p.left;
        g_pauseOwn.pressWidth = p.width;
        g_pauseOwn.panelWidth = At<Extent>(pause, kControlExtent).width;
        strncpy_s(g_pauseOwn.press, pressNow.text ? pressNow.text : "", _TRUNCATE);
    }

    static char first[160] = {};                    // the words before the picture, as last set
    static const char second[] = "TO CONTINUE";
    static Extent set[4]{};                         // reason, press, button, panel, as last set
    static char familyShown[16] = {};               // the picture as last set
    static int roomShown = 0, frameShown = 0;       // what it was laid out for
    static bool stacked = false;                    // in two lines, as last set
    if (g_pauseForget) {
        g_pauseForget = false;
        first[0] = 0;
        familyShown[0] = 0;
        roomShown = frameShown = 0;
        for (Extent& one : set) one = Extent{};
    }
    // The button that pauses: LB, or the button Pause was moved to (controller
    // remapping, K1ButtonRemap.cpp).
    char family[16] = {};
    KmrpRemapGlyphK1(KmrpRemap::LB, KmrpGlyphLetterK1(), family);
    const auto same = [](const Extent& x, const Extent& y) {
        return x.left == y.left && x.top == y.top && x.width == y.width && x.height == y.height;
    };
    const Extent panelNow = At<Extent>(pause, kControlExtent);
    if (first[0] && std::strcmp(reasonNow.text, first) == 0 && pressNow.text && std::strcmp(pressNow.text, second) == 0 &&
            same(At<Extent>(reason, kControlExtent), set[0]) && same(At<Extent>(press, kControlExtent), set[1]) &&
            same(At<Extent>(button, kControlExtent), set[2]) &&
            panelNow.width == set[3].width && panelNow.height == set[3].height &&
            (At<int>(press, kControlFlags) & kControlVisible) != 0 && std::memcmp(familyShown, family, sizeof family) == 0 &&
            room == roomShown && frameWidth == frameShown && !g_pauseStripped)
        return stacked;

    // A reason that is not this file's line is the game's, just written, and with it
    // whether the second label is shown (PauseKept).
    if (!(first[0] && std::strcmp(reasonNow.text, first) == 0)) {
        g_pauseKept.kept = true;
        strncpy_s(g_pauseKept.reason, reasonNow.text, _TRUNCATE);
        g_pauseKept.pressShown = (At<int>(press, kControlFlags) & kControlVisible) != 0;
    }

    // The font's measures, from the first label's string as it is drawn.
    LabelFont font;
    if (!FontOfLabel(reason, font)) return false;
    const auto wide = [&](const char* text) { return WideIn(font, text); };
    const int lineHeight = font.lineHeight;

    // The words before the picture: the reason's first line (the PC puts "Press the
    // Pause key ..." on a second line for an enemy or a mine sighted), a full stop
    // unless it ends in a mark of its own, and "PRESS". A reason that is already
    // this line, from the last pause, is kept.
    if (!(first[0] && std::strcmp(reasonNow.text, first) == 0)) {
        char words[160] = {};
        const char* end = std::strchr(reasonNow.text, '\n');
        std::size_t n = end ? static_cast<std::size_t>(end - reasonNow.text) : std::strlen(reasonNow.text);
        if (n > 120) n = 120;
        while (n > 0 && reasonNow.text[n - 1] == ' ') --n;
        std::memcpy(words, reasonNow.text, n);
        const char last = n ? words[n - 1] : 0;
        strcat_s(words, last == '.' || last == '!' || last == '?' ? " PRESS" : ". PRESS");
        std::memcpy(first, words, sizeof first);
        String text;
        reinterpret_cast<void*(__thiscall*)(String*, const char*)>(K1_EXOSTRING_CTOR)(&text, first);
        SetText(reason, &text);
        reinterpret_cast<void(__thiscall*)(String*)>(K1_EXOSTRING_DTOR)(&text);
    }
    if (!(pressNow.text && std::strcmp(pressNow.text, second) == 0)) {
        String text;
        reinterpret_cast<void*(__thiscall*)(String*, const char*)>(K1_EXOSTRING_CTOR)(&text, second);
        SetText(press, &text);
        reinterpret_cast<void(__thiscall*)(String*)>(K1_EXOSTRING_DTOR)(&text);
    }
    At<int>(press, kControlFlags) |= kControlVisible;

    // One line: the picture's glyph 80% of the line (below; as in the combat-mode
    // message), nine sixteenths of the
    // line between it and the words on either side, the line's height at the box's
    // ends and a third of it above and below the picture. A label's rectangle is its
    // words' width and half a line more on each side, so that the words, centred in
    // it, stand where they are meant to and cannot break.
    // The picture's glyph 80% of the line by the one rule (K1GlyphSize.h; issue 131), a
    // square picture (SquarePictureSide); until 2026-12-08 a line and three eighths.
    const int glyph = KmrpGlyphSize::SquarePictureSide(lineHeight);
    const int gap = (lineHeight * 9 + 8) / 16;
    const int end = lineHeight, edge = lineHeight / 3, slack = lineHeight / 2;
    int firstWide = wide(first), secondWide = wide(second);
    // The second label in its own string's measures, where it has one: its words
    // reached the box's frame in the first build of this line.
    LabelFont own;
    if (FontOfLabel(press, own)) {
        const int measured = WideIn(own, second);
        if (measured > secondWide) secondWide = measured;
    }
    const int top = edge + (glyph - lineHeight) / 2;
    set[0] = {end - slack, top, firstWide + 2 * slack, lineHeight};
    set[2] = {end + firstWide + gap, edge, glyph, glyph};
    set[1] = {set[2].left + glyph + gap - slack, top, secondWide + 2 * slack, lineHeight};
    Extent box = panelNow;
    box.width = set[1].left + slack + secondWide + end;
    box.height = glyph + 2 * edge;
    // Too wide for its place beside the name frame (800x600: over the frame, the maintainer
    // saw it, 2026-11-02): as wide as the frame, words above, picture and words below,
    // each centred.
    stacked = frameWidth > 0 && box.width > room;
    if (stacked) {
        const int below = edge + lineHeight + edge;
        const int across = (frameWidth - (glyph + gap + secondWide)) / 2;
        set[0] = {(frameWidth - firstWide) / 2 - slack, edge, firstWide + 2 * slack, lineHeight};
        set[2] = {across, below, glyph, glyph};
        set[1] = {across + glyph + gap - slack, below + (glyph - lineHeight) / 2, secondWide + 2 * slack, lineHeight};
        box.width = frameWidth;
        box.height = below + glyph + edge;
    }
    roomShown = room;
    frameShown = frameWidth;
    SetExtent(reason, set[0]);
    SetExtent(press, set[1]);
    SetExtent(button, set[2]);
    SetExtent(pause, box);
    set[3] = box;

    // The button's two borders are near black in pause.gui (COLOR 0.004) and draw a
    // fill at its own size in their middle (FILLSTYLE 1), since they have no fill:
    // with the picture as their fill the first build drew a black square 128 pixels
    // wide. So, while the picture is shown, white and stretched over the button
    // (CSWGuiBorderParams: the colour at +0x10, the style in the low two bits of the
    // flags at +0x1C).
    for (const std::ptrdiff_t border : {kButtonBorderParams, kButtonHilightParams}) {
        void* params = Part(button, border);
        if (!g_pauseButtonKept[border == kButtonHilightParams]) {
            g_pauseButtonKept[border == kButtonHilightParams] = true;
            std::memcpy(g_pauseButtonColour[border == kButtonHilightParams], &At<float>(params, 0x10), 3 * sizeof(float));
            g_pauseButtonFlags[border == kButtonHilightParams] = At<unsigned>(params, 0x1C);
        }
        At<float>(params, 0x10) = At<float>(params, 0x14) = At<float>(params, 0x18) = 1.0f;
        At<unsigned>(params, 0x1C) = (At<unsigned>(params, 0x1C) & ~3u) | 2u;
        SetFill(params, family);
    }
    At<int>(button, kControlFlags) |= kControlVisible;
    std::memcpy(familyShown, family, sizeof family);
    g_pauseStripped = false;        // the picture is on the button again, at its size
    return stacked;
}

// The pause notice as this HUD has it, left of the minimap. From the HUD's hook every
// frame (the game places the box anew whenever it pauses, and the minimap stands
// lower in combat mode), and from the end of the game's own layout of the box
// (KmrpXboxHudPauseReasonDoneK1).
void PlacePause(void* hud, void* pause, void* client, int width)
{
    const Extent map = At<Extent>(Part(hud, kHudMapBorder), kControlExtent);
    // The frame's art has a clear edge, a 44th of its width on each side (measured at
    // 800x600 and 1280x720, 2026-11-02): the box takes the width that is drawn.
    Extent name = g_nameFrameDrawn;
    const int clear = name.width / 44;
    name.left += clear;
    name.width -= 2 * clear;
    const int margin = (std::max)(0, width - (map.left + map.width));
    const int room = map.left - margin - (name.left + name.width) - margin;
    const bool stacked = PauseNotice(pause, client, room, name.width);
    Extent& at = At<Extent>(pause, kControlExtent);
    if (stacked) {
        at.left = name.left;
        at.top = name.top + name.height + margin / 2;
    } else if (map.width > 0 && at.width > 0) {
        const int left = map.left - margin - at.width;
        at.left = left > 0 ? left : 0;
        at.top = map.top;
    }
}

// "No Action" (dialog.tlk 32236), which the box names when there is nothing to do;
// fetched once and kept.
String* NoActionName(void* client)
{
    static String name;
    static bool fetched = false;
    if (!fetched && client) {
        reinterpret_cast<void*(__thiscall*)(void*, String*, int)>(K1_GET_GUI_STRING)(client, &name, kNoActionString);
        fetched = true;
    }
    return fetched ? &name : nullptr;
}

int ListCount(void* list);     // with the row's lists, below

// The height of the tallest description of every action seen this session: each
// entry of the target's three lists and of the four personal lists the row shows,
// the default action and "No Action", remembered from draw to draw. The action box is
// that tall whichever is shown, so it keeps one height while the pad moves through
// them and never gets smaller during a session; it grows with the text size (the
// maintainer, 2026-10-18: "as tall as the biggest word/sentence on all actions so it
// doesn't get smaller or bigger scrolling through them", then "make it never shrink
// during a session"). From the first draw the row's lists hold everything the leader
// can use (every usable item carried, their own Force powers), and the target's lists
// the attacks and powers once something is targeted; the box grows only when an action
// with a longer name appears (an item picked up, another party member, a target).
//
// The longest names are items' (read from the game's own templates on 2026-10-18:
// "Advanced Adrenaline Amplifier", "Advanced Bio-Stabilizer Implant"), to which the
// engine adds " (self)" for the character's own use ("%s (%s)", dialog.tlk 38005,
// CSWCCreature at 0x00619446), and mods add their own: so they are learned from the
// lists, not from a table.
//
// Each is measured the way SetActionDescription measures the one it shows: set as the
// description label's text, the label's ideal height at its width (CSWGuiText::
// GetIdealHeight), at the text size in use (K1TextLayout.cpp measures it at the size
// asked for). A name is measured once; when the label's width or its font's metrics
// change (a text size, a font style, a HUD size or a screen size), every name seen is
// measured again at the new size. The label's own text is put back after measuring.
// The names are copied: the lists are made anew for every draw.
int TallestDescription(void* hud, void* menu, const char* usualEntry, String* none)
{
    struct Measure {
        const void* info = nullptr;
        float lineHeight = 0.0f, texels = 0.0f;
        int width = 0;
        bool operator==(const Measure& o) const {
            return info == o.info && lineHeight == o.lineHeight && texels == o.texels && width == o.width;
        }
    };
    static Measure measuredWith;
    static std::map<std::string, int, std::less<>> heights;     // every name seen; -1 while unmeasured
    static int tallest = 0;
    static bool unmeasured = false;
    void* label = Part(hud, kHudDescription);
    void* string = At<void*>(Part(label, kLabelText), 0x14);
    KmrpFontK1 font;
    if (!KmrpFontOfStringK1(string, font)) return tallest;
    const Measure now{font.info, font.height, font.texels, At<Extent>(label, kControlExtent).width};
    if (!(now == measuredWith)) {
        for (auto& item : heights) item.second = -1;
        tallest = 0;
        unmeasured = !heights.empty();
        measuredWith = now;
    }

    // The names in the row now, remembered.
    auto remember = [&](const String* name) {
        // A CExoString's second word is its buffer's size, the text's length and its NUL
        // or more when operator= (0x005E5C50) kept a larger buffer: the text ends at its NUL.
        if (!name || !name->text || name->length == 0 || name->length > 1024) return;
        const std::string_view text(name->text, strnlen(name->text, name->length));
        if (text.empty()) return;
        if (heights.find(text) == heights.end()) {
            heights.emplace(std::string(text), -1);
            unmeasured = true;
        }
    };
    auto rememberList = [&](void* list) {
        char* entries = At<char*>(list, 0);
        for (int i = 0, n = ListCount(list); i < n; ++i) remember(reinterpret_cast<const String*>(entries + i * kEntrySize));
    };
    for (int slot = 0; slot < kTargetSlots; ++slot) rememberList(Part(menu, kMenuActionLists + slot * 0xC));
    for (int slot = kTargetSlots; slot < kSlots; ++slot) rememberList(Part(hud, kHudPersonalLists + (slot - kTargetSlots) * 0xC));
    if (usualEntry) remember(reinterpret_cast<const String*>(usualEntry));
    remember(none);
    if (!unmeasured) return tallest;

    // Those not yet measured at this size.
    std::string shown;
    {
        const String& was = At<String>(label, kLabelTextParams);     // the text the label shows
        if (was.text && was.length <= 4096) shown.assign(was.text, strnlen(was.text, was.length));
    }
    for (auto& item : heights) {
        if (item.second >= 0) continue;
        String copy{const_cast<char*>(item.first.data()), static_cast<unsigned>(item.first.size())};   // SetText copies it
        SetText(label, &copy);
        const int height = reinterpret_cast<int(__thiscall*)(void*)>(kTextHeight)(Part(label, kLabelText));
        item.second = height > 0 ? height : 0;
        tallest = (std::max)(tallest, item.second);
    }
    unmeasured = false;
    String back{shown.empty() ? nullptr : &shown[0], static_cast<unsigned>(shown.size())};
    SetText(label, &back);
    return tallest;
}

// Hooked at the entry of CSWGuiMainInterface::DrawMap, ecx = the HUD.
extern "C" void __cdecl KmrpXboxHudK1(void* hud)
{
    if (!hud || !Enabled()) return;
    void* menu = Part(hud, kHudTargetMenu);
    void* manager = At<void*>(hud, kHudManager);
    if (!manager) return;
    const int width = At<short>(manager, kManagerViewportWidth);
    const int height = At<short>(manager, kManagerViewportHeight);
    if (width <= 0 || height <= 0) return;

    void* app = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    void* client = app ? At<void*>(app, 4) : nullptr;
    const bool target = (At<unsigned>(menu, kMenuFlags) & 1) != 0;
    void* object = client && target
        ? reinterpret_cast<void*(__thiscall*)(void*, unsigned)>(kGetGameObject)(client, At<unsigned>(hud, kHudTargetId))
        : nullptr;
    void* seen = object
        ? reinterpret_cast<void*(__thiscall*)(void*)>((*reinterpret_cast<void***>(object))[3])(object)   // AsSWCObject
        : nullptr;

    // The Xbox HUD while the pad is the device in use, the game's own otherwise.
    if (g_layout.hud != hud) Keep(hud);
    if (!IsControllerInputActiveK1()) {
        const bool wasXbox = g_layout.xbox;
        if (g_layout.xbox) {
            CombatMessage(hud, client, width);
            RestorePc(hud, seen);
            if (g_layout.arrowMarginKept) {
                At<Extent>(Part(hud, kHudArrowMargin), kControlExtent) = g_layout.arrowMargin;
                g_layout.arrowMarginKept = false;
            }
        }
        // The pause notice as the game has it and where its own HUD has it
        // (RestorePauseNotice). Looked at on every frame, not only as the Xbox layout
        // comes off: it costs one comparison of a name while there is nothing to undo.
        if (void* pause = PausePanel()) {
            const bool undone = RestorePauseNotice(pause);
            if (undone || wasXbox)
                reinterpret_cast<void(__thiscall*)(void*, Extent*)>(kSetupPauseExtent)(hud, &At<Extent>(pause, kControlExtent));
        }
        return;
    }
    // The game's own HUD is kept anew each time this layout takes it, not only at its
    // first sight: KMRP places that HUD itself since 2026-10-18 (K1PcHud.cpp) and places
    // it again when its sizes change, so what was kept at first sight could be out of
    // date by the time this layout gave it back.
    if (!g_layout.xbox) Keep(hud);
    if (!g_layout.xbox || g_layout.width != width || g_layout.height != height || g_layout.sizes != Sizes())
        ApplyXbox(hud, width, height);
    // Where the target's circle may stand (kHudArrowMargin, above). Every frame: the
    // name frame stands lower in combat mode and the action box grows with its text.
    {
        const Extent name = At<Extent>(Part(hud, kHudNameFrame), kControlExtent);
        const Extent box = At<Extent>(Part(hud, kHudActionBox), kControlExtent);
        Extent& margin = At<Extent>(Part(hud, kHudArrowMargin), kControlExtent);
        const int top = name.top + name.height, bottom = box.top;
        const int side = name.left > 0 && name.left < width / 4 ? name.left : 0;
        if (bottom - top > height / 4) {
            if (!g_layout.arrowMarginKept) {
                g_layout.arrowMargin = margin;
                g_layout.arrowMarginKept = true;
            }
            margin = {side, top, width - 2 * side, bottom - top};
        }
    }
    // The target's circle at the Xbox's size (kHudMarker, above). The engine sets the
    // label's rectangle whenever it updates the indicator; a rectangle that is still
    // the one set here has not been updated since and is left.
    {
        void* marker = Part(hud, kHudMarker);
        static Extent set{};
        const Extent now = At<Extent>(marker, kControlExtent);
        char fill[17] = {};         // a resource's name is 16 bytes and need not end in a zero
        std::memcpy(fill, &At<char>(Part(marker, kLabelBorderParams), kParamsFill), 16);
        const bool circle = std::strstr(fill, "reticle") != nullptr;      // not the arrow on the rectangle's edge
        const bool ours = now.left == set.left && now.top == set.top && now.width == set.width && now.height == set.height;
        if (circle && !ours && now.width > 0 && height > kBaseHeight &&
                (At<int>(marker, kControlFlags) & kControlVisible) != 0) {
            const int size = (2 * now.width * height + kBaseHeight) / (2 * kBaseHeight);
            set = {now.left + now.width / 2 - size / 2, now.top + now.height / 2 - size / 2, size, size};
            SetExtent(marker, set);
        }
    }
    // The pause notice left of the minimap (PausePanel, above). Every frame: the game
    // places it anew whenever it pauses, and the minimap stands lower in combat mode.
    if (void* pause = PausePanel()) PlacePause(hud, pause, client, width);
    if (!g_row.usable) return;

    // The menu's viewport starts at the screen's corner and is as wide as the screen.
    // A clamp rectangle no taller than the menu keeps PositionMenu (0x00686090) from
    // moving it between two draws.
    int* origin = &At<int>(menu, kMenuOrigin);
    origin[0] = 0;
    origin[1] = 0;
    At<int>(menu, kMenuWidth) = width;
    int* clamp = &At<int>(menu, kMenuClamp);
    clamp[0] = 0; clamp[1] = 0; clamp[2] = width; clamp[3] = 0;

    // The default action, the first place's. The executable still has the routine
    // that names it, CClientExoAppInternal::GetDefaultActions (0x00620620). The PC game
    // calls it only for event 0xEF (0x00621FDD) and the pointer over the world
    // (0x0062244F), and reads its list at +0x4C8 on a click in the world (its list was
    // empty in the running game, 2026-10-05); rebuilding it every frame for the same
    // target is safe, as no engine pointer into the old list lasts a frame. For
    // the HUD's target it makes a one-entry list with the action's name and icon
    // ("Dialog" for someone to talk to, "Open" for a door, "Attack", and "No Action"
    // with i_noaction), which is what the maintainer's frames of the Xbox game show
    // in the first place. It returns without touching its list when there is no
    // target object, so that case is "No Action" here.
    const int kind = At<signed char>(menu, kMenuTargetKind);
    char* usualEntry = nullptr;
    if (seen) {
        void* internal = At<void*>(client, 4);
        reinterpret_cast<void(__thiscall*)(void*)>(kGetDefaultActions)(internal);
        if (At<int>(internal, kDefaultActions + 4) > 0) usualEntry = At<char*>(internal, kDefaultActions);
    }

    CombatMessage(hud, client, width);

    // The target's first list holds the default action too, where it is one of the
    // target's own actions (read from a hostile target's lists in the running game:
    // Critical Strike, Master Power Attack, Attack). The slot keeps to the others:
    // the second place is the feats, a door's lock, a droid's repair.
    char* first = target ? At<char*>(menu, kMenuActionLists) : nullptr;
    const int firstCount = first ? At<int>(menu, kMenuActionLists + 4) : 0;
    int usual = -1;
    for (int i = 0; usualEntry && i < firstCount; ++i)
        if (At<int>(first + i * kEntrySize, kEntryId) == At<int>(usualEntry, kEntryId)) usual = i;
    const int others = firstCount - (usual >= 0 ? 1 : 0);
    const bool feats = others >= 1 && kind >= 0 && kind < 4;
    if (feats && usual >= 0) {
        int& chosen = At<int>(menu, kMenuChosen + kind * 3 * 4);
        int found = -1;
        for (int i = 0; i < firstCount; ++i)
            if (At<int>(first + i * kEntrySize, kEntryId) == chosen) found = i;
        // The engine's up and down walk the whole list and so reach the default
        // action: coming from the entry after it, it was going backwards, and is
        // sent on to the entry before; otherwise on to the entry after.
        static int last = -1;
        if (found < 0 || found == usual) {
            const int after = (usual + 1) % firstCount, before = (usual + firstCount - 1) % firstCount;
            const bool backwards = found == usual && last == At<int>(first + after * kEntrySize, kEntryId);
            char* entry = first + (backwards ? before : after) * kEntrySize;
            chosen = At<int>(entry, kEntryId);
            void* icon = Part(Part(menu, kMenuActions), kActionIcon);
            SetFill(Part(icon, kButtonBorderParams), entry + kEntryIcon);
            SetFill(Part(icon, kButtonHilightParams), entry + kEntryIcon);
        }
        last = chosen;
    }

    // The texts. The Xbox names the selected action in the box and keeps the
    // target's name in the name bar; the PC puts a target slot's action in the name
    // bar and nothing in the box (CSWGuiTargetActionMenu::UpdateNameLabel).
    // The slot the HUD holds, even while another screen has the input (issue 56).
    int focused = KmrpHeldActionSlotK1(hud);
    // A slot the game still holds after its list has emptied: after a cutscene, or as
    // combat ends, the game leaves its focus on a target slot with nothing in it ("xbox
    // row: focused 0 ... first list 0", the maintainer's log, 2026-10-28). This layout hides
    // an empty slot (HideSlot), so the selection was nowhere to be seen, the first place
    // was not lit because a slot held the focus, and left and right started from the hidden
    // slot's place at the row's far end, so right went left. The focus is let go of: the
    // first place is the selection then, as whenever no slot holds it. Through the panel's
    // own SetActiveControl (vtable slot 2, CSWGuiPanel's 0x0040A630), with no sound.
    if (focused >= 0) {
        const int count = focused < kTargetSlots
            ? At<int>(menu, kMenuActionLists + focused * 0xC + 4)
            : At<int>(hud, kHudPersonalLists + (focused - kTargetSlots) * 0xC + 4);
        if (count <= 0) {
            using SetActive = void(__thiscall*)(void*, void*, int);
            reinterpret_cast<SetActive>((*reinterpret_cast<void***>(hud))[2])(hud, nullptr, 0);
            focused = -1;
        }
    }
    // debug-logs=2: the row's state each time it changes (issue 56, two places lit and
    // the selection stuck while bashing).
    if (KmrpDebugLevel() >= 2) {
        static char last[160];
        char line[160];
        wsprintfA(line, "xbox row: focused %d, kind %d, target %d, first list %d, default at %d, feats %d, chosen %d",
                  focused, kind, target ? 1 : 0, firstCount, usual, feats ? 1 : 0,
                  kind >= 0 && kind < 4 ? At<int>(menu, kMenuChosen + kind * 3 * 4) : -1);
        if (std::strcmp(line, last) != 0) {
            std::strcpy(last, line);
            ControllerLogK1(line);
        }
    }
    {
        using Describe = void(__thiscall*)(void*, void*);
        const Describe describe = reinterpret_cast<Describe>(kSetDescription);
        if (target && focused >= 0 && focused < kTargetSlots && kind >= 0 && kind < 4) {
            char* list = At<char*>(menu, kMenuActionLists + focused * 0xC);
            const int count = At<int>(menu, kMenuActionLists + focused * 0xC + 4);
            if (list && count > 0) {
                char* entry = list;
                const int chosen = At<int>(menu, kMenuChosen + (kind * 3 + focused) * 4);
                for (int i = 0; i < count; ++i)
                    if (At<int>(list + i * kEntrySize, kEntryId) == chosen) entry = list + i * kEntrySize;
                describe(hud, entry);      // an entry begins with its name, a CExoString
            }
            // The name bar keeps the target's name: UpdateNameLabel shows it when the
            // named slot's list is empty. The named slot is the focused one (0 to 2
            // here), never -1. The engine calls m_aActions[slot].IsActive() before it
            // tests for a negative slot (0x00685CB0), so slot -1 read 0x18C to 0x6D8
            // bytes before the menu and crashed a player whose page there was not
            // committed: 0x00685840 reading [ecx+0x208], five times on 2026-11-26
            // (docs/crash-audit-2026-12.md, C-01). The count is 0 for this one call
            // and put back after; UpdateNameLabel and the SetNameLabel it calls read
            // no list.
            if (seen) {
                char& named = At<char>(menu, kMenuNamedSlot);
                int& shown = At<int>(menu, kMenuActionLists + focused * 0xC + 4);
                const char was = named;
                const int entries = shown;
                named = static_cast<char>(focused);
                shown = 0;
                reinterpret_cast<void(__thiscall*)(void*, void*)>(kUpdateNameLabel)(menu, seen);
                shown = entries;
                named = was;
            }
        } else if (focused < 0) {
            if (usualEntry) {
                describe(hud, usualEntry);
            } else if (String* none = NoActionName(client)) {
                describe(hud, none);
            }
        }
    }

    // The name, its frame and the health bar. SetNameLabel shrinks the name to its
    // text, gives the background the same rectangle and stacks the bar right under
    // it; the Xbox frame has a fixed row for each. A name too long for one row keeps
    // the height the engine gave it.
    // The strip is there while the engine shows the combat-mode message's label,
    // which it does in combat mode.
    const int actionHeight = SizedHeight(KmrpHudOptions::XboxActions, height);   // the action menu's lengths at its size
    const bool strip = (At<int>(Part(hud, kHudMessage), kControlFlags) & kControlVisible) != 0;
    const int lower = strip ? Scale(kStripShift, height) : 0;
    if (strip) {
        void* label = Part(hud, kHudSpareLabel);
        void* fill = Part(label, kLabelBorderParams);
        const Extent was = At<Extent>(label, kControlExtent);
        float* colour = &At<float>(fill, kParamsColour);
        const float colourWas[3] = {colour[0], colour[1], colour[2]};
        reinterpret_cast<void(__cdecl*)()>(kStartLayer)();
        using Viewport = int(__cdecl*)(int, int, int, int, void*, int, float);
        if (reinterpret_cast<Viewport>(kSetupViewport)(0, 0, width, height, reinterpret_cast<void*>(kNoColouring), 0, 1.0f)) {
            using Draw = void(__thiscall*)(void*, float);
            const Draw draw = reinterpret_cast<Draw>((*reinterpret_cast<void***>(label))[14]);
            const int bottom = Scale(kStripHeight, height);
            SetFill(fill, kStripFill);
            At<float>(fill, kParamsAlpha) = kStripAlpha;
            SetExtent(label, {0, 0, width, bottom});
            draw(label, 0.0f);
            SetFill(fill, kLineFill);
            At<float>(fill, kParamsAlpha) = 1.0f;
            std::memcpy(colour, kLineColour, sizeof kLineColour);
            SetExtent(label, {0, bottom - 2, width, 2});
            draw(label, 0.0f);
            std::memcpy(colour, colourWas, sizeof colourWas);
            reinterpret_cast<void(__cdecl*)()>(kCloseViewport)();
        }
        reinterpret_cast<void(__cdecl*)()>(kStopLayer)();
        SetExtent(label, was);
    }
    {
        void* border = Part(hud, kHudMapBorder);
        void* window = Part(hud, kHudMapButton);
        Extent at = At<Extent>(border, kControlExtent);
        at.top = g_row.mapBorderTop + lower;
        SetExtent(border, at);
        g_mapBorderSet = at;
        if (g_mapBorderForeign) SetFillName(Part(border, kLabelBorderParams), "");
        at = At<Extent>(window, kControlExtent);
        at.top = g_row.mapButtonTop + lower;
        SetExtent(window, at);
        At<int>(hud, kHudMapWindowTop) = g_row.mapWindowTop + lower;
    }

    void* nameLabel = Part(menu, kMenuNameLabel);
    Extent name = At<Extent>(nameLabel, kControlExtent);
    const int barHeight = SizedHeight(KmrpHudOptions::XboxTargetBar, height);
    const int nameRow = Scale(kNameHeight, barHeight);
    if (name.height < nameRow || name.top != g_row.nameTop + lower) {
        if (name.height < nameRow) name.height = nameRow;
        name.top = g_row.nameTop + lower;
        SetExtent(nameLabel, name);
    }
    auto fromName = [&](const int box[4]) {
        return Extent{name.left + Scale(box[0], barHeight), name.top + Scale(box[1], barHeight),
                      Scale(box[2], barHeight), Scale(box[3], barHeight)};
    };
    // Red around a hostile target's name, as the Xbox game had it (seen in the
    // reference video: "Sith Soldier" in a red frame over a red bar).
    // The engine's frame on the first target slot is the sign; once the Xbox frame
    // has replaced it, the last sign seen stands until the engine writes another.
    static bool hostile = false;
    {
        const char* frame = &At<char>(Part(menu, kMenuActions), kButtonBorderParams + kParamsFill);
        if (_strnicmp(frame, kSlotEnginePrefix, sizeof kSlotEnginePrefix - 1) == 0) hostile = SameName(frame, kSlotHostile);
    }
    // A name taller than its row, on two lines or one at a large text size: the frame
    // grows by the difference and the health bar moves down by it (the maintainer,
    // 2026-10-19: "the top left bar should become taller too to accommodate the current
    // text on it"; "Training Computer" ran onto the bar). The frame is then drawn in
    // three slices, so that only its plain middle stretches and its lines and ends stay
    // as they are: KmrpXboxHudBarsK1 draws all three under the menu's controls, and the
    // frame label, covering them, has no art. A name that fits its row keeps the whole
    // frame on the label, as before.
    const int extra = name.height - nameRow;
    const Extent frame = fromName(kNameFrame);
    g_nameFrameDrawn = {frame.left, frame.top, frame.width, frame.height + (std::max)(0, extra)};
    void* frameLabel = Part(menu, kMenuNameBackground);
    g_nameSlices = NameSlices{};
    if (extra > 0) {
        const int split = name.top + Scale(kNameFrame[1] + kFrameSplit, barHeight);
        SetExtent(frameLabel, {frame.left, frame.top, frame.width, frame.height + extra});
        SetFillName(Part(frameLabel, kLabelBorderParams), "");
        g_nameSlices.draw = true;
        g_nameSlices.hostile = hostile ? 1 : 0;
        g_nameSlices.top = {frame.left, frame.top, frame.width, split - frame.top};
        g_nameSlices.middle = {frame.left, split, frame.width, extra};
        g_nameSlices.bottom = {frame.left, split + extra, frame.width, frame.top + frame.height - split};
        g_nameSlices.width = width;
        g_nameSlices.height = height;
    } else {
        SetExtent(frameLabel, frame);
        SetFill(Part(frameLabel, kLabelBorderParams), hostile ? kFrameHostile : kFrameFriendly);
    }
    Extent health = fromName(kHealthBar);
    health.top += (std::max)(0, extra);
    SetExtent(Part(menu, kMenuHealthBar), health);
    SetExtent(Part(menu, kMenuHealthBackground), health);
    // The speech box stays under the name bar: down with the combat strip and with a
    // taller frame. (Until 2026-10-19 it stayed at the layout's place, under the bar
    // only outside combat mode.)
    if (int* bubble = BarkBubble())
        if (g_layout.bubbleKept) bubble[1] = g_layout.bubbleTop + lower + (std::max)(0, extra);

    // Its height: the whole screen. The engine ends the viewport at the health bar
    // for a target with no action, which hides the three slots; the Xbox row shows a
    // slot with nothing in it as a dim frame, and with the Xbox frame on them (below)
    // that is what the engine's empty slots are.
    At<int>(menu, kMenuHeight) = height;
    const bool grenades = (At<unsigned>(menu, kMenuFlags) & 1) != 0 &&
        At<int>(menu, kMenuActionLists + kSharedTarget * 0xC + 4) != 0;

    // The action box, as tall as the tallest description of every action seen this
    // session at the text size in use (TallestDescription), whichever is shown, with the description
    // in the middle of that height (the maintainer, 2026-10-18). The engine sets the
    // description, and its background, to its own text's height on the edge it grows
    // up from (SetActionDescription); it is moved only while it is there, so it is
    // moved once per text. kBoxEmptyLine is for a row with no action to measure.
    // Until 2026-10-18 the box followed each description, measured at the original
    // text size (K1TextLayout.cpp), so the text was squeezed into it at larger sizes,
    // and with no description it kept the last one's height.
    {
        const int tallest = TallestDescription(hud, menu, usualEntry, NoActionName(client));
        void* box = Part(hud, kHudMouldings);
        void* label = Part(hud, kHudDescription);
        Extent text = At<Extent>(label, kControlExtent);
        const int edge = At<int>(hud, kHudDescriptionBottom);
        const int band = (std::max)({tallest, text.height, tallest > 0 ? 0 : Scale(kBoxEmptyLine, actionHeight)});
        if (text.height > 0 && text.height < band && text.top + text.height == edge) {
            text.top = edge - band + (band - text.height) / 2;
            SetExtent(label, text);
            SetExtent(Part(hud, kHudDescriptionBackground), text);
        }
        Extent wanted = At<Extent>(box, kControlExtent);
        const int bottom = wanted.top + wanted.height;
        wanted.top = edge - band - Scale(kBoxAboveText, actionHeight);
        wanted.height = bottom - wanted.top;
        if (wanted.height > 0 && wanted.top >= 0) SetExtent(box, wanted);
    }

    // The party's vitality bars in the Xbox HUD's curved art, and every bar that is
    // neither full nor empty emptied for the panel's draw: KmrpXboxHudBarsK1 draws
    // its filled part afterwards.
    for (int member = 0; member < 3; ++member) {
        void* fill = Part(hud, kHudParty + member * kPartySize + kPartyVitalityFill);
        const char* now = &At<char>(fill, kParamsFill);
        if (SameName(now, kFlatHealth)) SetFill(fill, kCurvedHealth);
        else if (SameName(now, kFlatPoison)) SetFill(fill, kCurvedPoison);
        for (int kind = 0; kind < 2; ++kind) {
            void* bar = Part(hud, kHudParty + member * kPartySize + kPartyBars[kind]);
            Bar& held = g_bars[member][kind];
            held = Bar{};
            if (!(At<int>(bar, kControlFlags) & kControlVisible)) continue;
            held.bar = bar;
            held.value = At<int>(bar, kBarValue);
            At<int>(bar, kControlFlags) &= ~kControlVisible;     // not by the panel: KmrpXboxHudBarsK1 draws it
        }
    }

    // The first place: the default action, selected while no slot has the focus.
    g_first = FirstPlace{};
    g_first.draw = true;
    g_first.selected = focused < 0;
    g_first.width = width;
    g_first.height = height;
    std::memcpy(g_first.icon, usualEntry ? usualEntry + kEntryIcon : kNoActionIcon, 16);
    g_first.frame = g_row.part[0];
    g_first.picture = g_row.part[1];
    g_first.frame.left -= kTablePlaces[0] * g_row.pitch;
    g_first.picture.left -= kTablePlaces[0] * g_row.pitch;
    if (g_first.selected) {
        const Extent frame = g_first.frame;
        g_first.frame = Centred(frame, Scale(kLarge[0][0], actionHeight), Scale(kLarge[0][1], actionHeight));
        g_first.picture = OnBox(g_first.frame, Scale(kLarge[1][0], actionHeight), Scale(kLarge[1][1], actionHeight));
    } else {
        g_first.picture = OnBox(g_first.frame, g_first.picture.width, g_first.picture.height);
    }

    // The slots: each at its place in the row, the focused one large. Two pairs share a
    // place (kPlace): the grenades and the mines (grenades while the target offers any),
    // and the target's feats and the character's skills (the feats, with the skills
    // joined to their end, while the target has any; the skills alone otherwise).
    bool occupied[kRowPlaces + 1] = {};
    for (int slot = 0; slot < kSlots; ++slot) {
        void* action = slot < kTargetSlots
            ? Part(Part(menu, kMenuActions), slot * kActionSize)
            : Part(Part(hud, kHudPersonalActions), (slot - kTargetSlots) * kActionSize);
        const int shift = (kPlace[slot] - kTablePlaces[0]) * g_row.pitch;
        Extent part[4];
        for (int p = 0; p < 4; ++p) {
            part[p] = g_row.part[p];
            part[p].left += shift;
        }
        // The slot's button carries the focus, so it alone is made invisible while the
        // slot is parked, and visible again when the slot comes back: the engine sets
        // that flag when a slot's contents change, not every frame. (Clearing it on
        // the icon as well left the grenade slot as two arrows around nothing when it
        // came back, 2026-10-05.)
        bool* const parked = g_parked;
        if (slot == (grenades ? kSharedPersonal : kSharedTarget) || slot == (feats ? kSkillsSlot : kFeatsSlot)) {
            for (int p = 0; p < 4; ++p) {
                part[p].left = part[p].top = kParked;
                SetExtent(Part(action, kActionParts[p]), part[p]);
            }
            HideSlot(slot, action);
            parked[slot] = true;
            continue;
        }
        // Shown exactly while its list has entries, whether it was parked or not (see
        // g_parked): the pad cannot choose an empty slot (seen 2026-10-05, a large
        // yellow frame around an empty mines slot after a fight; and 2026-10-18, the
        // mines' slot with Trask targeted), and its place gets the dim frame below.
        const int count = slot < kTargetSlots
            ? At<int>(menu, kMenuActionLists + slot * 0xC + 4)
            : At<int>(hud, kHudPersonalLists + (slot - kTargetSlots) * 0xC + 4);
        if (count <= 0) HideSlot(slot, action);
        else if (g_hidden[slot]) { At<int>(action, kControlFlags) |= kControlVisible; g_hidden[slot] = false; }
        parked[slot] = false;
        // The engine hides a slot whose list is empty (CSWGuiMainInterfaceAction::Show).
        if (At<int>(action, kControlFlags) & kControlVisible) occupied[kPlace[slot]] = true;
        const Extent frame = part[0];
        const int (*size)[2] = slot == focused ? kLarge : kSmall;
        if (slot == focused) {
            part[0] = Centred(frame, Scale(size[0][0], actionHeight), Scale(size[0][1], actionHeight));
            for (int p = 1; p < 3; ++p)
                part[p] = OnBox(part[0], Scale(size[p][0], actionHeight), Scale(size[p][1], actionHeight));
            part[3] = {part[2].left, part[2].top + part[2].height / 2, part[2].width,
                       part[2].height - part[2].height / 2};
        } else {
            part[1] = OnBox(frame, part[1].width, part[1].height);     // a small slot's picture, in its box's middle too
        }
        if (slot < kTargetSlots) {
            void* normal = Part(action, kButtonBorderParams);
            void* selected = Part(action, kButtonHilightParams);
            if (_strnicmp(&At<char>(normal, kParamsFill), kSlotEnginePrefix, sizeof kSlotEnginePrefix - 1) == 0) {
                std::memcpy(g_engineFrame[slot][0], &At<char>(normal, kParamsFill), 16);
                SetFill(normal, kSlotFrame);
            }
            if (_strnicmp(&At<char>(selected, kParamsFill), kSlotEnginePrefix, sizeof kSlotEnginePrefix - 1) == 0) {
                std::memcpy(g_engineFrame[slot][1], &At<char>(selected, kParamsFill), 16);
                SetFill(selected, kSlotFrameSelected);
            }
        }
        // The selected slot's arrows are yellow on the Xbox (reference video, 21:21,
        // "Adrenal Strength (self)"), the others' blue. The arrow strip is on the up
        // button (build_xbox_hud.py).
        SetFill(Part(Part(action, kActionParts[2]), kButtonBorderParams), slot == focused ? kArrowsSelected : kArrows);
        for (int p = 0; p < 4; ++p) SetExtent(Part(action, kActionParts[p]), part[p]);
        // With the default action and one feat, the slot has nothing to walk through.
        if (slot == kFeatsSlot && others == 1) {
            g_arrowsHidden = true;
            At<int>(Part(action, kActionParts[2]), kControlFlags) &= ~kControlVisible;
            At<int>(Part(action, kActionParts[3]), kControlFlags) &= ~kControlVisible;
        }
    }
    // Every place with no slot shown: a dim frame, which KmrpXboxHudBarsK1 draws.
    g_first.empties = 0;
    for (int place = 1; place <= kRowPlaces; ++place) {
        if (occupied[place]) continue;
        Extent dim = g_row.part[0];
        dim.left += (place - kTablePlaces[0]) * g_row.pitch;
        g_first.empty[g_first.empties++] = dim;
    }
}

// The row's lists, shaped as the Xbox's six places (kPlace, above; issues #55, #50).
//
// The lists are the engine's, made anew for every draw: CSWGuiMainInterface::
// PopulateMenus (0x00689D80) empties the six personal lists, fills each from
// CSWCCreature::GetPersonalActions (0x00619DB0: the character's own Force powers, then
// three kinds of usable item, GetUsableItems with 1, 4 and 2), and calls
// CSWGuiTargetActionMenu::PopulateMenus, which fills the target's three lists and then
// shows the target's slots by them; the personal slots are shown after it returns.
// This is hooked in that routine after its loop has filled the target's lists and
// before it shows any slot (ebp = the menu, since 0x0068941B):
//     00689478  7C BC                    jl 0x00689436      ; the next list
//     0068947A  C7 44 24 14 00 00 00 00  mov dword ptr [esp+0x14], 0
//     00689482  8B DD                    mov ebx, ebp       ; the slots are shown
// Nothing in the routine jumps into those eight bytes (its jumps were read for it), and
// they hold no address to relocate. Every list is complete there and none has been read;
// the routine and the list makers are each called from one place only (0x00689E78,
// 0x0068946C, 0x00619DC5, read from the executable), so nothing but the HUD's row sees
// the change. Only while the Xbox layout is the one shown: with mouse or keyboard every
// list is the game's own, and the PC HUD's slots and Stealth toggle are untouched.
//
// Here:
//   - the other usable items (the third personal list) are joined to the end of the
//     medical items (the second): the Xbox has one place for defensive items;
//   - the third personal list, so emptied, holds the skills: Stealth, while it can be
//     used. With no target it is the second place;
//   - with a target, Stealth is joined to the end of the target's first list as well,
//     whose other entries are the feats: the second place is "your feats and skills".
// Until 2026-10-18 Stealth was added to the first personal list, the character's own
// Force powers, at the routine's entry (0x00689410, a hook of its own): among the Force
// powers, where the manual has none of it. And the character's own Force powers were
// joined to the target's, which left the fifth place empty.
//
// An entry carries its own routine, and the game calls it the same way from any list:
// CSWGuiTargetActionMenu::DoTargetAction (0x00689798) and
// CSWGuiMainInterface::DoPersonalAction (0x0068AEA2) push the character and the entry's
// id and call [entry+0x0C] with ecx the object the entry names plus its adjustment
// (+0x10). So a copied entry is used as from its own slot. An entry whose id the list
// already has is left out, so a chosen id names one entry.
//
// Stealth: the Xbox game has no button for it (manual, page 5); skills are in the
// second icon (page 8), and Stealth mode needs the skill and a stealth field generator
// (page 30). The PC has it only as the HUD's toggle TB_STEALTH, which this layout
// parks, and as a keyboard key. The entry is what the engine's own are (0x38 bytes,
// CSWGuiInterfaceAction): a name, an id by which the HUD remembers the chosen entry, a
// routine, the object acted on, an icon, bit 0 of the flags for "can be used" and a
// count. Condition and action are TB_STEALTH's own (OnStealthButtonPressed,
// 0x00688640): CSWCCreature::IsStealthCapable (the area allows it, the skill can be
// used, a stealth field generator is on the belt) and PartyMenuStealth. Name and icon
// are the skill's in skills.2da, row 2: dialog.tlk 325 and isk_stealth, which
// swpc_tex_gui.erf holds.
constexpr std::uintptr_t kGetParty = 0x005ED8B0;           // CClientExoApp::GetSWParty()
constexpr std::uintptr_t kGetPlayerCharacter = 0x00635460; // CSWParty::GetPlayerCharacter()
constexpr std::uintptr_t kIsStealthCapable = 0x00610AC0;   // CSWCCreature::IsStealthCapable()
constexpr std::uintptr_t kPartyMenuStealth = 0x0060F4B0;   // CSWCCreature::PartyMenuStealth(int, int)
constexpr std::uintptr_t kActionsAllocate = 0x004F7920;    // CExoArrayList<CSWGuiInterfaceAction>::Allocate(int)
constexpr std::uintptr_t kActionClear = 0x0063C000;        // CSWGuiInterfaceAction::Clear(), thiscall, plain ret
constexpr std::ptrdiff_t kObjectId = 0x04;                 // a client object's id
constexpr std::ptrdiff_t kEntryRoutine = 0x0C;             // and three words of a member pointer's adjustment
constexpr std::ptrdiff_t kEntryObject = 0x1C;
constexpr std::ptrdiff_t kEntryFlags = 0x30;
constexpr std::ptrdiff_t kEntryCount = 0x34;
constexpr int kListLimit = 1024;
constexpr int kStealthName = 325;                          // dialog.tlk: "Stealth"
constexpr char kStealthIcon[16] = "isk_stealth";
// Read by KMRP alone (StealthChosen ignores it, ListHasId finds it). In the engine's ids
// 0x10000000 marks a feat, 0x20000000 a Force power and 0x40000000 an item, so this reads
// as feat 2; the PC game has no Stealth entry in any action list (its Stealth is
// TB_STEALTH), and no engine reader of an entry's id was found.
constexpr int kStealthId = 0x10000002;

bool StealthCapable(void* creature)
{
    return creature && reinterpret_cast<int(__thiscall*)(void*)>(kIsStealthCapable)(creature) != 0;
}

// Called by the HUD as a member of the character (ecx), with the id and the character.
//
// PartyMenuStealth takes two words off the stack itself (both its ways out are
// `ret 8`, 0x0060F4F5 and 0x0060F508) and uses neither; the toggle pushes two zeros
// for it (0x0068866D). It is the shape of an action row's routine. Called without
// them on 2026-10-13 it took eight bytes of this routine's frame with it, and the
// game ended on A (0xC0000005, a return into the character's address): the routine's
// signature had been taken from a decompiler, which showed no arguments.
void __fastcall StealthChosen(void*, void*, int, void* creature)
{
    if (StealthCapable(creature))
        reinterpret_cast<void(__thiscall*)(void*, int, int)>(kPartyMenuStealth)(creature, 0, 0);
}

int ListCount(void* list)
{
    const int count = At<int>(list, 4);
    return count >= 0 && count <= kListLimit && At<char*>(list, 0) ? count : 0;
}

bool ListHasId(void* list, int id)
{
    char* entries = At<char*>(list, 0);
    for (int i = 0, count = ListCount(list); i < count; ++i)
        if (At<int>(entries + i * kEntrySize, kEntryId) == id) return true;
    return false;
}

// `count` more entries at a list's end, through the engine's own Allocate; the first
// of them, or null.
char* GrowList(void* list, int count)
{
    const int had = At<int>(list, 4);
    if (had < 0 || had + count > kListLimit || count <= 0) return nullptr;
    reinterpret_cast<void(__thiscall*)(void*, int)>(kActionsAllocate)(list, had + count);
    char* entries = At<char*>(list, 0);
    if (!entries) return nullptr;
    At<int>(list, 4) = had + count;
    return entries + had * kEntrySize;
}

// Every entry of `from` whose id `to` lacks, copied to the end of `to`: the name (a
// CExoString, +0x00) by the engine's own assignment, the rest (id, routine, object,
// icon, flags, count) as plain data.
void JoinList(void* to, void* from)
{
    char* source = At<char*>(from, 0);
    const int count = ListCount(from);
    int take[kListLimit], taking = 0;
    for (int i = 0; i < count; ++i)
        if (!ListHasId(to, At<int>(source + i * kEntrySize, kEntryId))) take[taking++] = i;
    char* entry = GrowList(to, taking);
    for (int k = 0; entry && k < taking; ++k, entry += kEntrySize) {
        const char* copied = source + take[k] * kEntrySize;
        reinterpret_cast<String*(__thiscall*)(void*, const String*)>(K1_EXOSTRING_ASSIGN)(entry, reinterpret_cast<const String*>(copied));
        std::memcpy(entry + kEntryId, copied + kEntryId, kEntrySize - kEntryId);
    }
}

// A list emptied as PopulateMenus empties one: each entry cleared, the count 0.
void EmptyList(void* list)
{
    char* entries = At<char*>(list, 0);
    for (int i = 0, count = ListCount(list); i < count; ++i)
        reinterpret_cast<void(__thiscall*)(void*)>(kActionClear)(entries + i * kEntrySize);
    At<int>(list, 4) = 0;
}

void AddStealth(void* list, void* creature, void* client)
{
    if (ListHasId(list, kStealthId)) return;
    char* entry = GrowList(list, 1);
    if (!entry) return;
    String name;
    reinterpret_cast<String*(__thiscall*)(void*, String*, int)>(K1_GET_GUI_STRING)(client, &name, kStealthName);
    reinterpret_cast<String*(__thiscall*)(void*, const String*)>(K1_EXOSTRING_ASSIGN)(entry, &name);
    reinterpret_cast<void(__thiscall*)(String*)>(K1_EXOSTRING_DTOR)(&name);
    At<int>(entry, kEntryId) = kStealthId;
    void (__fastcall* const routine)(void*, void*, int, void*) = StealthChosen;
    std::memset(Part(entry, kEntryRoutine), 0, 16);
    std::memcpy(Part(entry, kEntryRoutine), &routine, sizeof routine);
    At<unsigned>(entry, kEntryObject) = At<unsigned>(creature, kObjectId);
    std::memcpy(Part(entry, kEntryIcon), kStealthIcon, sizeof kStealthIcon);
    At<unsigned>(entry, kEntryFlags) = (At<unsigned>(entry, kEntryFlags) & ~0x1Eu) | 1u;
    At<int>(entry, kEntryCount) = 1;
}

// How many of the target's grenades are its own, the mines joined after them; -1 while
// the lists are the game's own. Read by KmrpTargetRowUseK1, below.
int g_ownGrenades = -1;

extern "C" void __cdecl KmrpXboxHudListsK1(void* menu)
{
    g_ownGrenades = -1;
    if (!menu || !Enabled() || !g_layout.xbox || !IsControllerInputActiveK1()) return;
    void* hud = At<void*>(menu, kMenuInterface);
    void* app = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    void* client = app ? At<void*>(app, 4) : nullptr;
    if (!hud || !client) return;
    void* medical = Part(hud, kHudPersonalLists + 1 * 0xC);
    void* skills = Part(hud, kHudPersonalLists + 2 * 0xC);     // the other usable items, until joined
    JoinList(medical, skills);
    EmptyList(skills);
    // The character's mines at the end of the target's grenades, while the target offers
    // any (issue 113). The two share the third place (kPlace), which shows the grenades
    // then, so the mines could not be chosen in a fight. The Xbox manual's fourth icon is
    // "for offensive items like grenades", and mines are those too. A joined mine keeps its
    // routine and object, so the target menu's UseAction (0x00689610), which calls the
    // chosen entry's routine on the entry's object with the character, lays it as the
    // personal row does (Stealth in the feats' list relies on the same).
    void* grenades = Part(menu, kMenuActionLists + kSharedTarget * 0xC);
    g_ownGrenades = ListCount(grenades);
    if (g_ownGrenades > 0)
        JoinList(grenades, Part(hud, kHudPersonalLists + (kSharedPersonal - kTargetSlots) * 0xC));
    void* party = reinterpret_cast<void*(__thiscall*)(void*)>(kGetParty)(client);
    void* creature = party ? reinterpret_cast<void*(__thiscall*)(void*)>(kGetPlayerCharacter)(party) : nullptr;
    if (!StealthCapable(creature)) return;
    AddStealth(skills, creature, client);
    void* feats = Part(menu, kMenuActionLists + kFeatsSlot * 0xC);
    if (ListCount(feats) > 0) AddStealth(feats, creature, client);
}

// A joined entry used from the target's row, as from the character's own row.
//
// The target's row is used through CSWGuiTargetActionMenu::DoTargetAction (0x00689610).
// After it has the chosen entry (esi) and before it calls the entry's routine, it reads
// the kind of target (menu +0x1AEA): a hostile (3) out of combat mode marks the action
// as an attack (0x00689707 to 0x00689710), and a hostile shows "COMBAT MODE engaged"
// (dialog.tlk 48208, 0x00689732 to 0x00689751); after the routine the mark turns combat
// mode on (SetAttackTarget(1), 0x006897CF). The character's own row
// (CSWGuiMainInterface::DoPersonalAction, 0x0068AE53 on) does neither. So Stealth or a
// mine chosen from the target's row while a hostile was targeted out of combat started
// a fight, which ended the Stealth at once.
//
// Two hooks in that routine. The first, after it has checked that the entry can be used
// (test byte ptr [ebp+0x440], 1 at 0x006896E9: seven bytes, nothing to relocate), gives
// a joined entry the kind "no target" (-1, what 0x0060FC00 starts from) for the
// routine's two tests; the second, after the entry's routine (imul ebx, ebx, 0x71C at
// 0x0068979B: six bytes, nothing to relocate), puts the kind back. Every way through
// the routine from the first passes the second: there is no exit between them. Nothing
// reads the kind in between but those two tests (0x00689707, 0x0068971F): a mine's
// routine, CSWCCreature::PartyMenuUseItem (0x0060F590, `ret 8`), only sends the server a
// message (0x00677BD0), and Stealth's is StealthChosen, above. Entries the game made
// itself are never touched.
void* g_retypedMenu = nullptr;
signed char g_retypedKind = 0;

extern "C" void __cdecl KmrpTargetRowUsedK1(void* menu);

bool JoinedEntry(void* menu, const char* entry)
{
    if (At<int>(entry, kEntryId) == kStealthId) return true;   // only ever joined
    if (g_ownGrenades < 0) return false;
    void* grenades = Part(menu, kMenuActionLists + kSharedTarget * 0xC);
    const char* first = At<char*>(grenades, 0);
    const int count = ListCount(grenades);
    return first && entry >= first + g_ownGrenades * kEntrySize && entry < first + count * kEntrySize;
}

extern "C" void __cdecl KmrpTargetRowUseK1(void* entry, void* menu)
{
    if (g_retypedMenu) KmrpTargetRowUsedK1(g_retypedMenu);  // never left set; belt and braces
    if (!entry || !menu || !JoinedEntry(menu, static_cast<const char*>(entry))) return;
    g_retypedMenu = menu;
    g_retypedKind = At<signed char>(menu, kMenuTargetKind);
    At<signed char>(menu, kMenuTargetKind) = -1;
}

extern "C" void __cdecl KmrpTargetRowUsedK1(void* menu)
{
    if (!g_retypedMenu) return;
    if (g_retypedMenu == menu) At<signed char>(menu, kMenuTargetKind) = g_retypedKind;
    g_retypedMenu = nullptr;
}

// The pause box while the game lays it out its own way. Found and repaired on the Mac
// on 2026-10-08 (docs/windows-changes-from-macos.md, item 21), reproduced on Windows by
// the maintainer the same day, brought here on 2026-10-09.
//
// Each time the game pauses or changes the reason (an enemy sighted, "Action added to
// queue"), CSWGuiInGamePause::SetPauseReason (0x006C00C0) lays the box out again: two
// lines, with the box's button over both. KmrpXboxHudK1 puts everything right before
// the HUD's next draw, but the pause panel can be drawn once before that. Seen on the
// Mac: the trigger's picture, which is the button's fill, drawn as large as the game's
// button for a frame, and in a slow-motion film the game's two lines for a frame.
//
// So two hooks on that routine:
//
//   its entry (ecx = the pause panel):
//     006C00C0  6A FF                 push -1
//     006C00C2  64 A1 00 00 00 00     mov eax, fs:[0]
//   while the box carries this file's line, the picture comes off both of the
//   button's borders, so the game lays the box out with a button that draws nothing;
//
//   its end, after the last call and before the registers are restored (esi = the
//   pause panel, as since 0x006C00E7):
//     006C02A4  8B 4C 24 48           mov ecx, [esp+0x48]
//     006C02A8  5F                    pop edi
//   the box is laid out as this HUD has it and put left of the minimap at once, when
//   the Xbox layout is up and the pad is the device in use.
//
// Neither place is a branch's target (the routine's jumps were read for it), and
// neither has an address for a trampoline to relocate.
extern "C" void __cdecl KmrpXboxHudPauseReasonK1(void* pause)
{
    if (!pause || !Enabled() || pause != PausePanel() || !PauseCarriesOurs(pause)) return;
    const char none[16] = {};
    void* button = Part(pause, kPauseButton);
    for (const std::ptrdiff_t border : {kButtonBorderParams, kButtonHilightParams}) SetFill(Part(button, border), none);
    g_pauseStripped = true;
}

extern "C" void __cdecl KmrpXboxHudPauseReasonDoneK1(void* pause)
{
    if (!pause || !Enabled() || pause != PausePanel()) return;
    void* hud = g_layout.hud;
    if (!g_layout.xbox || !hud || !IsControllerInputActiveK1()) return;
    void* app = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    void* client = app ? At<void*>(app, 4) : nullptr;
    PlacePause(hud, pause, client, g_layout.width);
}
