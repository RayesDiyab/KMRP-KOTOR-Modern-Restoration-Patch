// Timings and resource growth of KMRP's 1.6.1 audio code, on the code the module compiles
// (K1ReverbRow.h, K1JobQueue.h, K1WavVoice.h, kmrp-doorway-blend.h, kmrp-roomreverb.c). Synthetic:
// each part alone, in a loop, outside the game; nothing here is the game's frame time.
// Bench-Audio.py builds and runs this: audio-bench.exe [--game FOLDER] [--rows ROWS] [--openal DLL].
#define NOMINMAX   // as the module (K1EngineMemory.h): K1ReverbRow.h uses std::min and std::max
#include <windows.h>
#include <psapi.h>
#include <tlhelp32.h>

extern "C" {
#include "../../macos/tools/kmrp-embedded.h"
}
#include "../../macos/tools/kmrp-doorway-blend.h"
#include "../../macos/tools/kmrp-reverb-map.h"
#include "../../src/controller-native/K1JobQueue.h"
#include "../../src/controller-native/K1ReverbRow.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// The OpenAL calls K1WavVoice.h makes, as K1Miles3D.cpp declares them, and the rest timed here.
namespace al {
constexpr int PITCH = 0x1003, LOOPING = 0x1007, BUFFER = 0x1009, FORMAT_MONO8 = 0x1100, FORMAT_MONO16 = 0x1101,
              FORMAT_STEREO8 = 0x1102, FORMAT_STEREO16 = 0x1103;
#define AL_FN(name, ret, ...) using name##Fn = ret(__cdecl*)(__VA_ARGS__); name##Fn name = nullptr;
AL_FN(alcOpenDevice, void*, const char*)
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
AL_FN(alSourceStop, void, unsigned)
AL_FN(alProcessUpdatesSOFT, void, void)
AL_FN(alDeferUpdatesSOFT, void, void)
#undef AL_FN
}  // namespace al
#include "../../src/controller-native/K1WavVoice.h"

using namespace kmrp_reverb;
using Clock = std::chrono::steady_clock;

static double Ns(Clock::duration d) { return std::chrono::duration<double, std::nano>(d).count(); }
static std::size_t PrivateKb()
{
    PROCESS_MEMORY_COUNTERS_EX c{};
    c.cb = sizeof c;
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c), sizeof c);
    return c.PrivateUsage / 1024;
}
static int Threads()
{
    const HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    THREADENTRY32 t{};
    t.dwSize = sizeof t;
    int n = 0;
    for (BOOL ok = Thread32First(snap, &t); ok; ok = Thread32Next(snap, &t))
        n += t.th32OwnerProcessID == GetCurrentProcessId() ? 1 : 0;
    CloseHandle(snap);
    return n;
}
static DWORD Handles()
{
    DWORD n = 0;
    GetProcessHandleCount(GetCurrentProcess(), &n);
    return n;
}
static void Row(const char* what, const char* result) { std::printf("| %s | %s |\n", what, result); }
template <class... A> static std::string F(const char* format, A... a)
{
    char text[400];
    std::snprintf(text, sizeof text, format, a...);
    return text;
}
static volatile std::uint32_t g_sink;   // keeps the timed work from being optimised away

