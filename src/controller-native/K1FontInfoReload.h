#pragma once

// A font's TXI read again without freeing the glyph data every font still reads
// (docs/crash-audit-2026-12.md, C-07). Used by both places KMRP reloads font metrics:
// ReloadFontMetrics (K1RuntimeResolution.cpp, after a change of resolution) and
// ReloadFonts (K1TextOptions.cpp, after a change of text size or font).
//
// The engine's TXI load, 0x00422AF0 (texture, name), parses into the CAurFontInfo at
// texture+0x38 in place, the object every CAurFont of that name points at. Which path it
// takes depends on the texture's TXI-loaded flag, texture+0xE6 (texture_is_txi_loaded,
// vtable +0x34; CAurTextureBasic::Init, 0x00422AF0, read from the game's code on
// 2026-12-06). Every load sets that flag
// at its end (vtable +0xA4, also when no .txi was found). The texture's reset clears it
// (0x004206BB), and so does FreeImage (0x0041F570), but only when it frees a picture
// (0x0041F632): the game frees every picture once it is uploaded (0x004216A0 ends in
// it), so a texture that has been drawn has the flag clear until a TXI load without a
// picture after it, as KMRP's own on a change of Text Size, sets it again.
//
// - Flag clear (a texture just reset, as ReloadFonts does on a change of font; a texture
//   whose picture was uploaded since its last load; and every texture after a change of
//   resolution, since ReloadFontMetrics clears the flag first): it looks the TXI up
//   through the resource manager, a loose .txi first, else the TPC's own (0x0044C740,
//   0x0070C920), and reads it. With +0x38 null it makes an object first; with no TXI found it
//   destroys the object (0x00420610), frees it (0x006FA390) and sets +0x38 to 0; with a
//   .txi that gave no upper-left coordinates it does the same (0x00422C19). The next text
//   drawn would then read freed glyph arrays. Parsing in place has a second fault: each
//   coordinate list is resized by 0x00421310, which copies the list's old count of
//   entries into a buffer of the new count, so a TXI with fewer glyphs than the last one
//   writes past the buffer (the heap corruption seen in game 2026-12-06, freeing the old
//   array at 0x0042138E under 0x00422BFB).
// - Flag set (every later load with the picture left as it was, as on a change of Text
//   Size alone): it parses the copy of the TXI the texture kept at that load, line by line,
//   into +0x38 as it is. It never makes an object there, so with +0x38 null it crashes in
//   the first field (ParseField on a null this, 0x0042223A; seen in game 2026-12-06 on a
//   Text Size step with Original Font). It cannot read coordinates either: the list
//   reader (0x00421FF0) takes the following lines from the resource stack
//   (0x0044BFA0), which holds no TXI on this path, so a list comes back at its count with
//   only the entries the resize copied, and none at all in a new object (every letter at
//   zero size, all text gone; also seen 2026-12-06). All this path can change is the
//   five measures, put back to the stored TXI's, and KMRP's hook at the load's common
//   return (KmrpFontMetricsLoadedK1, 0x00422CC1) then scales them to the text size in use.
//
// So a texture with the flag set is not loaded at all: rescale(texture) runs that same
// hook, which scales the measures from what they are now to the size in use, the result
// the load would have reached, and the glyph coordinates stay as they are. A texture
// with the flag clear is given a fresh, zeroed object of the engine's heap, as the
// texture's constructor makes it (0x00423150), while the fonts' own object is kept
// aside. When the load leaves that object with glyphs, its contents are swapped into
// the fonts' object, which every font then reads, and the fresh object, now holding the
// old arrays, is destroyed and freed as the engine does it. When the load freed it, or
// left it without glyphs, the fonts' object is left as it was, so text keeps the metrics
// it had, never a freed read. CAurFontInfo is 0x30 bytes with no vtable: floats, then
// the upper-left list {data, size, capacity} at +0x18 and the lower-right list at +0x24.
//
// The engine's routines are passed in, so the text options harness can stand in for
// them (testing/regression/text_options_harness.cpp).

#include <cstddef>
#include <cstring>

namespace KmrpFontInfo {

constexpr std::size_t kSlot = 0x38;   // texture+0x38: the CAurFontInfo
constexpr std::size_t kLoaded = 0xE6; // texture+0xE6: the TXI-loaded flag
constexpr std::size_t kSize = 0x30;   // sizeof(CAurFontInfo)
constexpr std::size_t kGlyphs = 0x1C; // CAurFontInfo+0x1C: upper-left coordinate count

// The texture must have font info at +0x38. rescale(texture) is KmrpFontMetricsLoadedK1;
// allocate(size) is the engine's operator new (0x006FA7E6), so the engine can free what
// it is given; load(texture) runs the engine's TXI load; destroy(info) is ~CAurFontInfo
// (0x00420610) and release(info) the engine's operator delete (0x006FA390). True when the
// fonts' object now holds the new TXI or was rescaled, false when it was left as it was.
template <class Rescale, class Allocate, class Load, class Destroy, class Release>
bool Reload(void* texture, Rescale rescale, Allocate allocate, Load load, Destroy destroy,
            Release release)
{
    char* const bytes = static_cast<char*>(texture);
    void** const slot = reinterpret_cast<void**>(bytes + kSlot);
    void* const fonts = *slot;
    if (!fonts) return false;
    if (bytes[kLoaded]) {
        rescale(texture);
        return true;
    }
    void* const given = allocate(kSize);
    if (!given) return false;
    std::memset(given, 0, kSize);
    *slot = given;
    load(texture);
    void* const fresh = *slot;   // given, or null where the load freed it
    *slot = fonts;
    if (!fresh) return false;
    if (*reinterpret_cast<const int*>(static_cast<const char*>(fresh) + kGlyphs) <= 0) {
        destroy(fresh);
        release(fresh);
        return false;
    }
    unsigned char held[kSize];
    std::memcpy(held, fonts, kSize);
    std::memcpy(fonts, fresh, kSize);
    std::memcpy(fresh, held, kSize);
    destroy(fresh);
    release(fresh);
    return true;
}

}  // namespace KmrpFontInfo
