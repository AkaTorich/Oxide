// Oxide: the part values of the instrument's filter board and processor board, as the sheets draw them
// (docs/sources/oscar/schematics): OscarVCFA0802.gif, the VCF and VCA as Osamu Hoshuyama redrew the hand-drawn sheet
// in 2008 (its part numbers are used here), and oscar3.jpg, the processor board (the DAC, its sample-and-holds, the
// CVs). The first filter section is U1a (TL084), U3 (LM13600) and U2a; the second U1b (TL074), U5 and U2b, with the
// same values. Ohms, farads, volts. What the sheets do not settle is in calibration.h, not here.
#pragma once

namespace oxide::parts
{
    // ---- the filter board runs on +-5 V: the LM13600s, the Darlingtons and the op-amps
    constexpr double kRail = 5.0;

    // ---- a section's summing amp (U1a, its input pin 9 / U1b, pin 6)
    constexpr double kSumFeedback = 33e3;           // R7 / R35, from its output
    constexpr double kSumLowPass = 33e3;            // R6 / R34, the section's low-pass back into it
    constexpr double kSumOscillator = 68e3;         // R1 (OSC 1) and R52 (OSC 2) into the first section
    constexpr double kSumLink = 33e3;               // R31: the first section's output into the second
    constexpr double kInputCap = 2.2e-6;            // C1 / C7 between the input node and the summing amp
    constexpr double kInputShunt1 = 10e3;           // R2: the first section's input node to ground
    constexpr double kInputShunt2 = 100e3;          // R32: the second's

    // ---- the two integrators of a section (U3b, U3a / U5b, U5a): each fed through 33K onto 330R (R8 / R11,
    // R23 / R24 ...; 330R on the other input too), 1 nF on its output (C3, C5 / C12, C15), the chip's Darlington
    // after it with 3.3K to -5 V (R19, R29 / R53, R65)
    constexpr double kOtaSeries = 33e3, kOtaShunt = 330.0;
    constexpr double kIntegratorCap = 1e-9;

    // ---- the band-pass' node: the band-pass through R22 / R54 (33K) to it; from it R13 / R42 (270K) into the first
    // integrator's input, R16 / R43 (22K) onto R12 / R39 (330R) into the resonance OTA (U2a / U2b), the diodes D1, D2
    // (back to back, silicon) to the summing amp's input
    constexpr double kNodeSeries = 33e3;
    constexpr double kNodeLeak = 270e3;
    constexpr double kResonanceSeries = 22e3, kResonanceShunt = 330.0;

    // ---- the VCA: the second section's output through C9 (2.2 uF), R41 (33K) onto R44 (330R), C10 (4.7 nF) across
    // the inputs, R46 (330R) on the other one, U4a (LM13600); U1 (TL084) with R55 (3.3K) turns its current into volts
    constexpr double kVcaCap = 2.2e-6, kVcaSeries = 33e3, kVcaShunt = 330.0;
    constexpr double kVcaFilterCap = 4.7e-9, kVcaOtherShunt = 330.0;
    constexpr double kOutFeedback = 3.3e3;
    // Its CV: VCA CV through R64 (1K) onto C14 (2.2 uF), D3 across R64 (it passes when the CV rises); the
    // Darlington, R61 (1K) into U4a's bias pin, R62 (150R) from there to the reference line
    constexpr double kVcaCvSeries = 1e3, kVcaCvCap = 2.2e-6;
    constexpr double kVcaBiasInput = 1e3, kVcaBiasLine = 150.0;

    // ---- the cutoff CVs (CV1, CV2) and the Q CV: each through 1K (R27, R48, R20) onto 100R (R28, R49, R21) to the
    // reference line, the node into the bias pins (both of a section's integrators; both resonance OTAs). The line is
    // held by U4b, R3 (33K) / R4 (330R), R10 (68K), R17 (1K), R18 (100R) and Q1 so that a bias pin fed from 0 V the
    // same way draws a fixed current: an LM13600's bias pin is two junctions, so its current grows by e for every
    // 2 kT/q at the node - an exponential converter
    constexpr double kCvInput = 1e3, kCvLine = 100.0;

    // ---- devices
    constexpr double kThermalVolts = 0.02585;       // kT/q at 27 degrees
    // D1, D2 (1N4148): saturation current and emission coefficient, as its SPICE model has them
    constexpr double kDiodeSaturation = 2.52e-9, kDiodeEmission = 1.752;
}
