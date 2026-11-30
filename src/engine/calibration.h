// Oxide: every number that is neither a part value nor a device figure (those are in parts.h). Kept apart:
//   cal::   what the sheets do not settle. The instrument is run by its processor: it reads the pots, computes the
//           oscillators' waves, the envelopes and the LFO, and writes the CVs (sheet 3: one DAC, its output held for
//           OSC1 VOL, OSC2 VOL, NOISE LEVEL, F1, F2, VCA, Q). Its program is not on the sheets: the ranges are the
//           owner's manual's (docs/sources/oscar/OScar_UsersManual_VM.pdf, its page numbers below), the curves
//           between them are this model's. Levels the sheets do not print are marked as such.
//   key::   the keyboard.
//   line::  the plugin's output level and how finely the model is stepped.
#pragma once

namespace oxide::cal
{
    // ---- levels the sheets do not print
    // The filter board's op-amps (TL084, TL074) on its +-5 V: their outputs swing about 3.5 V before running out of
    // room (a TL08x wants 1.5 V from its rails); straight up to 80 % of it, then bending into it
    constexpr double kOpAmpSwing = 3.5, kOpAmpKnee = 0.8;
    // An LM13600's output and its Darlington on +-5 V: how far a filter capacitor can swing
    constexpr double kIntegratorSwing = 3.8;
    // An oscillator at full level: the DAC (8 bits) through its LF357 and the oscillator's sample and hold, about
    // +-2.5 V (sheet 3)
    constexpr double kOscillatorVolts = 2.5;
    // The noise at full level, volts rms (the noise and its VCA are on sheets that are missing)
    constexpr double kNoiseVolts = 1.0;
    // FILTER DRIVE (page 4.5: "the level of the final mix is adjusted by means of the filter drive control before it
    // is fed into the filter"): the oscillators' and the noise's VCAs are on the missing sheets. From -30 dB of the
    // full level near its left end (0: off) to +12 dB at its right; full level at 0.71, where one oscillator gives
    // the low-pass +-1.2 V. The right end (four times that) drives the summing amps and the integrators into their
    // rails.
    constexpr double kDriveLeastDb = -30.0, kDriveMostDb = 12.0;

    // ---- the CVs into the exponential bias (parts.h: 1K onto 100R, 0.394 V an octave; the VCA's 1K onto 150R)
    // FREQUENCY: "the entire audio spectrum (from less than 16 Hz to over 16 KHz)" (page 4.8): ten octaves from 16 Hz
    // for middle C at 8' (the tracking counts from it)
    constexpr double kCutoffLowest = 16.0, kCutoffOctaves = 10.0;
    // The highest an integrator is set: this share of the rate the voice runs at (its OTA would allow 30 kHz)
    constexpr double kCutoffTop = 0.3;
    // SEPARATION: "from zero (fully anticlockwise) to about 4 OCTAVES" (page 4.8); the second section stands above
    // the first
    constexpr double kSeparationOctaves = 4.0;
    // AMOUNT of the filter envelope, the LFO's AMOUNT, the MOD wheel's FILTER AMOUNT: "the full range of the filter
    // in either direction" (pages 4.6 - 4.8)
    constexpr double kAmountOctaves = 10.0;
    // Q: the resonance OTAs' current, from "no resonance" at the left (each section's Q 0.47) down past where the
    // 270K's feedback wins (12.96 uA: the section sings by itself). Singing starts at 89 % of the knob ("in the
    // extreme (Q almost fully clockwise), the filters actually oscillate", page 4.8)
    constexpr double kResonanceMost = 0.6e-3, kResonanceLeast = 8e-6;
    // The VCA's bias at the top of the volume envelope with VOLUME full (an LM13600 is good to about 1 mA): 3.3 V
    // out at most through R55
    constexpr double kVcaTop = 1e-3;
    // The volume envelope's span: its full change ("from maximum to zero", page 4.9) is this many decibels of the
    // VCA's exponential CV; below it the processor shuts the VCA
    constexpr double kEnvelopeSpanDb = 60.0;
    // The CV of a shut VCA, decibels
    constexpr double kVcaOffDb = -100.0;

    // ---- the envelopes (pages 4.9, 4.10)
    // "From less than 1 millisecond": the shortest ATTACK, DECAY and RELEASE (seconds); the volume envelope's ATTACK
    // to "over 15 seconds", the others to "over 60 seconds" - exponential in the knob
    constexpr double kTimeShortest = 0.0005, kVolumeAttackLongest = 16.0, kTimeLongest = 64.0;
    // The filter envelope with SUSTAIN at zero: RELEASE sets the DELAY before its attack, "from zero to 1 second"
    constexpr double kDelayLongest = 1.0;
    // SUSTAIN counts as zero ("fully anticlockwise") below this
    constexpr double kSustainZero = 0.005;

