// KMRP for macOS: room reverb and Headphones 3D through Apple's OpenAL (reverb.cpp), and the
// choices the Advanced Sound Options page shows (sound_options.cpp). Windows' K1RoomReverb.h,
// K1Miles3D.h and K1HrtfPolicy.h, as far as the page needs them.
#pragma once

namespace kmrp {
namespace reverb {

// Once a GUI frame (layout.cpp's Frame): the reverb and Headphones 3D brought up to date.
void Frame(void* manager);

// EAX: On or Off (swkotor.ini [Sound Options] EAX, 0 or 3 as Windows writes it). False also when
// Apple's OpenAL has no room reverb (Available).
bool EaxOn();
void SetEax(bool on);
bool Available();

// Environmental Reverb: KMRP (true) or Standard ([KMRP Sound] Reverb, 1 or 0).
bool KmrpChosen();
void ChooseKmrp(bool kmrp);

// Headphones 3D ([KMRP Sound] Headphones3D, Auto, On or Off), Windows' modes (K1HrtfPolicy.h).
enum Mode { kAuto = 0, kOn = 1, kOff = 2 };
int HrtfSaved();
void ChooseHrtf(int mode);
// Whether Headphones 3D is in force now (EAX on, and On, or Auto with headphones).
bool HrtfInForce();
// Whether macOS reports headphones on the output now (Auto's test).
bool Headphones();

}  // namespace reverb
}  // namespace kmrp
