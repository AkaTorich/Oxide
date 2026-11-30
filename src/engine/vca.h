// Oxide: the VCA of the filter board and the output stage (sheet 4). The filter's output comes through C9 (2.2 uF)
// and R41 (33K) onto R44 (330R) - the LM13600's input pair sees a hundredth of it, C10 (4.7 nF) across the pair - and
// the OTA's current, its bias times the tanh of the pair, goes into U1 (TL084) with R55 (3.3K): the output.
// The bias is exponential, as the filters' are: the VCA CV through R64 (1K) onto C14 (2.2 uF), a Darlington, R61 (1K)
// onto R62 (150R) to the reference line; the bias pin's two junctions take 2 kT/q for every e of current, so the CV
// counts 45.6 mV a decibel. D3 across R64 passes when the CV rises a junction's voltage over C14: the gain goes up at
// once, comes down over C14's 2.2 ms. The CV here is in decibels below the top (cal::kVcaTop).
#pragma once

#include "calibration.h"
#include "circuit.h"
#include "parts.h"

#include <cmath>

namespace oxide
{
    class Vca
    {
    public:
        // The CV's volts a decibel at the Darlington: 2 kT/q for every e at the pin, (1K + 150R) / 150R of it
        static constexpr double kVoltsPerDb = 2.0 * parts::kThermalVolts * 0.11512925464970229
                                            * (parts::kVcaBiasInput + parts::kVcaBiasLine) / parts::kVcaBiasLine;
        // D3 passes once the CV stands a junction's voltage over C14: this many decibels
        static constexpr double kDiodeDb = 0.6 / kVoltsPerDb;
        // Under this the VCA counts as shut
        static constexpr double kShutDb = -96.0;

        void prepare (double sampleRate)
        {
            inCap_.set (parts::kVcaSeries + parts::kVcaShunt, parts::kVcaCap, sampleRate);
            // C10 across the pair: the divider's 33K || 330R on one side, 330R on the other
            const double across = parts::kVcaSeries * parts::kVcaShunt / (parts::kVcaSeries + parts::kVcaShunt) + parts::kVcaOtherShunt;
            poleStep_ = 1.0 - std::exp (-1.0 / (across * parts::kVcaFilterCap * sampleRate));
            cvStep_ = 1.0 - std::exp (-1.0 / (parts::kVcaCvSeries * parts::kVcaCvCap * sampleRate));
            reset();
        }

        void reset()
        {
            inCap_.reset();
            pole_ = 0.0;
            cv_ = cal::kVcaOffDb;
        }

        // One sample: the filter's output (volts) and the processor's CV (decibels below the top); the output stage's
        // volts
        double process (double in, double cvDb)
        {
            cv_ += (cvDb - cv_) * cvStep_;
            if (cvDb - cv_ > kDiodeDb)
                cv_ = cvDb - kDiodeDb;
            const double bias = cal::kVcaTop * circuit::exp2 (cv_ * (1.0 / 6.0205999132796239));
            pole_ += (inCap_ (in) * kShare - pole_) * poleStep_;
            return parts::kOutFeedback * bias * circuit::tanh (pole_ / (2.0 * parts::kThermalVolts));
        }

        bool shut() const                           { return cv_ < kShutDb; }

    private:
        static constexpr double kShare = parts::kVcaShunt / (parts::kVcaSeries + parts::kVcaShunt);

        circuit::Coupling inCap_;
        double pole_ = 0.0, poleStep_ = 1.0, cv_ = cal::kVcaOffDb, cvStep_ = 1.0;
    };
}
