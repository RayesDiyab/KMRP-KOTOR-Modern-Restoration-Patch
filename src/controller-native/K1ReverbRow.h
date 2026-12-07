#pragma once
// KMRP Reverb's arithmetic on the game's room rows (EAX 3's EAXREVERBPROPERTIES, 0x70 bytes): a
// room's reverb from its measure, that reverb put into a row, and rows mixed at doorways. Apart
// from the engine so that the module (K1RoomReverb.cpp) and Test-ReverbRow.py compile the same
// code; nothing here reads the game. Moved here unchanged from K1RoomReverb.cpp (2026-12-07).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace kmrp_reverb {

struct Reverb {
    bool valid = false;
    float decay = 0, size = 0, reflections = 0, reverb = 0;
    int level = 0;   // mB: the reverb's energy wanted, against the direct sound's
};

// The rooms across the doorways near the player (kmrp-doorway-blend.h), at most this many.
constexpr int kPullsMost = 4;
// What is sent: the room's own reverb and, near a doorway, each room across it with its preset
// type, its reverb (invalid: the game's row as it is) and its weight; the room's own weighs the rest.
struct Blend {
    Reverb own;
    int pulls = 0;
    struct Pull { int type = 0; Reverb reverb; float weight = 0; } pull[kPullsMost];
};

// How loud the reverb is. The reverberant sound in a room is 4/A of what the source sends out
// (Sabine's diffuse field), so a room that absorbs half as much rings 3 dB louder. OpenAL Soft
// keeps the reverb's energy the same whatever the decay time and environment size (measured on
// 1.25.2, 2026-12-07: decay 0.5 to 8 s and size 2 to 50 m all within 1 dB), so the level has to
// carry that difference.
//
// The maintainer's choice, 2026-12-07, of measured ones: the reverb as loud as the direct sound
// in the middle room of the game: 85 m2, the median of the 718 closed rooms in kmrp-reverb-map.h
// (a quarter of them under 62 m2, a quarter over 141). The game's presets put it 12 to 16 dB
// under the direct sound indoors (Hallway -11.7 dB, Room -16.4 dB), too little to be heard under
// the music and ambience ("I even went outside and it sounds the same"); a real room would put it
// about 10 dB over at 4 m, where most of the game's 3D sounds stop being full volume (their Miles
// minimum distance), which is wetter than the maintainer chose ("fully physical" was offered).
constexpr double kMiddleAbsorption = 85.0;
constexpr int kLevelLowest = -1500;   // mB: a vast hall (over 2,700 m2) is no quieter than this
constexpr int kLevelHighest = 1000;   // mB: a closet (under 8.5 m2) is no louder than this
// What each indoor preset row gives with its own levels and its room level at 0 mB: the reverb's
// energy against the direct sound's, in mB. Measured offline with OpenAL Soft 1.25.2 (64-bit,
// wave writer), a broadband click at the listener, the row rendered with and without reverb
// (room -10000) and the difference taken (docs/eax-openal-soft.md, section 9.2). 0 for the rows
// KMRP Reverb leaves alone.
constexpr int kRowEnergy[24] = {
    0,     -1080, -200, 750, -2160, -20, -330, -210, -190, -90, 150, -2300,
    270,   200,   0,    0,   0,     0,   0,    0,    0,    960, 0,  0,
};
// Each row's room LF (mB, EAX 3's low shelf at the row's LF reference, 250 Hz in every row of the
// game) that brings its reverb's energy below 250 Hz, where a room's hum is, down to kRowEnergy,
// the level the whole is made up to. Every row's reverb has more lows than its whole, and three
// rows (Padded Cell, Living Room, Carpeted Hallway) keep almost nothing else: made up by
// kRowEnergy alone, their lows rose 11 to 12.5 dB past the level chosen and the rooms' hum with
// them (the maintainer: "the humming noises are too loud under kmrp mode", HUM-1 of
// docs/audio-audit-1.6.1.md); the other rows' 1 to 4.5 dB. Measured, not worked out: OpenAL Soft's
// shelf takes about 1.7 times its setting off that band. tools/measure_reverb_rows.py (OpenAL
// Soft 1.25.2, 32-bit, the build KMRP installs, rendered offline through ALC_SOFT_loopback, a
// click at the listener; 2026-12-07) halves to each value; with it the lows land within 8 mB.
constexpr int kRoomLF[24] = {
    0,     -714,  -211, -265, -870, -153, -182, -196, -70, -226, -245, -787,
    -157,  -157,  0,    0,    0,    0,    0,    0,    0,   -250,  0,    0,
};
// A source's send to the room falls with its distance as its direct sound does (EAX's room rolloff
// factor 1; the game's rows have 0). With 0, OpenAL Soft lowers the send of a far source only by its
// decay factor (about 0.8 at 30 m in a 2.7 s room), so every looping hum of the area reached the
// reverb nearly whole however faint it was itself; at the game's own reverb levels, 12 to 26 dB
// lower, that was not heard (HUM-2). Inside the Miles minimum distance nothing changes: the
// direct sound is whole there and K1Miles3D.cpp's nearer-sounds-drier rule decides the send.
constexpr float kRoomRolloff = 1.0f;
// Gears of War 4 split a sound's energy into the initial (its first 10 ms) and the reflected (10 to
// 210 ms), held what a small room adds to a sound to +3 dB of the +12 dB its simulation gave, and
// kept the reverb in "a sensible dB range" (Raghuvanshi et al., "Project Triton", The Coalition,
// 2017). As loud as the direct sound, a small room's short reverb put a copy of every footstep as
// loud as the step into the 200 ms after it (m13aa_02g, 0.6 s: +0.9 dB; the game's Hallway -12.2
// dB): the maintainer heard it "smeared ... almost doubled" and chose (2026-12-07) to hold the
// reverb in that window at least 6 dB under the sound. EAX has one late reverb, so the cap lowers
// the room's whole reverb: it falls on short reverbs, nearly all of whose sound is in that window,
// and hardly on a big room's long one, mostly after 210 ms (m13aa_03a, 4.5 s: -5 dB there).
constexpr int kAfterSoundMost = -600;   // mB
// The game's effects level on every 3D sound, 0.6 (set at 0x005D8813), is the source's room send:
// 2000 log10(0.6).
constexpr int kEffectsLevel = -444;

