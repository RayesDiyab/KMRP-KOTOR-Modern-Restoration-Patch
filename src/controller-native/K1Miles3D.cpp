// The game's 3D sound calls into Miles: written down, and given EAX on OpenAL Soft (issue 117,
// docs/eax-openal-soft.md). EAX is on unless configs\kmrp.ini turns it off (since 2026-12-07,
// the maintainer: "default on from now on because it works"); the trace is off unless asked for.
// In [Sound]:
//
//     miles-trace=1     the calls are written to KMRP\logs\kmrp-miles.log
//     openal-eax=0      no EAX providers of KMRP's own (on by default: played through
//                       KMRP\soft_oal.dll, which KMRP's installer puts there)
//
// With either, from DllMain, before CExoSound::CExoSound (0x005D5BC0) runs, the 26 slots of
// swkotor.exe's mss32.dll imports that are 3D calls hold the functions below. A call on a handle
// that is not KMRP's goes to Miles's own with the same arguments, bit for bit: every argument is
// four bytes on the stack (the names' @N), none of the 26 returns a float, and Miles's return value
// is handed back as it came.
//
// The providers. CExoSoundInternal::Initialize (0x005DA8A0) keeps the providers that open, gives
// each the eax value of its SoundProvider.2da row by name, and takes the LAST that matches the
// EAX level chosen. After Miles's own, AIL_enumerate_3D_providers here names three more, exactly
// as rows 1 to 3 do: "Creative Labs EAX (TM)", "... EAX 2 (TM)", "... EAX 3 (TM)". They open when
// OpenAL Soft opens a device with EAX 3, so the EAX row of the Advanced Sound panel goes to 3 on
// any PC, and once chosen they win over Msseax.m3d's (no game file changes). Their voices are
// OpenAL sources: PCM WAV only so far (measured: the game's 3D voices are 16-bit mono PCM). A
// room is the game's table row (0x0074C610, 0x70 bytes, laid out as EAX 3's reverb properties),
// sent whole in one EAXSet when the game sends its first field, "EAX2 environment size" (the
// game misnames three of the others), as KMRP Reverb changes it for the room (K1RoomReverb.cpp), and
// again whenever KMRP Reverb's measure of the room changes. Obstruction and the effects level go to the source's EAX
// obstruction and room level. Positions undo the game's Z flip: OpenAL is right-handed. A sound
// that stops the moment it is played means OpenAL Soft's device went away (2026-12-07: every
// footstep silent in the test game while the game's other sounds played); the device is then
// opened again on the default output (al::Recover). How this follows OpenAL Soft's own guidance
// (closing at quit, Windows' default output followed, EAX tried at start, updates once a frame):
// docs/eax-openal-soft.md, section 10.
#include "K1EngineAddresses.h"
#include "K1EngineMemory.h"
#include "K1HrtfPolicy.h"
#include "K1Miles3D.h"
#include "K1RoomReverb.h"
#include "K1RuntimeEngine.h"
#include "K1WavImage.h"
#include "KmrpOptions.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <share.h>

