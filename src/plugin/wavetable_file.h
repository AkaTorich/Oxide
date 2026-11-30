// Oxide: wavetables from WAV files, and as a preset keeps them.
// A WAV of any usual make is read: RIFF, RIFX (big-endian) and RF64; PCM of 8, 16, 24 or 32 bits, floats of 32 or 64
// bits, A-law and mu-law, plain or "extensible"; of several channels the first is taken. How long a frame (one cycle)
// is comes, in this order, from: the length asked for; the wavetable makers' own marks in the file - "clm " (Serum,
// Vital and the many that follow them), "srge" (Surge), "uhWT" (u-he), evenly set cue points, a single loop of "smpl";
// and, with none of them, from the file's length: a multiple of 2048 is cut into frames of 2048, else of 1024, 512 or
// 256; a short file of any other length is one cycle (the single-cycle waves of 600 samples and the like); a long one
// is cut into frames of 2048. A file of more frames than a table holds gives that many of them, evenly taken.
// The frames become the instrument's 8-bit steps (engine/wavetable.h); a preset keeps those: <Wavetable osc="1"
// name="..." frames="64"> with the frames' codes, gzipped, in base64.
#pragma once

#include "engine/wavetable.h"

#include <juce_core/juce_core.h>

#include <memory>

namespace oxide
{
    // How long a frame is taken to be
    constexpr int kFrameFromFile = 0;               // found as said above
    constexpr int kFrameWholeFile = -1;             // the whole file is one cycle

    struct WavetableRead
    {
        std::shared_ptr<const Wavetable> table;     // null: not read, `error` says why
        int frameLength = 0, framesInFile = 0;
        juce::String error;
    };
    WavetableRead readWavetableFile (const juce::File& file, int frameLength = kFrameFromFile);
    // The same from a WAV file's bytes
    WavetableRead readWavetable (const void* data, size_t size, const juce::String& name, int frameLength = kFrameFromFile);

    std::unique_ptr<juce::XmlElement> wavetableXml (const Wavetable& table, int which);
    // The table of a <Wavetable> (null: unreadable) and the oscillator it is for (0, 1)
    std::shared_ptr<const Wavetable> wavetableFromXml (const juce::XmlElement& xml, int& which);
    constexpr const char* kWavetableTag = "Wavetable";
}
