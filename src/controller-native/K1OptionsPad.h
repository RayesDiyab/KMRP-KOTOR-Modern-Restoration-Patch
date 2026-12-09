#pragma once
// The pad on KMRP's own option pages (K1TextOptions.cpp, K1HudOptions.cpp) and their
// entry buttons on Graphics Options. Those are built at run time, so they are in none
// of the controller patch's tables of the game's screens; they ask it by name
// (K1XboxControls.cpp, exported by kmrp-controller.dll): whether the pad is the
// device in use, its glyph family, to keep a control off the pad's focus, and to paint
// the A an entry button shows while focused. Without the controller patch every answer
// is "no pad" and nothing here draws or skips anything.
//
// The pages' buttons that the pad presses by itself (B Close, Y Default, X the HUD
// page's other tab) show its glyph beside their caption while the pad is in use, as
// the Controller Layout screen's footer does (K1ControllerLayout.cpp): a label of the
// page wearing kmr<family>rm<code>, the controller patch's glyph art (the maintainer,
// 2026-10-19: "I want the close button to have the B glyph", "I should never be able to
// focus on these two buttons").
#include <windows.h>
#include <cstdint>
#include <cstring>

#include "K1EngineAddresses.h"
#include "K1Rect.h"
#include "K1CaptionInk.h"