namespace {

using U = std::uint32_t;

FILE* g_log = nullptr;
CRITICAL_SECTION g_lock;
DWORD g_start = 0;
DWORD g_lastSummary = 0;

float AsFloat(U v)
{
    float f;
    std::memcpy(&f, &v, sizeof f);
    return f;
}

void Line(const char* text)
{
    if (!g_log) return;
    std::fprintf(g_log, "%8.3f %s\n", (GetTickCount() - g_start) / 1000.0, text);
}

void Rare(const char* format, ...)
{
    if (!g_log) return;
    char text[400];
    va_list list;
    va_start(list, format);
    std::vsnprintf(text, sizeof text, format, list);
    va_end(list);
    Line(text);
    std::fflush(g_log);
}

// The room preset table the game sends from (0x005D66D0): 24 rows of 0x70 bytes.
constexpr U kRoomTable = K1_ROOM_REVERB_TABLE;
constexpr U kRoomRow = 0x70;

// ---- the trace's counters for the calls made every frame --------------------------------------

struct Hot {
    const char* name;
    int args;            // after the handle
    unsigned calls;
    float lo[6], hi[6];
    std::int32_t ilo[6], ihi[6];
};

// The listener is opened and closed again for each position and orientation (measured
// 2026-12-07: 1,206 of each in 5 s), so those two are counted too.
enum HotId { kPosition, kOrientation, kVolume, kObstruction, kEffects, kStatus, kOffsetGet, kOffsetSet, kRate,
             kListenerOpen, kListenerClose, kHotCount };
Hot g_hot[kHotCount] = {
    {"AIL_set_3D_position", 3}, {"AIL_set_3D_orientation", 6}, {"AIL_set_3D_sample_volume", 1},
    {"AIL_set_3D_sample_obstruction", 1}, {"AIL_set_3D_sample_effects_level", 1}, {"AIL_3D_sample_status", 1},
    {"AIL_3D_sample_offset", 1}, {"AIL_set_3D_sample_offset", 1}, {"AIL_set_3D_sample_playback_rate", 1},
    {"AIL_open_3D_listener", 1}, {"AIL_close_3D_listener", 0},
};

void Summary()
{
    const DWORD now = GetTickCount();
    if (now - g_lastSummary < 5000) return;
    g_lastSummary = now;
    for (Hot& h : g_hot) {
        if (!h.calls) continue;
        char text[600];
        int at = std::snprintf(text, sizeof text, "summary %s: %u calls", h.name, h.calls);
        for (int i = 0; i < h.args && at < static_cast<int>(sizeof text) - 80; ++i)
            at += std::snprintf(text + at, sizeof text - at, "; arg%d float %g..%g int %d..%d", i + 1, h.lo[i], h.hi[i],
                                h.ilo[i], h.ihi[i]);
        Line(text);
        h.calls = 0;
    }
    std::fflush(g_log);
}

// `values` are the arguments after the handle; for a getter, its result.
void Count(HotId id, U handle, const U* values)
{
    if (!g_log) return;
    Hot& h = g_hot[id];
    for (int i = 0; i < h.args; ++i) {
        const float f = AsFloat(values[i]);
        const std::int32_t n = static_cast<std::int32_t>(values[i]);
        if (!h.calls || f < h.lo[i]) h.lo[i] = f;
        if (!h.calls || f > h.hi[i]) h.hi[i] = f;
        if (!h.calls || n < h.ilo[i]) h.ilo[i] = n;
        if (!h.calls || n > h.ihi[i]) h.ihi[i] = n;
    }
    static unsigned shown[kHotCount] = {};
    if (shown[id] < 16) {
        ++shown[id];
        char text[300];
        int at = std::snprintf(text, sizeof text, "%s(%08X", h.name, handle);
        for (int i = 0; i < h.args; ++i)
            at += std::snprintf(text + at, sizeof text - at, ", %08X=%g", values[i], AsFloat(values[i]));
        std::snprintf(text + at, sizeof text - at, ")");
        Line(text);
    }
    ++h.calls;
    Summary();
}

namespace al { void Upkeep(); }

// Every call into KMRP's sound takes the lock, then keeps OpenAL Soft up to date (al::Upkeep).
struct Guard {
    Guard() { EnterCriticalSection(&g_lock); al::Upkeep(); }
    ~Guard() { LeaveCriticalSection(&g_lock); }
};

// ---- OpenAL Soft, loaded from KMRP\soft_oal.dll --------------------------------------------

namespace al {
constexpr int SOURCE_RELATIVE = 0x202, PITCH = 0x1003, POSITION = 0x1004, LOOPING = 0x1007, BUFFER = 0x1009,
              GAIN = 0x100A, ORIENTATION = 0x100F, SOURCE_STATE = 0x1010, PLAYING = 0x1012, PAUSED = 0x1013,
              REFERENCE_DISTANCE = 0x1020, ROLLOFF_FACTOR = 0x1021, MAX_DISTANCE = 0x1023, BYTE_OFFSET = 0x1026,
              FORMAT_MONO8 = 0x1100, FORMAT_MONO16 = 0x1101, FORMAT_STEREO8 = 0x1102, FORMAT_STEREO16 = 0x1103,
              INVERSE_DISTANCE_CLAMPED = 0xD002;

struct Guid {
    std::uint32_t a;
    std::uint16_t b, c;
    std::uint8_t d[8];
};
// From OpenAL Soft's al/eax/api.h (the EAX 3 SDK's own values).
constexpr Guid kEax30Listener = {0xA8FA6882, 0xB476, 0x11D3, {0xBD, 0xB9, 0x00, 0xC0, 0xF0, 0x2D, 0xDF, 0x87}};
constexpr Guid kEax30Buffer = {0xA8FA6881, 0xB476, 0x11D3, {0xBD, 0xB9, 0x00, 0xC0, 0xF0, 0x2D, 0xDF, 0x87}};
constexpr unsigned kListenerAll = 1;      // EAXREVERB_ALLPARAMETERS
constexpr unsigned kSourceRoom = 7;       // EAXSOURCE_ROOM
constexpr unsigned kSourceObstruction = 9;  // EAXSOURCE_OBSTRUCTION

#define AL_FN(name, ret, ...) using name##Fn = ret(__cdecl*)(__VA_ARGS__); name##Fn name = nullptr;
AL_FN(alcOpenDevice, void*, const char*)
AL_FN(alcCreateContext, void*, void*, const int*)
AL_FN(alcMakeContextCurrent, char, void*)
AL_FN(alcDestroyContext, void, void*)
AL_FN(alcCloseDevice, char, void*)
AL_FN(alIsExtensionPresent, char, const char*)
AL_FN(alGetProcAddress, void*, const char*)
AL_FN(alGetError, int, void)
AL_FN(alDistanceModel, void, int)
AL_FN(alGenSources, void, int, unsigned*)
AL_FN(alDeleteSources, void, int, const unsigned*)
AL_FN(alGenBuffers, void, int, unsigned*)
AL_FN(alDeleteBuffers, void, int, const unsigned*)
AL_FN(alBufferData, void, unsigned, int, const void*, int, int)
AL_FN(alSourcei, void, unsigned, int, int)
AL_FN(alSourcef, void, unsigned, int, float)
AL_FN(alSource3f, void, unsigned, int, float, float, float)
AL_FN(alGetSourcei, void, unsigned, int, int*)
AL_FN(alSourcePlay, void, unsigned)
AL_FN(alSourcePause, void, unsigned)
AL_FN(alSourceStop, void, unsigned)
AL_FN(alListener3f, void, int, float, float, float)
AL_FN(alListenerfv, void, int, const float*)
AL_FN(alcGetIntegerv, void, void*, int, int, int*)
AL_FN(alcGetString, const char*, void*, int)
AL_FN(alcIsExtensionPresent, char, void*, const char*)
AL_FN(alcGetProcAddress, void*, void*, const char*)
AL_FN(EAXSet, int, const Guid*, unsigned, unsigned, void*, unsigned)
AL_FN(alcReopenDeviceSOFT, char, void*, const char*, const int*)
// Optional: ALC_SOFT_system_events and AL_SOFT_deferred_updates (OpenAL Soft has both since 1.23).
using EventProc = void(__cdecl*)(int, int, void*, int, const char*, void*);
AL_FN(alcEventControlSOFT, char, int, const int*, char)
AL_FN(alcEventCallbackSOFT, void, EventProc, void*)
AL_FN(alDeferUpdatesSOFT, void, void)
AL_FN(alProcessUpdatesSOFT, void, void)
#undef AL_FN
constexpr int CONNECTED = 0x313;   // ALC_EXT_disconnect's ALC_CONNECTED
constexpr int PLAYBACK_DEVICE_SOFT = 0x19D4, EVENT_TYPE_DEFAULT_DEVICE_CHANGED_SOFT = 0x19D6;
constexpr unsigned kEnvironment = 2;   // EAXREVERB_ENVIRONMENT

bool g_tried = false, g_ready = false;
unsigned g_eaxErrors = 0;
void* g_device = nullptr;
void* g_context = nullptr;

// Headphones 3D (HRTF, docs/eax-openal-soft.md section 11). Three things kept apart:
// - g_hrtfMode, the player's saved choice (swkotor.ini, written only when the player changes it);
// - g_hrtfCapability, what this output can do, probed (kmrp_hrtf::ProbeOutput) when the device
//   opens and when its output changes, never once a frame;
// - the mode in force, kmrp_hrtf::Effective of the two: a saved On on an output that cannot take
//   stereo HRTF runs as Auto, and On stays saved.
// The request for the mode in force goes with the context, a change and every reopen; what OpenAL
// Soft really did is read back after each and kept for the row.
kmrp_hrtf::Api g_hrtfApi;
kmrp_hrtf::State g_hrtfState;
kmrp_hrtf::Capability g_hrtfCapability = kmrp_hrtf::kHidden;
int g_hrtfMode = kmrp_hrtf::kAuto;
bool g_hrtfLoaded = false;
bool g_hrtfRestart = false;   // chosen while the game runs, but only a new start can apply it
int g_hrtfAttributes[kmrp_hrtf::kAttributes] = {};
volatile LONG g_hrtfVersion = 0;   // moved on each change of capability or state: the row redraws
// The last probe, by the output's name: the game opens and closes its 3D provider several times
// at start, and one probe serves them all.
char g_probedName[256] = "";
kmrp_hrtf::Probe g_probe;
int g_probeSets = 0;

int HrtfEffective() { return kmrp_hrtf::Effective(g_hrtfMode, g_hrtfCapability); }

// The request for the mode in force, or none when this OpenAL Soft has no ALC_SOFT_HRTF.
const int* HrtfRequest()
{
    if (!g_hrtfApi.extension) return nullptr;
    kmrp_hrtf::Attributes(HrtfEffective(), g_hrtfApi.outputMode, g_hrtfAttributes);
    return g_hrtfAttributes;
}

void LogCapability(const char* name, kmrp_hrtf::Capability c, int sets, const kmrp_hrtf::Probe& p, bool outputMode)
{
    char line[400];
    std::snprintf(line, sizeof line, "[KMRP] openal-eax: headphones 3D (HRTF) on \"%s\": offered %s (HRTF data sets %d; "
                  "stereo HRTF probe %s, layout %s; output mode extension %s)", name && name[0] ? name : "the default output",
                  kmrp_hrtf::CapabilityName(c), sets, !p.ran ? "not run" : p.stereoHrtf ? "on" : "off",
                  kmrp_hrtf::OutputName(p.output), outputMode ? "yes" : "no");
    KmrpRuntimeLog(line);
    Rare("%s", line + 7);
}

// What the output named NAME (the device's own, nullptr: the default) can do. FRESH: the output
// changed, so a cached probe does not count.
void HrtfProbe(const char* name, bool fresh, bool log = true)
{
    const char* const key = name ? name : "";
    const kmrp_hrtf::Capability before = g_hrtfCapability;
    if (!fresh && g_probedName[0] && !std::strcmp(g_probedName, key)) {
        g_hrtfCapability = kmrp_hrtf::Evaluate(true, g_hrtfApi, g_probeSets, g_probe);
    } else {
        g_probeSets = kmrp_hrtf::DataSets(g_hrtfApi, g_device);
        g_probe = kmrp_hrtf::ProbeOutput(g_hrtfApi, name);
        std::snprintf(g_probedName, sizeof g_probedName, "%s", key);
        g_hrtfCapability = kmrp_hrtf::Evaluate(true, g_hrtfApi, g_probeSets, g_probe);
        if (log) LogCapability(key, g_hrtfCapability, g_probeSets, g_probe, g_hrtfApi.outputMode);
    }
    if (g_hrtfCapability != before) InterlockedIncrement(&g_hrtfVersion);
}

// The output's own name (ALC_ALL_DEVICES_SPECIFIER on an open device), nullptr when it has none.
const char* DeviceName()
{
    const char* name = g_device && alcGetString ? alcGetString(g_device, 0x1013) : nullptr;
    return name && name[0] ? name : nullptr;
}

// The probe and the capability, kept while a reopen is tried: the new output is probed first
// (its capability decides the request), and when the reopen fails the device is still on the old
// output, which the old probe describes (docs/audio-audit-1.6.1.md, OA-6).
struct ProbeKept {
    kmrp_hrtf::Capability capability = g_hrtfCapability;
    kmrp_hrtf::Probe probe = g_probe;
    int sets = g_probeSets;
    char name[sizeof g_probedName];
    ProbeKept() { std::memcpy(name, g_probedName, sizeof name); }
    void Restore() const
    {
        const bool moved = g_hrtfCapability != capability;
        g_hrtfCapability = capability;
        g_probe = probe;
        g_probeSets = sets;
        std::memcpy(g_probedName, name, sizeof name);
        if (moved) InterlockedIncrement(&g_hrtfVersion);
    }
};

// After a reopen: the probe is kept under the output now in use; when it could not run (the
// output was not there yet), it is run again on it, and the request corrected if that changes it.
void HrtfAfterReopen()
{
    if (!g_hrtfApi.extension) return;
    const char* const name = DeviceName();
    if (g_probe.ran) {
        if (name) std::snprintf(g_probedName, sizeof g_probedName, "%s", name);
        return;
    }
    const int before = HrtfEffective();
    HrtfProbe(name, true);
    if (HrtfEffective() != before && g_hrtfApi.resetDevice) g_hrtfApi.resetDevice(g_device, HrtfRequest());
}

// The state read back and written to kmrp-kpm.log: once at open, then only when it can change.
void HrtfReadBack(const char* when)
{
    g_hrtfState = kmrp_hrtf::Read(g_hrtfApi, g_device);
    InterlockedIncrement(&g_hrtfVersion);
    char line[300];
    if (!g_hrtfState.supported)
        std::snprintf(line, sizeof line, "[KMRP] openal-eax: headphones 3D (HRTF) %s: not supported by this OpenAL", when);
    else
        std::snprintf(line, sizeof line, "[KMRP] openal-eax: headphones 3D (HRTF) %s: chosen %s, asked %s, now %s, output %s%s%s",
                      when, kmrp_hrtf::ModeName(g_hrtfMode), kmrp_hrtf::ModeName(HrtfEffective()),
                      kmrp_hrtf::StatusName(g_hrtfState.status), kmrp_hrtf::OutputName(g_hrtfState.output),
                      g_hrtfState.name[0] ? ", data set " : "", g_hrtfState.name);
    KmrpRuntimeLog(line);
    Rare("%s", line + 7);
}

// Windows' default output changed (from OpenAL Soft's device watcher thread): the device is
// opened again on the new one, on the game's thread, by Upkeep. OpenAL Soft's WASAPI backend
// only reports the change; a device opened as the default stays where it was while that output
// is still there (alc/backends/wasapi.cpp, OnDefaultDeviceChanged, 1.25.2).
volatile LONG g_defaultChanged = 0;
void __cdecl OnEvent(int type, int deviceType, void*, int, const char*, void*)
{
    if (type == EVENT_TYPE_DEFAULT_DEVICE_CHANGED_SOFT && deviceType == PLAYBACK_DEVICE_SOFT)
        InterlockedExchange(&g_defaultChanged, 1);
}

// Each frame's changes reach the mixer together: KMRP's context always defers its updates
// (AL_SOFT_deferred_updates) and hands them over once a frame (Process, from
// KmrpMilesRoomFadeK1), so the listener and every sound move at the same moment rather than one
// call at a time. A sound that is played takes its own settings at once; only the listener can be
// one frame behind. Should the frame stop coming (a movie, a loading screen), the next call into
// KMRP's sound hands them over once they are kProcessMostMs old.
constexpr DWORD kProcessMostMs = 50;
bool g_deferring = false;
DWORD g_deferredAt = 0;
void Process()
{
    if (!g_deferring) return;
    alProcessUpdatesSOFT();
    alDeferUpdatesSOFT();
    g_deferredAt = GetTickCount();
}

// The context and the device closed, so that OpenAL Soft's threads (the mixer, the context's
// event thread) have ended before the game quits: left running, Windows stopped them at exit with
// one still waiting on a condition variable, and OpenAL Soft's own clean-up then failed its check
// "std::__condvar::~__condvar(): __e != 16" and stopped the game (0x40000015 in soft_oal.dll,
// every quit since EAX came in; crash dumps of 2026-12-07). Open may run again after it.
void Close()
{
    if (g_deferring) alProcessUpdatesSOFT();
    g_deferring = false;
    if (alcEventCallbackSOFT) {
        const int type = EVENT_TYPE_DEFAULT_DEVICE_CHANGED_SOFT;
        alcEventControlSOFT(1, &type, 0);
        alcEventCallbackSOFT(nullptr, nullptr);
    }
    InterlockedExchange(&g_defaultChanged, 0);
    if (alcMakeContextCurrent) alcMakeContextCurrent(nullptr);
    if (g_context && alcDestroyContext) alcDestroyContext(g_context);
    if (g_device && alcCloseDevice) alcCloseDevice(g_device);
    g_context = nullptr;
    g_device = nullptr;
    alcReopenDeviceSOFT = nullptr;
    g_hrtfApi = kmrp_hrtf::Api{};
    g_hrtfState = kmrp_hrtf::State{};
    g_ready = false;
    g_tried = false;
}

// KMRP\soft_oal.dll loaded and every function KMRP uses found, once (the DLL stays loaded).
bool Load()
{
    static int loaded = 0;   // 1 done, -1 failed
    if (loaded) return loaded > 0;
    loaded = -1;
    wchar_t path[MAX_PATH];
    // With the trace on, OpenAL Soft's own warnings go to KMRP\logs\openal-soft.log (it reads
    // these when it loads), unless the player set them: a lost device is then written down.
    wchar_t logPath[MAX_PATH];
    if (g_log && !GetEnvironmentVariableW(L"ALSOFT_LOGFILE", nullptr, 0) && KmrpLogPath(logPath, L"openal-soft.log")) {
        SetEnvironmentVariableW(L"ALSOFT_LOGFILE", logPath);
        if (!GetEnvironmentVariableW(L"ALSOFT_LOGLEVEL", nullptr, 0)) SetEnvironmentVariableW(L"ALSOFT_LOGLEVEL", L"2");
    }
    // Its own imports (AVRT, WINMM, ...) from KMRP\ and the system folder only, never the game
    // folder first (IN-3); an unpatched Windows 7 refuses these flags, then the plain search.
    HMODULE dll = nullptr;
    if (KmrpGamePath(path, L"KMRP\\soft_oal.dll")) {
        dll = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!dll && GetLastError() == ERROR_INVALID_PARAMETER) dll = LoadLibraryW(path);
    }
    if (!dll) { Rare("openal-eax: KMRP\\soft_oal.dll did not load (%lu)", GetLastError()); return false; }
#define GET(name) name = reinterpret_cast<name##Fn>(GetProcAddress(dll, #name)); if (!name) { Rare("openal-eax: no " #name); return false; }
    GET(alcOpenDevice) GET(alcCreateContext) GET(alcMakeContextCurrent) GET(alcDestroyContext) GET(alcCloseDevice)
    GET(alIsExtensionPresent) GET(alGetProcAddress)
    GET(alGetError) GET(alDistanceModel) GET(alGenSources) GET(alDeleteSources) GET(alGenBuffers) GET(alDeleteBuffers)
    GET(alBufferData) GET(alSourcei) GET(alSourcef) GET(alSource3f) GET(alGetSourcei) GET(alSourcePlay)
    GET(alSourcePause) GET(alSourceStop) GET(alListener3f) GET(alListenerfv)
    GET(alcGetIntegerv) GET(alcGetString) GET(alcIsExtensionPresent) GET(alcGetProcAddress)
#undef GET
    loaded = 1;
    return true;
}

// The calls K1HrtfPolicy.h needs, the probe's included; its extensions asked of DEVICE.
void FillHrtfApi(kmrp_hrtf::Api& api, void* device)
{
    api = kmrp_hrtf::Api{};
    api.isExtensionPresent = alcIsExtensionPresent;
    api.getProcAddress = alcGetProcAddress;
    api.getIntegerv = alcGetIntegerv;
    api.getString = alcGetString;
    api.openDevice = alcOpenDevice;
    api.closeDevice = alcCloseDevice;
    api.createContext = alcCreateContext;
    api.destroyContext = alcDestroyContext;
    kmrp_hrtf::Resolve(api, device);
}

// KMRP's OpenAL Soft failed to open with EAX 3 this session: its sound is not in use, so the
// Headphones 3D row is not shown.
bool g_openFailed = false;

// While KMRP's device is not open (EAX off when the game started, and just turned on in Advanced
// Sound): what the default output can do, so the row offers the right choices before OK opens it.
// Silent like HrtfProbe, and it leaves no device open.
kmrp_hrtf::Capability g_idleCapability = kmrp_hrtf::kHidden;
DWORD g_idleAt = 0;
void ProbeIdle()
{
    if (g_ready || g_openFailed) return;
    if (g_idleAt && GetTickCount() - g_idleAt < 5000) return;   // one probe serves a panel's opening
    g_idleAt = GetTickCount() | 1;
    const kmrp_hrtf::Capability before = g_idleCapability;
    if (!Load()) {
        g_idleCapability = kmrp_hrtf::kHidden;
    } else if (void* const device = alcOpenDevice(nullptr)) {
        kmrp_hrtf::Api api;
        FillHrtfApi(api, device);
        char name[256] = "";
        if (const char* n = alcGetString(device, 0x1013)) std::snprintf(name, sizeof name, "%s", n);
        const int sets = kmrp_hrtf::DataSets(api, device);
        alcCloseDevice(device);
        const kmrp_hrtf::Probe p = kmrp_hrtf::ProbeOutput(api, name[0] ? name : nullptr);
        g_idleCapability = kmrp_hrtf::Evaluate(true, api, sets, p);
        LogCapability(name, g_idleCapability, sets, p, api.outputMode);
    } else {
        g_idleCapability = kmrp_hrtf::kUnavailable;
    }
    if (g_idleCapability != before) InterlockedIncrement(&g_hrtfVersion);
}

bool Open()
{
    if (g_tried) return g_ready;
    g_tried = true;
    g_openFailed = true;   // until it is open with EAX 3
    if (!Load()) return false;
    // The player's Headphones 3D choice, read once (swkotor.ini, [KMRP Sound] Headphones3D);
    // a change in the game sets it from then on.
    if (!g_hrtfLoaded) {
        g_hrtfLoaded = true;
        wchar_t ini[MAX_PATH];
        g_hrtfMode = KmrpGamePath(ini, L"swkotor.ini") ? kmrp_hrtf::LoadMode(ini) : kmrp_hrtf::kAuto;
    }
    g_device = alcOpenDevice(nullptr);
    if (g_device) {
        FillHrtfApi(g_hrtfApi, g_device);
        // What this output can do, before the context: the request depends on it.
        if (g_hrtfApi.extension) HrtfProbe(DeviceName(), false);
        else g_hrtfCapability = kmrp_hrtf::kUnavailable;
    }
    // Asked for with the context: no reset is needed at start.
    g_context = g_device ? alcCreateContext(g_device, HrtfRequest()) : nullptr;
    if (g_device && !g_context && HrtfRequest()) {
        // Never lose the sound over the request: the context made as before, without it.
        Rare("openal-eax: no context with the headphones 3D request; made without it");
        g_context = alcCreateContext(g_device, nullptr);
    }
    if (!g_context || !alcMakeContextCurrent(g_context)) { Rare("openal-eax: no OpenAL device or context"); Close(); return false; }
    if (alcIsExtensionPresent(g_device, "ALC_SOFT_reopen_device"))
        alcReopenDeviceSOFT = reinterpret_cast<alcReopenDeviceSOFTFn>(alcGetProcAddress(g_device, "alcReopenDeviceSOFT"));
    if (!alIsExtensionPresent("EAX3.0")) { Rare("openal-eax: OpenAL Soft has no EAX3.0 here"); Close(); return false; }
    EAXSet = reinterpret_cast<EAXSetFn>(alGetProcAddress("EAXSet"));
    if (!EAXSet) { Rare("openal-eax: no EAXSet"); Close(); return false; }
    // EAX named is not EAX working: a player's own OpenAL Soft settings (alsoft.ini in %APPDATA%
    // or the game's folder) can leave fewer than the four sends EAX needs, or give the context a
    // default reverb, and every EAXSet then fails. One room set now, the game's generic: if it
    // fails, KMRP's providers do not open and the game keeps Miles's own.
    alGetError();
    unsigned generic = 0;
    const int probe = EAXSet(&kEax30Listener, kEnvironment, 0, &generic, sizeof generic);
    alGetError();
    if (probe) {
        char line[200];
        std::snprintf(line, sizeof line, "[KMRP] openal-eax: OpenAL Soft names EAX 3 but setting a room failed (%d); "
                      "the game's own sound is kept. Check alsoft.ini (sends, default reverb).", probe);
        KmrpRuntimeLog(line);
        Rare("%s", line + 7);
        Close();
        return false;
    }
    alDistanceModel(INVERSE_DISTANCE_CLAMPED);
    // Windows' default output followed (OnEvent), when this OpenAL Soft can say so.
    // An extension's functions, not exported by name: asked for through alcGetProcAddress.
    alcEventControlSOFT = nullptr;
    alcEventCallbackSOFT = nullptr;
    if (alcIsExtensionPresent(nullptr, "ALC_SOFT_system_events")) {
        alcEventControlSOFT = reinterpret_cast<alcEventControlSOFTFn>(alcGetProcAddress(nullptr, "alcEventControlSOFT"));
        alcEventCallbackSOFT = reinterpret_cast<alcEventCallbackSOFTFn>(alcGetProcAddress(nullptr, "alcEventCallbackSOFT"));
    }
    if (alcEventControlSOFT && alcEventCallbackSOFT && alcReopenDeviceSOFT) {
        alcEventCallbackSOFT(&OnEvent, nullptr);
        const int type = EVENT_TYPE_DEFAULT_DEVICE_CHANGED_SOFT;
        if (!alcEventControlSOFT(1, &type, 1)) {
            alcEventCallbackSOFT(nullptr, nullptr);
            alcEventCallbackSOFT = nullptr;
            alcEventControlSOFT = nullptr;
        }
    } else {
        alcEventCallbackSOFT = nullptr;
        alcEventControlSOFT = nullptr;
    }
    // Updates handed over once a frame (Process).
    if (alIsExtensionPresent("AL_SOFT_deferred_updates")) {
        alDeferUpdatesSOFT = reinterpret_cast<alDeferUpdatesSOFTFn>(alGetProcAddress("alDeferUpdatesSOFT"));
        alProcessUpdatesSOFT = reinterpret_cast<alProcessUpdatesSOFTFn>(alGetProcAddress("alProcessUpdatesSOFT"));
        if (alDeferUpdatesSOFT && alProcessUpdatesSOFT) {
            alDeferUpdatesSOFT();
            g_deferring = true;
            g_deferredAt = GetTickCount();
        }
    }
    Rare("openal-eax: OpenAL Soft open, EAX 3 working; default output followed: %s; updates once a frame: %s",
         alcEventCallbackSOFT ? "yes" : "no", g_deferring ? "yes" : "no");
    g_hrtfRestart = false;   // the context was made with the request for the mode in force (OA-4)
    HrtfReadBack("at start");
    g_openFailed = false;
    g_idleAt = 0;
    return g_ready = true;
}

// Run as each call into KMRP's sound takes the lock: the device moved to Windows' new default
// output, and changes left waiting too long handed over.
void Upkeep()
{
    if (!g_ready) return;
    if (g_defaultChanged && InterlockedExchange(&g_defaultChanged, 0) && alcReopenDeviceSOFT) {
        // The new output's capability first (a saved On may now be given, or have to run as Auto),
        // then the reopen with the Headphones 3D request: without it the reopen would fall back
        // to Auto (UpdateDeviceParams works from OpenAL Soft's settings and the attributes given).
        const ProbeKept kept;
        if (g_hrtfApi.extension) HrtfProbe(nullptr, true);
        const bool reopened = alcReopenDeviceSOFT(g_device, nullptr, HrtfRequest()) != 0;
        if (reopened) {
            g_hrtfRestart = false;   // the reopen carried the request
            HrtfAfterReopen();
        } else {
            kept.Restore();
        }
        char line[160];
        std::snprintf(line, sizeof line, "[KMRP] openal-eax: Windows' default output changed; %s",
                      reopened ? "the sound moved to it" : "the sound could not move to it");
        KmrpRuntimeLog(line);
        Rare("%s", line + 7);
        HrtfReadBack("on the new output");
    }
    if (g_deferring && GetTickCount() - g_deferredAt >= kProcessMostMs) Process();
}

void Eax(const Guid& set, unsigned property, unsigned source, void* value, unsigned size)
{
    const int error = EAXSet(&set, property, source, value, size);
    if (error && g_eaxErrors++ < 16) Rare("openal-eax: EAXSet(%08X, %u, %u) -> %d", set.a, property, source, error);
}

// A sound that stops the moment it is played: OpenAL Soft's device is gone (a headset switched
// off or asleep, a device unplugged; OpenAL Soft does not follow it on its own, and every sound
// after that stops at once, while the game's 2D sounds play on). Then the device is opened again
// on Windows' default output, keeping every source, buffer and the EAX room
// (ALC_SOFT_reopen_device), at most once a second. True when it was.
bool Recover()
{
    if (!g_device) return false;
    int connected = 1;
    alcGetIntegerv(g_device, CONNECTED, 1, &connected);
    if (connected) return false;
    static DWORD last = 0;
    const DWORD now = GetTickCount();
    if (last && now - last < 1000) return false;
    last = now;
    // Written once for each outcome: with every output gone, a try a second would otherwise
    // write a line a second for as long as it lasts (OA-8), the probe's line included.
    static int said = -1;
    const bool quiet = said == 0;   // the last try failed and was written down
    // The output it comes back on may be another one: its capability first, as in Upkeep.
    const ProbeKept kept;
    const bool probed = alcReopenDeviceSOFT && g_hrtfApi.extension;
    if (probed) HrtfProbe(nullptr, true, !quiet);
    const bool reopened = alcReopenDeviceSOFT && alcReopenDeviceSOFT(g_device, nullptr, HrtfRequest());
    if (reopened) {
        g_hrtfRestart = false;
        if (probed && quiet) LogCapability(g_probedName, g_hrtfCapability, g_probeSets, g_probe, g_hrtfApi.outputMode);
        HrtfAfterReopen();
    } else {
        kept.Restore();
    }
    if (said != static_cast<int>(reopened)) {
        said = reopened ? 1 : 0;
        char line[160];
        std::snprintf(line, sizeof line, "[KMRP] openal-eax: the sound device went away; %s",
                      reopened ? "opened again on the default output" : "it could not be opened again (tried again each second, not written again)");
        KmrpRuntimeLog(line);
        Rare("%s", line + 7);
    }
    if (reopened) said = -1;
    if (reopened) HrtfReadBack("on the reopened output");
    return reopened;
}
}  // namespace al

