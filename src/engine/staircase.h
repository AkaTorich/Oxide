// Oxide: how a wave's table is made from the cycle the instrument's processor computes. A cycle is a row of steps,
// each an 8-bit code of the DAC, held until the next; such a staircase has every harmonic of its pitch: harmonic m is
// the steps' own (discrete) spectrum at m mod N - N the steps in a cycle - times the hold's sin(x) / x and its
// half-step delay, x = pi m / N. A table is exactly that, cut off at a band limit (one table for every octave of
// pitch), so the steps' sound is there and the folding of a digital model is not.
// Used by the fixed waves (waveforms.h, made once), by the waves built from harmonics (wave_memory.h, made while the
// instrument plays, a slice at a time) and by the frames of a loaded wavetable (wavetable.h, a table made when the
// oscillator comes to it): nothing here allocates once a Scratch is made.
#pragma once

#include <complex>
#include <cstdint>
#include <vector>

namespace oxide::staircase
{
    constexpr int kLength = 4096;                   // a table's points (one more repeats the first)
    constexpr int kTop = 1024;                      // the most harmonics a table holds
    constexpr int kLevels = 11;                     // band limits: kTop, kTop / 2, ... 1 harmonics
    constexpr int kSizes = 4;                       // steps a cycle: 32, 64, 128, 256
    constexpr int kLargest = 256;
    constexpr int kTableFloats = kLength + 1;
    constexpr int kSetFloats = kSizes * kLevels * kTableFloats;    // the tables of one wave

    using Complex = std::complex<double>;

    // The working room for making tables, made once
    struct Scratch
    {
        Scratch();
        std::vector<Complex> bins, turns, own;
        std::vector<double> steps;
    };

    inline int pointsOf (int size)                  { return 32 << size; }
    inline int sizeOf (int points)                  { return points <= 32 ? 0 : (points <= 64 ? 1 : (points <= 128 ? 2 : 3)); }

    // A wave's table in a set of tables
    inline int offsetOf (int size, int level)       { return (size * kLevels + level) * kTableFloats; }

    // The 8-bit code of a value -1 ... 1, back as -1 ... 1
    double quantise (double value);
    // The code itself, 0 ... 255, and its value
    inline std::uint8_t codeOf (double value)
    {
        const double v = value < -1.0 ? -1.0 : (value > 1.0 ? 1.0 : value);
        return (std::uint8_t) (int) ((v + 1.0) * 127.5 + 0.5);
    }
    inline double valueOf (std::uint8_t code)        { return ((double) code - 127.5) / 127.5; }
    // A cycle's 8-bit codes (points of them) into scratch.steps
    void steps (Scratch& scratch, const std::uint8_t* codes, int points);

    // The steps' own spectrum: scratch.steps (points of them) into scratch.own
    void spectrum (Scratch& scratch, int points);
    // One table of the staircase whose spectrum is in scratch.own, with at most kTop >> level harmonics
    void table (Scratch& scratch, int points, int level, float* out);
}
