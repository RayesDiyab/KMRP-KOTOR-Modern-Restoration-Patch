// A WAV file image read for OpenAL Soft (K1Miles3D.cpp, LoadWav): its format and its data, or
// why it cannot be played. No engine and no OpenAL here, so a harness can feed it any bytes
// (testing/regression/wav_image_harness.cpp; docs/audio-audit-1.6.1.md, OA-1 to OA-3).
//
// What reaches it: the game's file image after the engine's own decoding. CResWave
// (0x005DF230) turns "BMU V1.0" MP3 and IMA ADPCM (format 0x11) into PCM, and skips the 470-byte
// header some files carry; anything else is passed on as it is (a mod's file included). Every
// 3D sound of the game is PCM (all 1,928 WAVs of sounds.bif and 970 of streamsounds read,
// 2026-12-07), and the engine refuses a 3D sound that is not mono.
//
// Taken: PCM (format 1, or WAVE_FORMAT_EXTENSIBLE 0xFFFE whose subformat is PCM), 8 or 16 bit,
// 1 or 2 channels, a rate of 1 to 384,000 Hz, at least one whole frame. The data is cut to whole
// frames, as OpenAL Soft refuses any other length (AL_INVALID_VALUE). Every read is inside
// `size` bytes, and the chunk walk cannot run backwards or stand still.
#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>

struct KmrpWavImage {
    std::uint16_t format = 0, channels = 0, bits = 0;
    std::uint32_t rate = 0;
    const unsigned char* data = nullptr;
    std::uint32_t dataSize = 0;   // whole frames only
};

// Reads IMAGE, of which `available` bytes may be read (the RIFF header's own size + 8, as far as
// the caller could check it). True when OpenAL can take it; WHAT says what it is either way.
inline bool KmrpReadWavImage(const unsigned char* b, std::uint64_t available, KmrpWavImage& out, char* what,
                             std::size_t whatSize)
{
    out = KmrpWavImage{};
    const auto say = [&](const char* text) { if (what && whatSize) std::snprintf(what, whatSize, "%s", text); };
    if (!b || available < 12 || std::memcmp(b, "RIFF", 4) || std::memcmp(b + 8, "WAVE", 4)) {
        say("not a WAV");
        return false;
    }
    std::uint32_t riff;
    std::memcpy(&riff, b + 4, 4);
    const std::uint64_t end = (std::uint64_t{riff} + 8 < available) ? std::uint64_t{riff} + 8 : available;
    bool fmt = false;
    std::uint16_t validBits = 0;
    for (std::uint64_t at = 12; at + 8 <= end;) {
        std::uint32_t chunk;
        std::memcpy(&chunk, b + at + 4, 4);
        const std::uint64_t body = at + 8;
        const std::uint64_t inside = end - body;   // bytes of this chunk that can be read
        if (!std::memcmp(b + at, "fmt ", 4) && chunk >= 16 && inside >= 16) {
            fmt = true;
            std::memcpy(&out.format, b + body, 2);
            std::memcpy(&out.channels, b + body + 2, 2);
            std::memcpy(&out.rate, b + body + 4, 4);
            std::memcpy(&out.bits, b + body + 14, 2);
            // WAVE_FORMAT_EXTENSIBLE: cbSize >= 22, then valid bits, the channel mask and the
            // subformat GUID, whose first two bytes are the plain format (1 for PCM).
            std::uint16_t extra = 0;
            if (out.format == 0xFFFE && chunk >= 40 && inside >= 40) {
                std::memcpy(&extra, b + body + 16, 2);
                if (extra >= 22) {
                    std::memcpy(&validBits, b + body + 18, 2);
                    std::uint16_t sub;
                    std::memcpy(&sub, b + body + 24, 2);
                    if (sub == 1 && (validBits == 0 || validBits == out.bits)) out.format = 1;
                }
            }
        } else if (!std::memcmp(b + at, "data", 4) && !out.data) {
            out.data = b + body;
            out.dataSize = static_cast<std::uint32_t>(chunk < inside ? chunk : inside);
        }
        const std::uint64_t next = body + std::uint64_t{chunk} + (chunk & 1u);
        if (next <= at) break;   // cannot happen in 64 bits; kept so the walk always moves on
        at = next;
    }
    const unsigned frame = static_cast<unsigned>(out.channels) * (out.bits / 8u);
    if (frame) out.dataSize -= out.dataSize % frame;
    if (what && whatSize)
        std::snprintf(what, whatSize, "WAV format %u, %u ch, %u Hz, %u bit, %u bytes", out.format, out.channels, out.rate,
                      out.bits, out.dataSize);
    return fmt && out.format == 1 && out.data && out.rate >= 1 && out.rate <= 384000 &&
           (out.bits == 8 || out.bits == 16) && (out.channels == 1 || out.channels == 2) && out.dataSize >= frame;
}