// ---- KMRP's providers, listener and voices -------------------------------------------------

constexpr U kFakeProvider = 0x4B4D5001;   // three: +0, +1, +2
constexpr U kFakeListener = 0x4B4D5100;
const char* const kFakeNames[3] = {"Creative Labs EAX (TM)", "Creative Labs EAX 2 (TM)", "Creative Labs EAX 3 (TM)"};
bool g_eaxWanted = false;
bool IsFakeProvider(U p) { return g_eaxWanted && p >= kFakeProvider && p < kFakeProvider + 3; }

struct Voice {
    bool used;
    unsigned source, buffer;
    U rate;          // the file's sample rate
    float at[3];     // where the game put it, OpenAL's axes
    float reference = 1.0f;     // full volume to this distance (Miles' minimum distance)
    std::int32_t effects = 0;   // mB, the game's effects level
    std::int32_t send = 1;      // mB last sent as the source's EAX room, 1 none yet
};
float g_listenerAt[3] = {};
Voice g_voices[64] = {};
Voice* AsVoice(U h)
{
    if (!g_eaxWanted) return nullptr;
    const auto p = reinterpret_cast<Voice*>(h);
    return p >= g_voices && p < g_voices + 64 && p->used ? p : nullptr;
}
int g_room = 0;
int g_roomRow = -1;   // the row of the room table the game sent last, -1 none yet
float g_rolloff = 1.0f;

