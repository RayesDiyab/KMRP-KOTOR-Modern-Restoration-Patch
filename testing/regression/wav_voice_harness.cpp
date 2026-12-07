// A voice of KMRP's OpenAL Soft 3D sound given sounds (src/controller-native/K1WavVoice.h, the code
// the module compiles) on the real soft_oal.dll, on OpenAL Soft's null output: a good sound, then
// broken ones (a corrupt header, memory that cannot be read, a size past the readable memory, data
// OpenAL Soft refuses, an error left by an earlier call), each leaving the voice silent with its
// old buffer gone, then a good sound again; and thousands of loads leaving no buffer behind.
// Test-WavVoice.py builds and runs this: wav-voice.exe DLL.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <psapi.h>
#include <vector>

// The OpenAL calls K1WavVoice.h makes, as K1Miles3D.cpp declares them (namespace al).
namespace al {
constexpr int PITCH = 0x1003, LOOPING = 0x1007, BUFFER = 0x1009, SOURCE_STATE = 0x1010, PLAYING = 0x1012,
              STOPPED = 0x1014, FORMAT_MONO8 = 0x1100, FORMAT_MONO16 = 0x1101, FORMAT_STEREO8 = 0x1102,
              FORMAT_STEREO16 = 0x1103;
#define AL_FN(name, ret, ...) using name##Fn = ret(__cdecl*)(__VA_ARGS__); name##Fn name = nullptr;
AL_FN(alcOpenDevice, void*, const char*)
AL_FN(alcCreateContext, void*, void*, const int*)
AL_FN(alcMakeContextCurrent, char, void*)
AL_FN(alcDestroyContext, void, void*)
AL_FN(alcCloseDevice, char, void*)
AL_FN(alGetError, int, void)
AL_FN(alGenSources, void, int, unsigned*)
AL_FN(alDeleteSources, void, int, const unsigned*)
AL_FN(alGenBuffers, void, int, unsigned*)
AL_FN(alDeleteBuffers, void, int, const unsigned*)
AL_FN(alIsBuffer, char, unsigned)
AL_FN(alBufferData, void, unsigned, int, const void*, int, int)
AL_FN(alSourcei, void, unsigned, int, int)
AL_FN(alSourcef, void, unsigned, int, float)
AL_FN(alGetSourcei, void, unsigned, int, int*)
AL_FN(alSourcePlay, void, unsigned)
AL_FN(alSourceStop, void, unsigned)
#undef AL_FN
}  // namespace al

#include "../../src/controller-native/K1WavVoice.h"

static int failures = 0;
static int checks = 0;
static void Check(bool ok, const char* what)
{
    ++checks;
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

struct Voice { unsigned source = 0, buffer = 0; std::uint32_t rate = 0; };

// A PCM WAV: CHANNELS, BITS, RATE, FRAMES of a quiet tone.
static std::vector<unsigned char> Wav(int channels, int bits, std::uint32_t rate, std::uint32_t frames)
{
    const std::uint32_t block = static_cast<std::uint32_t>(channels * bits / 8), data = block * frames;
    std::vector<unsigned char> b(44 + data);
    auto u32 = [&](std::size_t at, std::uint32_t v) { std::memcpy(&b[at], &v, 4); };
    auto u16 = [&](std::size_t at, std::uint16_t v) { std::memcpy(&b[at], &v, 2); };
    std::memcpy(&b[0], "RIFF", 4); u32(4, 36 + data); std::memcpy(&b[8], "WAVE", 4);
    std::memcpy(&b[12], "fmt ", 4); u32(16, 16); u16(20, 1); u16(22, static_cast<std::uint16_t>(channels));
    u32(24, rate); u32(28, rate * block); u16(32, static_cast<std::uint16_t>(block)); u16(34, static_cast<std::uint16_t>(bits));
    std::memcpy(&b[36], "data", 4); u32(40, data);
    for (std::uint32_t i = 0; i < data; ++i) b[44 + i] = static_cast<unsigned char>((i * 7) & 0x0F);
    return b;
}

static int BufferOf(const Voice& v) { int b = -1; al::alGetSourcei(v.source, al::BUFFER, &b); return b; }
static int StateOf(const Voice& v) { int s = 0; al::alGetSourcei(v.source, al::SOURCE_STATE, &s); return s; }
static bool Silent(const Voice& v) { return v.buffer == 0 && BufferOf(v) == 0; }

// What the game does after set_file, whatever it returned: play the voice.
static void Play(const Voice& v) { al::alSourcePlay(v.source); }

// alBufferData as OpenAL Soft would refuse it: a format it does not know.
static al::alBufferDataFn g_realBufferData = nullptr;
static void __cdecl RefusedBufferData(unsigned b, int, const void* data, int size, int rate)
{
    g_realBufferData(b, 0, data, size, rate);
}

static std::size_t PrivateBytes()
{
    PROCESS_MEMORY_COUNTERS_EX c{};
    c.cb = sizeof c;
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&c), sizeof c);
    return c.PrivateUsage;
}

