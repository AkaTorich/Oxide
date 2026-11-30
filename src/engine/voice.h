// Oxide: the instrument's one voice (two oscillators on one key, or on two in DUO), run at the voice's rate - a
// multiple of the host's: the keys (keys.h), the tempo clock and its repeats, the glides, the LFO with INTRO and the
// MOD wheel, the two envelopes, the two digital oscillators and the noise, the mix into the filter (OSC BALANCE, NOISE
// BALANCE, FILTER DRIVE), the filter's two sections and the VCA. What the processor computes from them - the pitches,
// the waves' band limits, the cutoff CVs - is taken every fourth sample; the envelopes and the sound every sample.
#pragma once

#include "envelope.h"
#include "glide.h"
#include "keys.h"
#include "lfo.h"
#include "oscar_filter.h"
#include "oscillator.h"
#include "sequencer.h"
#include "settings.h"
#include "vca.h"
#include "wave_memory.h"
#include "wavetable.h"

namespace oxide
{
    // The instrument's voice; its sequencer (sequencer.h) plays it like a hand on the keys
    class Voice : private Sequencer::Player
    {
    public:
        static constexpr int kNoVoice = Sequencer::kNoVoice;

        Voice();

        void prepare (double sampleRate);           // the voice's rate
        void setSettings (const Settings& settings);    // once a block

        void press (int key);
        void release (int key);
        void pedal (bool down);
        void allOff();
        void bend (double value)                    { bend_ = value; }     // -1 ... 1: the BEND wheel
        void wheel (double value)                   { wheel_ = value; }    // 0 ... 1: the MOD wheel
        // A pulse of the external clock: the host's sixteenth `index` (counted from the song's start)
        void externalPulse (long long index);

        // `numSamples` samples at the voice's rate, as a share of the output's full scale
        void process (float* out, int numSamples);
        // While nothing sounds and no key is held, nothing is computed: only the clocks move on
        void idle (int numSamples);

        bool busy() const;                          // a key held, the VCA open, a gate still on, the sequencer playing
        bool sounding() const                       { return ! volume_.idle(); }
        bool beat() const                           { return beatLeft_ > 0; }

        // The sequencer: its buttons, what it shows, its memory as text. `usable` false: its memory is being read or
        // written elsewhere - for that block it is left alone (keys play as keys).
        void sequencerUsable (bool usable)          { sequencerUsable_ = usable; }
        void sequencerButton (int button, bool down);
        Sequencer::Status sequencerStatus() const   { return sequencer_.status(); }
        std::string sequencesText() const           { return sequencer_.text(); }
        void setSequencesText (const std::string& text)     { sequencer_.setText (text); }
        // A voice change the sequencer asked for (a key number, Sequencer::kPanelVoice) and a voice to store
        // (programmable voice 1 ... 12): kNoVoice when none; taken once
        int takeVoiceChange()                       { const int v = voiceChange_; voiceChange_ = kNoVoice; return v; }
        int takeStore()                             { const int v = store_; store_ = kNoVoice; return v; }

        // The panel's settings the buttons changed (a special waveform chosen with a key, the arpeggiator's modes set
        // with the STEP, INSERT and DELETE buttons, TRANSPOSE and INTERVAL set with SEMITONE's buttons): the plugin
        // sets its parameters to them; taken once
        enum RequestKind { kRequestOsc1Special, kRequestOsc2Special, kRequestArpDirection, kRequestArpMemory,
                           kRequestTranspose, kRequestInterval };
        struct Request
        {
            int kind = 0, value = 0;
        };
        static constexpr int kMaxRequests = 8;
        int takeRequests (std::array<Request, kMaxRequests>& out);

        // The waves built from harmonics: a slice of their building (once a block), whether one is being built,
        // their memory as text
        void workWaves();
        bool buildingWave() const                   { return waves_.building(); }
        std::string wavesText() const               { return waves_.text(); }
        void setWavesText (const std::string& text) { waves_.setText (text); }
        // The arpeggiator's memory
        int arpMemory (std::array<int, key::kMaxHeld>& keys) const   { return keys_.remembered (keys); }
        void setArpMemory (const int* keys, int count)              { keys_.setRemembered (keys, count); }
        // The loaded wavetables (0, 1; null: none). An oscillator whose special waveform is one of them walks through
        // its frames: PW sets the place; with the WAVEFORM switch at PWM the oscillator's own slow LFO sweeps from the
        // first frame as far as PW says, and back
        void setWavetable (int which, std::shared_ptr<const Wavetable> table)   { wavetables_[(size_t) which] = std::move (table); }
        int frameTablesMade() const                 { return frameTables_[0].made() + frameTables_[1].made(); }

