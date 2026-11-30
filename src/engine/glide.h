// Oxide: GLIDE (owner's manual, page 4.4), one for each oscillator's key. TYPE: N "standard portamento or smooth
// glide", AUTO "allows glide only if the last key played is still down", GLISS "causes the glide to go in semi-tone
// jumps"; FIX N, FIX A, FIX G the same, but "the glide time over any stretch across the keyboard is always the same".
// TIME "from instant to 6 seconds PER OCTAVE for glide types 1-3, from instant to 1 second OVER ANY NOTE SPAN for glide
// types 4-6"; the knob's square, so the short times are easy to set.
#pragma once

#include "calibration.h"
#include "settings.h"

#include <cmath>

namespace oxide
{
    class Glide
    {
    public:
        // A key takes effect: glide to it, or jump. `legato`: another key was held as it was played.
        void start (double target, int type, double knob, bool legato, double sampleRate)
        {
            target_ = target;
            fixed_ = type >= kGlideFixNormal;
            gliss_ = type == kGlideGliss || type == kGlideFixGliss;
            const bool onlyLegato = type == kGlideAuto || type == kGlideFixAuto;
            const double samples = seconds (knob) * sampleRate;
            if (! started_ || samples < 1.0 || (onlyLegato && ! legato))
            {
                now_ = target_;
                step_ = 0.0;
                started_ = true;
                return;
            }
            // types 1-3: an octave in the knob's time; types 4-6: the whole way in it
            step_ = fixed_ ? std::abs (target_ - now_) / samples : 12.0 / samples;
        }

        // The knob turned while it glides: types 1-3 take the new rate
        void setTime (double knob, double sampleRate)
        {
            if (! fixed_ && step_ > 0.0)
            {
                const double samples = seconds (knob) * sampleRate;
                step_ = samples < 1.0 ? 1.0e9 : 12.0 / samples;
            }
        }

        void advance (int samples)
        {
            if (now_ == target_)
                return;
            const double move = step_ * (double) samples;
            if (std::abs (target_ - now_) <= move)
                now_ = target_;
            else
                now_ += target_ > now_ ? move : -move;
        }

        // The key's pitch now, in semitones (MIDI numbers)
        double value() const                        { return gliss_ ? std::round (now_) : now_; }

    private:
        double seconds (double knob) const
        {
            return (fixed_ ? cal::kGlideFixed : cal::kGlidePerOctave) * knob * knob;
        }

        double now_ = 60.0, target_ = 60.0, step_ = 0.0;
        bool fixed_ = false, gliss_ = false, started_ = false;
    };
}
