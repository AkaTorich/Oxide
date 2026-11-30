// Oxide: the LFO (owner's manual, page 4.6), which the processor computes. TRI and SAW (rising) swing both ways, SQR
// one way only ("since it is most useful for trills where you do not want to lose the basic pitch being played"), ENV
// is the filter envelope "instead of an LFO waveform", KBD "the equivalent of keyboard control voltage", R "a sample
// and hold of noise which is renewed at the start of every LFO cycle".
#pragma once

#include "calibration.h"
#include "circuit.h"
#include "settings.h"

#include <cmath>

namespace oxide
{
    class Lfo
    {
    public:
        static double rateHertz (double knob)
        {
            return cal::kLfoSlowest * std::pow (cal::kLfoFastest / cal::kLfoSlowest, knob);
        }

        // `cycles` on; the wave's value. `envelope`: the filter envelope 0 ... 1; `keyboard`: the key's voltage,
        // -1 ... 1 over the keyboard
        double next (int wave, double cycles, double envelope, double keyboard)
        {
            advance (cycles);
            switch (wave)
            {
                case kLfoTri:       return phase_ < 0.5 ? 4.0 * phase_ - 1.0 : 3.0 - 4.0 * phase_;
                case kLfoSaw:       return 2.0 * phase_ - 1.0;
                case kLfoSquare:    return phase_ < 0.5 ? 1.0 : 0.0;
                case kLfoEnv:       return envelope;
                case kLfoKbd:       return keyboard;
                case kLfoRandom:
                default:            return held_;
            }
        }

        // The cycle moves on (also while nothing sounds); a new cycle takes a new random value
        void advance (double cycles)
        {
            phase_ += cycles;
            if (phase_ >= 1.0)
            {
                phase_ -= std::floor (phase_);
                held_ = random_.uniform();
            }
        }

    private:
        double phase_ = 0.0, held_ = 0.0;
        circuit::Random random_ { 7331 };
    };
}
