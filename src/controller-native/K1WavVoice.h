#pragma once
// A voice of KMRP's OpenAL Soft 3D sound given a sound: the WAV image read (K1WavImage.h) into a
// new OpenAL buffer and attached to the voice's source, the old buffer let go first. Moved here
// unchanged from K1Miles3D.cpp (2026-12-07) so that the module and Test-WavVoice.py compile the
// same code; the test runs it on the real soft_oal.dll on OpenAL Soft's null output.
//
// Included where the OpenAL calls are declared: K1Miles3D.cpp includes it after its namespace al
// (the function pointers alGetError, alGenBuffers, alDeleteBuffers, alBufferData, alSourcei,
// alSourcef, alSourceStop and the constants BUFFER, PITCH, LOOPING, FORMAT_*), and the test
// declares the same before including it. A voice V has source, buffer and rate.
#include "K1EngineMemory.h"
#include "K1WavImage.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace kmrp_wav_voice {

template <class V>
void Unload(V& v)
{
    if (!v.source) { v.buffer = 0; return; }
    al::alSourceStop(v.source);
    al::alSourcei(v.source, al::BUFFER, 0);
    if (v.buffer) al::alDeleteBuffers(1, &v.buffer);
    v.buffer = 0;
}

// The file image (K1WavImage.h): PCM, 8 or 16 bit, 1 or 2 channels. The voice's old buffer
// goes first, so a file that cannot be played is silent: the game ignores set_file's result
// and plays the voice anyway, and until 2026-12-07 it then played the voice's last sound
// (docs/audio-audit-1.6.1.md, OA-1). Readable memory is asked of VirtualQuery for the header,
// then for the size the header gives (at most 256 MB).
template <class V>
bool LoadWav(V& v, const unsigned char* b, char (&what)[120])
{
    Unload(v);
    if (!b || !IsReadableK1(b, 12)) { std::snprintf(what, sizeof what, "not readable"); return false; }
    std::uint32_t riff;
    std::memcpy(&riff, b + 4, 4);
    const std::uint64_t want = std::uint64_t{riff} + 8;
    if (want > (256u << 20) || !IsReadableK1(b, static_cast<std::size_t>(want))) {
        std::snprintf(what, sizeof what, "WAV not readable (%u bytes)", riff);
        return false;
    }
    KmrpWavImage w;
    if (!KmrpReadWavImage(b, want, w, what, sizeof what)) return false;
    const int alFormat = w.channels == 1 ? (w.bits == 8 ? al::FORMAT_MONO8 : al::FORMAT_MONO16)
                                         : (w.bits == 8 ? al::FORMAT_STEREO8 : al::FORMAT_STEREO16);
    al::alGetError();   // only this load's errors decide below; an earlier call's are not its
    al::alGenBuffers(1, &v.buffer);
    al::alBufferData(v.buffer, alFormat, w.data, static_cast<int>(w.dataSize), static_cast<int>(w.rate));
    if (al::alGetError()) {   // never attach a buffer OpenAL refused: the voice stays silent
        al::alDeleteBuffers(1, &v.buffer);
        v.buffer = 0;
        return false;
    }
    al::alSourcei(v.source, al::BUFFER, static_cast<int>(v.buffer));
    al::alSourcef(v.source, al::PITCH, 1.0f);
    al::alSourcei(v.source, al::LOOPING, 0);
    v.rate = w.rate;
    return !al::alGetError();
}

}  // namespace kmrp_wav_voice