// ---- KMRP Reverb's fade between rooms ----------------------------------------------------------
// Gears of War 4 blended its indoor and outdoor reverbs as the player crossed a threshold rather
// than switching (Raghuvanshi et al., "Project Triton", 2017: "outdoorness changes smoothly as
// player approaches transition"); the maintainer chose the same for KMRP Reverb (2026-12-07).
// With KMRP Reverb on, a new room's row is reached over half a second, every field moved along
// a straight line (levels in mB, so in decibels) but the environment's index and the flags,
// which are taken at once. Standard Reverb switches at once, as the game did.
constexpr DWORD kFadeMs = 500;
unsigned char g_shown[kRoomRow];   // the row in OpenAL Soft now
unsigned char g_from[kRoomRow];    // where the fade started
unsigned char g_goal[kRoomRow];    // where it goes
bool g_shownValid = false;
bool g_fading = false;
DWORD g_fadeStart = 0;

void FadeStep()
{
    const DWORD gone = GetTickCount() - g_fadeStart;
    const float t = gone >= kFadeMs ? 1.0f : static_cast<float>(gone) / kFadeMs;
    for (unsigned o = 0; o < kRoomRow; o += 4) {
        if (o == 0x00 || o == 0x6C || t >= 1.0f) {
            std::memcpy(g_shown + o, g_goal + o, 4);
        } else if (KmrpEaxWholeFieldK1(o)) {
            std::int32_t a, b;
            std::memcpy(&a, g_from + o, 4);
            std::memcpy(&b, g_goal + o, 4);
            const std::int32_t v = static_cast<std::int32_t>(std::lround(a + (b - a) * t));
            std::memcpy(g_shown + o, &v, 4);
        } else {
            float a, b;
            std::memcpy(&a, g_from + o, 4);
            std::memcpy(&b, g_goal + o, 4);
            const float v = a + (b - a) * t;
            std::memcpy(g_shown + o, &v, 4);
        }
    }
    al::Eax(al::kEax30Listener, al::kListenerAll, 0, g_shown, kRoomRow);
    g_fading = t < 1.0f;
}

