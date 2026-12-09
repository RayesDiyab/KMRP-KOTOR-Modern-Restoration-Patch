#pragma once
// KMRP for macOS: the reverb Windows measures (tools/reverb_room_stats.py on OpenAL Soft) made with
// Apple's room reverb (OpenAL's ALC_EXT_ASA, an AUMatrixReverb behind the 3D mixer). Nothing of the
// game here, so the module (kmrp-assets/reverb.cpp) and the measuring tools compile the same code.
//
// A target is what Windows measures on a click 4 m away: the decay in the mids (T20, 500 Hz to
// 1 kHz), and the reverb against the direct sound in the mids and below 250 Hz, in dB, the game's
// send included; and the reflections delay, which sets when the reverb starts. Apple's reverb has
// none of EAX's fields. What it has, measured on macOS 27.2 (work/eax-asa, 2026-12-08):
// - A preset (.aupreset of AUMatrixReverb, loaded from a file): the path (small or large), its
//   size and its density. Density sets the decay; size sets when the reverb starts, about 15 ms
//   plus the small size in ms (33 ms plus the large size). Loading one empties the reverb: a tail
//   still ringing stops, so a preset is loaded only when the decay really changes.
// - The EQ (the same filter as the preset's, set alone through the listener): at 30 Hz, 4 octaves
//   wide, it sets the lows against the mids, from about -5 to +20 dB. A change reaches the tail
//   ringing at once, with no break.
// - The global level, dB for dB on the reverb alone, from the sounds that start after it.
// - The send of each sound, an equal-power crossfade: the direct sound at 1 - send in power, the
//   reverb at send. So the sounds keep a small send (kSend) and the level makes the reverb up.
// - The path's brightness, a field of the preset (so set only when one loads): it sets the
//   reverb's highs, which Windows' broadband level reads, against its mids (kBright).
// kmrp-asa-reverb-table.h holds the grid measured: per size, density and EQ gain, what Windows'
// figures read, at level 0 and send 1.
#include "kmrp-asa-reverb-table.h"

#include <algorithm>
#include <cmath>

