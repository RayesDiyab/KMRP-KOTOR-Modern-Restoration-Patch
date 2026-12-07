// Headphones 3D (HRTF) as KMRP asks OpenAL Soft for it (src/controller-native/K1HrtfPolicy.h,
// docs/eax-openal-soft.md section 11).
//
//   hrtf-policy.exe fake                 the policy on a fake OpenAL: every mode's request, a
//                                        missing ALC_SOFT_HRTF or ALC_SOFT_output_mode, a missing
//                                        alcResetDeviceSOFT, a failed reset, a stereo, a 7.1 and
//                                        a refusing output, the capability probe and the choices
//                                        it offers, a saved On kept while it runs as Auto, the
//                                        words shown, and the choice kept in an INI file
//   hrtf-policy.exe openal DLL           the real OpenAL Soft (Test-HrtfOpenAL.py runs it on its
//                                        null output, with no settings file of the player's):
//                                        the probe, then Auto, On, Off and back while a looping
//                                        sound plays with EAX, then a reopen with HRTF on
//   hrtf-policy.exe openal-surround DLL  the same OpenAL Soft set to 5.1: On gives stereo HRTF,
//                                        Off and Auto keep 5.1, and 5.1 comes back after On
//   hrtf-policy.exe device DLL           by hand only: the real default output, silently (no
//                                        source), the probe and each mode; copy the exe to a file
//                                        named swkotor.exe to see what a game of that name is given
//
// Nothing here is heard: these say what OpenAL Soft reports, not how it sounds.
#include "../../src/controller-native/K1HrtfPolicy.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

using namespace kmrp_hrtf;