// The game's room row ROW, as KMRP Reverb has it for the room: sent at once, or faded to.
void SendRoom(int row)
{
    if (row < 0 || row >= 24 || !al::g_ready) return;
    unsigned char properties[kRoomRow];
    std::memcpy(properties, reinterpret_cast<const void*>(kRoomTable + static_cast<U>(row) * kRoomRow), kRoomRow);
    KmrpRoomReverbAdjustK1(row, properties);
    std::memcpy(g_goal, properties, kRoomRow);
    if (g_shownValid && KmrpRoomReverbChosenK1()) {
        std::memcpy(g_from, g_shown, kRoomRow);
        g_fadeStart = GetTickCount();
        FadeStep();
    } else {
        std::memcpy(g_shown, properties, kRoomRow);
        g_shownValid = true;
        g_fading = false;
        al::Eax(al::kEax30Listener, al::kListenerAll, 0, properties, kRoomRow);
    }
    float size = 0, decay = 0;
    std::int32_t reflections = 0, reverb = 0;
    std::memcpy(&size, properties + 0x04, 4);
    std::memcpy(&decay, properties + 0x18, 4);
    std::memcpy(&reflections, properties + 0x24, 4);
    std::memcpy(&reverb, properties + 0x38, 4);
    // Near a doorway the blend sends again about ten times a second: a line at most each second.
    static DWORD said = 0;
    static int saidRow = -1;
    const DWORD now = GetTickCount();
    if (row == saidRow && now - said < 1000) return;
    said = now;
    saidRow = row;
    Rare("openal-eax: room row %d sent%s: size %.1f m, decay %.2f s, reflections %d mB, reverb %d mB", row,
         g_fading ? " (fading to it)" : "", size, decay, static_cast<int>(reflections), static_cast<int>(reverb));
}

// ---- KMRP Reverb: nearer sounds drier -----------------------------------------------------------
// Gears of War 4's wetness ratio, "sense of distance": the reverb against the direct sound. In a
// room the reverberant sound is the same everywhere and the direct sound falls 6 dB each time the
// distance doubles; the game keeps a 3D sound at full volume up to its Miles minimum distance (4 m
// for most), so every sound inside it had the reverb of one at 4 m, the player's own footsteps
// too. With KMRP Reverb on, the source's EAX room send falls instead: 20 log10(d / start) dB
// closer than the start, the most 18 dB (an eighth of the distance), on top of the game's effects
// level. The start is the minimum distance, but no farther than 2 m: the camera, where the
// listener is, sits 1.9 m from the player (Miles trace, Enclave, 2026-12-07), and counted from
// 4 m the player's own footsteps lost 6.5 dB of reverb and the hall's 4.5 s tail with it (the
// maintainer: "the footsteps don't have a long echo in the big hall"; chose 2 m, 2026-12-07).
constexpr std::int32_t kNearestDrier = -1800;
constexpr float kDrierWithin = 2.0f;   // m

std::int32_t NearSend(const Voice& v, float* distance)
{
    const float dx = v.at[0] - g_listenerAt[0], dy = v.at[1] - g_listenerAt[1], dz = v.at[2] - g_listenerAt[2];
    const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (distance) *distance = d;
    const float start = (std::min)(v.reference, kDrierWithin);
    if (!KmrpRoomReverbChosenK1() || start <= 0.0f || d >= start) return 0;
    if (d <= 0.0f) return kNearestDrier;
    return (std::max)(kNearestDrier, static_cast<std::int32_t>(std::lround(2000.0 * std::log10(d / start))));
}

void UpdateSend(Voice& v)
{
    if (!v.used) return;
    std::int32_t mb = (std::max)(-10000, v.effects + NearSend(v, nullptr));
    if (v.send != 1 && std::abs(mb - v.send) < 50) return;
    v.send = mb;
    al::Eax(al::kEax30Buffer, al::kSourceRoom, v.source, &mb, sizeof mb);
}

#define REAL(name, ...) using name##Fn = U(__stdcall*)(__VA_ARGS__); name##Fn real_##name = nullptr;
REAL(enumerate, U, U, U)
REAL(open_provider, U)
REAL(close_provider, U)
REAL(open_listener, U)
REAL(close_listener, U)
REAL(allocate, U)
REAL(release, U)
REAL(set_file, U, U)
REAL(resume, U)
REAL(stop, U)
REAL(end, U)
REAL(status, U)
REAL(set_offset, U, U)
REAL(offset, U)
REAL(loop_count, U, U)
REAL(rate, U, U)
REAL(volume, U, U)
REAL(distances, U, U, U)
REAL(obstruction, U, U)
REAL(effects, U, U)
REAL(position, U, U, U, U)
REAL(orientation, U, U, U, U, U, U, U)
REAL(rolloff, U, U)
REAL(room_type, U, U)
REAL(get_room_type, U)
REAL(preference, U, U, U)
#undef REAL

// Miles's sample states.
constexpr U kDone = 2, kPlaying = 4, kStopped = 8;

// The enumeration cursor KMRP hands out for its own three, past every value Miles uses.
constexpr U kFakeCursor = 0x7FFFFF00;

