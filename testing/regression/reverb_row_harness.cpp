// KMRP Reverb's arithmetic on the game's room rows (src/controller-native/K1ReverbRow.h), the
// code the module compiles: Standard Reverb leaves every row as the game has it, byte for byte;
// every room of the map and every blend of rooms stays inside EAX 3's limits, also with weights
// and measures no game gives (sums over 1, denormals, NaN, infinities). Test-ReverbRow.py builds
// and runs this, with the game's 24 rows read from an executable when one is there, otherwise
// synthetic rows inside EAX 3's ranges.
#include "../../macos/tools/kmrp-embedded.h"
#include "../../macos/tools/kmrp-reverb-map.h"
#include "../../src/controller-native/K1ReverbRow.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <limits>
#include <vector>

using namespace kmrp_reverb;

static int failures = 0;
static int checks = 0;
static void Check(bool ok, const char* what, int a = -1, int b = -1)
{
    ++checks;
    if (!ok) {
        if (failures < 40) std::printf("FAIL %s (%d, %d)\n", what, a, b);
        ++failures;
    }
}

// EAX 3's EAXREVERBPROPERTIES, as OpenAL Soft checks each property (out of range: the whole room
// is refused). The pans (0x2C, 0x40) are vectors, checked by their length; the flags are bits.
struct Field { unsigned o; bool whole; double lo, hi; const char* name; };
static const Field kFields[] = {
    {0x00, true, 0, 25, "environment"},        {0x04, false, 1, 100, "environment size"},
    {0x08, false, 0, 1, "diffusion"},          {0x0C, true, -10000, 0, "room"},
    {0x10, true, -10000, 0, "room HF"},        {0x14, true, -10000, 0, "room LF"},
    {0x18, false, 0.1, 20, "decay time"},      {0x1C, false, 0.1, 2, "decay HF ratio"},
    {0x20, false, 0.1, 2, "decay LF ratio"},   {0x24, true, -10000, 1000, "reflections"},
    {0x28, false, 0, 0.3, "reflections delay"}, {0x38, true, -10000, 2000, "reverb"},
    {0x3C, false, 0, 0.1, "reverb delay"},     {0x4C, false, 0.075, 0.25, "echo time"},
    {0x50, false, 0, 1, "echo depth"},         {0x54, false, 0.04, 4, "modulation time"},
    {0x58, false, 0, 1, "modulation depth"},   {0x5C, false, -100, 0, "air absorption HF"},
    {0x60, false, 1000, 20000, "HF reference"}, {0x64, false, 20, 1000, "LF reference"},
    {0x68, false, 0, 10, "room rolloff"},
};

static double Value(const unsigned char* p, unsigned o, bool whole)
{
    if (whole) { std::int32_t v; std::memcpy(&v, p + o, 4); return v; }
    float v; std::memcpy(&v, p + o, 4); return v;
}
static bool IsWhole(unsigned o) { return WholeField(o); }
static double PanLength(const unsigned char* p, unsigned o)
{
    float v[3]; std::memcpy(v, p + o, 12);
    return std::sqrt(double(v[0]) * v[0] + double(v[1]) * v[1] + double(v[2]) * v[2]);
}

// Every field of row P inside EAX 3's limits, and no float field NaN or infinite.
static bool InLimits(const unsigned char* p, const char** which = nullptr)
{
    for (const Field& f : kFields) {
        // As OpenAL Soft compares them: floats against EAX's float limits (0.3f is 0.30000001).
        const double v = Value(p, f.o, f.whole);
        const double lo = f.whole ? f.lo : static_cast<float>(f.lo), hi = f.whole ? f.hi : static_cast<float>(f.hi);
        if (!(v >= lo && v <= hi)) { if (which) *which = f.name; return false; }
    }
    for (unsigned o = 0; o < 0x6C; o += 4)
        if (!IsWhole(o)) {
            float v; std::memcpy(&v, p + o, 4);
            if (!std::isfinite(v)) { if (which) *which = "a float field"; return false; }
        }
    if (PanLength(p, 0x2C) > 1.0 + 1e-6 || PanLength(p, 0x40) > 1.0 + 1e-6) { if (which) *which = "pan"; return false; }
    return true;
}

