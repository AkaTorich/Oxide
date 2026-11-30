// Oxide: the oscillators' fixed waves as the instrument makes them (its oscillators are digital - owner's manual,
// page 1.2: "DCOs"; sheet 3: one 8-bit DAC, held for each oscillator): the waves of the WAVEFORM switches - TRI, SAW (a
// rising ramp), SQR from their 8-bit codes, the exact ramp the pulses (PW, PWM) are made of - and the five PRE-SET
// special waveforms (section 9, keys -3 ... -7):
//   FULL ORGAN    "square wave signals in 6 octaves"
//   HARPSICHORD   "sawtooth plus additional high frequency components"
//   STRONG LEAD   "a complex pulse waveform with a powerful percussive sound"
//   DOUBLE PULSE  "with a slightly 'ringing' sound"
//   RANDOM        key -7 since software version 6: "a 'random' waveform which contains very high levels of high
//                 harmonics. It is most effective in the lower octave registers" (the earlier TRIPLE PULSE)
// The manual describes the special waves; their cycles here are this model's, computed at the register's number of
// steps as the processor would (so the high octaves of FULL ORGAN fold away on the top registers). Every wave is a set
// of staircase tables (staircase.h), made once for all the copies of the plugin.
#pragma once

#include "staircase.h"

#include <vector>

namespace oxide
{
    class Waveforms
    {
    public:
        enum Shape
        {
            kTriangle, kSawtooth, kSquare, kRamp,
            kOrgan, kHarpsichord, kStrongLead, kDoublePulse, kRandom,
            kNumShapes
        };
        static constexpr int kLength = staircase::kLength;
        static constexpr int kTop = staircase::kTop;
        static constexpr int kLevels = staircase::kLevels;

        static const Waveforms& get();

        // The table of a shape at `points` steps a cycle, with at most kTop >> level harmonics
        const float* table (Shape shape, int points, int level) const;
        // The level whose highest harmonic stays under `limit` cycles a sample at `increment` cycles a sample
        static int levelFor (double increment, double limit);

    private:
        Waveforms();

        std::vector<float> data_;
    };
}
