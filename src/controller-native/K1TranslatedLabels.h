#pragma once
// KMRP's module (kmrp.dll) only. Labels the game writes in English from the executable, shown
// in a translation's own words from its talk table (issue 129, K1TranslatedLabels.cpp). Hooks in
// kotor1-native-runtime.hooks.toml.

// 0x006F83AF, the Abilities step's "Points Remaining": `text` the label's CExoString ([esp+0x1C]).
extern "C" void __cdecl KmrpAbilityPointsLabelK1(void* text);
