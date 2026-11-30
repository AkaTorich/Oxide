// Oxide: what the instrument's processor does with the keys (owner's manual: pages 3.5 - 3.7, section 7) - which key
// each oscillator plays and which key "takes effect" (the voice triggers its envelopes from that, page 5.2).
//   NORM: one key sounds, the newest ("new note priority keyboard"); letting it go goes back to the newest key still
//     held.
//   DUO: "two notes can be played simultaneously": oscillator 1 plays the lowest key held, oscillator 2 the highest.
//   ARP: the keys stepped through at the tempo clock - up, down or up and down. "The arpeggiator itself does not
//     trigger the envelope generators" (page 7.1): the keyboard or the repeats do.
//     HANDS-ON (DELETE): "the arpeggiator will only run through the keys which are actually being held down"; with
//     all of them let go the oscillators stay on the last one.
//     MEMORY (INSERT): "you can continue adding more notes into the arpeggiator memory as long as AT LEAST ONE KEY or
//     the SPACE BUTTON is held down. After ALL keys (and the space button) have been released, the next key or the
//     space button will clear the memory" - the arpeggio runs on, held or not.
//   HOLD (positions 4 - 6): "the effect of HOLD is to simulate the effect of holding down a key of the keyboard": the
//     keys stay held when let go, until a key is played with none down.
//   The sustain pedal keeps the keys it finds let go until it is let go itself.
// held() is the gate: a key under a hand, or kept by HOLD or the pedal.
#pragma once

#include "calibration.h"
#include "settings.h"

#include <array>

namespace oxide
{
    class Keys
    {
    public:
        // What a key, a pulse or the pedal did
        struct Effect
        {
            bool moved = false;         // the oscillators' keys changed: they glide (or jump) to them
            bool legato = false;        // ... while another key was held (AUTO glides only then)
            bool took = false;          // a key took effect (MULT triggers)
            bool alone = false;         // a key was played with no other key down (SGL triggers)
        };

        Effect setMode (int function, int direction, bool memory);
        Effect press (int key);
        Effect release (int key);
        Effect pedal (bool down);
        // The SPACE button (it holds the arpeggiator's memory open, or clears it)
        void space (bool down);
        // A pulse of the clock: the arpeggiator's next key
        Effect step();
        void clear();

        bool held() const                           { return count_ > 0; }
        int key1() const                            { return key1_; }
        int key2() const                            { return key2_; }
        // The keys the arpeggiator steps through, in order of pitch; how many
        int arpKeys (std::array<int, key::kMaxHeld>& keys) const;
        // The arpeggiator's memory as played, and set (a preset, a project)
        int remembered (std::array<int, key::kMaxHeld>& keys) const;
        void setRemembered (const int* keys, int count);

    private:
        int kind() const                            { return function_ % 3; }  // kNorm, kArp, kDuo
        bool holding() const                        { return function_ >= kNormHold; }
        bool remembering() const                    { return memory_ && kind() == kArp; }
        static void removeFrom (std::array<int, key::kMaxHeld>& list, int& count, int key);
        void dropLetGo();                           // the keys no hand holds any more
        Effect choose (bool legato);                // the oscillators' keys from the keys held

        std::array<int, key::kMaxHeld> held_ {};    // in the order they were played
        std::array<int, key::kMaxHeld> remembered_ {};  // the arpeggiator's memory
        std::array<bool, 128> down_ {};             // under a hand
        int count_ = 0, downCount_ = 0, rememberedCount_ = 0;
        bool pedal_ = false, memory_ = false, spaceDown_ = false;
        int function_ = kNorm, direction_ = kArpUpDown;
        int key1_ = key::kMiddle, key2_ = key::kMiddle;
        int arpPlace_ = 0, arpWay_ = 1;
    };
}
