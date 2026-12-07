// Renders the game's EAX rows through OpenAL Soft offline (ALC_SOFT_loopback: no sound device, the
// same samples every run) for tools/measure_reverb_rows.py, which takes the reverb's energy against
// the direct sound over the whole range and in the lows (K1ReverbRow.h kRowEnergyLow, kRoomLF).
// A click (one sample at 1.0); each render 32-bit float stereo, 48 kHz, 16 s.
//
//     measure-reverb-rows.exe DLL ROWS OUT --lf ROW ROOMLF
//
// Row ROW at room level 0 mB with room LF ROOMLF mB, the click at the listener, and the same with
// room level -10000 (no reverb): OUT/lf-wet.raw and lf-dry.raw. DLL: the 32-bit soft_oal.dll KMRP
// installs; ROWS: the game's 24 rows (24 x 0x70 bytes, read from swkotor.exe at 0x0074C610).
//
//     measure-reverb-rows.exe DLL ROWS OUT --check
//
// Two rooms of the game, each sent as the game sends it, as KMRP Reverb sent it before HUM-1 and
// HUM-2 (room LF and room rolloff as the game's, 0), with each of the two alone, and as
// K1ReverbRow.h's Apply makes it now; the click 4 m away (its Miles minimum distance, full volume)
// and 16 m away, as K1Miles3D.cpp sets a source (inverse distance clamped, reference 4 m):
// OUT/<case>-<way>-<m>-wet.raw and -dry.raw.
//
//     measure-reverb-rows.exe DLL ROWS OUT --room ROW VOLUME SURFACE ABSORPTION
//
// One room for tools/reverb_room_stats.py: row ROW as KMRP Reverb sends it for a closed room of
// VOLUME m3 and SURFACE m2 that absorbs ABSORPTION m2 (K1ReverbRow.h's FromRoom and Apply), or as
// the game sends it when ABSORPTION is 0; the click 4 m away, as --check: OUT/room-wet.raw and
// room-dry.raw. Prints the reverb FromRoom made: "decay size reflections reverb level after".
#define NOMINMAX
#include <windows.h>

#include "../src/controller-native/K1ReverbRow.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

#define AL_FN(name, ret, ...) using name##Fn = ret(__cdecl*)(__VA_ARGS__); name##Fn name = nullptr;
AL_FN(alcGetProcAddress, void*, void*, const char*)
AL_FN(alcCreateContext, void*, void*, const int*)
AL_FN(alcMakeContextCurrent, char, void*)
AL_FN(alcDestroyContext, void, void*)
AL_FN(alcCloseDevice, char, void*)
AL_FN(alGetProcAddress, void*, const char*)
AL_FN(alGetError, int, void)
AL_FN(alGenSources, void, int, unsigned*)
AL_FN(alDeleteSources, void, int, const unsigned*)
AL_FN(alGenBuffers, void, int, unsigned*)
AL_FN(alDeleteBuffers, void, int, const unsigned*)
AL_FN(alBufferData, void, unsigned, int, const void*, int, int)
AL_FN(alSourcei, void, unsigned, int, int)
AL_FN(alSourcef, void, unsigned, int, float)
AL_FN(alSource3f, void, unsigned, int, float, float, float)
AL_FN(alDistanceModel, void, int)
AL_FN(alSourcePlay, void, unsigned)
#undef AL_FN
using LoopbackOpenFn = void*(__cdecl*)(const char*);
using RenderFn = void(__cdecl*)(void*, void*, int);
struct Guid { unsigned a; unsigned short b, c; unsigned char d[8]; };
using EaxSetFn = int(__cdecl*)(const Guid*, unsigned, unsigned, void*, unsigned);
const Guid kListener = {0xA8FA6882, 0xB476, 0x11D3, {0xBD, 0xB9, 0x00, 0xC0, 0xF0, 0x2D, 0xDF, 0x87}};

constexpr int kRate = 48000;
constexpr int kSeconds = 16;   // the longest row (Hangar) decays 60 dB in 10 s