namespace {

int g_failures = 0;
int g_checks = 0;

void Check(bool ok, const char* what)
{
    ++g_checks;
    if (!ok) {
        ++g_failures;
        std::printf("FAIL: %s\n", what);
    }
}

// ---- a fake OpenAL --------------------------------------------------------------------------
//
// One output (LAYOUT: what Windows reports for it), and on it the game's device and the probe's.
// Each follows OpenAL Soft 1.25.2's rules as measured: a request is worked out afresh each time;
// ALC_OUTPUT_MODE_SOFT = ALC_STEREO_HRTF_SOFT asks for stereo (given when the output takes it,
// STEREO_TAKEN) with HRTF; otherwise the layout is the output's own, and HRTF needs it stereo.

struct Output {
    int enabled = 0;
    int status = STATUS_DISABLED;
    int output = STEREO_BASIC_SOFT;
};

struct Fake {
    bool extension = true;      // ALC_SOFT_HRTF
    bool outputModeExt = true;  // ALC_SOFT_output_mode
    bool hasReset = true;
    bool resetFails = false;
    bool openFails = false;     // the probe's device cannot be opened
    int layout = STEREO_SOFT;   // the output's own layout
    bool stereoTaken = true;    // a stereo request is accepted on a surround output
    bool headphones = false;    // what Auto finds
    int sets = 1;               // HRTF data sets
    Output main, probe;
    int resets = 0, lastRequest = -1, lastOutputRequest = 0, resolves = 0;
    int opens = 0, closes = 0, contexts = 0, destroyed = 0;
};
Fake g_fake;
int g_mainToken = 0, g_probeToken = 0, g_contextToken = 0;
void* const kDevice = &g_mainToken;
void* const kProbeDevice = &g_probeToken;

Output* Of(void* device)
{
    return device == kDevice ? &g_fake.main : device == kProbeDevice ? &g_fake.probe : nullptr;
}

char __cdecl FakeIsExtension(void* device, const char* name)
{
    if (!Of(device)) return 0;   // device extensions: asked of no device, none is named
    if (!std::strcmp(name, "ALC_SOFT_HRTF")) return g_fake.extension;
    if (!std::strcmp(name, "ALC_SOFT_output_mode")) return g_fake.outputModeExt;
    return 0;
}

void Decide(Output& o, const int* attributes)
{
    int request = DONT_CARE_SOFT, mode = 0;
    for (const int* a = attributes; a && a[0]; a += 2) {
        if (a[0] == HRTF_SOFT) request = a[1];
        if (a[0] == OUTPUT_MODE_SOFT && g_fake.outputModeExt) mode = a[1];
    }
    g_fake.lastRequest = request;
    g_fake.lastOutputRequest = mode;
    const bool stereoOutput = g_fake.layout == STEREO_SOFT;
    if (mode == STEREO_HRTF_SOFT && (stereoOutput || g_fake.stereoTaken)) {
        o.output = STEREO_HRTF_SOFT;
        o.enabled = request != ALC_FALSE_;
        o.status = o.enabled ? STATUS_ENABLED : STATUS_DISABLED;
        return;
    }
    const bool want = request == ALC_TRUE_ || (request == DONT_CARE_SOFT && g_fake.headphones);
    if (!stereoOutput) {
        o.output = g_fake.layout;
        o.enabled = 0;
        o.status = want ? STATUS_UNSUPPORTED_FORMAT : STATUS_DISABLED;
        return;
    }
    o.enabled = want;
    o.status = want ? STATUS_ENABLED : STATUS_DISABLED;
    o.output = want ? STEREO_HRTF_SOFT : STEREO_BASIC_SOFT;
}

char __cdecl FakeReset(void* device, const int* attributes)
{
    Output* const o = Of(device);
    if (!o) return 0;
    ++g_fake.resets;
    if (g_fake.resetFails) return 0;
    Decide(*o, attributes);
    return 1;
}

void* __cdecl FakeProc(void* device, const char* name)
{
    ++g_fake.resolves;
    if (Of(device) && g_fake.hasReset && !std::strcmp(name, "alcResetDeviceSOFT"))
        return reinterpret_cast<void*>(&FakeReset);
    return nullptr;
}

void __cdecl FakeInteger(void* device, int param, int size, int* values)
{
    Output* const o = Of(device);
    if (!o || size < 1) return;
    if (param == HRTF_SOFT) *values = o->enabled;
    else if (param == HRTF_STATUS_SOFT) *values = o->status;
    else if (param == OUTPUT_MODE_SOFT && g_fake.outputModeExt) *values = o->output;
    else if (param == NUM_HRTF_SPECIFIERS_SOFT) *values = g_fake.extension ? g_fake.sets : 0;
}

const char* __cdecl FakeString(void* device, int param)
{
    Output* const o = Of(device);
    return o && param == HRTF_SPECIFIER_SOFT && o->enabled ? "Built-In HRTF" : "";
}

void* __cdecl FakeOpen(const char*)
{
    if (g_fake.openFails) return nullptr;
    ++g_fake.opens;
    g_fake.probe = Output{};
    return kProbeDevice;
}
char __cdecl FakeClose(void* device)
{
    if (device != kProbeDevice) return 0;
    ++g_fake.closes;
    return 1;
}
void* __cdecl FakeCreate(void* device, const int* attributes)
{
    Output* const o = Of(device);
    if (!o) return nullptr;
    ++g_fake.contexts;
    Decide(*o, attributes);
    return &g_contextToken;
}
void __cdecl FakeDestroy(void* context)
{
    if (context == &g_contextToken) ++g_fake.destroyed;
}

Api FakeApi()
{
    Api api;
    api.isExtensionPresent = &FakeIsExtension;
    api.getProcAddress = &FakeProc;
    api.getIntegerv = &FakeInteger;
    api.getString = &FakeString;
    api.openDevice = &FakeOpen;
    api.closeDevice = &FakeClose;
    api.createContext = &FakeCreate;
    api.destroyContext = &FakeDestroy;
    Resolve(api, kDevice);
    return api;
}

bool Contains(const char* text, const char* part) { return std::strstr(text, part) != nullptr; }

bool Same(const int (&a)[kAttributes], std::initializer_list<int> b)
{
    int i = 0;
    for (const int v : b) if (a[i++] != v) return false;
    return i == kAttributes;
}

void Requests()
{
    int a[kAttributes];
    Attributes(kAuto, true, a);
    Check(Same(a, {HRTF_SOFT, DONT_CARE_SOFT, 0, 0, 0}), "Auto asks ALC_DONT_CARE_SOFT and no layout");
    Attributes(kOn, true, a);
    Check(Same(a, {HRTF_SOFT, ALC_TRUE_, OUTPUT_MODE_SOFT, STEREO_HRTF_SOFT, 0}), "On asks ALC_TRUE and stereo HRTF output");
    Attributes(kOn, false, a);
    Check(Same(a, {HRTF_SOFT, ALC_TRUE_, 0, 0, 0}), "On without ALC_SOFT_output_mode asks ALC_TRUE only");
    Attributes(kOff, true, a);
    Check(Same(a, {HRTF_SOFT, ALC_FALSE_, 0, 0, 0}), "Off asks ALC_FALSE and no layout");
    Attributes(7, true, a);
    Check(a[1] == DONT_CARE_SOFT && a[2] == 0, "an unknown mode asks as Auto");

    Check(ModeFromText(nullptr) == kAuto, "no text is Auto");
    Check(ModeFromText("") == kAuto, "empty text is Auto");
    Check(ModeFromText("on") == kOn && ModeFromText("ON") == kOn, "On in any case");
    Check(ModeFromText("off") == kOff && ModeFromText("Off") == kOff, "Off in any case");
    Check(ModeFromText("auto") == kAuto && ModeFromText("1") == kAuto && ModeFromText("true") == kAuto,
          "Auto and anything unknown are Auto");
    Check(!std::strcmp(ModeName(kAuto), "Auto") && !std::strcmp(ModeName(kOn), "On") && !std::strcmp(ModeName(kOff), "Off"),
          "mode names");
}

void Stereo()
{
    g_fake = Fake{};
    Api api = FakeApi();
    Check(api.extension && api.outputMode && api.resetDevice, "both extensions and alcResetDeviceSOFT are found");
    Result r = Apply(api, kDevice, kAuto);
    Check(r.outcome == kApplied && !r.state.enabled && g_fake.lastRequest == DONT_CARE_SOFT, "Auto on speakers: applied, off");
    g_fake.headphones = true;
    r = Apply(api, kDevice, kAuto);
    Check(r.outcome == kApplied && r.state.enabled && !std::strcmp(r.state.name, "Built-In HRTF"), "Auto on headphones: on, named");
    g_fake.headphones = false;
    r = Apply(api, kDevice, kOn);
    Check(r.outcome == kApplied && r.state.enabled && r.state.output == STEREO_HRTF_SOFT &&
              g_fake.lastOutputRequest == STEREO_HRTF_SOFT, "On: stereo HRTF asked for, applied, read back on");
    r = Apply(api, kDevice, kOff);
    Check(r.outcome == kApplied && !r.state.enabled && r.state.status == STATUS_DISABLED && g_fake.lastRequest == ALC_FALSE_ &&
              g_fake.lastOutputRequest == 0, "Off: no layout asked, applied, read back off");
    Check(g_fake.resets == 4, "one reset per change");
}

// A headset that Windows (or its software) reports as 7.1, as the maintainer's Corsair HS80 is for
// a program named swkotor.exe (2026-12-07).
void SurroundOutputs()
{
    g_fake = Fake{};
    g_fake.layout = SURROUND_7_1_SOFT;
    Api api = FakeApi();
    Result r = Apply(api, kDevice, kAuto);
    Check(r.outcome == kApplied && !r.state.enabled && r.state.output == SURROUND_7_1_SOFT, "7.1 Auto: 7.1 kept, HRTF off");
    r = Apply(api, kDevice, kOn);
    Check(r.outcome == kApplied && r.state.enabled && r.state.output == STEREO_HRTF_SOFT, "7.1 On: stereo HRTF given");
    r = Apply(api, kDevice, kOff);
    Check(r.outcome == kApplied && !r.state.enabled && r.state.output == SURROUND_7_1_SOFT, "7.1 Off after On: 7.1 back");
    Apply(api, kDevice, kOn);
    r = Apply(api, kDevice, kAuto);
    Check(r.outcome == kApplied && r.state.output == SURROUND_7_1_SOFT, "7.1 Auto after On: 7.1 back");

    // No ALC_SOFT_output_mode: On can only ask ALC_TRUE, which a surround output does not take.
    g_fake = Fake{};
    g_fake.layout = SURROUND_7_1_SOFT;
    g_fake.outputModeExt = false;
    api = FakeApi();
    Check(api.extension && !api.outputMode, "ALC_SOFT_HRTF without ALC_SOFT_output_mode");
    r = Apply(api, kDevice, kOn);
    Check(r.outcome == kNotHonoured && !r.state.enabled && r.state.status == STATUS_UNSUPPORTED_FORMAT &&
              g_fake.lastOutputRequest == 0, "no output mode: On on surround not honoured, no layout asked");
    char words[400];
    Sentence(kOn, r.state, false, words, sizeof words);
    Check(Contains(words, "surround"), "the words say the output is surround");
    Check(Apply(api, kDevice, kOff).outcome == kApplied, "Off on surround is honoured");

    // An output that refuses stereo: On asked for, not given, the layout kept.
    g_fake = Fake{};
    g_fake.layout = SURROUND_5_1_SOFT;
    g_fake.stereoTaken = false;
    api = FakeApi();
    r = Apply(api, kDevice, kOn);
    Check(r.outcome == kNotHonoured && !r.state.enabled && r.state.output == SURROUND_5_1_SOFT,
          "an output refusing stereo: On not honoured, 5.1 kept");
    Sentence(kOn, r.state, true, words, sizeof words);
    Check(Contains(words, "would only take 5.1"), "the words name the layout the output would take");
}

// What the output can do, probed on a second device, and the choices offered for it.
void Capabilities()
{
    char words[400];

    // A 7.1 headset that takes stereo: everything, the game's device untouched.
    g_fake = Fake{};
    g_fake.layout = SURROUND_7_1_SOFT;
    Api api = FakeApi();
    Apply(api, kDevice, kAuto);
    const Output before = g_fake.main;
    const int resets = g_fake.resets;
    Probe p = ProbeOutput(api, "Speakers (Headset)");
    Check(p.ran && p.stereoHrtf && p.output == STEREO_HRTF_SOFT, "probe on a 7.1 headset: stereo HRTF made");
    Check(g_fake.opens == 1 && g_fake.closes == 1 && g_fake.contexts == 1 && g_fake.destroyed == 1,
          "probe: its device and context closed again");
    Check(g_fake.resets == resets && !std::memcmp(&before, &g_fake.main, sizeof before), "probe: the game's device untouched");
    const int sets = DataSets(api, kDevice);
    Check(sets == 1, "data sets counted");
    Capability c = Evaluate(true, api, sets, p);
    Check(c == kFull, "7.1 headset taking stereo: Auto, On and Off");
    Check(Offered(kAuto, c) && Offered(kOn, c) && Offered(kOff, c), "full: all three offered");
    Check(Effective(kOn, c) == kOn && Effective(kOff, c) == kOff && Effective(kAuto, c) == kAuto, "full: each in force as saved");

    // Stereo HRTF cannot be made (the output refuses stereo): Auto and Off only.
    g_fake = Fake{};
    g_fake.layout = SURROUND_5_1_SOFT;
    g_fake.stereoTaken = false;
    api = FakeApi();
    p = ProbeOutput(api, nullptr);
    c = Evaluate(true, api, DataSets(api, kDevice), p);
    Check(p.ran && !p.stereoHrtf && c == kAutoOff, "an output refusing stereo: Auto and Off");
    Check(Offered(kAuto, c) && Offered(kOff, c) && !Offered(kOn, c), "auto-off: On not offered");
    Check(Effective(kOn, c) == kAuto && Effective(kOff, c) == kOff, "auto-off: a saved On runs as Auto, Off stays Off");

    // No ALC_SOFT_output_mode on a surround output: the same.
    g_fake = Fake{};
    g_fake.layout = SURROUND_7_1_SOFT;
    g_fake.outputModeExt = false;
    api = FakeApi();
    c = Evaluate(true, api, DataSets(api, kDevice), ProbeOutput(api, nullptr));
    Check(c == kAutoOff, "no output mode on surround: Auto and Off");

    // No ALC_SOFT_output_mode on a stereo output: On still works there.
    g_fake.layout = STEREO_SOFT;
    c = Evaluate(true, api, DataSets(api, kDevice), ProbeOutput(api, nullptr));
    Check(c == kFull, "no output mode on stereo: On works, everything offered");

    // The probe's device cannot be opened: On is not offered (never shown when not known to work).
    g_fake = Fake{};
    g_fake.openFails = true;
    api = FakeApi();
    p = ProbeOutput(api, nullptr);
    c = Evaluate(true, api, DataSets(api, kDevice), p);
    Check(!p.ran && c == kAutoOff, "probe not run: Auto and Off");

    // No HRTF data, no extension, no backend.
    g_fake = Fake{};
    g_fake.sets = 0;
    api = FakeApi();
    Check(Evaluate(true, api, DataSets(api, kDevice), ProbeOutput(api, nullptr)) == kUnavailable, "no HRTF data: unavailable");
    g_fake = Fake{};
    g_fake.extension = false;
    api = FakeApi();
    p = ProbeOutput(api, nullptr);
    Check(!p.ran && g_fake.opens == 0, "no extension: nothing probed");
    c = Evaluate(true, api, DataSets(api, kDevice), p);
    Check(c == kUnavailable && !Offered(kAuto, c) && !Offered(kOn, c) && !Offered(kOff, c), "no extension: unavailable, nothing offered");
    Check(Evaluate(false, FakeApi(), 1, Probe{true, true, STEREO_HRTF_SOFT}) == kHidden, "KMRP's OpenAL Soft not open: hidden");
    Check(!Offered(kAuto, kHidden), "hidden: nothing offered");
    Api bare;
    Check(!ProbeOutput(bare, nullptr).ran && DataSets(bare, kDevice) == 0, "no functions: no probe, no data sets");

    // A saved On is kept while it runs as Auto: nothing here writes the file.
    wchar_t folder[MAX_PATH], ini[MAX_PATH];
    GetTempPathW(MAX_PATH, folder);
    std::swprintf(ini, MAX_PATH, L"%skmrp-hrtf-cap-%lu.ini", folder, GetCurrentProcessId());
    DeleteFileW(ini);
    SaveMode(ini, kOn);
    const int inForce = Effective(LoadMode(ini), kAutoOff);
    Check(inForce == kAuto && LoadMode(ini) == kOn, "a saved On runs as Auto and stays saved as On");
    Check(Effective(LoadMode(ini), kFull) == kOn, "and is On again on an output that can");
    DeleteFileW(ini);

    // The words under the capability.
    State s;
    s.supported = true;
    s.output = SURROUND_7_1_SOFT;
    s.status = STATUS_UNSUPPORTED_FORMAT;
    Sentence(kAuto, kAuto, kFull, s, false, words, sizeof words);
    Check(Contains(words, "7.1") && Contains(words, "choose On"), "7.1 Auto with On offered: suggests On for headphones");
    Sentence(kAuto, kAuto, kAutoOff, s, false, words, sizeof words);
    Check(Contains(words, "7.1") && !Contains(words, "choose On"), "7.1 Auto with On not offered: does not suggest it");
    Sentence(kAuto, kOn, kAutoOff, s, false, words, sizeof words);
    Check(Contains(words, "Your choice On is kept"), "a saved On running as Auto: said so");
    Sentence(kAuto, kAuto, kUnavailable, s, false, words, sizeof words);
    Check(Contains(words, "not available"), "unavailable: said so");
    for (const Capability k : {kHidden, kUnavailable, kAutoOff, kFull}) Check(CapabilityName(k)[0] != '?', "capability names");
}

void Failures()
{
    char words[400];
    // No ALC_SOFT_HRTF: nothing asked of the device.
    g_fake = Fake{};
    g_fake.extension = false;
    Api api = FakeApi();
    Check(!api.extension && !api.outputMode && !api.resetDevice && g_fake.resolves == 0, "no extension: no reset looked for");
    Result r = Apply(api, kDevice, kOn);
    Check(r.outcome == kUnsupported && !r.state.supported && g_fake.resets == 0, "no extension: unsupported, no reset");
    Sentence(kOn, r.state, false, words, sizeof words);
    Check(Contains(words, "not available"), "no extension: the words say not available");

    // ALC_SOFT_HRTF without alcResetDeviceSOFT: kept for the next start, state as it is.
    g_fake = Fake{};
    g_fake.hasReset = false;
    g_fake.main.enabled = 1;
    g_fake.main.status = STATUS_ENABLED;
    g_fake.main.output = STEREO_HRTF_SOFT;
    api = FakeApi();
    Check(api.extension && !api.resetDevice, "no alcResetDeviceSOFT found");
    r = Apply(api, kDevice, kOff);
    Check(r.outcome == kNoReset && r.state.supported && r.state.enabled && g_fake.resets == 0,
          "no reset: kept for the next start, the device left as it is");
    Sentence(kOff, kOff, kFull, r.state, true, words, sizeof words);
    Check(Contains(words, "Right now: on") && Contains(words, "starts again"), "no reset: the words say it waits for a start");

    // A reset that fails: said so, the state read back is the device's.
    g_fake = Fake{};
    api = FakeApi();
    Apply(api, kDevice, kOn);
    g_fake.resetFails = true;
    r = Apply(api, kDevice, kOff);
    Check(r.outcome == kResetFailed && r.state.enabled, "a failed reset: reported, the old state read back");
    g_fake.resetFails = false;
    r = Apply(api, kDevice, kOn);
    Check(r.outcome == kApplied && r.state.enabled, "after a failed reset the next one works");

    // A null device or no functions never crash.
    r = Apply(api, nullptr, kOn);
    Check(r.outcome == kUnsupported, "no device: unsupported");
    Api bare;
    Check(!Resolve(bare, kDevice), "no functions: no extension");
}

void Words()
{
    char words[400];
    State s;
    s.supported = true;
    s.enabled = true;
    s.status = STATUS_ENABLED;
    s.output = STEREO_HRTF_SOFT;
    Sentence(kAuto, s, true, words, sizeof words);
    Check(Contains(words, "Right now: on") && Contains(words, "OpenAL Soft chose"), "Auto on: says OpenAL Soft chose");
    Sentence(kOn, s, true, words, sizeof words);
    Check(Contains(words, "Right now: on") && Contains(words, "headphones"), "On on");
    s.enabled = false;
    s.status = STATUS_DISABLED;
    s.output = STEREO_BASIC_SOFT;
    Sentence(kOff, s, true, words, sizeof words);
    Check(!std::strcmp(words, "Right now: off."), "Off off");
    Sentence(kAuto, s, true, words, sizeof words);
    Check(Contains(words, "not reported as headphones"), "Auto off: says why");
    s.status = STATUS_DENIED;
    Sentence(kOn, s, true, words, sizeof words);
    Check(Contains(words, "alsoft.ini"), "denied: names the settings file");
    char tiny[12];
    Sentence(kAuto, kOn, kAutoOff, s, true, tiny, sizeof tiny);
    Check(std::strlen(tiny) == sizeof tiny - 1, "a short buffer is cut, not overrun");
    Check(Honoured(kAuto, s) && !Honoured(kOn, s) && Honoured(kOff, s), "Honoured");
    s.enabled = true;
    s.output = SURROUND_7_1_SOFT;
    Check(!Honoured(kOn, s), "On on a 7.1 layout is not honoured, even with HRTF named on");
    Check(!std::strcmp(StatusName(STATUS_UNSUPPORTED_FORMAT), "off (the output is not stereo)") &&
              !std::strcmp(StatusName(99), "unknown"), "status names");
    Check(!std::strcmp(OutputName(STEREO_HRTF_SOFT), "stereo HRTF") && !std::strcmp(OutputName(SURROUND_7_1_SOFT), "7.1") &&
              Surround(SURROUND_5_1_SOFT) && !Surround(STEREO_SOFT), "output names");
}

void Saved()
{
    wchar_t folder[MAX_PATH], ini[MAX_PATH];
    GetTempPathW(MAX_PATH, folder);
    std::swprintf(ini, MAX_PATH, L"%skmrp-hrtf-%lu.ini", folder, GetCurrentProcessId());
    DeleteFileW(ini);
    Check(LoadMode(ini) == kAuto, "no file: Auto");
    Check(LoadMode(nullptr) == kAuto && !SaveMode(nullptr, kOn), "no path: Auto, nothing saved");
    WritePrivateProfileStringW(L"KMRP Sound", L"Reverb", L"1", ini);
    Check(LoadMode(ini) == kAuto, "no key: Auto");
    for (const int mode : {kOn, kOff, kAuto, kOn}) {
        Check(SaveMode(ini, mode), "saved");
        Check(LoadMode(ini) == mode, "read back as saved");
    }
    wchar_t text[16] = L"";
    GetPrivateProfileStringW(L"KMRP Sound", L"Headphones3D", L"", text, 16, ini);
    Check(!wcscmp(text, L"On"), "written as a word");
    Check(GetPrivateProfileIntW(L"KMRP Sound", L"Reverb", 0, ini) == 1, "the Reverb key is kept");
    WritePrivateProfileStringW(L"KMRP Sound", L"Headphones3D", L"maybe", ini);
    Check(LoadMode(ini) == kAuto, "an unknown saved value is Auto");
    WritePrivateProfileStringW(L"KMRP Sound", L"Headphones3D", L"OFF", ini);
    Check(LoadMode(ini) == kOff, "a saved value in capitals");
    DeleteFileW(ini);
}

// ---- the real OpenAL Soft ---------------------------------------------------------------------

struct Guid {
    unsigned long a;
    unsigned short b, c;
    unsigned char d[8];
};
const Guid kListener = {0xA8FA6882, 0xB476, 0x11D3, {0xBD, 0xB9, 0x00, 0xC0, 0xF0, 0x2D, 0xDF, 0x87}};
const Guid kBuffer = {0xA8FA6881, 0xB476, 0x11D3, {0xBD, 0xB9, 0x00, 0xC0, 0xF0, 0x2D, 0xDF, 0x87}};

template <typename T> T Get(HMODULE dll, const char* name)
{
    return reinterpret_cast<T>(GetProcAddress(dll, name));
}

int Real(const char* path, bool surround)
{
    HMODULE dll = LoadLibraryA(path);
    if (!dll) { std::printf("FAIL: %s did not load (%lu)\n", path, GetLastError()); return 1; }
    const auto alcMakeContextCurrent = Get<char(__cdecl*)(void*)>(dll, "alcMakeContextCurrent");
    const auto alGetProcAddress = Get<void*(__cdecl*)(const char*)>(dll, "alGetProcAddress");
    const auto alGetError = Get<int(__cdecl*)()>(dll, "alGetError");
    const auto alGenBuffers = Get<void(__cdecl*)(int, unsigned*)>(dll, "alGenBuffers");
    const auto alBufferData = Get<void(__cdecl*)(unsigned, int, const void*, int, int)>(dll, "alBufferData");
    const auto alGenSources = Get<void(__cdecl*)(int, unsigned*)>(dll, "alGenSources");
    const auto alSourcei = Get<void(__cdecl*)(unsigned, int, int)>(dll, "alSourcei");
    const auto alSource3f = Get<void(__cdecl*)(unsigned, int, float, float, float)>(dll, "alSource3f");
    const auto alGetSourcei = Get<void(__cdecl*)(unsigned, int, int*)>(dll, "alGetSourcei");
    const auto alSourcePlay = Get<void(__cdecl*)(unsigned)>(dll, "alSourcePlay");
    const auto alDeleteSources = Get<void(__cdecl*)(int, const unsigned*)>(dll, "alDeleteSources");
    const auto alDeleteBuffers = Get<void(__cdecl*)(int, const unsigned*)>(dll, "alDeleteBuffers");
    const auto alIsExtensionPresent = Get<char(__cdecl*)(const char*)>(dll, "alIsExtensionPresent");
    // Filled as K1Miles3D.cpp's FillHrtfApi fills it.
    Api api;
    api.isExtensionPresent = Get<char(__cdecl*)(void*, const char*)>(dll, "alcIsExtensionPresent");
    api.getProcAddress = Get<void*(__cdecl*)(void*, const char*)>(dll, "alcGetProcAddress");
    api.getIntegerv = Get<void(__cdecl*)(void*, int, int, int*)>(dll, "alcGetIntegerv");
    api.getString = Get<const char*(__cdecl*)(void*, int)>(dll, "alcGetString");
    api.openDevice = Get<void*(__cdecl*)(const char*)>(dll, "alcOpenDevice");
    api.closeDevice = Get<char(__cdecl*)(void*)>(dll, "alcCloseDevice");
    api.createContext = Get<void*(__cdecl*)(void*, const int*)>(dll, "alcCreateContext");
    api.destroyContext = Get<void(__cdecl*)(void*)>(dll, "alcDestroyContext");
    if (!api.openDevice || !api.createContext || !api.isExtensionPresent || !api.getProcAddress || !api.getIntegerv ||
        !api.getString || !api.closeDevice || !api.destroyContext) {
        std::printf("FAIL: OpenAL functions missing\n");
        return 1;
    }

    void* device = api.openDevice(nullptr);
    if (!device) { std::printf("FAIL: no OpenAL device (ALSOFT_DRIVERS=null expected)\n"); return 1; }
    // ALC_ALL_DEVICES_SPECIFIER on an open device is its own name (ALC_DEVICE_SPECIFIER would be
    // the library's): the null output's ("OpenAL Soft on No Output" on Windows), so that nothing
    // was played on a real sound device.
    const char* name = api.getString(device, 0x1013 /* ALC_ALL_DEVICES_SPECIFIER */);
    std::printf("device: %s\n", name ? name : "?");
    const std::size_t length = name ? std::strlen(name) : 0;
    Check(length >= 9 && !std::strcmp(name + length - 9, "No Output"), "real: on OpenAL Soft's null output (No Output)");
    char deviceName[256] = "";
    if (name) std::snprintf(deviceName, sizeof deviceName, "%s", name);
    Check(Resolve(api, device), "real: ALC_SOFT_HRTF named");
    Check(api.outputMode, "real: ALC_SOFT_output_mode named");
    Check(api.resetDevice != nullptr, "real: alcResetDeviceSOFT found through alcGetProcAddress");
    const auto reopen = reinterpret_cast<char(__cdecl*)(void*, const char*, const int*)>(
        api.getProcAddress(device, "alcReopenDeviceSOFT"));

    // The probe, as K1Miles3D.cpp runs it before its context: by the device's own name.
    const int sets = DataSets(api, device);
    const Probe probe = ProbeOutput(api, deviceName);
    const Capability capability = Evaluate(true, api, sets, probe);
    std::printf("probe: data sets %d, ran %d, stereo HRTF %d, layout %s: offered %s\n", sets, probe.ran, probe.stereoHrtf,
                OutputName(probe.output), CapabilityName(capability));
    Check(sets >= 1, "real: the built-in HRTF data set counted");
    Check(probe.ran && probe.stereoHrtf && probe.output == STEREO_HRTF_SOFT && capability == kFull,
          surround ? "real 5.1: the probe makes stereo HRTF, everything offered"
                   : "real stereo: the probe makes stereo HRTF, everything offered");

    // Made as K1Miles3D.cpp makes it: Auto asked with the context.
    int request[kAttributes];
    Attributes(kAuto, api.outputMode, request);
    void* context = api.createContext(device, request);
    Check(context && alcMakeContextCurrent(context), "real: context made with the Auto request");
    if (!context) return 1;
    State s = Read(api, device);
    std::printf("Auto at start: %s, output %s\n", StatusName(s.status), OutputName(s.output));
    int sends = 0;
    api.getIntegerv(device, 0x20003 /* ALC_MAX_AUXILIARY_SENDS */, 1, &sends);
    const int startMode = s.output;
    Check(sends >= 4, "real: four sends or more (EAX needs four)");
    if (surround) Check(startMode == SURROUND_5_1_SOFT, "real 5.1: the output is 5.1 at start");

    // EAX and a looping sound, as the game has them.
    Check(alIsExtensionPresent("EAX3.0") != 0, "real: EAX 3");
    using EaxSet = int(__cdecl*)(const Guid*, unsigned, unsigned, void*, unsigned);
    const auto eaxSet = reinterpret_cast<EaxSet>(alGetProcAddress("EAXSet"));
    Check(eaxSet != nullptr, "real: EAXSet");
    if (!eaxSet) return 1;
    unsigned long hall = 8;
    Check(eaxSet(&kListener, 2, 0, &hall, sizeof hall) == 0, "real: EAX room set before any change");
    static short pcm[22050];
    for (int i = 0; i < 22050; ++i) pcm[i] = static_cast<short>(3000 * std::sin(i * 0.05));
    unsigned buffer = 0, source = 0;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, 0x1101 /* MONO16 */, pcm, sizeof pcm, 22050);
    alGenSources(1, &source);
    alSourcei(source, 0x1009 /* BUFFER */, static_cast<int>(buffer));
    alSourcei(source, 0x1007 /* LOOPING */, 1);
    alSource3f(source, 0x1004 /* POSITION */, 2.0f, 0.0f, -1.0f);
    alSourcePlay(source);
    Check(alGetError() == 0, "real: source playing, no error");
    Sleep(100);

