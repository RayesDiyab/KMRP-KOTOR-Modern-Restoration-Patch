// clang++ -std=c++17 testing/regression/Test-MacDesktopMode.cpp -o /tmp/test-desktop-mode
// Exercise the production handler with a stand-in for Aspyr's unique insertion.
#include "../../macos/patches/kmrp-assets/desktop_mode.cpp"
#include <cassert>
#include <cstdio>
#include <set>
#include <utility>

using Sizes = std::set<std::pair<int, int>>;
static const std::uint32_t format = 0x16161804;
static const int display = 0;

static InsertResult Insert(void* modes, const int* width, const int* height, const int* refresh,
                           const std::uint32_t* pixelFormat, const int* index, const bool* hiDpi) {
    assert(*pixelFormat == format && *refresh == 60 && *index == display && !*hiDpi);
    const bool inserted = static_cast<Sizes*>(modes)->emplace(*width, *height).second;
    return {nullptr, inserted};
}

int main() {
    Sizes modes = {{1280, 720}, {3840, 1080}};
    const DesktopMode wide = {format, 5120, 1440, 60};
    AddDesktopMode(&modes, &wide, &display, Insert);
    assert(modes.size() == 3 && modes.count({5120, 1440}));
    assert(modes.count({1280, 720}) && modes.count({3840, 1080}));

    AddDesktopMode(&modes, &wide, &display, Insert);
    assert(modes.size() == 3);
    const DesktopMode retina = {format, 1512, 982, 60};
    AddDesktopMode(&modes, &retina, &display, Insert);
    assert(modes.size() == 4 && modes.count({1512, 982}) && !modes.count({3024, 1964}));

    const DesktopMode invalid = {format, 0, 1440, 60};
    AddDesktopMode(&modes, &invalid, &display, Insert);
    AddDesktopMode(&modes, nullptr, &display, Insert);
    assert(modes.size() == 4);
    puts("PASS missing desktop mode, existing sizes, duplicate, Retina points and invalid mode");
}
