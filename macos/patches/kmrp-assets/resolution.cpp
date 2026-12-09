/*
  KMRP for macOS: the resolution changed in the game.

  The game's own mode switch (0x10026ef34; Windows 0x005F1830) is what Options, Graphics, Screen
  Resolution calls (CSWGuiOptionsResolution::OnResolutionChosen, 0x1002cd6f8) and what start-up
  calls for the first mode. It reads the mode from Aspyr's list, stores its size in the engine's
  globals (0x1005d3b8c, 0x1005d3b90), re-initialises the renderer (Global::ReInitAurora,
  0x1004ac827), then resizes the GUI manager (0x10049ffdc) and loads the main menu and the
  options screen again from their layout files.

  Until 2026-10-04 a change made there did nothing on the Mac but write the size to swkotor.ini:
  the widescreen patch lays everything out for one target size, fixed when the game starts.
  Now the size the game switches to becomes that target, and everything of KMRP's that depends
  on the size follows, before the renderer is re-initialised and the panels are loaded again, as
  Windows' KmrpModeSwitchK1 does at the same point of its engine
  (src/controller-native/K1RuntimeResolution.cpp):

      the widescreen patch's target   g_targetWidth, g_targetHeight
      kmrp-layout's sizes and stubs   ApplyLayoutForSize
      the menu set                    assets::Register, the new size's set searched first

  The hook is the routine's call to ReInitAurora (0x10026f0ec), a relative call the handler makes
  itself. Its arguments are the size, the depth, whether windowed, and 1.
*/
#include "assets.h"
#include "fonts.h"

#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../kmrp-layout/options.h"
#include "widescreen.h"

namespace kmrp {
void ApplyLayoutForSize(int width, int height);   // kmrp-layout/kmrp_layout.cpp
bool DisplayHasMode(int width, int height);       // layouts_ini.cpp
}

