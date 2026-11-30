// Oxide: one digital oscillator: its phase runs through a table of Waveforms (the staircase of its 8-bit steps, cut
// off where the voice's rate would fold it back). A pulse is the ramp minus the ramp a pulse's width behind it - in
// whole steps of the cycle, as the DAC's steps allow. Between two frames of a wavetable it plays both tables, mixed by
// how far it stands from the first. The voice sets the table, the width and the band limit once a control tick.
#pragma once

#include "waveforms.h"

namespace oxide
{
    class Oscillator
    {
    public:
        void reset (double phase = 0.0)             { phase_ = phase - (double) (long long) phase; }

        // A plain wave from its table
        void plain (const float* table)
        {
            table_ = table;
            other_ = nullptr;
            pulse_ = false;
        }
        // A pulse low for `low` of the cycle's `points` steps, from the ramp's table
        void pulse (const float* ramp, int low, int points)
        {
            table_ = ramp;
            other_ = nullptr;
            pulse_ = true;
            shift_ = (double) low / (double) points;
            scale_ = (double) (points - 1) / (double) points;     // the exact ramp's two levels 2 apart
        }
        // Between two frames of a wavetable: `mix` 0 the first, 1 the second
        void between (const float* first, const float* second, double mix)
        {
            table_ = first;
            other_ = mix > 0.0 && second != first ? second : nullptr;
            mix_ = mix;
            pulse_ = false;
        }
        void silent()                               { table_ = nullptr; }

        // One sample, -1 ... 1; `increment` cycles a sample
        double next (double increment)
        {
            double out = 0.0;
            if (table_ != nullptr)
            {
                out = read (table_, phase_);
                if (pulse_)
                {
                    double behind = phase_ - shift_;
                    if (behind < 0.0)
                        behind += 1.0;
                    out = scale_ * (out - read (table_, behind));
                }
                else if (other_ != nullptr)
                    out += mix_ * (read (other_, phase_) - out);
            }
            phase_ += increment;
            if (phase_ >= 1.0)
                phase_ -= 1.0;
            return out;
        }

    private:
        static double read (const float* table, double phase)
        {
            const double x = phase * (double) Waveforms::kLength;
            const int i = (int) x;
            const double f = x - (double) i;
            return (double) table[i] + f * (double) (table[i + 1] - table[i]);
        }

        const float* table_ = nullptr;
        const float* other_ = nullptr;
        bool pulse_ = false;
        double phase_ = 0.0, shift_ = 0.5, scale_ = 1.0, mix_ = 0.0;
    };
}
