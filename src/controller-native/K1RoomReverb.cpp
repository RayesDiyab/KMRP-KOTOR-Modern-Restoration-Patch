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
//   the room       from the map, kmrp-reverb-map.h: every room of every layout of the game
//                  measured from its own files beforehand (macos/tools/kmrp-roomreverb.c), those
//                  with nothing to measure included. A room whose model or walkmesh the player's
//                  Override replaces, or one of a layout the map does not know (a mod's), is
//                  measured here instead, once, with every other room of its area, on the
//                  first frame in the area.
//   a placeable    its model's faces by material (placeables.2da's label first), from the map
//                  by model name, else measured once. Placeables do not move, so the area's are
//                  listed once when it is entered, and each room's sum is made once.
// Nothing arrives late (the maintainer, 2026-12-07: "I want no catching up"): placeables.2da and
// the models of it the map lacks are read on a worker thread from the first frame KMRP Reverb
// runs (the main menu), and whatever is not there yet when a room needs it is read there and
// then, so a room's first figures are its final ones.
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
#include "K1JobQueue.h"
#include "K1ReverbRow.h"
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
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace {

// ---- the measuring thread -------------------------------------------------------------------

std::mutex g_lock;   // the measurements, which the worker and the game's thread share
// The jobs, under a lock of their own: jobs are queued with g_lock held, and a job takes
// g_lock only after the queue's is let go (K1JobQueue.h).
kmrp_reverb::JobQueue g_queue;
void Queue(std::function<void()> job)
{
    g_queue.Queue(std::move(job));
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

// A room by its model's name and place: its shape, whether its files could be read, whether it
// came from the map, and whether its line has been logged (when the room is first worked out).
struct Measured { bool read = false, mapped = false, said = false; KmrpRoomShape shape{}; };
std::map<std::string, Measured> g_rooms;

// placeables.2da's rows and what each absorbs, m2: below 0 not known yet.
bool g_rowsRead = false;
std::vector<KmrpPlaceableRow> g_rows;
std::vector<float> g_rowAbsorption;
std::map<std::string, float> g_modelAbsorption;   // measured here: below 0 unreadable (absorbs nothing)

void ShapeLine(const char* name, const char* from, const KmrpRoomShape& s, char* line, std::size_t size)
{
    if (s.floor_area <= 0)   // in the map with a zeroed shape: no walkmesh, or none of it walkable
        std::snprintf(line, size, "%s (%s): nothing to measure (no walkable floor); the game's reverb", name, from);
    else if (!s.closed)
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

using namespace kmrp_reverb;   // Reverb, Blend, the constants, Indoor (K1ReverbRow.h); JobQueue (K1JobQueue.h)
std::mutex g_sentLock;   // the reverb the sound thread reads (KmrpRoomReverbAdjustK1)
Blend g_sent;

bool g_chosen = true;
bool g_chosenRead = false;
long g_choiceVersion = 0;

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

// placeables.2da's rows, Override's first.
std::vector<KmrpPlaceableRow> ReadRows()
{
    std::vector<KmrpPlaceableRow> rows(4096);
    const Paths& p = GamePaths();
    const int count = KmrpPlaceableRows(p.game.c_str(), p.key.c_str(), rows.data(), static_cast<int>(rows.size()));
    rows.resize(count > 0 ? static_cast<std::size_t>(count) : 0);
    return rows;
}

// The rows taken, unless they already were. g_lock held.
void TakeRows(std::vector<KmrpPlaceableRow> rows)
{
    if (g_rowsRead) return;
    g_rowsRead = true;
    g_rows = std::move(rows);
    g_rowAbsorption.assign(g_rows.size(), -1.0f);
}

std::string Lower(std::string text)
{
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

// A model's absorption from the map, below 0 when it is not there or Override has the model.
double MappedModel(const std::string& model)
{
    return InOverride(model, L"mdl") ? -1 : KmrpReverbMapModel(model.c_str(), nullptr);
}

// A model the map lacks, measured: m2 (at most 100), below 0 when it cannot be read.
float MeasureModel(const std::string& model, const std::string& label)
{
    const Paths& p = GamePaths();
    int material = 0;
    const double a = KmrpPlaceableAbsorption(p.game.c_str(), p.key.c_str(), model.c_str(), label.c_str(), &material);
    char line[200];
    std::snprintf(line, sizeof line, "%s (measured): %s, absorbs %.2f m2", model.c_str(), KmrpReverbMaterialName(material), a);
    Log(line);
    return a < 0 ? -2.0f : static_cast<float>(std::min(a, 100.0));
}

// The worker's job, queued on the first frame KMRP Reverb runs: placeables.2da's rows, then every
// model of them the map lacks (a mod's), so all are known before any area is entered.
void ReadAhead()
{
    std::vector<KmrpPlaceableRow> rows = ReadRows();
    {
        std::lock_guard<std::mutex> lock(g_lock);
        TakeRows(std::move(rows));
        rows = g_rows;
    }
    for (const KmrpPlaceableRow& row : rows) {
        const std::string model = Lower(row.model);
        if (model.empty() || MappedModel(model) >= 0) continue;
        {
            std::lock_guard<std::mutex> lock(g_lock);
            if (g_modelAbsorption.count(model)) continue;
        }
        const float a = MeasureModel(model, row.label);
        std::lock_guard<std::mutex> lock(g_lock);
        g_modelAbsorption.emplace(model, a);
    }
}

// What placeables.2da's row ROW absorbs, m2: what the worker has not read yet is read here and
// now, so it is never counted as nothing. g_lock held.
float RowAbsorption(int row)
{
    if (!g_rowsRead) TakeRows(ReadRows());
    if (row < 0 || row >= static_cast<int>(g_rows.size())) return 0;
    if (g_rowAbsorption[row] >= 0) return g_rowAbsorption[row];
    const std::string model = Lower(g_rows[row].model);
    float a = 0;
    if (!model.empty()) {
        const double mapped = MappedModel(model);
        if (mapped >= 0) {
            a = static_cast<float>(mapped);
        } else {
            auto found = g_modelAbsorption.find(model);
            if (found == g_modelAbsorption.end())
                found = g_modelAbsorption.emplace(model, MeasureModel(model, g_rows[row].label)).first;
            a = found->second < 0 ? 0 : found->second;
        }
    }
    g_rowAbsorption[row] = a;
    return a;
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

// The placeables in the room: summed once a room, every row's absorption known when summed.
double Placeables(const KmrpRoomShape& s, const std::string& key, int& count)
{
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

// A room's doorways: from the map, else (Override has its walkmesh, or the map does not know its
// layout) measured here and now, once; every room of the area's on its first frame (Prepare).
// Never null. g_lock held.
std::map<std::string, std::vector<KmrpDoorway>> g_doors;
const std::vector<KmrpDoorway>* DoorwaysOf(const Room& room, const std::string& key)
{
    auto found = g_doors.find(key);
    if (found == g_doors.end()) {
        std::vector<KmrpDoorway> list;
        const KmrpDoorway* mapped = nullptr;
        const int n = InOverride(room.name, L"wok") ? -1 : KmrpReverbMapDoorways(room.name, room.at, &mapped);
        if (n >= 0) {
            list.assign(mapped, mapped + n);
        } else {
            const Paths& p = GamePaths();
            KmrpDoorway measured[256];
            const int got = KmrpMeasureDoorways(p.game.c_str(), p.key.c_str(), room.name, measured, 256);
            if (got > 0) list.assign(measured, measured + got);
            char line[160];
            std::snprintf(line, sizeof line, "%s (measured): %d doorways", room.name, got);
            Log(line);
        }
        found = g_doors.emplace(key, std::move(list)).first;
    }
    return &found->second;
}

// The room's doorways with those it lacks added from the other side: 115 of the map's doorways
// have no doorway back in the room across (its walkmesh edge there has no transition), and with
// the blend seen from one side only, the step through such a doorway would move it from half to
// nothing at once. A doorway of another room of the area into this one (its transition is this
// record's index) is taken as this room's into that one, unless this room has one into it.
// Worked out once, from every room of the area; keyed by the room and its place in the layout.
// g_lock held.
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

// A room's shape: from the map, else (Override has its model or walkmesh, or the map does not know
// its layout) measured here and now, once; every room of the area's on its first frame (Prepare).
// g_lock held.
Measured& ShapeOf(const Room& room, const std::string& key)
{
    auto found = g_rooms.find(key);
    if (found != g_rooms.end()) return found->second;
    Measured m;
    if (!InOverride(room.name, L"wok") && !InOverride(room.name, L"mdl") &&
        KmrpReverbMapRoom(room.name, room.at, &m.shape) == 0) {
        m.read = m.mapped = true;
    } else {
        const Paths& p = GamePaths();
        m.read = KmrpMeasureRoom(p.game.c_str(), p.key.c_str(), room.name, room.at, &m.shape) == 0;
    }
    return g_rooms.emplace(key, m).first->second;
}

// The reverb KMRP Reverb gives ROOM (its key KEY): invalid while the room keeps the game's own
// row (not an indoor preset, open, or nothing to measure). OWN: the room the player is in, whose
// figures are logged when they change (CHANGED: the room has just changed).
Reverb Work(const Room& room, const std::string& key, bool own, bool changed)
{
    if (!Indoor(room.type)) return Reverb{};
    KmrpRoomShape shape{};
    bool read = false;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        Measured& m = ShapeOf(room, key);
        read = m.read;
        shape = m.shape;
        if (!m.said) {
            m.said = true;
            char line[320];
            if (!m.read)
                std::snprintf(line, sizeof line, "%s: its walkmesh or model cannot be read; the game's reverb", room.name);
            else
                ShapeLine(room.name, m.mapped ? "map" : "measured", m.shape, line, sizeof line);
            Log(line);
        }
    }
    if (!read || !shape.closed) return Reverb{};
    int creatures = 0, placeables = 0;
    double moving, still;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        moving = Creatures(shape, creatures);
        still = Placeables(shape, key, placeables);
    }
    const double empty = shape.absorption + shape.openings;
    const double absorption = empty + still + moving;
    int after = 0;
    const Reverb e = FromRoom(shape.volume, shape.surface, absorption, &after);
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
// The area's rooms on its first frame: each one's shape and doorways, so none is measured on the
// way through it (the map has every room of the game's own layouts; this measures a mod's).
void Prepare()
{
    unsigned char* first = nullptr;
    int count = 0;
    if (!RoomRecords(first, count)) return;
    static std::string prepared;
    char area[24];
    std::snprintf(area, sizeof area, "#%d", count);
    const std::string which = Key(RoomOf(first)) + area;
    if (which == prepared) return;
    prepared = which;
    std::lock_guard<std::mutex> lock(g_lock);
    for (int j = 0; j < count; ++j) {
        const Room room = RoomOf(first + static_cast<std::size_t>(j) * 0x48);
        const std::string key = Key(room);
        if (Indoor(room.type)) ShapeOf(room, key);
        DoorwaysOf(room, key);
    }
}

void Frame()
{
    KmrpMilesRoomFadeK1();
    ToggleKey();
    static bool readAhead = false;   // placeables.2da and its models the map lacks: from the main menu
    if (!readAhead && KmrpRoomReverbChosenK1() && KmrpMilesEaxReadyK1() && !GamePaths().key.empty()) {
        readAhead = true;
        Queue(ReadAhead);
    }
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
    Prepare();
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
    return WholeField(offset);
}

void KmrpRoomReverbAdjustK1(int row, unsigned char* p)
{
    Blend b;
    {
        std::lock_guard<std::mutex> lock(g_sentLock);
        b = g_sent;
    }
    Adjust(row, b, reinterpret_cast<const unsigned char*>(K1_ROOM_REVERB_TABLE), p);
}