namespace {
void** const kResourceManager = reinterpret_cast<void**>(0x100677cc8);
const auto ReInitAurora = reinterpret_cast<int (*)(int, int, int, int, int)>(0x1004ac827);

// Every font's TXI read again, after the new size's files are registered.
//
// Re-initialising the renderer loads each texture's image again from the current files, but a
// texture's TXI is parsed once, when the texture is created, and a font's glyph metrics and atlas
// coordinates are that parsed TXI (the object at texture+0x48, which the widescreen patch names
// CAurFontInfo). So after a switch the new size's atlas was drawn with the old size's
// coordinates: every label garbled (measured 2026-10-04, 1512x982 to 1024x768, as on Windows,
// whose ReloadFontMetrics this is).
//
// 0x1001f866a is the engine's own TXI load (texture, name), which fonts::ReloadInfo calls (handoff
// item 159, crash audit C-07, Windows' K1RuntimeResolution.cpp the same since 2026-12-06): on a
// texture that already has the object it parsed into it in place, as this did until then, and
// freed it when the TXI gave no glyph coordinates, so the next text drawn read freed glyph
// arrays; ReloadInfo gives the load a fresh object and swaps it in only when it read glyphs. Only
// fonts keep the object at all. The name it is given when a texture is created is the text at
// +0xbc (0x1001f9d67). The engine's textures are the array at 0x100635b58, 0x100635b60 of them,
// which the lookup by name walks (0x1001f9700); 0x100635b88 is the queue of textures just created.
//
// The texture's TXI-loaded flag is cleared first (fonts::ForgetTxi), so the load always looks the
// new size's .txi up (handoff item 164): this runs before the renderer is started again, so no
// picture has been loaded for the new size yet to clear it, and KMRP's own reload after a change
// of Text Size (fonts::Reload without pictures) loads the TXI with no picture after it and leaves
// the flag set. With it set the load only parses the TXI it kept, without its corners, and
// ReloadInfo then only rescales: the new size's atlas, whose cells stand elsewhere at every size
// since item 187, would be drawn with the old size's corners.
void ReloadFontMetrics() {
    void** const textures = *reinterpret_cast<void***>(0x100635b58);
    const int count = *reinterpret_cast<const int*>(0x100635b60);
    if (!textures || count <= 0 || count > 0x100000) return;
    int reloaded = 0, kept = 0;
    for (int i = 0; i < count; i++) {
        void* const texture = textures[i];
        if (!texture || !*reinterpret_cast<void**>(static_cast<char*>(texture) + 0x48)) continue;
        kmrp::fonts::ForgetTxi(texture);
        ++(kmrp::fonts::ReloadInfo(texture) ? reloaded : kept);
    }
    fprintf(stderr, "[KMRP] font metrics read again for %d of %d textures\n", reloaded, count);
    if (kept) fprintf(stderr, "[KMRP] font metrics kept as they were for %d of %d textures (no glyphs read)\n", kept, count);
}

// Fullscreen, Aspyr draws into a surface of the mode's size and lets the window server scale it
// onto the display (kCGLCPSurfaceBackingSize, enabled with kCGLCESurfaceBackingSize). It sizes
// that surface when the game starts and not again: after a switch the new mode was drawn into
// the corner of the old surface (measured 2026-10-04, 1512x982 to 1024x768: viewport 1024x768,
// surface still 1512x982). So the surface follows here, on the game's own thread, whose context
// is the one it draws with. Left alone when the game has no such surface (windowed).
void SizeSurface(int width, int height) {
    CGLContextObj context = CGLGetCurrentContext();
    if (!context) return;
    GLint enabled = 0;
    CGLIsEnabled(context, kCGLCESurfaceBackingSize, &enabled);
    if (!enabled) return;
    GLint size[2] = {0, 0};
    CGLGetParameter(context, kCGLCPSurfaceBackingSize, size);
    if (size[0] == width && size[1] == height) return;
    size[0] = width;
    size[1] = height;
    const CGLError error = CGLSetParameter(context, kCGLCPSurfaceBackingSize, size);
    if (error) fprintf(stderr, "[KMRP] the %dx%d surface was refused (%d)\n", width, height, static_cast<int>(error));
    else fprintf(stderr, "[KMRP] surface sized %dx%d\n", width, height);
}

// The rectangle the pointer is held in, in game pixels: the port's ClipCursor (0x10003e17d, which
// sets it through 0x1000265d7 or 0x100028e72 on the main thread) keeps it at 0x100678280 (left,
// top) and 0x100678288 (width, height), and every mouse position is clamped to it once it is in
// game pixels (0x100028581, from 0x10002684b). It is set to the game's size when the window is
// set up (0x100024c24) and was not after a change of resolution in the Mac App Store's game:
// started at 1512x982 and changed to 3024x1964, the pointer reached only the top-left quarter
// and nothing outside it could be clicked; from a larger size to a smaller one the rectangle was
// only too large, which nothing notices (the maintainer, 2026-12-08). Aspyr's window object had
// its new ratio already there (2.000 before and after). A rectangle that covers the old screen
// from its corner is the whole screen, so it is given the new size; one placed anywhere else is
// a clip of the game's own and is left. Written here on the game's thread as two 8-byte stores,
// as 0x100028e72 does on the main one; positions read meanwhile are clamped to one or the other.
void RefreshMouseClip(int width, int height) {
    int* const clip = reinterpret_cast<int*>(0x100678280UL);
    const int left = clip[0], top = clip[1], clipWidth = clip[2], clipHeight = clip[3];
    if (left != 0 || top != 0 || clipWidth <= 0 || clipHeight <= 0) {
        fprintf(stderr, "[KMRP] mouse clip %d,%d %dx%d left as it is at %dx%d\n", left, top, clipWidth, clipHeight,
                width, height);
        return;
    }
    if (clipWidth == width && clipHeight == height) return;
    const long long size = (static_cast<long long>(static_cast<unsigned>(height)) << 32) | static_cast<unsigned>(width);
    *reinterpret_cast<volatile long long*>(clip + 2) = size;
    fprintf(stderr, "[KMRP] mouse clip %dx%d -> %dx%d\n", clipWidth, clipHeight, width, height);
}

// The mouse after a switch. Aspyr's window object keeps the game's size (+0x18, +0x1c) and, as
// two doubles (+0x8, +0x10), how many game pixels a point of the window is; every mouse position
// SDL reports in window points is multiplied by them (0x100025802). They are worked out when the
// window is set up (0x10002537c, from 0x100024c24) and were not after a change of resolution in
// the game: started at 1512x982 and changed to 3840x2160 on a 4K television, the pointer reached
// 1512x982 of the screen and nothing below or right of that could be pointed at (the
// maintainer, 2026-10-08: "it went to almost the middle of the screen"; the same on the
// built-in display at 3024x1964, where it reached half). The window is found as the port's
// own display-settings routine finds it (0x10003ecf6), given the new size and asked for its
// ratio again.
void RefreshMouseScale(int width, int height) {
    const auto currentWindow = reinterpret_cast<void* (*)()>(0x1000c0240UL);
    const auto windowData = reinterpret_cast<void* (*)(void*, const char*)>(0x1000be310UL);
    const auto mainWindow = reinterpret_cast<void* (*)()>(0x100028518UL);
    const auto computeScale = reinterpret_cast<void (*)(void*)>(0x10002537cUL);
    void* sdl = currentWindow();
    char* window = sdl ? static_cast<char*>(windowData(sdl, "H")) : nullptr;
    if (!window) window = static_cast<char*>(mainWindow());
    if (!window || !*reinterpret_cast<void**>(window)) return;
    int& gameWidth = *reinterpret_cast<int*>(window + 0x18);
    int& gameHeight = *reinterpret_cast<int*>(window + 0x1c);
    const double beforeX = *reinterpret_cast<double*>(window + 0x8), beforeY = *reinterpret_cast<double*>(window + 0x10);
    const int wasWidth = gameWidth, wasHeight = gameHeight;
    gameWidth = width;
    gameHeight = height;
    computeScale(window);
    fprintf(stderr, "[KMRP] mouse scale %dx%d %.3f,%.3f -> %dx%d %.3f,%.3f\n", wasWidth, wasHeight, beforeX, beforeY,
            width, height, *reinterpret_cast<double*>(window + 0x8), *reinterpret_cast<double*>(window + 0x10));
    RefreshMouseClip(width, height);
}

// Anti-aliasing off while the game draws 3840x2160 pixels or more.
//
// The installer has written `Anti Aliasing=0` on a display of that size since 2026-10-09 (the
// main menu at 4K and 60 Hz: 59 frames a second at 2x, a frame in twenty late, which V-Sync shows
// as a stutter; 82 with it off). That is the display at the time of install. A size chosen later
// in the game, another display, a setting put back in the options screen, and a game whose
// swkotor.ini the installer cannot write were not covered, so since 2026-10-12 the rule is also
// kept here, by the size the renderer is about to be started with.
//
// The engine holds the setting twice: the player's, a byte of CClientOptions (+0x38, which the
// options screen shows and 0x1002abdee writes to swkotor.ini), and the renderer's sample count
// (0x1006338e4, set from it by CClientOptions::SetAntiAlias, 0x1002afb9e, through 0x1001bb7fb,
// and read when the window's context is made). Only the second is changed: the player's choice
// stays in the options screen and in swkotor.ini, and is what a smaller size is started with
// again. configs/kmrp.ini, keep-anti-aliasing=1 (the installer's --keep-anti-aliasing) leaves
// the game alone.
const auto SetRendererAntiAlias = reinterpret_cast<int (*)(int)>(0x1001bb7fb);
const long kAntiAliasOffPixels = 3840L * 2160L;

long AntiAliasOffPixels() {   // KMRP_AA_OFF_PIXELS: another count, to see the rule on a smaller display
    static const long pixels = [] {
        const char* text = getenv("KMRP_AA_OFF_PIXELS");
        const long given = text ? atol(text) : 0;
        return given > 0 ? given : kAntiAliasOffPixels;
    }();
    return pixels;
}

void* ClientOptions() {   // CClientExoApp::GetClientOptions (0x10028bdd6) of the app manager's client
    void* manager = *reinterpret_cast<void**>(0x100677cf0);
    void* app = manager ? *reinterpret_cast<void**>(static_cast<char*>(manager) + 8) : nullptr;
    void* internal = app ? *reinterpret_cast<void**>(static_cast<char*>(app) + 8) : nullptr;
    return internal ? *reinterpret_cast<void**>(static_cast<char*>(internal) + 8) : nullptr;
}

bool g_antiAliasOff = false;   // the rule holds the renderer's count at 0

// After the renderer has started: what the context it made has, where the rule acted.
void LogSamples() {
    if (!g_antiAliasOff && !kmrp::DebugLogs()) return;
    GLint buffers = -1, samples = -1;
    if (CGLGetCurrentContext()) {
        glGetIntegerv(GL_SAMPLE_BUFFERS, &buffers);
        glGetIntegerv(GL_SAMPLES, &samples);
    }
    fprintf(stderr, "[KMRP] the renderer's surface: %d sample buffers, %d samples\n", buffers, samples);
}

void ApplyAntiAliasRule(int width, int height) {
    static const bool keep = kmrp::PatchOption("keep-anti-aliasing", 0) != 0;
    bool& turnedOff = g_antiAliasOff;
    void* options = ClientOptions();
    if (keep || !options) return;
    const int chosen = *reinterpret_cast<unsigned char*>(static_cast<char*>(options) + 0x38);
    const bool off = static_cast<long>(width) * height >= AntiAliasOffPixels();
    if (off && chosen != 0) {
        if (!turnedOff) fprintf(stderr, "[KMRP] anti-aliasing off at %dx%d (the game's setting is %dx)\n", width, height, chosen);
        SetRendererAntiAlias(0);
        turnedOff = true;
    } else if (!off && turnedOff) {
        fprintf(stderr, "[KMRP] anti-aliasing back at the game's %dx at %dx%d\n", chosen, width, height);
        SetRendererAntiAlias(chosen);
        turnedOff = false;
    }
}

}  // namespace

