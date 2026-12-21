#pragma once
// One font's atlas made again at the size it is drawn, every glyph on whole pixels: no
// Windows code, so the Mac's fonts.cpp can take it as it is (2026-12-08).
//
// Why. KMRP's HD fonts are baked at six times the original fonts' size and made smaller for
// the size text is drawn at. Until this day the whole atlas was scaled (FitAtlas), after
// 2026-12-06 once its cells had been packed closer (K1AtlasCompact.h, now gone). Scaling a
// whole atlas by a factor such as 1/6 puts the cells' edges between texels: the builder's
// rows are 100 px apart (96 px cells, a 4 px gap), so at 800x600 they began 16.667 texels
// apart, each row a third of a texel off the last, and a glyph's width came out as a
// fraction (8.408 px for fnt_d16x16b's a). Original Font, the game's own atlas with only
// its TXI scaled, had fractional widths too. Two faults followed (the maintainer, from an
// 800x600 capture, 2026-12-08; the second seen in Original Font as well):
//
//   * Letters off their line and unevenly spaced. Each glyph is drawn from its own corner of
//     the atlas; corners a different fraction of a texel off land a pixel higher or lower,
//     left or right. Measured: e one pixel below n, their rows 66.667 and 83.333 texels down.
//     KMRP 1.6.0 had all lower-case letters in one row of the atlas, so they shared one
//     fraction; the packing of 2026-12-06 spread them over several.
//   * Lines cut off at their box's right edge. The engine's line breaker (0x0045A2F0) adds
//     each glyph's width truncated to a whole pixel, trunc((u span x texturewidth + spacingR)
//     x scale x 100 + 0.25) (0x0045A552 to 0x0045A56D); Draw (0x0045A850) advances by the
//     whole fraction. With fractional widths the breaker filled a line the draw made wider:
//     694, 700 and 712 px in a 688 px reply row at 800x600, cut at the row's edge.
//     KMRP 1.5 had baked every size on whole pixels, so neither showed then.
//
// What it does. Each cell the TXI uses is resampled by itself to `scale` times its size,
// its width rounded to the nearest whole texel and its height up to one, the glyph centred
// across the width's rounding (at most half a texel either side) and its top kept. Ink is
// never cut: where a cell is tight to its letter (fnt_galahad14) the ink is moved inside
// the rounded width, or narrowed to it when wider. The cells are laid in a square a power
// of two a side, 2 texels apart; every corner is a whole texel over that power of two,
// which a float holds exactly; texturewidth is the square's side over 100, a millionth
// over, so a product u span x texturewidth x 100 is never a float step under its whole
// number. So every glyph's width is a whole number of pixels, which the breaker's
// truncation keeps, and every glyph's corner is a whole texel, drawn from a whole pixel.
// The cost: a power-of-two square holds more texels than the packed, fitted square it
// replaces, 2.35 times by the median, 0.72 to 4.75 times, over 148 pairs of one font at
// one size in the test game's cache (Windows-1251): dialogfont10x10's 149 px side at a
// tenth of the bake size became 256, dialogfont32x32's 642 px at 0.47 became 1024.
//
// Why a square: the engine takes texturewidth for both sides of the atlas: a glyph's width
// is its u span x texturewidth x 100 (Draw, 0x0045ABDC; the breaker the same), and Draw
// steps from one line to the next by the line's first character's v span plus spacingB,
// times texturewidth (0x0045AA53 to 0x0045AABE, 0x0045B166 to 0x0045B1AB), never by the
// atlas's height (seen in game 2026-12-06: an oblong atlas halved the line spacing).
//
// What moves. A glyph's width by at most half a pixel from its fraction, the line step
// (a cell's height, rounded up so no glyph's foot is cut) by less than a pixel, spacingR
// to its nearest whole pixel. The
// glyphs' shapes are the same resampling as before when shrinking (each new texel the area
// average of the old ones it covers), each from its own cell, and the same when growing
// (Original Font, which the card drew enlarged until this day).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace KmrpAtlasAtSize {

constexpr int kGap = 2;            // texels between cells, and between rows
constexpr int kLargestSide = 4096; // 64 MB of 32-bit texels; the 32-bit game's limit here

