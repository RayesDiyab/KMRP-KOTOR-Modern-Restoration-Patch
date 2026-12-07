// K1WavImage.h fed well-formed, odd and broken WAV images (docs/audio-audit-1.6.1.md, OA-1 to
// OA-3). Every image is placed so that its last byte is the last byte of a readable page, with
// a page that cannot be read after it: a read past the end stops this program.
#include "../../src/controller-native/K1WavImage.h"

#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>

namespace {

int g_failed = 0;
int g_checks = 0;

void Check(bool ok, const char* what)
{
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("FAIL: %s\n", what);
    }
}

// Two pages per 64 KB step of the image's size; the image ends where the no-access page starts.
struct Fenced {
    unsigned char* base = nullptr;
    std::size_t reserved = 0;
    unsigned char* image = nullptr;
    Fenced(const std::vector<unsigned char>& bytes)
    {
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        const std::size_t page = si.dwPageSize;
        const std::size_t body = (bytes.size() + page - 1) / page * page + (bytes.empty() ? page : 0);
        reserved = body + page;
        base = static_cast<unsigned char*>(VirtualAlloc(nullptr, reserved, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        DWORD old;
        VirtualProtect(base + body, page, PAGE_NOACCESS, &old);
        image = base + body - bytes.size();
        if (!bytes.empty()) std::memcpy(image, bytes.data(), bytes.size());
    }
    ~Fenced() { VirtualFree(base, 0, MEM_RELEASE); }
};

void Put16(std::vector<unsigned char>& v, unsigned x) { v.push_back(x & 0xFF); v.push_back((x >> 8) & 0xFF); }
void Put32(std::vector<unsigned char>& v, std::uint32_t x)
{
    for (int i = 0; i < 4; ++i) v.push_back((x >> (8 * i)) & 0xFF);
}
void Tag(std::vector<unsigned char>& v, const char* t) { v.insert(v.end(), t, t + 4); }

struct Spec {
    unsigned format = 1, channels = 1, rate = 22050, bits = 16;
    std::uint32_t dataBytes = 100;
    bool extensible = false;
    unsigned sub = 1;          // extensible subformat
    unsigned validBits = 0;    // 0: the same as bits
    bool listFirst = false;    // an odd-sized LIST chunk, padded, before fmt
    bool dataBeforeFmt = false;
};

std::vector<unsigned char> Make(const Spec& s)
{
    std::vector<unsigned char> v;
    Tag(v, "RIFF");
    Put32(v, 0);
    Tag(v, "WAVE");
    std::vector<unsigned char> fmt, data, list;
    Tag(fmt, "fmt ");
    Put32(fmt, s.extensible ? 40 : 16);
    Put16(fmt, s.extensible ? 0xFFFE : s.format);
    Put16(fmt, s.channels);
    Put32(fmt, s.rate);
    Put32(fmt, s.rate * s.channels * s.bits / 8);
    Put16(fmt, s.channels * s.bits / 8);
    Put16(fmt, s.bits);
    if (s.extensible) {
        Put16(fmt, 22);
        Put16(fmt, s.validBits ? s.validBits : s.bits);
        Put32(fmt, s.channels == 1 ? 4 : 3);
        Put16(fmt, s.sub);
        const unsigned char rest[14] = {0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71};
        fmt.insert(fmt.end(), rest, rest + 14);
    }
    Tag(data, "data");
    Put32(data, s.dataBytes);
    for (std::uint32_t i = 0; i < s.dataBytes; ++i) data.push_back(static_cast<unsigned char>(i));
    if (s.dataBytes & 1) data.push_back(0);
    if (s.listFirst) {
        Tag(list, "LIST");
        Put32(list, 3);
        list.push_back('a'); list.push_back('b'); list.push_back('c'); list.push_back(0);
        v.insert(v.end(), list.begin(), list.end());
    }
    if (s.dataBeforeFmt) {
        v.insert(v.end(), data.begin(), data.end());
        v.insert(v.end(), fmt.begin(), fmt.end());
    } else {
        v.insert(v.end(), fmt.begin(), fmt.end());
        v.insert(v.end(), data.begin(), data.end());
    }
    const std::uint32_t riff = static_cast<std::uint32_t>(v.size() - 8);
    std::memcpy(&v[4], &riff, 4);
    return v;
}

bool Read(const std::vector<unsigned char>& bytes, KmrpWavImage& w, std::uint64_t available = ~0ull)
{
    Fenced f(bytes);
    char what[120];
    const std::uint64_t n = available == ~0ull ? bytes.size() : available;
    const bool ok = KmrpReadWavImage(f.image, n, w, what, sizeof what);
    // The data pointer, if any, lies inside the image.
    if (w.data) Check(w.data >= f.image && w.data + w.dataSize <= f.image + bytes.size(), "data inside the image");
    return ok;
}

}  // namespace

int main()
{
    KmrpWavImage w;

    // The game's own: 16-bit mono PCM, and the one 8-bit file.
    Check(Read(Make({}), w) && w.channels == 1 && w.bits == 16 && w.rate == 22050 && w.dataSize == 100, "PCM16 mono");
    { Spec s; s.bits = 8; s.dataBytes = 77; Check(Read(Make(s), w) && w.dataSize == 77, "PCM8 mono, odd length kept"); }
    { Spec s; s.channels = 2; s.dataBytes = 400; Check(Read(Make(s), w) && w.channels == 2 && w.dataSize == 400, "PCM16 stereo"); }

    // Whole frames only (OpenAL Soft refuses the rest).
    { Spec s; s.dataBytes = 101; Check(Read(Make(s), w) && w.dataSize == 100, "PCM16 odd length cut to 100"); }
    { Spec s; s.channels = 2; s.dataBytes = 403; Check(Read(Make(s), w) && w.dataSize == 400, "stereo cut to frames"); }
    { Spec s; s.dataBytes = 1; Check(!Read(Make(s), w), "less than one frame refused"); }
    { Spec s; s.dataBytes = 0; Check(!Read(Make(s), w), "empty data refused"); }

    // Chunk order and padding.
    { Spec s; s.listFirst = true; Check(Read(Make(s), w) && w.dataSize == 100, "odd LIST chunk padded before fmt"); }
    { Spec s; s.dataBeforeFmt = true; Check(Read(Make(s), w) && w.dataSize == 100, "data before fmt"); }

    // Formats it does not take.
    { Spec s; s.format = 0x55; Check(!Read(Make(s), w), "MP3 in WAV refused"); }
    { Spec s; s.format = 0x11; s.bits = 4; Check(!Read(Make(s), w), "IMA ADPCM refused (the engine decodes the game's)"); }
    { Spec s; s.format = 3; s.bits = 32; Check(!Read(Make(s), w), "float refused"); }
    { Spec s; s.bits = 24; s.dataBytes = 99; Check(!Read(Make(s), w), "24-bit refused"); }
    { Spec s; s.channels = 6; s.dataBytes = 120; Check(!Read(Make(s), w), "six channels refused"); }
    { Spec s; s.channels = 0; Check(!Read(Make(s), w), "no channels refused"); }
    { Spec s; s.rate = 0; Check(!Read(Make(s), w), "rate 0 refused"); }
    { Spec s; s.rate = 1000000; Check(!Read(Make(s), w), "rate 1 MHz refused"); }

    // WAVE_FORMAT_EXTENSIBLE.
    { Spec s; s.extensible = true; Check(Read(Make(s), w) && w.format == 1, "extensible PCM taken"); }
    { Spec s; s.extensible = true; s.sub = 3; s.bits = 32; Check(!Read(Make(s), w), "extensible float refused"); }
    { Spec s; s.extensible = true; s.validBits = 12; Check(!Read(Make(s), w), "extensible 12 valid bits in 16 refused"); }

    // Sizes that lie.
    {
        std::vector<unsigned char> v = Make({});
        const std::uint32_t big = 0x7FFFFFF0;
        std::memcpy(&v[4], &big, 4);
        Check(Read(v, w) && w.dataSize == 100, "RIFF size past the end: only what is there is read");
    }
    {
        std::vector<unsigned char> v = Make({});
        const std::uint32_t big = 0xFFFFFFF0;   // the data chunk claims more than there is
        std::memcpy(&v[v.size() - 100 - 4], &big, 4);
        Check(Read(v, w) && w.dataSize == 100, "data size past the end: clamped");
    }
    for (std::uint32_t chunk : {0xFFFFFFF7u, 0xFFFFFFF8u, 0xFFFFFFFFu, 0x80000000u}) {
        // A junk chunk whose size would wrap a 32-bit walk back onto itself (OA-2).
        std::vector<unsigned char> v;
        Tag(v, "RIFF"); Put32(v, 0); Tag(v, "WAVE");
        Tag(v, "junk"); Put32(v, chunk);
        const std::vector<unsigned char> rest = Make({});
        v.insert(v.end(), rest.begin() + 12, rest.end());
        const std::uint32_t riff = static_cast<std::uint32_t>(v.size() - 8);
        std::memcpy(&v[4], &riff, 4);
        Check(!Read(v, w), "huge junk chunk: the walk ends, nothing found after it");
    }
    {
        // fmt cut short by the end of the image.
        std::vector<unsigned char> v = Make({});
        v.resize(12 + 8 + 10);
        Check(!Read(v, w), "fmt cut short");
    }
    {
        std::vector<unsigned char> v = Make({});
        Check(!Read(v, w, 11), "fewer than 12 bytes");
        v[0] = 'X';
        Check(!Read(v, w), "not RIFF");
    }
    Check(!KmrpReadWavImage(nullptr, 100, w, nullptr, 0), "null image");

    // Every prefix of a good file, and random damage: never a read outside the image.
    {
        Spec s; s.listFirst = true; s.extensible = true; s.dataBytes = 64;
        const std::vector<unsigned char> good = Make(s);
        for (std::size_t n = 0; n <= good.size(); ++n) {
            std::vector<unsigned char> v(good.begin(), good.begin() + n);
            Read(v, w);
        }
        std::mt19937 rng(117);
        for (int i = 0; i < 20000; ++i) {
            std::vector<unsigned char> v = good;
            const int hits = 1 + static_cast<int>(rng() % 6);
            for (int k = 0; k < hits; ++k) v[12 + rng() % (v.size() - 12)] = static_cast<unsigned char>(rng());
            if (rng() % 4 == 0) v.resize(12 + rng() % (v.size() - 11));
            if (Read(v, w)) {
                const unsigned frame = w.channels * (w.bits / 8u);
                Check(frame && w.dataSize % frame == 0 && w.dataSize >= frame, "taken: whole frames");
            }
        }
        ++g_checks;
    }

    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
