// KMRP's module (kmrp.dll) only. The female talk table for a female player (issue 129).
//
// A translation that has a second talk table, dialogF.tlk, for the lines that change with the
// player's sex (Polish, and the Russian of Allard's team), shipped its own swkotor.exe: the
// European build 514081 of 2004-03-05, which KMRP and KOTOR Patch Manager cannot patch. Our
// build 514077 (CD 1.03, GOG, Steam) already opens dialogF.tlk beside dialog.tlk and can read
// either (CTlkTable::AddFile opens the name with "F" added; FetchInternal reads the female
// table when the table's gender byte, +0x3C, is 1, and the male one when the female lacks the
// line). What it lacks is the European build's one rule: the table's gender is the player's,
// set when the player's creature is loaded or picked, and kept. 514077 instead sets it on each
// fetch, almost always to male. The comparison, function by function, is in
// docs/translated-executables.md. The European build's rule, rebuilt here:
//
//   - Four instructions that set the gender on each fetch are removed (simple hooks):
//       0x0041E566  CTlkTable::Fetch            mov [esi+3C], al   (the caller's gender)
//       0x0041E944  CTlkTable::GetSimpleString  mov [esi+3C], 0
//       0x005EE3BE  CSWTlkTable::Fetch          mov [esi+3C], al   (the object's gender)
//       0x0062E197  the same, inline elsewhere  mov [esi+3C], al
//   - FetchInternal's fallback to the male table sets the gender to male to read it
//     (0x0041E2FC) and left it there. The European build puts female back after the read; so
//     does KmrpTalkFallbackDoneK1. That is also what keeps a mod's new lines, added to
//     dialog.tlk alone, readable with a female player.
//   - The gender is set from the player's creature as its stats load (IsPC), from the character
//     picked at character creation, and back to male when that choice is cleared: the three
//     places the European build sets it. Its save field TLKTABLEGENDER, read before the player's
//     creature loads, has no counterpart here; the creature's stats load early in a save's load.
//   - A gender change empties the client's GUI string cache (CClientExoAppInternal +0x358, its
//     count +0x35C), as the European build does: GetGUIString keeps every string it fetched.
//
// Without a dialogF.tlk, AddFile puts dialog.tlk in the female slot too, so English games read
// the same lines either way.
#include "K1TalkTableGender.h"

#include "K1EngineAddresses.h"
#include "K1EngineMemory.h"
#include "K1RuntimeEngine.h"
#include "KmrpOptions.h"

#include <cstdint>
#include <cstdio>

namespace {

constexpr std::uintptr_t K1_SW_TLK_TABLE = 0x007A3A0C;   // CSWTlkTable*, the client's talk table (g_pTlkTable at 0x007A3A08 is the same object)
constexpr std::size_t TLK_GENDER = 0x3C;                 // CTlkTable::m_nCurGender: 0 male, 1 female
constexpr std::size_t GUI_STRING_COUNT = 0x35C;          // CClientExoAppInternal: the GUI string cache's count
constexpr std::size_t STATS_GENDER_IS_PC = 0x6C;         // CSWSCreatureStats::m_bIsPC, read before Gender
constexpr std::size_t CREATURE_STATS = 0x2F8;            // CSWCCreature: its stats
constexpr std::size_t CLIENT_STATS_GENDER = 0x31;        // those stats: the gender

void SetTalkGender(int gender, const char* why)
{
    void* const table = *reinterpret_cast<void**>(K1_SW_TLK_TABLE);
    if (!IsReadableK1(table, TLK_GENDER + 1)) return;
    const std::uint8_t value = gender == 1 ? 1 : 0;
    std::uint8_t& current = At<std::uint8_t>(table, TLK_GENDER);
    if (current == value) return;
    current = value;
    // Empty the GUI string cache, so strings fetched for the other gender are fetched again.
    // Setting its count to 0 is enough: the cache's insert copies into slots its array has
    // already built (0x005F7D00, CExoString::operator=), and the array keeps its storage.
    void* const root = *reinterpret_cast<void**>(K1_CLIENT_EXO_APP_ROOT);
    if (IsReadableK1(root, 8)) {
        void* const app = At<void*>(root, 4);
        if (IsReadableK1(app, 8)) {
            void* const internal = At<void*>(app, 4);
            if (IsReadableK1(internal, GUI_STRING_COUNT + 4)) At<int>(internal, GUI_STRING_COUNT) = 0;
        }
    }
    if (KmrpDebugLogs()) {
        char line[96];
        std::snprintf(line, sizeof line, "talk table: %s lines (%s)", value ? "female" : "male", why);
        KmrpRuntimeLog(line);
    }
}

}  // namespace

extern "C" void __cdecl KmrpTalkFallbackDoneK1(void* table)
{
    // Only reached when the gender was female (0x0041E2DA); EBX is the table that read.
    if (IsReadableK1(table, TLK_GENDER + 1)) At<std::uint8_t>(table, TLK_GENDER) = 1;
}

extern "C" void __cdecl KmrpTalkGenderStatsK1(void* stats, int gender)
{
    if (!IsReadableK1(stats, STATS_GENDER_IS_PC + 4)) return;
    if (At<int>(stats, STATS_GENDER_IS_PC) == 0) return;
    SetTalkGender(gender & 0xFF, "the player's creature loaded");
}

extern "C" void __cdecl KmrpTalkGenderPickedK1(void* creature)
{
    if (!IsReadableK1(creature, CREATURE_STATS + 4)) return;
    void* const stats = At<void*>(creature, CREATURE_STATS);
    if (!IsReadableK1(stats, CLIENT_STATS_GENDER + 1)) return;
    SetTalkGender(At<std::uint8_t>(stats, CLIENT_STATS_GENDER), "character creation");
}

extern "C" void __cdecl KmrpTalkGenderClearedK1()
{
    SetTalkGender(0, "character creation cleared");
}
