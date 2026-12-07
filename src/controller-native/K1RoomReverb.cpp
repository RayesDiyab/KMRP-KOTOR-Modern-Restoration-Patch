// KMRP Reverb: each room's reverb worked out from the room itself (docs/eax-openal-soft.md,
// section 9). The maintainer, 2026-12-07: "the amount of stuff in the room also affects the echo
// like in real life", bigger things more than smaller ones; "account for different materials";
// "only live calculate whatever is movable"; "a map of things that it reads from directly".
//
// The game gives every room one of 24 EAX presets by type (the area file's EnvAudio), so a
// small and a big hallway sound the same (measured on the Dantooine Enclave, 2026-12-07). With
// KMRP Reverb, the preset the game sends for an indoor room keeps its character (its levels, its
// high and low frequencies, its diffusion) and takes from the room:
//   decay time         Sabine's T60 = 0.161 V / A
//   environment size   the cube root of V, in metres
//   reflections delay  the mean free path 4V/S over the speed of sound, and the late reverb
//                      half as long again
//   reverb level       10 log10(85 m2 / A) against the direct sound, the reverberant sound
//                      being 4/A of the source's: as loud as the direct sound in the middle
//                      room of the game, louder and shorter in a small bare room, quieter and
//                      longer in a big or soft one (see kMiddleAbsorption)
// A is the room's surfaces, each by its material, its doorways into other rooms (which keep
// none of the sound), and the things in it:
//   the room       from the map, kmrp-reverb-map.h: every room of the game measured from its
//                  own files beforehand (macos/tools/kmrp-roomreverb.c). A room whose model or
//                  walkmesh the player's Override replaces, or one the map lacks, is measured
//                  here instead, once, on a worker thread.
//   a placeable    its model's faces by material (placeables.2da's label first), from the map
//                  by model name, else measured once. Placeables do not move, so the area's are
//                  listed once when it is entered, and each room's sum is made once.
//   a creature     the one thing that moves, so counted once a second: 0.5 m2 for a person
//                  (hit radius 0.25 m), growing with the square of its hit radius: a Hutt (1 m)
//                  8 m2, a probe droid (0.2 m) 0.3 m2.
//
// Indoor presets only (1 to 13 and 21, padded cell to stone corridor and sewer pipe); 0 (the
// game's "none": it sends those rooms dry) and the outdoor ones are left as the game sends them,
// as is a room without a ceiling over a quarter of its floor (a courtyard under an overhang).
//
// At doorways (the maintainer, 2026-12-07: a 4 m blend, the ambience and the reverb, both part of
// KMRP Reverb): within 4 m of a doorway the room across it is mixed in, half at the doorway
// (kmrp-doorway-blend.h; the doorways from the map, or the walkmesh when Override has it). The
// ambience's volume is set by the hook at 0x005EE8D8 (KmrpAmbientScaleK1) in place of the game's
// own call, so the engine's one-second easing stays; the reverb rows of the room and the rooms
// across are mixed field by field as they are sent (KmrpRoomReverbAdjustK1), an outdoor
// neighbour bringing the game's own row in.
//
// Engine facts (GOG 1.03, read 2026-12-07): CClientExoAppInternal::UpdateRoom (0x005EE860)
// passes the room record's type (+0x30) to CExoSound::SetDesiredEnvironment at 0x005EE8D3, with
// the record in esi: its position at +0x04, its model's name at +0x20. The server's module
// (0x004B14F0 on the server's internal) and its area (0x004C30F0) list the area's objects at
// +0x190 (ids, count); CServerExoApp::GetGameObject (0x004AE750) gives each: its type byte at
// +0x08 (5 creature, 9 placeable), its position at +0x90; a creature's hit radius at [+0x340]+4
// (set from appearance.2da's hitradius, 0x004ED721), a placeable's placeables.2da row at +0x230.
#include "K1RoomReverb.h"
#include "K1EngineAddresses.h"
#include "K1EngineMemory.h"
#include "K1Miles3D.h"
#include "K1ResourceFolder.h"
#include "K1RuntimeEngine.h"
#include "KmrpOptions.h"
#include "../../macos/tools/kmrp-embedded.h"
#include "../../macos/tools/kmrp-doorway-blend.h"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

// ---- the measuring thread -------------------------------------------------------------------

std::mutex g_lock;   // the measurements, which the worker and the game's thread share
// The jobs, under a lock of their own: jobs are queued with g_lock held, and a job takes
// g_lock only after the queue's is let go.
std::mutex g_jobLock;
std::condition_variable g_wake;
std::deque<std::function<void()>> g_jobs;
bool g_working = false;