U __stdcall T_enumerate(U next, U dest, U name)
{
    U* const cursor = reinterpret_cast<U*>(next);
    U r = 0;
    if (!g_eaxWanted || !cursor || *cursor < kFakeCursor) r = real_enumerate(next, dest, name);
    if (!r && g_eaxWanted && cursor && dest && name) {
        const U index = *cursor >= kFakeCursor ? *cursor - kFakeCursor : 0;
        if (index < 3) {
            *reinterpret_cast<U*>(dest) = kFakeProvider + index;
            *reinterpret_cast<const char**>(name) = kFakeNames[index];
            *cursor = kFakeCursor + index + 1;
            r = 1;
        }
    }
    Guard g;
    const char* text = (r && name && *reinterpret_cast<const char* const*>(name)) ? *reinterpret_cast<const char* const*>(name) : "";
    Rare("AIL_enumerate_3D_providers -> %u: provider %08X \"%s\"", r, dest ? *reinterpret_cast<U*>(dest) : 0, text);
    return r;
}
U __stdcall T_open_provider(U p)
{
    Guard g;
    const U r = IsFakeProvider(p) ? (al::Open() ? 0 : 1) : real_open_provider(p);
    Rare("AIL_open_3D_provider(%08X) -> %u", p, r);
    return r;
}
void Unload(Voice& v);
U __stdcall T_close_provider(U p)
{
    Guard g;
    Rare("AIL_close_3D_provider(%08X)", p);
    if (!IsFakeProvider(p)) return real_close_provider(p);
    // The game closes the provider as it quits (and when the player picks another): every source
    // and buffer goes, then the device (al::Close). A handle the game still holds stays taken, with
    // nothing in it, until it is released.
    for (Voice& v : g_voices)
        if (v.used && v.source) {
            Unload(v);
            al::alDeleteSources(1, &v.source);
            v.source = 0;
        }
    al::Close();
    g_shownValid = false;
    g_fading = false;
    return 0;
}
U __stdcall T_open_listener(U p)
{
    Guard g;
    const U r = IsFakeProvider(p) ? kFakeListener : real_open_listener(p);
    Count(kListenerOpen, p, &r);
    return r;
}
U __stdcall T_close_listener(U l)
{
    Guard g;
    Count(kListenerClose, l, nullptr);
    return g_eaxWanted && l == kFakeListener ? 0 : real_close_listener(l);
}
U __stdcall T_allocate(U p)
{
    Guard g;
    U r = 0;
    if (IsFakeProvider(p)) {
        for (Voice& v : g_voices) {
            if (v.used) continue;
            v = Voice{};
            al::alGetError();   // an error left by an earlier call is not this one's
            al::alGenSources(1, &v.source);
            if (al::alGetError()) break;
            v.used = true;
            al::alSourcef(v.source, al::ROLLOFF_FACTOR, g_rolloff);
            r = reinterpret_cast<U>(&v);
            break;
        }
    } else {
        r = real_allocate(p);
    }
    Rare("AIL_allocate_3D_sample_handle(%08X) -> %08X", p, r);
    return r;
}
void Unload(Voice& v)
{
    if (!v.source) { v.buffer = 0; return; }
    al::alSourceStop(v.source);
    al::alSourcei(v.source, al::BUFFER, 0);
    if (v.buffer) al::alDeleteBuffers(1, &v.buffer);
    v.buffer = 0;
}
U __stdcall T_release(U s)
{
    Guard g;
    Rare("AIL_release_3D_sample_handle(%08X)", s);
    if (Voice* v = AsVoice(s)) {
        Unload(*v);
        if (v->source) al::alDeleteSources(1, &v->source);
        *v = Voice{};
        return 0;
    }
    return real_release(s);
}
// The file image (K1WavImage.h): PCM, 8 or 16 bit, 1 or 2 channels. The voice's old buffer
// goes first, so a file that cannot be played is silent: the game ignores set_file's result
// and plays the voice anyway, and until 2026-12-07 it then played the voice's last sound
// (docs/audio-audit-1.6.1.md, OA-1). Readable memory is asked of VirtualQuery for the header,
// then for the size the header gives (at most 256 MB).
bool LoadWav(Voice& v, const unsigned char* b, char (&what)[120])
{
    Unload(v);
    if (!b || !IsReadableK1(b, 12)) { std::snprintf(what, sizeof what, "not readable"); return false; }
    std::uint32_t riff;
    std::memcpy(&riff, b + 4, 4);
    const std::uint64_t want = std::uint64_t{riff} + 8;
    if (want > (256u << 20) || !IsReadableK1(b, static_cast<std::size_t>(want))) {
        std::snprintf(what, sizeof what, "WAV not readable (%u bytes)", riff);
        return false;
    }
    KmrpWavImage w;
    if (!KmrpReadWavImage(b, want, w, what, sizeof what)) return false;
    const int alFormat = w.channels == 1 ? (w.bits == 8 ? al::FORMAT_MONO8 : al::FORMAT_MONO16)
                                         : (w.bits == 8 ? al::FORMAT_STEREO8 : al::FORMAT_STEREO16);
    al::alGetError();   // only this load's errors decide below; an earlier call's are not its
    al::alGenBuffers(1, &v.buffer);
    al::alBufferData(v.buffer, alFormat, w.data, static_cast<int>(w.dataSize), static_cast<int>(w.rate));
    if (al::alGetError()) {   // never attach a buffer OpenAL refused: the voice stays silent
        al::alDeleteBuffers(1, &v.buffer);
        v.buffer = 0;
        return false;
    }
    al::alSourcei(v.source, al::BUFFER, static_cast<int>(v.buffer));
    al::alSourcef(v.source, al::PITCH, 1.0f);
    al::alSourcei(v.source, al::LOOPING, 0);
    v.rate = w.rate;
    return !al::alGetError();
}
U __stdcall T_set_file(U s, U image)
{
    Guard g;
    char what[120] = "";
    U r;
    if (Voice* v = AsVoice(s)) {
        r = LoadWav(*v, reinterpret_cast<const unsigned char*>(image), what) ? 1 : 0;
    } else {
        r = real_set_file(s, image);
        const unsigned char* b = reinterpret_cast<const unsigned char*>(image);
        if (g_log && b && IsReadableK1(b, 36) && !std::memcmp(b, "RIFF", 4) && !std::memcmp(b + 8, "WAVEfmt ", 8)) {
            std::uint16_t format, channels, bits;
            std::uint32_t rate;
            std::memcpy(&format, b + 20, 2); std::memcpy(&channels, b + 22, 2);
            std::memcpy(&rate, b + 24, 4); std::memcpy(&bits, b + 34, 2);
            std::snprintf(what, sizeof what, "WAV format %u, %u ch, %u Hz, %u bit", format, channels, rate, bits);
        }
    }
    Rare("AIL_set_3D_sample_file(%08X, %08X) -> %u: %s", s, image, r, what);
    return r;
}
U __stdcall T_resume(U s)
{
    Guard g;
    Voice* v = AsVoice(s);
    if (v) {
        float d = 0;
        const std::int32_t drier = NearSend(*v, &d);
        Rare("AIL_resume_3D_sample(%08X): %.1f m from the listener, minimum %.1f m, reverb send %d mB (%d nearer)", s, d,
             v->reference, static_cast<int>(v->effects + drier), static_cast<int>(drier));
    } else {
        Rare("AIL_resume_3D_sample(%08X)", s);
    }
    if (v) {
        UpdateSend(*v);
        if (v->buffer) {
            al::alSourcePlay(v->source);
            int state = 0;
            al::alGetSourcei(v->source, al::SOURCE_STATE, &state);
            if (state != al::PLAYING && al::Recover()) al::alSourcePlay(v->source);
        }
        return 0;
    }
    return real_resume(s);
}
U __stdcall T_stop(U s)
{
    Guard g;
    Rare("AIL_stop_3D_sample(%08X)", s);
    if (Voice* v = AsVoice(s)) { al::alSourcePause(v->source); return 0; }
    return real_stop(s);
}
U __stdcall T_end(U s)
{
    Guard g;
    Rare("AIL_end_3D_sample(%08X)", s);
    if (Voice* v = AsVoice(s)) { al::alSourceStop(v->source); return 0; }
    return real_end(s);
}
U __stdcall T_status(U s)
{
    Guard g;
    U r;
    if (Voice* v = AsVoice(s)) {
        int state = 0;
        al::alGetSourcei(v->source, al::SOURCE_STATE, &state);
        r = state == al::PLAYING ? kPlaying : state == al::PAUSED ? kStopped : kDone;
    } else {
        r = real_status(s);
    }
    Count(kStatus, s, &r);
    return r;
}
U __stdcall T_set_offset(U s, U o)
{
    Guard g;
    Count(kOffsetSet, s, &o);
    if (Voice* v = AsVoice(s)) { al::alSourcei(v->source, al::BYTE_OFFSET, static_cast<int>(o)); return 0; }
    return real_set_offset(s, o);
}
U __stdcall T_offset(U s)
{
    Guard g;
    U r;
    if (Voice* v = AsVoice(s)) { int o = 0; al::alGetSourcei(v->source, al::BYTE_OFFSET, &o); r = static_cast<U>(o); }
    else r = real_offset(s);
    Count(kOffsetGet, s, &r);
    return r;
}
U __stdcall T_loop_count(U s, U n)
{
    Guard g;
    Rare("AIL_set_3D_sample_loop_count(%08X, %d)", s, static_cast<int>(n));
    if (Voice* v = AsVoice(s)) { al::alSourcei(v->source, al::LOOPING, n == 0); return 0; }
    return real_loop_count(s, n);
}
U __stdcall T_rate(U s, U r)
{
    Guard g;
    Count(kRate, s, &r);
    if (Voice* v = AsVoice(s)) {
        if (v->rate) al::alSourcef(v->source, al::PITCH, static_cast<float>(static_cast<std::int32_t>(r)) / v->rate);
        return 0;
    }
    return real_rate(s, r);
}
U __stdcall T_volume(U s, U f)
{
    Guard g;
    Count(kVolume, s, &f);
    if (Voice* v = AsVoice(s)) { al::alSourcef(v->source, al::GAIN, AsFloat(f)); return 0; }
    return real_volume(s, f);
}
U __stdcall T_distances(U s, U maximum, U minimum)
{
    Guard g;
    static unsigned shown = 0;
    if (shown < 64) { ++shown; Rare("AIL_set_3D_sample_distances(%08X, max %g, min %g)", s, AsFloat(maximum), AsFloat(minimum)); }
    if (Voice* v = AsVoice(s)) {
        al::alSourcef(v->source, al::REFERENCE_DISTANCE, AsFloat(minimum));
        al::alSourcef(v->source, al::MAX_DISTANCE, AsFloat(maximum));
        v->reference = AsFloat(minimum);
        if (v->send != 1) UpdateSend(*v);
        return 0;
    }
    return real_distances(s, maximum, minimum);
}
// Millibels, -10000 (silent) to 0.
std::int32_t Millibels(float level)
{
    if (level <= 0.0001f) return -10000;
    const double mb = 2000.0 * std::log10(static_cast<double>(level));
    return mb < -10000 ? -10000 : mb > 0 ? 0 : static_cast<std::int32_t>(mb);
}
U __stdcall T_obstruction(U s, U f)
{
    Guard g;
    Count(kObstruction, s, &f);
    if (Voice* v = AsVoice(s)) {
        // A first scale, until Msseax.m3d's is measured: 0 none, 1 the most EAX allows.
        std::int32_t mb = static_cast<std::int32_t>(-10000.0f * (std::min)(1.0f, (std::max)(0.0f, AsFloat(f))));
        al::Eax(al::kEax30Buffer, al::kSourceObstruction, v->source, &mb, sizeof mb);
        return 0;
    }
    return real_obstruction(s, f);
}
U __stdcall T_effects(U s, U f)
{
    Guard g;
    Count(kEffects, s, &f);
    if (Voice* v = AsVoice(s)) {
        v->effects = Millibels(AsFloat(f));
        v->send = 1;   // always sent: a new effects level
        UpdateSend(*v);
        return 0;
    }
    return real_effects(s, f);
}
U __stdcall T_position(U o, U x, U y, U z)
{
    Guard g;
    const U values[3] = {x, y, z};
    Count(kPosition, o, values);
    if (g_eaxWanted && o == kFakeListener) {
        g_listenerAt[0] = AsFloat(x);
        g_listenerAt[1] = AsFloat(y);
        g_listenerAt[2] = -AsFloat(z);
        al::alListener3f(al::POSITION, g_listenerAt[0], g_listenerAt[1], g_listenerAt[2]);
        for (Voice& v : g_voices)
            if (v.used && v.send != 1) UpdateSend(v);
        return 0;
    }
    if (Voice* v = AsVoice(o)) {
        v->at[0] = AsFloat(x);
        v->at[1] = AsFloat(y);
        v->at[2] = -AsFloat(z);
        al::alSource3f(v->source, al::POSITION, v->at[0], v->at[1], v->at[2]);
        if (v->send != 1) UpdateSend(*v);
        return 0;
    }
    return real_position(o, x, y, z);
}
U __stdcall T_orientation(U o, U a, U b, U c, U d, U e, U f)
{
    Guard g;
    const U values[6] = {a, b, c, d, e, f};
    Count(kOrientation, o, values);
    if (g_eaxWanted && o == kFakeListener) {
        const float at[6] = {AsFloat(a), AsFloat(b), -AsFloat(c), AsFloat(d), AsFloat(e), -AsFloat(f)};
        al::alListenerfv(al::ORIENTATION, at);
        return 0;
    }
    if (AsVoice(o)) return 0;   // the game gives its voices no cones
    return real_orientation(o, a, b, c, d, e, f);
}
U __stdcall T_rolloff(U p, U f)
{
    Guard g;
    Rare("AIL_set_3D_rolloff_factor(%08X, %g)", p, AsFloat(f));
    if (IsFakeProvider(p)) {
        g_rolloff = AsFloat(f);
        for (Voice& v : g_voices)
            if (v.used) al::alSourcef(v.source, al::ROLLOFF_FACTOR, g_rolloff);
        return 0;
    }
    return real_rolloff(p, f);
}
U __stdcall T_room_type(U p, U t)
{
    Guard g;
    Rare("AIL_set_3D_room_type(%08X, %d)", p, static_cast<int>(t));
    if (IsFakeProvider(p)) { g_room = static_cast<int>(t); return 0; }
    return real_room_type(p, t);
}
U __stdcall T_get_room_type(U p)
{
    Guard g;
    const U r = IsFakeProvider(p) ? static_cast<U>(g_room) : real_get_room_type(p);
    static U last = 0xFFFFFFFEu;
    if (r != last) { last = r; Rare("AIL_3D_room_type(%08X) -> %d (shown when it changes)", p, static_cast<int>(r)); }
    return r;
}
U __stdcall T_preference(U p, U name, U value)
{
    Guard g;
    const char* text = name && !IsBadStringPtrA(reinterpret_cast<const char*>(name), 64) ? reinterpret_cast<const char*>(name) : "?";
    U r;
    if (IsFakeProvider(p)) {
        // The row's first field comes first: send the whole row, the game's misnamed fields as
        // the table has them.
        if (!std::strcmp(text, "EAX2 environment size") && value >= kRoomTable + 4 && value < kRoomTable + 24 * kRoomRow &&
            (value - kRoomTable) % kRoomRow == 4) {
            g_roomRow = static_cast<int>((value - kRoomTable) / kRoomRow);
            SendRoom(g_roomRow);
        }
        r = 1;
    } else {
        r = real_preference(p, name, value);
    }
    U raw = 0;
    if (value && IsReadableK1(reinterpret_cast<const void*>(value), 4)) std::memcpy(&raw, reinterpret_cast<const void*>(value), 4);
    char where[64] = "";
    if (value >= kRoomTable && value < kRoomTable + 24 * kRoomRow)
        std::snprintf(where, sizeof where, ", room row %u +0x%02X", (value - kRoomTable) / kRoomRow, (value - kRoomTable) % kRoomRow);
    Rare("AIL_set_3D_provider_preference(%08X, \"%s\", %08X%s) value %08X int %d float %g -> %d", p, text, value, where,
         raw, static_cast<int>(raw), AsFloat(raw), static_cast<int>(r));
    return r;
}

