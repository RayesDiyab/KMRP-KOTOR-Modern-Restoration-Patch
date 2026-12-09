// KMRP for macOS, the controller patch: every picture it shows drawn at the size it is shown
// (pictures.cpp; handoff item 191 C, Controller Live Adaptive Layout).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "../../tools/kmrp-glyphs.h"

namespace kmrp {
namespace pictures {

// Between Begin and End the folder is listed once, at End, for every picture written, and the
// fills that wait on that listing are set then (Windows' sweep, KmrpPictureBatchK1). Outside a
// batch each new picture is listed as it is written. Nested pairs are one batch.
void Begin();
void End();

// The picture a border's fill stands for: this patch's own name for it where the fill is a
// drawing of one of its pictures, else the fill itself (KmrpLogicalFillK1). For code that sets a
// picture by name and compares the border's fill with it each frame.
const char* Logical(const char* fill);

// `name` (16 characters at most) on the border whose parameters are `params`, unless the border
// shows that picture already: where it is one of this patch's pictures, its drawing at the size
// the border fills now (KmrpDrawnFillK1 and setFill). Set the border's control's size first.
void Set(void* params, const char* name);

// A drawing already made (`drawn`, from GlyphFit or GlyphPicture) on a border, now or once the
// batch's listing has made it known, unless the border shows it.
void SetDrawn(void* params, const char* drawn);

// The drawn name for `name` on `params` as Set would use it, drawn now if it is not, and listed
// at once, or `name` itself (KmrpDrawnFillK1, for code outside a batch that sets it itself).
const char* Drawn(const void* params, const char* name, char out[17]);

// A stamp (KmrpStampPictureK1): one control drawn several times a frame at other sizes, its
// rectangle set before each. The picture at the size the border at `paramsOffset` fills now, set
// at once and listed at once, batch or not; `name` itself where it is none of the pictures.
void Stamp(void* control, std::size_t paramsOffset, const char* name);

// Every frame, with the manager whose panels are up: each panel's own border and each control's
// borders that show one of the pictures get that picture drawn at the size they fill
// (K1SweepRuntimePictures). The in-game interface's own controls are in no panel's list:
// xbox_hud.cpp gives them to Control from the offsets it knows (handoff item 200).
void Sweep(void* manager);
void Control(void* control);

// The swoop race's prompt (KmrpDrawnPictureK1): `name` drawn at 128 x screenHeight / 480 (128 to
// 1024), its drawing's name in `out`. False where `name` is no picture or drawing fails.
bool Swoop(const char* name, int screenHeight, char out[17]);

// A glyph sized by the one rule (K1GlyphSize.h; handoff item 186) and drawn at that size
// (KmrpGlyphFitShareK1): `picture` a glyph's own name in the family in use ("A", "LT") or one of
// this patch's pictures of one glyph (kmr?cnfa, kmr?rm<code>); `element` left, top, width,
// height; `maxWidth` above 0 holds the glyph to that width; `tenths` its share of the height.
// `rect` becomes the glyph's box and `out` the drawing. 0 where it cannot be drawn.
int GlyphFit(const char* picture, const int* element, int maxWidth, int tenths, int* rect, char* out);

// A glyph by its own name in the family in use, `rect`'s height tall, as wide as its
// proportions make it, centred on `rect` (KmrpGlyphPictureK1).
int GlyphPicture(const char* glyphName, int* rect, char* out);

// A glyph's outlines by its full name ("p/A"), or null.
const KmrpGlyph* Glyph(const char* name);

// The glyph `name` (its full name) drawn at width x height, its drawing's name in `out`.
bool GlyphTexture(const char* name, const KmrpGlyph& glyph, int width, int height, char out[17]);

// A picture drawn by other code of this patch (RGBA, top row first), written once a session and
// listed at once (KmrpWriteDrawnPictureK1). True when the game can load it.
bool Write(const char* name, const std::vector<std::uint8_t>& sheet, int width, int height);

// How far inside a control one of its borders draws its fill: the area a picture is drawn for
// (prompts.cpp's FillInset; handoff item 174).
int FillInset(void* control, std::size_t paramsOffset);

// The Controller Layout's pictures, drawn on a thread of their own before the screen is opened:
// the panel's own border and its controls, as a copy of the screen holds them (layout.cpp's
// probe), queued in every family, the one in use first. True when the panel's own border shows
// one of the pictures.
bool QueuePanel(void* panel);
void QueueControl(void* control);
// What the thread has finished, listed for the game. Every frame.
void Collect();
// True once a whole frame has gone by in which no picture was drawn on the game thread.
bool Settled();

void Status();

}  // namespace pictures
}  // namespace kmrp