namespace kmrp {
// Once a GUI frame (layout.cpp), with the manager's viewport: the surface is kept at the size the
// game draws at. The switch sizes it too, but start-up's own switch comes before the game has
// its surface: a game started at the display's pixel size (3024x1964) then drew into a surface
// of the point size and showed a quarter of itself (measured 2026-10-04).
//
// And the mouse, when the window was given another size from outside the game: for the Mac App
// Store's game KMRP's loader makes the window cover the display (appstore/fullscreen.m), after
// Aspyr's window object worked out its ratio for the window with a title bar (1.066 down at
// 1512x982: the pointer over Options lit Quit, measured 2026-10-12). The loader says so through
// KMRP_WindowChanged, and the ratio is asked for again here, on the game's thread.
std::atomic<bool> g_windowChanged{false};
void KeepSurface(int width, int height) {
    SizeSurface(width, height);
    if (g_windowChanged.exchange(false)) RefreshMouseScale(width, height);
}
}  // namespace kmrp

extern "C" __attribute__((visibility("default"))) void KMRP_WindowChanged() { kmrp::g_windowChanged = true; }

extern "C" __attribute__((visibility("default")))
int KmrpModeSwitch(int width, int height, int depth, int windowed, int flag) {
    int targetWidth = 0, targetHeight = 0;
    kmrp::widescreen::Target(&targetWidth, &targetHeight);
    // A size KMRP has no menus for is the game's own business, as it was.
    if (kmrp::assets::Covers(width, height)) {
        const bool changed = width != targetWidth || height != targetHeight;
        if (changed) {
            fprintf(stderr, "[KMRP] resolution %dx%d -> %dx%d\n", targetWidth, targetHeight, width, height);
            kmrp::widescreen::SetTarget(width, height);
        }
        // kmrp-layout's sizes and stubs for the size. With the widescreen patch a patch of its
        // own these are that patch's, written by its .gui mode, and this writes nothing (with
        // debug logs on it records how the two compare; start-up's switch gives it the chance
        // once that patch has written its mode). The same size a second time costs nothing.
        kmrp::ApplyLayoutForSize(width, height);
        // Only once the game has registered its own folders (KmrpAddOverrideDirectory): the first
        // switch of a run can come before.
        if (changed && kmrp::assets::Registered() && kmrp::assets::Register(*kResourceManager, width, height)) {
            ReloadFontMetrics();
        }
    }
    ApplyAntiAliasRule(width, height);
    ReInitAurora(width, height, depth, windowed, flag);
    LogSamples();
    SizeSurface(width, height);
    RefreshMouseScale(width, height);
    return 1;
}

