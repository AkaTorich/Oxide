// Oxide: a wavetable for an oscillator, held as the instrument would hold it. The instrument's own waves are cycles of
// 8-bit steps, 256 of them at their longest (staircase.h); a wavetable here is a row of such cycles - frames - that an
// oscillator walks through (voice.h: PW sets the place, PWM sweeps it). A frame is taken from any cycle of sound: its
// harmonics under half the steps are kept, the cycle is computed at the 256 step times and written as 8-bit codes, the
// whole table scaled to the converter's span. The upper registers' shorter cycles (128, 64, 32 steps) are made from
// those 256 codes the same way - so the 256 codes of each frame are all a preset has to keep.
// A frame's sound is the staircase of its steps, as every wave of the instrument: FrameTables makes the table of a
// frame (for a cycle length and a band limit) when the oscillator comes to it and keeps the last ones it made.
#pragma once

#include "staircase.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace oxide
{
    class Wavetable
    {
    public:
        static constexpr int kMaxFrames = 256;
        static constexpr int kSteps = staircase::kLargest;

        // From sound: `frames` cycles of `length` samples each, one after the other (more than kMaxFrames: that many
        // of them, evenly taken). Null when there is nothing to take.
        static std::shared_ptr<const Wavetable> fromSamples (const float* samples, int length, int frames, std::string name);
        // From what a preset keeps: the frames' 256 codes, one frame after the other
        static std::shared_ptr<const Wavetable> fromCodes (const std::uint8_t* codes, int frames, std::string name);

        const std::string& name() const             { return name_; }
        int frames() const                          { return frames_; }
        std::uint32_t id() const                    { return id_; }     // no two tables made share one
        // A frame's steps at a cycle length (staircase::pointsOf (size) codes)
        const std::uint8_t* steps (int size, int frame) const
        {
            return codes_[(size_t) size].data() + (size_t) frame * (size_t) staircase::pointsOf (size);
        }
        // Every frame's 256 codes, one frame after the other
        const std::vector<std::uint8_t>& codes() const      { return codes_[(size_t) staircase::kSizes - 1]; }

    private:
        Wavetable() = default;
        void derive();                              // the shorter cycles from the 256 steps

        std::string name_;
        int frames_ = 0;
        std::uint32_t id_ = 0;
        std::array<std::vector<std::uint8_t>, staircase::kSizes> codes_;
    };

    // The tables of the frames an oscillator plays, the audio thread's: the last ones made are kept
    class FrameTables
    {
    public:
        FrameTables();

        // The table of a frame at a cycle length (size) and a band limit (level); made now when it is not kept
        const float* get (const Wavetable& table, int frame, int size, int level, staircase::Scratch& scratch);
        int made() const                            { return made_; }   // tables made so far (for the checks)

    private:
        static constexpr int kKept = 24;
        struct Entry
        {
            std::uint32_t table = 0, used = 0;
            int frame = -1, size = -1, level = -1;
        };

        std::array<Entry, kKept> entries_ {};
        std::vector<float> data_;
        std::uint32_t clock_ = 0;
        int last_[2] { 0, 0 }, made_ = 0;           // the two entries asked for last: looked at first
    };
}
