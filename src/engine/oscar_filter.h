// Oxide: one section of the filter board (sheet 4: OscarVCFA0802.gif, the VCF and VCA as Osamu Hoshuyama redrew the
// hand-drawn sheet). Two of them in a row are the instrument's filter; the TYPE switch takes the low-pass or the
// high-pass of each (the 4053s SW1, SW2):
//   - a summing amp (TL084 / TL074, 33K in its feedback) takes the input - 68K from each oscillator into the first
//     section, the first section's output through 33K into the second, each behind 2.2 uF - the section's low-pass
//     back through 33K, the resonance OTA's current and the diodes' current; its output is the high-pass;
//   - two LM13600 integrators, each fed through 33K onto 330R into its + input: the input pair sees a hundredth of the
//     signal, so its tanh bends at about 5.2 V. 1 nF on each output, the chip's Darlington after it: the first gives
//     the band-pass, the second the low-pass. Both are biased from the section's cutoff CV;
//   - the band-pass' node: the band-pass through 33K onto 270K (into the first integrator's input), 22K over 330R (into
//     the resonance OTA, an LM13600 biased from the Q CV) and two silicon diodes back to back into the summing amp's
//     input. The resonance OTA's current damps the section: the more current, the less resonance. The 270K feeds a
//     little of the band-pass into the first integrator the other way, so with the resonance current low the section
//     rings on by itself ("in the extreme (Q almost fully clockwise), the filters actually oscillate at their cut-off
//     frequencies", owner's manual, page 4.8). The diodes hold how loud it sings: once the node passes their knee
//     they pour the band-pass into the summing amp.
//   The board runs on +-5 V: the summing amp runs out of room at about 3.5 V, the integrators' capacitors at about
//   3.8 V (calibration.h) - what FILTER DRIVE drives into.
//
// The solution is the one Polaris uses (after Vital's state-variable filter, by Matt Tytel): the integrators
// trapezoidal ("state + g * input", g = tan(pi f / fs), f the integrators' own frequency - here the section's natural
// frequency too, the low-pass coming back at unity), the loop solved every sample for the band-pass by Newton's
// method from where the linear loop would put it. The node with its diodes depends on the band-pass alone: it is
// solved once, for every band-pass voltage, into a table (BandNode).
#pragma once

#include "calibration.h"
#include "circuit.h"
#include "parts.h"

#include <array>
#include <cmath>

namespace oxide
{
    // The band-pass' node: for a band-pass voltage, the node's voltage and the diodes' current, solved once
    class BandNode
    {
    public:
        static const BandNode& get();

        // The node's share of the band-pass while the diodes do not pass: 33K onto 270K and 22K + 330R
        static constexpr double kConductance = 1.0 / parts::kNodeSeries + 1.0 / parts::kNodeLeak
                                             + 1.0 / (parts::kResonanceSeries + parts::kResonanceShunt);
        static constexpr double kShare = (1.0 / parts::kNodeSeries) / kConductance;

        // The node's volts and the diodes' amps for a band-pass of `b` volts, and how much each moves with it
        void at (double b, double& volts, double& dVolts, double& amps, double& dAmps) const
        {
            double x = (b + kSpan) * kScale;
            x = x < 0.0 ? 0.0 : (x > (double) kPoints - 1.0e-6 ? (double) kPoints - 1.0e-6 : x);
            const int i = (int) x;
            const double f = x - (double) i;
            const double v0 = volts_[(size_t) i], v1 = volts_[(size_t) i + 1];
            const double a0 = amps_[(size_t) i], a1 = amps_[(size_t) i + 1];
            volts = v0 + f * (v1 - v0);
            amps = a0 + f * (a1 - a0);
            dVolts = (v1 - v0) * kScale;
            dAmps = (a1 - a0) * kScale;
        }

    private:
        BandNode();

        static constexpr int kPoints = 4096;
        static constexpr double kSpan = 16.0;                   // volts of band-pass each way
        static constexpr double kScale = (double) kPoints / (2.0 * kSpan);
        std::array<double, kPoints + 1> volts_ {}, amps_ {};
    };

