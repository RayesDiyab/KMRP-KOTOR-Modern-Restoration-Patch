#pragma once
// Advanced Sound Options' two rows (Environmental Reverb, Headphones 3D) as choices: what each
// row holds while the screen is open, what OK keeps, and EAX's level at the game's start. Apart
// from the screen so that the module (K1SoundOptions.cpp) and Test-SoundOptionsState.py compile
// the same code; nothing here reads the game. Moved here unchanged from K1SoundOptions.cpp
// (2026-12-07). A row (K1SoundOptions.cpp's Row) has kind, initial, pending, touched and shown.

namespace kmrp_sound_options {

struct Choice {
    const char* noneName;              // the value shown when nothing can be chosen (greyed)
    int (*offered)(int* values);       // the values that can be chosen now, left to right
    const char* (*name)(int value);
    int (*shownFor)();                 // the value in force for the saved choice
    void (*choose)(int value);         // keeps a new one
    int (*saved)();                    // the choice kept (may differ from shownFor: On where On cannot be)
    bool (*visible)();                 // the row can be shown at all (with EAX on)
    int byDefault;
};

// The most values a row offers (Headphones 3D: Off, Auto, On).
constexpr int kMostValues = 3;

// Whether a row of KIND is shown: EAX on, as the screen has it (not yet stored), and the row's own need.
inline bool Visible(bool eaxOn, const Choice& kind)
{
    return eaxOn && kind.visible();
}
// Whether it can be changed: shown, Force Software off, and something to choose.
inline bool Changeable(bool eaxOn, bool forceSoftware, const Choice& kind, int offered)
{
    return Visible(eaxOn, kind) && !forceSoftware && offered > 0;
}

// The saved choice taken again: when the screen opens, after OK or Cancel.
template <class Row>
void TakeSaved(Row& row)
{
    if (!row.kind) return;
    row.initial = row.pending = row.kind->shownFor();
    row.touched = false;
    row.shown = -1;
}

// The output's capability or the Reverb choice (F8) changed while the screen is open: an untouched
// row shows the value in force again, a touched one keeps its value if it is still offered (else
// the one in force).
template <class Row>
void Recheck(Row& row)
{
    if (!row.kind) return;
    int values[kMostValues];
    const int n = row.kind->offered(values);
    bool offered = false;
    for (int i = 0; i < n; ++i) offered = offered || values[i] == row.pending;
    const int inForce = row.kind->shownFor();
    // A choice the output no longer offers is not the player's any more: untouched, so OK
    // does not save the value in force over the one saved (second audit of 1.6.1).
    if (!offered) row.touched = false;
    if (!row.touched) row.pending = inForce;
    row.initial = inForce;
    row.shown = -1;
}

// One step BY (-1 left, 1 right) of a row that can be changed. False when it does not move: at an
// end. A value no longer offered steps to the first that is.
template <class Row>
bool Step(Row& row, int by)
{
    int values[kMostValues];
    const int n = row.kind->offered(values);
    int at = -1;
    for (int i = 0; i < n; ++i) if (values[i] == row.pending) at = i;
    const int next = at < 0 ? 0 : at + by;
    if (next < 0 || next >= n || next == at) return false;
    row.pending = values[next];
    row.touched = true;
    return true;
}

// Default: the row's default where it is offered.
template <class Row>
void Default(Row& row)
{
    if (!row.kind) return;
    int values[kMostValues];
    const int n = row.kind->offered(values);
    for (int i = 0; i < n; ++i)
        if (values[i] == row.kind->byDefault) { row.pending = row.kind->byDefault; row.touched = true; }
}

// Whether OK (or Back) keeps the row's value: shown (VISIBLE: a row hidden by EAX Off keeps what was
// saved, UI-2) and touched, and not the one saved (a deliberate Auto is kept where On was saved and
// cannot be had, UI-3).
template <class Row>
bool Keeps(const Row& row, bool visible)
{
    return row.kind && row.touched && visible && row.pending != row.kind->saved();
}

// EAX at the game's start, where KMRP's EAX is on (configs\kmrp.ini [Sound] openal-eax): swkotor.ini's
// level EAX raised to 3, once (ONCE: [KMRP Sound] EaxDefault not yet written) whatever it is, and
// always from 1 or 2 (EAX is On or Off from 2026-12-07). A level of 0 after the first start is the
// player's choice.
inline bool EaxToFullest(int eax, bool once)
{
    return (once && eax < 3) || eax == 1 || eax == 2;
}

}  // namespace kmrp_sound_options
