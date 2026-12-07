#pragma once
// KMRP's module (kmrp.dll) only. The female talk table, dialogF.tlk, for a female player
// (issue 129, K1TalkTableGender.cpp). Hooks in kotor1-native-runtime.hooks.toml.

// CTlkTable::FetchInternal after its fallback to the male table (0x0041E305): EBX the table.
// Puts the female choice back, which the fallback replaced with male.
extern "C" void __cdecl KmrpTalkFallbackDoneK1(void* table);
// The creature stats load, after Gender is read and clamped (0x005AFF3C): ESI the stats, EAX
// the gender. The player's own creature (IsPC) sets the talk table's gender.
extern "C" void __cdecl KmrpTalkGenderStatsK1(void* stats, int gender);
// Character creation, a character picked (0x006DBA14): EDX the picked creature.
extern "C" void __cdecl KmrpTalkGenderPickedK1(void* creature);
// Character creation, the choice cleared (0x006F07DF): male again.
extern "C" void __cdecl KmrpTalkGenderClearedK1();
