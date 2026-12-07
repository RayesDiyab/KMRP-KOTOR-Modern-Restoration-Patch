#pragma once
// Headphones 3D (HRTF) for KMRP's OpenAL Soft 3D sound (docs/eax-openal-soft.md, section 11):
// the player's choice and where it is kept, the request for it, applying it to an open device,
// and reading back what OpenAL Soft really did. Nothing of the game in here, so
// testing/regression/hrtf_policy_harness.cpp runs it on a fake OpenAL (Test-HrtfPolicy.py) and
// on the real soft_oal.dll (Test-HrtfOpenAL.py); K1Miles3D.cpp uses it as the tests do.
//
// What OpenAL Soft 1.25.2 does with the request (alc/alc.cpp UpdateDeviceParams, alc/panning.cpp
// aluInitRenderer, alc/backends/wasapi.cpp):
// - ALC_HRTF_SOFT = ALC_TRUE asks for HRTF, ALC_FALSE refuses it, ALC_DONT_CARE_SOFT leaves it to
//   OpenAL Soft (its own settings, then whether Windows reports headphones). It asks for no
//   layout: the output keeps the one Windows reports, and HRTF needs stereo, so on a surround
//   output it is not used (ALC_HRTF_UNSUPPORTED_FORMAT_SOFT).
// - Windows can report surround for a headset: on the maintainer's Corsair HS80 (2026-12-07) a
//   program named swkotor.exe, and only one so named, is given a 7.1 mix format (8 channels, mask
//   0x63F), by headset software offering virtual surround to games; any other name gets stereo.
//   ALC_HRTF_SOFT = ALC_TRUE alone then gives 7.1 and no HRTF.
// - So On also asks for the layout: ALC_OUTPUT_MODE_SOFT = ALC_STEREO_HRTF_SOFT
//   (ALC_SOFT_output_mode) makes OpenAL Soft request a stereo stream from WASAPI, which the
//   shared-mode engine accepted on that headset at context creation, through alcResetDeviceSOFT
//   and through alcReopenDeviceSOFT (measured with a silent probe named swkotor.exe).
// - Auto and Off ask for no layout. Each request is worked out afresh (the layout asked for, or
//   the device's own), so after On they give the device's own layout back: measured, 7.1 again on
//   the HS80, and 5.1 kept on OpenAL Soft's null output set to 5.1.
// A request is never taken for the result: ALC_HRTF_SOFT read back says whether HRTF is on,
// ALC_HRTF_STATUS_SOFT why not, ALC_OUTPUT_MODE_SOFT what layout the output has.
//
// A change while the game runs resets the device (alcResetDeviceSOFT): the backend stops, the
// output is set up again and mixing goes on; sources, buffers, their play state and the effect
// slots (EAX's reverb) stay. The attributes not given keep their values (source counts, sends).
// The same request goes with every later reopen of the device (a lost device, Windows' default
// output changed), or the reopen would fall back to Auto.
#include <windows.h>

#include <cstddef>
#include <cstdio>
#include <cstring>

