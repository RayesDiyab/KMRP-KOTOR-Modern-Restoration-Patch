// The code page a game's text is in, read from its dialog.tlk (issue 122, 2026-12-06).
//
// KOTOR draws text byte by byte, each byte a place in a font's 256-place atlas, and a
// translation's dialog.tlk is in the single-byte code page of its language. KMRP Original HD
// has a TXI for each code page it draws (tools/build_hd_original_atlases.py); this says
// which one the game needs. dialog.tlk names only a language, and fan translations keep the
// English one, so the text is read: tools/kmrp_codepage.py is the reference and says how,
// and testing/regression/Test-CodePage.py runs both on the same texts.
//
// No Windows and no game in here: the module feeds it the file (K1RuntimeAssets.cpp,
// GameCodePage) and a harness feeds it test files.
#pragma once
#include <cstddef>

namespace KmrpCodePage {

// Written by tools/kmrp_codepage.py --write: each byte's class, 0 to 255, per code page.
constexpr int kPages[] = {1252, 1254, 1250, 1257, 1251, 1253};
constexpr bool kOwnWords[] = {false, false, false, false, true, true};
constexpr const char* kClasses[] = {
    // 1252
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0444444444444444444444444440000003333333333333333333333333300000"
    "0003000000402040000000000030103200000000000000000000030000000000"
    "2224242222222222422224204222244111131311111111113111131031111331",
    // 1254
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0444444444444444444444444440000003333333333333333333333333300000"
    "0003000000404000000000000030300400000000000000000000030000000000"
    "4424444244444224244444204442222333133331333331131333331033311113",
    // 1250
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0444444444444444444444444440000003333333333333333333333333300000"
    "0000000000202222000000000010111100020200002000020001030001102011"
    "2222222422242222222222202222222311111113111311111111111011111110",
    // 1257
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0444444444444444444444444440000003333333333333333333333333300000"
    "0000000000000000000000000000000000000000404000040000030030300003"
    "2224242224422222242442202442242311131311133111111313311013311310",
    // 1251
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0444444444444444444444444440000003333333333333333333333333300000"
    "2201000000202222100000000010111102120200202000020021130010101211"
    "2222222222222222222222222222222211111111111111111111111111111111",
    // 1253
    "0000000000000000000000000000000000000000000000000000000000000000"
    "0444444444444444444444444440000003333333333333333333333333300000"
    "0003000000000000000000000000000000200000000000000000030022202022"
    "1222222222222222220222222222111111111111111111111111111111111110",
};

constexpr int kCount = static_cast<int>(sizeof(kPages) / sizeof(kPages[0]));
constexpr int kMinLetters = 50;    // fewer letters from 0x80 up is Windows-1252
constexpr int kSureTenths = 9;     // below 9/10 of the letters, no code page is sure: 0

enum Class { None = 0, Small = 1, Capital = 2, OtherSmall = 3, OtherCapital = 4 };

inline int ClassOf(int page, unsigned char byte) { return kClasses[page][byte] - '0'; }
inline bool AsciiLetter(unsigned char b) { return (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z'); }

// The text's bytes, fed in any number of parts, scored for each code page.
class Reader {
public:
    void Feed(const unsigned char* text, size_t size)
    {
        for (size_t at = 0; at < size; ++at) {
            const unsigned char byte = text[at];
            // A script's letter and an ASCII letter side by side, either way round.
            const unsigned char mixed = AsciiLetter(previous) ? byte : AsciiLetter(byte) ? previous : 0;
            if (mixed >= 0x80)
                for (int page = 0; page < kCount; ++page) {
                    const int c = ClassOf(page, mixed);
                    if (kOwnWords[page] && (c == Small || c == Capital)) score[page] -= 2;
                }
            // A capital right after a small letter, one of the two from 0x80 up.
            if (byte >= 0x80 || previous >= 0x80)
                for (int page = 0; page < kCount; ++page) {
                    const int c = ClassOf(page, byte), before = ClassOf(page, previous);
                    if ((c == Capital || c == OtherCapital) && (before == Small || before == OtherSmall)) score[page] -= 2;
                }
            if (byte >= 0x80) {
                bool any = false;
                for (int page = 0; page < kCount; ++page) {
                    const int c = ClassOf(page, byte);
                    if (c == None) continue;
                    any = true;
                    score[page] += c == Small || c == Capital ? 1 : -1;
                }
                if (any) ++letters;
            }
            previous = byte;
        }
    }

    // 1250, 1251, 1252, 1253, 1254 or 1257, as tools/kmrp_codepage.py detect; 0 when the best
    // page other than 1252 reads under nine tenths of the letters (SURE_TENTHS there).
    int Result() const
    {
        int best = 0;
        for (int page = 1; page < kCount; ++page)
            if (score[page] > score[best]) best = page;   // a tie keeps the earlier
        if (letters < kMinLetters || score[best] <= 0) return 1252;
        if (kPages[best] != 1252 && score[best] * 10 < letters * kSureTenths) return 0;
        return kPages[best];
    }

    long long Score(int page) const { return score[page]; }
    long long Letters() const { return letters; }

private:
    long long score[kCount] = {};
    long long letters = 0;
    unsigned char previous = 0;
};

// From the header alone: the code page a language number settles, -1 when the text must be
// read, 0 for one KMRP has no font for (128 and up, two-byte code pages). `header` is the
// file's first 20 bytes; `textAt` is where the text starts.
inline int FromHeader(const unsigned char* header, size_t size, unsigned& textAt)
{
    const auto u32 = [header](int at) {
        return static_cast<unsigned>(header[at]) | static_cast<unsigned>(header[at + 1]) << 8 |
               static_cast<unsigned>(header[at + 2]) << 16 | static_cast<unsigned>(header[at + 3]) << 24;
    };
    static const char kSignature[] = "TLK V3.0";
    if (size < 20) return 1252;
    for (int i = 0; i < 8; ++i)
        if (header[i] != static_cast<unsigned char>(kSignature[i])) return 1252;
    const unsigned language = u32(8);
    textAt = u32(16);
    if (language >= 1 && language <= 4) return 1252;
    if (language == 5) return 1250;
    if (language >= 128) return 0;
    return -1;
}

}  // namespace KmrpCodePage