inline bool Indoor(int type) { return (type >= 1 && type <= 13) || type == 21; }

// EAX 3's integer fields of a row (the environment, the levels, the flags); the rest are floats.
inline bool WholeField(unsigned offset)
{
    return offset == 0x00 || offset == 0x0C || offset == 0x10 || offset == 0x14 || offset == 0x24 || offset == 0x38 ||
           offset == 0x6C;
}

// The reverb of a closed room of VOLUME m3 and SURFACE m2 that absorbs ABSORPTION m2 (its
// surfaces, its doorways, its placeables and creatures). AFTERSOUND: the reverb's level in the
// 200 ms after a sound before the hold, for the log. A measure that is not a finite positive
// number (none the map or a measured model gives) is no reverb: the game's row stays.
inline Reverb FromRoom(double volume, double surface, double absorption, int* afterSound = nullptr)
{
    Reverb e;
    const auto positive = [](double x) { return std::isfinite(x) && x > 0; };
    if (!positive(volume) || !positive(surface) || !positive(absorption)) {
        if (afterSound) *afterSound = 0;
        return e;
    }
    e.valid = true;
    e.decay = static_cast<float>(std::clamp(0.161 * volume / absorption, 0.1, 20.0));
    e.size = static_cast<float>(std::clamp(std::cbrt(volume), 1.0, 100.0));
    const double path = 4.0 * volume / surface / 343.0;
    e.reflections = static_cast<float>(std::clamp(path, 0.0, 0.3));
    e.reverb = static_cast<float>(std::clamp(1.5 * path, 0.0, 0.1));
    e.level = std::clamp(static_cast<int>(std::lround(1000.0 * std::log10(kMiddleAbsorption / absorption))),
                         kLevelLowest, kLevelHighest);
    // The reverb's share in the 10 to 210 ms after a sound, the tail falling 60 dB in the decay
    // time from the reverb delay on; held to kAfterSoundMost under the sound itself.
    const auto left = [&](double t) { return std::pow(10.0, -6.0 * std::max(0.0, t - e.reverb) / e.decay); };
    const double share = std::max(1e-6, left(0.010) - left(0.210));
    const int after = e.level + static_cast<int>(std::lround(1000.0 * std::log10(share)));
    if (after > kAfterSoundMost) e.level -= after - kAfterSoundMost;
    if (afterSound) *afterSound = after;
    return e;
}

