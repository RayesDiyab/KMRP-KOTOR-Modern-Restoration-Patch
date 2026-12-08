// KMRP's module (kmrp.dll) only. Labels the game writes in English from the executable, shown
// in a translation's own words from its talk table (issue 129).
//
// The Abilities step of character creation and level-up (abchrgen.gui; the panel's constructor
// at 0x006F6FA0) titles its points label with "Points Remaining", a string of the executable
// (0x00759CD4, pushed once, at 0x006F83A1), in every translation. Allard's Russian translation
// edited those 16 bytes of its own swkotor.exe; the Polish one left them English. The talk table
// has the same phrase, StrRef 210 ("Remaining Points" in English, "Pozostałe punkty" in Polish,
// "Осталось очков" in Allard's Russian, read from their dialog.tlk files), so with a translated
// table the label takes that line. With the English table it keeps the executable's words, as
// the game always had them. docs/translated-executables.md has the measurements.
#include "K1TranslatedLabels.h"

#include "K1EngineAddresses.h"
#include "K1EngineMemory.h"
#include "K1RuntimeEngine.h"
#include "KmrpOptions.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr int kRemainingPointsStrRef = 210;
constexpr const char* kEnglishRemainingPoints = "Remaining Points";

struct ExoString { char* text = nullptr; unsigned length = 0; };   // CExoString; length is the buffer's size

}  // namespace

extern "C" void __cdecl KmrpAbilityPointsLabelK1(void* text)
{
    if (!IsReadableK1(text, sizeof(ExoString))) return;
    void* const app = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    void* const client = IsReadableK1(app, 8) ? At<void*>(app, 4) : nullptr;
    if (!IsReadableK1(client, 4)) return;
    ExoString line;
    reinterpret_cast<void*(__thiscall*)(void*, ExoString*, int)>(K1_GET_GUI_STRING)(client, &line, kRemainingPointsStrRef);
    // An empty line, or the English one: the executable's words stay.
    const bool translated = line.text && line.text[0] && std::strcmp(line.text, kEnglishRemainingPoints) != 0;
    if (translated)
        reinterpret_cast<void*(__thiscall*)(void*, const ExoString*)>(K1_EXOSTRING_ASSIGN)(text, &line);
    if (KmrpDebugLogs()) {
        char message[128];
        std::snprintf(message, sizeof message, "ability points label: %s", translated ? "the talk table's line 210" : "the game's own");
        KmrpRuntimeLog(message);
    }
    reinterpret_cast<void(__thiscall*)(ExoString*)>(K1_EXOSTRING_DTOR)(&line);
}
