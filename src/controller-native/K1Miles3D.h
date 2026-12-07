#pragma once
// The game's 3D sound through OpenAL Soft (K1Miles3D.cpp), as KMRP Reverb and the
// Advanced Sound Options Reverb and Headphones 3D rows use it.

// True when EAX is wanted (configs\kmrp.ini [Sound] openal-eax) and OpenAL Soft loaded with it.
bool KmrpMilesEaxReadyK1();
// Sends the current room's reverb again, so a new KMRP Reverb value is heard at once (faded to
// over half a second while KMRP Reverb is chosen).
void KmrpMilesResendRoomK1();
// Once a frame (KmrpRoomReverbFrameK1): moves the fade to a new room's reverb along.
void KmrpMilesRoomFadeK1();

// Headphones 3D (HRTF, K1HrtfPolicy.h; docs/eax-openal-soft.md section 11).
// KMRP's EAX can be in use: wanted (configs\kmrp.ini) and not failed to open this session.
bool KmrpMilesEaxUsableK1();
// The player's saved choice: kmrp_hrtf::kAuto, kOn or kOff (swkotor.ini, Auto when unset).
int KmrpMilesHrtfSavedK1();
// What the output can do, a kmrp_hrtf::Capability: KMRP's open device's, or the default
// output's as KmrpMilesHrtfProbeK1 found it while that device is not open.
int KmrpMilesHrtfCapabilityK1();
// While KMRP's device is not open (EAX turned on in Advanced Sound): the default output probed,
// silently, at most every five seconds.
void KmrpMilesHrtfProbeK1();
// Moves on each change of capability or of the state read back.
long KmrpMilesHrtfVersionK1();
// Saves MODE and applies the mode it gives on this output at once, reading back what OpenAL
// Soft did.
void KmrpMilesHrtfChooseK1(int mode);
// "Right now: ..." for the row's description, from the state read back last.
void KmrpMilesHrtfSentenceK1(char* out, unsigned size);