namespace kmrp_asa {

// The send of every 3D sound: the direct sound loses 0.09 dB to it (10 log10(1 - 0.02)).
constexpr float kSend = 0.02f;
// The EQ's band (the grid's).
constexpr float kEqFrequency = 30.0f, kEqOctaves = 4.0f;
// The global level's reach used here (measured linear from -20 to +40 dB).
constexpr float kLevelLowest = -60.0f, kLevelHighest = 40.0f;

struct Target {
    bool on = false;          // false: no reverb (the game's "none", or EAX off)
    float rt60 = 1.0f;        // s
    float mids = -10.0f;      // dB against the direct sound, the game's send included
    float lows = -10.0f;      // dB, below 250 Hz
    float level = NAN;        // dB, broadband (to 20 kHz): NAN leaves the brightness Apple's
    float reflections = 0.01f;  // s
};

struct Setting {
    bool on = false;
    int size = 0;             // kSize index
    float density = 0.5f;
    float gain = 0.0f;        // EQ, dB
    float level = 0.0f;       // global level, dB, for a send of SEND
    float bright = -1.0f;     // the path's brightness (-1: Apple's, as the grid was measured)
    Cell expect{};            // what the grid says Windows' figures will read, at level 0 and send 1
};

// The path's brightness against the grid (measured at Apple's, small 0.75 and large 0.6405), from
// a sweep of three small sizes and two large ones (work/eax-asa takes/brightG.jsonl): what it
// moves the broadband level against the mids by (dB), the mids by (dB) and the decay by (a
// factor). The three are the same at every size of a path to 0.3 dB and 3%. Below 0.3 the decay
// falls away (to 40% at 0.2); BrightFloor keeps it higher still.
struct Bright { float value, levelVsMids, mids, decay; };
constexpr Bright kBrightSmall[] = {
    {0.30f, -5.93f, -0.50f, 0.896f}, {0.35f, -4.63f, -0.23f, 0.945f}, {0.40f, -3.63f, -0.13f, 0.967f},
    {0.50f, -2.13f, -0.03f, 0.985f}, {0.60f, -1.10f, -0.03f, 0.989f}, {0.75f, 0.0f, 0.0f, 1.0f},
    {0.90f, 0.83f, 0.0f, 1.0f}, {1.00f, 1.30f, 0.0f, 1.0f}};
constexpr Bright kBrightLarge[] = {
    {0.30f, -3.65f, -0.55f, 0.903f}, {0.35f, -2.50f, -0.25f, 0.958f}, {0.40f, -1.70f, -0.15f, 0.979f},
    {0.50f, -0.65f, -0.05f, 0.993f}, {0.6405f, 0.0f, 0.0f, 1.0f}, {0.80f, 0.50f, -0.05f, 1.0f},
    {1.00f, 0.75f, -0.05f, 1.002f}};
constexpr float kBrightDefault[2] = {0.75f, 0.6405f};   // small, large

// The brightness of a path (LARGE) at VALUE, read between the sweep's points.
inline Bright BrightAt(bool large, float value)
{
    const Bright* b = large ? kBrightLarge : kBrightSmall;
    const int n = large ? static_cast<int>(sizeof kBrightLarge / sizeof *kBrightLarge)
                        : static_cast<int>(sizeof kBrightSmall / sizeof *kBrightSmall);
    if (value <= b[0].value) return b[0];
    for (int k = 0; k + 1 < n; ++k)
        if (value <= b[k + 1].value) {
            const float f = (value - b[k].value) / (b[k + 1].value - b[k].value);
            const auto m = [f](float x, float y) { return x + (y - x) * f; };
            return Bright{value, m(b[k].levelVsMids, b[k + 1].levelVsMids), m(b[k].mids, b[k + 1].mids),
                          m(b[k].decay, b[k + 1].decay)};
        }
    return b[n - 1];
}

// The least brightness used for a decay of RT60 s. Validated against Windows (work/eax-asa,
// takes/validate2.jsonl): at 0.3 the decays of 1.5 s and more came out 4% long and those under
// 0.6 s up to 80% short (the sweep, at density 0.85, does not show how much more a low density
// loses). From 0.35 the decay moves a few percent and alike at every size; a short room keeps
// more of its highs.
inline float BrightFloor(float rt60)
{
    if (rt60 <= 0.5f) return 0.5f;
    if (rt60 >= 1.0f) return 0.35f;
    return 0.5f - 0.15f * (rt60 - 0.5f) / 0.5f;
}

// The brightness of a path (LARGE) that moves the broadband level against the mids by MOVE dB,
// held within the sweep.
inline float BrightFor(bool large, float move)
{
    const Bright* b = large ? kBrightLarge : kBrightSmall;
    const int n = large ? static_cast<int>(sizeof kBrightLarge / sizeof *kBrightLarge)
                        : static_cast<int>(sizeof kBrightSmall / sizeof *kBrightSmall);
    if (move <= b[0].levelVsMids) return b[0].value;
    for (int k = 0; k + 1 < n; ++k)
        if (move <= b[k + 1].levelVsMids) {
            const float f = (move - b[k].levelVsMids) / (b[k + 1].levelVsMids - b[k].levelVsMids);
            return b[k].value + (b[k + 1].value - b[k].value) * f;
        }
    return b[n - 1].value;
}

inline bool Measured(const Cell& c) { return c.rt60 > 0.0f; }

inline Cell Mix(const Cell& a, const Cell& b, float t)
{
    const auto m = [t](float x, float y) { return x + (y - x) * t; };
    return Cell{m(a.rt60, b.rt60), m(a.edt, b.edt), m(a.level, b.level), m(a.mids, b.mids), m(a.lows, b.lows),
                m(a.early, b.early)};
}

// The EQ gain's index nearest 0 dB, where the decay is read (the EQ does not move it).
inline int FlatGain()
{
    int best = 0;
    for (int g = 1; g < static_cast<int>(kGains); ++g)
        if (std::fabs(kGain[g]) < std::fabs(kGain[best])) best = g;
    return best;
}

// The densities of size I that were measured with a decay: [lo, hi] by index; false if none.
// Between them some may not have been (the large sizes skip 0.85).
inline bool Span(int i, int& lo, int& hi)
{
    const int g = FlatGain();
    lo = -1;
    hi = -1;
    for (int d = 0; d < static_cast<int>(kDensities); ++d) {
        if (!Measured(kCell[i][d][g])) continue;
        if (lo < 0) lo = d;
        hi = d;
    }
    return lo >= 0;
}

// The measured densities of size I either side of DENSITY (A at or below it, B at or above) and
// how far between them it lies; at the ends both are the end. False if size I has none.
inline bool Around(int i, float density, int& a, int& b, float& f)
{
    const int g = FlatGain();
    a = -1;
    b = -1;
    for (int d = 0; d < static_cast<int>(kDensities); ++d) {
        if (!Measured(kCell[i][d][g])) continue;
        if (kDensity[d] <= density) a = d;
        if (kDensity[d] >= density && b < 0) b = d;
    }
    if (a < 0 && b < 0) return false;
    if (a < 0) a = b;
    if (b < 0) b = a;
    f = b != a ? std::clamp((density - kDensity[a]) / (kDensity[b] - kDensity[a]), 0.0f, 1.0f) : 0.0f;
    return true;
}

// When size I's reverb starts, s (measured: 15 ms plus the small size, 33 ms plus the large).
inline float Onset(int i)
{
    return kSize[i].large ? 0.033f + kSize[i].size : 0.015f + kSize[i].size;
}

// The density of size I that gives DECAY (the decay is about exponential in the density, so
// read between measured ones on its logarithm), held within what was measured.
inline float DensityFor(int i, float decay)
{
    int lo, hi;
    if (!Span(i, lo, hi)) return 0.5f;
    const int g = FlatGain();
    if (decay <= kCell[i][lo][g].rt60) return kDensity[lo];
    int p = lo;
    for (int q = lo + 1; q <= hi; ++q) {
        if (!Measured(kCell[i][q][g])) continue;
        const float a = kCell[i][p][g].rt60, b = kCell[i][q][g].rt60;
        if (decay <= b) {
            const float f = b > a ? std::clamp(static_cast<float>(std::log(decay / a) / std::log(b / a)), 0.0f, 1.0f) : 0.0f;
            return kDensity[p] + (kDensity[q] - kDensity[p]) * f;
        }
        p = q;
    }
    return kDensity[hi];
}

// The least brightness of a path (LARGE) whose decay is at least FACTOR of Apple's.
inline float BrightAbove(bool large, float factor)
{
    const Bright* b = large ? kBrightLarge : kBrightSmall;
    const int n = large ? static_cast<int>(sizeof kBrightLarge / sizeof *kBrightLarge)
                        : static_cast<int>(sizeof kBrightSmall / sizeof *kBrightSmall);
    if (factor <= b[0].decay) return b[0].value;
    for (int k = 0; k + 1 < n; ++k)
        if (factor <= b[k + 1].decay) {
            const float d = b[k + 1].decay - b[k].decay;
            const float f = d > 0 ? (factor - b[k].decay) / d : 1.0f;
            return b[k].value + (b[k + 1].value - b[k].value) * f;
        }
    return kBrightDefault[large ? 1 : 0];
}

inline Setting Fit(const Target& t, int size, float density, float send, float bright = -1.0f);

// What Windows' figures for T need of Apple's reverb, for sounds sent at SEND.
inline Setting Choose(const Target& t, float send = kSend)
{
    Setting s;
    if (!t.on || !(t.rt60 > 0.0f)) return s;
    // The size: of those whose densities reach the decay, the one starting nearest the room's
    // reflections; if none reaches it, the one that comes nearest.
    int best = -1;
    float bestCost = 1e30f;
    const int g = FlatGain();
    for (int i = 0; i < static_cast<int>(kSizes); ++i) {
        int lo, hi;
        if (!Span(i, lo, hi)) continue;
        const float shortest = kCell[i][lo][g].rt60, longest = kCell[i][hi][g].rt60;
        float miss = 0.0f;   // how far outside, as a ratio (log)
        if (t.rt60 < shortest) miss = std::log(shortest / t.rt60);
        if (t.rt60 > longest) miss = std::log(t.rt60 / longest);
        const float onset = std::fabs(std::log(Onset(i) / std::max(0.015f, t.reflections + 0.015f)));
        const float cost = miss * 100.0f + onset;
        if (cost < bestCost) {
            bestCost = cost;
            best = i;
        }
    }
    if (best < 0) return s;
    // The brightness shortens the decay a little: the density is chosen again for the decay it
    // leaves, and the brightness for that density. Where the densities cannot make the decay up,
    // the brightness stays as high as the decay needs: the decay comes first.
    const Setting first = Fit(t, best, DensityFor(best, t.rt60), send);
    if (first.bright < 0) return first;
    const bool large = kSize[best].large;
    int lo, hi;
    Span(best, lo, hi);
    const float least = t.rt60 / kCell[best][hi][g].rt60;   // the decay's factor the size can make up
    float bright = first.bright;
    if (BrightAt(large, bright).decay < least) bright = BrightAbove(large, least);
    const float decay = BrightAt(large, bright).decay;
    return Fit(t, best, DensityFor(best, t.rt60 / decay), send, bright);
}

// The EQ and the level that give T's lows and mids with the preset of size SIZE and density
// DENSITY already loaded (a room whose decay hardly moved keeps its preset: loading another
// would stop the tail ringing), and the brightness for T's broadband level: BRIGHT, that of the
// preset loaded, or if negative the one T asks for (none if T has no level).
inline Setting Fit(const Target& t, int size, float density, float send, float bright)
{
    Setting s;
    if (!t.on || size < 0 || size >= static_cast<int>(kSizes)) return s;
    int a, b;
    float f;
    if (!Around(size, density, a, b, f)) return s;
    s.on = true;
    s.size = size;
    s.density = density;
    const auto cell = [&](int k) { return Mix(kCell[size][a][k], kCell[size][b][k], f); };
    // The EQ gain whose lows against mids are the target's (they rise with the gain).
    const float want = t.lows - t.mids;
    const auto diff = [&](int k) {
        const Cell c = cell(k);
        return c.lows - c.mids;
    };
    const int last = static_cast<int>(kGains) - 1;
    int g = 0;
    float fg = 0.0f;
    if (want >= diff(last)) {
        g = last;
    } else if (want > diff(0)) {
        for (int k = 0; k < last; ++k) {
            const float x = diff(k), y = diff(k + 1);
            if (want >= x && want <= y) {
                g = k;
                fg = y > x ? (want - x) / (y - x) : 0.0f;
                break;
            }
        }
    }
    const int g1 = std::min(g + 1, last);
    s.gain = kGain[g] + (kGain[g1] - kGain[g]) * fg;
    s.expect = Mix(cell(g), cell(g1), fg);
    // The brightness: what is left of the broadband level against the mids. The lows do not move
    // with it.
    const bool large = kSize[size].large;
    if (bright < 0 && std::isfinite(t.level))
        bright = std::max(BrightFloor(t.rt60), BrightFor(large, (t.level - t.mids) - (s.expect.level - s.expect.mids)));
    if (bright >= 0) {
        const Bright b = BrightAt(large, bright);
        s.bright = bright;
        s.expect.level += b.levelVsMids + b.mids;
        s.expect.early += b.levelVsMids + b.mids;
        s.expect.mids += b.mids;
        s.expect.rt60 *= b.decay;
        s.expect.edt *= b.decay;
    }
    // The level: the mids where the target has them, for sounds sent at SEND (the reverb at SEND,
    // the direct sound at 1 - SEND, both in power; the grid is at send 1 against the sound whole).
    const float sendDb = static_cast<float>(10.0 * std::log10(send / (1.0 - send)));
    s.level = std::clamp(t.mids - s.expect.mids - sendDb, kLevelLowest, kLevelHighest);
    return s;
}

// Two settings the same preset (size and density within a step): loading again would only stop
// the tail ringing.
inline bool SamePreset(const Setting& a, const Setting& b)
{
    if (a.on != b.on) return false;
    if (!a.on) return true;
    return a.size == b.size && std::fabs(a.density - b.density) < 0.02f && std::fabs(a.bright - b.bright) < 0.02f;
}

}  // namespace kmrp_asa