void Worker()
{
    for (;;) {
        std::function<void()> job;
        {
            std::unique_lock<std::mutex> lock(g_jobLock);
            g_wake.wait(lock, [] { return !g_jobs.empty(); });
            job = std::move(g_jobs.front());
            g_jobs.pop_front();
        }
        try { job(); } catch (...) {}
    }
}
void Queue(std::function<void()> job)
{
    {
        std::lock_guard<std::mutex> lock(g_jobLock);
        g_jobs.push_back(std::move(job));
        // Counted as started only once it is: a thread that cannot be made leaves the job queued
        // and the next Queue tries again, and nothing is thrown into the game's call
        // (docs/audio-audit-1.6.1.md, RV-4). Until then the room keeps the game's own reverb.
        if (!g_working) {
            try {
                std::thread(Worker).detach();
                g_working = true;
            } catch (...) {
            }
        }
    }
    g_wake.notify_one();
}

struct Paths { std::string game, key; };
const Paths& GamePaths()
{
    static Paths paths = [] {
        Paths p;
        wchar_t folder[MAX_PATH], key[MAX_PATH];
        if (KmrpGameFolder(folder) && KmrpGamePath(key, L"chitin.key")) {
            p.game = KmrpUtf8PathK1(folder);
            p.key = KmrpUtf8PathK1(key);
        }
        return p;
    }();
    return paths;
}