// Start-up's own start of the renderer (0x10026cf81 in the client's start-up, 0x10026c3f0), which
// follows its reading of `Anti Aliasing` from swkotor.ini into the options (0x10026ceb3) and is
// not the mode switch's call: the same rule for the size the game starts at.
extern "C" __attribute__((visibility("default")))
int KmrpStartRenderer(int width, int height, int depth, int windowed, int flag) {
    ApplyAntiAliasRule(width, height);
    ReInitAurora(width, height, depth, windowed, flag);
    LogSamples();
    return 1;
}

// The game's whitelist of sizes for its Screen Resolution list (0x10026f1ee; Windows
// IsValidResolution, KmrpAllowRuntimeResolutionK1): 800x600, 1024x768, 1280x960, 1280x1024 and
// 1600x1200, asked for every mode of Aspyr's display-mode list. A size KMRP has menus for is
// accepted here instead when the display reports it, so the list is what the connected display
// supports, as on Windows since 2026-10-07 (DisplayReports there). Until 2026-10-04 kmrp-layout
// wrote the one configured size into the first pair of that whitelist.
//
// Aspyr's list has three sizes of its own besides the display's modes (1280x720, 1024x768 and
// 1344x756, added at 0x10001deca) and a twin of every mode at the display's pixels. Until
// 2026-10-08 any size KMRP has menus for was accepted, so 1280x720 and 1344x756 were listed on
// a display that reports neither; and for one day before that a checklist in KMRP Installer
// (kmrp-resolutions.txt) could hide sizes and add others, which Windows had and removed.
//
// A size accepted leaves through the routine's own epilogue with 1 (the consumed exit); for any
// other the stolen bytes, its prologue and first comparison, run again and the game's own five
// decide, which this hook cannot refuse: of those, one in Aspyr's list (1024x768) stays listed.
// rsi is the width, rdx the height.
extern "C" __attribute__((visibility("default"))) int KmrpResolutionKnown(void*, int width, int height) {
    if (!kmrp::assets::Covers(width, height)) return 0;
    // Asked for every mode each time the list is made; the display's answer is kept per size.
    static std::map<std::pair<int, int>, bool> reported;
    const auto key = std::make_pair(width, height);
    auto found = reported.find(key);
    if (found == reported.end()) found = reported.emplace(key, kmrp::DisplayHasMode(width, height)).first;
    return found->second ? 1 : 0;
}

