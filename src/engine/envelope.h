// Oxide: an envelope generator. The instrument's processor computes its two envelopes (its program is not on the
// sheets; the owner's manual, pages 4.9, 4.10 and section 5, says what they do) and writes them into the VCA's CV and
// the filters' cutoff CVs, which the LM13600s' bias pins turn exponential (parts.h). An envelope here is the value
// 0 ... 1 of its CV: a straight line of it is an exponential change of the sound - "the decay and release ... are
// exponential", the filter envelope's attack too. The volume envelope's attack alone is computed so that "the volume
// rises linearly".
//   ATTACK, DECAY, RELEASE: the time of the full change, exponential in the knob (calibration.h). DECAY falls towards
//   SUSTAIN while the gate is on; RELEASE from where it is to zero - "if the release starts at less than the maximum
//   level, the release time is correspondingly shortened".
//   The gate going off in the attack or the decay: "the release phase starts immediately if the output of the envelope
//   generator is below sustain level. If it is above sustain level ... if the release rate is faster, then release
//   takes over immediately but if the decay rate is faster, the output drops to sustain level at the decay rate and
//   then falls to zero at the release rate" (page 5.1).
//   The filter envelope with SUSTAIN at zero: "the release function is sacrificed for a pre-attack DELAY function ...
//   the output of the envelope generator always falls at the DECAY rate whether the gate is on or off" and "if the
//   gate goes off before the delay is over, the attack phase will not start" (pages 4.10, 5.1).
// A trigger starts the attack (or the delay) from where the envelope stands.
#pragma once

#include "calibration.h"

#include <algorithm>
#include <cmath>

namespace oxide
{
    class Envelope
    {
    public:
        enum Stage { kIdle, kDelay, kAttack, kDecay, kRelease };

        // `volume`: the volume envelope (number 1), else the filter envelope (number 2)
        explicit Envelope (bool volume) : volume_ (volume) {}

        static double timeSeconds (double knob, double longest)
        {
            return cal::kTimeShortest * std::pow (longest / cal::kTimeShortest, knob);
        }

        // The knobs, once a block
        void set (double attack, double decay, double sustain, double release, double sampleRate)
        {
            attackStep_ = 1.0 / (timeSeconds (attack, volume_ ? cal::kVolumeAttackLongest : cal::kTimeLongest) * sampleRate);
            decayStep_ = 1.0 / (timeSeconds (decay, cal::kTimeLongest) * sampleRate);
            delayed_ = ! volume_ && sustain < cal::kSustainZero;
            if (delayed_)
            {
                sustain_ = 0.0;
                releaseStep_ = decayStep_;
                delaySamples_ = release * cal::kDelayLongest * sampleRate;
            }
            else
            {
                sustain_ = sustain;
                releaseStep_ = 1.0 / (timeSeconds (release, cal::kTimeLongest) * sampleRate);
            }
        }

        void trigger()
        {
            if (delayed_)
            {
                stage_ = kDelay;
                delayLeft_ = delaySamples_;
            }
            else
                startAttack();
        }

        void gateOff()
        {
            if (stage_ == kDelay || stage_ == kAttack || stage_ == kDecay)
                stage_ = value_ > 0.0 ? kRelease : kIdle;
        }

        void reset()
        {
            value_ = amplitude_ = 0.0;
            stage_ = kIdle;
        }

        Stage stage() const                         { return stage_; }
        bool idle() const                           { return stage_ == kIdle; }
        double value() const                        { return value_; }

        // One sample: the CV's value
        double next()
        {
            switch (stage_)
            {
                case kDelay:
                    value_ = std::max (0.0, value_ - decayStep_);
                    delayLeft_ -= 1.0;
                    if (delayLeft_ <= 0.0)
                        startAttack();
                    break;
                case kAttack:
                    if (volume_)
                    {
                        amplitude_ += attackStep_;
                        if (amplitude_ >= 1.0)
                            finishAttack();
                        else
                            value_ = valueOf (amplitude_);
                    }
                    else
                    {
                        value_ += attackStep_;
                        if (value_ >= 1.0)
                            finishAttack();
                    }
                    break;
                case kDecay:
                    if (value_ > sustain_)
                        value_ = std::max (sustain_, value_ - decayStep_);
                    break;
                case kRelease:
                    value_ -= value_ > sustain_ ? std::max (decayStep_, releaseStep_) : releaseStep_;
                    if (value_ <= 0.0)
                    {
                        value_ = 0.0;
                        stage_ = kIdle;
                    }
                    break;
                case kIdle:
                default:
                    break;
            }
            return value_;
        }

        // The volume envelope as decibels of the VCA's CV (shut at zero)
        double decibels() const
        {
            return value_ > 0.0 ? (value_ - 1.0) * cal::kEnvelopeSpanDb : cal::kVcaOffDb;
        }

    private:
        // The volume envelope: the value of an amplitude (1 the top) and back
        static double valueOf (double amplitude)
        {
            const double value = 1.0 + 20.0 * std::log10 (std::max (amplitude, 1.0e-9)) / cal::kEnvelopeSpanDb;
            return std::max (0.0, value);
        }
        static double amplitudeOf (double value)
        {
            return value > 0.0 ? std::pow (10.0, (value - 1.0) * cal::kEnvelopeSpanDb / 20.0) : 0.0;
        }

        void startAttack()
        {
            stage_ = kAttack;
            if (volume_)
                amplitude_ = amplitudeOf (value_);
        }

        void finishAttack()
        {
            value_ = 1.0;
            stage_ = kDecay;
        }

        bool volume_ = true, delayed_ = false;
        Stage stage_ = kIdle;
        double value_ = 0.0, amplitude_ = 0.0, sustain_ = 1.0;
        double attackStep_ = 1.0, decayStep_ = 1.0, releaseStep_ = 1.0, delaySamples_ = 0.0, delayLeft_ = 0.0;
    };
}
