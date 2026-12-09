/*
  KMRP for macOS: room reverb and Headphones 3D, as Windows has them (src/controller-native/
  K1RoomReverb.cpp, K1Miles3D.cpp, K1SoundOptions.cpp), through Apple's own OpenAL.

  Windows puts OpenAL Soft with EAX 3 under the game. The Mac's game already plays through
  Apple's OpenAL (Aspyr's Miles in its place), which has no EAX but has a room reverb of its own,
  ALC_EXT_ASA: an AUMatrixReverb behind the 3D mixer, set by a preset file, an EQ, a global level
  and a send for each sound. kmrp-asa-reverb.h works out what those need to give the figures
  Windows measures (tools/reverb_room_stats.py: the decay, and the reverb's mids and lows
  against the direct sound), from a grid measured on macOS (docs/macos-reverb.md):
    Standard Reverb  the game's 24 rows, each as Windows measures it (kmrp-asa-targets.h, kStandard)
    KMRP Reverb      each room's decay and level worked out from the room as on Windows
                     (K1ReverbRow.h, FromRoom, with the same map of rooms and placeables), then
                     what Windows measures for that room (kmrp-asa-targets.h, kKmrpFit)
  The doorway blend is Windows' (kmrp-doorway-blend.h): the rooms' targets are mixed by weight
  (decays on their logarithm, levels in decibels, as Windows mixes the rows' fields).

  Differences from Windows, all of Apple's reverb:
  - A new preset stops a tail still ringing (measured). So a preset is loaded only for a room of
    another decay (kmrp_asa::SamePreset); a doorway blend moves only the EQ and the level, and
    the preset follows when the game moves the player into the next room.
  - The global level reaches the sounds that start after it; the EQ reaches the tail at once.
    KMRP Reverb's half-second fade between rooms moves both.
  - The send is an equal-power crossfade (send 1 leaves no direct sound), so every 3D sound
    keeps a small send (kmrp_asa::kSend) and the level makes the reverb up. Nearer sounds drier
    (Windows' K1Miles3D.cpp) lowers it within 2 m; under Standard Reverb a sound beyond its
    minimum distance gets it back as its direct sound falls, as the game's rows (room rolloff 0)
    keep the reverb whole there; under KMRP Reverb it falls with the direct sound (rolloff 1).
  - Headphones 3D is Apple's HRTF (ALC_EXT_MAC_OSX's rendering quality, HIGH), which works on
    any stereo output, so all three choices are always offered. Auto uses it when macOS reports
    headphones: the output's data source is headphones, or it is a Bluetooth device.

  The engine (KOTOR_Exe 1.4.0; Windows' GOG 1.03 in brackets):
      0x100677cd0  the CExoSound (K1_EXO_SOUND); its internal [+0]: the environment row the game
                   sent (int +0x20, CExoSound::SetEnvironment 0x100178aae, which UpdateRoom
                   calls with the room's preset type), the ambience volume wanted (+0x24)
      0x100178ac0  CExoSound::SetDesiredAmbientScale(float)                      (0x005D6480)
      0x1000527a4  SampleOpenAL::Pause(bool): esi 0 plays; the sample's AL source +0x18, 3D +0x50
      0x100269b34  CClientExoAppInternal::UpdateRoom(const Vector*)               (0x005EE860)
                   0x100269b7a  r14 the position, before GetRoomIndex takes the register
                   0x100269bc3  rbx the room record, before the ambience's call   (0x005EE8D8)
      0x100677cf0  the app manager: client +0x08 (its internal +0x08: the module +0x30, its area
                   +0x68: room records +0x308, 0x58 bytes each, their count +0x300), server +0x10
      room record  place +0x08, model +0x24, preset type +0x34, ambience +0x38  (+0x04, +0x20,
                   +0x30, +0x34)
      0x10043bb1a  CServerExoApp::GetModule; 0x100461d2a CSWSModule::GetArea: object ids (8
                   bytes each) +0x220, their count +0x228                    (+0x190, +0x194)
      0x10043bc3e  CServerExoApp::GetGameObject(id): type byte +0x10 (5 creature, 9 placeable),
                   place +0xd8; a creature's [+0x4f8]+4 (Windows' hit radius, [+0x340]+4); a
                   placeable's placeables.2da row byte +0x300                 (+0x08, +0x90, +0x230)
      0x10028bd68  CClientExoApp::GetInGameGui; 0x10028c21e BarkString(app, id, CExoString*,
                   CResRef*, int)                                             (0x005ED690, 0x005EDBB0)
  swkotor.ini's EAX is read only by the game's start-up (0x10026d39a), which then writes the
  level it opened (0 on the Mac); so it is read here when the module loads and written back on
  the first frame.
*/
#include "reverb.h"
#include "assets.h"

#include "../kmrp-layout/hud_sizes.h"
#include "../../tools/kmrp-asa-reverb.h"
#include "../../tools/kmrp-asa-targets.h"
#include "../../tools/kmrp-embedded.h"
#include "../../tools/kmrp-doorway-blend.h"
#include "../../../src/controller-native/K1ReverbRow.h"
#include "../../../src/controller-native/K1JobQueue.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dlfcn.h>
#include <exception>
#include <functional>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <map>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace {

using kmrp_reverb::Reverb;
using kmrp_reverb::kPullsMost;
using kmrp_reverb::Indoor;

// ---- the log ----------------------------------------------------------------------------------
// ~/Library/Logs/KMRP/reverb.log (inside the container for the App Store's game), one line a room
// or a change: what Windows writes to kmrp-kpm.log.
void Log(const char* format, ...) __attribute__((format(printf, 1, 2)));
void Log(const char* format, ...)
{
    static FILE* file = [] {
        const char* home = std::getenv("HOME");
        if (!home) return static_cast<FILE*>(nullptr);
        const std::string dir = std::string(home) + "/Library/Logs/KMRP";
        mkdir((std::string(home) + "/Library/Logs").c_str(), 0755);
        mkdir(dir.c_str(), 0755);
        return std::fopen((dir + "/reverb.log").c_str(), "w");
    }();
    if (!file) return;
    char line[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof line, format, args);
    va_end(args);
    std::fprintf(file, "%s\n", line);
    std::fflush(file);
}

