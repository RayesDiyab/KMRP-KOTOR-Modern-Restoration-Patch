/*
  A translation's talk tables: the female table, dialogF.tlk, for a female player, and the
  Abilities step's "Points Remaining" in the translation's words (issue 129; Windows'
  K1TalkTableGender.cpp and K1TranslatedLabels.cpp, docs/translated-executables.md)
  ----------------------------------------------------------------------------------------------
  The Polish and Russian translations have a second talk table, dialogf.tlk, for the lines that
  change with the player's sex. The Mac game opens it as Windows' build 514077 does, and reads it
  the same way; what it lacks is the same as there: when the table's gender is set.

    - CTlkTable::AddFile (0x10036E84E), from CTlkTable::OpenFile (0x10036E406), opens the name it
      is given (the client's "HD0:DIALOG", from 0x10026CACD; the server's "HD0:dialog", from
      CServerExoAppInternal::StartServices at 0x1003EA361) into the slot's male file (+0x8 of a
      16-byte pair), then the same name with "F" added (CExoString's + at 0x10034D1B2) into its
      female file (+0x10). No such file: the female file is the male one again, so an
      English game reads the same line either way. Opening goes to fopen with the path as
      written (0x10002437B); the Mac's disks are not case-sensitive by default, so dialogf.tlk
      is found as dialogF.tlk is.
    - CTlkTable::FetchInternal (0x10036DAB6, Windows 0x0041E1A0) reads the pair's file by the
      gender byte at +0x78 (Windows +0x3C): 0 male, 1 female, anything above 1 nothing. Its
      fallback when the female file lacks the line stores male (0x10036DCAB) and reads again
      (0x10036DCB9), and leaves the byte male.
    - CTlkTable::Fetch (0x10036E3B0, Windows 0x0041E550) stores its caller's gender in the
      byte (0x10036E3C4, `mov [rbx+0x78], cl`; Windows 0x0041E566), almost always male.
      GetSimpleString (0x10036E31A) calls Fetch with male, so Windows' 0x0041E944 has no site of
      its own here, and the Mac has no CSWTlkTable::Fetch or inline copy of it either (Windows
      0x005EE3BE, 0x0062E197): its callers pass the object's gender to the same Fetch. Fetch and
      the fallback are FetchInternal's only callers in the executable, and the only other code
      that touches +0x78 is CSWTlkTable::GetTokenValue (0x10024DE56), which reads it for a
      token's form and puts it back as it found it.

  Windows removes Fetch's store and restores female after the fallback. On the Mac an option
  never takes a hook away (macos/build.sh stages one hook list per controller and High FPS
  choice, and checks that no hook carries a condition): the hooks stay, and each handler asks
  female-talk-table (options.cpp). A removed instruction cannot ask, so two detours stand in
  for it: FetchInternal's read of the byte (0x10036DB1F) finds the player's gender there, and
  FetchInternal's exit (0x10036DB4E, which every path ends in) puts it back. Fetch's store then
  lasts only from the store to the read, where nothing else looks at the byte. The fallback's
  own read is the one left alone: its frame returns to 0x10036DCBE, after the call that makes
  it. Its exit, and then the outer call's, puts female back, as the European build does at the
  same place; that also keeps a mod's new lines, added to dialog.tlk alone, readable with a
  female player. With the option off every handler returns at once: the game as it was.

  The player's gender, as in the European build 514081, from three places:
    - CSWSCreatureStats::ReadStatsFromGff (0x10040A21A): Gender read and clamped to 4, stored at
      +0x94 (0x10040A49F), IsPC read before it and kept at +0x9C. Windows 0x005AFF3C.
    - The class selection's pick (0x100337084, Windows 0x006DB9B0): the chosen character's
      creature in rbx, stored at the panel's +0x88, before CSWGuiMainCharGen (0x2CA8 bytes; Windows
      0x22DC) is made at 0x1003370E7. Its gender is its stats' (+0x420) +0x51 (Windows +0x2F8,
      +0x31), as CSWCCreature::SaveCharGenCreature writes "Gender" (0x10029C64A).
    - The choice cleared: Quick or Custom's B button and its Back button (whose event is the
      panel's OnBButtonPressed, 0x100303210, which sends the same input) reach the cancel in
      CSWGuiQuickOrCustomPanel::HandleInputEvent (0x1002889EA). The Mac compiled Windows'
      0x006F07D0 into it: the conditional cancel call, then the panel's flags at 0x100288A5A
      (Windows 0x006F07DF). Male.
  A change empties the client's GUI string cache (CClientExoAppInternal +0x4F0, its count
  +0x4F8; Windows +0x358, +0x35C), as the European build does: CClientExoApp::GetGUIString
  (0x10028C4BA, 0x100277108) keeps every string it fetched. A count of 0 is enough: the cache's
  add (0x10027BD58) assigns into slots its array has already built (CExoString's =,
  0x10034CE1E), and the array keeps its storage.

  "Points Remaining". The Abilities step of character creation and level-up (abchrgen.gui)
  titles its points label with the executable's string "Points Remaining" in every
  translation: its constructor (0x1003475E0, Windows 0x006F6FA0) builds it into a CExoString at
  [rbp-0x68] (0x100348500) and gives it to the label (CSWGuiTextParams::SetText at +0xBC0,
  0x100348510). The talk table's line 210 is the same phrase ("Remaining Points" in English).
  After the CExoString is built (0x100348505, Windows 0x006F83AF), a translation's line 210
  replaces it; an empty line or the English one leaves the executable's words.

  With debug logs on, each gender change and the label's choice write a line to
  ~/Library/Logs/KMRP/talk-table.log.
*/
#include "options.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>

