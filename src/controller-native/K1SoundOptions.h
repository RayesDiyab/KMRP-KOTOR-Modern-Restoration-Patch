#pragma once
// Advanced Sound Options: the Reverb and Headphones 3D (HRTF) rows and KMRP's words for EAX
// (K1SoundOptions.cpp).

// From DllMain, before the game reads swkotor.ini: EAX 3 once, where KMRP's EAX is on.
void KmrpSoundOptionsStartK1();
void KmrpSoundOptionsFrameK1(void* guiManager);
void KmrpSoundOptionsDestroyedK1(void* panel);