// A font's height at a text size, its `target` at the default size times `scale`, put on a whole
// pixel as drawn (issue 141, 2026-12-10). Build makes every cell a whole number of texels high,
// rounded up, and Draw maps a glyph's whole cell onto a quad `fontheight` high (the Mac's
// 0x1001bcb04, its quad's top and foot local_34 and local_34 + fontheight x 100 / the screen's
// height). With `fontheight` a fraction the two disagree: Subtitles at 60% made fnt_d16x16b
// 19 x 1.2 = 22.8 px high in 23-texel cells, and the texture's 23 rows squeezed into 22.8 lost
// one, the foot of every letter standing on the line (o, c, e, d) while a descender's tail, g's,
// went on below it; 55% (20.9 in 21) lost it less often, 50% and 100% (19 and 38) never. A whole
// size makes cell and quad the same, one texel to one pixel. The text moves by at most half a
// pixel from its fraction. `drawnPerSized`: the screen's pixels for one of the TXI's (the credits'
// fonts, which the game draws at their TXI's size times its height / 480), else 1.
// Build's ceil allows 1e-6 of the height for float rounding (issue 147).
inline float SizedOnWholePixels(float target, float scale, float drawnPerSized = 1.0f)
{
    const double perSized = drawnPerSized > 0.0f ? drawnPerSized : 1.0;
    const double drawn = static_cast<double>(target) * scale * perSized * 100.0;
    if (!(drawn > 0.0) || !(drawn < 1.0e6)) return target * scale;
    const double whole = (std::max)(1.0, std::round(drawn));
    return static_cast<float>(whole / 100.0 / perSized);
}

// One axis's weights for output texel `o` of a cell `inLength` source texels long, drawn
// `scale` times its size, `offset` texels into its new length. Source texels outside the
// cell are index -1 (the background).
struct Taps { int index[80]; double weight[80]; int count = 0; };
inline void AxisTaps(int o, int inLength, double scale, double offset, Taps& t)
{
    t.count = 0;
    const auto add = [&](int i, double w) {
        if (t.count >= 80 || !(w > 0.0)) return;
        t.index[t.count] = i >= 0 && i < inLength ? i : -1;
        t.weight[t.count] = w;
        ++t.count;
    };
    // Each new texel the average of the old ones it covers, shrinking or growing. Grown
    // (Original Font, the game's letters at 1.68 times at 1440 lines), a new texel covers
    // part of one old texel or parts of two, so the letters stay as sharp as the game drew
    // them and keep their ink exactly. Linear blending was tried first (2026-12-08): seen at
    // 3440x1440 it blurred the letters, where the game's own drawing of the enlarged atlas
    // was sharp, and lost up to 12% of the ink of a letter touching its cell's side.
    const double start = (o - offset) / scale, end = (o + 1 - offset) / scale;
    for (int i = static_cast<int>(std::floor(start)); i < static_cast<int>(std::ceil(end)); ++i)
        add(i, ((std::min)(end, i + 1.0) - (std::max)(start, static_cast<double>(i))) * scale);
}

// The cells' new side lengths, and where each goes in a square `side` a side, laid from
// the top left in the order they stood. False where they do not fit.
inline bool Lay(const std::vector<std::pair<int, int>>& sizes, int side, std::vector<std::pair<int, int>>& at)
{
    at.assign(sizes.size(), {0, 0});
    int x = 0, y = 0, row = 0;
    for (std::size_t c = 0; c < sizes.size(); ++c) {
        const int w = sizes[c].first, h = sizes[c].second;
        if (w > side) return false;
        if (x + w > side) { x = 0; y += row + kGap; row = 0; }
        at[c] = {x, y};
        x += w + kGap;
        row = (std::max)(row, h);
        if (y + row > side) return false;
    }
    return true;
}