int main(int argc, char** argv)
{
    std::string game, rowsPath, openal;
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!std::strcmp(argv[i], "--game")) game = argv[i + 1];
        if (!std::strcmp(argv[i], "--rows")) rowsPath = argv[i + 1];
        if (!std::strcmp(argv[i], "--openal")) openal = argv[i + 1];
    }
    unsigned char table[24][0x70] = {};
    bool gameRows = false;
    if (!rowsPath.empty()) {
        if (std::FILE* f = std::fopen(rowsPath.c_str(), "rb")) { gameRows = std::fread(table, 1, sizeof table, f) == sizeof table; std::fclose(f); }
    }
    if (!gameRows)   // a generic row everywhere: echo 0.25, decay 1.49 s
        for (auto& r : table) {
            const float size = 7.5f, diffusion = 1, decay = 1.49f, ratio = 0.83f, one = 1, delay = 0.007f, rdelay = 0.011f,
                        echo = 0.25f, mod = 0.25f, air = -5, hf = 5000, lf = 250;
            const std::int32_t room = -1000, roomHF = -100, refl = -2602, rev = 200;
            const std::uint32_t flags = 0x3F;
            std::memcpy(r + 0x04, &size, 4); std::memcpy(r + 0x08, &diffusion, 4); std::memcpy(r + 0x0C, &room, 4);
            std::memcpy(r + 0x10, &roomHF, 4); std::memcpy(r + 0x18, &decay, 4); std::memcpy(r + 0x1C, &ratio, 4);
            std::memcpy(r + 0x20, &one, 4); std::memcpy(r + 0x24, &refl, 4); std::memcpy(r + 0x28, &delay, 4);
            std::memcpy(r + 0x38, &rev, 4); std::memcpy(r + 0x3C, &rdelay, 4); std::memcpy(r + 0x4C, &echo, 4);
            std::memcpy(r + 0x54, &mod, 4); std::memcpy(r + 0x5C, &air, 4); std::memcpy(r + 0x60, &hf, 4);
            std::memcpy(r + 0x64, &lf, 4); std::memcpy(r + 0x6C, &flags, 4);
        }
    std::printf("Synthetic benchmarks: each part alone in a loop, x86 /O2, this PC; not the game's frame time.\n");
    std::printf("Rows: %s\n\n| What | Result |\n| --- | --- |\n", gameRows ? "the game's own 24" : "synthetic (no game executable)");

    // ---- acoustic processing ----------------------------------------------------------------
    if (!game.empty()) {
        const std::string key = game + "/chitin.key";
        std::vector<int> order(KMRP_REVERB_MAP_ROOMS);
        for (int i = 0; i < KMRP_REVERB_MAP_ROOMS; ++i) order[i] = i;
        std::sort(order.begin(), order.end(), [](int a, int b) {
            return kReverbMapRooms[a].shape.floor_area > kReverbMapRooms[b].shape.floor_area;
        });
        for (int pass = 0; pass < 2; ++pass) {
            double total = 0, worst = 0;
            const char* worstRoom = "";
            int n = 0;
            for (int k = 0; k < 10; ++k) {
                const int i = pass == 0 ? order[k] : order[KMRP_REVERB_MAP_ROOMS / 2 + k];
                for (int repeat = 0; repeat < 3; ++repeat) {
                    KmrpRoomShape s{};
                    const auto t0 = Clock::now();
                    KmrpMeasureRoom(game.c_str(), key.c_str(), kReverbMapRooms[i].room, kReverbMapRooms[i].at, &s);
                    const double ms = Ns(Clock::now() - t0) / 1e6;
                    total += ms;
                    ++n;
                    if (ms > worst) { worst = ms; worstRoom = kReverbMapRooms[i].room; }
                }
            }
            Row(pass == 0 ? "KmrpMeasureRoom, the 10 largest rooms, 3 times each (worker thread, rooms not in the map)"
                          : "KmrpMeasureRoom, 10 middle rooms, 3 times each",
                F("%.2f ms mean, %.2f ms worst (%s)", total / n, worst, worstRoom).c_str());
        }
    } else {
        Row("KmrpMeasureRoom", "not run: no game folder (--game)");
    }
    {
        std::vector<const KmrpRoomShape*> rooms;
        for (const auto& r : kReverbMapRooms) if (r.shape.closed) rooms.push_back(&r.shape);
        const int rounds = 2000;
        const auto t0 = Clock::now();
        for (int k = 0; k < rounds; ++k)
            for (const KmrpRoomShape* s : rooms) {
                int after = 0;
                const Reverb e = FromRoom(s->volume, s->surface, double(s->absorption) + s->openings + k % 7, &after);
                g_sink = g_sink + static_cast<std::uint32_t>(e.level + after);
            }
        Row("FromRoom (a room's reverb from its measure), every closed room of the map",
            F("%.0f ns a room (%zu rooms x %d)", Ns(Clock::now() - t0) / (double(rooms.size()) * rounds), rooms.size(), rounds).c_str());
    }
    {
        // The row as SendRoom gives it: Standard (nothing), the room's own, and four rooms pulled.
        Blend standard, own, four;
        own.own = FromRoom(kReverbMapRooms[0].shape.volume, kReverbMapRooms[0].shape.surface, 50);
        four = own;
        four.pulls = kPullsMost;
        for (int k = 0; k < kPullsMost; ++k) { four.pull[k].type = 1 + k * 3; four.pull[k].reverb = own.own; four.pull[k].weight = 0.12f; }
        const Blend* blends[] = {&standard, &own, &four};
        const char* names[] = {"Adjust, Standard Reverb (the row as the game has it)", "Adjust, KMRP Reverb, one room",
                               "Adjust, KMRP Reverb, four rooms across doorways (the most)"};
        for (int b = 0; b < 3; ++b) {
            const int calls = 2000000;
            unsigned char p[0x70];
            const auto t0 = Clock::now();
            for (int i = 0; i < calls; ++i) {
                const int row = 1 + i % 13;
                std::memcpy(p, table[row], 0x70);
                Adjust(row, *blends[b], &table[0][0], p);
                g_sink = g_sink + p[0x18];
            }
            Row(names[b], F("%.0f ns a row (%d rows)", Ns(Clock::now() - t0) / calls, calls).c_str());
        }
    }

    // ---- doorway blending ---------------------------------------------------------------------
    {
        long calls = 0;
        unsigned seed = 1;
        const auto t0 = Clock::now();
        for (int i = 0; i < KMRP_REVERB_MAP_ROOMS; ++i) {
            const KmrpReverbMapRoomRow* r = &kReverbMapRooms[i];
            if (r->doors <= 0) continue;
            for (int p = 0; p < 200; ++p) {
                seed = seed * 1103515245u + 12345u;
                const float x = r->shape.box[0] + (r->shape.box[1] - r->shape.box[0]) * ((seed >> 8) & 0xFFFF) / 65535.0f;
                seed = seed * 1103515245u + 12345u;
                const float y = r->shape.box[2] + (r->shape.box[3] - r->shape.box[2]) * ((seed >> 8) & 0xFFFF) / 65535.0f;
                KmrpDoorwayPull pulls[4];
                int n = kmrp_doorway_add(&kReverbMapDoorways[r->door], r->doors, -1, x, y, KMRP_DOORWAY_REACH, pulls, 0, 4);
                const int direct = n;
                for (int k = 0; k < direct && i + 1 < KMRP_REVERB_MAP_ROOMS; ++k) {   // one step on, as KmrpAmbientScaleK1
                    const KmrpReverbMapRoomRow* o = &kReverbMapRooms[i + 1];
                    n = kmrp_doorway_add(&kReverbMapDoorways[o->door], o->doors, -1, x, y, KMRP_DOORWAY_REACH, pulls, n, 4);
                }
                kmrp_doorway_normalise(pulls, n);
                g_sink = g_sink + static_cast<std::uint32_t>(n);
                ++calls;
            }
        }
        Row("Doorway blend, own doorways then one step on (KmrpAmbientScaleK1's work), 200 places in every room with doorways",
            F("%.0f ns a call (%ld calls)", Ns(Clock::now() - t0) / calls, calls).c_str());
    }

    // ---- update frequency (a model of Frame and Send at 60 frames a second) -------------------
    {
        // Walking straight through the Enclave side room's doorway (Test-DoorwayBlend's m13aa_02g),
        // 4 m each side, at walking and running speed: the frames whose weight moved more than
        // K1RoomReverb.cpp's kWeightStep (0.03) since the last one sent are the resends.
        const KmrpDoorway side[] = {{{88.2537003f, 56.7946014f}, {94.8177032f, 56.8127022f}, 19}};
        const KmrpDoorway hall[] = {{{94.8177032f, 56.8127022f}, {88.2537003f, 56.7946014f}, 13}};
        for (const float speed : {1.4f, 5.0f}) {
            int frames = 0, sends = 0;
            float sent = -1;
            for (float y = 60.8f; y >= 52.8f; y -= speed / 60.0f, ++frames) {
                KmrpDoorwayPull pulls[4];
                const bool inSide = y >= 56.8f;
                const int n = kmrp_doorway_pulls(inSide ? side : hall, 1, inSide ? 13 : 19, 93.0f, y, KMRP_DOORWAY_REACH, pulls, 4);
                const float w = n ? pulls[0].weight : 0.0f;
                const float sideShare = inSide ? 1.0f - w : w;
                if (sent < 0 || std::fabs(sideShare - sent) > 0.03f) { sent = sideShare; ++sends; }
            }
            Row(F("Room row resent while walking through a doorway at %.1f m/s (60 fps model)", speed).c_str(),
                F("%d sends in %d frames: %.1f a second (each eased by the 500 ms fade)", sends, frames, sends * 60.0 / frames).c_str());
        }
        Row("Other updates (from the code)", "each room's reverb worked out again once a second and on a room change; "
            "OpenAL Soft's deferred updates handed over once a frame, or after 50 ms without one");
    }

    // ---- the measuring thread -----------------------------------------------------------------
    {
        JobQueue& q = *new JobQueue;   // lives for the process, as the module's
        std::atomic<long> ran{0};
        q.Queue([] {});
        while (q.Waiting()) Sleep(1);
        // Three rounds of 1,000,000 jobs queued as fast as the caller can: the first round's
        // memory is the heap holding the longest queue it reached, kept for reuse; growth over
        // the next two would be a leak.
        const int jobs = 1000000;
        std::size_t kb[4] = {PrivateKb()};
        double queueNs = 0, allMs = 0;
        for (int round = 1; round <= 3; ++round) {
            const long start = ran.load();
            const auto t0 = Clock::now();
            for (int i = 0; i < jobs; ++i) q.Queue([&ran] { ++ran; });
            if (round == 1) queueNs = Ns(Clock::now() - t0) / jobs;
            while (ran.load() < start + jobs) Sleep(1);
            if (round == 1) allMs = Ns(Clock::now() - t0) / 1e6;
            Sleep(50);
            kb[round] = PrivateKb();
        }
        Row("Queue on the game's thread (1,000,000 jobs)", F("%.0f ns a call; all run in %.0f ms", queueNs, allMs).c_str());
        Row("Private memory over three rounds of 1,000,000 jobs",
            F("%+lld KB after the first (the heap keeps the longest queue's space), then %+lld KB and %+lld KB",
              static_cast<long long>(kb[1]) - static_cast<long long>(kb[0]), static_cast<long long>(kb[2]) - static_cast<long long>(kb[1]),
              static_cast<long long>(kb[3]) - static_cast<long long>(kb[2])).c_str());
        std::vector<double> waits;
        for (int i = 0; i < 2000; ++i) {
            std::atomic<bool> done{false};
            Clock::time_point started;
            const auto queued = Clock::now();
            q.Queue([&] { started = Clock::now(); done = true; });
            while (!done) std::this_thread::yield();
            waits.push_back(Ns(started - queued) / 1000.0);
        }
        std::sort(waits.begin(), waits.end());
        Row("From queued to running, the thread idle (2,000 jobs)",
            F("%.0f us median, %.0f us at 99%%, %.0f us most", waits[1000], waits[1980], waits.back()).c_str());
    }

    // ---- OpenAL Soft: updates, loads and resources ---------------------------------------------
    HMODULE dll = openal.empty() ? nullptr : LoadLibraryA(openal.c_str());
    if (!dll) {
        Row("OpenAL Soft", "not run: no soft_oal.dll (--openal)");
        return 0;
    }
