#include "waveforms.h"

#include "circuit.h"

#include <algorithm>
#include <cmath>

namespace oxide
{
    namespace
    {
        double fraction (double x)                  { return x - std::floor (x); }
        double square (double phase)                { return fraction (phase) < 0.5 ? 1.0 : -1.0; }
        double rising (double phase)                { return 2.0 * fraction (phase) - 1.0; }
        double pulse (double phase, double width)   { return fraction (phase) < width ? 1.0 : -1.0; }

        // A cycle's steps into scratch.steps, -1 ... 1: the DAC's 8-bit codes about their middle (the ramp the pulses
        // are made of is exact)
        void stepsOf (int shape, int points, std::vector<double>& steps)
        {
            // the RANDOM wave: one row of codes for the longest cycle, taken at every so many for the shorter ones
            static const std::vector<double> randomCodes = []
            {
                std::vector<double> codes ((size_t) staircase::kLargest);
                circuit::Random random (1983);
                for (auto& code : codes)
                    code = random.uniform();
                return codes;
            }();

            std::vector<double> raw ((size_t) points);
            for (int n = 0; n < points; ++n)
            {
                const double x = (double) n / (double) points;
                double v = 0.0;
                switch (shape)
                {
                    case Waveforms::kTriangle:
                        v = 1.0 - std::abs (1.0 - 2.0 * ((double) n + 0.5) / (double) points);
                        v = 2.0 * v - 1.0;
                        break;
                    case Waveforms::kSawtooth:      v = 2.0 * (double) n / (double) (points - 1) - 1.0; break;
                    case Waveforms::kSquare:        v = n < points / 2 ? 1.0 : -1.0; break;
                    case Waveforms::kRamp:          v = 2.0 * (double) n / (double) (points - 1) - 1.0; break;
                    case Waveforms::kOrgan:
                        // six octaves of square waves, the instrument's organ stops
                        for (int octave = 0; octave < 6; ++octave)
                            v += square ((double) (1 << octave) * x);
                        break;
                    case Waveforms::kHarpsichord:
                        // the sawtooth, and high components over it
                        v = rising (x) + 0.45 * rising (4.0 * x) + 0.3 * rising (7.0 * x);
                        break;
                    case Waveforms::kStrongLead:
                        // three pulses: the fundamental's, and narrower ones on its octave and twelfth
                        v = pulse (x, 0.3) + 0.7 * pulse (2.0 * x + 0.25, 0.2) + 0.5 * pulse (3.0 * x, 0.1);
                        break;
                    case Waveforms::kDoublePulse:
                        // two narrow pulses a cycle, unevenly spaced: the comb of their spectrum rings
                        v = (x < 0.1 || (x >= 0.3 && x < 0.4)) ? 1.0 : -1.0;
                        break;
                    case Waveforms::kRandom:
                    default:
                        v = randomCodes[(size_t) (n * (staircase::kLargest / points))];
                        break;
                }
                raw[(size_t) n] = v;
            }
            if (shape == Waveforms::kRamp)
            {
                std::copy (raw.begin(), raw.end(), steps.begin());
                return;
            }
            // scaled to the DAC's whole span, then its 8-bit codes
            double peak = 0.0;
            for (const double v : raw)
                peak = std::max (peak, std::abs (v));
            for (int n = 0; n < points; ++n)
                steps[(size_t) n] = staircase::quantise (peak > 0.0 ? raw[(size_t) n] / peak : 0.0);
        }
    }

    const Waveforms& Waveforms::get()
    {
        static const Waveforms waves;
        return waves;
    }

    int Waveforms::levelFor (double increment, double limit)
    {
        const double fits = limit / (increment > 1.0e-9 ? increment : 1.0e-9);
        int level = 0;
        for (double top = kTop; top > fits && level < kLevels - 1; top *= 0.5)
            ++level;
        return level;
    }

    const float* Waveforms::table (Shape shape, int points, int level) const
    {
        return data_.data() + (size_t) shape * staircase::kSetFloats + staircase::offsetOf (staircase::sizeOf (points), level);
    }

    Waveforms::Waveforms()
    {
        data_.assign ((size_t) kNumShapes * staircase::kSetFloats, 0.0f);
        staircase::Scratch scratch;
        for (int shape = 0; shape < kNumShapes; ++shape)
            for (int size = 0; size < staircase::kSizes; ++size)
            {
                const int points = staircase::pointsOf (size);
                stepsOf (shape, points, scratch.steps);
                staircase::spectrum (scratch, points);
                for (int level = 0; level < kLevels; ++level)
                    staircase::table (scratch, points, level,
                                      data_.data() + (size_t) shape * staircase::kSetFloats + staircase::offsetOf (size, level));
            }
    }
}