namespace kmrp {
namespace talk {
namespace {

template <typename T> T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

struct String { char* text; std::uint32_t length; };   // CExoString

// The talk table: g_pTlkTable (Windows 0x007A3A08). The client keeps the same object a second
// time at 0x100677D10 (Windows 0x007A3A0C).
void* Table() { return *reinterpret_cast<void**>(0x100677d08UL); }
const std::size_t kTlkGender = 0x78;                  // CTlkTable::m_nCurGender; Windows +0x3C
const std::size_t kFrameTable = 0x68;                 // FetchInternal's this, at [rbp-0x68]
const std::uintptr_t kFallbackReturn = 0x10036dcbeUL; // after the fallback's call to FetchInternal

const std::size_t kStatsIsPc = 0x9c, kStatsGender = 0x94;   // CSWSCreatureStats; Windows +0x6C, +0x64
const std::size_t kCreatureStats = 0x420, kClientStatsGender = 0x51;   // CSWCCreature; Windows +0x2F8, +0x31
const std::size_t kGuiStringCount = 0x4f8;            // CClientExoAppInternal; Windows +0x35C

// g_pAppManager (Windows 0x007A39FC): its +8 is the CClientExoApp, whose +8 is its internal.
void* ClientApp() {
    void* const manager = *reinterpret_cast<void**>(0x100677cf0UL);
    return manager ? At<void*>(manager, 8) : nullptr;
}

const auto GetGuiString = reinterpret_cast<void (*)(String* out, void* app, std::uint64_t strref)>(0x10028c4baUL);
const auto StringAssign = reinterpret_cast<void (*)(String* to, const String* from)>(0x10034ce1eUL);
const auto StringDestroy = reinterpret_cast<void (*)(String*)>(0x10034cdf2UL);

const int kRemainingPointsStrRef = 210;
const char kEnglishRemainingPoints[] = "Remaining Points";

// The player's gender, 0 male or 1 female, kept between fetches. A plain value: no initialiser
// (kmrp_layout.cpp's rule on globals).
int g_gender = 0;

void Log(const char* format, ...) __attribute__((format(printf, 1, 2)));
void Log(const char* format, ...) {
    if (!DebugLogs()) return;
    static FILE* file = [] {
        const char* home = getenv("HOME");
        if (!home) return static_cast<FILE*>(nullptr);
        const std::string dir = std::string(home) + "/Library/Logs/KMRP";
        mkdir((std::string(home) + "/Library/Logs").c_str(), 0755);
        mkdir(dir.c_str(), 0755);
        return fopen((dir + "/talk-table.log").c_str(), "w");
    }();
    if (!file) return;
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
    fputc('\n', file);
    fflush(file);
}

void SetGender(int gender, const char* why) {
    if (!FemaleTalkTableOption()) return;
    const int value = gender == 1 ? 1 : 0;
    if (value == g_gender) return;
    g_gender = value;
    if (void* const table = Table()) At<std::uint8_t>(table, kTlkGender) = static_cast<std::uint8_t>(value);
    // Strings fetched for the other gender are fetched again.
    if (void* const app = ClientApp())
        if (void* const internal = At<void*>(app, 8)) At<int>(internal, kGuiStringCount) = 0;
    Log("talk table: %s lines (%s)", value ? "female" : "male", why);
}

}  // namespace
}  // namespace talk
}  // namespace kmrp

