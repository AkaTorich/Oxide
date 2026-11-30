// Oxide: the instrument's sequencer (owner's manual, section 8; the MIDI version's space of 1500 events). 22 sequences,
// numbered as the keys that choose them: 1 ... 12 the simple ones (notes, tied and legato notes, spaces, repeats), 15
// ... 24 the chains (the same, and voice changes and the simple sequences, "in any order or combination"). One sequence
// holds up to 255 events; all of them together 1500 ("there will be NO RESPONSE if the sequencer space runs out").
// It is worked with the panel's buttons and the keys, as the instrument's is (a key is numbered from key 0, key::kZero):
//   STANDBY (it is in it whenever it is not playing or editing):
//     SEQ + key 1 ... 12 or 15 ... 24   selects a sequence ready to play (one that plays stops)
//     STEP->                            starts it, played through once; pressed again while it plays: it repeats
//     <-STEP                            cancels the repeat (it plays to its end), else stops it at once
//     SEQ, let go (RESET)               back to its start, whether it plays or not
//     SEQ + key -1 ... -12              plays that simple sequence at once ("immediate"): a sequence that plays waits
//                                       for it and goes on after it; one more can be asked for while one plays
//     VOICE + key -12 ... 24            chooses a voice; VOICE + STORE + key -1 ... -12 stores the panel's voice
//   EDITING (SEQ + STORE + key 1 ... 12 or 15 ... 24: from the sequence's end on):
//     a key, no other down              a note; a key before the last is let go: a legato note (no trigger)
//     STEP-> while a key is held        ties that note on for another beat
//     SPACE, no key down                a space (a burst of noise sounds)
//     REPEAT EVENT + key 1 ... 24       repeats the event before it, to that many in all (sounded as beats of top C)
//     chains: VOICE + key -12 ... 24    a voice change (VOICE alone: the PANEL voice); SEQ + key 1 ... 12: a simple
//                                       sequence (it plays out at once)
//     <-STEP, STEP->                    one event back or on, played (held: on at the tempo, after missing a beat)
//     SEQ, let go                       to the start;  REPEAT EVENT, let go: to the end
//     DELETE                            takes out the event just entered or played (it plays once more)
//     INSERT + an entry                 puts the event before the one just played
//     an entry after a step             replaces the event just played
//     INSERT + DELETE                   clears the whole sequence
//     END EDIT (both STEP buttons)      back to STANDBY; SEQ + key and SEQ + STORE + key end the edit as well
// An event is a beat of the tempo clock (TEMPO or the external pulses); a note's gate lasts GATE TIME, held on through
// the ties and legato notes that follow it. The sequencer plays the instrument through Player (the voice).
// The other commands of the buttons that work with the keys are here too:
//   the waveform buttons (section 9): OSC 1 / OSC 2 + key -3 ... -7 a PRE-SET special waveform for that oscillator,
//     + key -8 ... -12 a PROGRAMMABLE one, + key 0 the edit waveform (both buttons: both oscillators); beyond the
//     instrument, + key -1 or -2 the loaded wavetable 1 or 2 (wavetable.h); OSC 1 (INS) +
//     key 1 ... 24 inserts that harmonic into the edit waveform, OSC 2 (DEL) + key deletes it (the button stays down
//     for more); OSC 1 + OSC 2 let go without a key: CLEAR EDIT; OSC 1 or OSC 2 + STORE + key -8 ... -12 stores the
//     edit waveform there;
//   the arpeggiator's modes (section 7), in STANDBY: <-STEP let go: DOWN, STEP-> let go: UP, both (END EDIT): UP/DOWN,
//     DELETE let go: HANDS-ON, INSERT let go: MEMORY; a STEP button pressed with a key held does not start or stop
//     the sequencer; SPACE keeps the arpeggiator's memory open, or clears it;
//   SEMITONE (page 4.3): TUNE / TRANSPOSE + key -7 ... 7 tunes both oscillators that many semitones from standard,
//     INTERVAL + key oscillator 2 alone; a key outside the range does nothing; pressed and let go without a key, back
//     to 0.
#pragma once

#include "calibration.h"

#include <array>
#include <cstdint>
#include <string>

namespace oxide
{
    class Sequencer
    {
    public:
        static constexpr int kCount = 22;               // sequences 1 ... 12 and 15 ... 24
        static constexpr int kLongest = 255;            // events in one sequence
        static constexpr int kRoom = 1500;              // events in all of them
        static constexpr int kPanelVoice = 99;          // a change to the PANEL voice
        static constexpr int kNoVoice = -1000;          // no voice change asked for
        static constexpr int kEditSpecial = 11;         // the edit waveform among the special ones (settings.h)
        static constexpr int kTableSpecial = 12;        // the first loaded wavetable among them