    class FilterSection
    {
    public:
        // The first integrator's input: 33K from the summing amp, 270K from the node, 330R to ground. Its input pair
        // sees this share of the summing amp's output, and the node's volts count this much against it.
        static constexpr double kInput1 = 1.0 / (1.0 / parts::kOtaSeries + 1.0 / parts::kNodeLeak + 1.0 / parts::kOtaShunt);
        static constexpr double kShare1 = kInput1 / parts::kOtaSeries;
        static constexpr double kLeak = parts::kOtaSeries / parts::kNodeLeak;
        // The second's: the band-pass through 33K onto 330R
        static constexpr double kShare2 = parts::kOtaShunt / (parts::kOtaSeries + parts::kOtaShunt);
        // The volts at which the integrators' tanh bends, as the summing amp's and the band-pass' volts
        static constexpr double kVolts1 = 2.0 * parts::kThermalVolts / kShare1;
        static constexpr double kVolts2 = 2.0 * parts::kThermalVolts / kShare2;
        // The resonance OTA's input behind 22K / 330R: the node's volts at which its tanh bends
        static constexpr double kResonanceVolts = 2.0 * parts::kThermalVolts
                                                * (parts::kResonanceSeries + parts::kResonanceShunt) / parts::kResonanceShunt;
        // The resonance current at which a section sings by itself: where the 270K's feedback outweighs the OTA
        static constexpr double kSingingCurrent = kLeak * kResonanceVolts / parts::kSumFeedback;

        void reset()
        {
            s1_ = s2_ = 0.0;
            hp_ = bp_ = lp_ = 0.0;
        }

        // One sample. `in`: what the section's inputs put on the summing amp's output, volts (an oscillator's volts
        // times -33K / 68K); `g`: tan (pi f / fs) of its integrators; `resonance`: the resonance OTA's bias, amps.
        void process (double in, double g, double resonance)
        {
            const BandNode& node = BandNode::get();
            constexpr double feedback = parts::kSumFeedback;                        // amps into the summing amp's volts
            constexpr double lowPassGain = parts::kSumFeedback / parts::kSumLowPass;
            // the band-pass where the linear loop would put it: the diodes shut, every tanh straight
            const double k = (feedback * resonance / kResonanceVolts - kLeak) * BandNode::kShare;
            double b = (s1_ + g * (in - lowPassGain * s2_)) / (1.0 + g * k + lowPassGain * g * g);

            double t1 = 0.0, t2 = 0.0, h = 0.0;
            for (int step = 0;; ++step)
            {
                double v, dv, id, did;
                node.at (b, v, dv, id, did);
                t2 = circuit::tanh (b / kVolts2);
                const double lp = s2_ + g * kVolts2 * t2;
                const double tq = circuit::tanh (v / kResonanceVolts);
                const double ideal = in - feedback * (resonance * tq + id) - lowPassGain * lp;
                double dRoom = 1.0;
                h = room (ideal, dRoom);
                const double x = h + kLeak * v;
                t1 = circuit::tanh (x / kVolts1);
                if (step == kSteps)
                    break;
                // how the first integrator's output misses the band-pass, and how that moves with it
                const double dIdeal = -feedback * (resonance * (1.0 - tq * tq) / kResonanceVolts * dv + did)
                                    - lowPassGain * g * (1.0 - t2 * t2);
                const double error = s1_ + g * kVolts1 * t1 - b;
                const double slope = g * (1.0 - t1 * t1) * (dRoom * dIdeal + kLeak * dv) - 1.0;
                b -= error / slope;
            }

            // the integrators' outputs at the solution and their new states, within their capacitors' swing
            const double u1 = g * kVolts1 * t1, u2 = g * kVolts2 * t2;
            hp_ = h;
            bp_ = s1_ + u1;
            lp_ = s2_ + u2;
            s1_ = swing (bp_ + u1);
            s2_ = swing (lp_ + u2);
        }

        double highPass() const                     { return hp_; }
        double bandPass() const                     { return bp_; }
        double lowPass() const                      { return lp_; }

    private:
        static constexpr int kSteps = 2;

        // The summing amp's output: straight up to the knee, then running out of room towards its swing
        static double room (double x, double& slope)
        {
            constexpr double knee = cal::kOpAmpKnee * cal::kOpAmpSwing, span = cal::kOpAmpSwing - knee;
            const double size = std::abs (x);
            if (size <= knee)
            {
                slope = 1.0;
                return x;
            }
            const double t = circuit::tanh ((size - knee) / span);
            slope = 1.0 - t * t;
            return std::copysign (knee + span * t, x);
        }

        static double swing (double x)
        {
            return x > cal::kIntegratorSwing ? cal::kIntegratorSwing : (x < -cal::kIntegratorSwing ? -cal::kIntegratorSwing : x);
        }

        double s1_ = 0.0, s2_ = 0.0, hp_ = 0.0, bp_ = 0.0, lp_ = 0.0;
    };
}