// True when the player's Override has RESREF.EXT: then it is measured, not taken from the map.
bool InOverride(const std::string& resref, const wchar_t* extension)
{
    wchar_t path[MAX_PATH];
    std::wstring name = L"Override\\";
    for (char c : resref) name += static_cast<wchar_t>(static_cast<unsigned char>(c));
    name += L".";
    name += extension;
    if (!KmrpGamePath(path, name.c_str())) return false;
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

void Log(const char* text)
{
    char line[320];
    std::snprintf(line, sizeof line, "[KMRP] reverb: %s", text);
    KmrpRuntimeLog(line);
}

// A room by its model's name and place: being measured, or its shape.
struct Measured { bool done = false; bool read = false; KmrpRoomShape shape{}; };
std::map<std::string, Measured> g_rooms;

// placeables.2da's rows and what each absorbs, m2: below 0 not known (yet).
bool g_tableAsked = false;
std::vector<KmrpPlaceableRow> g_rows;
std::vector<float> g_rowAbsorption;
std::map<std::string, float> g_modelAbsorption;   // measured here: -1 being measured, -2 unreadable
bool g_absorptionArrived = false;                 // a measured model came in: sum the room again

void ShapeLine(const char* name, const char* from, const KmrpRoomShape& s, char* line, std::size_t size)
{
    if (!s.closed)
        std::snprintf(line, size, "%s (%s): open (a ceiling over %.0f%% of its %.0f m2); the game's reverb", name, from,
                      s.cover * 100, s.floor_area);
    else
        std::snprintf(line, size,
                      "%s (%s): %.0f m2, %.1f m high, %.0f m3, %s floor, %s walls, surfaces absorb %.1f m2 of %.0f, "
                      "doorways %.1f m2; T60 empty %.2f s",
                      name, from, s.floor_area, s.height, s.volume, KmrpReverbMaterialName(s.floor),
                      KmrpReverbMaterialName(s.wall), s.absorption, s.surface, s.openings,
                      0.161 * s.volume / (s.absorption + s.openings));
}

// ---- the room the game is in (the hook) -----------------------------------------------------

struct Room { char name[17] = {}; float at[3] = {}; int type = -1; };
Room g_room;              // as the hook last saw it (the game's thread)
bool g_roomChanged = false;

std::string Key(const Room& r)
{
    char key[80];
    std::snprintf(key, sizeof key, "%s@%.1f,%.1f,%.1f", r.name, r.at[0], r.at[1], r.at[2]);
    return key;
}

// ---- what is sent ---------------------------------------------------------------------------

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
std::mutex g_sentLock;   // the reverb the sound thread reads (KmrpRoomReverbAdjustK1)
Blend g_sent;

bool g_chosen = true;
bool g_chosenRead = false;
long g_choiceVersion = 0;

bool Indoor(int type) { return (type >= 1 && type <= 13) || type == 21; }

bool IniPath(wchar_t (&path)[MAX_PATH]) { return KmrpGamePath(path, L"swkotor.ini"); }

void* ClientApp()   // [[0x007A39FC]+4], CClientExoApp
{
    void* const root = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    if (!IsReadableK1(root, 8)) return nullptr;
    void* const app = At<void*>(root, 4);
    return IsReadableK1(app, 8) ? app : nullptr;
}

void* ServerArea(void*& server)
{
    void* const root = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    if (!IsReadableK1(root, 12)) return nullptr;
    server = At<void*>(root, 8);
    if (!IsReadableK1(server, 8)) return nullptr;
    void* const internal = At<void*>(server, 4);
    if (!IsReadableK1(internal, 4)) return nullptr;
    void* const module = EngineFn<void*(__thiscall*)(void*)>(0x004B14F0)(internal);
    if (!module) return nullptr;
    void* const area = EngineFn<void*(__thiscall*)(void*)>(0x004C30F0)(module);
    return IsReadableK1(area, 0x19C) ? area : nullptr;
}

// What placeables.2da's row ROW absorbs, m2; 0 while it is being measured.
float RowAbsorption(int row)
{
    if (row < 0 || row >= static_cast<int>(g_rows.size())) return 0;
    if (g_rowAbsorption[row] >= 0) return g_rowAbsorption[row];
    std::string model = g_rows[row].model;
    for (char& c : model) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (model.empty()) { g_rowAbsorption[row] = 0; return 0; }
    if (!InOverride(model, L"mdl")) {
        const double mapped = KmrpReverbMapModel(model.c_str(), nullptr);
        if (mapped >= 0) { g_rowAbsorption[row] = static_cast<float>(mapped); return g_rowAbsorption[row]; }
    }
    const auto found = g_modelAbsorption.find(model);
    if (found != g_modelAbsorption.end()) {
        if (found->second == -1) return 0;            // being measured
        g_rowAbsorption[row] = found->second < 0 ? 0 : found->second;
        return g_rowAbsorption[row];
    }
    g_modelAbsorption[model] = -1;
    const std::string label = g_rows[row].label;
    Queue([model, label] {
        const Paths& p = GamePaths();
        int material = 0;
        const double a = KmrpPlaceableAbsorption(p.game.c_str(), p.key.c_str(), model.c_str(), label.c_str(), &material);
        char line[200];
        std::snprintf(line, sizeof line, "%s (measured): %s, absorbs %.2f m2", model.c_str(),
                      KmrpReverbMaterialName(material), a);
        Log(line);
        std::lock_guard<std::mutex> lock(g_lock);
        g_modelAbsorption[model] = a < 0 ? -2.0f : static_cast<float>(std::min(a, 100.0));
        g_absorptionArrived = true;
    });
    return 0;
}

// ---- the things in the area -----------------------------------------------------------------

struct Placed { float x, y, z; int row; };
void* g_listedArea = nullptr;        // the area whose placeables are listed
std::vector<Placed> g_placeables;    // listed once an area, as they do not move
struct Still { double absorption = 0; int count = 0; };
std::map<std::string, Still> g_still;   // each room's placeables, by room key, summed once

bool Inside(const KmrpRoomShape& s, float x, float y, float z)
{
    return x >= s.box[0] && x <= s.box[1] && y >= s.box[2] && y <= s.box[3] && z >= s.floor_z - 1.5f &&
           z <= s.ceiling + 1.0f;
}

// Lists the area's placeables when the area is a new one; the creatures in the room's box every
// time: their absorption, m2, and how many.
double Creatures(const KmrpRoomShape& s, int& count)
{
    count = 0;
    void* server = nullptr;
    void* const area = ServerArea(server);
    if (!area) return 0;
    const unsigned* ids = At<unsigned*>(area, 0x190);
    const int n = At<int>(area, 0x194);
    if (n <= 0 || n > 65536 || !IsReadableK1(ids, static_cast<std::size_t>(n) * 4)) return 0;
    const bool listing = area != g_listedArea;
    if (listing) {
        g_listedArea = area;
        g_placeables.clear();
        g_still.clear();
    }
    using Get = void*(__thiscall*)(void*, unsigned);
    double total = 0;
    std::size_t seen = 0;   // the area's placeables now
    for (int i = 0; i < n; ++i) {
        void* const object = EngineFn<Get>(0x004AE750)(server, ids[i]);
        if (!IsReadableK1(object, 0x344)) continue;
        const unsigned char type = At<unsigned char>(object, 0x08);
        const float x = At<float>(object, 0x90), y = At<float>(object, 0x94), z = At<float>(object, 0x98);
        if (type == 9) {
            ++seen;
            if (listing) g_placeables.push_back(Placed{ x, y, z, At<unsigned char>(object, 0x230) });
            continue;
        }
        if (type != 5 || !Inside(s, x, y, z)) continue;
        void* const follow = At<void*>(object, 0x340);
        float r = IsReadableK1(follow, 8) ? At<float>(follow, 4) : 0.25f;
        if (!(r > 0.1f)) r = 0.1f;
        if (r > 3.0f) r = 3.0f;
        total += 0.5 * (r / 0.25) * (r / 0.25);
        ++count;
    }
    if (listing && KmrpDebugLogs()) {
        char line[120];
        std::snprintf(line, sizeof line, "a new area: %d placeables listed once", static_cast<int>(g_placeables.size()));
        Log(line);
    }
    // The area's placeables are not the list's: listed while the area was still being made
    // (a loading screen), a new area at the old one's address, or a script that made or destroyed
    // one. Listed again on the next count (docs/audio-audit-1.6.1.md, RV-3); the scan above
    // visits every object anyway, so this costs nothing.
    if (!listing && seen != g_placeables.size()) g_listedArea = nullptr;
    return total;
}

// The placeables in the room: summed once a room (all again when a measured model comes in).
double Placeables(const KmrpRoomShape& s, const std::string& key, int& count)
{
    if (g_absorptionArrived) {
        g_absorptionArrived = false;
        g_still.clear();
    }
    const auto found = g_still.find(key);
    if (found != g_still.end()) { count = found->second.count; return found->second.absorption; }
    Still sum;
    for (const Placed& p : g_placeables)
        if (Inside(s, p.x, p.y, p.z)) {
            sum.absorption += RowAbsorption(p.row);
            ++sum.count;
        }
    g_still[key] = sum;
    count = sum.count;
    return sum.absorption;
}

bool Differs(float a, float b) { return std::fabs(a - b) > 0.02f * std::max(std::fabs(a), std::fabs(b)) + 1e-4f; }

bool Differs(const Reverb& a, const Reverb& b)
{
    return a.valid != b.valid ||
           (a.valid && (Differs(a.decay, b.decay) || Differs(a.size, b.size) || Differs(a.reflections, b.reflections) ||
                        std::abs(a.level - b.level) > 20));
}

// A weight moved by more than this is sent again: about ten times a second walking through a
// doorway, each eased by the half-second fade (K1Miles3D.cpp).
constexpr float kWeightStep = 0.03f;

void Send(const Blend& next)
{
    bool changed;
    {
        std::lock_guard<std::mutex> lock(g_sentLock);
        changed = Differs(next.own, g_sent.own) || next.pulls != g_sent.pulls;
        for (int k = 0; k < next.pulls && !changed; ++k)
            changed = next.pull[k].type != g_sent.pull[k].type || Differs(next.pull[k].reverb, g_sent.pull[k].reverb) ||
                      std::fabs(next.pull[k].weight - g_sent.pull[k].weight) > kWeightStep;
        if (changed) g_sent = next;
    }
    if (changed) KmrpMilesResendRoomK1();   // outside the lock: it takes the sound's own
}

}  // namespace

