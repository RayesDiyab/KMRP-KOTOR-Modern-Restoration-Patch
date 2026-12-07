// The game's 3D sound calls into Miles: written down, and given EAX on OpenAL Soft (issue 117,
// docs/eax-openal-soft.md). Diagnostic and experimental: off unless turned on.
//
// Off unless configs\kmrp.ini has, in [Sound],
//
//     miles-trace=1     the calls are written to KMRP\logs\kmrp-miles.log
//     openal-eax=1      three EAX providers of KMRP's own, played through KMRP\soft_oal.dll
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
// game misnames three of the others). Obstruction and the effects level go to the source's EAX
// obstruction and room level. Positions undo the game's Z flip: OpenAL is right-handed.
#include "KmrpOptions.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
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
constexpr U kRoomTable = 0x0074C610;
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

struct Guard {
    Guard() { EnterCriticalSection(&g_lock); }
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
AL_FN(EAXSet, int, const Guid*, unsigned, unsigned, void*, unsigned)
#undef AL_FN

bool g_tried = false, g_ready = false;
unsigned g_eaxErrors = 0;

bool Open()
{
    if (g_tried) return g_ready;
    g_tried = true;
    wchar_t path[MAX_PATH];
    HMODULE dll = KmrpGamePath(path, L"KMRP\\soft_oal.dll") ? LoadLibraryW(path) : nullptr;
    if (!dll) { Rare("openal-eax: KMRP\\soft_oal.dll did not load (%lu)", GetLastError()); return false; }
#define GET(name) name = reinterpret_cast<name##Fn>(GetProcAddress(dll, #name)); if (!name) { Rare("openal-eax: no " #name); return false; }
    GET(alcOpenDevice) GET(alcCreateContext) GET(alcMakeContextCurrent) GET(alIsExtensionPresent) GET(alGetProcAddress)
    GET(alGetError) GET(alDistanceModel) GET(alGenSources) GET(alDeleteSources) GET(alGenBuffers) GET(alDeleteBuffers)
    GET(alBufferData) GET(alSourcei) GET(alSourcef) GET(alSource3f) GET(alGetSourcei) GET(alSourcePlay)
    GET(alSourcePause) GET(alSourceStop) GET(alListener3f) GET(alListenerfv)
#undef GET
    void* device = alcOpenDevice(nullptr);
    void* context = device ? alcCreateContext(device, nullptr) : nullptr;
    if (!context || !alcMakeContextCurrent(context)) { Rare("openal-eax: no OpenAL device or context"); return false; }
    if (!alIsExtensionPresent("EAX3.0")) { Rare("openal-eax: OpenAL Soft has no EAX3.0 here"); return false; }
    EAXSet = reinterpret_cast<EAXSetFn>(alGetProcAddress("EAXSet"));
    if (!EAXSet) { Rare("openal-eax: no EAXSet"); return false; }
    alDistanceModel(INVERSE_DISTANCE_CLAMPED);
    Rare("openal-eax: OpenAL Soft open, EAX 3 present");
    return g_ready = true;
}

void Eax(const Guid& set, unsigned property, unsigned source, void* value, unsigned size)
{
    const int error = EAXSet(&set, property, source, value, size);
    if (error && g_eaxErrors++ < 16) Rare("openal-eax: EAXSet(%08X, %u, %u) -> %d", set.a, property, source, error);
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
};
Voice g_voices[64] = {};
Voice* AsVoice(U h)
{
    if (!g_eaxWanted) return nullptr;
    const auto p = reinterpret_cast<Voice*>(h);
    return p >= g_voices && p < g_voices + 64 && p->used ? p : nullptr;
}
int g_room = 0;
float g_rolloff = 1.0f;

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
U __stdcall T_close_provider(U p)
{
    Guard g;
    Rare("AIL_close_3D_provider(%08X)", p);
    return IsFakeProvider(p) ? 0 : real_close_provider(p);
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
        al::alDeleteSources(1, &v->source);
        *v = Voice{};
        return 0;
    }
    return real_release(s);
}
// The file image's format and data chunks: PCM only (format 1), 8 or 16 bit, 1 or 2 channels.
bool LoadWav(Voice& v, const unsigned char* b, char (&what)[120])
{
    if (!b || IsBadReadPtr(b, 12) || std::memcmp(b, "RIFF", 4) || std::memcmp(b + 8, "WAVE", 4)) {
        std::snprintf(what, sizeof what, "not a WAV");
        return false;
    }
    std::uint32_t size;
    std::memcpy(&size, b + 4, 4);
    if (IsBadReadPtr(b, size + 8)) { std::snprintf(what, sizeof what, "WAV not readable"); return false; }
    std::uint16_t format = 0, channels = 0, bits = 0;
    std::uint32_t rate = 0, dataSize = 0;
    const unsigned char* data = nullptr;
    for (std::uint32_t at = 12; at + 8 <= size + 8;) {
        std::uint32_t chunk;
        std::memcpy(&chunk, b + at + 4, 4);
        if (!std::memcmp(b + at, "fmt ", 4) && chunk >= 16) {
            std::memcpy(&format, b + at + 8, 2); std::memcpy(&channels, b + at + 10, 2);
            std::memcpy(&rate, b + at + 12, 4); std::memcpy(&bits, b + at + 22, 2);
        } else if (!std::memcmp(b + at, "data", 4)) {
            data = b + at + 8;
            dataSize = (std::min)(chunk, size + 8 - (at + 8));
        }
        at += 8 + chunk + (chunk & 1);
    }
    std::snprintf(what, sizeof what, "WAV format %u, %u ch, %u Hz, %u bit, %u bytes", format, channels, rate, bits, dataSize);
    if (format != 1 || !data || !rate || (bits != 8 && bits != 16) || (channels != 1 && channels != 2)) return false;
    const int alFormat = channels == 1 ? (bits == 8 ? al::FORMAT_MONO8 : al::FORMAT_MONO16)
                                       : (bits == 8 ? al::FORMAT_STEREO8 : al::FORMAT_STEREO16);
    Unload(v);
    al::alGenBuffers(1, &v.buffer);
    al::alBufferData(v.buffer, alFormat, data, static_cast<int>(dataSize), static_cast<int>(rate));
    al::alSourcei(v.source, al::BUFFER, static_cast<int>(v.buffer));
    al::alSourcef(v.source, al::PITCH, 1.0f);
    al::alSourcei(v.source, al::LOOPING, 0);
    v.rate = rate;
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
        if (g_log && b && !IsBadReadPtr(b, 36) && !std::memcmp(b, "RIFF", 4) && !std::memcmp(b + 8, "WAVEfmt ", 8)) {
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
    Rare("AIL_resume_3D_sample(%08X)", s);
    if (Voice* v = AsVoice(s)) { if (v->buffer) al::alSourcePlay(v->source); return 0; }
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
        std::int32_t mb = Millibels(AsFloat(f));
        al::Eax(al::kEax30Buffer, al::kSourceRoom, v->source, &mb, sizeof mb);
        return 0;
    }
    return real_effects(s, f);
}
U __stdcall T_position(U o, U x, U y, U z)
{
    Guard g;
    const U values[3] = {x, y, z};
    Count(kPosition, o, values);
    if (g_eaxWanted && o == kFakeListener) { al::alListener3f(al::POSITION, AsFloat(x), AsFloat(y), -AsFloat(z)); return 0; }
    if (Voice* v = AsVoice(o)) { al::alSource3f(v->source, al::POSITION, AsFloat(x), AsFloat(y), -AsFloat(z)); return 0; }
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
            (value - kRoomTable) % kRoomRow == 4)
            al::Eax(al::kEax30Listener, al::kListenerAll, 0, reinterpret_cast<void*>(value - 4), kRoomRow);
        r = 1;
    } else {
        r = real_preference(p, name, value);
    }
    U raw = 0;
    if (value && !IsBadReadPtr(reinterpret_cast<const void*>(value), 4)) std::memcpy(&raw, reinterpret_cast<const void*>(value), 4);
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

void KmrpInstallMilesTrace()
{
    wchar_t options[MAX_PATH];
    if (!KmrpGamePath(options, L"configs\\kmrp.ini")) return;
    const bool trace = GetPrivateProfileIntW(L"Sound", L"miles-trace", 0, options) != 0;
    g_eaxWanted = GetPrivateProfileIntW(L"Sound", L"openal-eax", 0, options) != 0;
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