using namespace kmrp::talk;

// FetchInternal, before it reads the gender byte (0x10036DB1F): rdi the table, rbp its frame.
extern "C" __attribute__((visibility("default"))) void KmrpTalkFetchRead(void* table, char* frame) {
    if (!kmrp::FemaleTalkTableOption() || !table) return;
    // The fallback's own read, which reads the male file on purpose.
    if (*reinterpret_cast<std::uintptr_t*>(frame + 8) == kFallbackReturn) return;
    At<std::uint8_t>(table, kTlkGender) = static_cast<std::uint8_t>(g_gender);
}

// FetchInternal's exit (0x10036DB4E): rbp its frame. The byte is the player's again, after
// Fetch's store or the fallback's.
extern "C" __attribute__((visibility("default"))) void KmrpTalkFetchDone(char* frame) {
    if (!kmrp::FemaleTalkTableOption()) return;
    void* const table = *reinterpret_cast<void**>(frame - kFrameTable);
    if (table) At<std::uint8_t>(table, kTlkGender) = static_cast<std::uint8_t>(g_gender);
}

// ReadStatsFromGff, after Gender is stored (0x10040A4A6): r15 the stats.
extern "C" __attribute__((visibility("default"))) void KmrpTalkGenderStats(void* stats) {
    if (!stats || At<int>(stats, kStatsIsPc) == 0) return;
    SetGender(At<std::uint8_t>(stats, kStatsGender), "the player's creature loaded");
}

// The class selection's pick (0x1003370E7): rbx the chosen character's creature.
extern "C" __attribute__((visibility("default"))) void KmrpTalkGenderPicked(void* creature) {
    if (!creature) return;
    void* const stats = At<void*>(creature, kCreatureStats);
    if (!stats) return;
    SetGender(At<std::uint8_t>(stats, kClientStatsGender), "character creation");
}

// Quick or Custom cancelled (0x100288A5A).
extern "C" __attribute__((visibility("default"))) void KmrpTalkGenderCleared() {
    SetGender(0, "character creation cleared");
}

// The Abilities step's points label (0x100348505): rbp the constructor's frame, whose
// CExoString at [rbp-0x68] holds "Points Remaining".
extern "C" __attribute__((visibility("default"))) void KmrpAbilityPointsLabel(char* frame) {
    String* const text = reinterpret_cast<String*>(frame - 0x68);
    void* const app = ClientApp();
    if (!app) return;
    String line = {nullptr, 0};
    GetGuiString(&line, app, kRemainingPointsStrRef);
    const bool translated = line.text && line.text[0] && std::strcmp(line.text, kEnglishRemainingPoints) != 0;
    if (translated) StringAssign(text, &line);
    Log("ability points label: %s", translated ? "the talk table's line 210" : "the game's own");
    StringDestroy(&line);
}
