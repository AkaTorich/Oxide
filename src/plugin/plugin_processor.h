// Oxide: the plugin. Notes come in from the host; the ARP tab's sequencer may stand in front (a held key becomes its
// tonic). The keys, the wheels and the sustain pedal go to the engine at their sample, the host's clock for EXT; the
// window's wheels stand in for the host's; the instrument's one output goes out on both channels. The memory is
// Code\Libraries\PresetMenu's: the display's arrows step through it, the PRESETS tab shows all of it.
// The instrument's own sequencer is in the engine: the window's buttons reach it through a queue, what it shows comes
// back in atomics, the voice changes it asks for are made on the message thread (a voice is a preset: key 1 ... 24 of
// the bank in use, key -1 ... -12 of the User bank), and its sequences are kept with the project.
#pragma once

#include "engine/engine.h"
#include "parameters.h"
#include "presets.h"

#include "arpeggiator/arp_sequencer.h"
#include "presetmenu/preset_host.h"

namespace oxide
{
    using arpeggiator::ArpSequencer;

    class OxideProcessor : public juce::AudioProcessor,
                           public presetmenu::Host,
                           private presetmenu::BankMemory::Listener,
                           private juce::AsyncUpdater
    {
    public:
        OxideProcessor();
        ~OxideProcessor() override;

        void prepareToPlay (double sampleRate, int samplesPerBlock) override;
        void releaseResources() override {}
        bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
        void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

        juce::AudioProcessorEditor* createEditor() override;
        bool hasEditor() const override                         { return true; }
        const juce::String getName() const override             { return "Oxide"; }
        bool acceptsMidi() const override                       { return true; }
        bool producesMidi() const override                      { return false; }
        double getTailLengthSeconds() const override            { return 0.0; }
        int getNumPrograms() override                           { return 1; }
        int getCurrentProgram() override                        { return 0; }
        void setCurrentProgram (int) override                   {}
        const juce::String getProgramName (int) override        { return soundName; }
        void changeProgramName (int, const juce::String&) override {}
        void getStateInformation (juce::MemoryBlock&) override;
        void setStateInformation (const void*, int) override;

        juce::AudioProcessorValueTreeState& state()             { return apvts; }
        ArpSequencer& arp()                                     { return sequencer; }

        // Message thread: the memory. The place in use in the row of all banks (-1: none); a preset onto the panel,
        // the panel into a place, a sound from a file, the plain sound (presetmenu::Host: the PRESETS tab)
        OxideMemory& memory() override                          { return *store; }
        int presetNumber() const override                       { return presetIndex; }
        juce::String presetName() const override                { return soundName; }
        void loadPreset (int index) override;
        void storePreset (int index) override;
        int storeNewPreset (int bank) override;
        Preset panelSound() const override;
        void applySound (const Preset& sound) override;
        void initSound() override;
        void say (const juce::String& text) override;

        SoundValues sound() const;
        void setSound (const SoundValues& values);
        void stepPreset (int delta);
        // Save Preset As... in the display's menu: into the User bank (a preset of that name there is replaced)
        void savePreset (const juce::String& name);

        // The wavetables (wavetable_file.h), which the instrument has not. Message thread: a WAV file into oscillator
        // 1 or 2 (which 0, 1) - the oscillator plays it at once (its special waveform is set to it); the table loaded
        // for an oscillator (null: none); played or not; taken out. `frameLength`: kFrameFromFile, kFrameWholeFile or
        // the frame's length in samples. False: the file was not read, the message says why.
        bool loadWavetable (int which, const juce::File& file, int frameLength);
        std::shared_ptr<const Wavetable> wavetable (int which) const   { return engine.wavetable (which); }
        void playWavetable (int which, bool play);
        void clearWavetable (int which);

        juce::String soundName { "Init" };                  // the name of the sound on the panel
        int presetIndex = -1;
        // A short message of the PRESETS tab ("Bank saved") and a count raised with each one: the window shows it
        juce::String message;
        int messages = 0;
        // Counts up whenever a project or a saved arp was loaded: the window then reads everything anew
        std::atomic<int> stateVersion { 0 };

        // The window's wheels: the values to draw (the host's wheels move them as well) and a count the window raises
        // when its hand moved them
        std::atomic<float> bendWheel { 0.0f }, modWheel { 0.0f };
        std::atomic<int> wheelMoves { 0 };

        // For the window
        std::atomic<bool> gateLight { false };              // the voice sounds
        std::atomic<bool> beatLight { false };              // the BEAT lamp
        std::atomic<bool> buildingLight { false };          // a wave is being built from harmonics (OCTAVE blinks)
        std::atomic<int> shownTab { 0 };
        // PRECISION in the display's menu: 0 normal, 1 high (the voice stepped twice as finely)
        std::atomic<int> precision { 0 };
        std::atomic<int> editorWidth { 0 };                 // the window's width when it was last open

        // The sequencer. Message thread: one of its buttons (Sequencer::Button) pressed or let go. What it shows, set
        // after every block.
        void sequencerButton (int button, bool down);
        struct SequencerShown
        {
            std::atomic<bool> editing { false }, running { false }, repeat { false }, replacing { false }, chain { false };
            std::atomic<int> number { 1 }, place { 0 }, size { 0 }, free { Sequencer::kRoom }, held { 0 }, refused { 0 };
        };
        SequencerShown shownSequencer;

        // For the checks: the engine itself
        Engine& engineForTests()                                { return engine; }

    private:
        static BusesProperties buses();
        void prepareEngine();
        void handle (const juce::MidiMessage& message, int sample);
        // A preset onto the synthesizer: its parameters, and with `whole` all else it holds (a voice change: the
        // parameters only)
        void putOnPanel (const Preset& preset, bool whole);
        void placesMoved (int at, int by) override;         // presets were added or taken out before the place in use
        // the voice changes and the voices to store the sequencer asked for, on the message thread
        void handleAsyncUpdate() override;
        void changeVoice (int key);
        void storeVoice (int place);

        juce::AudioProcessorValueTreeState apvts;
        ParamReader reader;
        Engine engine;
        ArpSequencer sequencer;
        juce::SharedResourcePointer<OxideMemory> store;
        juce::AudioBuffer<float> right;
        int preparedPrecision = 0, seenWheelMoves = 0;
        double preparedRate = 48000.0;
        // the window's sequencer buttons on their way to the audio thread: button * 2 + down
        juce::AbstractFifo buttonFifo { 64 };
        std::array<int, 64> buttonQueue {};
        std::atomic<int> pendingVoice { Sequencer::kNoVoice }, pendingStore { Sequencer::kNoVoice };

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OxideProcessor)
    };
}
