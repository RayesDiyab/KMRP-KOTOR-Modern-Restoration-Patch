// Reads each dialog.tlk named on the command line as the module does (K1CodePage.h) and
// prints its code page, one a line (testing/regression/Test-CodePage.py).
#include "../../src/controller-native/K1CodePage.h"
#include <cstdio>
#include <vector>

static int Read(const char* path)
{
    FILE* file = nullptr;
    if (fopen_s(&file, path, "rb") || !file) return -1;
    std::vector<unsigned char> data;
    unsigned char chunk[1 << 16];
    for (size_t got; (got = fread(chunk, 1, sizeof chunk, file)) > 0;) data.insert(data.end(), chunk, chunk + got);
    fclose(file);
    unsigned textAt = 0;
    const int settled = KmrpCodePage::FromHeader(data.data(), data.size(), textAt);
    if (settled >= 0) return settled;
    KmrpCodePage::Reader reader;
    // In parts, as the module reads it, the last byte of one part before the next's first.
    for (size_t at = textAt; at < data.size(); at += 4093) {
        const size_t size = data.size() - at < 4093 ? data.size() - at : 4093;
        reader.Feed(data.data() + at, size);
    }
    return reader.Result();
}

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i) std::printf("%d\n", Read(argv[i]));
    return 0;
}