    const auto steady = [&](const char* when) {
        int state = 0, bound = 0;
        alGetSourcei(source, 0x1010 /* SOURCE_STATE */, &state);
        alGetSourcei(source, 0x1009 /* BUFFER */, &bound);
        std::string what = std::string("real ") + when + ": the sound still plays its buffer";
        Check(state == 0x1012 /* PLAYING */ && bound == static_cast<int>(buffer), what.c_str());
        long room = -400;
        unsigned long env = 2;
        what = std::string("real ") + when + ": EAX still takes a room and a source's room level";
        Check(eaxSet(&kListener, 2, 0, &env, sizeof env) == 0 && eaxSet(&kBuffer, 7, source, &room, sizeof room) == 0,
              what.c_str());
        int n = 0;
        api.getIntegerv(device, 0x20003, 1, &n);
        what = std::string("real ") + when + ": four sends kept";
        Check(n == sends, what.c_str());
        what = std::string("real ") + when + ": no OpenAL error";
        Check(alGetError() == 0, what.c_str());
    };

    // A second probe while the sound plays: the game's device is not changed by it.
    const State beforeProbe = Read(api, device);
    const Probe again = ProbeOutput(api, deviceName);
    const State afterProbe = Read(api, device);
    Check(again.ran && again.stereoHrtf && afterProbe.enabled == beforeProbe.enabled && afterProbe.output == beforeProbe.output,
          "real: a probe while playing leaves the game's device as it was");
    steady("after a probe");

