// Oxide: small pieces of circuit arithmetic shared by the voice's parts: a fast tanh (an OTA's input pair), a fast
// 2^x (the exponential bias of the OTAs, the pitch), tan for the filter's coefficients, a coupling capacitor, a small
// random number generator (the noise, the LFO's random steps).
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

namespace oxide::circuit
{
    // tanh to about 1e-6 (Lambert's continued fraction to the seventh order), flat at +-1 beyond its reach
    inline double tanh (double x)
    {
        if (x > 4.97)
            return 1.0;
        if (x < -4.97)
            return -1.0;
        const double x2 = x * x;
        return x * (135135.0 + x2 * (17325.0 + x2 * (378.0 + x2))) / (135135.0 + x2 * (62370.0 + x2 * (3150.0 + x2 * 28.0)));
    }

    // 2^x to about 2e-7 of itself: the whole octaves exactly (written straight into the number's exponent), the rest
    // by a polynomial (|x| below 1000)
    inline double exp2 (double x)
    {
        const double whole = std::floor (x);
        const double f = x - whole;
        const double p = 1.0 + f * (0.6931471806 + f * (0.2402265070 + f * (0.0555041087 + f * (0.0096181291
                       + f * (0.0013333558 + f * 0.0001540353)))));
        const std::uint64_t bits = (std::uint64_t) ((std::int64_t) whole + 1023) << 52;
        double octave;
        std::memcpy (&octave, &bits, sizeof (octave));
        return p * octave;
    }

    // tan for the filter's coefficients, to about 1e-5 below 1.1 (a frequency under a third of the rate)
    inline double tan (double x)
    {
        const double x2 = x * x;
        return x * (945.0 - x2 * (105.0 - x2)) / (945.0 - x2 * (420.0 - x2 * 15.0));
    }

    // A small random number generator: the same numbers from the same seed
    struct Random
    {
        std::uint32_t state = 1;

        explicit Random (std::uint32_t seed = 1) : state (seed * 2654435761u + 12345u) {}
        double uniform()                            // -1 ... 1
        {
            state = state * 1664525u + 1013904223u;
            return (double) (state >> 8) / (double) (1u << 24) * 2.0 - 1.0;
        }
        double normal()                             // about a standard normal (the sum of four uniforms)
        {
            return (uniform() + uniform() + uniform() + uniform()) * 0.8660254;
        }
    };

    // A coupling capacitor into a resistor: a first-order high-pass
    struct Coupling
    {
        double a = 1.0, last = 0.0, y = 0.0;

        void set (double resistance, double capacitance, double sampleRate)
        {
            const double rc = resistance * capacitance;
            a = rc / (rc + 1.0 / sampleRate);
        }
        void reset()                    { last = y = 0.0; }
        double operator() (double x)
        {
            y = a * (y + x - last);
            last = x;
            return y;
        }
    };
}
