// Oxide: the memory - the one of Code\Libraries\PresetMenu that the synths of the line share. A preset holds
// everything the synthesizer holds, so it can be handed to someone whole: every parameter (param_list.h) and, beside
// them in <Extras>, the ARP tab whole (its pattern, ON, LATCH), the instrument's sequences, the waves built from
// harmonics, the arpeggiator's memory and the wavetables its oscillators play (wavetable_file.h). The factory banks
// (data/banks of the project) carry only the parameters:
// a preset without one of those parts leaves that part of the synthesizer as it is. The factory banks are carried
// inside the plugin and written to Documents\Oxide\Banks when their files are missing or come from an older issue;
// the player's banks are the other files there, the User bank among them.
// A bank file:  <OxideBank name="..."> <Preset name="..."> <p id="frequency" v="0.62"/> ... <Extras> ... </Extras>
//               </Preset> ...
// Only values that differ from the Init sound are written.
#pragma once

#include "parameters.h"
#include "wavetable_file.h"

#include "presetmenu/bank_memory.h"

#include <array>
#include <memory>

namespace oxide
{
    using presetmenu::Preset;

    juce::File dataFolder();                // Documents\Oxide
    SoundValues plainSound();
    SoundValues soundOf (const Preset& preset);
    std::vector<float> valuesOf (const SoundValues& values);

    // What a preset keeps beside its parameters. The texts are the sequencer's, the wave memory's and the
    // arpeggiator memory's own (lines); an empty one: that part is not in the preset.
    using Wavetables = std::array<std::shared_ptr<const Wavetable>, 2>;
    struct Extras
    {
        std::unique_ptr<juce::XmlElement> arp;      // the ARP tab's <Arp>, whole
        juce::String sequences, waves, arpMemory;
        bool hasSequences = false, hasWaves = false, hasArpMemory = false;
        Wavetables wavetables;                      // the wavetables it carries (null: none for that oscillator)
    };
    // <Extras> as one line of text, and back
    juce::String extrasText (const juce::XmlElement& arp, const juce::String& sequences, const juce::String& waves,
                             const juce::String& arpMemory, const Wavetables& wavetables = {});
    Extras readExtras (const juce::String& text);

    // How Oxide keeps its memory: every parameter by its id, the files' names, <Extras> beside the values
    presetmenu::Format memoryFormat();

    // One memory for every copy of the plugin (a juce::SharedResourcePointer); the window's thread only
    class OxideMemory : public presetmenu::BankMemory
    {
    public:
        static constexpr const char* kUserBank = "User";

        OxideMemory();

        // The User bank's number; made when there is none
        int userBank();
    };
}
