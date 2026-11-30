// Oxide: how the processor reads the knobs - the law from a knob's turn to what it sets (calibration.h has the ends,
// the owner's manual's). The voice and the display both use these. The envelopes' times are in envelope.h, the LFO's
// rate in lfo.h, the glide's in glide.h.
#pragma once

#include "calibration.h"

#include <algorithm>
#include <cmath>

namespace oxide::knobs
{
    // From `low` at the left to `high` at the right, exponential in the turn
    inline double between (double knob, double low, double high)
    {
        return low * std::pow (high / low, knob);
    }

    // A knob that goes both ways (PITCH MOD, AMOUNT, the MOD wheel's amounts): the dead band at its centre, then the
    // square of the turn - fine near the centre, the whole range at the ends - times `most`
    inline double bothWays (double knob, double most)
    {
        const double x = 2.0 * (knob - 0.5);
        const double size = std::abs (x);
        if (size <= cal::kDeadBand)
            return 0.0;
        const double y = (size - cal::kDeadBand) / (1.0 - cal::kDeadBand);
        return std::copysign (y * y * most, x);
    }

    // DETUNE: straight both ways from its dead band
    inline double detuneSemitones (double knob)
    {
        const double x = 2.0 * (knob - 0.5);
        const double size = std::abs (x);
        if (size <= cal::kDeadBand)
            return 0.0;
        return std::copysign ((size - cal::kDeadBand) / (1.0 - cal::kDeadBand) * cal::kDetuneSemitones, x);
    }

    inline double fineSemitones (double knob)       { return (knob - 0.5) * 2.0 * cal::kFineTuneSemitones; }

    // FILTER DRIVE in decibels of the full level (the left end shuts the mix)
    inline bool driveOff (double knob)              { return knob < 0.002; }
    inline double driveDb (double knob)             { return cal::kDriveLeastDb + (cal::kDriveMostDb - cal::kDriveLeastDb) * knob; }

    // VOLUME into the VCA's CV: an audio taper, the square of the knob
    inline bool volumeOff (double knob)             { return knob < 0.001; }
    inline double volumeDb (double knob)            { return 40.0 * std::log10 (std::max (knob, 0.001)); }

    // Q: the resonance OTAs' current
    inline double resonanceAmps (double knob)       { return between (knob, cal::kResonanceMost, cal::kResonanceLeast); }

    // FREQUENCY: the cutoff at middle C
    inline double cutoffHertz (double knob)         { return cal::kCutoffLowest * std::pow (2.0, knob * cal::kCutoffOctaves); }

    // TEMPO: the external clock at its left end, else beats a second
    inline bool tempoExternal (double knob)         { return knob <= cal::kTempoExternal; }
    inline double tempoHertz (double knob)
    {
        return between ((knob - cal::kTempoExternal) / (1.0 - cal::kTempoExternal), cal::kTempoSlowest, cal::kTempoFastest);
    }
    // TEMPO as EXT's divider (TRIGGERING at EXT)
    inline int externalDivide (double knob)         { return cal::kDivides[std::clamp ((int) (knob * 8.0), 0, 7)]; }

    inline double gateSeconds (double knob)         { return between (knob, cal::kGateShortest, cal::kGateLongest); }
    inline double introSeconds (double knob)        { return cal::kIntroLongest * knob * knob; }
    inline double pulseWidth (double knob)          { return 0.5 - (0.5 - cal::kNarrowestPulse) * knob; }
}
