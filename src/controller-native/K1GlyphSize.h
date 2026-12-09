#pragma once
// The one rule for a controller glyph's size on screen (issue 131; the maintainer, 2026-12-07
// and 2026-12-08). A glyph is 80% as tall as the element it belongs to, 10% of that height
// clear above it and 10% below, on the element's middle line; its width comes from its own
// proportions and never changes apart from its height. The element is what the glyph belongs
// to as it is laid out now: a button's whole rectangle (not the fill inside its border; the
// maintainer, 2026-12-08), whatever lines its caption has, the glyph on the middle of the
// caption's letters (the maintainer, 2026-12-09; one line's height before), or ONE line of
// text for a conversation reply (one that wraps to three lines gives its glyph one line's
// height, its last). Never the screen's resolution, a
// pixel size or a table per resolution. The audit that found about fifty rules before this
// one: docs/controller-glyph-sizing-audit.md; the rule as built:
// docs/controller-glyph-sizing.md.
//
// Every glyph the controller patch shows is sized here (KmrpGlyphFitK1 in K1XboxControls.cpp
// draws the glyph at the box this gives), and KMRP's own option pages ask the same function.
#include <cstdlib>
#include "K1Rect.h"

namespace KmrpGlyphSize {

// The glyph's share of its element's height, in tenths: 8, so 1 tenth clear above and 1 below.
constexpr int kTenths = 8;

// The one exception: the A after a conversation reply is as tall as the reply's last line,
// 10 tenths (the maintainer, 2026-12-08, after seeing it at 80%: "in dialog, can you make the
// glyph size 100%, not 80%?"). Its element is still one line of text, and it is still on that
// line's letters' middle.
constexpr int kDialogueTenths = 10;

// The glyph's height for an element `element` pixels tall: `tenths` of it (80% unless
// said), rounded, at least 1.
inline int Height(int element, int tenths = kTenths)
{
    const int h = static_cast<int>((static_cast<long long>(element) * tenths + 5) / 10);
    return h < 1 ? 1 : h;
}

// The glyph's box for an element at `top`, `height` pixels tall, the glyph's own proportions
// `glyphWidth` by `glyphHeight` (any units): 80% of the height, as wide as its proportions make
// it, its middle on the element's middle line. Where `maxWidth` is above 0 and the glyph would
// be wider, it is that wide and its height follows, so the two never change apart. `left` is
// the box's left edge as given; the caller places the glyph across. `tenths` is the share
// of the height, kTenths but for the conversation's A (kDialogueTenths).
inline KmrpRect Fit(int left, int top, int height, long long glyphWidth, long long glyphHeight, int maxWidth = 0,
                    int tenths = kTenths)
{
    KmrpRect box{left, top, 0, 0};
    if (height <= 0 || glyphWidth <= 0 || glyphHeight <= 0 || tenths <= 0) {
        return box;
    }
    long long h = Height(height, tenths);
    long long w = (h * glyphWidth + glyphHeight / 2) / glyphHeight;
    if (maxWidth > 0 && w > maxWidth) {
        w = maxWidth;
        h = (w * glyphHeight + glyphWidth / 2) / glyphWidth;
    }
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    box.width = static_cast<int>(w);
    box.height = static_cast<int>(h);
    // On the middle line: the same space above and below, the odd pixel below.
    box.top = top + static_cast<int>((height - h) / 2);
    return box;
}

// The patch's square pictures of one glyph (the cues, the HUD's pictures: SQUARE_GLYPH_FILL in
// tools/build_controller_prompt_textures.py) show the glyph's longer side on 86 hundredths of
// the square. A label that shows one of them is the side this gives, so that its glyph is 80%
// of an element `element` tall (exactly, for a glyph as tall as it is wide or taller; a wider
// one, LB or Start, comes out shorter). Where the glyph is drawn on its own box instead
// (KmrpGlyphFitK1) there is no such rim.
constexpr int kSquarePictureFill = 86;      // hundredths of the square
inline int SquarePictureSide(int element)
{
    return (Height(element) * 100 + kSquarePictureFill / 2) / kSquarePictureFill;
}

}   // namespace KmrpGlyphSize
