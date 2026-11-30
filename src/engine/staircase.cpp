#include "staircase.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace oxide::staircase
{
    namespace
    {
        constexpr double kPi = 3.14159265358979323846;

        // A transform in place, without the 1 / n; `turns` holds e^(2 pi i k / kLength) for k < kLength / 2, taken
        // at the stride a shorter length needs; `inverse` false: the forward one (the conjugate turns)
        void fft (Complex* a, int n, const std::vector<Complex>& turns, bool inverse)
        {
            for (int i = 1, j = 0; i < n; ++i)
            {
                int bit = n >> 1;
                for (; (j & bit) != 0; bit >>= 1)
                    j ^= bit;
                j ^= bit;
                if (i < j)
                    std::swap (a[i], a[j]);
            }
            for (int length = 2; length <= n; length <<= 1)
            {
                const int stride = kLength / length;
                for (int i = 0; i < n; i += length)
                    for (int k = 0; k < length / 2; ++k)
                    {
                        const Complex turn = inverse ? turns[(size_t) (k * stride)] : std::conj (turns[(size_t) (k * stride)]);
                        const Complex u = a[i + k], v = a[i + k + length / 2] * turn;
                        a[i + k] = u + v;
                        a[i + k + length / 2] = u - v;
                    }
            }
        }

        // What the hold does to harmonic m of a cycle of `points` steps: sin(x) / x, the half-step delay, and the
        // 1 / points of the steps' spectrum; made once for each of the instrument's cycle lengths
        Complex holdOf (int m, int points)
        {
            const double x = kPi * (double) m / (double) points;
            return std::polar (std::sin (x) / x / (double) points, -x);
        }

        const std::vector<Complex>& holds (int size)
        {
            static const std::array<std::vector<Complex>, kSizes> all = []
            {
                std::array<std::vector<Complex>, kSizes> made;
                for (int s = 0; s < kSizes; ++s)
                {
                    made[(size_t) s].resize ((size_t) kTop + 1);
                    for (int m = 1; m <= kTop; ++m)
                        made[(size_t) s][(size_t) m] = holdOf (m, pointsOf (s));
                }
                return made;
            }();
            return all[(size_t) size];
        }
    }

    Scratch::Scratch()
        : bins ((size_t) kLength), turns ((size_t) kLength / 2), own ((size_t) kLargest), steps ((size_t) kLargest)
    {
        for (size_t k = 0; k < turns.size(); ++k)
            turns[k] = std::polar (1.0, 2.0 * kPi * (double) k / (double) kLength);
    }

    double quantise (double value)
    {
        const double code = std::round ((std::clamp (value, -1.0, 1.0) + 1.0) * 127.5);
        return (code - 127.5) / 127.5;
    }

    void steps (Scratch& scratch, const std::uint8_t* codes, int points)
    {
        for (int n = 0; n < points; ++n)
            scratch.steps[(size_t) n] = valueOf (codes[n]);
    }

    void spectrum (Scratch& scratch, int points)
    {
        for (int n = 0; n < points; ++n)
            scratch.own[(size_t) n] = scratch.steps[(size_t) n];
        fft (scratch.own.data(), points, scratch.turns, false);
    }

    void table (Scratch& scratch, int points, int level, float* out)
    {
        // the staircase's harmonics up to the level's limit: the steps' spectrum, the hold's sin(x) / x and its
        // half-step delay
        auto& bins = scratch.bins;
        std::fill (bins.begin(), bins.end(), Complex (0.0));
        const int top = kTop >> level;
        const bool known = pointsOf (sizeOf (points)) == points;
        const std::vector<Complex>* hold = known ? &holds (sizeOf (points)) : nullptr;
        for (int m = 1; m <= top; ++m)
        {
            const Complex harmonic = scratch.own[(size_t) (m % points)] * (hold != nullptr ? (*hold)[(size_t) m] : holdOf (m, points));
            bins[(size_t) m] = harmonic;
            bins[(size_t) (kLength - m)] = std::conj (harmonic);
        }
        fft (bins.data(), kLength, scratch.turns, true);
        for (int i = 0; i < kLength; ++i)
            out[i] = (float) bins[(size_t) i].real();
        out[kLength] = out[0];
    }
}
