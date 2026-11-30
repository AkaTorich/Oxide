#include "wave_memory.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace oxide
{
    namespace
    {
        constexpr double kPi = 3.14159265358979323846;
        // a size's slices: its spectrum, then its levels
        constexpr int kSlicesPerSize = 1 + staircase::kLevels;

        // What the programmable places hold before anything is stored ("even if the PROGRAMMABLE waveform locations
        // have not been programmed, there will probably be something interesting there"): harmonic, times inserted
        struct Start
        {
            int harmonic, times;
        };
        const std::vector<Start> kStarting[WaveMemory::kProgrammable] = {
            // -8: bell-like, the low orders
            { { 1, 1 }, { 2, 1 }, { 3, 2 }, { 5, 3 }, { 7, 4 }, { 9, 3 } },
            // -9: "ring-mod", a few neighbours and no fundamental
            { { 5, 5 }, { 6, 6 }, { 7, 7 } },
            // -10: gaps in the spectrum, as the manual's example
            { { 1, 1 }, { 2, 2 }, { 3, 3 }, { 9, 4 }, { 10, 4 }, { 11, 4 }, { 22, 10 }, { 23, 10 }, { 24, 10 } },
            // -11: hollow, the odd ones
            { { 1, 1 }, { 3, 2 }, { 5, 3 }, { 7, 4 }, { 9, 5 }, { 11, 6 }, { 13, 7 } },
            // -12: a random choice, high ones loud
            { { 1, 1 }, { 4, 3 }, { 6, 2 }, { 11, 8 }, { 13, 9 }, { 17, 10 }, { 19, 12 }, { 21, 14 } },
        };
    }

    WaveMemory::WaveMemory()
    {
        for (auto& slot : slots_)
            slot.tables.assign ((size_t) staircase::kSetFloats, 0.0f);
        for (int wave = 0; wave < kProgrammable; ++wave)
            for (const auto& start : kStarting[wave])
                counts_[(size_t) wave][(size_t) start.harmonic - 1] = (std::uint8_t) start.times;
        // the edit wave starts as the fundamental alone
        counts_[(size_t) kEdit][0] = 1;
    }

    // ---- the edit wave ----

    void WaveMemory::insert (int harmonic)
    {
        if (harmonic < 1 || harmonic > kHarmonics)
            return;
        auto& count = counts_[(size_t) kEdit][(size_t) harmonic - 1];
        if (count < harmonic)
        {
            ++count;
            ++versions_[(size_t) kEdit];
        }
    }

    void WaveMemory::erase (int harmonic)
    {
        if (harmonic < 1 || harmonic > kHarmonics)
            return;
        auto& count = counts_[(size_t) kEdit][(size_t) harmonic - 1];
        if (count > 0)
        {
            --count;
            ++versions_[(size_t) kEdit];
        }
    }

    void WaveMemory::clearEdit()
    {
        counts_[(size_t) kEdit].fill (0);
        ++versions_[(size_t) kEdit];
    }

    void WaveMemory::store (int place)
    {
        if (place < 1 || place > kProgrammable)
            return;
        counts_[(size_t) place - 1] = counts_[(size_t) kEdit];
        ++versions_[(size_t) place - 1];
    }

    // ---- the tables ----

    int WaveMemory::slotOf (int wave, std::uint32_t version) const
    {
        for (int s = 0; s < (int) slots_.size(); ++s)
            if (slots_[(size_t) s].ready && slots_[(size_t) s].wave == wave && slots_[(size_t) s].version == version)
                return s;
        return -1;
    }

    const float* WaveMemory::current (int oscillator) const
    {
        const int slot = playing_[(size_t) oscillator];
        return slot >= 0 ? slots_[(size_t) slot].tables.data() : nullptr;
    }

    const float* WaveMemory::want (int oscillator, int wave)
    {
        if (wave < 0 || wave > kEdit)
            return nullptr;
        const int ready = slotOf (wave, versions_[(size_t) wave]);
        if (ready >= 0)
        {
            playing_[(size_t) oscillator] = ready;
            return slots_[(size_t) ready].tables.data();
        }
        // being built: on with what it played; nothing built: start, if the builder is free
        prepare (wave);
        return current (oscillator);
    }

    void WaveMemory::prepare (int wave)
    {
        if (wave < 0 || wave > kEdit || building_ >= 0 || slotOf (wave, versions_[(size_t) wave]) >= 0)
            return;
        start (wave);
    }

    void WaveMemory::start (int wave)
    {
        // a slot neither oscillator plays
        int free = -1;
        for (int s = 0; s < (int) slots_.size() && free < 0; ++s)
            if (s != playing_[0] && s != playing_[1])
                free = s;
        if (free < 0)
            return;
        auto& slot = slots_[(size_t) free];
        slot.wave = wave;
        slot.version = versions_[(size_t) wave];
        slot.ready = false;
        buildCounts_ = counts_[(size_t) wave];
        building_ = free;
        buildSlice_ = 0;
    }

    void WaveMemory::steps (const Counts& counts, int points)
    {
        // the harmonics' sines at the register's steps, scaled to the DAC's span, its 8-bit codes
        auto& out = scratch_.steps;
        double peak = 0.0;
        for (int n = 0; n < points; ++n)
        {
            double sum = 0.0;
            for (int h = 1; h <= kHarmonics; ++h)
                if (const int times = counts[(size_t) h - 1]; times > 0)
                    sum += (double) times / (double) h * std::sin (2.0 * kPi * (double) h * (double) n / (double) points);
            out[(size_t) n] = sum;
            peak = std::max (peak, std::abs (sum));
        }
        for (int n = 0; n < points; ++n)
            out[(size_t) n] = staircase::quantise (peak > 1.0e-9 ? out[(size_t) n] / peak : 0.0);
    }

    void WaveMemory::work()
    {
        if (building_ < 0)
            return;
        auto& slot = slots_[(size_t) building_];
        const int size = buildSlice_ / kSlicesPerSize, part = buildSlice_ % kSlicesPerSize;
        const int points = staircase::pointsOf (size);
        if (part == 0)
        {
            steps (buildCounts_, points);
            staircase::spectrum (scratch_, points);
        }
        else
            staircase::table (scratch_, points, part - 1, slot.tables.data() + staircase::offsetOf (size, part - 1));
        if (++buildSlice_ >= staircase::kSizes * kSlicesPerSize)
        {
            slot.ready = true;
            building_ = -1;
        }
    }

    // ---- the memory as text ----

    std::string WaveMemory::text() const
    {
        std::string out;
        for (int wave = 0; wave <= kEdit; ++wave)
        {
            out += wave == kEdit ? std::string ("edit") : "wave " + std::to_string (wave + 1);
            for (int h = 1; h <= kHarmonics; ++h)
                if (const int times = counts_[(size_t) wave][(size_t) h - 1]; times > 0)
                    out += " " + std::to_string (h) + ":" + std::to_string (times);
            out += "\n";
        }
        return out;
    }

    void WaveMemory::setText (const std::string& text)
    {
        std::istringstream lines (text);
        std::string line;
        while (std::getline (lines, line))
        {
            std::istringstream words (line);
            std::string first;
            if (! (words >> first))
                continue;
            int wave = -1;
            if (first == "edit")
                wave = kEdit;
            else if (first == "wave")
            {
                int number = 0;
                words >> number;
                wave = number >= 1 && number <= kProgrammable ? number - 1 : -1;
            }
            if (wave < 0)
                continue;
            Counts counts {};
            std::string word;
            while (words >> word)
            {
                const auto colon = word.find (':');
                if (colon == std::string::npos)
                    continue;
                const int h = std::atoi (word.substr (0, colon).c_str()), times = std::atoi (word.substr (colon + 1).c_str());
                if (h >= 1 && h <= kHarmonics)
                    counts[(size_t) h - 1] = (std::uint8_t) std::clamp (times, 0, h);
            }
            counts_[(size_t) wave] = counts;
            ++versions_[(size_t) wave];
        }
    }
}
