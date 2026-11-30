// Oxide: the settings as the engine reads them: the instrument's panel (knobs 0 ... 1 as turned, switches as
// positions), in the order of its owner's manual (section 4). The audio thread fills it once a block from the host's
// parameters (plugin/parameters.cpp).
#pragma once

namespace oxide
{
    // The waveform switches' positions (OSC 1 / OSC 2)
    enum Wave { kTri, kSaw, kSquare, kPw, kPwm, kWaveOff };     // OFF for oscillator 1, OSC1 for oscillator 2
    // The LFO's waveform switch
    enum LfoWave { kLfoTri, kLfoSaw, kLfoSquare, kLfoEnv, kLfoKbd, kLfoRandom };
    // GLIDE's TYPE switch
    enum GlideType { kGlideNormal, kGlideAuto, kGlideGliss, kGlideFixNormal, kGlideFixAuto, kGlideFixGliss };
    // The filter's TYPE switch: LP, HP, BP, then the same with NO TRACK
    enum FilterType { kLowPass, kHighPass, kBandPass, kLowPassNoTrack, kHighPassNoTrack, kBandPassNoTrack };
    // The TRIGGERING switch
    enum Triggering { kSingle, kMultiple, kRepeat1, kRepeat2, kRepeatBoth, kExternal };
    // The FUNCTION switch: NORM, ARP, DUO, then the same with HOLD
    enum Function { kNorm, kArp, kDuo, kNormHold, kArpHold, kDuoHold };
    // The arpeggiator's direction (the STEP buttons)
    enum ArpDirection { kArpUp, kArpDown, kArpUpDown };
    // An oscillator's special waveform (section 9): none (the WAVEFORM switch's), the five PRE-SET ones (keys -3 ...
    // -7), the five PROGRAMMABLE ones (keys -8 ... -12), the edit waveform (key 0); and, beyond the instrument, the
    // two loaded wavetables (keys -1 and -2; wavetable.h)
    enum Special
    {
        kSwitchWave, kFullOrgan, kHarpsichord, kStrongLead, kDoublePulse, kRandomWave,
        kProgrammable1, kProgrammable2, kProgrammable3, kProgrammable4, kProgrammable5, kEditWave,
        kWavetable1, kWavetable2
    };

    struct Settings
    {
        // ---- the oscillators
        int osc1Wave = kSaw;
        int osc2Wave = kSaw;                        // kWaveOff: OSC1, the same waveform as oscillator 1
        int osc1Special = kSwitchWave, osc2Special = kSwitchWave;
        float pulseWidth = 0.0f;                    // PW: 50 % at the left; PWM: the swing
        int octave = 2;                             // the OCTAVE register: 0 32', 1 16', 2 8', 3 4', 4 2'
        int osc2Octave = 2;                         // OCTAVE SHIFT: 0 -2, 1 -1, 2 0, 3 +1, 4 +2, 5 +3
        float detune = 0.5f;                        // DETUNE: 0.5 in tune
        int transpose = 0;                          // TUNE / TRANSPOSE: -7 ... 7 semitones, both oscillators
        int interval = 0;                           // INTERVAL: -7 ... 7 semitones, oscillator 2
        float fineTune = 0.5f;                      // FINE TUNE

        // ---- GLIDE
        int glideType = kGlideNormal;
        float glideTime = 0.0f;

        // ---- MIX
        float oscBalance = 0.5f;                    // "1" (left) ... "=" ... "2" (right)
        float noiseBalance = 0.0f;                  // "OSC" (left) ... "=" ... "NOISE" (right)
        float drive = 0.6f;                         // FILTER DRIVE
        float volume = 0.5f;

        // ---- the LFO and the wheels' amounts
        int lfoWave = kLfoTri;
        float lfoRate = 0.55f, intro = 0.0f;
        float lfoPitch = 0.5f, lfoFilter = 0.5f;    // PITCH MOD, AMOUNT: 0.5 none
        float bendAmount = 0.143f;                  // BEND AMOUNT: 0 ... 14 semitones
        float modPitch = 0.5f, modFilter = 0.5f;    // the MOD wheel's PITCH AMOUNT and FILTER AMOUNT: 0.5 none

        // ---- the FILTER
        int filterType = kLowPass;
        float separation = 0.0f, frequency = 0.5f, q = 0.0f;
        float envAmount = 0.75f;                    // AMOUNT of the filter envelope: 0.5 none

        // ---- the envelopes: [0] the volume's (number 1), [1] the filter's (number 2)
        float attack[2] { 0.0f, 0.0f }, decay[2] { 0.6f, 0.55f }, sustain[2] { 1.0f, 0.3f }, release[2] { 0.45f, 0.45f };

        // ---- TRIGGERING, TEMPO, GATE TIME, FUNCTION
        int triggering = kMultiple;
        float tempo = 0.45f, gateTime = 0.3f;
        int function = kNorm;
        // "the PANEL voice and all the PRE-SET voices initially set the arpeggiator modes to UP/DOWN and HANDS-ON"
        int arpDirection = kArpUpDown;
        bool arpMemory = false;
    };
}
