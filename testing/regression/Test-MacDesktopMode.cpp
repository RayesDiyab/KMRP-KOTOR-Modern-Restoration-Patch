// Test-MacDesktopMode.py checks the detour and runs this without the game.
// Replace only the call into Aspyr. Its set owns deduplication and Retina scaling follows later.
#include "../../macos/patches/kmrp-assets/desktop_mode.cpp"
#include <cassert>
#include <cstdio>

namespace {
struct Calls {
    int count = 0;
    DesktopMode mode{};
    int display = -1;
    bool hiDpi = true;
};

InsertResult Record(void* modes, const int* width, const int* height, const int* refresh,
                    const std::uint32_t* format, const int* display, const bool* hiDpi) {
    auto& calls = *static_cast<Calls*>(modes);
    ++calls.count;
    calls.mode = {*format, *width, *height, *refresh};
    calls.display = *display;
    calls.hiDpi = *hiDpi;
    return {nullptr, true};
}

void CheckForwarding(DesktopMode desktop, int display) {
    Calls calls;
    KmrpAddDesktopMode(&calls, &desktop, &display);
    assert(calls.count == 1);
    assert(calls.mode.width == desktop.width && calls.mode.height == desktop.height);
    assert(calls.mode.format == desktop.format && calls.mode.refresh == desktop.refresh);
    assert(calls.display == display && !calls.hiDpi);
}
}  // namespace

int main() {
    assert(reinterpret_cast<std::uintptr_t>(insertMode) == 0x10001e8e8);
    insertMode = Record;
    const DesktopMode wide = {0x16161804, 5120, 1440, 60};
    CheckForwarding(wide, 0);
    CheckForwarding({0x16362004, 1512, 982, 120}, 2);

    Calls calls;
    const int display = 0;
    const DesktopMode zeroWidth = {wide.format, 0, 1440, 60};
    const DesktopMode negativeHeight = {wide.format, 5120, -1, 60};
    KmrpAddDesktopMode(nullptr, &wide, &display);
    KmrpAddDesktopMode(&calls, nullptr, &display);
    KmrpAddDesktopMode(&calls, &wide, nullptr);
    KmrpAddDesktopMode(&calls, &zeroWidth, &display);
    KmrpAddDesktopMode(&calls, &negativeHeight, &display);
    assert(calls.count == 0);
    puts("PASS desktop mode forwarding and invalid inputs");
}
