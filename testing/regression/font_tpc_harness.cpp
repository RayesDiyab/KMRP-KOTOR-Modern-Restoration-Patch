// K1FontTpc.h on files: for each group of three arguments (atlas .tga in, TXI in, .tpc out),
// the TPC the module makes for a font name Override has as a .tpc, written out, and 1 (made)
// or 0 (refused) printed on a line of its own. testing/regression/Test-FontTpc.py runs it.
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include "../../src/controller-native/K1FontTpc.h"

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
    for (int a = 1; a + 2 < argc; a += 3) {
        std::vector<unsigned char> tga, txi, tpc;
        if (!Read(argv[a], tga) || !Read(argv[a + 1], txi)) return 2;
        const bool ok = KmrpFontTpc::FromTga(tga, txi, tpc);
        if (!Write(argv[a + 2], tpc)) return 3;
        std::printf("%d\n", ok ? 1 : 0);
    }
    return 0;
}