namespace KmrpOptionsPad {

struct Api {
    int (__cdecl* padInUse)() = nullptr;
    char (__cdecl* family)() = nullptr;
    void (__cdecl* skip)(void*, int) = nullptr;
    void (__cdecl* entryBadge)(void*, int) = nullptr;
    // Since 2026-10-28: a picture of the patch's set on a border as its drawing for the
    // border's size, and a batch of them listed once (KmrpSetPictureK1, KmrpPictureBatchK1).
    void (__cdecl* setPicture)(void*, const char*) = nullptr;
    void (__cdecl* batch)(int) = nullptr;
    // Since 2026-12-08: a glyph sized by the one rule and drawn at that size
    // (KmrpGlyphFitK1, K1GlyphSize.h; issue 131).
    int (__cdecl* fitGlyph)(const char*, const int*, int, int*, char*) = nullptr;
    // And a picture queued for drawing in the background at a size (KmrpQueuePictureK1).
    void (__cdecl* queuePicture)(const char*, int, int) = nullptr;
};
inline const Api& Controller() {
    static Api api;
    static bool asked = false;
    if (!asked) {
        HMODULE module = GetModuleHandleW(L"kmrp-controller.dll");
        if (!module) return api;    // asked again later: the patch may load after this one
        asked = true;
        api.padInUse = reinterpret_cast<int(__cdecl*)()>(GetProcAddress(module, "KmrpPadInUseK1"));
        api.family = reinterpret_cast<char(__cdecl*)()>(GetProcAddress(module, "KmrpGlyphLetterK1"));
        api.skip = reinterpret_cast<void(__cdecl*)(void*, int)>(GetProcAddress(module, "KmrpPadFocusSkipK1"));
        api.entryBadge = reinterpret_cast<void(__cdecl*)(void*, int)>(GetProcAddress(module, "KmrpPaintGraphicsEntryPromptK1"));
        api.setPicture = reinterpret_cast<void(__cdecl*)(void*, const char*)>(GetProcAddress(module, "KmrpSetPictureK1"));
        api.batch = reinterpret_cast<void(__cdecl*)(int)>(GetProcAddress(module, "KmrpPictureBatchK1"));
        api.fitGlyph = reinterpret_cast<int(__cdecl*)(const char*, const int*, int, int*, char*)>(GetProcAddress(module, "KmrpGlyphFitK1"));
        api.queuePicture = reinterpret_cast<void(__cdecl*)(const char*, int, int)>(GetProcAddress(module, "KmrpQueuePictureK1"));
    }
    return api;
}
inline bool PadInUse() { const Api& a = Controller(); return a.padInUse && a.padInUse() != 0; }
inline char Family() { const Api& a = Controller(); return a.family ? a.family() : 'p'; }
inline void SkipFocus(void* control, bool skipped) {
    const Api& a = Controller();
    if (a.skip && control) a.skip(control, skipped ? 1 : 0);
}
inline void EntryBadge(void* button, bool shown) {
    const Api& a = Controller();
    if (a.entryBadge && button) a.entryBadge(button, shown ? 1 : 0);
}

// The engine's routines a glyph uses, found through the page's own lookup (the text
// page's harness answers them with mocks).
using Resolve = void* (*)(std::uintptr_t);

// A picture on a border (its parameters, `params`): the controller patch's drawing of it for
// the border's size where the patch is there and has it, so the page shows no missing texture
// for a frame (the HUD pages flashed as they opened, 2026-10-28); the engine's own by name
// otherwise. Set the border's size first. Several at once go between Batch(true) and
// Batch(false), which the patch lists in one go.
inline void SetPicture(void* params, const char* name, Resolve resolve) {
    const Api& a = Controller();
    if (a.setPicture) { a.setPicture(params, name); return; }
    char resref[16] = {};
    for (int i = 0; i < 16 && name[i]; ++i) resref[i] = name[i];
    reinterpret_cast<void(__thiscall*)(void*, const char*, int)>(resolve(K1_BORDER_SET_FILL_IMAGE))(params, resref, 1);
}
inline void Batch(bool begin) { const Api& a = Controller(); if (a.batch) a.batch(begin ? 1 : 0); }
// The picture `name` drawn in the background for a border `width` by `height`, ahead of
// its use, where the controller patch is there to draw it.
inline void QueuePicture(const char* name, int width, int height) {
    const Api& a = Controller();
    if (a.queuePicture && name && name[0]) a.queuePicture(name, width, height);
}
constexpr unsigned kLabelParams = 0x70, kParamsFlags = 0x1C;
constexpr unsigned kButtonText = 0x154;                 // a button's CSWGuiText
constexpr unsigned kFlags = 0x44, kVisible = 2;
// A button's border parameters (+0x80): the frame's DIMENSION at +0x00, its corner art at
// +0x54; the fill is inset by DIMENSION only where there is corner art (the controller
// patch's K1ButtonFillInset).
constexpr unsigned kButtonBorder = 0x80, kBorderCorner = 0x54;
using Box = KmrpRect;

// The middle of a button's caption letters on screen, top to bottom, or -1 when its font
// cannot be read: the letters' place in the line from the font's picture
// (K1CaptionInk.h), the lines where Draw puts them in the text's rectangle by the
// string's alignment (+0x46: 0x10 the middle, 0x20 the bottom, anything else the top).
// The controller patch places its badges by the same (ShowK1BadgeOverlay).
inline int LettersMiddle(void* button) {
    char* const text = static_cast<char*>(button) + kButtonText;
    void* const string = At<void*>(text, 0x14);
    double share = 0.0;
    int line = 0;
    if (!K1CaptionInk::Letters(string, &share, &line)) return -1;
    // Where the string itself is drawn from: its own top and height (+0x08, +0x10),
    // which KMRP's draw moves to put a centred caption's letters on its art
    // (CentreLetters, K1TextLayout.cpp).
    const Box block{0, At<int>(string, 0x08), 0, At<int>(string, 0x10)};
    const unsigned vertical = At<unsigned char>(string, 0x46) & 0x38u;
    const int lines = At<int>(string, 0x38) > 1 ? At<int>(string, 0x38) : 1;
    const int all = lines * line;
    int top = block.top;
    if (vertical == 0x10u) top = block.top + (block.height - all) / 2;
    else if (vertical == 0x20u) top = block.top + block.height - all;
    return static_cast<int>(top + (lines - 1) * line / 2.0 + share * line + 0.5);
}

struct Glyph {
    void* label = nullptr;    // the page's label that shows it
    void* button = nullptr;   // the button whose caption it stands beside
    char code = 0;            // 'a', 'b', 'x' or 'y'
    char family = 0;          // the art it wears now
    Box placedFor{};          // the button's rectangle it was placed for
    int caption = -1;         // the caption's width it was placed for
    int drawnTop = 0;         // and the top its string is drawn from (LettersMiddle)
    int shown = -1;
};

// Beside the caption's left, placed as the controller patch places Graphics Options' own
// badges (ShowK1BadgeOverlay), so the page's Y, X and B are that screen's, pixel for pixel
// (the maintainer, 2026-10-28: "the buttons are like a pixel or two off make it the same"):
// sized by the one rule from the button's whole rectangle (KmrpGlyphFitK1, K1GlyphSize.h;
// issue 131), a quarter of the fill area's height from the caption, at least an eighth inside
// the fill, on the middle of the caption's letters. From 2026-12-08 to 2026-12-09 sized from
// the fill area; before that a square picture 0.9375 of the fill over 0.86, or a copy of the
// controller's old badge fitting for Default and Close.
// Only what changed is written; without the controller patch nothing is shown.
inline void Update(Glyph& g, bool pad, char family, Resolve resolve) {
    if (!g.label || !g.button) return;
    const Api& api = Controller();
    bool show = pad && api.fitGlyph && (At<unsigned>(g.button, kFlags) & kVisible) != 0;
    if (show) {
        Box measured{};
        reinterpret_cast<void(__thiscall*)(void*, Box*)>(resolve(K1_TEXT_EXTENT))(static_cast<char*>(g.button) + kButtonText, &measured);
        const Box button = At<Box>(g.button, 4);
        void* const string = At<void*>(static_cast<char*>(g.button) + kButtonText, 0x14);
        const int drawnTop = string ? At<int>(string, 0x08) : 0;
        if (std::memcmp(&button, &g.placedFor, sizeof button) || measured.width != g.caption ||
                drawnTop != g.drawnTop || family != g.family) {
            const char* border = static_cast<const char*>(g.button) + kButtonBorder;
            const int inset = *reinterpret_cast<void* const*>(border + kBorderCorner) ? *reinterpret_cast<const int*>(border) : 0;
            const int element[4] = {button.left + inset, button.top + inset, button.width - 2 * inset, button.height - 2 * inset};
            const char name[2] = {static_cast<char>(g.code - 'a' + 'A'), '\0'};
            int glyph[4] = {};
            char drawn[17] = {};
            // Sized from the button's whole rectangle, not the fill inside its border: the
            // maintainer's rule is 80% of the button itself (2026-12-08); no wider than the
            // fill, and placed from the fill as before.
            const int sized[4] = {element[0], button.top, element[2], button.height};
            if (element[2] > 0 && element[3] > 0 && sized[3] > 0 && api.fitGlyph(name, sized, element[2], glyph, drawn)) {
                const Box text = At<Box>(static_cast<char*>(g.button) + kButtonText, 4);
                const int middle = text.width > 0 ? text.left + text.width / 2 : button.left + button.width / 2;
                const int fromFont = string ? K1CaptionInk::CaptionWidth(string) : 0;
                const int caption = fromFont > 0 ? fromFont : measured.width;
                const int gap = element[3] / 4, air = element[3] / 8;
                int x = middle - caption / 2 - gap - glyph[2];
                const int first = element[0], last = first + element[2];
                if (x + glyph[2] > last - air) x = last - air - glyph[2];
                if (x < first + air) x = first + air;
                const int letters = LettersMiddle(g.button);
                const Box at{x, letters >= 0 ? letters - glyph[3] / 2 : glyph[1], glyph[2], glyph[3]};
                reinterpret_cast<void(__thiscall*)(void*, const Box*)>((*reinterpret_cast<void***>(g.label))[1])(g.label, &at);
                reinterpret_cast<void(__thiscall*)(void*, const char*, int)>(resolve(K1_BORDER_SET_FILL_IMAGE))(
                    static_cast<char*>(g.label) + kLabelParams, drawn, 1);
                unsigned& fill = At<unsigned>(g.label, kLabelParams + kParamsFlags);
                fill = (fill & ~3u) | 2u;      // stretched over the label, which is its own size
                g.placedFor = button; g.caption = measured.width; g.drawnTop = drawnTop;
                g.family = family;
            } else {
                show = false;
            }
        }
    }
    if (int(show) != g.shown) {
        unsigned& flags = At<unsigned>(g.label, kFlags);
        flags = show ? (flags | kVisible) : (flags & ~kVisible);
        g.shown = show;
    }
}

}  // namespace KmrpOptionsPad