struct Slot {
    const char* name;
    void* wrapper;
    void** real;
};
#define S(import, fn) {import, reinterpret_cast<void*>(&T_##fn), reinterpret_cast<void**>(&real_##fn)}
const Slot kSlots[] = {
    S("_AIL_enumerate_3D_providers@12", enumerate), S("_AIL_open_3D_provider@4", open_provider),
    S("_AIL_close_3D_provider@4", close_provider), S("_AIL_open_3D_listener@4", open_listener),
    S("_AIL_close_3D_listener@4", close_listener), S("_AIL_allocate_3D_sample_handle@4", allocate),
    S("_AIL_release_3D_sample_handle@4", release), S("_AIL_set_3D_sample_file@8", set_file),
    S("_AIL_resume_3D_sample@4", resume), S("_AIL_stop_3D_sample@4", stop), S("_AIL_end_3D_sample@4", end),
    S("_AIL_3D_sample_status@4", status), S("_AIL_set_3D_sample_offset@8", set_offset),
    S("_AIL_3D_sample_offset@4", offset), S("_AIL_set_3D_sample_loop_count@8", loop_count),
    S("_AIL_set_3D_sample_playback_rate@8", rate), S("_AIL_set_3D_sample_volume@8", volume),
    S("_AIL_set_3D_sample_distances@12", distances), S("_AIL_set_3D_sample_obstruction@8", obstruction),
    S("_AIL_set_3D_sample_effects_level@8", effects), S("_AIL_set_3D_position@16", position),
    S("_AIL_set_3D_orientation@28", orientation), S("_AIL_set_3D_rolloff_factor@8", rolloff),
    S("_AIL_set_3D_room_type@8", room_type), S("_AIL_3D_room_type@4", get_room_type),
    S("_AIL_set_3D_provider_preference@12", preference),
};
#undef S

}  // namespace