    // Changes while the sound plays.
    for (const int mode : {kOn, kOff, kAuto, kOn, kAuto, kOff}) {
        const Result r = Apply(api, device, mode);
        std::printf("%s: %s, now %s, output %s%s%s\n", ModeName(mode), OutcomeName(r.outcome), StatusName(r.state.status),
                    OutputName(r.state.output), r.state.name[0] ? ", " : "", r.state.name);
        if (mode == kOn) {
            Check(r.outcome == kApplied && r.state.enabled && r.state.output == STEREO_HRTF_SOFT && r.state.name[0],
                  surround ? "real 5.1: On gives stereo HRTF, a data set named"
                           : "real stereo: On gives stereo HRTF, a data set named");
        } else if (surround) {
            Check(r.outcome == kApplied && !r.state.enabled && r.state.output == SURROUND_5_1_SOFT,
                  "real 5.1: Off and Auto give 5.1 back, HRTF off");
        } else {
            Check(r.outcome == kApplied && !r.state.enabled, "real stereo: Off and Auto (no headphones reported) leave HRTF off");
        }
        Sleep(60);
        steady(ModeName(mode));
    }

    // The device reopened (Windows' default output changed, a device lost): with the request,
    // HRTF stays as chosen; without it, OpenAL Soft falls back to its own choice.
    if (reopen) {
        Check(Apply(api, device, kOn).outcome == kApplied, "real: On again before reopening");
        Attributes(kOn, api.outputMode, request);
        Check(reopen(device, nullptr, request) != 0, "real: reopened with the On request");
        s = Read(api, device);
        Check(s.enabled && s.output == STEREO_HRTF_SOFT, "real: stereo HRTF still on after a reopen with the request");
        Sleep(60);
        steady("after reopen");
        Check(reopen(device, nullptr, nullptr) != 0, "real: reopened without a request");
        s = Read(api, device);
        Check(!s.enabled && (!surround || s.output == SURROUND_5_1_SOFT),
              "real: without the request a reopen drops On (why every reopen carries it)");
        steady("after a bare reopen");
    }