#ifdef KMRP_BUNDLED_WIDESCREEN
// Only with the widescreen patch built into this module, in a version whose own function gives
// the ratio only for a start above the point size. A widescreen patch of its own (required, not
// built in) gives it always since its 2026-10-04 adjustment, and keeps the hook.
//
// The widescreen patch's display sizes (mac_widescreen.cpp, InitTargetResolution).
extern int g_displayPointWidth, g_displayPointHeight, g_displayPixelWidth, g_displayPixelHeight;
void InitTargetResolution();

// The display's pixel/point ratio, for Aspyr's mode list (0x10001de6c): with it the list gets a
// twin of every mode at the display's pixels, so a Retina display's native size is a mode. The
// widescreen patch's own function of this name (K9, kmrp_engine_fixes.cpp) gives the ratio only
// when the game starts at a size above the display's points, since the list is built once and
// nothing could switch to a twin afterwards. Now the player can, in the game, so the twins are
// always listed. The patch's function is compiled under another name (make_kmrp_patch.py,
// -DKMRP_DisplayModeScale=...), and this one takes the hook.
extern "C" __attribute__((visibility("default"))) uint64_t KMRP_DisplayModeScale() {
    InitTargetResolution();
    double scale = 1.0;
    if (g_displayPointWidth > 0 && g_displayPixelWidth > g_displayPointWidth)
        scale = static_cast<double>(g_displayPixelWidth) / g_displayPointWidth;
    uint64_t bits;
    memcpy(&bits, &scale, sizeof bits);
    return bits;
}
#endif  // KMRP_BUNDLED_WIDESCREEN
