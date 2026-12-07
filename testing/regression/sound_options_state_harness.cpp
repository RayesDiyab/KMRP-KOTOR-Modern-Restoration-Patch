// Advanced Sound Options' rows (src/controller-native/K1SoundOptionsState.h, the code the module
// compiles) on fake outputs: opening the screen, stepping, OK, Cancel, Default, rows hidden by EAX
// Off, Force Software, Headphones 3D modes the output cannot give, a change of output while the
// screen is open, and EAX's level at the game's start. Test-SoundOptionsState.py builds and runs
// this; no game. The screen's steps (open, step, OK, Cancel) are K1SoundOptions.cpp's, in order.
#include "../../src/controller-native/K1HrtfPolicy.h"
#include "../../src/controller-native/K1SoundOptionsState.h"

#include <cstdio>
#include <initializer_list>

using kmrp_sound_options::Choice;
namespace h = kmrp_hrtf;

static int failures = 0;
static void Check(bool ok, const char* what)
{
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

// The fake world: what swkotor.ini holds and what the output can do.
static int g_reverbSaved = 1;   // 0 Standard, 1 KMRP
static int g_hrtfSaved = h::kAuto;
static h::Capability g_capability = h::kFull;
static bool g_eaxUsable = true;
static int g_writes = 0;        // every choice written to swkotor.ini

static int ReverbOffered(int* v) { v[0] = 0; v[1] = 1; return 2; }
static const char* ReverbName(int v) { return v ? "KMRP" : "Standard"; }
static int ReverbShown() { return g_reverbSaved; }
static void ReverbChoose(int v) { g_reverbSaved = v; ++g_writes; }
static bool ReverbVisible() { return g_eaxUsable; }
static int HrtfOffered(int* v)
{
    int n = 0;
    for (const int mode : {h::kOff, h::kAuto, h::kOn}) if (h::Offered(mode, g_capability)) v[n++] = mode;
    return n;
}
static const char* HrtfName(int v) { return h::ModeName(v); }
static int HrtfShown() { return h::Effective(g_hrtfSaved, g_capability); }
static void HrtfChoose(int v) { g_hrtfSaved = v; ++g_writes; }
static int HrtfSaved() { return g_hrtfSaved; }
static bool HrtfVisible() { return g_capability != h::kHidden; }

// As K1SoundOptions.cpp has them.
static const Choice kReverb = {"Environmental Reverb", &ReverbOffered, &ReverbName, &ReverbShown, &ReverbChoose,
                               &ReverbShown, &ReverbVisible, 1};
static const Choice kHrtf = {"Headphones 3D: Not available", &HrtfOffered, &HrtfName, &HrtfShown, &HrtfChoose,
                             &HrtfSaved, &HrtfVisible, h::kAuto};

struct Row { const Choice* kind = nullptr; int initial = 0, pending = 0; bool touched = false; int shown = -1; };

// The screen, as K1SoundOptions.cpp drives the rows.
struct Screen {
    Row reverb, hrtf;
    bool eaxOn = true;
    bool forceSoftware = false;
    Row* rows[2] = {&reverb, &hrtf};

    void Open()
    {
        reverb.kind = &kReverb;
        hrtf.kind = &kHrtf;
        for (Row* r : rows) kmrp_sound_options::TakeSaved(*r);
    }
    bool StepRow(Row& r, int by)
    {
        int values[kmrp_sound_options::kMostValues];
        const int n = r.kind->offered(values);
        if (!kmrp_sound_options::Changeable(eaxOn, forceSoftware, *r.kind, n)) return false;
        return kmrp_sound_options::Step(r, by);
    }
    void Default() { for (Row* r : rows) kmrp_sound_options::Default(*r); }
    void Changed() { for (Row* r : rows) kmrp_sound_options::Recheck(*r); }
    // OK and Back (Cancel: DISCARD). The rows' choices go first, then the saved ones are taken again.
    void Close(bool discard)
    {
        if (!discard)
            for (Row* r : rows)
                if (kmrp_sound_options::Keeps(*r, kmrp_sound_options::Visible(eaxOn, *r->kind))) r->kind->choose(r->pending);
        for (Row* r : rows) kmrp_sound_options::TakeSaved(*r);
    }
};

static void World(int reverb, int hrtf, h::Capability c)
{
    g_reverbSaved = reverb;
    g_hrtfSaved = hrtf;
    g_capability = c;
    g_eaxUsable = true;
    g_writes = 0;
}

int main()
{
    // Opening: each row shows the value in force for its saved choice.
    {
        World(1, h::kAuto, h::kFull);
        Screen s;
        s.Open();
        Check(s.reverb.pending == 1 && s.hrtf.pending == h::kAuto && !s.reverb.touched && !s.hrtf.touched,
              "open: the saved choices, untouched");
        Check(s.hrtf.shown == -1 && s.reverb.shown == -1, "open: drawn again");
    }
    // Stepping: Off, Auto, On left to right, no step past either end.
    {
        World(1, h::kAuto, h::kFull);
        Screen s;
        s.Open();
        Check(s.StepRow(s.hrtf, 1) && s.hrtf.pending == h::kOn && s.hrtf.touched, "step right: Auto to On");
        Check(!s.StepRow(s.hrtf, 1) && s.hrtf.pending == h::kOn, "no step past On");
        Check(s.StepRow(s.hrtf, -1) && s.StepRow(s.hrtf, -1) && s.hrtf.pending == h::kOff, "two left: Off");
        Check(!s.StepRow(s.hrtf, -1) && s.hrtf.pending == h::kOff, "no step past Off");
        Check(g_writes == 0, "stepping writes nothing");
    }
    // OK keeps a changed choice; Cancel forgets it.
    {
        World(1, h::kAuto, h::kFull);
        Screen s;
        s.Open();
        s.StepRow(s.hrtf, 1);
        s.StepRow(s.reverb, -1);
        s.Close(true);
        Check(g_hrtfSaved == h::kAuto && g_reverbSaved == 1 && g_writes == 0, "Cancel: nothing saved");
        Check(s.hrtf.pending == h::kAuto && s.reverb.pending == 1 && !s.hrtf.touched, "Cancel: the rows show the saved choices");
        s.StepRow(s.hrtf, 1);
        s.StepRow(s.reverb, -1);
        s.Close(false);
        Check(g_hrtfSaved == h::kOn && g_reverbSaved == 0 && g_writes == 2, "OK: both changes saved, once each");
        Check(!s.hrtf.touched && s.hrtf.pending == h::kOn, "OK: the rows take the new saved choices");
    }
    // OK with nothing changed, or stepped away and back, writes nothing.
    {
        World(0, h::kOff, h::kFull);
        Screen s;
        s.Open();
        s.Close(false);
        Check(g_writes == 0, "OK untouched: nothing written");
        s.StepRow(s.hrtf, 1);
        s.StepRow(s.hrtf, -1);
        s.Close(false);
        Check(g_writes == 0 && g_hrtfSaved == h::kOff, "stepped back to the saved value: nothing written");
    }
    // Hidden by EAX Off: a change made before EAX went off is not kept (UI-2).
    {
        World(1, h::kAuto, h::kFull);
        Screen s;
        s.Open();
        s.StepRow(s.reverb, -1);
        s.StepRow(s.hrtf, -1);
        s.eaxOn = false;
        Check(!s.StepRow(s.hrtf, 1), "EAX Off: the rows cannot be stepped");
        s.Close(false);
        Check(g_writes == 0 && g_reverbSaved == 1 && g_hrtfSaved == h::kAuto, "EAX Off: hidden rows keep what was saved");
    }
    // Force Software: shown, not changeable.
    {
        World(1, h::kAuto, h::kFull);
        Screen s;
        s.Open();
        s.forceSoftware = true;
        Check(!s.StepRow(s.reverb, -1) && !s.StepRow(s.hrtf, 1), "Force Software: no step");
        s.Close(false);
        Check(g_writes == 0, "Force Software: nothing written");
    }
    // KMRP's OpenAL Soft not open (Headphones 3D hidden) or no HRTF data (greyed): nothing to step,
    // Default leaves the row as it is, OK writes nothing.
    for (const h::Capability c : {h::kHidden, h::kUnavailable}) {
        World(1, h::kOn, c);
        Screen s;
        s.Open();
        Check(s.hrtf.pending == h::kAuto, "no HRTF: a saved On runs as Auto");
        Check(!s.StepRow(s.hrtf, 1) && !s.StepRow(s.hrtf, -1), "no HRTF: no step");
        s.Default();
        Check(!s.hrtf.touched && s.hrtf.pending == h::kAuto, "no HRTF: Default leaves the row");
        s.Close(false);
        Check(g_hrtfSaved == h::kOn, "no HRTF: the saved On stays for an output that can");
    }
    // An output with HRTF but no stereo HRTF (Auto and Off): a saved On shows Auto and stays saved;
    // a deliberate Auto (stepped away and back) replaces it (UI-3).
    {
        World(1, h::kOn, h::kAutoOff);
        Screen s;
        s.Open();
        Check(s.hrtf.pending == h::kAuto, "Auto and Off: a saved On shows Auto");
        s.Close(false);
        Check(g_hrtfSaved == h::kOn && g_writes == 0, "Auto and Off: OK untouched keeps the saved On");
        Check(!s.StepRow(s.hrtf, 1), "Auto and Off: no On to step to");
        s.StepRow(s.hrtf, -1);
        s.StepRow(s.hrtf, 1);
        s.Close(false);
        Check(g_hrtfSaved == h::kAuto && g_writes == 1, "Auto and Off: a deliberate Auto replaces the saved On");
    }
    // The output changes while the screen is open (S-1): a saved On, stepped away and back, then an
    // output without stereo HRTF. On is no longer offered, so the row is untouched and OK leaves the
    // saved On alone (it comes back with an output that can).
    {
        World(1, h::kOn, h::kFull);
        Screen s;
        s.Open();
        s.StepRow(s.hrtf, -1);
        s.StepRow(s.hrtf, 1);
        Check(s.hrtf.touched && s.hrtf.pending == h::kOn, "S-1: stepped back to On, touched");
        g_capability = h::kAutoOff;
        s.Changed();
        Check(!s.hrtf.touched && s.hrtf.pending == h::kAuto, "S-1: On gone, the row untouched at Auto");
        s.Close(false);
        Check(g_hrtfSaved == h::kOn && g_writes == 0, "S-1: OK keeps the saved On");
    }
    // A touched choice still offered survives a change (F8 changing the Reverb choice); an
    // untouched row follows the value in force.
    {
        World(1, h::kAuto, h::kFull);
        Screen s;
        s.Open();
        s.StepRow(s.hrtf, -1);
        g_reverbSaved = 0;   // F8 in the game while the screen is open
        s.Changed();
        Check(s.hrtf.touched && s.hrtf.pending == h::kOff, "a change: the touched row keeps Off");
        Check(!s.reverb.touched && s.reverb.pending == 0, "a change: the untouched row follows F8");
        s.Close(false);
        Check(g_hrtfSaved == h::kOff && g_reverbSaved == 0 && g_writes == 1, "a change: only the touched row written");
    }
    // Default: both rows' defaults, kept by OK, forgotten by Cancel.
    {
        World(0, h::kOff, h::kFull);
        Screen s;
        s.Open();
        s.Default();
        Check(s.reverb.pending == 1 && s.hrtf.pending == h::kAuto && s.reverb.touched && s.hrtf.touched, "Default: KMRP and Auto");
        s.Close(true);
        Check(g_writes == 0 && g_reverbSaved == 0 && g_hrtfSaved == h::kOff, "Default then Cancel: nothing saved");
        s.Default();
        s.Close(false);
        Check(g_reverbSaved == 1 && g_hrtfSaved == h::kAuto && g_writes == 2, "Default then OK: both saved");
    }
    // Default with EAX Off: the rows' values set, nothing kept while they are hidden.
    {
        World(0, h::kOff, h::kFull);
        Screen s;
        s.Open();
        s.eaxOn = false;
        s.Default();
        s.Close(false);
        Check(g_writes == 0, "Default with EAX Off: hidden rows not saved");
    }
    // Default on an output with no stereo HRTF: Auto is offered and set.
    {
        World(1, h::kOff, h::kAutoOff);
        Screen s;
        s.Open();
        s.Default();
        Check(s.hrtf.pending == h::kAuto && s.hrtf.touched, "Default, Auto and Off: Auto");
    }
    // EAX's level at the game's start (KMRP's EAX on): raised to 3 the first time whatever it is,
    // after that only from 1 or 2 (EAX is On or Off); 0 chosen by the player stays 0.
    {
        struct Case { int eax; bool once; bool raised; };
        const Case cases[] = {
            {0, true, true},   {1, true, true},   {2, true, true},   {3, true, false},  {-1, true, true},
            {5, true, false},  {0, false, false}, {1, false, true},  {2, false, true},  {3, false, false},
            {-1, false, false}, {5, false, false},
        };
        for (const Case& c : cases) {
            const bool raised = kmrp_sound_options::EaxToFullest(c.eax, c.once);
            if (raised != c.raised) std::printf("  EAX %d once %d: %d\n", c.eax, c.once ? 1 : 0, raised ? 1 : 0);
            Check(raised == c.raised, "EAX at the start");
        }
    }

    std::printf("sound options state: %s\n", failures ? "FAILED" : "all passed");
    return failures ? 1 : 0;
}
