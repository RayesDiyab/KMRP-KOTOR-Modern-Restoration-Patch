#pragma once
// One font's atlas with only the cells its TXI uses, packed into a smaller square one: no
// Windows code, so the Mac's fonts.cpp can take it as it is (2026-12-06).
//
// Why. Since issue 122 one HD Font atlas holds the letters of every code page KOTOR's
// editions use, and each code page has its own TXI pointing its 256 places at them
// (tools/build_hd_original_atlases.py). Seven atlases grew from 1024 to 2048 a side for
// that. A game uses one code page, and the atlas is fitted to the drawn size by scaling it
// whole (FitAtlas, K1RuntimeAssets.cpp), so the fitted copy of a grown atlas was four times
// the pixels it had been, most of them letters the game never draws: about 84 MB more for
// the seven at 100% text on a 2160-line screen. Packed here first, a code page's atlas is
// the size it needs: at the bake size 110 to 115 MB for the 17 atlases, by code page, where
// they were 320 MB, and KMRP 1.6.0's (Windows-1252 alone) 236 MB (measured 2026-12-06,
// testing/regression/Test-AtlasCompact.py).
//
// Why a square. The engine takes texturewidth for both sides of the atlas: a glyph's width
// is its u span x texturewidth x 100 (Draw, 0x0045ABDC; the line breaker, 0x0045A2F0, the
// same), and Draw steps from one line to the next by the line's first character's v span
// plus spacingB, times texturewidth (0x0045AA53 to 0x0045AABE, and 0x0045B166 to
// 0x0045B1AB), never by the atlas's height. spacingB is 0 in every TXI KMRP ships, the
// only fonts this is used on; one that had it would get its spacing scaled too. A packed atlas half as wide as it was tall, with
// texturewidth halved to keep the widths, halved the lines' spacing: the Options list's rows
// lay over each other (seen in game, 2026-12-06). So the packed atlas is a square, `packed`
// pixels a side; every span is the old one times side / packed, and the caller makes
// texturewidth the fitted atlas's width over 100 times packed / side, which keeps both
// products. texturewidth is then not the atlas's own width over 100, which the engine
// allows (reverse-engineering/font-atlases.md, format fact 2).
//
// What stays. Every cell's pixels, copied as they are. Every glyph's width and every line
// step as the game reckons them, to within float rounding (see the corners below): at most
// 0.0002 px, so a truncated width can differ only where the old one was a whole-pixel tie.
//
// The cells are laid out as the atlas builder lays its rows: from the top left, in the
// order they stood (top, then left), the builder's 4-pixel gap between cells and between
// rows, in the least square, a multiple of 4 a side, that holds them. Where nothing smaller
// holds them, or the atlas or TXI is not as the builder writes them, nothing is changed.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace KmrpAtlasCompact {

constexpr int kGap = 4;          // tools/build_hd_original_atlases.py, added_cells: the gap it measures
constexpr int kSquareStep = 4;  // the packed square's side is a multiple of this

// A decimal of the TXI ("0.017578") in millionths. False for anything else.
inline bool Millionths(const std::string& text, long long& out)
{
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || !std::isfinite(value) || value < -1.0 || value > 2.0) return false;
    out = std::llround(value * 1000000.0);
    return true;
}