    alDeleteSources(1, &source);
    alDeleteBuffers(1, &buffer);
    alcMakeContextCurrent(nullptr);
    api.destroyContext(context);
    api.closeDevice(device);
    return 0;
}

// The real default output, silently: no source is made, so nothing is heard. What K1Miles3D.cpp
// does at start (the probe, the context with Auto's request), then each mode applied with a reset
// and read back. Not run by the regression suite (it needs a sound device); copied to a file named
// swkotor.exe it shows what Windows and headset software give a program of that name.
int Device(const char* path)
{
    HMODULE dll = LoadLibraryA(path);
    if (!dll) { std::printf("FAIL: %s did not load (%lu)\n", path, GetLastError()); return 1; }
    Api api;
    api.isExtensionPresent = Get<char(__cdecl*)(void*, const char*)>(dll, "alcIsExtensionPresent");
    api.getProcAddress = Get<void*(__cdecl*)(void*, const char*)>(dll, "alcGetProcAddress");
    api.getIntegerv = Get<void(__cdecl*)(void*, int, int, int*)>(dll, "alcGetIntegerv");
    api.getString = Get<const char*(__cdecl*)(void*, int)>(dll, "alcGetString");
    api.openDevice = Get<void*(__cdecl*)(const char*)>(dll, "alcOpenDevice");
    api.closeDevice = Get<char(__cdecl*)(void*)>(dll, "alcCloseDevice");
    api.createContext = Get<void*(__cdecl*)(void*, const int*)>(dll, "alcCreateContext");
    api.destroyContext = Get<void(__cdecl*)(void*)>(dll, "alcDestroyContext");
    void* device = api.openDevice ? api.openDevice(nullptr) : nullptr;
    if (!device) { std::printf("FAIL: no output\n"); return 1; }
    char name[256] = "";
    if (const char* n = api.getString(device, 0x1013)) std::snprintf(name, sizeof name, "%s", n);
    Resolve(api, device);
    const int sets = DataSets(api, device);
    const Probe probe = ProbeOutput(api, name);
    const Capability c = Evaluate(true, api, sets, probe);
    std::printf("output: %s\nALC_SOFT_HRTF %d, ALC_SOFT_output_mode %d, data sets %d\n", name, api.extension, api.outputMode, sets);
    std::printf("probe: ran %d, stereo HRTF %d, layout %s\noffered: %s\n", probe.ran, probe.stereoHrtf, OutputName(probe.output),
                CapabilityName(c));
    int request[kAttributes];
    Attributes(kAuto, api.outputMode, request);
    void* context = api.createContext(device, request);
    if (!context) { std::printf("FAIL: no context\n"); api.closeDevice(device); return 1; }
    State s = Read(api, device);
    std::printf("%-26s now %s, output %s\n", "context with Auto:", StatusName(s.status), OutputName(s.output));
    for (const int saved : {kOn, kOff, kAuto, kOn, kAuto}) {
        const int mode = Effective(saved, c);
        const Result r = Apply(api, device, mode);
        char what[40];
        std::snprintf(what, sizeof what, "%s (in force %s):", ModeName(saved), ModeName(mode));
        std::printf("%-26s %s, now %s, output %s\n", what, OutcomeName(r.outcome), StatusName(r.state.status),
                    OutputName(r.state.output));
    }
    api.destroyContext(context);
    api.closeDevice(device);
    return 0;
}

}  // namespace

int main(int argc, char** argv)
{
    if (argc >= 2 && !std::strcmp(argv[1], "fake")) {
        Requests();
        Stereo();
        SurroundOutputs();
        Capabilities();
        Failures();
        Words();
        Saved();
    } else if (argc >= 3 && !std::strcmp(argv[1], "openal")) {
        if (Real(argv[2], false)) return 1;
    } else if (argc >= 3 && !std::strcmp(argv[1], "openal-surround")) {
        if (Real(argv[2], true)) return 1;
    } else if (argc >= 3 && !std::strcmp(argv[1], "device")) {
        return Device(argv[2]);
    } else {
        std::printf("usage: hrtf-policy.exe fake | openal DLL | openal-surround DLL | device DLL\n");
        return 2;
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