extern "C" void __cdecl KmrpReverbRoomK1(void* room)
{
    if (!IsReadableK1(room, 0x48)) return;
    const char* name = static_cast<const char*>(room) + 0x20;
    const float* at = reinterpret_cast<const float*>(static_cast<char*>(room) + 4);
    const int type = At<int>(room, 0x30);
    if (!std::strncmp(g_room.name, name, 16) && g_room.type == type && g_room.at[0] == at[0] && g_room.at[1] == at[1] &&
        g_room.at[2] == at[2])
        return;
    std::memcpy(g_room.name, name, 16);
    g_room.name[16] = 0;
    for (char& c : g_room.name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    std::memcpy(g_room.at, at, sizeof g_room.at);
    g_room.type = type;
    g_roomChanged = true;
}

namespace {

// ---- the blend at doorways (kmrp-doorway-blend.h; docs/eax-openal-soft.md, section 9.4) ---------

// A room record of the area: its model's name (+0x20), its place (+0x04), its preset type (+0x30).
Room RoomOf(const void* record)
{
    Room r;
    std::memcpy(r.name, static_cast<const char*>(record) + 0x20, 16);
    r.name[16] = 0;
    for (char& c : r.name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    std::memcpy(r.at, static_cast<const char*>(record) + 4, sizeof r.at);
    r.type = At<int>(record, 0x30);
    return r;
}

// The client's area's room records, in the layout's order: [area+0x260] (CSWCArea::GetRoom,
// 0x006054F0), 0x48 bytes each, made with new[] (freed at 0x006087F5), so their count is the
// dword before them. The area is [[CClientExoAppInternal+0x18]+0x48], as UpdateRoom has it.
bool RoomRecords(unsigned char*& first, int& count)
{
    void* const app = ClientApp();
    if (!app) return false;
    void* const internal = At<void*>(app, 4);
    if (!IsReadableK1(internal, 0x1C)) return false;
    void* const holder = At<void*>(internal, 0x18);
    if (!IsReadableK1(holder, 0x4C)) return false;
    void* const area = At<void*>(holder, 0x48);
    if (!IsReadableK1(area, 0x264)) return false;
    first = At<unsigned char*>(area, 0x260);
    if (!first || !IsReadableK1(first - 4, 4)) return false;
    count = At<int>(first, -4);
    return count > 0 && count <= 4096 && IsReadableK1(first, static_cast<std::size_t>(count) * 0x48);
}

// A room's doorways: from the map, else (Override has its walkmesh, or the map lacks it) measured
// once on the worker; null until known. g_lock held.
struct Doors { bool done = false; std::vector<KmrpDoorway> list; };
std::map<std::string, Doors> g_doors;
const std::vector<KmrpDoorway>* DoorwaysOf(const Room& room, const std::string& key)
{
    auto found = g_doors.find(key);
    if (found == g_doors.end()) {
        Doors d;
        const KmrpDoorway* mapped = nullptr;
        const int n = InOverride(room.name, L"wok") ? -1 : KmrpReverbMapDoorways(room.name, room.at, &mapped);
        if (n >= 0) {
            d.done = true;
            d.list.assign(mapped, mapped + n);
        } else {
            Queue([room, key] {
                const Paths& p = GamePaths();
                KmrpDoorway measured[256];
                const int got = KmrpMeasureDoorways(p.game.c_str(), p.key.c_str(), room.name, measured, 256);
                {
                    std::lock_guard<std::mutex> lock(g_lock);
                    Doors& doors = g_doors[key];
                    doors.done = true;
                    if (got > 0) doors.list.assign(measured, measured + got);
                }
                char line[160];
                std::snprintf(line, sizeof line, "%s (measured): %d doorways", room.name, got);
                Log(line);
            });
        }
        found = g_doors.emplace(key, std::move(d)).first;
    }
    return found->second.done ? &found->second.list : nullptr;
}

// The room's doorways with those it lacks added from the other side: 115 of the map's doorways
// have no doorway back in the room across (its walkmesh edge there has no transition), and with
// the blend seen from one side only, the step through such a doorway would move it from half to
// nothing at once. A doorway of another room of the area into this one (its transition is this
// record's index) is taken as this room's into that one, unless this room has one into it.
// Worked out once every room of the area is known (null until then); keyed by the room and its
// place in the layout. g_lock held.
std::map<std::string, std::vector<KmrpDoorway>> g_withBack;
const std::vector<KmrpDoorway>* DoorwaysBothWays(const unsigned char* first, int count, int self,
                                                 const std::vector<KmrpDoorway>& own, const std::string& key)
{
    char where[24];
    std::snprintf(where, sizeof where, "#%d/%d", self, count);
    const std::string full = key + where;
    const auto found = g_withBack.find(full);
    if (found != g_withBack.end()) return &found->second;
    std::vector<KmrpDoorway> all(own);
    for (int j = 0; j < count; ++j) {
        if (j == self) continue;
        const Room other = RoomOf(first + static_cast<std::size_t>(j) * 0x48);
        const std::vector<KmrpDoorway>* theirs = DoorwaysOf(other, Key(other));
        if (!theirs) return nullptr;   // still being measured
        bool has = false;
        for (const KmrpDoorway& d : own) has = has || d.to == j;
        if (has) continue;
        for (const KmrpDoorway& d : *theirs)
            if (d.to == self) {
                KmrpDoorway back = d;
                back.to = j;
                all.push_back(back);
            }
    }
    return &g_withBack.emplace(full, std::move(all)).first->second;
}

constexpr std::uintptr_t K1_SET_DESIRED_AMBIENT_SCALE = 0x005D6480;   // CExoSound::SetDesiredAmbientScale(float)

// How often a moving blend may give the game a new ambience volume. The sound update (0x005D9590)
// eases its volume (+0x14) toward the desired one (+0x24) and sets the ambient sounds to it
// (0x005DA0C8, 0x005DA451) only when it differs from where the easing started (+0x18); a frame on
// which the desired volume changed puts the start at the volume, so a value changed every frame
// (as the blend is, walking) was never heard until the walk stopped, and then at once. Sent at
// most this often, the frames between carry the easing to the sounds.
constexpr DWORD kAmbientSendGapMs = 150;

// The rooms across the doorways near the player, as the ambience hook last found them.
struct Near { Room room; float weight; };
Near g_near[kPullsMost];
int g_nearCount = 0;

}  // namespace

// CClientExoAppInternal::UpdateRoom's call that sets the ambience to the room's own volume
// (0x005EE8D8: fld [esi+0x34], then CExoSound::SetDesiredAmbientScale, 0x005D6480, which stores
// it at [[K1_EXO_SOUND]]+0x24 for the sound update to ease to over about a second). KPM skips those
// instructions and goes on at the function's end (0x005EE8EA, pop esi): this makes the call
// itself, with the room's own volume, or with KMRP Reverb on, the blend of it and the rooms
// across the doorways near WHERE (the position UpdateRoom was given, the player's; [esp+0xC]).
// Always 1, for the consumed exit: the call has been made.
namespace {
int AmbientScale(void* record, void** where);
}

extern "C" int __cdecl KmrpAmbientScaleK1(void* record, void** where)
{
    // Nothing thrown into the game (an allocation that fails in a std container): the game's own
    // call is made instead (docs/audio-audit-1.6.1.md, RV-5).
    try {
        return AmbientScale(record, where);
    } catch (...) {
        g_nearCount = 0;
        if (IsReadableK1(record, 0x48)) {
            void* const sound = *reinterpret_cast<void**>(K1_EXO_SOUND);
            if (IsReadableK1(sound, 4))
                EngineFn<void(__thiscall*)(void*, float)>(K1_SET_DESIRED_AMBIENT_SCALE)(sound, At<float>(record, 0x34));
        }
        return 1;
    }
}

namespace {
int AmbientScale(void* record, void** where)
{
    g_nearCount = 0;
    if (!IsReadableK1(record, 0x48)) return 1;
    float scale = At<float>(record, 0x34);
    unsigned char* first = nullptr;
    int count = 0;
    bool blended = false;
    const float* at = where && IsReadableK1(where, 4) ? static_cast<const float*>(*where) : nullptr;
    if (KmrpRoomReverbChosenK1() && KmrpMilesEaxReadyK1() && at && IsReadableK1(at, 12) && RoomRecords(first, count)) {
        const std::ptrdiff_t offset = static_cast<unsigned char*>(record) - first;
        if (offset >= 0 && offset % 0x48 == 0 && offset / 0x48 < count) {
            blended = true;
            const Room room = RoomOf(record);
            const int self = static_cast<int>(offset / 0x48);
            KmrpDoorwayPull pulls[kPullsMost];
            int n = 0;
            {
                std::lock_guard<std::mutex> lock(g_lock);
                const std::string key = Key(room);
                const std::vector<KmrpDoorway>* doors = DoorwaysOf(room, key);
                if (doors) {
                    const std::vector<KmrpDoorway>* both = DoorwaysBothWays(first, count, self, *doors, key);
                    if (both) doors = both;
                    n = kmrp_doorway_add(doors->data(), static_cast<int>(doors->size()), self, at[0], at[1],
                                         KMRP_DOORWAY_REACH, pulls, 0, kPullsMost);
                    // One step on: the doorways of each room pulled, for a third room at a corner
                    // (kmrp-doorway-blend.h; docs/audio-audit-1.6.1.md, RV-1).
                    int across[kPullsMost];
                    const int direct = n;
                    for (int k = 0; k < direct; ++k) across[k] = pulls[k].room;
                    for (int k = 0; k < direct; ++k) {
                        if (across[k] < 0 || across[k] >= count) continue;
                        const Room other = RoomOf(first + static_cast<std::size_t>(across[k]) * 0x48);
                        const std::string otherKey = Key(other);
                        const std::vector<KmrpDoorway>* theirs = DoorwaysOf(other, otherKey);
                        if (!theirs) continue;
                        const std::vector<KmrpDoorway>* theirsBoth = DoorwaysBothWays(first, count, across[k], *theirs, otherKey);
                        if (theirsBoth) theirs = theirsBoth;
                        n = kmrp_doorway_add(theirs->data(), static_cast<int>(theirs->size()), self, at[0], at[1],
                                             KMRP_DOORWAY_REACH, pulls, n, kPullsMost);
                    }
                    kmrp_doorway_normalise(pulls, n);
                }
            }
            float mixed = scale, left = 1.0f;
            for (int k = 0; k < n; ++k) {
                if (pulls[k].room < 0 || pulls[k].room >= count) continue;
                const unsigned char* across = first + static_cast<std::size_t>(pulls[k].room) * 0x48;
                mixed += pulls[k].weight * At<float>(across, 0x34);
                left -= pulls[k].weight;
                g_near[g_nearCount++] = Near{ RoomOf(across), pulls[k].weight };
            }
            scale = mixed - (1.0f - left) * scale;   // the room's own weighs what is left
        }
    }
    void* const sound = *reinterpret_cast<void**>(K1_EXO_SOUND);
    if (!IsReadableK1(sound, 4)) return 1;
    // The value the game holds (CExoSound's internal object, +0x24); the same is not sent again.
    // Without the blend (Standard Reverb) the room's own volume is sent at once, as the game does.
    void* const inner = *static_cast<void**>(sound);
    static DWORD sentAt = 0;
    const DWORD now = GetTickCount();
    if (IsReadableK1(inner, 0x28)) {
        if (At<float>(inner, 0x24) == scale) return 1;
        if (blended && now - sentAt < kAmbientSendGapMs) return 1;
    }
    sentAt = now;
    EngineFn<void(__thiscall*)(void*, float)>(K1_SET_DESIRED_AMBIENT_SCALE)(sound, scale);
    return 1;
}
}  // namespace

bool KmrpRoomReverbChosenK1()
{
    if (!g_chosenRead) {
        g_chosenRead = true;
        wchar_t ini[MAX_PATH];
        // Read as text: only a number reads as one, 0 for Standard; anything else (an empty
        // or mistyped value) is the default, KMRP (UI-6; GetPrivateProfileInt read it as 0).
        wchar_t value[32] = L"";
        if (IniPath(ini)) GetPrivateProfileStringW(L"KMRP Sound", L"Reverb", L"", value, 32, ini);
        wchar_t* end = nullptr;
        const long number = std::wcstol(value, &end, 10);
        if (end != value && *end == 0) g_chosen = number != 0;
    }
    return g_chosen;
}

long KmrpRoomReverbChoiceVersionK1()
{
    return g_choiceVersion;
}

void KmrpRoomReverbChooseK1(bool kmrp)
{
    KmrpRoomReverbChosenK1();
    if (kmrp == g_chosen) return;
    g_chosen = kmrp;
    ++g_choiceVersion;
    g_roomChanged = true;  // apply the new choice on the next frame, not within a second
    wchar_t ini[MAX_PATH];
    if (IniPath(ini)) WritePrivateProfileStringW(L"KMRP Sound", L"Reverb", kmrp ? L"1" : L"0", ini);
    Log(kmrp ? "KMRP Reverb chosen" : "Standard Reverb chosen");
}

namespace {

// ---- F8: KMRP Reverb and Standard Reverb swapped in the game ------------------------------------
// The maintainer, 2026-12-07: "a toggle keyboard press to switch between KMRP Reverb and Standard,
// with a small notification popping up, so I can compare without going to settings". F8: the
// game's own key table (keymap.2da) binds F1 to F6 and none of F7 to F12, and F12 is Steam's
// screenshot key. The choice is the Reverb row's own (swkotor.ini [KMRP Sound] Reverb). The
// notice is the game's bark bubble, the small box at the top of the screen a script's
// BarkString shows with no speaker: CClientExoApp::BarkString (0x005EDBB0) with the invalid
// object id goes to CGuiInGame::ShowBarkBubble (0x0062AB30), which shows nothing outside play;
// its length sets how long it stays, and an empty voice name plays no sound.
void Say(const char* text)
{
    void* const app = ClientApp();
    if (!app) return;
    void* const gui = EngineFn<void*(__thiscall*)(void*)>(K1_GET_IN_GAME_GUI)(app);
    if (!IsReadableK1(gui, 0x10C)) return;
    struct ExoString { char* text; int length; } line{};
    EngineFn<void*(__thiscall*)(ExoString*, const char*)>(K1_EXOSTRING_CTOR)(&line, text);
    char voice[16] = {};
    EngineFn<void(__thiscall*)(void*, std::uint32_t, ExoString*, void*, int)>(K1_CLIENT_BARK_STRING)(app, 0x7F000000u,
                                                                                                  &line, voice, 0);
    EngineFn<void(__thiscall*)(ExoString*)>(K1_EXOSTRING_DTOR)(&line);
}

void ToggleKey()
{
    static bool down = false;
    DWORD front = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &front);
    const bool pressed = front == GetCurrentProcessId() && (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
    if (pressed == down) return;
    down = pressed;
    if (!pressed) return;
    if (!KmrpMilesEaxUsableK1()) {   // turned off in configs\kmrp.ini, or OpenAL Soft would not open (UI-4)
        Say("Reverb: EAX is not available");
        return;
    }
    if (!KmrpMilesEaxReadyK1()) {
        Say("Reverb: EAX is off (Options, Sound, Advanced)");
        return;
    }
    KmrpRoomReverbChooseK1(!KmrpRoomReverbChosenK1());
    Say(KmrpRoomReverbChosenK1() ? "KMRP Reverb" : "Standard Reverb");
}

// The reverb KMRP Reverb gives ROOM (its key KEY): invalid while the room keeps the game's own
// row (not an indoor preset, open, or not taken from the map or measured yet). OWN: the room the
// player is in, whose figures are logged when they change (CHANGED: the room has just changed).
Reverb Work(const Room& room, const std::string& key, bool own, bool changed)
{
    if (!Indoor(room.type)) return Reverb{};
    KmrpRoomShape shape{};
    bool ready = false, read = false;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        if (!g_tableAsked) {
            g_tableAsked = true;
            Queue([] {
                static KmrpPlaceableRow rows[4096];
                const Paths& p = GamePaths();
                const int count = KmrpPlaceableRows(p.game.c_str(), p.key.c_str(), rows, 4096);
                std::lock_guard<std::mutex> inner(g_lock);
                g_rows.assign(rows, rows + (count > 0 ? count : 0));
                g_rowAbsorption.assign(g_rows.size(), -1.0f);
                g_absorptionArrived = true;
            });
        }
        auto found = g_rooms.find(key);
        if (found == g_rooms.end()) {
            const std::string name = room.name;
            Measured m;
            if (!InOverride(name, L"wok") && !InOverride(name, L"mdl") &&
                KmrpReverbMapRoom(room.name, room.at, &m.shape) == 0) {
                m.done = m.read = true;
                char line[320];
                ShapeLine(room.name, "map", m.shape, line, sizeof line);
                Log(line);
            } else {
                Queue([room, key] {
                    const Paths& p = GamePaths();
                    KmrpRoomShape s{};
                    const bool ok = KmrpMeasureRoom(p.game.c_str(), p.key.c_str(), room.name, room.at, &s) == 0;
                    {
                        std::lock_guard<std::mutex> lock(g_lock);
                        Measured& measured = g_rooms[key];
                        measured.done = true;
                        measured.read = ok;
                        measured.shape = s;
                    }
                    char line[320];
                    if (!ok) std::snprintf(line, sizeof line, "%s: its walkmesh or model cannot be read; the game's reverb", room.name);
                    else ShapeLine(room.name, "measured", s, line, sizeof line);
                    Log(line);
                });
            }
            found = g_rooms.emplace(key, m).first;
        }
        ready = found->second.done;
        read = found->second.read;
        shape = found->second.shape;
    }
    if (!ready || !read || !shape.closed) return Reverb{};
    int creatures = 0, placeables = 0;
    double moving, still;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        moving = Creatures(shape, creatures);
        still = Placeables(shape, key, placeables);
    }
    const double empty = shape.absorption + shape.openings;
    const double absorption = empty + still + moving;
    Reverb e;
    e.valid = true;
    e.decay = static_cast<float>(std::clamp(0.161 * shape.volume / absorption, 0.1, 20.0));
    e.size = static_cast<float>(std::clamp(std::cbrt(static_cast<double>(shape.volume)), 1.0, 100.0));
    const double path = 4.0 * shape.volume / shape.surface / 343.0;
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
    // Written to kmrp-kpm.log (always on, opened and closed for each line) when the player enters
    // a room; each change of the creatures in it only with debug logs, as that is up to once a
    // second in a busy room (docs/audio-audit-1.6.1.md, RV-2).
    static std::string said;
    static int saidCreatures = -1;
    if (own && (changed || said != key || (saidCreatures != creatures && KmrpDebugLogs()))) {
        said = key;
        saidCreatures = creatures;
        char line[320];
        std::snprintf(line, sizeof line,
                      "in %s (type %d): %d placeables absorb %.1f m2, %d creatures %.1f m2, of %.1f; decay %.2f s, "
                      "reflections %.0f ms, level %+d mB%s",
                      room.name, room.type, placeables, still, creatures, moving, absorption, e.decay, e.reflections * 1000,
                      e.level, after > kAfterSoundMost ? " (held 6 dB under the sound in the 200 ms after it)" : "");
        Log(line);
    }
    return e;
}

// The game's row ROW changed by KMRP Reverb's REVERB for a room: decay, size and delays from the
// room, the room level to 0 mB and the row's reflections and late reverb moved together by what
// is missing, so the row keeps its own balance of early and late sound and its filters.
void Apply(int row, const Reverb& e, unsigned char* p)
{
    if (!e.valid || !Indoor(row)) return;
    std::memcpy(p + 0x04, &e.size, 4);
    std::memcpy(p + 0x18, &e.decay, 4);
    std::memcpy(p + 0x28, &e.reflections, 4);
    std::memcpy(p + 0x3C, &e.reverb, 4);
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

}  // namespace

namespace {
void Frame();
}

void KmrpRoomReverbFrameK1()
{
    try {
        Frame();
    } catch (...) {
        // An allocation that failed: the game's own reverb this frame (RV-5).
        try { Send(Blend{}); } catch (...) {}
    }
}

namespace {
void Frame()
{
    KmrpMilesRoomFadeK1();
    ToggleKey();
    static DWORD last = 0;
    static std::map<std::string, Reverb> worked;   // this second's reverbs, by room key
    const DWORD now = GetTickCount();
    const bool changed = g_roomChanged;
    if (!KmrpRoomReverbChosenK1() || !KmrpMilesEaxReadyK1() || !g_room.name[0] || GamePaths().key.empty()) {
        g_roomChanged = false;
        worked.clear();
        Send(Blend{});
        return;
    }
    // Each room's reverb is worked out again once a second (its creatures move) and when the game
    // moves the player into another room; the weights at the doorways follow every frame.
    if (changed || now - last >= 1000) {
        last = now;
        g_roomChanged = false;
        worked.clear();
    }
    const auto reverbOf = [&](const Room& room, bool own) {
        const std::string key = Key(room);
        const auto found = worked.find(key);
        if (found != worked.end()) return found->second;
        const Reverb e = Work(room, key, own, changed);
        worked[key] = e;
        return e;
    };
    Blend b;
    b.own = reverbOf(g_room, true);
    for (int k = 0; k < g_nearCount && b.pulls < kPullsMost; ++k) {
        Blend::Pull& pull = b.pull[b.pulls++];
        pull.type = g_near[k].room.type;
        pull.reverb = reverbOf(g_near[k].room, false);
        pull.weight = g_near[k].weight;
    }
    Send(b);
}
}  // namespace

bool KmrpEaxWholeFieldK1(unsigned offset)
{
    return offset == 0x00 || offset == 0x0C || offset == 0x10 || offset == 0x14 || offset == 0x24 || offset == 0x38 ||
           offset == 0x6C;
}

void KmrpRoomReverbAdjustK1(int row, unsigned char* p)
{
    Blend b;
    {
        std::lock_guard<std::mutex> lock(g_sentLock);
        b = g_sent;
    }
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
    for (int k = 0; k < b.pulls; ++k) {
        const Blend::Pull& pull = b.pull[k];
        if (pull.type < 0 || pull.type >= 24 || !(pull.weight > 0)) continue;
        std::memcpy(rows[n], reinterpret_cast<const void*>(K1_ROOM_REVERB_TABLE + static_cast<std::uintptr_t>(pull.type) * 0x70),
                    0x70);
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
        } else if (KmrpEaxWholeFieldK1(o)) {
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