// ROW as it is sent, with its room level ROOM, or as it is (ROOM 1). DISTANCE 0: the click at the
// listener, OpenAL's defaults; else DISTANCE m in front, inverse distance clamped from 4 m.
bool Render(LoopbackOpenFn open, RenderFn render, const unsigned char* row, std::int32_t room, float distance,
            std::vector<float>& out)
{
    void* device = open(nullptr);
    if (!device) return false;
    const int attrs[] = {0x1990, 0x1501,   // ALC_FORMAT_CHANNELS_SOFT: stereo
                         0x1991, 0x1406,   // ALC_FORMAT_TYPE_SOFT: float
                         0x1007, kRate,    // ALC_FREQUENCY
                         0x1992, 0,        // ALC_HRTF_SOFT: off
                         0};
    void* context = alcCreateContext(device, attrs);
    if (!context || !alcMakeContextCurrent(context)) { alcCloseDevice(device); return false; }
    const auto set = reinterpret_cast<EaxSetFn>(alGetProcAddress("EAXSet"));
    unsigned char p[0x70];
    std::memcpy(p, row, sizeof p);
    if (room != 1) std::memcpy(p + 0x0C, &room, 4);
    bool ok = set && set(&kListener, 1, 0, p, sizeof p) == 0;   // EAXREVERB_ALLPARAMETERS, as SendRoom
    out.assign(static_cast<std::size_t>(kRate) * kSeconds * 2, 0.0f);
    std::vector<float> settle(4800 * 2);
    render(device, settle.data(), 4800);   // the room in place before the click
    unsigned buffer = 0, source = 0;
    const float click[64] = {1.0f};
    alGenBuffers(1, &buffer);
    alBufferData(buffer, 0x10010 /* AL_FORMAT_MONO_FLOAT32 */, click, sizeof click, kRate);
    alGenSources(1, &source);
    alSourcei(source, 0x1009 /* AL_BUFFER */, static_cast<int>(buffer));
    if (distance > 0) {
        alDistanceModel(0xD002);   // AL_INVERSE_DISTANCE_CLAMPED, as al::Open
        alSourcef(source, 0x1020 /* AL_REFERENCE_DISTANCE */, 4.0f);
        alSourcef(source, 0x1023 /* AL_MAX_DISTANCE */, 64.0f);
        alSource3f(source, 0x1004 /* AL_POSITION */, 0.0f, 0.0f, -distance);
    }
    alSourcePlay(source);
    render(device, out.data(), kRate * kSeconds);
    ok = ok && alGetError() == 0;
    alDeleteSources(1, &source);
    alDeleteBuffers(1, &buffer);
    alcMakeContextCurrent(nullptr);
    alcDestroyContext(context);
    alcCloseDevice(device);
    return ok;
}

}  // namespace