// OpenAL Soft is open with EAX 3: the Advanced Sound panel's EAX row can reach KMRP's providers.
bool KmrpMilesEaxReadyK1()
{
    return g_eaxWanted && al::g_ready;
}

// Once a frame: the fade to a new room's reverb moved on, and the frame's changes handed to
// OpenAL Soft together (al::Process).
void KmrpMilesRoomFadeK1()
{
    if (!g_eaxWanted) return;
    Guard g;
    if (!al::g_ready) return;
    if (g_fading) FadeStep();
    al::Process();
}

// The game's last room row sent again, as KMRP Reverb now has it (K1RoomReverb.cpp).
void KmrpMilesResendRoomK1()
{
    if (!g_eaxWanted) return;
    Guard g;
    SendRoom(g_roomRow);
}

// ---- Headphones 3D (HRTF), for the Advanced Sound Options row (K1SoundOptions.cpp) ------------
// None of these but KmrpMilesHrtfProbeK1 asks OpenAL Soft anything: they give what was probed
// and read back last.

// KMRP's EAX can be in use: wanted (configs\kmrp.ini) and not failed to open this session.
bool KmrpMilesEaxUsableK1()
{
    return g_eaxWanted && !al::g_openFailed;
}

// The player's saved choice (swkotor.ini), Auto when unset.
int KmrpMilesHrtfSavedK1()
{
    if (!al::g_hrtfLoaded) {
        wchar_t ini[MAX_PATH];
        return KmrpGamePath(ini, L"swkotor.ini") ? kmrp_hrtf::LoadMode(ini) : kmrp_hrtf::kAuto;
    }
    return al::g_hrtfMode;
}

// What the output can do (kmrp_hrtf::Capability): KMRP's open device's, or, while it is not open
// and could be, the default output's from KmrpMilesHrtfProbeK1. Hidden when KMRP's EAX is not in
// use or nothing was probed.
int KmrpMilesHrtfCapabilityK1()
{
    if (!KmrpMilesEaxUsableK1()) return kmrp_hrtf::kHidden;
    Guard g;
    return al::g_ready ? al::g_hrtfCapability : al::g_idleCapability;
}

// While KMRP's device is not open: the default output probed (silently, at most every 5 s).
void KmrpMilesHrtfProbeK1()
{
    if (!KmrpMilesEaxUsableK1()) return;
    Guard g;
    al::ProbeIdle();
}

// Moves on each change of capability or of the state read back: the row redraws.
long KmrpMilesHrtfVersionK1()
{
    return al::g_hrtfVersion;
}

void KmrpMilesHrtfSentenceK1(char* out, unsigned size)
{
    if (!out || !size) return;
    if (!KmrpMilesEaxUsableK1()) { std::snprintf(out, size, "Right now: not available (KMRP's EAX is not working)."); return; }
    Guard g;
    if (!al::g_ready) {
        std::snprintf(out, size, "Right now: not in use until EAX is on.");
        return;
    }
    kmrp_hrtf::Sentence(al::HrtfEffective(), al::g_hrtfMode, al::g_hrtfCapability, al::g_hrtfState, al::g_hrtfRestart,
                        out, size);
}

// The player's choice: saved in swkotor.ini, then the mode it gives on this output
// (kmrp_hrtf::Effective) applied to the open device at once (alcResetDeviceSOFT) and read back.
// Sources, buffers and EAX's room stay through the reset. A reset that fails is tried once more
// with the request the device had, so the sound comes back as it was, and once more by reopening;
// the choice stays saved for the next start.
void KmrpMilesHrtfChooseK1(int mode)
{
    if (mode < kmrp_hrtf::kAuto || mode >= kmrp_hrtf::kModes) return;
    wchar_t ini[MAX_PATH];
    const bool saved = KmrpGamePath(ini, L"swkotor.ini") && kmrp_hrtf::SaveMode(ini, mode);
    if (!g_eaxWanted) return;   // no KMRP sound: nothing open to change (and no lock made)
    Guard g;
    const int before = al::HrtfEffective();
    al::g_hrtfLoaded = true;
    al::g_hrtfMode = mode;
    const int now = al::HrtfEffective();
    InterlockedIncrement(&al::g_hrtfVersion);
    if (!al::g_ready || (now == before && !al::g_hrtfRestart)) {
        char line[200];
        std::snprintf(line, sizeof line, "[KMRP] openal-eax: headphones 3D (HRTF) chosen %s (%s)%s", kmrp_hrtf::ModeName(mode),
                      saved ? "saved" : "NOT saved", al::g_ready ? ", already in force" : ", for when KMRP's EAX opens");
        KmrpRuntimeLog(line);
        return;
    }
    al::Process();   // the frame's waiting changes delivered before the output stops
    kmrp_hrtf::Result r = kmrp_hrtf::Apply(al::g_hrtfApi, al::g_device, now);
    const char* recovery = "";
    if (r.outcome == kmrp_hrtf::kResetFailed) {
        int previous[kmrp_hrtf::kAttributes];
        kmrp_hrtf::Attributes(before, al::g_hrtfApi.outputMode, previous);
        if (al::g_hrtfApi.resetDevice(al::g_device, previous)) recovery = "; the device was reset as it was";
        else if (al::alcReopenDeviceSOFT && al::alcReopenDeviceSOFT(al::g_device, nullptr, previous))
            recovery = "; the device was reopened as it was";
        else
            recovery = "; the device could not be reset again";
        r.state = kmrp_hrtf::Read(al::g_hrtfApi, al::g_device);
    }
    al::g_hrtfState = r.state;
    al::g_hrtfRestart = r.outcome == kmrp_hrtf::kNoReset || r.outcome == kmrp_hrtf::kResetFailed;
    char line[300];
    std::snprintf(line, sizeof line, "[KMRP] openal-eax: headphones 3D (HRTF) chosen %s (%s), asked %s: %s, now %s, output %s%s",
                  kmrp_hrtf::ModeName(mode), saved ? "saved" : "NOT saved", kmrp_hrtf::ModeName(now),
                  kmrp_hrtf::OutcomeName(r.outcome), kmrp_hrtf::StatusName(r.state.status),
                  kmrp_hrtf::OutputName(r.state.output), recovery);
    KmrpRuntimeLog(line);
    Rare("%s", line + 7);
}

void KmrpInstallMilesTrace()
{
    wchar_t options[MAX_PATH];
    if (!KmrpGamePath(options, L"configs\\kmrp.ini")) return;
    const bool trace = GetPrivateProfileIntW(L"Sound", L"miles-trace", 0, options) != 0;
    g_eaxWanted = GetPrivateProfileIntW(L"Sound", L"openal-eax", 1, options) != 0;
    if (!trace && !g_eaxWanted) return;
    InitializeCriticalSection(&g_lock);
    g_start = g_lastSummary = GetTickCount();
    // Shared, so the log can be read while the game writes it.
    wchar_t path[MAX_PATH];
    if (trace && KmrpLogPath(path, L"kmrp-miles.log")) g_log = _wfsopen(path, L"a", _SH_DENYNO);
    Rare("---- miles-trace=%d openal-eax=%d: the game's 3D sound calls into Miles", trace, g_eaxWanted);
    auto base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const IMAGE_DATA_DIRECTORY& imports = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    int taken = 0;
    for (auto entry = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + imports.VirtualAddress);
         imports.VirtualAddress && entry->Name; ++entry) {
        if (_stricmp(reinterpret_cast<const char*>(base + entry->Name), "mss32.dll") || !entry->OriginalFirstThunk) continue;
        auto names = reinterpret_cast<const IMAGE_THUNK_DATA32*>(base + entry->OriginalFirstThunk);
        auto slots = reinterpret_cast<void**>(base + entry->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal)) continue;
            const char* name = reinterpret_cast<const char*>(
                reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name);
            for (const Slot& each : kSlots) {
                if (std::strcmp(each.name, name)) continue;
                DWORD old = 0;
                if (!VirtualProtect(slots, sizeof *slots, PAGE_READWRITE, &old)) break;
                *each.real = *slots;
                *slots = each.wrapper;
                VirtualProtect(slots, sizeof *slots, old, &old);
                ++taken;
                break;
            }
        }
    }
    const unsigned all = static_cast<unsigned>(sizeof kSlots / sizeof *kSlots);
    // All or none: KMRP's providers need every one of the 26.
    if (g_eaxWanted && taken != static_cast<int>(all)) g_eaxWanted = false;
    Rare("%d of %u import slots taken", taken, all);
}