double Now()
{
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

// ---- the engine -------------------------------------------------------------------------------

bool Readable(const void* p, std::size_t size)
{
    if (!p) return false;
    mach_vm_address_t address = reinterpret_cast<mach_vm_address_t>(p);
    mach_vm_size_t region = 0;
    vm_region_basic_info_data_64_t info;
    mach_msg_type_number_t count = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t object = MACH_PORT_NULL;
    if (mach_vm_region(mach_task_self(), &address, &region, VM_REGION_BASIC_INFO_64,
                       reinterpret_cast<vm_region_info_t>(&info), &count, &object) != KERN_SUCCESS)
        return false;
    const auto at = reinterpret_cast<mach_vm_address_t>(p);
    return address <= at && at + size <= address + region && (info.protection & VM_PROT_READ);
}

template <typename T> T At(const void* base, std::ptrdiff_t offset)
{
    T value;
    std::memcpy(&value, static_cast<const char*>(base) + offset, sizeof value);
    return value;
}
// A function of the game's at ADDRESS. An empty object, so it needs nothing made at load (a pointer
// from reinterpret_cast would be: Test-MacAssets.py, section 4).
template <typename F, std::uintptr_t Address> struct Fn {
    template <typename... Args> auto operator()(Args... args) const { return reinterpret_cast<F>(Address)(args...); }
};

void** const kExoSound = reinterpret_cast<void**>(0x100677cd0UL);
void** const kAppManager = reinterpret_cast<void**>(0x100677cf0UL);
constexpr Fn<void (*)(void*, float), 0x100178ac0UL> SetDesiredAmbientScale{};
constexpr Fn<void* (*)(void*), 0x10043bb1aUL> GetModule{};
constexpr Fn<void* (*)(void*), 0x100461d2aUL> ModuleArea{};
constexpr Fn<void* (*)(void*, std::uint64_t), 0x10043bc3eUL> GetGameObject{};
constexpr Fn<void* (*)(void*), 0x10028bd68UL> GetInGameGui{};
constexpr Fn<void (*)(void*, std::uint64_t, void*, void*, int), 0x10028c21eUL> BarkString{};
constexpr Fn<void (*)(void*, const char*), 0x10034cca8UL> StringCtor{};
constexpr Fn<void (*)(void*), 0x10034cdf2UL> StringDtor{};

constexpr std::size_t kRecordSize = 0x58, kRecordAt = 0x08, kRecordName = 0x24, kRecordType = 0x34,
                      kRecordAmbience = 0x38;

void* ClientApp()
{
    void* const manager = *kAppManager;
    if (!Readable(manager, 0x18)) return nullptr;
    void* const app = At<void*>(manager, 0x08);
    return Readable(app, 0x10) ? app : nullptr;
}

// The environment the game's sound has in force: the row of the room the player is in, as the
// game sends it (0 to 23); -1 before the sound exists.
int Environment()
{
    void* const sound = *kExoSound;
    if (!Readable(sound, 8)) return -1;
    void* const inner = At<void*>(sound, 0);
    if (!Readable(inner, 0x28)) return -1;
    const int env = At<int>(inner, 0x20);
    return env >= 0 && env < 24 ? env : -1;
}

// ---- Apple's OpenAL ---------------------------------------------------------------------------
// Through dlsym: the game has OpenAL.framework loaded, and the module links only OpenGL.

namespace al {
using ALuint = unsigned;
using ALint = int;
using ALenum = int;
constexpr ALenum POSITION = 0x1004, SOURCE_RELATIVE = 0x202, SOURCE_STATE = 0x1010, PLAYING = 0x1012,
                 PAUSED = 0x1013, REFERENCE_DISTANCE = 0x1020, ROLLOFF_FACTOR = 0x1021, MAX_DISTANCE = 0x1023,
                 DISTANCE_MODEL = 0xD000, INVERSE_DISTANCE = 0xD001, INVERSE_DISTANCE_CLAMPED = 0xD002;

void* (*GetCurrentContext)() = nullptr;
void* (*GetContextsDevice)(void*) = nullptr;
void* (*GetProcAddress)(void*, const char*) = nullptr;
ALenum (*GetEnumValue)(void*, const char*) = nullptr;
char (*IsSource)(ALuint) = nullptr;
void (*GetSourcei)(ALuint, ALenum, ALint*) = nullptr;
void (*GetSourcef)(ALuint, ALenum, float*) = nullptr;
void (*GetSourcefv)(ALuint, ALenum, float*) = nullptr;
void (*GetListenerfv)(ALenum, float*) = nullptr;
ALint (*GetInteger)(ALenum) = nullptr;
ALenum (*GetError)() = nullptr;

ALenum (*SetListener)(ALuint, void*, ALuint) = nullptr;
ALenum (*SetSource)(ALuint, ALuint, void*, ALuint) = nullptr;
void (*SetQuality)(ALint) = nullptr;
void (*SetSourceQuality)(ALuint, ALint) = nullptr;

ALuint kOn = 0, kLevel = 0, kPreset = 0, kEqGain = 0, kEqFrequency = 0, kEqWidth = 0, kSend = 0;
ALint kHigh = 0, kLow = 0;

bool Linked()
{
    static int linked = -1;
    if (linked >= 0) return linked != 0;
    const auto find = [](const char* name) { return dlsym(RTLD_DEFAULT, name); };
    GetCurrentContext = reinterpret_cast<void* (*)()>(find("alcGetCurrentContext"));
    GetContextsDevice = reinterpret_cast<void* (*)(void*)>(find("alcGetContextsDevice"));
    GetProcAddress = reinterpret_cast<void* (*)(void*, const char*)>(find("alcGetProcAddress"));
    GetEnumValue = reinterpret_cast<ALenum (*)(void*, const char*)>(find("alcGetEnumValue"));
    IsSource = reinterpret_cast<char (*)(ALuint)>(find("alIsSource"));
    GetSourcei = reinterpret_cast<void (*)(ALuint, ALenum, ALint*)>(find("alGetSourcei"));
    GetSourcef = reinterpret_cast<void (*)(ALuint, ALenum, float*)>(find("alGetSourcef"));
    GetSourcefv = reinterpret_cast<void (*)(ALuint, ALenum, float*)>(find("alGetSourcefv"));
    GetListenerfv = reinterpret_cast<void (*)(ALenum, float*)>(find("alGetListenerfv"));
    GetInteger = reinterpret_cast<ALint (*)(ALenum)>(find("alGetInteger"));
    GetError = reinterpret_cast<ALenum (*)()>(find("alGetError"));
    linked = GetCurrentContext && GetContextsDevice && GetProcAddress && GetEnumValue && IsSource && GetSourcei &&
             GetSourcef && GetSourcefv && GetListenerfv && GetInteger;
    if (!linked) Log("OpenAL: the game's OpenAL calls were not found; no reverb");
    return linked != 0;
}

// The extensions, asked of the context's device once it exists.
bool Resolve(void* device)
{
    SetListener = reinterpret_cast<ALenum (*)(ALuint, void*, ALuint)>(GetProcAddress(device, "alcASASetListener"));
    SetSource = reinterpret_cast<ALenum (*)(ALuint, ALuint, void*, ALuint)>(GetProcAddress(device, "alcASASetSource"));
    SetQuality = reinterpret_cast<void (*)(ALint)>(GetProcAddress(device, "alcMacOSXRenderingQuality"));
    SetSourceQuality = reinterpret_cast<void (*)(ALuint, ALint)>(GetProcAddress(device, "alSourceRenderingQuality"));
    kOn = GetEnumValue(device, "ALC_ASA_REVERB_ON");
    kLevel = GetEnumValue(device, "ALC_ASA_REVERB_GLOBAL_LEVEL");
    kPreset = GetEnumValue(device, "ALC_ASA_REVERB_PRESET");
    kEqGain = GetEnumValue(device, "ALC_ASA_REVERB_EQ_GAIN");
    kEqFrequency = GetEnumValue(device, "ALC_ASA_REVERB_EQ_FREQ");
    kEqWidth = GetEnumValue(device, "ALC_ASA_REVERB_EQ_BANDWITH");
    kSend = GetEnumValue(device, "ALC_ASA_REVERB_SEND_LEVEL");
    kHigh = GetEnumValue(device, "ALC_MAC_OSX_SPATIAL_RENDERING_QUALITY_HIGH");
    kLow = GetEnumValue(device, "ALC_MAC_OSX_SPATIAL_RENDERING_QUALITY_LOW");
    return SetListener && SetSource && kOn && kLevel && kPreset && kSend;
}

bool Listener(ALuint property, float value) { return SetListener(property, &value, sizeof value) == 0; }
}  // namespace al

// ---- swkotor.ini ------------------------------------------------------------------------------

std::string ReadIni(const char* section, const char* key, bool* found = nullptr)
{
    if (found) *found = false;
    const std::string path = kmrp::hud::IniPath();
    FILE* f = path.empty() ? nullptr : std::fopen(path.c_str(), "r");
    if (!f) return std::string();
    char buffer[1024];
    bool ours = false;
    std::string value;
    while (std::fgets(buffer, sizeof buffer, f)) {
        std::string name;
        if (kmrp::hud::SectionHeader(buffer, name)) {
            ours = strcasecmp(name.c_str(), section) == 0;
            continue;
        }
        if (!ours) continue;
        const std::string line = buffer;
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        if (strcasecmp(kmrp::hud::Trimmed(line.substr(0, eq)).c_str(), key) != 0) continue;
        value = kmrp::hud::Trimmed(line.substr(eq + 1));
        if (found) *found = true;
        break;
    }
    std::fclose(f);
    return value;
}

// KEY in SECTION set to VALUE, everything else as it was: to a file beside it, then over it.
bool WriteIni(const char* section, const char* key, const std::string& value)
{
    const std::string path = kmrp::hud::IniPath();
    if (path.empty()) return false;
    std::string text, line;
    bool ours = false, done = false, any = false;
    if (FILE* f = std::fopen(path.c_str(), "r")) {
        char buffer[1024];
        while (std::fgets(buffer, sizeof buffer, f)) {
            any = true;
            std::string name;
            if (kmrp::hud::SectionHeader(buffer, name)) {
                if (ours && !done) {   // the section ends without the key: it goes at its end
                    text += std::string(key) + "=" + value + "\n";
                    done = true;
                }
                ours = strcasecmp(name.c_str(), section) == 0;
                text += buffer;
                continue;
            }
            const std::string l = buffer;
            const std::size_t eq = l.find('=');
            if (ours && !done && eq != std::string::npos &&
                strcasecmp(kmrp::hud::Trimmed(l.substr(0, eq)).c_str(), key) == 0) {
                text += std::string(key) + "=" + value + "\n";
                done = true;
                continue;
            }
            text += l;
        }
        std::fclose(f);
    }
    if (!done) {
        if (!text.empty() && text.back() != '\n') text += '\n';
        if (!ours) text += std::string(any ? "\n[" : "[") + section + "]\n";
        text += std::string(key) + "=" + value + "\n";
    }
    const std::string temporary = path + ".kmrp";
    FILE* out = std::fopen(temporary.c_str(), "w");
    if (!out) return false;
    const bool complete = std::fwrite(text.data(), 1, text.size(), out) == text.size();
    const bool closed = std::fclose(out) == 0;
    if (!complete || !closed || std::rename(temporary.c_str(), path.c_str()) != 0) {
        std::remove(temporary.c_str());
        return false;
    }
    return true;
}

// Only a number reads as one (Windows' rule, UI-6): anything else is DEFAULT.
int Number(const std::string& text, int fallback)
{
    if (text.empty()) return fallback;
    char* end = nullptr;
    const long n = std::strtol(text.c_str(), &end, 10);
    return end && *end == 0 ? static_cast<int>(n) : fallback;
}

struct Choices {
    bool eax = true;          // [Sound Options] EAX > 0
    bool eaxWritten = false;  // written back over the game's 0 this run
    bool kmrp = true;         // [KMRP Sound] Reverb
    int hrtf = kmrp::reverb::kAuto;
    long version = 0;         // a change of reverb choice, for the frame
};
Choices& TheChoices()
{
    static Choices* c = new Choices;
    return *c;
}

// Read as the module loads, before the game's start-up reads EAX and writes its own 0 back. EAX is
// set on once, the first time KMRP runs (Windows: EAX=3 and [KMRP Sound] EaxDefault=1).
__attribute__((constructor)) void ReadChoices()
{
    Choices& c = TheChoices();
    if (ReadIni("KMRP Sound", "EaxDefault") != "1") {
        c.eax = true;
        WriteIni("Sound Options", "EAX", "3");
        WriteIni("KMRP Sound", "EaxDefault", "1");
    } else {
        c.eax = Number(ReadIni("Sound Options", "EAX"), 3) > 0;
    }
    c.kmrp = Number(ReadIni("KMRP Sound", "Reverb"), 1) != 0;
    const std::string hrtf = ReadIni("KMRP Sound", "Headphones3D");
    c.hrtf = !strcasecmp(hrtf.c_str(), "On") ? kmrp::reverb::kOn
             : !strcasecmp(hrtf.c_str(), "Off") ? kmrp::reverb::kOff : kmrp::reverb::kAuto;
}

// ---- the state --------------------------------------------------------------------------------

struct Shown {
    bool on = false;            // ASA's reverb switched on
    bool presetValid = false;
    kmrp_asa::Setting preset;   // the preset loaded
    float level = 0, gain = 0;  // as set now
    float fromLevel = 0, fromGain = 0, goalLevel = 0, goalGain = 0;
    double fadeStart = 0;
    bool fading = false;
    bool sent = false;          // level and gain set at least once on this context
};

struct Sources {
    std::mutex lock;
    std::map<al::ALuint, float> sends;   // the 3D sources playing, and the send each was given
};

struct State {
    void* context = nullptr;
    bool ready = false;          // ASA found on this context
    bool unavailable = false;    // looked for and not there
    Shown shown;
    Sources sources;
    int presetFile = 0;
    // Headphones 3D
    bool hrtfInForce = false, hrtfApplied = false;
    bool headphones = false;
    double headphonesAt = -10;
    // KMRP Reverb's room tracking
    long choiceSeen = -1;
};
State& TheState()
{
    static State* s = new State;
    return *s;
}

// ---- the room (Windows' K1RoomReverb.cpp, with the Mac's offsets) ------------------------------

// The measurements' globals are each made on first use and never destroyed (here and below): made at
// load they would be load-time initialisers run in an order nothing sets (Test-MacAssets.py, section
// 4), and destroyed when the game quits they would go while the measuring thread, detached and never
// ended (K1JobQueue.h), may still wait on the queue or hold the lock. *Changed 2026-12-09:* they
// were plain globals from 2026-12-08, which that test found.
// The lock on the measurements, which the worker and the game's thread share.
std::mutex& g_lock() { static auto* kept = new std::mutex; return *kept; }
kmrp_reverb::JobQueue& g_queue() { static auto* kept = new kmrp_reverb::JobQueue; return *kept; }

struct Paths { std::string game, key; };
const Paths& GamePaths()
{
    static Paths paths = [] {
        Paths p;
        std::string over = kmrp::assets::OverrideDirectory();   // <Assets>/override
        if (over.size() > 9) {
            p.game = over.substr(0, over.size() - 9);
            p.key = p.game + "/chitin.key";
            if (access(p.key.c_str(), R_OK) != 0) p = Paths{};
        }
        return p;
    }();
    return paths;
}

bool InOverride(const std::string& resref, const char* extension)
{
    const std::string over = kmrp::assets::OverrideDirectory();
    if (over.empty()) return false;
    return access((over + "/" + resref + "." + extension).c_str(), R_OK) == 0;
}

struct Measured { bool read = false, mapped = false, said = false; KmrpRoomShape shape{}; };
std::map<std::string, Measured>& g_rooms() { static auto* kept = new std::map<std::string, Measured>; return *kept; }

bool g_rowsRead = false;
std::vector<KmrpPlaceableRow>& g_rows() { static auto* kept = new std::vector<KmrpPlaceableRow>; return *kept; }
std::vector<float>& g_rowAbsorption() { static auto* kept = new std::vector<float>; return *kept; }
std::map<std::string, float>& g_modelAbsorption() { static auto* kept = new std::map<std::string, float>; return *kept; }

struct Room { char name[17] = {}; float at[3] = {}; int type = -1; };
Room& g_room() { static auto* kept = new Room; return *kept; }
bool g_roomChanged = false;

std::string Key(const Room& r)
{
    char key[80];
    std::snprintf(key, sizeof key, "%s@%.1f,%.1f,%.1f", r.name, r.at[0], r.at[1], r.at[2]);
    return key;
}

Room RoomOf(const void* record)
{
    Room r;
    std::memcpy(r.name, static_cast<const char*>(record) + kRecordName, 16);
    r.name[16] = 0;
    for (char& c : r.name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    std::memcpy(r.at, static_cast<const char*>(record) + kRecordAt, sizeof r.at);
    r.type = At<int>(record, kRecordType);
    return r;
}

// The client's area's room records: [area+0x308], 0x58 bytes each, their count at +0x300.
bool RoomRecords(unsigned char*& first, int& count)
{
    void* const app = ClientApp();
    if (!app) return false;
    void* const internal = At<void*>(app, 0x08);
    if (!Readable(internal, 0x38)) return false;
    void* const module = At<void*>(internal, 0x30);
    if (!Readable(module, 0x70)) return false;
    void* const area = At<void*>(module, 0x68);
    if (!Readable(area, 0x310)) return false;
    first = At<unsigned char*>(area, 0x308);
    count = At<int>(area, 0x300);
    return first && count > 0 && count <= 4096 && Readable(first, static_cast<std::size_t>(count) * kRecordSize);
}

void* ServerArea(void*& server)
{
    void* const manager = *kAppManager;
    if (!Readable(manager, 0x18)) return nullptr;
    server = At<void*>(manager, 0x10);
    if (!Readable(server, 0x10)) return nullptr;
    void* const module = GetModule(server);
    if (!Readable(module, 0x70)) return nullptr;
    void* const area = ModuleArea(module);
    return Readable(area, 0x230) ? area : nullptr;
}

std::vector<KmrpPlaceableRow> ReadRows()
{
    std::vector<KmrpPlaceableRow> rows(4096);
    const Paths& p = GamePaths();
    const int count = KmrpPlaceableRows(p.game.c_str(), p.key.c_str(), rows.data(), static_cast<int>(rows.size()));
    rows.resize(count > 0 ? static_cast<std::size_t>(count) : 0);
    return rows;
}

void TakeRows(std::vector<KmrpPlaceableRow> rows)
{
    if (g_rowsRead) return;
    g_rowsRead = true;
    g_rows() = std::move(rows);
    g_rowAbsorption().assign(g_rows().size(), -1.0f);
}

std::string Lower(std::string text)
{
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

double MappedModel(const std::string& model)
{
    return InOverride(model, "mdl") ? -1 : KmrpReverbMapModel(model.c_str(), nullptr);
}

float MeasureModel(const std::string& model, const std::string& label)
{
    const Paths& p = GamePaths();
    int material = 0;
    const double a = KmrpPlaceableAbsorption(p.game.c_str(), p.key.c_str(), model.c_str(), label.c_str(), &material);
    Log("%s (measured): %s, absorbs %.2f m2", model.c_str(), KmrpReverbMaterialName(material), a);
    return a < 0 ? -2.0f : static_cast<float>(std::min(a, 100.0));
}

void ReadAhead()
{
    std::vector<KmrpPlaceableRow> rows = ReadRows();
    {
        std::lock_guard<std::mutex> lock(g_lock());
        TakeRows(std::move(rows));
        rows = g_rows();
    }
    for (const KmrpPlaceableRow& row : rows) {
        const std::string model = Lower(row.model);
        if (model.empty() || MappedModel(model) >= 0) continue;
        {
            std::lock_guard<std::mutex> lock(g_lock());
            if (g_modelAbsorption().count(model)) continue;
        }
        const float a = MeasureModel(model, row.label);
        std::lock_guard<std::mutex> lock(g_lock());
        g_modelAbsorption().emplace(model, a);
    }
}

float RowAbsorption(int row)
{
    if (!g_rowsRead) TakeRows(ReadRows());
    if (row < 0 || row >= static_cast<int>(g_rows().size())) return 0;
    if (g_rowAbsorption()[row] >= 0) return g_rowAbsorption()[row];
    const std::string model = Lower(g_rows()[row].model);
    float a = 0;
    if (!model.empty()) {
        const double mapped = MappedModel(model);
        if (mapped >= 0) {
            a = static_cast<float>(mapped);
        } else {
            auto found = g_modelAbsorption().find(model);
            if (found == g_modelAbsorption().end())
                found = g_modelAbsorption().emplace(model, MeasureModel(model, g_rows()[row].label)).first;
            a = found->second < 0 ? 0 : found->second;
        }
    }
    g_rowAbsorption()[row] = a;
    return a;
}

struct Placed { float x, y, z; int row; };
void* g_listedArea = nullptr;
std::vector<Placed>& g_placeables() { static auto* kept = new std::vector<Placed>; return *kept; }
struct Still { double absorption = 0; int count = 0; };
std::map<std::string, Still>& g_still() { static auto* kept = new std::map<std::string, Still>; return *kept; }

bool Inside(const KmrpRoomShape& s, float x, float y, float z)
{
    return x >= s.box[0] && x <= s.box[1] && y >= s.box[2] && y <= s.box[3] && z >= s.floor_z - 1.5f &&
           z <= s.ceiling + 1.0f;
}

double Creatures(const KmrpRoomShape& s, int& count)
{
    count = 0;
    void* server = nullptr;
    void* const area = ServerArea(server);
    if (!area) return 0;
    const std::uint64_t* ids = At<std::uint64_t*>(area, 0x220);
    const int n = At<int>(area, 0x228);
    if (n <= 0 || n > 65536 || !Readable(ids, static_cast<std::size_t>(n) * 8)) return 0;
    const bool listing = area != g_listedArea;
    if (listing) {
        g_listedArea = area;
        g_placeables().clear();
        g_still().clear();
    }
    double total = 0;
    std::size_t seen = 0;
    for (int i = 0; i < n; ++i) {
        void* const object = GetGameObject(server, ids[i]);
        if (!Readable(object, 0x500)) continue;
        const unsigned char type = At<unsigned char>(object, 0x10);
        const float x = At<float>(object, 0xd8), y = At<float>(object, 0xdc), z = At<float>(object, 0xe0);
        if (type == 9) {
            ++seen;
            if (listing) g_placeables().push_back(Placed{x, y, z, At<unsigned char>(object, 0x300)});
            continue;
        }
        if (type != 5 || !Inside(s, x, y, z)) continue;
        void* const follow = At<void*>(object, 0x4f8);
        float r = Readable(follow, 8) ? At<float>(follow, 4) : 0.25f;
        if (!(r > 0.1f)) r = 0.1f;
        if (r > 3.0f) r = 3.0f;
        total += 0.5 * (r / 0.25) * (r / 0.25);
        ++count;
    }
    if (listing) Log("a new area: %d placeables listed once", static_cast<int>(g_placeables().size()));
    if (!listing && seen != g_placeables().size()) g_listedArea = nullptr;
    return total;
}

double Placeables(const KmrpRoomShape& s, const std::string& key, int& count)
{
    const auto found = g_still().find(key);
    if (found != g_still().end()) {
        count = found->second.count;
        return found->second.absorption;
    }
    Still sum;
    for (const Placed& p : g_placeables())
        if (Inside(s, p.x, p.y, p.z)) {
            sum.absorption += RowAbsorption(p.row);
            ++sum.count;
        }
    g_still()[key] = sum;
    count = sum.count;
    return sum.absorption;
}

std::map<std::string, std::vector<KmrpDoorway>>& g_doors() { static auto* kept = new std::map<std::string, std::vector<KmrpDoorway>>; return *kept; }
const std::vector<KmrpDoorway>* DoorwaysOf(const Room& room, const std::string& key)
{
    static const std::vector<KmrpDoorway> none;
    if (!room.name[0]) return &none;   // a record of an area still loading
    auto found = g_doors().find(key);
    if (found == g_doors().end()) {
        std::vector<KmrpDoorway> list;
        const KmrpDoorway* mapped = nullptr;
        const int n = InOverride(room.name, "wok") ? -1 : KmrpReverbMapDoorways(room.name, room.at, &mapped);
        if (n >= 0) {
            list.assign(mapped, mapped + n);
        } else {
            const Paths& p = GamePaths();
            KmrpDoorway measured[256];
            const int got = KmrpMeasureDoorways(p.game.c_str(), p.key.c_str(), room.name, measured, 256);
            if (got > 0) list.assign(measured, measured + got);
            Log("%s (measured): %d doorways", room.name, got);
        }
        found = g_doors().emplace(key, std::move(list)).first;
    }
    return &found->second;
}

std::map<std::string, std::vector<KmrpDoorway>>& g_withBack() { static auto* kept = new std::map<std::string, std::vector<KmrpDoorway>>; return *kept; }
const std::vector<KmrpDoorway>* DoorwaysBothWays(const unsigned char* first, int count, int self,
                                                 const std::vector<KmrpDoorway>& own, const std::string& key)
{
    char where[24];
    std::snprintf(where, sizeof where, "#%d/%d", self, count);
    const std::string full = key + where;
    const auto found = g_withBack().find(full);
    if (found != g_withBack().end()) return &found->second;
    std::vector<KmrpDoorway> all(own);
    for (int j = 0; j < count; ++j) {
        if (j == self) continue;
        const Room other = RoomOf(first + static_cast<std::size_t>(j) * kRecordSize);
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
    return &g_withBack().emplace(full, std::move(all)).first->second;
}

Measured& ShapeOf(const Room& room, const std::string& key)
{
    auto found = g_rooms().find(key);
    if (found != g_rooms().end()) return found->second;
    Measured m;
    if (!InOverride(room.name, "wok") && !InOverride(room.name, "mdl") &&
        KmrpReverbMapRoom(room.name, room.at, &m.shape) == 0) {
        m.read = m.mapped = true;
    } else {
        const Paths& p = GamePaths();
        m.read = KmrpMeasureRoom(p.game.c_str(), p.key.c_str(), room.name, room.at, &m.shape) == 0;
    }
    return g_rooms().emplace(key, m).first->second;
}

void ShapeLine(const char* name, const char* from, const KmrpRoomShape& s)
{
    if (s.floor_area <= 0)
        Log("%s (%s): nothing to measure (no walkable floor); the game's reverb", name, from);
    else if (!s.closed)
        Log("%s (%s): open (a ceiling over %.0f%% of its %.0f m2); the game's reverb", name, from, s.cover * 100,
            s.floor_area);
    else
        Log("%s (%s): %.0f m2, %.1f m high, %.0f m3, %s floor, %s walls, surfaces absorb %.1f m2 of %.0f, doorways "
            "%.1f m2; T60 empty %.2f s",
            name, from, s.floor_area, s.height, s.volume, KmrpReverbMaterialName(s.floor), KmrpReverbMaterialName(s.wall),
            s.absorption, s.surface, s.openings, 0.161 * s.volume / (s.absorption + s.openings));
}

Reverb Work(const Room& room, const std::string& key, bool own, bool changed)
{
    if (!Indoor(room.type)) return Reverb{};
    KmrpRoomShape shape{};
    bool read = false;
    {
        std::lock_guard<std::mutex> lock(g_lock());
        Measured& m = ShapeOf(room, key);
        read = m.read;
        shape = m.shape;
        if (!m.said) {
            m.said = true;
            if (!m.read)
                Log("%s: its walkmesh or model cannot be read; the game's reverb", room.name);
            else
                ShapeLine(room.name, m.mapped ? "map" : "measured", m.shape);
        }
    }
    if (!read || !shape.closed) return Reverb{};
    int creatures = 0, placeables = 0;
    double moving, still;
    {
        std::lock_guard<std::mutex> lock(g_lock());
        moving = Creatures(shape, creatures);
        still = Placeables(shape, key, placeables);
    }
    const double absorption = shape.absorption + shape.openings + still + moving;
    int after = 0;
    const Reverb e = kmrp_reverb::FromRoom(shape.volume, shape.surface, absorption, &after);
    static std::string said;
    if (own && (changed || said != key)) {
        said = key;
        Log("in %s (type %d): %d placeables absorb %.1f m2, %d creatures %.1f m2, of %.1f; decay %.2f s, reflections "
            "%.0f ms, level %+d mB%s",
            room.name, room.type, placeables, still, creatures, moving, absorption, e.decay, e.reflections * 1000,
            e.level, after > kmrp_reverb::kAfterSoundMost ? " (held 6 dB under the sound in the 200 ms after it)" : "");
    }
    return e;
}

void Prepare()
{
    unsigned char* first = nullptr;
    int count = 0;
    if (!RoomRecords(first, count)) return;
    static std::string prepared;
    char area[24];
    std::snprintf(area, sizeof area, "#%d", count);
    // While the area loads its records are there but still empty.
    if (!RoomOf(first).name[0]) return;
    const std::string which = Key(RoomOf(first)) + area;
    if (which == prepared) return;
    prepared = which;
    std::lock_guard<std::mutex> lock(g_lock());
    for (int j = 0; j < count; ++j) {
        const Room room = RoomOf(first + static_cast<std::size_t>(j) * kRecordSize);
        const std::string key = Key(room);
        if (Indoor(room.type)) ShapeOf(room, key);
        DoorwaysOf(room, key);
    }
}

// The rooms across the doorways near the player, as the ambience hook last found them.
struct Near { Room room; float weight; };
Near g_near[kPullsMost];
int g_nearCount = 0;
const float* g_where = nullptr;   // UpdateRoom's position, for the ambience hook just after

// ---- what Windows measures, as targets ---------------------------------------------------------

kmrp_asa::Target Standard(int row)
{
    kmrp_asa::Target t;
    if (row < 0 || row >= 24 || !kmrp_asa::kStandard[row].on) return t;
    const kmrp_asa::RowTarget& r = kmrp_asa::kStandard[row];
    t.on = true;
    t.rt60 = r.rt60;
    t.mids = r.mids;
    t.lows = r.lows;
    t.level = r.level;
    t.reflections = r.reflections;
    return t;
}

// What Windows measures for a room KMRP Reverb works out as E (an indoor row TYPE); the game's own
// row's when E is none (open, or nothing to measure).
kmrp_asa::Target Kmrp(int type, const Reverb& e)
{
    if (!e.valid || !Indoor(type)) return Standard(type);
    const kmrp_asa::KmrpFit& f = kmrp_asa::kKmrpFit[type];
    const double d = std::log(std::max(0.05f, e.decay)), level = e.level / 100.0;
    kmrp_asa::Target t;
    t.on = true;
    t.rt60 = static_cast<float>(std::exp(f.rt60[0] * d + f.rt60[1]));
    t.mids = static_cast<float>(level + f.mids[0] * d + f.mids[1]);
    t.lows = static_cast<float>(level + f.lows[0] * d + f.lows[1]);
    t.level = static_cast<float>(level + f.level[0] * d + f.level[1]);
    t.reflections = e.reflections;
    return t;
}

// The targets mixed by weight: decays on their logarithm, levels in decibels (Windows mixes the
// rows' mB fields so), the reflections as they are. A dry room weighs in at -100 dB, as the
// game's room level of -10000 mB does on Windows.
kmrp_asa::Target Mixed(const kmrp_asa::Target* t, const float* w, int n)
{
    double sum = 0, rt = 0, mids = 0, lows = 0, broad = 0, refl = 0, rtWeight = 0;
    for (int k = 0; k < n; ++k) {
        if (!(w[k] > 0)) continue;
        sum += w[k];
        mids += w[k] * (t[k].on ? t[k].mids : -100.0);
        lows += w[k] * (t[k].on ? t[k].lows : -100.0);
        broad += w[k] * (t[k].on ? t[k].level : -100.0);
        if (t[k].on) {
            rt += w[k] * std::log(t[k].rt60);
            refl += w[k] * t[k].reflections;
            rtWeight += w[k];
        }
    }
    kmrp_asa::Target m;
    if (sum <= 0 || rtWeight <= 0) return m;
    m.on = true;
    m.rt60 = static_cast<float>(std::exp(rt / rtWeight));
    m.reflections = static_cast<float>(refl / rtWeight);
    m.mids = static_cast<float>(mids / sum);
    m.lows = static_cast<float>(lows / sum);
    m.level = static_cast<float>(broad / sum);
    return m;
}

// ---- the preset files -------------------------------------------------------------------------

std::string Base64(const unsigned char* data, std::size_t size)
{
    static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (std::size_t i = 0; i < size; i += 3) {
        const unsigned v = (data[i] << 16) | ((i + 1 < size ? data[i + 1] : 0) << 8) | (i + 2 < size ? data[i + 2] : 0);
        out += digits[(v >> 18) & 63];
        out += digits[(v >> 12) & 63];
        out += i + 1 < size ? digits[(v >> 6) & 63] : '=';
        out += i + 2 < size ? digits[v & 63] : '=';
    }
    return out;
}

void BigEndian(std::vector<unsigned char>& out, std::uint32_t v)
{
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<unsigned char>(v >> s));
}

// An AUMatrixReverb preset (.aupreset) for S, as the grid was measured: the unit's starting values
// (its Medium Hall 3), with the path, its size and density and the EQ set.
std::string WritePreset(const kmrp_asa::Setting& s)
{
    float v[17] = {100, 35, 0.014745f, 0.0614f, 0.014925f, 0.001f, 0.655f, 0.68f, 0.585f, 0.75f, 0.6405f, 0.395605f,
                   1.23037f, 0.4f, 800, 3, 0};
    const kmrp_asa::Size& z = kmrp_asa::kSize[s.size];
    v[1] = z.large ? 100.0f : 0.0f;
    if (z.large) {
        v[3] = z.size;
        v[7] = s.density;
    } else {
        v[2] = z.size;
        v[6] = s.density;
    }
    v[14] = kmrp_asa::kEqFrequency;
    v[15] = kmrp_asa::kEqOctaves;
    v[16] = s.gain;
    if (s.bright >= 0) v[z.large ? 10 : 9] = s.bright;   // Small and Large Brightness
    std::vector<unsigned char> data;
    BigEndian(data, 0);
    BigEndian(data, 0);
    BigEndian(data, 17);
    for (std::uint32_t i = 0; i < 17; ++i) {
        BigEndian(data, i);
        std::uint32_t bits;
        std::memcpy(&bits, &v[i], 4);
        BigEndian(data, bits);
    }
    const char* tmp = std::getenv("TMPDIR");
    std::string dir = tmp && *tmp ? tmp : "/tmp";
    if (dir.back() == '/') dir.pop_back();
    State& state = TheState();
    state.presetFile = (state.presetFile + 1) % 2;   // two names in turn: the one loaded is not the one written
    const std::string path = dir + "/kmrp-reverb-" + std::to_string(getpid()) + "-" +
                             std::to_string(state.presetFile) + ".aupreset";
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return std::string();
    std::fprintf(f,
                 "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                 "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
                 "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                 "<plist version=\"1.0\">\n<dict>\n"
                 "\t<key>data</key>\n\t<data>%s</data>\n"
                 "\t<key>manufacturer</key>\n\t<integer>1634758764</integer>\n"
                 "\t<key>name</key>\n\t<string>KMRP</string>\n"
                 "\t<key>render-quality</key>\n\t<integer>127</integer>\n"
                 "\t<key>subtype</key>\n\t<integer>1836213622</integer>\n"
                 "\t<key>type</key>\n\t<integer>1635083896</integer>\n"
                 "\t<key>version</key>\n\t<integer>0</integer>\n"
                 "</dict>\n</plist>\n",
                 Base64(data.data(), data.size()).c_str());
    return std::fclose(f) == 0 ? path : std::string();
}

// ---- sending it -------------------------------------------------------------------------------

constexpr double kFadeSeconds = 0.5;   // KMRP Reverb's fade between rooms (Windows' kFadeMs)

void SetLevelGain(float level, float gain)
{
    Shown& s = TheState().shown;
    if (s.sent && std::fabs(level - s.level) < 0.05f && std::fabs(gain - s.gain) < 0.05f) return;
    al::Listener(al::kLevel, level);
    if (al::kEqGain) al::Listener(al::kEqGain, gain);
    s.level = level;
    s.gain = gain;
    s.sent = true;
}

// The setting for this frame: a preset when the room's decay changed, the level and the EQ eased
// there (KMRP) or set at once (Standard).
void Apply(const kmrp_asa::Setting& own, const kmrp_asa::Target& heard, bool fade)
{
    State& state = TheState();
    Shown& s = state.shown;
    if (!own.on || !heard.on) {
        // Dry (the game's "none", or a room that sends nothing): the reverb as low as it goes for
        // the sounds that start now; the tail rings out.
        s.fading = false;
        SetLevelGain(kmrp_asa::kLevelLowest, s.sent ? s.gain : 0.0f);
        return;
    }
    // A preset is kept while the decay it gives is within 15% of the room's (the creatures in a
    // room move it by a percent or two each second): a new one would stop the tail ringing, and
    // Fit below makes the levels right with the preset loaded.
    const bool keep = s.presetValid && s.preset.size == own.size && s.preset.expect.rt60 > 0 && own.expect.rt60 > 0 &&
                      std::fabs(std::log(own.expect.rt60 / s.preset.expect.rt60)) < 0.15;
    if (!keep) {
        const std::string path = WritePreset(own);
        const al::ALenum e = path.empty() ? -1 : al::SetListener(al::kPreset, const_cast<char*>(path.c_str()),
                                                                 static_cast<al::ALuint>(path.size() + 1));
        if (!path.empty()) std::remove(path.c_str());
        if (e != 0) {
            Log("reverb: the preset was refused (%d); %s", e, path.c_str());
            s.presetValid = false;
            return;
        }
        if (al::kEqFrequency) al::Listener(al::kEqFrequency, kmrp_asa::kEqFrequency);
        if (al::kEqWidth) al::Listener(al::kEqWidth, kmrp_asa::kEqOctaves);
        s.preset = own;
        s.presetValid = true;
        s.sent = false;   // the preset set the EQ to its own gain
        Log("reverb: preset %s %.3f, density %.3f, brightness %.2f (decay %.2f s heard)",
            kmrp_asa::kSize[own.size].large ? "large" : "small", kmrp_asa::kSize[own.size].size, own.density,
            own.bright >= 0 ? own.bright : kmrp_asa::kBrightDefault[kmrp_asa::kSize[own.size].large ? 1 : 0], own.expect.rt60);
    }
    const kmrp_asa::Setting fit = kmrp_asa::Fit(heard, s.preset.size, s.preset.density, kmrp_asa::kSend, s.preset.bright);
    if (!fit.on) return;
    const double now = Now();
    if (!fade || !s.sent) {
        s.fading = false;
        SetLevelGain(fit.level, fit.gain);
        return;
    }
    if (std::fabs(fit.level - s.goalLevel) > 0.05f || std::fabs(fit.gain - s.goalGain) > 0.05f) {
        s.fromLevel = s.level;
        s.fromGain = s.gain;
        s.goalLevel = fit.level;
        s.goalGain = fit.gain;
        s.fadeStart = now;
        s.fading = true;
    }
    if (s.fading) {
        const double t = std::min(1.0, (now - s.fadeStart) / kFadeSeconds);
        SetLevelGain(static_cast<float>(s.fromLevel + (s.goalLevel - s.fromLevel) * t),
                     static_cast<float>(s.fromGain + (s.goalGain - s.fromGain) * t));
        if (t >= 1.0) s.fading = false;
    }
}

// ---- the sounds' sends --------------------------------------------------------------------------

constexpr float kDrierWithin = 2.0f;                 // m (Windows' K1Miles3D.cpp)
constexpr float kNearestDrier = 0.015848932f;        // -18 dB in power
constexpr float kMostSend = 0.25f;                   // the direct sound loses 1.25 dB at most

float Distance(al::ALuint source, float& reference)
{
    float at[3] = {}, ear[3] = {};
    al::GetSourcefv(source, al::POSITION, at);
    al::ALint relative = 0;
    al::GetSourcei(source, al::SOURCE_RELATIVE, &relative);
    if (!relative) al::GetListenerfv(al::POSITION, ear);
    reference = 1;
    al::GetSourcef(source, al::REFERENCE_DISTANCE, &reference);
    const float dx = at[0] - ear[0], dy = at[1] - ear[1], dz = at[2] - ear[2];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// A 3D source's send: kSend; nearer than its minimum distance (at most 2 m) less under KMRP Reverb,
// 20 log10(d / start) dB, at most 18; beyond it under Standard Reverb as much more as its direct
// sound has fallen (the game's rows keep the reverb whole with distance), at most kMostSend.
// A 2D sound (listener-relative: the sample's position never set, +0x50 clear) has none, as the
// game's 2D samples have no room effect on Windows.
float SendFor(al::ALuint source, bool kmrp)
{
    al::ALint relative = 0;
    al::GetSourcei(source, al::SOURCE_RELATIVE, &relative);
    if (relative) return 0.0f;
    float reference = 1;
    const float d = Distance(source, reference);
    float send = kmrp_asa::kSend;
    if (kmrp) {
        const float start = std::min(reference, kDrierWithin);
        if (start > 0 && d < start) send *= std::max(kNearestDrier, (d / start) * (d / start));
    } else if (d > reference && reference > 0) {
        const al::ALint model = al::GetInteger(al::DISTANCE_MODEL);
        if (model == al::INVERSE_DISTANCE || model == al::INVERSE_DISTANCE_CLAMPED) {
            float rolloff = 1, most = 1e30f;
            al::GetSourcef(source, al::ROLLOFF_FACTOR, &rolloff);
            al::GetSourcef(source, al::MAX_DISTANCE, &most);
            const float r = model == al::INVERSE_DISTANCE_CLAMPED ? std::min(d, most) : d;
            const float gain = reference / (reference + rolloff * (r - reference));
            if (gain > 0) send = std::min(kMostSend, send / (gain * gain));
        }
    }
    return send;
}

void SetSend(al::ALuint source, float send)
{
    al::SetSource(al::kSend, source, &send, sizeof send);
}

bool HrtfWanted();

void Track(al::ALuint source)
{
    State& state = TheState();
    if (!state.ready || !TheChoices().eax) return;
    const float send = SendFor(source, TheChoices().kmrp);
    SetSend(source, send);
    if (al::SetSourceQuality && state.hrtfApplied) al::SetSourceQuality(source, state.hrtfInForce ? al::kHigh : al::kLow);
    std::lock_guard<std::mutex> lock(state.sources.lock);
    state.sources.sends[source] = send;
}

void UpdateSends()
{
    State& state = TheState();
    const bool kmrp = TheChoices().kmrp;
    std::lock_guard<std::mutex> lock(state.sources.lock);
    for (auto it = state.sources.sends.begin(); it != state.sources.sends.end();) {
        al::ALint playing = 0;
        if (al::IsSource(it->first)) al::GetSourcei(it->first, al::SOURCE_STATE, &playing);
        if (playing != al::PLAYING && playing != al::PAUSED) {
            it = state.sources.sends.erase(it);
            continue;
        }
        const float send = SendFor(it->first, kmrp);
        if (std::fabs(send - it->second) > 0.02f * it->second || (send == 0.0f) != (it->second == 0.0f)) {
            SetSend(it->first, send);
            it->second = send;
        }
        ++it;
    }
}

// Every source back to no send (EAX turned off): the game's own dry sound.
void Unsend()
{
    State& state = TheState();
    std::lock_guard<std::mutex> lock(state.sources.lock);
    for (const auto& item : state.sources.sends)
        if (al::IsSource(item.first)) SetSend(item.first, 0.0f);
    state.sources.sends.clear();
}

// ---- Headphones 3D ------------------------------------------------------------------------------

// Core Audio through dlsym: the default output's data source ('hdpn' headphones) and transport
// (Bluetooth). Asked every two seconds.
bool AskHeadphones()
{
    struct Address { std::uint32_t selector, scope, element; };
    using Get = int (*)(std::uint32_t, const Address*, std::uint32_t, const void*, std::uint32_t*, void*);
    using Has = unsigned char (*)(std::uint32_t, const Address*);
    static const Get get = reinterpret_cast<Get>(dlsym(RTLD_DEFAULT, "AudioObjectGetPropertyData"));
    static const Has has = reinterpret_cast<Has>(dlsym(RTLD_DEFAULT, "AudioObjectHasProperty"));
    if (!get || !has) return false;
    const auto code = [](const char* s) {
        return (std::uint32_t(s[0]) << 24) | (std::uint32_t(s[1]) << 16) | (std::uint32_t(s[2]) << 8) | std::uint32_t(s[3]);
    };
    const Address output{code("dOut"), code("glob"), 0};
    std::uint32_t device = 0, size = sizeof device;
    if (get(1, &output, 0, nullptr, &size, &device) != 0 || !device) return false;
    std::uint32_t transport = 0;
    size = sizeof transport;
    const Address tran{code("tran"), code("glob"), 0};
    if (get(device, &tran, 0, nullptr, &size, &transport) == 0 &&
        (transport == code("blue") || transport == code("blea")))
        return true;
    const Address source{code("ssrc"), code("outp"), 0};
    if (!has(device, &source)) return false;
    std::uint32_t data = 0;
    size = sizeof data;
    return get(device, &source, 0, nullptr, &size, &data) == 0 && data == code("hdpn");
}

bool HrtfWanted()
{
    const Choices& c = TheChoices();
    if (!c.eax) return false;
    if (c.hrtf == kmrp::reverb::kOn) return true;
    if (c.hrtf == kmrp::reverb::kOff) return false;
    return TheState().headphones;
}

void ApplyHrtf(bool force)
{
    State& state = TheState();
    const double now = Now();
    if (now - state.headphonesAt >= 2.0) {
        state.headphonesAt = now;
        const bool h = AskHeadphones();
        if (h != state.headphones) Log("headphones: %s", h ? "reported" : "none");
        state.headphones = h;
    }
    const bool want = HrtfWanted();
    if (!force && state.hrtfApplied && want == state.hrtfInForce) return;
    if (!al::SetQuality || !al::kHigh || !al::kLow) return;
    al::SetQuality(want ? al::kHigh : al::kLow);
    if (al::SetSourceQuality) {
        std::lock_guard<std::mutex> lock(state.sources.lock);
        for (const auto& item : state.sources.sends)
            if (al::IsSource(item.first)) al::SetSourceQuality(item.first, want ? al::kHigh : al::kLow);
    }
    state.hrtfInForce = want;
    state.hrtfApplied = true;
    Log("Headphones 3D: %s (%s)", want ? "on" : "off",
        TheChoices().hrtf == kmrp::reverb::kOn ? "On" : TheChoices().hrtf == kmrp::reverb::kOff ? "Off" : "Auto");
}

// ---- F8 ----------------------------------------------------------------------------------------
// Windows' F8 (K1RoomReverb.cpp, ToggleKey): KMRP Reverb and Standard Reverb swapped, with the
// game's bark bubble saying which. On a Mac keyboard F8 is fn+F8 unless the F keys are set to be
// standard function keys. Read only while the game is the active application.

void Say(const char* text)
{
    void* const app = ClientApp();
    if (!app) return;
    void* const gui = GetInGameGui(app);
    if (!Readable(gui, 0x100)) return;
    alignas(8) unsigned char line[16] = {};
    StringCtor(line, text);
    alignas(8) unsigned char voice[16] = {};
    BarkString(app, 0x7F000000ULL, line, voice, 0);
    StringDtor(line);
}

bool GameActive()
{
    static void* const cls = [] {
        auto get = reinterpret_cast<void* (*)(const char*)>(dlsym(RTLD_DEFAULT, "objc_getClass"));
        return get ? get("NSApplication") : nullptr;
    }();
    static auto const sel = reinterpret_cast<void* (*)(const char*)>(dlsym(RTLD_DEFAULT, "sel_registerName"));
    static void* const message = dlsym(RTLD_DEFAULT, "objc_msgSend");
    if (!cls || !sel || !message) return false;
    void* const app = reinterpret_cast<void* (*)(void*, void*)>(message)(cls, sel("sharedApplication"));
    if (!app) return false;
    return reinterpret_cast<signed char (*)(void*, void*)>(message)(app, sel("isActive")) != 0;
}

void ToggleKey()
{
    using KeyState = bool (*)(int, std::uint16_t);
    static const KeyState keyState = reinterpret_cast<KeyState>(dlsym(RTLD_DEFAULT, "CGEventSourceKeyState"));
    if (!keyState) return;
    static bool down = false;
    const bool pressed = keyState(1 /* combined session state */, 0x64 /* kVK_F8 */) && GameActive();
    if (pressed == down) return;
    down = pressed;
    if (!pressed) return;
    if (!kmrp::reverb::Available()) {
        Say("Reverb: not available on this Mac");
        return;
    }
    if (!TheChoices().eax) {
        Say("Reverb: EAX is off (Options, Sound, Advanced)");
        return;
    }
    kmrp::reverb::ChooseKmrp(!TheChoices().kmrp);
    Say(TheChoices().kmrp ? "KMRP Reverb" : "Standard Reverb");
}

// ---- once a frame ------------------------------------------------------------------------------

// The context the game made: found, ASA's reverb looked for and switched on. False while there is
// none, or ASA is not there (then never asked again).
bool Context()
{
    State& state = TheState();
    if (state.unavailable || !al::Linked()) return false;
    void* const context = al::GetCurrentContext();
    if (!context) return false;
    if (context == state.context) return state.ready;
    state.context = context;
    state.shown = Shown{};
    state.hrtfApplied = false;
    {
        std::lock_guard<std::mutex> lock(state.sources.lock);
        state.sources.sends.clear();
    }
    state.ready = al::Resolve(al::GetContextsDevice(context));
    if (!state.ready) {
        state.unavailable = true;
        Log("OpenAL: no ALC_EXT_ASA on this Mac; no reverb");
        return false;
    }
    Log("OpenAL: ASA reverb found; EAX %s, %s Reverb, Headphones 3D %s", TheChoices().eax ? "on" : "off",
        TheChoices().kmrp ? "KMRP" : "Standard",
        TheChoices().hrtf == kmrp::reverb::kOn ? "On" : TheChoices().hrtf == kmrp::reverb::kOff ? "Off" : "Auto");
    return true;
}

void SwitchReverb(bool on)
{
    Shown& s = TheState().shown;
    if (s.on == on) return;
    al::ALuint value = on ? 1 : 0;
    al::SetListener(al::kOn, &value, sizeof value);
    s.on = on;
    if (!on) Unsend();
    Log("reverb %s", on ? "on" : "off");
}

void RoomFrame()
{
    State& state = TheState();
    Choices& choices = TheChoices();
    const int env = Environment();
    const bool changedChoice = state.choiceSeen != choices.version;
    state.choiceSeen = choices.version;
    if (!choices.kmrp || !g_room().name[0] || GamePaths().key.empty()) {
        // Standard Reverb: the game's row as Windows measures it, switched at once.
        g_roomChanged = false;
        const kmrp_asa::Target t = Standard(env);
        static int saidRow = -2;
        if (env != saidRow || changedChoice) {
            saidRow = env;
            if (env >= 0) Log("Standard Reverb: row %d", env);
        }
        Apply(kmrp_asa::Choose(t), t, false);
        return;
    }
    static bool readAhead = false;
    if (!readAhead) {
        readAhead = true;
        g_queue().Queue(ReadAhead);
    }
    Prepare();
    static double last = 0;
    static std::map<std::string, Reverb> worked;
    const double now = Now();
    const bool changed = g_roomChanged || changedChoice;
    if (changed || now - last >= 1.0) {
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
    // The room the player is in takes the game's row as the game sends it (env), as Windows' Adjust
    // works on the row sent; its own reverb is the room's.
    const int ownType = env >= 0 ? env : g_room().type;
    const kmrp_asa::Target own = Kmrp(ownType, reverbOf(g_room(), true));
    kmrp_asa::Target targets[kPullsMost + 1] = {own};
    float weights[kPullsMost + 1] = {1.0f};
    int n = 1;
    for (int k = 0; k < g_nearCount && k < kPullsMost; ++k) {
        targets[n] = Kmrp(g_near[k].room.type, reverbOf(g_near[k].room, false));
        weights[n] = g_near[k].weight;
        weights[0] -= g_near[k].weight;
        ++n;
    }
    if (weights[0] < 0) weights[0] = 0;
    const kmrp_asa::Target heard = n > 1 ? Mixed(targets, weights, n) : own;
    // A dry room of its own still hears the rooms across its doorways, as Windows' mix of rows
    // weighs the dry one in at -100 dB: the preset is then the blend's.
    Apply(kmrp_asa::Choose(own.on ? own : heard), heard, !changedChoice);
}

void Frame()
{
    if (!Context()) return;
    Choices& choices = TheChoices();
    if (!choices.eaxWritten) {   // over the 0 the game's start-up wrote
        choices.eaxWritten = true;
        WriteIni("Sound Options", "EAX", choices.eax ? "3" : "0");
    }
    ToggleKey();
    ApplyHrtf(false);
    SwitchReverb(choices.eax);
    if (!choices.eax) return;
    RoomFrame();
    UpdateSends();
}

}  // namespace

// ---- the hooks ----------------------------------------------------------------------------------

// SampleOpenAL::Play (its vtable's slot at 0x10058f060; how a sound starts) and Pause(bool) with
// false (a paused one going on, slot 0x10058f070) at their entries: the sound about to play is
// tracked, with its send (and the rendering quality Headphones 3D asks for) set before it starts.
// Every sound: the game places a 3D one (SetPosition, 0x1000529a8, sets +0x50 and makes the source
// world-placed) also after it starts, and UpdateSends gives it its send then. *Corrected
// 2026-12-09:* until then only Pause(false) was hooked and only a sample with +0x50 already set
// tracked, so the sounds that start through Play, nearly all of them, footsteps too, had no send:
// no reverb, and KMRP and Standard Reverb sounded the same (the maintainer, in the Enclave).
static void StartSample(void* sample)
{
    if (!Readable(sample, 0x58) || !TheState().ready) return;
    const al::ALuint source = At<al::ALuint>(sample, 0x18);
    if (!source || !al::IsSource(source)) return;
    Track(source);
}

extern "C" __attribute__((visibility("default"))) void KmrpSoundStart(void* sample)
{
    StartSample(sample);
}

extern "C" __attribute__((visibility("default"))) void KmrpSoundPlay(void* sample, int pause)
{
    if (!pause) StartSample(sample);
}

// CClientExoAppInternal::UpdateRoom, before GetRoomIndex: the position it was given.
extern "C" __attribute__((visibility("default"))) void KmrpRoomPosition(const float* where)
{
    g_where = Readable(where, 12) ? where : nullptr;
}

namespace {
int AmbientScale(void* record)
{
    g_nearCount = 0;
    if (!Readable(record, kRecordSize)) return 1;
    // The room the game is in (Windows' KmrpReverbRoomK1, at the environment's call just before).
    {
        const Room r = RoomOf(record);
        if (std::strncmp(g_room().name, r.name, 16) || g_room().type != r.type || std::memcmp(g_room().at, r.at, sizeof r.at)) {
            g_room() = r;
            g_roomChanged = true;
            Log("room %s, preset type %d (the game's row %d)", r.name, r.type, Environment());
        }
    }
    float scale = At<float>(record, kRecordAmbience);
    unsigned char* first = nullptr;
    int count = 0;
    bool blended = false;
    const float* at = g_where;
    g_where = nullptr;
    if (TheChoices().kmrp && TheChoices().eax && TheState().ready && at && Readable(at, 12) &&
        !GamePaths().key.empty() && RoomRecords(first, count)) {
        const std::ptrdiff_t offset = static_cast<unsigned char*>(record) - first;
        if (offset >= 0 && offset % static_cast<std::ptrdiff_t>(kRecordSize) == 0 &&
            offset / static_cast<std::ptrdiff_t>(kRecordSize) < count) {
            blended = true;
            const Room room = RoomOf(record);
            const int self = static_cast<int>(offset / static_cast<std::ptrdiff_t>(kRecordSize));
            KmrpDoorwayPull pulls[kPullsMost];
            int n = 0;
            {
                std::lock_guard<std::mutex> lock(g_lock());
                const std::string key = Key(room);
                const std::vector<KmrpDoorway>* doors = DoorwaysOf(room, key);
                doors = DoorwaysBothWays(first, count, self, *doors, key);
                n = kmrp_doorway_add(doors->data(), static_cast<int>(doors->size()), self, at[0], at[1],
                                     KMRP_DOORWAY_REACH, pulls, 0, kPullsMost);
                int across[kPullsMost];
                const int direct = n;
                for (int k = 0; k < direct; ++k) across[k] = pulls[k].room;
                for (int k = 0; k < direct; ++k) {
                    if (across[k] < 0 || across[k] >= count) continue;
                    const Room other = RoomOf(first + static_cast<std::size_t>(across[k]) * kRecordSize);
                    const std::string otherKey = Key(other);
                    const std::vector<KmrpDoorway>* theirs = DoorwaysOf(other, otherKey);
                    theirs = DoorwaysBothWays(first, count, across[k], *theirs, otherKey);
                    n = kmrp_doorway_add(theirs->data(), static_cast<int>(theirs->size()), self, at[0], at[1],
                                         KMRP_DOORWAY_REACH, pulls, n, kPullsMost);
                }
                kmrp_doorway_normalise(pulls, n);
            }
            float mixed = scale, left = 1.0f;
            for (int k = 0; k < n; ++k) {
                if (pulls[k].room < 0 || pulls[k].room >= count) continue;
                const unsigned char* across = first + static_cast<std::size_t>(pulls[k].room) * kRecordSize;
                mixed += pulls[k].weight * At<float>(across, kRecordAmbience);
                left -= pulls[k].weight;
                g_near[g_nearCount++] = Near{RoomOf(across), pulls[k].weight};
            }
            scale = mixed - (1.0f - left) * scale;
        }
    }
    void* const sound = *kExoSound;
    if (!Readable(sound, 8)) return 1;
    void* const inner = At<void*>(sound, 0);
    static double sentAt = 0;
    const double now = Now();
    if (Readable(inner, 0x28)) {
        if (At<float>(inner, 0x24) == scale) return 1;
        if (blended && now - sentAt < 0.15) return 1;   // Windows' kAmbientSendGapMs
    }
    sentAt = now;
    SetDesiredAmbientScale(sound, scale);
    return 1;
}
}  // namespace

// CClientExoAppInternal::UpdateRoom's last call, the ambience set to the room's volume: made here,
// with KMRP Reverb the blend of the room's and those across the doorways near. Always 1: the call
// has been made, and UpdateRoom leaves through its own epilogue (0x100269b6f).
extern "C" __attribute__((visibility("default"))) int KmrpRoomAmbience(void* record)
{
    try {
        return AmbientScale(record);
    } catch (...) {
        g_nearCount = 0;
        void* const sound = *kExoSound;
        if (Readable(record, kRecordSize) && Readable(sound, 8))
            SetDesiredAmbientScale(sound, At<float>(record, kRecordAmbience));
        return 1;
    }
}

// ---- for the options page and layout.cpp ---------------------------------------------------------

namespace kmrp {
namespace reverb {

void Frame(void*)
{
    static int told = 0;
    try {
        ::Frame();
    } catch (const std::exception& e) {
        if (told < 5) { ++told; Log("the frame stopped: %s", e.what()); }
    } catch (...) {
        if (told < 5) { ++told; Log("the frame stopped"); }
    }
}

bool Available() { return !TheState().unavailable; }
bool EaxOn() { return TheChoices().eax && Available(); }

void SetEax(bool on)
{
    Choices& c = TheChoices();
    if (c.eax == on) return;
    c.eax = on;
    ++c.version;
    WriteIni("Sound Options", "EAX", on ? "3" : "0");
    Log("EAX %s", on ? "on" : "off");
}

bool KmrpChosen() { return TheChoices().kmrp; }

void ChooseKmrp(bool kmrp)
{
    Choices& c = TheChoices();
    if (c.kmrp == kmrp) return;
    c.kmrp = kmrp;
    ++c.version;
    g_roomChanged = true;
    WriteIni("KMRP Sound", "Reverb", kmrp ? "1" : "0");
    Log(kmrp ? "KMRP Reverb chosen" : "Standard Reverb chosen");
}

int HrtfSaved() { return TheChoices().hrtf; }

void ChooseHrtf(int mode)
{
    Choices& c = TheChoices();
    if (mode != kOn && mode != kOff) mode = kAuto;
    if (c.hrtf == mode) return;
    c.hrtf = mode;
    WriteIni("KMRP Sound", "Headphones3D", mode == kOn ? "On" : mode == kOff ? "Off" : "Auto");
}

bool HrtfInForce() { return TheState().hrtfApplied && TheState().hrtfInForce; }
bool Headphones() { return TheState().headphones; }

}  // namespace reverb
}  // namespace kmrp