// The game's row ROW changed by KMRP Reverb's REVERB for a room: decay, size and delays from the
// room, the room level to 0 mB and the row's reflections and late reverb moved together by what
// is missing, so the row keeps its own balance of early and late sound and its filters; the
// room's lows held to the level (kRoomLF) and the send falling with distance (kRoomRolloff).
inline void Apply(int row, const Reverb& e, unsigned char* p)
{
    if (!e.valid || !Indoor(row)) return;
    std::memcpy(p + 0x04, &e.size, 4);
    std::memcpy(p + 0x18, &e.decay, 4);
    std::memcpy(p + 0x28, &e.reflections, 4);
    std::memcpy(p + 0x3C, &e.reverb, 4);
    const std::int32_t roomLF = kRoomLF[row];
    std::memcpy(p + 0x14, &roomLF, 4);
    std::memcpy(p + 0x68, &kRoomRolloff, 4);   // 0x64 is the LF reference, 250 Hz
    const std::int32_t room = 0;
    const int missing = e.level - (kRowEnergy[row] + kEffectsLevel);
    std::int32_t reflections = 0, reverb = 0;
    std::memcpy(&reflections, p + 0x24, 4);
    std::memcpy(&reverb, p + 0x38, 4);
    reflections = std::clamp(reflections + missing, -10000, 1000);   // EAX 3's ranges
    reverb = std::clamp(reverb + missing, -10000, 2000);
    std::memcpy(p + 0x0C, &room, 4);
    std::memcpy(p + 0x24, &reflections, 4);
    std::memcpy(p + 0x38, &reverb, 4);
}

// The row ROW of TABLE (the game's 24 rows) as KMRP Reverb sends it, in P (the row already there):
// the blend B's own reverb put in, and near a doorway each room across mixed in by its weight.
// With B empty (Standard Reverb, EAX off, an outdoor room) P is left as it is.
inline void Adjust(int row, const Blend& b, const unsigned char* table, unsigned char* p)
{
    Apply(row, b.own, p);
    if (!b.pulls) return;
    // Near a doorway: each room across it, its own row as KMRP Reverb has it, mixed in by its
    // weight, field by field as the fade moves them (levels in mB, so in decibels); the
    // environment's index and the flags are the heaviest room's.
    unsigned char rows[kPullsMost][0x70];
    float weights[kPullsMost];
    int n = 0;
    double own = 1.0;
    float heaviest = 0;
    int heaviestAt = -1;
    // At most the pulls a blend holds, and only finite weights (an infinite one would make the
    // mix 0 times infinity); the module never sends either, the tests do.
    for (int k = 0; k < b.pulls && k < kPullsMost; ++k) {
        const Blend::Pull& pull = b.pull[k];
        if (pull.type < 0 || pull.type >= 24 || !(pull.weight > 0) || !std::isfinite(pull.weight)) continue;
        std::memcpy(rows[n], table + static_cast<std::size_t>(pull.type) * 0x70, 0x70);
        Apply(pull.type, pull.reverb, rows[n]);
        weights[n] = pull.weight;
        own -= pull.weight;
        if (pull.weight > heaviest) { heaviest = pull.weight; heaviestAt = n; }
        ++n;
    }
    if (!n) return;
    if (own < 0) own = 0;
    const bool theirs = heaviest > own;
    // Each field is held between the smallest and largest of the values mixed: weights summed in
    // float could reach 1.0000001 and put a field one step past EAX's maximum (echo time
    // 0.25000003 at 1.8% of places with three rooms near), and OpenAL Soft then refuses the whole
    // room (docs/audio-audit-1.6.1.md, RM-3).
    for (unsigned o = 0; o < 0x70; o += 4) {
        if (o == 0x00 || o == 0x6C) {
            if (theirs) std::memcpy(p + o, rows[heaviestAt] + o, 4);
        } else if (WholeField(o)) {
            std::int32_t v;
            std::memcpy(&v, p + o, 4);
            double sum = own * v, lo = v, hi = v;
            for (int k = 0; k < n; ++k) {
                std::memcpy(&v, rows[k] + o, 4);
                sum += weights[k] * v;
                lo = std::min(lo, static_cast<double>(v));
                hi = std::max(hi, static_cast<double>(v));
            }
            v = static_cast<std::int32_t>(std::lround(std::clamp(sum, lo, hi)));
            std::memcpy(p + o, &v, 4);
        } else {
            float v;
            std::memcpy(&v, p + o, 4);
            double sum = own * v;
            float lo = v, hi = v;
            for (int k = 0; k < n; ++k) {
                std::memcpy(&v, rows[k] + o, 4);
                sum += weights[k] * v;
                lo = std::min(lo, v);
                hi = std::max(hi, v);
            }
            v = std::clamp(static_cast<float>(sum), lo, hi);
            std::memcpy(p + o, &v, 4);
        }
    }
}

}  // namespace kmrp_reverb