int main(int argc, char** argv)
{
    const bool check = argc == 5 && std::strcmp(argv[4], "--check") == 0;
    const bool lf = argc == 7 && std::strcmp(argv[4], "--lf") == 0;
    const bool room = argc == 9 && std::strcmp(argv[4], "--room") == 0;
    if (argc != 4 && !check && !lf && !room) {
        std::fprintf(stderr, "usage: measure-reverb-rows DLL ROWS OUT [--check | --lf ROW ROOMLF | "
                             "--room ROW VOLUME SURFACE ABSORPTION]\n");
        return 2;
    }
    HMODULE dll = LoadLibraryA(argv[1]);
    if (!dll) { std::fprintf(stderr, "cannot load %s\n", argv[1]); return 1; }
#define GET(name) name = reinterpret_cast<name##Fn>(GetProcAddress(dll, #name));
    GET(alcGetProcAddress) GET(alcCreateContext) GET(alcMakeContextCurrent) GET(alcDestroyContext) GET(alcCloseDevice)
    GET(alGetProcAddress) GET(alGetError) GET(alGenSources) GET(alDeleteSources) GET(alGenBuffers) GET(alDeleteBuffers)
    GET(alBufferData) GET(alSourcei) GET(alSourcef) GET(alSource3f) GET(alDistanceModel) GET(alSourcePlay)
#undef GET
    const auto open = reinterpret_cast<LoopbackOpenFn>(alcGetProcAddress(nullptr, "alcLoopbackOpenDeviceSOFT"));
    const auto render = reinterpret_cast<RenderFn>(alcGetProcAddress(nullptr, "alcRenderSamplesSOFT"));
    if (!open || !render) { std::fprintf(stderr, "no ALC_SOFT_loopback\n"); return 1; }

    std::vector<unsigned char> table(24 * 0x70);
    FILE* f = std::fopen(argv[2], "rb");
    if (!f || std::fread(table.data(), 1, table.size(), f) != table.size()) { std::fprintf(stderr, "cannot read %s\n", argv[2]); return 1; }
    std::fclose(f);

    std::vector<float> samples;
    const auto write = [&](const std::string& name) {
        FILE* o = std::fopen((std::string(argv[3]) + "/" + name).c_str(), "wb");
        if (!o) return false;
        std::fwrite(samples.data(), sizeof(float), samples.size(), o);
        std::fclose(o);
        return true;
    };
    if (lf) {
        // One row at room level 0 with room LF ROOMLF (mB), and without reverb: lf-wet.raw, lf-dry.raw.
        const int row = std::atoi(argv[5]);
        const std::int32_t roomLF = std::atoi(argv[6]);
        if (row < 0 || row >= 24) return 2;
        unsigned char p[0x70];
        std::memcpy(p, &table[static_cast<std::size_t>(row) * 0x70], sizeof p);
        std::memcpy(p + 0x14, &roomLF, 4);
        if (!Render(open, render, p, 0, 0.0f, samples) || !write("lf-wet.raw")) return 1;
        if (!Render(open, render, p, -10000, 0.0f, samples) || !write("lf-dry.raw")) return 1;
        return 0;
    }
    if (room) {
        const int row = std::atoi(argv[5]);
        const double volume = std::atof(argv[6]), surface = std::atof(argv[7]), absorption = std::atof(argv[8]);
        if (row < 0 || row >= 24) return 2;
        unsigned char p[0x70];
        std::memcpy(p, &table[static_cast<std::size_t>(row) * 0x70], sizeof p);
        if (absorption > 0) {
            int after = 0;
            const kmrp_reverb::Reverb e = kmrp_reverb::FromRoom(volume, surface, absorption, &after);
            if (!e.valid) return 1;
            kmrp_reverb::Apply(row, e, p);
            std::printf("%.4f %.3f %.4f %.4f %d %d\n", e.decay, e.size, e.reflections, e.reverb, e.level, after);
        }
        if (!Render(open, render, p, 1, 4.0f, samples) || !write("room-wet.raw")) return 1;
        if (!Render(open, render, p, -10000, 4.0f, samples) || !write("room-dry.raw")) return 1;
        return 0;
    }
    if (check) {
        // The two rooms of the maintainer's log (2026-12-07): measure as kmrp-kpm.log gives them.
        struct Case { const char* name; int row; double volume, surface, absorption; };
        const Case cases[] = {{"m02af_01a", 4, 1887, 1360, 111.9}, {"m08aa_10a", 6, 27862, 10653, 780.2}};
        for (const Case& c : cases) {
            const unsigned char* game = &table[static_cast<std::size_t>(c.row) * 0x70];
            unsigned char before[0x70], after[0x70];
            std::memcpy(after, game, sizeof after);
            const kmrp_reverb::Reverb e = kmrp_reverb::FromRoom(c.volume, c.surface, c.absorption);
            kmrp_reverb::Apply(c.row, e, after);
            // The aim without the game's effects level, which these renders leave out (the source's
            // send at 0 mB): the reverb's energy against the direct sound's, in mB.
            std::printf("%s aim %d\n", c.name, e.level - kmrp_reverb::kEffectsLevel);
            std::memcpy(before, after, sizeof before);
            std::memcpy(before + 0x14, game + 0x14, 4);   // room LF as the game's row
            std::memcpy(before + 0x68, game + 0x68, 4);   // room rolloff as the game's row
            unsigned char lfOnly[0x70], rolloffOnly[0x70];
            std::memcpy(lfOnly, after, sizeof lfOnly);
            std::memcpy(lfOnly + 0x68, game + 0x68, 4);
            std::memcpy(rolloffOnly, after, sizeof rolloffOnly);
            std::memcpy(rolloffOnly + 0x14, game + 0x14, 4);
            const struct { const char* name; const unsigned char* row; } ways[] = {
                {"standard", game}, {"before", before}, {"lf-only", lfOnly}, {"rolloff-only", rolloffOnly}, {"after", after}};
            for (const auto& way : ways)
                for (float metres : {4.0f, 16.0f})
                    for (int wet = 1; wet >= 0; --wet) {
                        if (!Render(open, render, way.row, wet ? 1 : -10000, metres, samples)) return 1;
                        const std::string name = std::string(c.name) + "-" + way.name + "-" +
                                                 std::to_string(static_cast<int>(metres)) + (wet ? "-wet.raw" : "-dry.raw");
                        if (!write(name)) return 1;
                    }
            std::printf("%s rendered\n", c.name);
        }
        return 0;
    }
    return 2;
}
