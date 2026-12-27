// Aspyr asks SDL for the desktop mode separately from the list of modes. On some
// displays the list omits the desktop itself. The game then cannot find it at
// startup, even when the widescreen patch has chosen the right size.
#include <cstdint>

namespace {
// The first four fields of the port's SDL_DisplayMode, in points.
struct DesktopMode {
    std::uint32_t format;
    int width, height, refresh;
};

// The same unique insertion Aspyr uses for its three extra sizes. The result
// (iterator and inserted flag) is ignored, as at the call immediately before us.
struct InsertResult { void* node; bool inserted; };
using InsertMode = InsertResult (*)(void*, const int*, const int*, const int*,
                                    const std::uint32_t*, const int*, const bool*);

void AddDesktopMode(void* modes, const DesktopMode* desktop, const int* display, InsertMode insert) {
    if (!modes || !desktop || !display || desktop->width <= 0 || desktop->height <= 0) return;
    // Aspyr adds pixel twins in its next pass. Inserting a pixel size here
    // would exceed that pass's desktop bounds on a Retina display.
    const bool hiDpi = false;
    insert(modes, &desktop->width, &desktop->height, &desktop->refresh, &desktop->format, display, &hiDpi);
}
}  // namespace

extern "C" __attribute__((visibility("default")))
void KmrpAddDesktopMode(void* modes, const DesktopMode* desktop, const int* display) {
    AddDesktopMode(modes, desktop, display, reinterpret_cast<InsertMode>(0x10001e8e8));
}
