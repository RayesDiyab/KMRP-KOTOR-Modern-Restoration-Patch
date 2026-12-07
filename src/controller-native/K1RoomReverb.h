#pragma once
// KMRP Reverb (K1RoomReverb.cpp): each room's reverb worked out from the room itself.

// The room the game picks the sound environment from (the hook at 0x005EE8C9).
extern "C" void __cdecl KmrpReverbRoomK1(void* room);
// The ambience's volume as the game sets it on a room (the hook at 0x005EE8D8, which skips the
// game's own call): the room's, or with KMRP Reverb on, blended with the rooms across the
// doorways near the player. Always 1.
extern "C" int __cdecl KmrpAmbientScaleK1(void* room, void** position);
// Once a GUI frame: the room taken from the map or measured, its creatures counted once a
// second, its placeables once a room; the reverb sent again on a change.
void KmrpRoomReverbFrameK1();
// Called by K1Miles3D.cpp as it sends the game's room row ROW (0x70 bytes, EAX 3's reverb
// properties): the row changed for the room, when KMRP Reverb is on and has the room, and
// mixed with the rooms across the doorways near the player.
void KmrpRoomReverbAdjustK1(int row, unsigned char* properties);
// EAX 3's integer fields of a row (the environment, the levels, the flags); the rest are floats.
bool KmrpEaxWholeFieldK1(unsigned offset);
// The choice on Advanced Sound Options, kept in swkotor.ini ([KMRP Sound] Reverb, 1 KMRP Reverb).
bool KmrpRoomReverbChosenK1();
void KmrpRoomReverbChooseK1(bool kmrp);
// Moves on each change of the choice (the row, F8): an open Advanced Sound shows it again.
long KmrpRoomReverbChoiceVersionK1();