// A fixed sequence, the same on every run.
static std::uint32_t g_seed = 0x6B6D7270u;
static std::uint32_t Next() { g_seed ^= g_seed << 13; g_seed ^= g_seed >> 17; g_seed ^= g_seed << 5; return g_seed; }
static double Unit() { return (Next() >> 8) * (1.0 / 16777216.0); }
static double Between(double lo, double hi) { return lo + (hi - lo) * Unit(); }

// Synthetic rows inside EAX 3's ranges, for a machine with no game.
static void Synthetic(unsigned char (*table)[0x70])
{
    for (int r = 0; r < 24; ++r) {
        unsigned char* p = table[r];
        std::memset(p, 0, 0x70);
        for (const Field& f : kFields) {
            if (f.whole) { const std::int32_t v = static_cast<std::int32_t>(std::lround(Between(f.lo, f.hi))); std::memcpy(p + f.o, &v, 4); }
            else { const float v = static_cast<float>(Between(f.lo, f.hi)); std::memcpy(p + f.o, &v, 4); }
        }
        // Rows at the very edge of the ranges too (the game's own echo time is 0.25).
        if (r % 3 == 0) { const float e = 0.25f; std::memcpy(p + 0x4C, &e, 4); }
        if (r % 5 == 0) { const std::int32_t x = 2000; std::memcpy(p + 0x38, &x, 4); }
        const std::uint32_t flags = (r % 2) ? 0x3Fu : 0x1Fu;
        std::memcpy(p + 0x6C, &flags, 4);
    }
}

// A weight as the tests feed it: ordinary shares, and every edge a float can take.
static float Weight(int count)
{
    const float edges[] = {
        1.0f, 0.5f, 0.25000003f, 0.33333334f, 0.33333337f, std::nextafter(0.5f, 1.0f), 0.99999994f,
        1.0000001f, std::numeric_limits<float>::denorm_min(), FLT_MIN, 1e-30f, FLT_MAX, 0.0f, -0.0f,
        -0.25f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
    };
    const std::uint32_t k = Next() % 4;
    if (k == 0) return edges[Next() % (sizeof edges / sizeof edges[0])];
    return static_cast<float>(Unit() / count);
}

static Reverb MapReverb(int i, double extra = 0)
{
    const KmrpRoomShape& s = kReverbMapRooms[i].shape;
    return FromRoom(s.volume, s.surface, double(s.absorption) + s.openings + extra);
}