    // ---- triggering, TEMPO, GATE TIME (page 4.10)
    // TEMPO "from about 1 beat every 4 seconds to 32 beats per second"; at its left end EXT (the host's clock)
    constexpr double kTempoSlowest = 0.25, kTempoFastest = 32.0, kTempoExternal = 0.03;
    // External pulses: the host's sixteenths. With TRIGGERING at EXT, TEMPO divides them: "1, 2, 3, 4, 6, 8, 12 or 16"
    constexpr int kPulsesPerQuarter = 4;
    constexpr int kDivides[8] = { 1, 2, 3, 4, 6, 8, 12, 16 };
    // GATE TIME "from 30 milliseconds to 8 seconds"
    constexpr double kGateShortest = 0.03, kGateLongest = 8.0;

    // ---- the sequencer (section 8): an entered space sounds "a burst of NOISE" - this long, this loud (a share of
    // the output's full scale)
    constexpr double kNoiseBurstSeconds = 0.06, kNoiseBurstLevel = 0.2;

    // ---- the LFO (page 4.6), the wheels (page 4.7)
    // RATE "from 1 cycle every 30 seconds to 30 cycles per second"
    constexpr double kLfoSlowest = 1.0 / 30.0, kLfoFastest = 30.0;
    // INTRO: "the minimum delay is zero and the maximum delay is 8 seconds"; the modulation then rises over as long
    constexpr double kIntroLongest = 8.0;
    // PITCH MOD and the MOD wheel's PITCH AMOUNT: "a 7 semi-tone swing" at most
    constexpr double kPitchModSemitones = 7.0;
    // The "dead band" at the centre of the knobs that go both ways, a share of their turn each way
    constexpr double kDeadBand = 0.03;
    // BEND AMOUNT: "from zero to approximately 14 semi-tones up or down"
    constexpr double kBendSemitones = 14.0;

    // ---- the oscillators (pages 4.2 - 4.4)
    // DETUNE "up to 1 semitone up or down", FINE TUNE "as much as 1 semitone"
    constexpr double kDetuneSemitones = 1.0, kFineTuneSemitones = 1.0;
    // PW: 50 % fully anticlockwise, "a very narrow pulse" fully clockwise
    constexpr double kNarrowestPulse = 0.03;
    // The steps of a wave's cycle in the OCTAVE registers 32', 16', 8', 4', 2'. The manual (amendment, version 6)
    // says the waves are calculated again when the register changes between the top three settings; the numbers are
    // this model's: they keep an oscillator's DAC rate under about 70 kHz over the keyboard's three octaves
    constexpr int kPoints[5] = { 256, 256, 128, 64, 32 };
    // PWM: "a triangular wave from an independent LFO (one for each oscillator) whose rate depends on the note being
    // played. The rates for the two oscillators are slightly different" (page 4.3): this many hertz at middle C, half
    // an octave faster for every octave up; oscillator 2's this much faster
    constexpr double kPwmRate = 0.8, kPwmRatio = 1.23;

    // ---- GLIDE (page 4.4): "from instant to 6 seconds PER OCTAVE for glide types 1-3, from instant to 1 second OVER
    // ANY NOTE SPAN for glide types 4-6"
    constexpr double kGlidePerOctave = 6.0, kGlideFixed = 1.0;
}

namespace oxide::key
{
    // Middle C: the filter's tracking and the LFO's KBD count from it
    constexpr int kMiddle = 60;
    // The keys the instrument numbers for its commands (VOICE, SEQ, REPEAT EVENT + a key): its three octaves are keys
    // -12 ... 24; key 0 is taken as middle C, so they are MIDI 48 ... 84
    constexpr int kZero = 60;
    // "TOP C": key 24, which sounds the beats of an entered repeat
    constexpr int kTopC = kZero + 24;
    // The keyboard's three octaves: KBD swings -1 ... 1 over them
    constexpr double kKeyboardSpan = 36.0;
    // The keys held at once that are remembered
    constexpr int kMaxHeld = 32;
}

namespace oxide::line
{
    // The output stage's volts to the plugin's full scale. The VCA's own ceiling is 3.3 V (1 mA through R55's 3.3K),
    // but a voice as it is usually set gives a volt or less: with the ceiling as full scale it came out far too
    // quiet beside other instruments. At one volt a plain voice with VOLUME all the way up is about full scale, and
    // VOLUME (which every preset keeps) sets where it sits: the factory voices' VOLUME is set by their measured
    // loudness (tools/make_factory.py).
    constexpr double kOutputVoltsAtFullScale = 1.0;
    // ... and what it was up to version 0.1.0: a project saved then has its VOLUME turned down by as much when it
    // is read, so it sounds as it was saved
    constexpr double kOutputVoltsBefore = 3.3;
    // How finely the model is stepped: the voice runs at about this rate or above (a power of two times the host's
    // rate), High in the display's menu twice that
    constexpr double kVoiceRate = 88000.0;
}
