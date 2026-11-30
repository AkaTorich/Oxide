// Oxide: the engine the plugin talks to. The voice (voice.h) runs at a multiple of the host's rate and Vital's
// decimator brings it down; keys, the pedal and the external clock's pulses (the host's sixteenths, for EXT) reach
// it at their sample in the block. When nothing sounds and no key is held nothing is computed (the clocks only move
// on), so a silent track costs nothing.
#pragma once

#include "sequencer.h"
#include "settings.h"
#include "voice.h"

#include <array>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace vital
{
    class Decimator;
}

namespace oxide
{
    class VoiceOutput;

    class Engine
    {
    public:
        // the most host samples render() takes at once (Vital's block)
        static constexpr int kMaxBlock = 128;

        Engine();
        ~Engine();

        // oversample 0: as calibration.h says (line::kVoiceRate); a power of two for the checks or Precision High
        void prepare (double sampleRate, int oversample = 0);
        int oversample() const                          { return oversample_; }
        static int oversampleFor (double sampleRate, bool high);

        // Once a block: the panel
        void setSettings (const Settings& settings);
        const Settings& settings() const                { return settings_; }

        // `sample`: the host sample in the coming render() block
        void noteOn (int note, float velocity, int sample);
        void noteOff (int note, int sample);
        void allNotesOff (int sample);
        void pitchWheel (float value);                  // -1 ... 1
        void modWheel (float value);                    // 0 ... 1
        void sustain (bool down, int sample);
        // The host's clock once a block, before render(): whether it plays, where (quarter notes) and how fast
        void hostClock (bool playing, double quarters, double bpm);

        // `numSamples` (up to kMaxBlock) samples of the output (the instrument is mono: the same on both sides)
        void render (float* left, float* right, int numSamples);

        bool silent() const                             { return quietBlocks_ >= kQuietBlocks; }
        int activeVoices() const;                       // 1 while the voice sounds
        bool beat() const;                              // the BEAT lamp

        // The sequencer (sequencer.h): a button of the panel, at the coming block's start; what it shows; the voice
        // changes and voices to store it asked for (Voice::kNoVoice: none). The audio thread's.
        void sequencerButton (int button, bool down);
        Sequencer::Status sequencerStatus() const;
        int takeVoiceChange();
        int takeStore();
        // Its memory as text, for the project (any thread: a block that runs meanwhile leaves the sequencer alone)
        std::string sequencesText() const;
        void setSequencesText (const std::string& text);

        // The panel's settings the buttons changed (Voice::Request): the plugin sets its parameters to them. The
        // waves built from harmonics: one being built (the OCTAVE lamps blink), their memory as text, as above.
        int takeRequests (std::array<Voice::Request, Voice::kMaxRequests>& out);
        bool buildingWave() const;
        std::string wavesText() const;
        void setWavesText (const std::string& text);
        // The arpeggiator's memory as text ("60 64 67"), as above: the audio thread copies it out each block and takes
        // a new one in at the next
        std::string arpMemoryText() const;
        void setArpMemoryText (const std::string& text);
        // The loaded wavetables (which 0, 1; null: none), as above: the audio thread takes a new one in at its next
        // block
        void setWavetable (int which, std::shared_ptr<const Wavetable> table);
        std::shared_ptr<const Wavetable> wavetable (int which) const;
        int frameTablesMade() const;                    // for the checks

    private:
        static constexpr int kQuietBlocks = 4;          // the decimator's tail has run out by then
        static constexpr int kMaxEvents = 512;

        enum EventKind { kOn, kOff, kAllOff, kPedalDown, kPedalUp, kPulse, kButton };
        struct Event
        {
            int sample = 0, kind = kOn;
            long long value = 0;
        };

        void add (int sample, int kind, long long value);
        void apply (const Event& event);

        Settings settings_;
        std::unique_ptr<Voice> voice_;
        std::unique_ptr<VoiceOutput> output_;
        std::unique_ptr<vital::Decimator> decimator_;
        std::array<Event, kMaxEvents> events_ {};
        int eventCount_ = 0;
        // the sequencer's memory is read and written under this; buttons that came while it was taken wait here
        mutable std::mutex sequences_;
        std::array<long long, 32> deferred_ {};
        int deferredCount_ = 0;
        // the arpeggiator's memory: what the voice holds (copied each block) and one to give it
        std::array<int, key::kMaxHeld> memoryShown_ {}, memoryGiven_ {};
        int memoryShownCount_ = 0, memoryGivenCount_ = 0, memoryGivenVersion_ = 0, memoryTakenVersion_ = 0;
        // the wavetables given to the voice; the ones before them are kept until the next come, so the voice never
        // lets go of the last hold on one
        std::array<std::shared_ptr<const Wavetable>, 2> tablesGiven_, tablesBefore_;
        int tablesGivenVersion_ = 0, tablesTakenVersion_ = 0;
        std::vector<float> rendered_;
        double sampleRate_ = 48000.0;
        int oversample_ = 2, quietBlocks_ = kQuietBlocks;
        bool hostPlaying_ = false;
        double hostQuarters_ = 0.0, hostBpm_ = 120.0;
        double freeQuarters_ = 0.0;             // where the clock stands while the host does not play
    };
}
