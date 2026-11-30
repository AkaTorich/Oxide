#include "parameters.h"

#include "engine/envelope.h"
#include "engine/knobs.h"
#include "engine/lfo.h"
#include "engine/oscar_filter.h"

namespace oxide
{
    namespace
    {
        const ParamInfo kInfo[kNumParams] = {
           #define OXIDE_PARAM(Name, id, lo, hi, def, kind, shown, choices) { id, (float) lo, (float) hi, (float) def, kind, shown, choices },
           #include "param_list.h"
           #undef OXIDE_PARAM
        };

        juce::String seconds (double s)
        {
            if (s < 0.0995)
                return juce::String (s * 1000.0, s < 0.00995 ? 1 : 0) + " ms";
            return juce::String (s, s < 9.95 ? 2 : 1) + " s";
        }

        juce::String hertz (double f)
        {
            if (f >= 999.5)
                return juce::String (f / 1000.0, f < 9950.0 ? 2 : 1) + " kHz";
            return juce::String (f, f < 9.95 ? 2 : (f < 99.5 ? 1 : 0)) + " Hz";
        }

        juce::String signedText (double value, int decimals, const char* unit)
        {
            const juce::String number (value, decimals);
            return (value > 0.0 && number.getDoubleValue() != 0.0 ? "+" : "") + number + unit;
        }

        // Two levels of a balance, in percent of full: "100 / 40"
        juce::String balance (double knob)
        {
            const int first = juce::roundToInt (juce::jmin (1.0, 2.0 * (1.0 - knob)) * 100.0);
            const int second = juce::roundToInt (juce::jmin (1.0, 2.0 * knob) * 100.0);
            return juce::String (first) + " / " + juce::String (second);
        }

        // A section's Q for the knob, or that it sings by itself
        juce::String quality (double knob)
        {
            const double damping = (parts::kSumFeedback * knobs::resonanceAmps (knob) / FilterSection::kResonanceVolts
                                    - FilterSection::kLeak) * BandNode::kShare;
            return damping <= 0.0 ? juce::String ("SINGS") : "Q " + juce::String (1.0 / damping, 1.0 / damping < 9.95 ? 2 : 0);
        }
    }

    const ParamInfo& info (int param)           { return kInfo[juce::jlimit (0, (int) kNumParams - 1, param)]; }
    juce::String paramId (int param)            { return info (param).id; }

    juce::StringArray choicesOf (int param)
    {
        return juce::StringArray::fromTokens (info (param).choices, "|", "");
    }

