#include "wavetable.h"

#include <algorithm>
#include <atomic>
#include <cmath>

namespace oxide
{
    namespace
    {
        constexpr double kPi = 3.14159265358979323846;

        // cos and sin of a turn in `length` parts
        struct Turn
        {
            explicit Turn (int length) : cosine ((size_t) length), sine ((size_t) length)
            {
                for (int n = 0; n < length; ++n)
                {
                    cosine[(size_t) n] = std::cos (2.0 * kPi * (double) n / (double) length);
                    sine[(size_t) n] = std::sin (2.0 * kPi * (double) n / (double) length);
                }
            }
            std::vector<double> cosine, sine;
        };

        // Harmonics 1 ... count of a cycle of `length` values: a[h] cos + b[h] sin
        template <typename Value>
        void harmonics (const Value* cycle, int length, const Turn& turn, int count, std::vector<double>& a, std::vector<double>& b)
        {
            for (int h = 1; h <= count; ++h)
            {
                double sumA = 0.0, sumB = 0.0;
                int at = 0;
                for (int n = 0; n < length; ++n)
                {
                    const double v = (double) cycle[n];
                    sumA += v * turn.cosine[(size_t) at];
                    sumB += v * turn.sine[(size_t) at];
                    at += h;
                    if (at >= length)
                        at -= length;
                }
                a[(size_t) h] = 2.0 * sumA / (double) length;
                b[(size_t) h] = 2.0 * sumB / (double) length;
            }
        }

        // The cycle those harmonics make, computed at `points` step times
        void cycleOf (const std::vector<double>& a, const std::vector<double>& b, int count, const Turn& turn, int points, double* out)
        {
            for (int k = 0; k < points; ++k)
            {
                double sum = 0.0;
                int at = 0;
                for (int h = 1; h <= count; ++h)
                {
                    at += k;
                    if (at >= points)
                        at -= points;
                    sum += a[(size_t) h] * turn.cosine[(size_t) at] + b[(size_t) h] * turn.sine[(size_t) at];
                }
                out[k] = sum;
            }
        }

        std::uint32_t nextId()
        {
            static std::atomic<std::uint32_t> count { 0 };
            return ++count;
        }
    }

    std::shared_ptr<const Wavetable> Wavetable::fromSamples (const float* samples, int length, int frames, std::string name)
    {
        if (samples == nullptr || length < 2 || frames < 1)
            return nullptr;
        std::shared_ptr<Wavetable> table (new Wavetable());
        table->name_ = std::move (name);
        table->frames_ = std::min (frames, kMaxFrames);
        table->id_ = nextId();

        // every frame at the 256 step times, from its harmonics under half the steps
        const int count = std::min ((length - 1) / 2, kSteps / 2 - 1);
        const Turn in (length), out (kSteps);
        std::vector<double> a ((size_t) count + 1), b ((size_t) count + 1);
        std::vector<double> cycles ((size_t) table->frames_ * kSteps);
        double peak = 0.0;
        for (int f = 0; f < table->frames_; ++f)
        {
            // more frames than the table holds: evenly taken from the first to the last
            const int source = table->frames_ == frames || table->frames_ < 2 ? f
                             : (int) std::lround ((double) f * (double) (frames - 1) / (double) (table->frames_ - 1));
            harmonics (samples + (size_t) source * (size_t) length, length, in, count, a, b);
            double* cycle = cycles.data() + (size_t) f * kSteps;
            cycleOf (a, b, count, out, kSteps, cycle);
            for (int k = 0; k < kSteps; ++k)
                peak = std::max (peak, std::abs (cycle[k]));
        }
        // the whole table to the converter's span, its 8-bit codes
        const double scale = peak > 1.0e-9 ? 1.0 / peak : 0.0;
        auto& codes = table->codes_[(size_t) staircase::kSizes - 1];
        codes.resize (cycles.size());
        for (size_t i = 0; i < cycles.size(); ++i)
            codes[i] = staircase::codeOf (cycles[i] * scale);
        table->derive();
        return table;
    }

    std::shared_ptr<const Wavetable> Wavetable::fromCodes (const std::uint8_t* codes, int frames, std::string name)
    {
        if (codes == nullptr || frames < 1)
            return nullptr;
        std::shared_ptr<Wavetable> table (new Wavetable());
        table->name_ = std::move (name);
        table->frames_ = std::min (frames, kMaxFrames);
        table->id_ = nextId();
        table->codes_[(size_t) staircase::kSizes - 1].assign (codes, codes + (size_t) table->frames_ * kSteps);
        table->derive();
        return table;
    }

    void Wavetable::derive()
    {
        const Turn in (kSteps);
        const auto& full = codes_[(size_t) staircase::kSizes - 1];
        std::vector<double> a ((size_t) kSteps / 2), b ((size_t) kSteps / 2), cycle ((size_t) kSteps);
        for (int size = 0; size < staircase::kSizes - 1; ++size)
        {
            const int points = staircase::pointsOf (size), count = points / 2 - 1;
            const Turn out (points);
            auto& codes = codes_[(size_t) size];
            codes.resize ((size_t) frames_ * (size_t) points);
            for (int f = 0; f < frames_; ++f)
            {
                harmonics (full.data() + (size_t) f * kSteps, kSteps, in, count, a, b);
                cycleOf (a, b, count, out, points, cycle.data());
                // a code is its value times 127.5 over the middle of the span: the harmonics came out in codes
                for (int k = 0; k < points; ++k)
                    codes[(size_t) f * (size_t) points + (size_t) k] = staircase::codeOf (cycle[(size_t) k] / 127.5);
            }
        }
    }

    // ---- the tables ----

    FrameTables::FrameTables() : data_ ((size_t) kKept * (size_t) staircase::kTableFloats, 0.0f)
    {
    }

    const float* FrameTables::get (const Wavetable& table, int frame, int size, int level, staircase::Scratch& scratch)
    {
        const auto is = [&] (const Entry& e)
        {
            return e.table == table.id() && e.frame == frame && e.size == size && e.level == level;
        };
        const auto take = [this] (int index)
        {
            entries_[(size_t) index].used = ++clock_;
            if (last_[0] != index)
            {
                last_[1] = last_[0];
                last_[0] = index;
            }
            return data_.data() + (size_t) index * (size_t) staircase::kTableFloats;
        };
        if (is (entries_[(size_t) last_[0]]))
            return take (last_[0]);
        if (is (entries_[(size_t) last_[1]]))
            return take (last_[1]);
        int oldest = 0;
        for (int i = 0; i < kKept; ++i)
        {
            if (is (entries_[(size_t) i]))
                return take (i);
            if (entries_[(size_t) i].used < entries_[(size_t) oldest].used)
                oldest = i;
        }

        // not kept: made now in the place of the one asked for longest ago
        auto& entry = entries_[(size_t) oldest];
        entry.table = table.id();
        entry.frame = frame;
        entry.size = size;
        entry.level = level;
        const int points = staircase::pointsOf (size);
        staircase::steps (scratch, table.steps (size, frame), points);
        staircase::spectrum (scratch, points);
        staircase::table (scratch, points, level, data_.data() + (size_t) oldest * (size_t) staircase::kTableFloats);
        ++made_;
        return take (oldest);
    }
}