    private:
        // Sequencer::Player
        void seqNote (int key, bool trigger) override;
        void seqGate (bool hold) override;
        void seqRelease() override;
        void seqNoise() override;
        void seqVoice (int key) override            { voiceChange_ = key; }
        void seqStore (int place) override          { store_ = place; }
        void seqFlash() override;
        void seqStartClock() override;
        void seqWave (int oscillators, int special) override;
        void seqHarmonic (int harmonic, bool insert) override;
        void seqClearEdit() override                { waves_.clearEdit(); }
        void seqStoreWave (int place) override      { waves_.store (place); }
        void seqSpace (bool down) override          { keys_.space (down); }
        void seqArp (int button) override;
        void seqTune (bool interval, int semitones) override  { request (interval ? kRequestInterval : kRequestTranspose, semitones + 7); }
        void request (int kind, int value);

        void applyKeys (const Keys::Effect& effect, bool pressed);
        void gatesOff();
        void pulse();
        void control();
        void setWave (Oscillator& oscillator, int which, int wave, int special, int points, double increment, double pwmPhase);
        double coefficient (double octaves) const;
        bool clocked1() const;                      // the volume envelope follows the clock (RPT1, RPT1&2, EXT)
        bool clocked2() const;                      // the filter envelope does (RPT2, RPT1&2, EXT)

        Settings s_;
        double rate_ = 96000.0;
        Keys keys_;
        Glide glide1_, glide2_;
        Envelope volume_ { true }, filter_ { false };
        Lfo lfo_;
        Oscillator osc1_, osc2_;
        circuit::Random noise_ { 5837 };
        circuit::Coupling inCap1_, inCap2_;
        FilterSection section1_, section2_;
        Vca vca_;

        double bend_ = 0.0, wheel_ = 0.0;
        double clockPhase_ = 0.0;
        int gateLeft1_ = 0, gateLeft2_ = 0, beatLeft_ = 0;

        // the sequencer and the gate of its notes (-1 held on, 0 off, else samples left), the burst of noise
        Sequencer sequencer_ { *this };
        bool sequencerUsable_ = true;
        int seqGateLeft_ = 0, noiseLeft_ = 0;
        int voiceChange_ = kNoVoice, store_ = kNoVoice;
        std::array<Request, kMaxRequests> requests_ {};
        int requestCount_ = 0;

        // the waves built from harmonics; the special waveform each oscillator plays (Special)
        WaveMemory waves_;
        int special1_ = kSwitchWave, special2_ = kSwitchWave;
        // the loaded wavetables; the tables of the frames each oscillator plays
        std::array<std::shared_ptr<const Wavetable>, 2> wavetables_;
        std::array<FrameTables, 2> frameTables_;
        staircase::Scratch frameScratch_;
        double place_ = 0.0;                            // PW as the place in a wavetable, 0 ... 1
        double introTime_ = 1.0e9;
        double pwmPhase1_ = 0.0, pwmPhase2_ = 0.25;

        // taken every fourth sample
        int tick_ = 0;
        double increment1_ = 0.0, increment2_ = 0.0, g1_ = 0.01, g2_ = 0.01;

        // set once a block from the panel
        int wave1_ = kSaw, wave2_ = kSaw, points1_ = 128, points2_ = 128;
        bool tracks_ = true, highPass1_ = false, highPass2_ = false;
        double level1_ = 0.0, level2_ = 0.0, levelNoise_ = 0.0;
        double resonance_ = 0.0, volumeDb_ = 0.0, gateSamples_ = 1.0, clockIncrement_ = 0.0, lfoIncrement_ = 0.0;
        double width_ = 0.5, registerSemis_ = 0.0, tuneSemis_ = 0.0, bendSemis_ = 0.0, osc2Semis_ = 0.0;
        double lfoPitch_ = 0.0, modPitch_ = 0.0, lfoFilter_ = 0.0, modFilter_ = 0.0;
        double frequency_ = 5.0, envOctaves_ = 0.0, separation_ = 0.0, introDelay_ = 0.0;
    };
}