int main(int argc, char** argv)
{
    if (argc < 2) { std::printf("usage: wav-voice DLL\n"); return 2; }
    const HMODULE dll = LoadLibraryA(argv[1]);
    if (!dll) { std::printf("FAIL cannot load %s (%lu)\n", argv[1], GetLastError()); return 1; }
#define GET(name) al::name = reinterpret_cast<al::name##Fn>(GetProcAddress(dll, #name)); \
    if (!al::name) { std::printf("FAIL %s missing\n", #name); return 1; }
    GET(alcOpenDevice) GET(alcCreateContext) GET(alcMakeContextCurrent) GET(alcDestroyContext) GET(alcCloseDevice)
    GET(alGetError) GET(alGenSources) GET(alDeleteSources) GET(alGenBuffers) GET(alDeleteBuffers) GET(alIsBuffer)
    GET(alBufferData) GET(alSourcei) GET(alSourcef) GET(alGetSourcei) GET(alSourcePlay) GET(alSourceStop)
#undef GET
    void* const device = al::alcOpenDevice(nullptr);
    void* const context = device ? al::alcCreateContext(device, nullptr) : nullptr;
    if (!context || !al::alcMakeContextCurrent(context)) { std::printf("FAIL no OpenAL Soft null output\n"); return 1; }

    Voice v;
    al::alGenSources(1, &v.source);
    char what[120];

    // 1. A good sound plays; the game's 22,050 Hz mono 16 bit.
    const auto good = Wav(1, 16, 22050, 22050);
    Check(kmrp_wav_voice::LoadWav(v, good.data(), what), "a good sound loads");
    Check(v.buffer && BufferOf(v) == static_cast<int>(v.buffer) && v.rate == 22050, "a good sound: its buffer on the source");
    al::alSourcei(v.source, al::LOOPING, 1);   // the game loops some voices: the worst case for OA-1
    Play(v);
    Check(StateOf(v) == al::PLAYING, "a good sound plays");
    unsigned old = v.buffer;

    // 2. A corrupt header: the voice silent, the old sound gone (OA-1), not left playing.
    auto corrupt = good;
    std::memcpy(&corrupt[8], "WAVX", 4);
    Check(!kmrp_wav_voice::LoadWav(v, corrupt.data(), what), "a corrupt header is refused");
    Check(Silent(v), "a corrupt header: the voice has no buffer");
    Check(!al::alIsBuffer(old), "a corrupt header: the old buffer is deleted");
    Play(v);
    Check(StateOf(v) != al::PLAYING, "a corrupt header: playing the voice plays nothing");

    // 3. Recovery: a good sound again, stereo 8 bit this time.
    const auto stereo = Wav(2, 8, 44100, 4410);
    Check(kmrp_wav_voice::LoadWav(v, stereo.data(), what), "after a refusal a good sound loads");
    Check(v.buffer && BufferOf(v) == static_cast<int>(v.buffer) && v.rate == 44100, "recovered: the new buffer on the source");
    int looping = -1;
    al::alGetSourcei(v.source, al::LOOPING, &looping);
    Check(looping == 0, "recovered: looping reset");
    Play(v);
    Check(StateOf(v) == al::PLAYING, "recovered: it plays");

    // 4. Memory that cannot be read: no pointer, a page with no access, and a header whose size
    // runs past the readable page into one that cannot be read.
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    const std::size_t page = si.dwPageSize;
    auto* const pages = static_cast<unsigned char*>(VirtualAlloc(nullptr, page * 2, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    DWORD was = 0;
    VirtualProtect(pages + page, page, PAGE_NOACCESS, &was);
    old = v.buffer;
    Check(!kmrp_wav_voice::LoadWav(v, nullptr, what) && Silent(v) && !al::alIsBuffer(old), "no image: silent, old buffer gone");
    Check(kmrp_wav_voice::LoadWav(v, good.data(), what), "good again");
    Check(!kmrp_wav_voice::LoadWav(v, pages + page, what) && Silent(v), "an image that cannot be read: silent");
    Check(std::strcmp(what, "not readable") == 0, "an image that cannot be read: said so");
    const auto shortWav = Wav(1, 16, 22050, 100);
    unsigned char* const at = pages + page - shortWav.size();
    std::memcpy(at, shortWav.data(), shortWav.size());
    std::uint32_t riff = static_cast<std::uint32_t>(page * 4);   // claims more than the page holds
    std::memcpy(at + 4, &riff, 4);
    Check(kmrp_wav_voice::LoadWav(v, good.data(), what), "good again");
    Check(!kmrp_wav_voice::LoadWav(v, at, what) && Silent(v), "a size past readable memory: silent");
    riff = 0xFFFFFFF0u;   // near 4 GB: past the 256 MB a sound may be
    std::memcpy(at + 4, &riff, 4);
    Check(!kmrp_wav_voice::LoadWav(v, at, what) && Silent(v), "a size of 4 GB: silent");
    riff = static_cast<std::uint32_t>(shortWav.size() - 8);
    std::memcpy(at + 4, &riff, 4);
    Check(kmrp_wav_voice::LoadWav(v, at, what), "the same sound with its true size, ending at the unreadable page: plays");

    // 5. OpenAL Soft refuses the data: the new buffer deleted, the voice silent, nothing left over.
    g_realBufferData = al::alBufferData;
    al::alBufferData = &RefusedBufferData;
    old = v.buffer;
    Check(!kmrp_wav_voice::LoadWav(v, good.data(), what), "data OpenAL Soft refuses: not loaded");
    Check(Silent(v) && !al::alIsBuffer(old), "data OpenAL Soft refuses: silent, old buffer gone");
    Check(al::alGetError() == 0, "data OpenAL Soft refuses: no error left for the next call");
    al::alBufferData = g_realBufferData;
    Check(kmrp_wav_voice::LoadWav(v, good.data(), what) && BufferOf(v) == static_cast<int>(v.buffer), "after a refusal by OpenAL Soft: loads");

    // 6. An error left by an earlier call is not this load's.
    al::alSourcei(v.source, 0x7FFF, 0);   // an enum OpenAL Soft does not know: AL_INVALID_ENUM
    Check(kmrp_wav_voice::LoadWav(v, good.data(), what), "an earlier call's error does not refuse a good sound");

    // 7. A voice with no source (its source could not be made): Unload only forgets the buffer.
    Voice none;
    none.buffer = 1234;
    kmrp_wav_voice::Unload(none);
    Check(none.buffer == 0, "no source: the buffer forgotten, nothing called");

    // 8. Thousands of loads, good and refused in turn: every buffer let go, memory flat.
    std::vector<unsigned> seen;
    const std::size_t before = PrivateBytes();
    for (int i = 0; i < 20000; ++i) {
        const bool ok = kmrp_wav_voice::LoadWav(v, (i % 3) ? good.data() : corrupt.data(), what);
        if (ok && seen.size() < 64) seen.push_back(v.buffer);
        if (i % 3 == 0) Check(!ok && Silent(v), "in the loop: refused sounds are silent");
    }
    const std::size_t after = PrivateBytes();
    int alive = 0;
    for (unsigned b : seen) alive += al::alIsBuffer(b) && b != v.buffer ? 1 : 0;
    Check(alive == 0, "in the loop: no buffer but the last one alive");
    std::printf("20000 loads: private memory %+lld KB\n", (static_cast<long long>(after) - static_cast<long long>(before)) / 1024);
    Check(after < before + 4 * 1024 * 1024, "in the loop: memory does not grow");

    kmrp_wav_voice::Unload(v);
    Check(Silent(v), "unloaded: silent");
    al::alDeleteSources(1, &v.source);
    al::alcMakeContextCurrent(nullptr);
    al::alcDestroyContext(context);
    al::alcCloseDevice(device);
    std::printf("%d checks: %s\n", checks, failures ? "FAILED" : "all passed");
    return failures ? 1 : 0;
}
