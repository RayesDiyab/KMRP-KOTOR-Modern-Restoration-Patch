// One of KMRP's font atlases as a TPC, for a font name the player's Override has as a .tpc
// (issue 133, 2026-12-08).
//
// The game prefers a .tpc to a .tga wherever each is, and reads a font's TXI as a loose
// .txi first. So with a translation's dialogfont16x16.tpc in Override, KMRP's
// dialogfont16x16.tga in the run's fonts folder lost the picture while its .txi won the
// letter places: HD Font and Original Font drew KMRP's places on the translation's atlas,
// garbage on every screen (the Czech translation's 14 fonts, seen in game). The run's
// folders are searched before Override (K1RuntimeAssets.cpp, above OverrideHas), so the
// same atlas as a .tpc there wins against Override's .tpc as the .tga wins against a .tga.
//
// The TPC is the uncompressed kind the game reads and KMRP's derived pictures already
// write (macos/tools/kmrp-gameart.c, KmrpDeriveImage): a 128-byte header (data size 0 for
// uncompressed, alpha-test 0 as a TGA has none, width, height, encoding 4 for RGBA, one
// mip), the RGBA rows bottom up, then the TXI's text, as a TPC carries its own. No Windows
// and no game in here: the module feeds it the cached pair, a harness feeds it test pairs.
#pragma once
#include <cstddef>
#include <cstring>
#include <vector>

namespace KmrpFontTpc {

constexpr std::size_t kHeader = 128;

// `tpc` made from an uncompressed 32-bit TGA (rows either way up) and its TXI. False, and
// `tpc` left empty, for any other TGA.
inline bool FromTga(const std::vector<unsigned char>& tga, const std::vector<unsigned char>& txi,
                    std::vector<unsigned char>& tpc)
{
    tpc.clear();
    if (tga.size() < 18 || tga[1] != 0 || tga[2] != 2 || tga[16] != 32) return false;
    const int width = tga[12] | (tga[13] << 8), height = tga[14] | (tga[15] << 8);
    if (width < 1 || height < 1 || width > 0xFFFF || height > 0xFFFF) return false;
    const std::size_t start = 18 + static_cast<std::size_t>(tga[0]);
    const std::size_t row = static_cast<std::size_t>(width) * 4;
    const std::size_t pixels = row * static_cast<std::size_t>(height);
    if (tga.size() < start + pixels) return false;
    const bool topDown = (tga[17] & 0x20) != 0;
    tpc.assign(kHeader + pixels + txi.size(), 0);
    tpc[8] = static_cast<unsigned char>(width & 0xFF);
    tpc[9] = static_cast<unsigned char>(width >> 8);
    tpc[10] = static_cast<unsigned char>(height & 0xFF);
    tpc[11] = static_cast<unsigned char>(height >> 8);
    tpc[12] = 4;    // RGBA
    tpc[13] = 1;    // one mip
    for (int y = 0; y < height; ++y) {
        // The TPC's row y counts from the bottom, as a TGA's does unless it is top down.
        const int from = topDown ? height - 1 - y : y;
        const unsigned char* source = &tga[start + static_cast<std::size_t>(from) * row];
        unsigned char* target = &tpc[kHeader + static_cast<std::size_t>(y) * row];
        for (int x = 0; x < width; ++x, source += 4, target += 4) {
            target[0] = source[2];   // the TGA's pixels are BGRA
            target[1] = source[1];
            target[2] = source[0];
            target[3] = source[3];
        }
    }
    if (!txi.empty()) std::memcpy(&tpc[kHeader + pixels], txi.data(), txi.size());
    return true;
}

}  // namespace KmrpFontTpc
