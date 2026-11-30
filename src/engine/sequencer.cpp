#include "sequencer.h"

#include <cstdlib>
#include <cstring>
#include <sstream>

namespace oxide
{
    namespace
    {
        // an event's letter in the sequences' text
        const char* const kLetters = "NLTRPVC";
        const int kNumbers[Sequencer::kCount] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24 };
    }

    Sequencer::Sequencer (Player& player) : player_ (player)
    {
        startRun (normal_, selected_, false);
        normal_.running = false;
    }

    int Sequencer::slot (int number)
    {
        if (number >= 1 && number <= 12)
            return number - 1;
        if (number >= 15 && number <= 24)
            return number - 3;
        return -1;
    }

    int Sequencer::used() const
    {
        int total = 0;
        for (const int size : sizes_)
            total += size;
        return total;
    }

    bool Sequencer::running() const
    {
        return normal_.running || immediate_.running || audition_ > 0 || stepHeld_ != 0 || queued_ != 0 || waiting_ != 0;
    }

    // ---- the buttons ----

    void Sequencer::press (int button)
    {
        if (button < 0 || button >= kNumButtons)
            return;
        down_[(size_t) button] = true;
        used_[(size_t) button] = false;
        switch (button)
        {
            case kOsc1:
            case kOsc2:
                // both waveform buttons down together: let go without a key they clear the edit waveform
                if (down_[(size_t) (button == kOsc1 ? kOsc2 : kOsc1)])
                    bothOsc_ = true;
                break;
            case kStepOn:
                if (! editing_ && keysDown_ > 0)
                    break;                              // a key held: it sets only the arpeggiator's direction
                if (editing_)
                {
                    if (keysDown_ > 0)
                    {
                        // a tie: the note held goes on for another beat; nothing changes in it, the BEAT lamp flashes
                        if (enter ({ kTie, 0 }))
                            player_.seqFlash();
                        used_[(size_t) kStepOn] = true;
                    }
                    else
                    {
                        stepOn();
                        stepHeld_ = 1;
                        stepBeats_ = 0;
                    }
                }
                else if (! normal_.running)
                {
                    // START: from the beginning, once through
                    repeat_ = false;
                    startRun (normal_, selected_, false);
                    player_.seqStartClock();
                }
                else
                {
                    // REPEAT: it plays on indefinitely
                    repeat_ = true;
                    normal_.loop = true;
                }
                break;
            case kStepBack:
                if (! editing_ && keysDown_ > 0)
                    break;
                if (editing_)
                {
                    stepBack();
                    stepHeld_ = -1;
                    stepBeats_ = 0;
                }
                else if (repeat_)
                {
                    // the repeat cancelled: it plays on to its end
                    repeat_ = false;
                    normal_.loop = false;
                }
                else if (normal_.running)
                {
                    normal_.running = false;
                    player_.seqRelease();
                }
                break;
            case kSpace:
                if (editing_)
                {
                    if (keysDown_ == 0 && enter ({ kRest, 0 }))
                        player_.seqNoise();
                }
                else
                    player_.seqSpace (true);
                break;
            case kDelete:
                if (editing_)
                {
                    if (down_[(size_t) kInsert])
                    {
                        // INSERT + DELETE: the whole sequence cleared
                        clear();
                        down_[(size_t) kInsert] = false;
                    }
                    else
                        erase();
                }
                break;
            case kEndEdit:
                // both STEP buttons: the edit ends; in STANDBY the arpeggiator goes up and down
                if (editing_)
                    endEdit();
                else
                    player_.seqArp (kEndEdit);
                break;
            default:
                break;                                  // SEQ, STORE, VOICE, INSERT, REPEAT EVENT, OSC wait for a key or their release
        }
    }

    void Sequencer::release (int button)
    {
        if (button < 0 || button >= kNumButtons || ! down_[(size_t) button])
            return;
        down_[(size_t) button] = false;
        const bool alone = ! used_[(size_t) button];
        switch (button)
        {
            case kSeq:
                // let go with no key (RESET): editing, a jump to the start; else the sequence back to its start,
                // playing or not
                if (alone && ! down_[(size_t) kStore])
                {
                    if (editing_)
                    {
                        cursor_ = 0;
                        replacing_ = sizes_[(size_t) slot (edited_)] > 0;
                        last_ = -1;
                    }
                    else
                    {
                        const bool was = normal_.running;
                        startRun (normal_, selected_, repeat_);
                        normal_.running = was;
                    }
                }
                break;
            case kRepeatEvent:
                // let go with no key (JUMP TO END): ready to add events at the end
                if (alone && editing_)
                {
                    cursor_ = sizes_[(size_t) slot (edited_)];
                    replacing_ = false;
                    last_ = -1;
                }
                break;
            case kVoice:
                // let go with no key: the PANEL voice (in a chain being edited, a change to it)
                if (alone && ! down_[(size_t) kStore])
                {
                    if (editing_ && ! simple (edited_))
                    {
                        if (enter ({ kVoiceChange, (std::int16_t) kPanelVoice }))
                            player_.seqFlash();
                    }
                    player_.seqVoice (kPanelVoice);
                }
                break;
            case kStepOn:
            case kStepBack:
                stepHeld_ = 0;
                if (! editing_)
                    player_.seqArp (button);            // the arpeggiator's direction
                break;
            case kInsert:
            case kDelete:
                // in STANDBY: the arpeggiator's MEMORY or HANDS-ON mode
                if (alone && ! editing_)
                    player_.seqArp (button);
                break;
            case kSpace:
                player_.seqSpace (false);
                break;
            case kTune:
            case kInterval:
                // "the effect of tuning to key 0 can be achieved by simply pressing TUNE/TRANSPOSE and then releasing it"
                if (alone)
                    player_.seqTune (button == kInterval, 0);
                break;
            case kOsc1:
            case kOsc2:
                // OSC 1 + OSC 2 let go without a key: CLEAR EDIT
                if (alone && bothOsc_)
                {
                    player_.seqClearEdit();
                    bothOsc_ = false;
                }
                if (! down_[(size_t) kOsc1] && ! down_[(size_t) kOsc2])
                    bothOsc_ = false;
                break;
            default:
                break;
        }
    }

    // ---- the keys ----

    bool Sequencer::key (int note, bool down)
    {
        if (note < 0 || note > 127)
            return false;
        if (! down)
        {
            if (taken_[(size_t) note])
            {
                taken_[(size_t) note] = false;
                return true;
            }
            if (keys_[(size_t) note])
            {
                keys_[(size_t) note] = false;
                --keysDown_;
            }
            return false;
        }

        // a key with a button held is a command: it does not sound
        const int number = note - key::kZero;
        auto take = [this, note] (int first, int second)
        {
            down_[(size_t) first] = false;
            if (second >= 0)
                down_[(size_t) second] = false;
            taken_[(size_t) note] = true;
            return true;
        };
        if (down_[(size_t) kSeq] && down_[(size_t) kStore])
        {
            if (slot (number) >= 0)
                startEdit (number);
            return take (kSeq, kStore);
        }
        if (down_[(size_t) kVoice] && down_[(size_t) kStore])
        {
            if (number >= -12 && number <= -1)
                player_.seqStore (-number);
            return take (kVoice, kStore);
        }

        // SEMITONE: TUNE / TRANSPOSE or INTERVAL + a key of the marked range; "using keys outside the marked range has
        // no effect"
        if (down_[(size_t) kTune] || down_[(size_t) kInterval])
        {
            const bool interval = down_[(size_t) kInterval];
            if (number >= -7 && number <= 7)
                player_.seqTune (interval, number);
            return take (interval ? kInterval : kTune, -1);
        }

        // the waveform buttons: a special waveform, a harmonic in or out, the edit waveform stored
        const int oscillators = (down_[(size_t) kOsc1] ? 1 : 0) | (down_[(size_t) kOsc2] ? 2 : 0);
        if (oscillators != 0)
        {
            used_[(size_t) kOsc1] = used_[(size_t) kOsc2] = true;
            taken_[(size_t) note] = true;
            if (number >= 1 && number <= 24 && ! down_[(size_t) kStore])
            {
                // INS (OSC 1) or DEL (OSC 2) + key: the button stays down for more
                player_.seqHarmonic (number, (oscillators & 1) != 0);
                return true;
            }
            if (down_[(size_t) kStore])
            {
                if (number >= -12 && number <= -8)
                    player_.seqStoreWave (-number - 7);
                down_[(size_t) kStore] = false;
            }
            else if (number >= -12 && number <= -3)
                player_.seqWave (oscillators, -number - 2);             // -3 FULL ORGAN ... -12 the fifth programmable
            else if (number == 0)
                player_.seqWave (oscillators, kEditSpecial);
            else if (number == -1 || number == -2)
                player_.seqWave (oscillators, kTableSpecial - number - 1);  // the loaded wavetable 1 or 2
            down_[(size_t) kOsc1] = down_[(size_t) kOsc2] = false;
            bothOsc_ = false;
            return true;
        }
        if (down_[(size_t) kSeq])
        {
            if (number >= -12 && number <= -1)
                playImmediate (-number);
            else if (editing_ && ! simple (edited_) && simple (number))
            {
                // a simple sequence into the chain: it plays out at once
                if (enter ({ kChain, (std::int16_t) number }))
                    playImmediate (number);
            }
            else if (slot (number) >= 0)
                select (number);
            return take (kSeq, -1);
        }
        if (down_[(size_t) kVoice])
        {
            if (number >= -12 && number <= 24)
            {
                if (editing_ && ! simple (edited_))
                {
                    if (enter ({ kVoiceChange, (std::int16_t) number }))
                        player_.seqFlash();
                }
                player_.seqVoice (number);
            }
            return take (kVoice, -1);
        }
        if (down_[(size_t) kRepeatEvent])
        {
            if (editing_ && number >= 1 && number <= 24 && enter ({ kRepeat, (std::int16_t) number }))
                audition_ = number - 1;
            return take (kRepeatEvent, -1);
        }

        // a note: editing, it enters the sequence - legato when another key is still down - and sounds as the
        // keyboard plays it
        if (editing_)
            enter ({ keysDown_ > 0 ? kLegato : kNote, (std::int16_t) note });
        if (! keys_[(size_t) note])
        {
            keys_[(size_t) note] = true;
            ++keysDown_;
        }
        return false;
    }

    void Sequencer::keysUp()
    {
        keys_.fill (false);
        taken_.fill (false);
        keysDown_ = 0;
    }

    // ---- editing ----

    bool Sequencer::enter (Event event)
    {
        const int s = slot (edited_);
        if (s < 0)
            return false;
        int& size = sizes_[(size_t) s];
        auto& list = events_[(size_t) s];
        const bool insert = down_[(size_t) kInsert] || ! replacing_ || cursor_ >= size;
        if (insert)
        {
            if (size >= kLongest || used() >= kRoom)
            {
                ++refused_;                             // "there will be NO RESPONSE"
                return false;
            }
            for (int i = size; i > cursor_; --i)
                list[(size_t) i] = list[(size_t) i - 1];
            list[(size_t) cursor_] = event;
            ++size;
            last_ = cursor_;
            ++cursor_;
            replacing_ = false;
            if (down_[(size_t) kInsert])
            {
                down_[(size_t) kInsert] = false;
                used_[(size_t) kInsert] = true;
            }
        }
        else
        {
            // "the event just played during stepping is REPLACED by the next ENTRY command"
            list[(size_t) cursor_] = event;
            last_ = cursor_;
        }
        return true;
    }

    void Sequencer::sound (const Event& event)
    {
        // an event played as it was entered
        switch (event.kind)
        {
            case kNote:
            case kLegato:
                player_.seqNote (event.value, event.kind == kNote);
                player_.seqGate (false);
                break;
            case kTie:          player_.seqFlash(); break;
            case kRest:         player_.seqNoise(); break;
            case kRepeat:       audition_ = event.value - 1; break;
            case kVoiceChange:  player_.seqVoice (event.value); player_.seqFlash(); break;
            case kChain:        playImmediate (event.value); break;
            default:            break;
        }
    }

    void Sequencer::stepOn()
    {
        const int s = slot (edited_);
        const int size = sizes_[(size_t) s];
        // from the event just played the next one; from a place between events the one after it
        const int target = replacing_ ? cursor_ + 1 : cursor_;
        if (target < size)
        {
            cursor_ = last_ = target;
            replacing_ = true;
            sound (events_[(size_t) s][(size_t) target]);
        }
        else if (target == size && replacing_)
        {
            // one more step beyond the last event: nothing plays, the BEAT lamp flashes; entries go on at the end
            cursor_ = size;
            replacing_ = false;
            last_ = -1;
            player_.seqFlash();
        }
    }

    void Sequencer::stepBack()
    {
        const int target = cursor_ - 1;
        if (target < 0)
            return;                                     // at the beginning it has no effect
        cursor_ = last_ = target;
        replacing_ = true;
        sound (events_[(size_t) slot (edited_)][(size_t) target]);
    }

    void Sequencer::erase()
    {
        const int s = slot (edited_);
        int& size = sizes_[(size_t) s];
        if (last_ < 0 || last_ >= size)
            return;
        auto& list = events_[(size_t) s];
        sound (list[(size_t) last_]);                   // "the deleted event plays to confirm the operation"
        for (int i = last_; i < size - 1; ++i)
            list[(size_t) i] = list[(size_t) i + 1];
        --size;
        cursor_ = last_;
        replacing_ = false;
        last_ = last_ - 1;
    }

    void Sequencer::clear()
    {
        sizes_[(size_t) slot (edited_)] = 0;
        cursor_ = 0;
        replacing_ = false;
        last_ = -1;
    }

    void Sequencer::startEdit (int number)
    {
        normal_.running = immediate_.running = false;
        queued_ = waiting_ = audition_ = 0;
        repeat_ = false;
        player_.seqRelease();
        editing_ = true;
        edited_ = selected_ = number;
        cursor_ = sizes_[(size_t) slot (number)];       // at the END of what is there
        replacing_ = false;
        last_ = -1;
    }

    void Sequencer::endEdit()
    {
        // STANDBY, ready to play the sequence just edited
        editing_ = false;
        stepHeld_ = 0;
        startRun (normal_, selected_, false);
        normal_.running = false;
    }

    void Sequencer::select (int number)
    {
        editing_ = false;
        stepHeld_ = 0;
        repeat_ = false;
        normal_.running = false;
        player_.seqRelease();
        selected_ = number;
        startRun (normal_, number, false);
        normal_.running = false;
    }

    // ---- playing ----

    void Sequencer::startRun (Run& run, int number, bool loop)
    {
        run.frames[0] = Frame { number, 0, 0, -1 };
        run.depth = 1;
        run.loop = loop;
        run.running = true;
    }

    void Sequencer::playImmediate (int number)
    {
        if (! simple (number))
            return;
        if (immediate_.running)
        {
            queued_ = number;                           // only ONE can follow the one playing
            return;
        }
        if (normal_.running && normal_.depth > 1)
        {
            waiting_ = number;                          // a chained simple sequence finishes first
            return;
        }
        startRun (immediate_, number, false);
        player_.seqStartClock();
    }

    bool Sequencer::next (Run& run, Event& out, bool apply)
    {
        for (int guard = 0; guard < 4 * kRoom; ++guard)
        {
            if (run.depth <= 0)
                return false;
            Frame& frame = run.frames[(size_t) run.depth - 1];
            const int s = slot (frame.number);
            if (s < 0)
                return false;
            const auto& list = events_[(size_t) s];
            const int size = sizes_[(size_t) s];
            int at = 0;
            if (frame.repeatLeft > 0 && frame.repeatOf >= 0 && frame.repeatOf < size)
            {
                --frame.repeatLeft;
                at = frame.repeatOf;
            }
            else
            {
                frame.repeatLeft = 0;
                if (frame.index >= size)
                {
                    if (run.depth > 1)
                    {
                        --run.depth;                    // back in the chain
                        continue;
                    }
                    if (run.loop && size > 0)
                    {
                        frame.index = 0;
                        continue;
                    }
                    return false;
                }
                at = frame.index++;
                if (list[(size_t) at].kind == kRepeat)
                {
                    // "repeat previous event": that many in all - the event once more now, the rest on the beats after
                    if (at == 0 || list[(size_t) at - 1].kind == kRepeat || list[(size_t) at].value < 2)
                        continue;
                    frame.repeatOf = at - 1;
                    frame.repeatLeft = list[(size_t) at].value - 2;
                    at = at - 1;
                }
            }
            const Event& event = list[(size_t) at];
            if (event.kind == kVoiceChange)
            {
                if (apply)
                    player_.seqVoice (event.value);
                continue;                               // a voice change takes no beat
            }
            if (event.kind == kChain)
            {
                const int inner = slot (event.value);
                if (run.depth < 2 && simple (event.value) && inner >= 0 && sizes_[(size_t) inner] > 0)
                    run.frames[(size_t) run.depth++] = Frame { event.value, 0, 0, -1 };
                continue;
            }
            out = event;
            return true;
        }
        return false;
    }

    void Sequencer::playBeat (Run& run)
    {
        Event event;
        if (! next (run, event, true))
        {
            run.running = false;
            player_.seqRelease();
            return;
        }
        switch (event.kind)
        {
            case kNote:     player_.seqNote (event.value, true); break;
            case kLegato:   player_.seqNote (event.value, false); break;
            case kRest:     return;                     // the note before it runs out its own gate
            case kTie:
            default:        break;
        }
        // the gate holds on through the ties and legato notes that follow; else GATE TIME from this beat
        Run ahead = run;
        Event following;
        const bool more = next (ahead, following, false);
        player_.seqGate (more && (following.kind == kTie || following.kind == kLegato));
    }

    void Sequencer::beat()
    {
        // a step button held: after missing a beat, a step every beat
        if (stepHeld_ != 0 && editing_ && ++stepBeats_ >= 2)
        {
            if (stepHeld_ > 0)
                stepOn();
            else
                stepBack();
        }
        // the beats of top C that sound an entered repeat
        if (audition_ > 0)
        {
            --audition_;
            player_.seqNote (key::kTopC, true);
            player_.seqGate (false);
            return;
        }
        if (waiting_ != 0 && ! (normal_.running && normal_.depth > 1) && ! immediate_.running)
        {
            startRun (immediate_, waiting_, false);
            waiting_ = 0;
        }
        // an immediate play first; the normal playback waits for it
        if (immediate_.running)
        {
            playBeat (immediate_);
            if (! immediate_.running && queued_ != 0)
            {
                startRun (immediate_, queued_, false);
                queued_ = 0;
            }
            return;
        }
        if (normal_.running)
            playBeat (normal_);
    }

    Sequencer::Status Sequencer::status() const
    {
        Status s;
        s.editing = editing_;
        s.running = normal_.running || immediate_.running;
        s.repeat = repeat_;
        s.replacing = replacing_;
        s.number = editing_ ? edited_ : selected_;
        s.chain = ! simple (s.number);
        s.size = sizes_[(size_t) slot (s.number)];
        s.place = editing_ ? cursor_ : (normal_.depth > 0 ? normal_.frames[0].index : 0);
        s.free = kRoom - used();
        for (int b = 0; b < kNumButtons; ++b)
            if (down_[(size_t) b])
                s.held |= 1 << b;
        s.refused = refused_;
        return s;
    }

    // ---- the memory as text ----

    std::string Sequencer::text() const
    {
        std::string out = "selected " + std::to_string (selected_) + "\n";
        for (const int number : kNumbers)
        {
            const int s = slot (number);
            if (sizes_[(size_t) s] == 0)
                continue;
            out += std::to_string (number);
            for (int i = 0; i < sizes_[(size_t) s]; ++i)
            {
                const Event& event = events_[(size_t) s][(size_t) i];
                out += ' ';
                out += kLetters[event.kind < 7 ? event.kind : kRest];
                if (event.kind != kTie && event.kind != kRest)
                    out += std::to_string (event.value);
            }
            out += '\n';
        }
        return out;
    }

    void Sequencer::setText (const std::string& text)
    {
        sizes_.fill (0);
        int selected = 1;
        std::istringstream lines (text);
        std::string line;
        while (std::getline (lines, line))
        {
            std::istringstream words (line);
            std::string first;
            if (! (words >> first))
                continue;
            if (first == "selected")
            {
                words >> selected;
                continue;
            }
            const int s = slot (std::atoi (first.c_str()));
            if (s < 0)
                continue;
            std::string word;
            while (words >> word && sizes_[(size_t) s] < kLongest && used() < kRoom)
            {
                const char* found = std::strchr (kLetters, word[0]);
                if (found == nullptr)
                    continue;
                Event event;
                event.kind = (std::uint8_t) (found - kLetters);
                event.value = word.size() > 1 ? (std::int16_t) std::atoi (word.c_str() + 1) : (std::int16_t) 0;
                events_[(size_t) s][(size_t) sizes_[(size_t) s]++] = event;
            }
        }
        // STANDBY, ready to play the sequence that was selected
        editing_ = repeat_ = false;
        immediate_.running = false;
        queued_ = waiting_ = audition_ = stepHeld_ = 0;
        down_.fill (false);
        selected_ = slot (selected) >= 0 ? selected : 1;
        startRun (normal_, selected_, false);
        normal_.running = false;
    }
}