int main(int argc, char** argv)
{
    unsigned char table[24][0x70];
    bool game = false;
    if (argc > 1) {
        std::FILE* f = std::fopen(argv[1], "rb");
        if (f) { game = std::fread(table, 1, sizeof table, f) == sizeof table; std::fclose(f); }
    }
    if (!game) Synthetic(table);
    std::printf("rows: %s\n", game ? "the game's own 24 (0x0074C610)" : "synthetic, inside EAX 3's ranges (no game here)");

    // The rows as given are inside the limits; the rest holds only for such rows.
    for (int r = 0; r < 24; ++r) {
        const char* which = "";
        const bool ok = InLimits(table[r], &which);
        if (!ok) std::printf("note: row %d's %s is outside EAX 3's range\n", r, which);
        Check(ok, "a given row inside EAX 3's limits", r);
    }

    // 1. Standard Reverb (and EAX off, and an outdoor room): the row the game sends, byte for byte.
    {
        const float bad[] = {0.0f, -0.0f, -1.0f, std::numeric_limits<float>::quiet_NaN(),
                             std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
        for (int r = 0; r < 24; ++r) {
            unsigned char p[0x70];
            std::memcpy(p, table[r], 0x70);
            Adjust(r, Blend{}, &table[0][0], p);
            Check(std::memcmp(p, table[r], 0x70) == 0, "Standard: the game's row unchanged", r);
            // A blend whose pulls are all refused (no weight, a weight not finite, no such row),
            // also one claiming more pulls than it holds, changes nothing either.
            for (float w : bad) {
                Blend b;
                b.pulls = 1000;
                for (int k = 0; k < kPullsMost; ++k) { b.pull[k].type = (k * 7 + r) % 24; b.pull[k].weight = w; }
                std::memcpy(p, table[r], 0x70);
                Adjust(r, b, &table[0][0], p);
                Check(std::memcmp(p, table[r], 0x70) == 0, "refused pulls: the game's row unchanged", r);
            }
            Blend b;
            b.pulls = 2;
            b.pull[0].type = -1; b.pull[0].weight = 0.5f;
            b.pull[1].type = 24; b.pull[1].weight = 0.5f;
            std::memcpy(p, table[r], 0x70);
            Adjust(r, b, &table[0][0], p);
            Check(std::memcmp(p, table[r], 0x70) == 0, "pulls of no row: the game's row unchanged", r);
            // An outdoor row keeps its own even with a measured reverb.
            if (!Indoor(r)) {
                Blend own;
                own.own = MapReverb(0);
                std::memcpy(p, table[r], 0x70);
                Adjust(r, own, &table[0][0], p);
                Check(std::memcmp(p, table[r], 0x70) == 0, "outdoor row unchanged", r);
            }
        }
    }

    // 2. Every closed room of the map, with what its placeables and creatures add, put into every
    // indoor row: inside the limits, levels inside KMRP Reverb's own.
    int closed = 0, held = 0;
    for (int i = 0; i < KMRP_REVERB_MAP_ROOMS; ++i) {
        if (!kReverbMapRooms[i].shape.closed) continue;
        ++closed;
        for (double extra : {0.0, 1.0, 25.0, 400.0, 1e6}) {
            const KmrpRoomShape& s = kReverbMapRooms[i].shape;
            int after = 0;
            const Reverb e = FromRoom(s.volume, s.surface, double(s.absorption) + s.openings + extra, &after);
            if (extra == 0 && after > kAfterSoundMost) ++held;
            Check(e.valid, "a closed room gives a reverb", i);
            Check(e.level >= kLevelLowest && e.level <= kLevelHighest, "level inside KMRP Reverb's range", i, e.level);
            for (int r = 0; r < 24; ++r) {
                if (!Indoor(r)) continue;
                unsigned char p[0x70];
                std::memcpy(p, table[r], 0x70);
                Apply(r, e, p);
                const char* which = "";
                const bool ok = InLimits(p, &which);
                if (!ok && r == 1 && extra == 0) std::printf("  map room %d (%s): %s\n", i, kReverbMapRooms[i].room, which);
                Check(ok, "a map room in an indoor row: inside EAX 3's limits", i, r);
            }
        }
    }
    std::printf("map: %d closed rooms, %d held under the sound\n", closed, held);

    // 2b. What Apply writes, and only that (HUM-1, HUM-2): the size, decay and delays, the room level
    // 0, the room LF of kRoomLF, the room rolloff 1, the reflections and reverb moved together; every
    // other field the game's own (its filters, its LF reference at 0x64 beside the rolloff at 0x68).
    {
        const Reverb e = FromRoom(1887, 1360, 111.9);   // m02af_01a, as the maintainer's log gave it
        const unsigned owned[] = {0x04, 0x0C, 0x14, 0x18, 0x24, 0x28, 0x38, 0x3C, 0x68};
        for (int r = 0; r < 24; ++r) {
            if (!Indoor(r)) continue;
            Check(kRoomLF[r] >= -10000 && kRoomLF[r] <= 0, "kRoomLF inside EAX 3's room LF range", r, kRoomLF[r]);
            unsigned char p[0x70];
            std::memcpy(p, table[r], 0x70);
            Apply(r, e, p);
            std::int32_t lf = 1, room = 1;
            float rolloff = -1;
            std::memcpy(&lf, p + 0x14, 4);
            std::memcpy(&room, p + 0x0C, 4);
            std::memcpy(&rolloff, p + 0x68, 4);
            Check(lf == kRoomLF[r], "Apply: room LF from kRoomLF", r, lf);
            Check(room == 0, "Apply: room level 0", r, room);
            Check(rolloff == 1.0f, "Apply: room rolloff 1, the send falling with distance", r);
            for (unsigned o = 0; o < 0x70; o += 4) {
                if (std::find(std::begin(owned), std::end(owned), o) != std::end(owned)) continue;
                Check(std::memcmp(p + o, table[r] + o, 4) == 0, "Apply: a field it does not own left as the game's", r,
                      static_cast<int>(o));
            }
        }
        // The three rows whose reverb is nearly all lows have the deepest cuts (measured).
        Check(kRoomLF[4] <= -700 && kRoomLF[11] <= -700 && kRoomLF[1] <= -700, "Living Room, Carpeted Hallway and Padded Cell cut deepest");
    }

    // 3. Measures no room gives: nothing, below nothing, NaN, infinite, denormal, the largest.
    {
        const double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
        const double odd[] = {0.0, -0.0, -1.0, nan, inf, -inf, std::numeric_limits<double>::denorm_min(), 1e-300,
                              1e-12, 0.5, 1.0, 85.0, 1e6, 1e300, DBL_MAX, FLT_MAX};
        int n = 0;
        for (double v : odd)
            for (double s : odd)
                for (double a : odd) {
                    int after = 12345;
                    const Reverb e = FromRoom(v, s, a, &after);
                    const bool positive = std::isfinite(v) && v > 0 && std::isfinite(s) && s > 0 && std::isfinite(a) && a > 0;
                    Check(e.valid == positive, "a measure is a reverb only when finite and positive", n);
                    if (!e.valid) { Check(after == 0, "no reverb, no level after the sound", n); ++n; continue; }
                    Check(std::isfinite(e.decay) && e.decay >= 0.1f && e.decay <= 20.0f, "decay inside 0.1 to 20 s", n);
                    Check(std::isfinite(e.size) && e.size >= 1.0f && e.size <= 100.0f, "size inside 1 to 100 m", n);
                    Check(e.reflections >= 0.0f && e.reflections <= 0.3f, "reflections delay inside 0 to 0.3 s", n);
                    Check(e.reverb >= 0.0f && e.reverb <= 0.1f, "reverb delay inside 0 to 0.1 s", n);
                    Check(e.level >= kLevelLowest && e.level <= kLevelHighest, "level inside KMRP Reverb's range", n, e.level);
                    for (int r = 0; r < 24; ++r) {
                        if (!Indoor(r)) continue;
                        unsigned char p[0x70];
                        std::memcpy(p, table[r], 0x70);
                        Apply(r, e, p);
                        Check(InLimits(p), "an odd measure in an indoor row: inside EAX 3's limits", n, r);
                    }
                    ++n;
                }
    }

    // 4. The case RM-3 fixed: weights whose float sum passes 1 (two rooms of 0.5000001 each), every
    // row's echo time at EAX's 0.25. Unheld, the mix is one float step past the limit.
    {
        unsigned char rows[24][0x70];
        std::memcpy(rows, table, sizeof rows);
        const float edge = 0.25f;
        for (int r = 0; r < 24; ++r) std::memcpy(rows[r] + 0x4C, &edge, 4);
        Blend b;
        b.pulls = 2;
        for (int k = 0; k < 2; ++k) { b.pull[k].type = 3 + k; b.pull[k].weight = 0.5000001f; }
        unsigned char p[0x70];
        std::memcpy(p, rows[2], 0x70);
        const double unheld = 2.0 * 0.5000001f * 0.25f;   // the room's own share is 0
        Check(static_cast<float>(unheld) > 0.25f, "the premise: weights over 1 put an unheld echo past 0.25");
        Adjust(2, b, &rows[0][0], p);
        float echo;
        std::memcpy(&echo, p + 0x4C, 4);
        Check(echo <= 0.25f, "weights over 1: echo time held at 0.25");
        Check(InLimits(p), "weights over 1: inside EAX 3's limits");
    }

    // 5. Random blends, a fixed sequence: up to four rooms across doorways, each with or without
    // its own reverb, weights from ordinary shares to every float edge. Each field stays between
    // the smallest and largest of the rows mixed, inside EAX 3's limits; the environment and the
    // flags are one of the rows'.
    const int kBlends = 200000;
    for (int t = 0; t < kBlends; ++t) {
        const int row = static_cast<int>(Next() % 24);
        Blend b;
        if (Next() % 4) b.own = MapReverb(static_cast<int>(Next() % KMRP_REVERB_MAP_ROOMS), Between(0, 300));
        b.pulls = static_cast<int>(Next() % (kPullsMost + 1));
        for (int k = 0; k < b.pulls; ++k) {
            const std::uint32_t pick = Next() % 26;
            b.pull[k].type = pick < 24 ? static_cast<int>(pick) : (pick == 24 ? -1 : 24);
            if (Next() % 3) b.pull[k].reverb = MapReverb(static_cast<int>(Next() % KMRP_REVERB_MAP_ROOMS), Between(0, 300));
            b.pull[k].weight = Weight(b.pulls);
        }
        // The rows that may be mixed: the room's own as KMRP Reverb has it, and each pull's.
        std::vector<std::vector<unsigned char>> mixed;
        std::vector<unsigned char> mine(table[row], table[row] + 0x70);
        Apply(row, b.own, mine.data());
        mixed.push_back(mine);
        for (int k = 0; k < b.pulls; ++k) {
            const Blend::Pull& pull = b.pull[k];
            if (pull.type < 0 || pull.type >= 24 || !(pull.weight > 0) || !std::isfinite(pull.weight)) continue;
            std::vector<unsigned char> theirs(table[pull.type], table[pull.type] + 0x70);
            Apply(pull.type, pull.reverb, theirs.data());
            mixed.push_back(theirs);
        }
        unsigned char p[0x70];
        std::memcpy(p, table[row], 0x70);
        Adjust(row, b, &table[0][0], p);
        const char* which = "";
        if (!InLimits(p, &which)) { std::printf("  blend %d: %s\n", t, which); Check(false, "a blend inside EAX 3's limits", t); }
        for (unsigned o = 0; o < 0x70; o += 4) {
            const bool whole = IsWhole(o);
            if (o == 0x00 || o == 0x6C) {
                bool one = false;
                for (const auto& m : mixed) one = one || std::memcmp(p + o, m.data() + o, 4) == 0;
                Check(one, "environment and flags: one of the rows'", t, static_cast<int>(o));
                continue;
            }
            double lo = Value(mixed[0].data(), o, whole), hi = lo;
            for (const auto& m : mixed) { const double v = Value(m.data(), o, whole); lo = std::min(lo, v); hi = std::max(hi, v); }
            const double v = Value(p, o, whole);
            Check(v >= lo && v <= hi, "a blended field between the rows mixed", t, static_cast<int>(o));
        }
        if (mixed.size() == 1) Check(std::memcmp(p, mine.data(), 0x70) == 0, "no pull taken: the room's own row", t);
    }

    std::printf("%d checks, %d blends: %s\n", checks, kBlends, failures ? "FAILED" : "all passed");
    return failures ? 1 : 0;
}