        enum Button
        {
            kSeq, kStore, kVoice, kInsert, kDelete, kRepeatEvent, kStepBack, kStepOn, kSpace, kEndEdit, kOsc1, kOsc2,
            kTune, kInterval,
            kNumButtons
        };
        enum Kind : std::uint8_t { kNote, kLegato, kTie, kRest, kRepeat, kVoiceChange, kChain };

        struct Event
        {
            std::uint8_t kind = kRest;
            std::int16_t value = 0;                     // a note's key, a repeat's count, a voice's key number, a sequence
        };

        // What the sequencer has the instrument do
        class Player
        {
        public:
            virtual ~Player() = default;
            virtual void seqNote (int key, bool trigger) = 0;   // a key goes down; `trigger`: the envelopes start
            virtual void seqGate (bool hold) = 0;               // the note's gate: held on, or GATE TIME from now
            virtual void seqRelease() = 0;                      // the gate goes off now
            virtual void seqNoise() = 0;                        // the burst of noise an entered space makes
            virtual void seqVoice (int key) = 0;                // a voice change (a key number, or kPanelVoice)
            virtual void seqStore (int place) = 0;              // the panel's voice into programmable voice 1 ... 12
            virtual void seqFlash() = 0;                        // the BEAT lamp flashes
            virtual void seqStartClock() = 0;                   // the tempo clock starts again, with a beat at once
            // the waveform buttons: a special waveform (Special, settings.h) for oscillator 1 (bit 1) and / or 2
            // (bit 2); a harmonic of the edit waveform in or out; CLEAR EDIT; the edit waveform into programmable
            // place 1 ... 5
            virtual void seqWave (int oscillators, int special) = 0;
            virtual void seqHarmonic (int harmonic, bool insert) = 0;
            virtual void seqClearEdit() = 0;
            virtual void seqStoreWave (int place) = 0;
            // the arpeggiator: SPACE down or up; a button let go in STANDBY that sets its mode when it runs
            virtual void seqSpace (bool down) = 0;
            virtual void seqArp (int button) = 0;
            // SEMITONE: both oscillators (TUNE / TRANSPOSE) or oscillator 2 (INTERVAL) `semitones` from standard
            virtual void seqTune (bool interval, int semitones) = 0;
        };

        // What the window shows
        struct Status
        {
            bool editing = false, running = false, repeat = false, replacing = false, chain = false;
            int number = 1;                             // the sequence edited, or ready to play
            int place = 0, size = 0, free = kRoom;      // where in it (editing: the cursor; playing: the next event)
            int held = 0;                               // the buttons held down, a bit each
            int refused = 0;                            // counts the entries refused for want of space
        };

        explicit Sequencer (Player& player);

        void press (int button);
        void release (int button);
        // A key of the keyboard; true when the sequencer took it for a command (the instrument does not play it)
        bool key (int note, bool down);
        void keysUp();                                  // every key let go (all notes off)
        // A beat of the tempo clock
        void beat();
        // It plays (a sequence, an immediate one, the beats of an entered repeat) or a step button is held
        bool running() const;
        Status status() const;

        // The sequences as text: "selected 5", then a line a sequence: "1 N60 L62 T R P4", "15 C1 V5 C2"
        std::string text() const;
        void setText (const std::string& text);

    private:
        struct Frame
        {
            int number = 1, index = 0, repeatLeft = 0, repeatOf = -1;
        };
        struct Run
        {
            std::array<Frame, 2> frames {};             // the sequence, and a simple sequence a chain plays
            int depth = 0;
            bool running = false, loop = false;
        };

        static int slot (int number);                   // 1 ... 12 -> 0 ... 11, 15 ... 24 -> 12 ... 21, else -1
        static bool simple (int number)                 { return number >= 1 && number <= 12; }
        int used() const;
        bool enter (Event event);
        void sound (const Event& event);
        void stepOn();
        void stepBack();
        void erase();
        void clear();
        void startEdit (int number);
        void endEdit();
        void select (int number);
        static void startRun (Run& run, int number, bool loop);
        void playImmediate (int number);
        bool next (Run& run, Event& out, bool apply);
        void playBeat (Run& run);

        Player& player_;
        std::array<std::array<Event, kLongest>, kCount> events_ {};
        std::array<int, kCount> sizes_ {};
        std::array<bool, kNumButtons> down_ {}, used_ {};
        std::array<bool, 128> keys_ {}, taken_ {};      // keys down that sound; keys a command took
        int keysDown_ = 0;

        int selected_ = 1, edited_ = 1;
        bool editing_ = false, replacing_ = false, repeat_ = false;
        int cursor_ = 0, last_ = -1;
        Run normal_, immediate_;
        int queued_ = 0, waiting_ = 0;                  // immediate plays asked for: after the one playing; after a chained sequence
        int stepHeld_ = 0, stepBeats_ = 0;
        int audition_ = 0;                              // beats of top C still to sound for an entered repeat
        int refused_ = 0;
        bool bothOsc_ = false;                          // OSC 1 and OSC 2 were down together (CLEAR EDIT)
    };
}