// `txi` and `tga` (an uncompressed 32-bit TGA) made smaller as above. `packed` is the new
// square's side, the old side where nothing changed. False only where the files cannot be
// read as an atlas and its TXI; they are then unchanged too.
inline bool Compact(std::vector<unsigned char>& txi, std::vector<unsigned char>& tga, int& packed)
{
    packed = 0;
    if (tga.size() < 18 || tga[1] != 0 || tga[2] != 2 || tga[16] != 32) return false;
    const std::size_t offset = 18 + tga[0];
    const int side = tga[12] | (tga[13] << 8), sideDown = tga[14] | (tga[15] << 8);
    if (side <= 0 || side != sideDown ||
        tga.size() < offset + static_cast<unsigned long long>(side) * side * 4) return false;
    const bool topDown = (tga[17] & 0x20) != 0;
    packed = side;

    // The TXI's lines, and its two lists of corners.
    std::vector<std::string> lines;
    {
        std::string line;
        for (const unsigned char c : txi) {
            if (c == '\n') { lines.push_back(line); line.clear(); }
            else if (c != '\r') line.push_back(static_cast<char>(c));
        }
        if (!line.empty()) lines.push_back(line);
    }
    const auto listAt = [&](const char* key, std::size_t& at, int& count) {
        const std::size_t length = std::strlen(key);
        for (at = 0; at < lines.size(); ++at)
            if (lines[at].compare(0, length, key) == 0 &&
                (lines[at].size() == length || lines[at][length] == ' ' || lines[at][length] == '\t')) {
                count = std::atoi(lines[at].c_str() + length);
                return count > 0 && count <= 256 && at + count < lines.size();
            }
        return false;
    };
    std::size_t upperAt = 0, lowerAt = 0;
    int count = 0, lowerCount = 0;
    if (!listAt("upperleftcoords", upperAt, count) || !listAt("lowerrightcoords", lowerAt, lowerCount) ||
        lowerCount != count) return false;

    struct Corner { long long u, v; std::string uText, vText, rest; };
    const auto corner = [&](const std::string& line, Corner& c) {
        const std::size_t a = line.find_first_not_of(" \t");
        if (a == std::string::npos) return false;
        const std::size_t b = line.find_first_of(" \t", a);
        if (b == std::string::npos) return false;
        const std::size_t c0 = line.find_first_not_of(" \t", b);
        if (c0 == std::string::npos) return false;
        const std::size_t d = line.find_first_of(" \t", c0);
        c.rest = d == std::string::npos ? std::string() : line.substr(d);
        c.uText = line.substr(a, b - a);
        c.vText = line.substr(c0, d == std::string::npos ? std::string::npos : d - c0);
        return Millionths(line.substr(a, b - a), c.u) &&
               Millionths(line.substr(c0, d == std::string::npos ? std::string::npos : d - c0), c.v);
    };
    std::vector<Corner> upper(count), lower(count);
    // Each place's cell in pixels, top down: left, top, right, bottom.
    using Box = std::pair<std::pair<int, int>, std::pair<int, int>>;
    std::vector<Box> boxes(count);
    for (int i = 0; i < count; ++i) {
        if (!corner(lines[upperAt + 1 + i], upper[i]) || !corner(lines[lowerAt + 1 + i], lower[i])) return false;
        const int x0 = static_cast<int>(std::llround(upper[i].u * static_cast<double>(side) / 1000000.0));
        const int x1 = static_cast<int>(std::llround(lower[i].u * static_cast<double>(side) / 1000000.0));
        const int y0 = static_cast<int>(std::llround((1000000 - upper[i].v) * static_cast<double>(side) / 1000000.0));
        const int y1 = static_cast<int>(std::llround((1000000 - lower[i].v) * static_cast<double>(side) / 1000000.0));
        if (x0 < 0 || y0 < 0 || x1 > side || y1 > side || x1 < x0 || y1 < y0) return false;
        boxes[i] = {{y0, x0}, {y1, x1}};
    }

    // The cells, each once (places that share a cell, the blank one above all, share it
    // still), in the order they stood.
    std::map<Box, int> cellOf;
    for (const Box& b : boxes)
        if (b.second.first > b.first.first && b.second.second > b.first.second) cellOf.emplace(b, 0);
    std::vector<Box> cells;
    for (auto& entry : cellOf) {
        entry.second = static_cast<int>(cells.size());
        cells.push_back(entry.first);
    }

    // The layout: a square `size` pixels a side, a multiple of 4, the least that holds the
    // cells laid from the top left in the order they stood (top, then left), with the
    // builder's 4-pixel gap between cells and between rows.
    std::vector<std::pair<int, int>> at, trial;
    int size = side;
    for (int width = side - kSquareStep; width >= kGap; width -= kSquareStep) {
        int x = 0, y = 0, row = 0, needed = 0;
        trial.assign(cells.size(), {0, 0});
        for (std::size_t c = 0; c < cells.size() && needed >= 0; ++c) {
            const int w = cells[c].second.second - cells[c].first.second;
            const int h = cells[c].second.first - cells[c].first.first;
            if (w > width) { needed = -1; break; }
            if (x + w > width) { x = 0; y += row + kGap; row = 0; }
            trial[c] = {x, y};
            x += w + kGap;
            row = (std::max)(row, h);
            needed = y + row;
        }
        if (needed < 0 || needed > width) break;   // narrower still needs taller still
        size = width;
        at = trial;
    }
    if (size == side) return true;

    // The corners: each cell's new top left, its spans the old ones times side / size, and
    // texturewidth (the caller's) times size / side, so that both products the engine takes
    // stay: a glyph's width, u span x texturewidth (Draw, 0x0045ABDC), and the step from one
    // line to the next, v span x texturewidth (Draw, 0x0045AA53 to 0x0045AABE; with
    // spacingB 0, as in every font this is used on). The engine reads each coordinate into a float (sscanf "%f", 0x00463570),
    // so the corners are chosen as floats: of the floats within two steps of the cell's
    // edge and, for each, within two steps of that plus the scaled span, the pair whose
    // difference is the least at or above the old difference times side / size, written
    // with nine decimals (six, the builder's, would move a product by up to a thousandth of
    // a pixel). At or above: a width that was a whole pixel exactly (24.000000) came out a
    // float step under it (23.999994) when the nearest was taken, and was truncated a pixel
    // narrower (measured in game, 2026-12-06).
    const auto single = [](const std::string& text) { return std::strtof(text.c_str(), nullptr); };
    const auto written = [](float value) {
        char out[32];
        std::snprintf(out, sizeof out, "%.9f", static_cast<double>(value));
        return std::string(out);
    };
    const double ratio = static_cast<double>(side) / size;
    // `edge` is where the span starts; `from` and `to` the old corners' text, start and end.
    const auto nearest = [&](double edge, const std::string& from, const std::string& to, std::string& first,
                             std::string& last) {
        const double wanted = (static_cast<double>(single(to)) - single(from)) * ratio;
        double miss = -1.0;
        // Within the atlas: the bottom row's edge, 1 - top - span, can come out a hair below
        // 0, and a cell at the right or top edge can end a hair past 1 (the builder's six
        // decimals made some spans up to half a millionth wider than their cells), so it is
        // started that much sooner: well under a texel.
        float a = static_cast<float>((std::max)(0.0, (std::min)(edge, 1.0 - wanted)));
        for (int i = 0; i < 2; ++i) a = std::nextafter(a, -1.0f);
        for (int i = 0; i < 5; ++i, a = std::nextafter(a, 2.0f)) {
            const std::string aText = written(a);
            if (aText[0] == '-') continue;     // below 0, or -0
            const double aRead = single(aText);
            float b = static_cast<float>(aRead + wanted);
            for (int j = 0; j < 2; ++j) b = std::nextafter(b, -1.0f);
            for (int j = 0; j < 5; ++j, b = std::nextafter(b, 2.0f)) {
                if (b > 1.0f || b < 0.0f) continue;
                const std::string bText = written(b);
                // Never short of it where a pair reaches it: a product that was a whole
                // pixel stays one (texturewidth is rounded up too, in CachedFont).
                const double over = static_cast<double>(single(bText)) - aRead - wanted;
                const double off = over >= 0.0 ? over : 1.0 - over;
                if (miss < 0.0 || off < miss) { miss = off; first = aText; last = bText; }
            }
        }
    };
    for (int i = 0; i < count; ++i) {
        const auto found = cellOf.find(boxes[i]);
        if (found == cellOf.end()) continue;
        const auto& place = at[found->second];
        std::string u0, u1, vTop, vBottom;
        nearest(static_cast<double>(place.first) / size, upper[i].uText, lower[i].uText, u0, u1);
        // v runs up the atlas: the lower right's v is the smaller, so the span is laid from it.
        const double top = 1.0 - static_cast<double>(place.second) / size;
        const double cell = (upper[i].v - lower[i].v) / 1000000.0 * ratio;
        nearest(top - cell, lower[i].vText, upper[i].vText, vBottom, vTop);
        lines[upperAt + 1 + i] = u0 + ' ' + vTop + upper[i].rest;
        lines[lowerAt + 1 + i] = u1 + ' ' + vBottom + lower[i].rest;
    }

    // The new atlas: the old one's background (its top left texel, the blank cell of place
    // 0), each cell's pixels copied to its place. Rows in the file's own order.
    const int width = size, height = size;
    const auto row = [&](int y, int size) { return topDown ? y : size - 1 - y; };
    std::vector<unsigned char> out(tga.begin(), tga.begin() + offset);
    out[12] = static_cast<unsigned char>(width & 0xFF); out[13] = static_cast<unsigned char>(width >> 8);
    out[14] = static_cast<unsigned char>(height & 0xFF); out[15] = static_cast<unsigned char>(height >> 8);
    const unsigned char* const background = &tga[offset + static_cast<std::size_t>(row(0, side)) * side * 4];
    out.resize(offset + static_cast<std::size_t>(width) * height * 4);
    for (std::size_t p = 0; p < static_cast<std::size_t>(width) * height; ++p)
        std::memcpy(&out[offset + p * 4], background, 4);
    for (std::size_t c = 0; c < cells.size(); ++c) {
        const int x0 = cells[c].first.second, y0 = cells[c].first.first;
        const int w = cells[c].second.second - x0, h = cells[c].second.first - y0;
        const auto& place = at[c];
        for (int y = 0; y < h; ++y)
            std::memcpy(&out[offset + (static_cast<std::size_t>(row(place.second + y, height)) * width + place.first) * 4],
                        &tga[offset + (static_cast<std::size_t>(row(y0 + y, side)) * side + x0) * 4],
                        static_cast<std::size_t>(w) * 4);
    }
    std::string text;
    for (const std::string& line : lines) text += line + '\n';
    txi.assign(text.begin(), text.end());
    tga.swap(out);
    packed = size;
    return true;
}

}  // namespace KmrpAtlasCompact