#define GET(name) al::name = reinterpret_cast<al::name##Fn>(GetProcAddress(dll, #name));
    GET(alcOpenDevice) GET(alcCreateContext) GET(alcMakeContextCurrent) GET(alcDestroyContext) GET(alcCloseDevice)
    GET(alGetProcAddress) GET(alGetError) GET(alGenSources) GET(alDeleteSources) GET(alGenBuffers) GET(alDeleteBuffers)
    GET(alBufferData) GET(alSourcei) GET(alSourcef) GET(alSourceStop) GET(alProcessUpdatesSOFT) GET(alDeferUpdatesSOFT)
#undef GET
    struct Guid { unsigned a; unsigned short b, c; unsigned char d[8]; };
    const Guid listener = {0xA8FA6882, 0xB476, 0x11D3, {0xBD, 0xB9, 0x00, 0xC0, 0xF0, 0x2D, 0xDF, 0x87}};
    using EaxSetFn = int(__cdecl*)(const Guid*, unsigned, unsigned, void*, unsigned);
    // Open and close as al::Open and al::Close do (device, context, one EAX room), 100 times.
    {
        // Counted from after the first cycle (OpenAL Soft's one-time set-up), and again after 50
        // more: growth that continues is a leak, a step at the start is not.
        int threads0 = 0, threads50 = 0;
        DWORD handles0 = 0, handles50 = 0;
        std::size_t kb0 = 0, kb50 = 0;
        double openMs = 0;
        const int cycles = 100;
        for (int i = 0; i <= cycles; ++i) {
            const auto t0 = Clock::now();
            void* device = al::alcOpenDevice(nullptr);
            void* context = device ? al::alcCreateContext(device, nullptr) : nullptr;
            if (!context || !al::alcMakeContextCurrent(context)) { Row("OpenAL Soft", "no null output"); return 1; }
            const auto set = reinterpret_cast<EaxSetFn>(al::alGetProcAddress("EAXSet"));
            unsigned generic = 0;
            if (!set || set(&listener, 2, 0, &generic, 4)) { Row("OpenAL Soft", "EAX room refused"); return 1; }
            if (i) openMs += Ns(Clock::now() - t0) / 1e6;
            al::alcMakeContextCurrent(nullptr);
            al::alcDestroyContext(context);
            al::alcCloseDevice(device);
            if (i == 0) { kb0 = PrivateKb(); threads0 = Threads(); handles0 = Handles(); }
            if (i == 50) { kb50 = PrivateKb(); threads50 = Threads(); handles50 = Handles(); }
        }
        Row("OpenAL Soft device opened and closed as KMRP does (EAX Off and On again), 100 times",
            F("%.1f ms an open; from the 1st to the 51st close: threads %+d, handles %+ld, memory %+lld KB; "
              "from the 51st to the 101st: threads %+d, handles %+ld, memory %+lld KB", openMs / cycles,
              threads50 - threads0, static_cast<long>(handles50) - static_cast<long>(handles0),
              static_cast<long long>(kb50) - static_cast<long long>(kb0), Threads() - threads50,
              static_cast<long>(Handles()) - static_cast<long>(handles50),
              static_cast<long long>(PrivateKb()) - static_cast<long long>(kb50)).c_str());
    }
    void* device = al::alcOpenDevice(nullptr);
    void* context = al::alcCreateContext(device, nullptr);
    al::alcMakeContextCurrent(context);
    const auto set = reinterpret_cast<EaxSetFn>(al::alGetProcAddress("EAXSet"));
    {
        const int calls = 20000;
        unsigned char p[0x70];
        const auto t0 = Clock::now();
        for (int i = 0; i < calls; ++i) {
            std::memcpy(p, table[1 + i % 13], 0x70);
            set(&listener, 1, 0, p, 0x70);   // EAXREVERB_ALLPARAMETERS, as SendRoom
        }
        Row("EAXSet of a whole room row (SendRoom: each resend, each fade step)", F("%.1f us a call", Ns(Clock::now() - t0) / calls / 1000).c_str());
        al::alDeferUpdatesSOFT();
        const auto t1 = Clock::now();
        for (int i = 0; i < calls; ++i) { set(&listener, 1, 0, p, 0x70); al::alProcessUpdatesSOFT(); al::alDeferUpdatesSOFT(); }
        Row("The same deferred, with the once-a-frame hand-over (al::Process)", F("%.1f us a frame", Ns(Clock::now() - t1) / calls / 1000).c_str());
    }
    {
        struct Voice { unsigned source = 0, buffer = 0; std::uint32_t rate = 0; } v;
        al::alGenSources(1, &v.source);
        const std::uint32_t frames = 22050, bytes = frames * 2;   // one second, 22,050 Hz mono 16 bit
        std::vector<unsigned char> wav(44 + bytes);
        auto u32 = [&](std::size_t at, std::uint32_t x) { std::memcpy(&wav[at], &x, 4); };
        auto u16 = [&](std::size_t at, std::uint16_t x) { std::memcpy(&wav[at], &x, 2); };
        std::memcpy(&wav[0], "RIFF", 4); u32(4, 36 + bytes); std::memcpy(&wav[8], "WAVE", 4); std::memcpy(&wav[12], "fmt ", 4);
        u32(16, 16); u16(20, 1); u16(22, 1); u32(24, 22050); u32(28, 44100); u16(32, 2); u16(34, 16);
        std::memcpy(&wav[36], "data", 4); u32(40, bytes);
        char what[120];
        kmrp_wav_voice::LoadWav(v, wav.data(), what);
        const std::size_t kb0 = PrivateKb();
        const DWORD h0 = Handles();
        const int loads = 20000;
        const auto t0 = Clock::now();
        for (int i = 0; i < loads; ++i) kmrp_wav_voice::LoadWav(v, wav.data(), what);
        Row("LoadWav of a 1 s sound into a voice (the game's set_file)",
            F("%.1f us a load; after 20,000: private memory %+lld KB, handles %+ld", Ns(Clock::now() - t0) / loads / 1000,
              static_cast<long long>(PrivateKb()) - static_cast<long long>(kb0), static_cast<long>(Handles()) - static_cast<long>(h0)).c_str());
        kmrp_wav_voice::Unload(v);
        al::alDeleteSources(1, &v.source);
    }
    al::alcMakeContextCurrent(nullptr);
    al::alcDestroyContext(context);
    al::alcCloseDevice(device);
    return 0;
}
