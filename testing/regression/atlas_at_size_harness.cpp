// K1AtlasAtSize.h on files: for each group of six arguments (atlas in, TXI in, scale, metric,
// atlas out, TXI out), the atlas and TXI made again as the module makes them, written out,
// and the new square's side (0 where it refused) printed on a line of its own.
// testing/regression/Test-AtlasAtSize.py runs it.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>
#include "../../src/controller-native/K1AtlasAtSize.h"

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
    for (int a = 1; a + 5 < argc; a += 6) {
        std::vector<unsigned char> tga, txi;
        if (!Read(argv[a], tga) || !Read(argv[a + 1], txi)) return 2;
        int side = 0;
        const bool ok = KmrpAtlasAtSize::Build(txi, tga, std::atof(argv[a + 2]), std::atof(argv[a + 3]), side);
        if (!Write(argv[a + 4], tga) || !Write(argv[a + 5], txi)) return 3;
        std::printf("%d\n", ok ? side : 0);
    }
    return 0;
}
