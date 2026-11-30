// Oxide: the waves the player builds from harmonics (owner's manual, section 9): the "edit" waveform and the five
// PROGRAMMABLE waveforms it can be stored into (keys -8 ... -12).
//   A wave is the sum of harmonics 1 ... 24, sine waves; harmonic h goes in at 1 / h of the fundamental's level each
//   time it is inserted, up to h times ("until its level matches that of the fundamental"), and is deleted the same
//   way. The processor computes the sum at the register's number of steps, scales it to the DAC's span and writes its
//   8-bit codes - so here (staircase.h).
//   Building takes time on the instrument ("there will be a short delay while the edit waveform is installed; the
//   OCTAVE DISPLAY blinks"): here a wave's tables are made a slice at a time, one slice for every block of the
//   host's, about a tenth of a second for a wave, while the oscillator plays on what it played before.
// Three sets of tables are kept: what each oscillator plays and the one being built.
// The memory is the audio thread's; its text (for the project) is read and set by the engine under its lock.
#pragma once

#include "staircase.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace oxide
{
    class WaveMemory
    {
    public:
        static constexpr int kHarmonics = 24;
        static constexpr int kProgrammable = 5;
        static constexpr int kEdit = kProgrammable;         // the edit wave's place after the programmable ones
        using Counts = std::array<std::uint8_t, kHarmonics>;

        WaveMemory();

        // The edit wave: a harmonic (1 ... 24) inserted or deleted once more; cleared; stored into programmable
        // place 1 ... 5
        void insert (int harmonic);
        void erase (int harmonic);
        void clearEdit();
        void store (int place);
        const Counts& counts (int wave) const       { return counts_[(size_t) wave]; }

        // What an oscillator (0, 1) plays of wave `wave` (0 ... 4 programmable, kEdit the edit wave): the tables of
        // its newest content once they are made, else of what it played before (null: nothing yet). Starts the
        // building when needed.
        const float* want (int oscillator, int wave);
        // The same without starting anything: the tables the oscillator plays now (null: none)
        const float* current (int oscillator) const;
        // Starts building a wave's newest content when it is not made yet (an oscillator chose it, nothing sounds)
        void prepare (int wave);
        void leave (int oscillator)                 { playing_[(size_t) oscillator] = -1; }
        // One slice of the building
        void work();
        bool building() const                       { return building_ >= 0; }

        // The memory as text: "wave 1 1:1 3:2" a line for each programmable wave, "edit ..." for the edit wave
        std::string text() const;
        void setText (const std::string& text);

    private:
        struct Slot
        {
            std::vector<float> tables;
            int wave = -1;
            std::uint32_t version = 0;
            bool ready = false;
        };

        int slotOf (int wave, std::uint32_t version) const;     // a ready slot with that content, or -1
        void start (int wave);
        void steps (const Counts& counts, int points);

        std::array<Counts, kProgrammable + 1> counts_ {};
        std::array<std::uint32_t, kProgrammable + 1> versions_ {};
        std::array<Slot, 3> slots_;
        std::array<int, 2> playing_ { -1, -1 };                 // the slot each oscillator plays
        staircase::Scratch scratch_;
        Counts buildCounts_ {};
        int building_ = -1, buildSlice_ = 0;                    // the slot being built and how far it is
    };
}
