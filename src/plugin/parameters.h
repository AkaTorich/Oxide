// Oxide: the host's parameters, made from param_list.h, and how the audio thread reads them.
#pragma once

#include "engine/settings.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>

namespace oxide
{
    enum ParamKind { kKnob, kSwitch };

    enum Param
    {
       #define OXIDE_PARAM(Name, id, lo, hi, def, kind, shown, choices) k##Name,
       #include "param_list.h"
       #undef OXIDE_PARAM
        kNumParams,
        kNumSoundParams = kNumParams            // a preset holds every parameter
    };

    struct ParamInfo
    {
        const char* id;
        float minimum, maximum, initial;
        ParamKind kind;
        const char* shown;
        const char* choices;
    };

    const ParamInfo& info (int param);
    juce::String paramId (int param);
    juce::StringArray choicesOf (int param);
    // The value as the display shows it while a control is moved
    juce::String valueText (int param, float value);

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // VOLUME's knob that sounds now as `knob` did while the output's full scale was line::kOutputVoltsBefore
    float volumeFromBefore (float knob);

    // Sets a parameter from the window, as one gesture
    void setParam (juce::AudioProcessorValueTreeState& state, int param, float value);

    using SoundValues = std::array<float, kNumSoundParams>;

    // The audio thread's view of the parameters: the atomics are looked up once
    class ParamReader
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& state);
        float get (int param) const             { return raw_[(size_t) param]->load (std::memory_order_relaxed); }
        Settings settings() const;

    private:
        std::array<std::atomic<float>*, kNumParams> raw_ {};
    };
}