namespace kmrp_hrtf {

enum Mode { kAuto = 0, kOn = 1, kOff = 2, kModes = 3 };

constexpr int ALC_FALSE_ = 0, ALC_TRUE_ = 1;
constexpr int HRTF_SOFT = 0x1992, DONT_CARE_SOFT = 0x0002, HRTF_STATUS_SOFT = 0x1993,
              HRTF_SPECIFIER_SOFT = 0x1995;
constexpr int STATUS_DISABLED = 0, STATUS_ENABLED = 1, STATUS_DENIED = 2, STATUS_REQUIRED = 3,
              STATUS_HEADPHONES_DETECTED = 4, STATUS_UNSUPPORTED_FORMAT = 5;
// ALC_SOFT_output_mode (include/AL/alext.h, 1.25.2).
constexpr int OUTPUT_MODE_SOFT = 0x19AC, ANY_SOFT = 0x19AD, MONO_SOFT = 0x1500, STEREO_SOFT = 0x1501,
              STEREO_BASIC_SOFT = 0x19AE, STEREO_UHJ_SOFT = 0x19AF, STEREO_HRTF_SOFT = 0x19B2,
              QUAD_SOFT = 0x1503, SURROUND_5_1_SOFT = 0x1504, SURROUND_6_1_SOFT = 0x1505,
              SURROUND_7_1_SOFT = 0x1506;

inline const char* ModeName(int mode)
{
    return mode == kOn ? "On" : mode == kOff ? "Off" : "Auto";
}

// The saved text back to a mode; anything else (missing, misspelt, an old value) is Auto.
inline int ModeFromText(const char* text)
{
    if (!text) return kAuto;
    if (!_stricmp(text, "On")) return kOn;
    if (!_stricmp(text, "Off")) return kOff;
    return kAuto;
}

// The attribute list asking for MODE, zero-ended: given at context creation, at a reset and at
// every reopen of the device. On asks for stereo HRTF output as well when the device has
// ALC_SOFT_output_mode (OUTPUT_MODE); Auto and Off never ask for a layout.
constexpr int kAttributes = 5;
inline void Attributes(int mode, bool outputMode, int (&out)[kAttributes])
{
    int n = 0;
    out[n++] = HRTF_SOFT;
    out[n++] = mode == kOn ? ALC_TRUE_ : mode == kOff ? ALC_FALSE_ : DONT_CARE_SOFT;
    if (mode == kOn && outputMode) {
        out[n++] = OUTPUT_MODE_SOFT;
        out[n++] = STEREO_HRTF_SOFT;
    }
    while (n < kAttributes) out[n++] = 0;
}

// Kept in swkotor.ini, [KMRP Sound] Headphones3D = Auto, On or Off, beside KMRP's Reverb.
constexpr wchar_t kSection[] = L"KMRP Sound";
constexpr wchar_t kKey[] = L"Headphones3D";

inline int LoadMode(const wchar_t* ini)
{
    if (!ini) return kAuto;
    wchar_t wide[16] = L"";
    GetPrivateProfileStringW(kSection, kKey, L"Auto", wide, 16, ini);
    char text[16] = "";
    for (int i = 0; i < 15 && wide[i]; ++i) text[i] = wide[i] < 128 ? static_cast<char>(wide[i]) : '?';
    return ModeFromText(text);
}

inline bool SaveMode(const wchar_t* ini, int mode)
{
    if (!ini) return false;
    const wchar_t* const text = mode == kOn ? L"On" : mode == kOff ? L"Off" : L"Auto";
    return WritePrivateProfileStringW(kSection, kKey, text, ini) != 0;
}

// The OpenAL calls this needs (all __cdecl, as OpenAL's are on Windows). resetDevice is filled by
// Resolve from the extension, never taken from the DLL's exports.
struct Api {
    char (__cdecl* isExtensionPresent)(void* device, const char* name) = nullptr;
    void* (__cdecl* getProcAddress)(void* device, const char* name) = nullptr;
    void (__cdecl* getIntegerv)(void* device, int param, int size, int* values) = nullptr;
    const char* (__cdecl* getString)(void* device, int param) = nullptr;   // may stay null
    char (__cdecl* resetDevice)(void* device, const int* attributes) = nullptr;
    // For the probe (ProbeOutput) only; without them nothing is probed.
    void* (__cdecl* openDevice)(const char* name) = nullptr;
    char (__cdecl* closeDevice)(void* device) = nullptr;
    void* (__cdecl* createContext)(void* device, const int* attributes) = nullptr;
    void (__cdecl* destroyContext)(void* context) = nullptr;
    bool extension = false;    // ALC_SOFT_HRTF named by this device
    bool outputMode = false;   // ALC_SOFT_output_mode named by this device
};

// Asked once a device is open: both are device extensions (asked of no device, OpenAL Soft
// 1.25.2 names neither, measured). True when ALC_SOFT_HRTF is there; resetDevice stays null when
// the extension (or its alcResetDeviceSOFT) is missing.
inline bool Resolve(Api& api, void* device)
{
    api.resetDevice = nullptr;
    api.extension = api.isExtensionPresent && api.isExtensionPresent(device, "ALC_SOFT_HRTF") != 0;
    api.outputMode = api.extension && api.isExtensionPresent(device, "ALC_SOFT_output_mode") != 0;
    if (api.extension && api.getProcAddress)
        api.resetDevice = reinterpret_cast<char(__cdecl*)(void*, const int*)>(api.getProcAddress(device, "alcResetDeviceSOFT"));
    return api.extension;
}

struct State {
    bool supported = false;   // ALC_SOFT_HRTF there: the rest was read
    bool enabled = false;     // ALC_HRTF_SOFT read back
    int status = STATUS_DISABLED;
    int output = 0;           // ALC_OUTPUT_MODE_SOFT read back, 0 when the device cannot say
    char name[64] = "";       // the HRTF data set in use, when on
};

inline State Read(const Api& api, void* device)
{
    State s;
    s.supported = api.extension;
    if (!s.supported || !api.getIntegerv || !device) return s;
    int enabled = 0, status = STATUS_DISABLED, output = 0;
    api.getIntegerv(device, HRTF_SOFT, 1, &enabled);
    api.getIntegerv(device, HRTF_STATUS_SOFT, 1, &status);
    if (api.outputMode) api.getIntegerv(device, OUTPUT_MODE_SOFT, 1, &output);
    s.enabled = enabled != 0;
    s.status = status;
    s.output = output;
    if (s.enabled && api.getString) {
        const char* name = api.getString(device, HRTF_SPECIFIER_SOFT);
        if (name) std::snprintf(s.name, sizeof s.name, "%s", name);
    }
    return s;
}

// A layout of more speakers than two, read back.
inline bool Surround(int output)
{
    return output == QUAD_SOFT || output == SURROUND_5_1_SOFT || output == SURROUND_6_1_SOFT ||
           output == SURROUND_7_1_SOFT;
}

inline const char* OutputName(int output)
{
    switch (output) {
    case 0: return "not reported";
    case MONO_SOFT: return "mono";
    case STEREO_SOFT: return "stereo";
    case STEREO_BASIC_SOFT: return "stereo";
    case STEREO_UHJ_SOFT: return "stereo (UHJ)";
    case STEREO_HRTF_SOFT: return "stereo HRTF";
    case QUAD_SOFT: return "quad";
    case SURROUND_5_1_SOFT: return "5.1";
    case SURROUND_6_1_SOFT: return "6.1";
    case SURROUND_7_1_SOFT: return "7.1";
    default: return "other";
    }
}

// ---- What this output can do, and so which choices are offered -------------------------------
//
// Probed, never inferred from the layout Windows reports (a 7.1 headset can still take stereo HRTF
// when asked): a second device opened on the same output, a context made on it with On's request,
// what OpenAL Soft gave read back, both closed again. No source is made, so nothing is heard, and
// the game's own device is not reset. Run when KMRP's device opens and when its output changes.
constexpr int NUM_HRTF_SPECIFIERS_SOFT = 0x1994;

struct Probe {
    bool ran = false;          // the probe device and its context were made
    bool stereoHrtf = false;   // On's request gave HRTF on (in stereo HRTF, when the device says)
    int output = 0;            // the layout it gave
};

inline Probe ProbeOutput(const Api& api, const char* deviceName)
{
    Probe p;
    if (!api.extension || !api.openDevice || !api.closeDevice || !api.createContext || !api.destroyContext ||
        !api.getIntegerv)
        return p;
    void* const device = api.openDevice(deviceName);
    if (!device) return p;
    int attributes[kAttributes];
    Attributes(kOn, api.outputMode, attributes);
    if (void* const context = api.createContext(device, attributes)) {
        p.ran = true;
        int enabled = 0;
        api.getIntegerv(device, HRTF_SOFT, 1, &enabled);
        if (api.outputMode) api.getIntegerv(device, OUTPUT_MODE_SOFT, 1, &p.output);
        p.stereoHrtf = enabled != 0 && (!api.outputMode || p.output == STEREO_HRTF_SOFT);
        api.destroyContext(context);
    }
    api.closeDevice(device);
    return p;
}

// The number of HRTF data sets this device can use (0: HRTF can never turn on, not even in Auto).
inline int DataSets(const Api& api, void* device)
{
    if (!api.extension || !api.getIntegerv || !device) return 0;
    int sets = 0;
    api.getIntegerv(device, NUM_HRTF_SPECIFIERS_SOFT, 1, &sets);
    return sets;
}

enum Capability {
    kHidden = 0,        // KMRP's OpenAL Soft is not open: the row is not shown
    kUnavailable = 1,   // no ALC_SOFT_HRTF, or no HRTF data: the row is shown greyed
    kAutoOff = 2,       // HRTF there, but stereo HRTF could not be made on this output: Auto, Off
    kFull = 3,          // stereo HRTF made on this output: Auto, On, Off
};

inline Capability Evaluate(bool backend, const Api& api, int dataSets, const Probe& p)
{
    if (!backend) return kHidden;
    if (!api.extension || dataSets <= 0) return kUnavailable;
    return p.ran && p.stereoHrtf ? kFull : kAutoOff;
}

inline const char* CapabilityName(Capability c)
{
    switch (c) {
    case kHidden: return "hidden (KMRP's OpenAL Soft is not open)";
    case kUnavailable: return "unavailable";
    case kAutoOff: return "Auto and Off (stereo HRTF could not be made on this output)";
    case kFull: return "Auto, On and Off";
    }
    return "?";
}

// Whether MODE may be chosen under C.
inline bool Offered(int mode, Capability c)
{
    if (c == kFull) return mode >= kAuto && mode < kModes;
    if (c == kAutoOff) return mode == kAuto || mode == kOff;
    return false;
}

// The mode in force for the player's SAVED one under C: a saved On that this output cannot give
// runs as Auto, and stays saved (swkotor.ini is not written), so it comes back with an output that
// can.
inline int Effective(int saved, Capability c)
{
    if (saved == kOn && c != kFull) return kAuto;
    return saved == kOn || saved == kOff ? saved : kAuto;
}

// Whether STATE is what MODE asked for: On wants HRTF on (on a stereo HRTF output, when the device
// says), Off wants it off, Auto takes either.
inline bool Honoured(int mode, const State& s)
{
    if (!s.supported) return false;
    if (mode == kOn) return s.enabled && (!s.output || s.output == STEREO_HRTF_SOFT);
    if (mode == kOff) return !s.enabled;
    return true;
}

enum Outcome {
    kApplied,        // reset done, and the state read back is what was asked for
    kNotHonoured,    // reset done, but OpenAL Soft did otherwise (surround output, denied)
    kUnsupported,    // no ALC_SOFT_HRTF: nothing asked
    kNoReset,        // ALC_SOFT_HRTF but no alcResetDeviceSOFT: kept for the next start
    kResetFailed,    // alcResetDeviceSOFT said no; the state read back is what the device has now
};

struct Result {
    Outcome outcome = kUnsupported;
    State state;
};

// MODE applied to the open DEVICE now. Never assumes: the state is read back after the reset.
inline Result Apply(const Api& api, void* device, int mode)
{
    Result r;
    if (!api.extension || !device) { r.state = Read(api, device); r.outcome = kUnsupported; return r; }
    if (!api.resetDevice) { r.state = Read(api, device); r.outcome = kNoReset; return r; }
    int attributes[kAttributes];
    Attributes(mode, api.outputMode, attributes);
    const bool reset = api.resetDevice(device, attributes) != 0;
    r.state = Read(api, device);
    r.outcome = !reset ? kResetFailed : Honoured(mode, r.state) ? kApplied : kNotHonoured;
    return r;
}

// OpenAL Soft 1.25.2 sets only DISABLED, ENABLED and UNSUPPORTED_FORMAT (alc/panning.cpp); the
// other values are older versions'.
inline const char* StatusName(int status)
{
    switch (status) {
    case STATUS_DISABLED: return "off";
    case STATUS_ENABLED: return "on";
    case STATUS_DENIED: return "off (denied by OpenAL Soft's settings)";
    case STATUS_REQUIRED: return "on (asked for)";
    case STATUS_HEADPHONES_DETECTED: return "on (headphones reported)";
    case STATUS_UNSUPPORTED_FORMAT: return "off (the output is not stereo)";
    default: return "unknown";
    }
}

inline const char* OutcomeName(Outcome o)
{
    switch (o) {
    case kApplied: return "applied";
    case kNotHonoured: return "asked for, not given";
    case kUnsupported: return "not supported by this OpenAL";
    case kNoReset: return "kept for the next start (no alcResetDeviceSOFT)";
    case kResetFailed: return "the device reset failed";
    }
    return "?";
}

inline void Sentence(int mode, const State& s, bool onOffered, char* out, std::size_t size);

// As Sentence for the mode in force (EFFECTIVE) under C, then: when the player's SAVED choice is
// On but this output cannot give it, that it is kept and comes back; when RESTART (chosen in the
// game, but this OpenAL Soft has no alcResetDeviceSOFT), that the choice waits for the next start.
inline void Sentence(int effective, int saved, Capability c, const State& s, bool restart, char* out, std::size_t size)
{
    if (c == kUnavailable) {
        std::snprintf(out, size, "Right now: not available (OpenAL Soft has no HRTF for this output).");
        return;
    }
    Sentence(effective, s, c == kFull, out, size);
    std::size_t used = std::strlen(out);
    if (saved == kOn && effective != kOn && used + 1 < size) {
        std::snprintf(out + used, size - used, " Your choice On is kept: this output could not be set to stereo HRTF, "
                                               "so Auto is used until it can.");
        used = std::strlen(out);
    }
    if (restart && used + 1 < size)
        std::snprintf(out + used, size - used, " Your choice is saved and takes effect when the game starts again.");
}

// The words under the row's description: what the sound is doing now under MODE, in the
// player's terms. ONOFFERED: On can be chosen on this output.
inline void Sentence(int mode, const State& s, bool onOffered, char* out, std::size_t size)
{
    if (!s.supported) { std::snprintf(out, size, "Right now: not available (this OpenAL Soft has no HRTF)."); return; }
    if (s.enabled) {
        std::snprintf(out, size, mode == kAuto ? "Right now: on, in stereo (OpenAL Soft chose it: headphones, or its own settings)."
                                               : "Right now: on, in stereo for headphones.");
        return;
    }
    if (Surround(s.output)) {
        if (mode == kOn)
            std::snprintf(out, size, "Right now: off. Stereo was asked for, but the output would only take %s.",
                          OutputName(s.output));
        else
            std::snprintf(out, size, "Right now: off. The output is %s and is kept as it is.%s", OutputName(s.output),
                          onOffered ? " Headset software with virtual surround can report this for headphones too; "
                                      "on headphones, choose On."
                                    : "");
        return;
    }
    if (s.status == STATUS_UNSUPPORTED_FORMAT) {
        std::snprintf(out, size, "Right now: off. The output is surround (5.1, 7.1) or mono, which HRTF cannot use.");
        return;
    }
    if (s.status == STATUS_DENIED) { std::snprintf(out, size, "Right now: off. OpenAL Soft's settings file (alsoft.ini) forbids it."); return; }
    std::snprintf(out, size, mode == kAuto ? "Right now: off (OpenAL Soft chose it: the output is not reported as headphones)."
                                           : "Right now: off.");
}

}  // namespace kmrp_hrtf