// `txi` (already at the size in use: FontTxiAtHeight) and `tga` (an uncompressed 32-bit
// TGA) made again as above. `scale` is texels per source texel (drawn size over the
// atlas's own); `metric` the TXI's pixels per texel (1 but for a font the game scales
// again itself, the credits'). `side` is the new square's. False, the files unchanged,
// where they cannot be read as an atlas and its TXI or the result would be too large.
inline bool Build(std::vector<unsigned char>& txi, std::vector<unsigned char>& tga, double scale, double metric, int& side)
{
    side = 0;
    // A texel shrunk from more than 78 (AxisTaps' 80 taps) is not a size any font is drawn at.
    if (!(scale > 1.0 / 78.0) || !(metric > 0.0) || tga.size() < 18 || tga[1] != 0 || tga[2] != 2 || tga[16] != 32) return false;
    const std::size_t offset = 18 + tga[0];
    const int width = tga[12] | (tga[13] << 8), height = tga[14] | (tga[15] << 8);
    if (width <= 0 || height <= 0 ||
        tga.size() < offset + static_cast<unsigned long long>(width) * height * 4) return false;
    const bool topDown = (tga[17] & 0x20) != 0;
    const auto rowOf = [](int y, int rows, bool down) { return down ? y : rows - 1 - y; };

    // The TXI's lines, blank ones left out (fnt_galahad14's has one after every line, and a
    // list's corners are the next `count` lines that hold something), and its two lists of
    // corners.
    std::vector<std::string> lines;
    {
        std::string line;
        const auto keep = [&]() {
            if (line.find_first_not_of(" \t") != std::string::npos) lines.push_back(line);
            line.clear();
        };
        for (const unsigned char c : txi) {
            if (c == '\n') keep();
            else if (c != '\r') line.push_back(static_cast<char>(c));
        }
        keep();
    }
    const auto keyIs = [&](std::size_t at, const char* key) {
        const std::size_t length = std::strlen(key);
        return lines[at].compare(0, length, key) == 0 &&
               (lines[at].size() == length || lines[at][length] == ' ' || lines[at][length] == '\t');
    };
    const auto listAt = [&](const char* key, std::size_t& at, int& count) {
        for (at = 0; at < lines.size(); ++at)
            if (keyIs(at, key)) {
                count = std::atoi(lines[at].c_str() + std::strlen(key));
                return count > 0 && count <= 256 && at + count < lines.size();
            }
        return false;
    };
    std::size_t upperAt = 0, lowerAt = 0;
    int count = 0, lowerCount = 0;
    if (!listAt("upperleftcoords", upperAt, count) || !listAt("lowerrightcoords", lowerAt, lowerCount) ||
        lowerCount != count) return false;

    // A corner line: two numbers, then whatever follows them (the third, 0), kept.
    struct Corner { double u, v; std::string rest; };
    const auto corner = [](const std::string& line, Corner& c) {
        const char* text = line.c_str();
        char* end = nullptr;
        c.u = std::strtod(text, &end);
        if (end == text) return false;
        const char* next = end;
        c.v = std::strtod(next, &end);
        if (end == next || !std::isfinite(c.u) || !std::isfinite(c.v)) return false;
        c.rest = std::string(end);
        return true;
    };
    // Each place's cell in source texels, top down: (top, left), (bottom, right).
    using Box = std::pair<std::pair<int, int>, std::pair<int, int>>;
    std::vector<Corner> upper(count), lower(count);
    std::vector<Box> boxes(count);
    for (int i = 0; i < count; ++i) {
        if (!corner(lines[upperAt + 1 + i], upper[i]) || !corner(lines[lowerAt + 1 + i], lower[i])) return false;
        const auto clampTo = [](double value, int most) {
            const long long v = std::llround(value);
            return static_cast<int>(v < 0 ? 0 : v > most ? most : v);
        };
        const int x0 = clampTo(upper[i].u * width, width), x1 = clampTo(lower[i].u * width, width);
        const int y0 = clampTo((1.0 - upper[i].v) * height, height), y1 = clampTo((1.0 - lower[i].v) * height, height);
        boxes[i] = {{y0, x0}, {(std::max)(y0, y1), (std::max)(x0, x1)}};
    }

    // The cells, each once (places that share a cell share it still), in the order they stood.
    std::map<Box, int> cellOf;
    for (const Box& b : boxes)
        if (b.second.first > b.first.first && b.second.second > b.first.second) cellOf.emplace(b, 0);
    std::vector<Box> cells;
    for (auto& entry : cellOf) {
        entry.second = static_cast<int>(cells.size());
        cells.push_back(entry.first);
    }
    std::vector<std::pair<int, int>> sizes(cells.size());
    long long area = 0;
    for (std::size_t c = 0; c < cells.size(); ++c) {
        const int w = cells[c].second.second - cells[c].first.second, h = cells[c].second.first - cells[c].first.first;
        // The width to the nearest pixel; the height up, so no glyph that reaches its cell's
        // foot (the underscore) loses a row: every cell of a font is as tall, so this is the
        // line step, at most a pixel more than the fraction.
        // Allow 1e-6 of the height for float rounding in `scale` (issue 147); a
        // genuinely fractional cell still rounds up.
        const double cellHeight = h * scale;
        const double slack = 1e-6 * cellHeight;
        sizes[c] = {(std::max)(1, static_cast<int>(std::lround(w * scale))),
                    (std::max)(1, static_cast<int>(std::ceil(cellHeight - slack)))};
        area += static_cast<long long>(sizes[c].first + kGap) * (sizes[c].second + kGap);
    }
    // The least power of two that holds them.
    int size = 4;
    while (static_cast<long long>(size) * size < area && size < kLargestSide) size *= 2;
    std::vector<std::pair<int, int>> at;
    while (!Lay(sizes, size, at)) {
        if (size >= kLargestSide) return false;
        size *= 2;
    }

    // The new atlas: the old one's background (its top left texel, the blank cell of place
    // 0), each cell resampled into its place. White letters (the baked atlases) need only
    // their alpha resampled; an atlas with colour (fnt_galahad14) has every channel.
    const std::size_t pixels = static_cast<std::size_t>(width) * height;
    bool white = true;
    for (std::size_t i = 0; i < pixels && white; ++i)
        white = tga[offset + i * 4] == 255 && tga[offset + i * 4 + 1] == 255 && tga[offset + i * 4 + 2] == 255;
    unsigned char background[4];
    std::memcpy(background, &tga[offset + static_cast<std::size_t>(rowOf(0, height, topDown)) * width * 4], 4);
    std::vector<unsigned char> out(tga.begin(), tga.begin() + offset);
    out[12] = static_cast<unsigned char>(size & 0xFF); out[13] = static_cast<unsigned char>(size >> 8);
    out[14] = static_cast<unsigned char>(size & 0xFF); out[15] = static_cast<unsigned char>(size >> 8);
    out.resize(offset + static_cast<std::size_t>(size) * size * 4);
    for (std::size_t p = 0; p < static_cast<std::size_t>(size) * size; ++p) std::memcpy(&out[offset + p * 4], background, 4);
    const auto source = [&](int x, int y, int channel) {
        return static_cast<double>(tga[offset + (static_cast<std::size_t>(rowOf(y, height, topDown)) * width + x) * 4 + channel]);
    };
    Taps taps;
    std::vector<double> across;
    for (std::size_t c = 0; c < cells.size(); ++c) {
        const int left = cells[c].first.second, top = cells[c].first.first;
        const int w = cells[c].second.second - left, h = cells[c].second.first - top;
        const int newW = sizes[c].first, newH = sizes[c].second;
        // Across: centred across the width's rounding, but never with ink cut off. The cell's
        // ink, its first and last columns with any alpha, is moved inside the rounded width
        // where centring would cut it (a cell as tight as its letter, fnt_galahad14's, lost a
        // fifth of an I's ink at a seventh of its size), and narrowed just enough to fit where
        // the ink is wider than the rounded width. Top to bottom the top is kept, so every
        // glyph's baseline stays where the others' is.
        int inkLeft = w, inkRight = -1;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                if (source(left + x, top + y, 3) != background[3]) {
                    inkLeft = (std::min)(inkLeft, x);
                    inkRight = (std::max)(inkRight, x);
                }
        double scaleX = scale, offsetX = (newW - w * scale) / 2.0;
        if (inkRight >= inkLeft) {
            const double ink = (inkRight + 1 - inkLeft) * scale;
            if (ink > newW) {
                scaleX = static_cast<double>(newW) / (inkRight + 1 - inkLeft);
                offsetX = -inkLeft * scaleX;
            } else {
                offsetX = (std::max)(offsetX, -inkLeft * scale);
                offsetX = (std::min)(offsetX, newW - (inkRight + 1) * scale);
            }
        }
        across.assign(static_cast<std::size_t>(h) * newW, 0.0);
        for (int channel = white ? 3 : 0; channel < 4; ++channel) {
            for (int o = 0; o < newW; ++o) {
                AxisTaps(o, w, scaleX, offsetX, taps);
                for (int y = 0; y < h; ++y) {
                    double sum = 0.0;
                    for (int k = 0; k < taps.count; ++k)
                        sum += taps.weight[k] * (taps.index[k] < 0 ? background[channel] : source(left + taps.index[k], top + y, channel));
                    across[static_cast<std::size_t>(y) * newW + o] = sum;
                }
            }
            for (int o = 0; o < newH; ++o) {
                AxisTaps(o, h, scale, 0.0, taps);
                const int y = at[c].second + o;
                for (int x = 0; x < newW; ++x) {
                    double sum = 0.0;
                    for (int k = 0; k < taps.count; ++k)
                        sum += taps.weight[k] * (taps.index[k] < 0 ? background[channel]
                                                                   : across[static_cast<std::size_t>(taps.index[k]) * newW + x]);
                    const long v = std::lround(sum);
                    out[offset + (static_cast<std::size_t>(rowOf(y, size, topDown)) * size + at[c].first + x) * 4 + channel] =
                        static_cast<unsigned char>(v < 0 ? 0 : v > 255 ? 255 : v);
                }
            }
        }
    }

    // The corners: whole texels over a power of two, exact in a float, written in full.
    const auto written = [](double value) {
        char text[40];
        std::snprintf(text, sizeof text, "%.12f", value);
        return std::string(text);
    };
    const int rowHeight = sizes.empty() ? 1 : sizes[0].second;
    for (int i = 0; i < count; ++i) {
        const auto found = cellOf.find(boxes[i]);
        double u0 = 0.0, u1 = 0.0, vTop = 1.0, vBottom = 1.0 - static_cast<double>(rowHeight) / size;
        if (found != cellOf.end()) {
            const auto& place = at[found->second];
            const auto& s = sizes[found->second];
            u0 = static_cast<double>(place.first) / size;
            u1 = static_cast<double>(place.first + s.first) / size;
            vTop = 1.0 - static_cast<double>(place.second) / size;
            vBottom = 1.0 - static_cast<double>(place.second + s.second) / size;
        }
        // An empty place stays empty: no width, a line's height (a line that starts with it
        // steps by its v span).
        lines[upperAt + 1 + i] = written(u0) + ' ' + written(vTop) + upper[i].rest;
        lines[lowerAt + 1 + i] = written(u1) + ' ' + written(vBottom) + lower[i].rest;
    }

    // texturewidth: the side over 100 in the TXI's pixels, a millionth over, so no product
    // falls a float step under its whole pixel. spacingR on a whole pixel, so the breaker's
    // sum and Draw's still agree.
    for (std::size_t l = 0; l < lines.size(); ++l) {
        if (keyIs(l, "texturewidth")) {
            const double value = std::ceil(size * metric * 10000.0) / 1000000.0 + 0.000001;
            char text[64];
            std::snprintf(text, sizeof text, "texturewidth %.6f", value);
            lines[l] = text;
        } else if (keyIs(l, "spacingR")) {
            const double value = std::atof(lines[l].c_str() + 8);
            char text[64];
            std::snprintf(text, sizeof text, "spacingR %.6f", std::round(value * 100.0) / 100.0);
            lines[l] = text;
        }
    }
    std::string text;
    for (const std::string& line : lines) text += line + '\n';
    txi.assign(text.begin(), text.end());
    tga.swap(out);
    side = size;
    return true;
}

}  // namespace KmrpAtlasAtSize
