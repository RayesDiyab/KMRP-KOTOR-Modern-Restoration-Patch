// K1AtlasCompact.h on files: for each group of four arguments (atlas in, TXI in, atlas out,
// TXI out), the atlas and TXI packed as the module packs them, written out, and the packed
// square's side (the old side where nothing changed) printed on a line of its own. testing/regression/Test-AtlasCompact.py runs it.
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include "../../src/controller-native/K1AtlasCompact.h"

static bool Read(const char* path, std::vector<unsigned char>& data)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    data.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return true;
}

static bool Write(const char* path, const std::vector<unsigned char>& data)
{
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    return static_cast<bool>(out);
}

int main(int argc, char** argv)
{
    for (int a = 1; a + 3 < argc; a += 4) {
        std::vector<unsigned char> tga, txi;
        if (!Read(argv[a], tga) || !Read(argv[a + 1], txi)) return 2;
        int packed = 0;
        const bool ok = KmrpAtlasCompact::Compact(txi, tga, packed);
        if (!Write(argv[a + 2], tga) || !Write(argv[a + 3], txi)) return 3;
        std::printf("%d\n", ok ? packed : 0);
    }
    return 0;
}
