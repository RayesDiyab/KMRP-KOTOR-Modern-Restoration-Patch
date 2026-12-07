#pragma once
// Display Mode on Advanced Graphics: Fullscreen, Borderless Window or Windowed (issue 95,
// K1DisplayMode.cpp).

// When the module loads, before the game reads swkotor.ini: the mode's keys and window style.
void KmrpDisplayModeStartK1();
// In the mode switch (KmrpModeSwitchK1), before the size is used: Borderless takes the desktop's.
void KmrpDisplayModeSizeK1();
// Each GUI frame: the row on every Advanced Graphics screen.
void KmrpDisplayModeFrameK1(void* guiManager);
// A panel destroyed: its row's controls go with it.
void KmrpDisplayModeDestroyedK1(void* panel);
