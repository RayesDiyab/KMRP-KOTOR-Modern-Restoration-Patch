#pragma once

// A layout-independent dimension guard. The driver's mode enumeration and
// SetVideoMode still decide whether a fullscreen mode can actually be used.
inline bool KmrpRuntimeDimensions(int width, int height)
{
    // CSWGuiManager stores signed 16-bit viewport dimensions. Reject dimensions
    // which would wrap there; retain the game's 640x480 minimum usable canvas.
    return width >= 640 && height >= 480 && width <= 32767 && height <= 32767;
}

// One row per resolution and refresh rate in the Screen Resolution dialog.
void KmrpInstallModeListFilter();
// K1OffscreenFrame.cpp: the frame drawn offscreen, shown when finished.
void KmrpInstallOffscreenFrame();
// K1Miles3D.cpp: the game's 3D sound calls written down ([Sound] miles-trace=1) and given
// EAX on OpenAL Soft ([Sound] openal-eax=1); nothing without either.
void KmrpInstallMilesTrace();
// Where the display has no mode of swkotor.ini's size, the game starts at the
// display's own size, not at 800x600.
void KmrpSettleSavedDisplayMode();
void KmrpStartAtDisplaySize();


// Stack arguments arrive as the address of their slot (KPM's "esp+N").
extern "C" int __cdecl KmrpAllowRuntimeResolutionK1(const int* width, const int* height);
extern "C" void __cdecl KmrpResolutionRequestedK1(void* manager, const int* width, const int* height);
extern "C" void __cdecl KmrpResolutionObservedK1(void* manager);
// WM_ACTIVATEAPP back in full screen: 1 keeps the window and context, 0 rebuilds them.
extern "C" int __cdecl KmrpFullscreenReturnK1(void* const* window);