    juce::String valueText (int param, float knob)
    {
        const auto& p = info (param);
        if (p.kind == kSwitch)
        {
            const auto names = choicesOf (param);
            return names[juce::jlimit (0, names.size() - 1, juce::roundToInt (knob))];
        }
        const double v = knob;
        switch (param)
        {
            case kPulseWidth:   return juce::String (knobs::pulseWidth (v) * 100.0, 0) + " %";
            case kDetune:       return signedText (knobs::detuneSemitones (v) * 100.0, 0, " ct");
            case kFineTune:     return signedText (knobs::fineSemitones (v) * 100.0, 0, " ct");
            case kOscBalance:
            case kNoiseBalance: return balance (v);
            case kDrive:        return knobs::driveOff (v) ? juce::String ("OFF") : signedText (knobs::driveDb (v), 1, " dB");
            case kLfoRate:      return hertz (Lfo::rateHertz (v));
            case kIntro:        return seconds (knobs::introSeconds (v));
            case kLfoPitch:
            case kModPitch:     return signedText (knobs::bothWays (v, cal::kPitchModSemitones), 2, " st");
            case kLfoFilter:
            case kModFilter:
            case kEnvAmount:    return signedText (knobs::bothWays (v, cal::kAmountOctaves), 2, " oct");
            case kBendAmount:   return juce::String (v * cal::kBendSemitones, 1) + " st";
            case kSeparation:   return juce::String (v * cal::kSeparationOctaves, 2) + " oct";
            case kFrequency:    return hertz (knobs::cutoffHertz (v));
            case kQ:            return quality (v);
            case kVolAttack:    return seconds (Envelope::timeSeconds (v, cal::kVolumeAttackLongest));
            case kVolDecay:
            case kVolRelease:
            case kFilterAttack:
            case kFilterDecay:
            case kFilterRelease:
                                return seconds (Envelope::timeSeconds (v, cal::kTimeLongest));
            case kVolSustain:   return v <= 0.0 ? juce::String ("OFF") : signedText ((v - 1.0) * cal::kEnvelopeSpanDb, 1, " dB");
            case kGateTime:     return seconds (knobs::gateSeconds (v));
            case kTempo:        return knobs::tempoExternal (v) ? juce::String ("EXT")
                                                                : juce::String (knobs::tempoHertz (v) * 60.0, 0) + " BPM";
            default:            break;
        }
        return juce::String (v * 10.0, 1);                 // a knob's scale: 0 ... 10
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;
        for (int i = 0; i < kNumParams; ++i)
        {
            const auto& p = kInfo[i];
            const juce::ParameterID id (p.id, 1);
            if (p.kind == kSwitch)
                layout.add (std::make_unique<juce::AudioParameterChoice> (id, p.shown, choicesOf (i), juce::roundToInt (p.initial)));
            else
                layout.add (std::make_unique<juce::AudioParameterFloat> (id, p.shown,
                    juce::NormalisableRange<float> (p.minimum, p.maximum), p.initial,
                    juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                        [i] (float value, int) { return valueText (i, value); })));
        }
        return layout;
    }

    float volumeFromBefore (float knob)
    {
        // the knob is an audio taper, 40 dB a tenth of its turn (knobs::volumeDb): the same sound needs it lower
        // by the decibels the full scale came down, halved in the knob's own exponent
        return (float) (knob * std::sqrt (line::kOutputVoltsAtFullScale / line::kOutputVoltsBefore));
    }

    void setParam (juce::AudioProcessorValueTreeState& state, int param, float value)
    {
        if (auto* p = state.getParameter (paramId (param)))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    }

    void ParamReader::attach (juce::AudioProcessorValueTreeState& state)
    {
        for (int i = 0; i < kNumParams; ++i)
            raw_[(size_t) i] = state.getRawParameterValue (paramId (i));
    }

    Settings ParamReader::settings() const
    {
        auto position = [this] (int param) { return juce::roundToInt (get (param)); };
        Settings s;
        s.osc1Wave = position (kOsc1Wave);
        s.osc2Wave = position (kOsc2Wave);
        s.pulseWidth = get (kPulseWidth);
        s.octave = position (kOctave);
        s.osc2Octave = position (kOsc2Octave);
        s.detune = get (kDetune);
        s.transpose = position (kTranspose) - 7;
        s.interval = position (kInterval) - 7;
        s.fineTune = get (kFineTune);
        s.glideType = position (kGlideType);
        s.glideTime = get (kGlideTime);
        s.oscBalance = get (kOscBalance);
        s.noiseBalance = get (kNoiseBalance);
        s.drive = get (kDrive);
        s.volume = get (kVolume);
        s.lfoWave = position (kLfoWave);
        s.lfoRate = get (kLfoRate);
        s.intro = get (kIntro);
        s.lfoPitch = get (kLfoPitch);
        s.lfoFilter = get (kLfoFilter);
        s.bendAmount = get (kBendAmount);
        s.modPitch = get (kModPitch);
        s.modFilter = get (kModFilter);
        s.filterType = position (kFilterType);
        s.separation = get (kSeparation);
        s.frequency = get (kFrequency);
        s.q = get (kQ);
        s.envAmount = get (kEnvAmount);
        s.attack[0] = get (kVolAttack);
        s.decay[0] = get (kVolDecay);
        s.sustain[0] = get (kVolSustain);
        s.release[0] = get (kVolRelease);
        s.attack[1] = get (kFilterAttack);
        s.decay[1] = get (kFilterDecay);
        s.sustain[1] = get (kFilterSustain);
        s.release[1] = get (kFilterRelease);
        s.triggering = position (kTriggering);
        s.tempo = get (kTempo);
        s.gateTime = get (kGateTime);
        s.function = position (kFunction);
        s.arpDirection = position (kArpDirection);
        s.arpMemory = position (kArpMemory) > 0;
        s.osc1Special = position (kOsc1Special);
        s.osc2Special = position (kOsc2Special);
        return s;
    }
}
