#include "layout.h"

#include "engine/sequencer.h"

namespace oxide::ui
{
    namespace
    {
        constexpr float kKnob = 36.0f, kRotary = 36.0f, kLamp = 8.0f, kButton = 24.0f;    // the switches have the pots' knobs
        constexpr float kFieldLeft = 166.0f, kFieldRight = 1201.0f, kFieldTop = 8.0f, kFieldBottom = 352.0f;
        constexpr float kPitch = 69.0f;                 // a column of the grid
        constexpr float kRow1 = 66.0f, kRow2 = 142.0f, kRow3 = 218.0f;     // the knobs' rows
        constexpr float kButtons = 290.0f;              // the push buttons' row
        constexpr float kAbove = 271.0f, kBelow = 309.0f;   // their names over and under them
        constexpr float kNotch = 22.0f;                 // half a gap the crossbars stand in

        float column (int c)                            { return kFieldLeft + kPitch * ((float) c + 0.5f); }
        Place centred (float x, float y, float w, float h)     { return { x - w * 0.5f, y - h * 0.5f, w, h }; }
        // a knob's plate: the knob, its scale and its name
        Place plateAt (float x, float y)                { return { x - 33.0f, y - 32.0f, 66.0f, 68.0f }; }

        std::vector<Part> build()
        {
            std::vector<Part> list;
            auto knob = [&] (int param, int c, float y, const char* label, const juce::StringArray& marks = {})
            {
                Part p;
                p.id = paramId (param);
                p.kind = Kind::Knob;
                p.place = centred (column (c), y, kKnob, kKnob);
                p.param = param;
                p.label = label;
                p.marks = marks;
                list.push_back (p);
            };
            auto rotary = [&] (int param, int c, float y, const char* label, const juce::StringArray& marks)
            {
                Part p;
                p.id = paramId (param);
                p.kind = Kind::Rotary;
                p.place = centred (column (c), y, kRotary, kRotary);
                p.param = param;
                p.label = label;
                p.marks = marks;
                list.push_back (p);
            };
            auto lamp = [&] (const juce::String& id, int param, int position, int action, float x, float y, float size)
            {
                Part p;
                p.id = id;
                p.kind = Kind::Lamp;
                p.place = centred (x, y, size, size);
                p.param = param;
                p.position = position;
                p.action = action;
                list.push_back (p);
            };
            auto button = [&] (const juce::String& id, int action, float x, float y, int sign = 0)
            {
                Part p;
                p.id = id;
                p.kind = Kind::Button;
                p.place = centred (x, y, kButton, kButton);
                p.action = action;
                p.sign = sign;
                list.push_back (p);
            };
            auto sequencerButton = [&] (const juce::String& id, int which, float x, float y = kButtons)
            {
                button (id, kSequencerButtons + which, x, y);
            };
            auto wheel = [&] (const juce::String& id, int action, float x)
            {
                Part p;
                p.id = id;
                p.kind = Kind::Wheel;
                p.place = centred (x, 118.0f, 24.0f, 132.0f);
                p.action = action;
                list.push_back (p);
            };
            const juce::StringArray centre { "-", "0", "+" };

            // ---- OSC 1, OSC 2, OCTAVE; the third row's FINE TUNE, DE TUNE, PW
            rotary (kOsc1Wave, 0, kRow1, "WAVEFORM", { "~tri", "~saw", "~sqr", "~pw", "PWM", "OFF" });
            rotary (kOsc2Wave, 1, kRow1, "WAVEFORM", { "~tri", "~saw", "~sqr", "~pw", "PWM", "OSC|1" });
            for (int r = 0; r < 5; ++r)
                lamp ("octave_" + juce::String (32 >> r), kOctave, r, kNoAction, column (0) + 10.0f * (float) (r - 2), 150.0f, kLamp);
            rotary (kOsc2Octave, 1, kRow2, "OCTAVE SHIFT", { "-2", "-1", "0", "+1", "+2", "" });
            knob (kFineTune, 0, kRow3, "FINE TUNE", centre);
            knob (kDetune, 1, kRow3, "DE TUNE", centre);
            knob (kPulseWidth, 2, kRow3, "PW");

            // ---- WHEELS: the wheels' amounts
            knob (kBendAmount, 3, kRow1, "AMOUNT");
            knob (kModPitch, 3, kRow2, "PITCH AMOUNT");
            knob (kModFilter, 3, kRow3, "FILTER AMOUNT");

            // ---- GLIDE, MIX; VOLUME, which sets FILTER DRIVE while STORE is held
            rotary (kGlideType, 4, kRow1, "TYPE", { "N", "AUTO", "GLISS", "N", "A", "G" });
            knob (kGlideTime, 4, kRow2, "TIME");
            knob (kOscBalance, 5, kRow1, "OSC BALANCE", { "1", "=", "2" });
            knob (kNoiseBalance, 5, kRow2, "NOISE BALANCE", { "OSC", "=", "NOISE" });
            knob (kVolume, 5, kRow3, "FILTER DRIVE");
            list.back().onNavy = true;

            // ---- LFO: its waveform, RATE, INTRO, PITCH MOD and the AMOUNT to the filter
            rotary (kLfoWave, 7, kRow1, "WAVEFORM", { "~tri", "~saw", "~sqr", "FILTER|ENV", "KBD", "R" });
            knob (kLfoRate, 7, kRow2, "RATE");
            knob (kIntro, 7, kRow3, "INTRO");
            knob (kLfoPitch, 6, kRow3, "PITCH MOD", centre);
            knob (kLfoFilter, 8, kRow1, "AMOUNT", centre);

            // ---- FILTER
            rotary (kFilterType, 9, kRow1, "TYPE", { "LP", "HP", "BP", "LP", "HP", "BP" });
            knob (kSeparation, 8, kRow2, "SEPARATION");
            knob (kQ, 9, kRow2, "Q");
            knob (kFrequency, 9, kRow3, "FREQUENCY");
            knob (kEnvAmount, 10, kRow3, "AMOUNT", centre);

            // ---- ENVELOPES AND TRIGGERING: TRIGGERING, TEMPO (with EXT's dividers round it), GATE TIME, FUNCTION; the
            // volume's envelope, the filter's under it; BEAT
            rotary (kTriggering, 11, kRow1, "TRIGGERING", { "SGL", "MULT", "RPT1", "RPT2", "RPT1&2", "EXT" });
            knob (kTempo, 12, kRow1, "TEMPO", { "1", "2", "3", "4", "6", "8", "12", "16" });
            knob (kGateTime, 13, kRow1, "GATE TIME");
            rotary (kFunction, 14, kRow1, "FUNCTION", { "NORM", "ARP", "DUO", "N", "A", "D" });
            const int volume[] = { kVolAttack, kVolDecay, kVolSustain, kVolRelease };
            const int filter[] = { kFilterAttack, kFilterDecay, kFilterSustain, kFilterRelease };
            const char* const names[] = { "ATTACK", "DECAY", "SUSTAIN LEVEL", "RELEASE" };
            for (int k = 0; k < 4; ++k)
            {
                knob (volume[k], 11 + k, kRow2, names[k]);
                knob (filter[k], 11 + k, kRow3, names[k]);
            }
            lamp ("beat", -1, 0, kBeat, column (14), kButtons, 10.0f);

            // ---- the push buttons: SEMITONE, WAVEFORMS (HARMONICS), STORE AND RECALL, SEQUENCE EDITING; END EDIT is
            // both STEP buttons at once, a click on its words between them
            sequencerButton ("tune", Sequencer::kTune, column (0));
            list.back().stem = true;
            sequencerButton ("interval", Sequencer::kInterval, column (1));
            list.back().stem = true;
            sequencerButton ("osc1", Sequencer::kOsc1, column (2));
            sequencerButton ("osc2", Sequencer::kOsc2, column (3));
            sequencerButton ("voice", Sequencer::kVoice, column (5));
            sequencerButton ("store", Sequencer::kStore, column (6));
            sequencerButton ("seq", Sequencer::kSeq, column (7));
            sequencerButton ("repeat_event", Sequencer::kRepeatEvent, column (9));
            sequencerButton ("insert", Sequencer::kInsert, column (10));
            sequencerButton ("delete", Sequencer::kDelete, column (11));
            sequencerButton ("step_back", Sequencer::kStepBack, column (12));
            sequencerButton ("step_on", Sequencer::kStepOn, column (13));
            {
                Part p;
                p.id = "end_edit";
                p.kind = Kind::Button;
                p.place = centred ((column (12) + column (13)) * 0.5f, 289.5f, 26.0f, 20.0f);
                p.action = kSequencerButtons + Sequencer::kEndEdit;
                p.legend = true;
                list.push_back (p);
            }

            // ---- the block at the left: the wheels, OCTAVE's buttons, SPACE
            wheel ("bend_wheel", kBendWheel, 72.0f);
            wheel ("mod_wheel", kModWheel, 128.0f);
            button ("octave-", kOctaveDown, 78.0f, 262.0f);
            button ("octave+", kOctaveUp, 122.0f, 262.0f);
            sequencerButton ("space", Sequencer::kSpace, 122.0f, 306.0f);

            // ---- the block at the right: the display and the arrows through the presets
            {
                Part p;
                p.id = "display";
                p.kind = Kind::Display;
                p.place = { 1223.0f, 118.0f, 221.0f, 46.0f };
                p.action = kMenuDisplay;
                list.push_back (p);
            }
            button ("preset-", kPresetPrevious, 1300.0f, 192.0f, -1);
            button ("preset+", kPresetNext, 1366.0f, 192.0f, 1);
            return list;
        }

        std::vector<Place> buildField()
        {
            // the crossbars stand in the gaps: over the third column, MIX's right and FILTER's right at the top; under
            // GLIDE and the LFO's AMOUNT at the bottom
            const float top = kFieldTop, joinLow = 186.0f, joinHigh = 178.0f, bottom = kFieldBottom;
            auto span = [] (float left, float right, float y0, float y1) { return Place (left, y0, right - left, y1 - y0); };
            return {
                span (kFieldLeft, column (2) - kNotch, top, joinLow),
                span (column (2) + kNotch, column (6) - kNotch, top, joinLow),
                span (column (6) + kNotch, column (10) - kNotch, top, joinLow),
                span (column (10) + kNotch, kFieldRight, top, joinLow),
                span (kFieldLeft, column (4) - kNotch, joinHigh, bottom),
                span (column (4) + kNotch, column (8) - kNotch, joinHigh, bottom),
                span (column (8) + kNotch, kFieldRight, joinHigh, bottom),
            };
        }

        std::vector<Place> buildPlates()
        {
            std::vector<Place> list;
            const std::pair<int, float> single[] = {
                { 0, kRow1 }, { 1, kRow1 }, { 1, kRow2 }, { 0, kRow3 }, { 1, kRow3 }, { 2, kRow3 },
                { 3, kRow1 }, { 3, kRow2 }, { 3, kRow3 }, { 4, kRow1 }, { 4, kRow2 },
                { 5, kRow1 }, { 5, kRow2 }, { 6, kRow3 },
                { 7, kRow1 }, { 7, kRow2 }, { 7, kRow3 }, { 8, kRow1 }, { 8, kRow2 },
                { 9, kRow1 }, { 9, kRow2 }, { 9, kRow3 }, { 10, kRow3 },
            };
            for (const auto& [c, y] : single)
                list.push_back (plateAt (column (c), y));
            // ENVELOPES AND TRIGGERING: a plate a row
            for (const float y : { kRow1, kRow2, kRow3 })
                list.push_back (plateAt (column (11), y).getUnion (plateAt (column (14), y)));
            return list;
        }

        std::vector<Print> buildPrints()
        {
            const float title = 21.0f, head = 7.0f, name = 6.2f, small = 5.0f;
            const float mid12 = (column (12) + column (13)) * 0.5f;
            return {
                // the titles on the field
                { "OSC 1", column (0), title, head + 2.5f, false }, { "OSC 2", column (1), title, head + 2.5f, false },
                { "WHEELS", column (3), title, head + 2.5f, false }, { "MIX", column (5), title, head + 2.5f, false },
                { "LFO", column (7), title, head + 2.5f, false }, { "FILTER", column (9), title, head + 2.5f, false },
                { "ENVELOPES AND TRIGGERING", (column (11) + column (14)) * 0.5f, title, head + 2.5f, false },
                { "OCTAVE", column (0), 129.0f, head + 1.5f, false },
                // on the plates: the wheels' headings, VOLUME, the switches' groups, EXT's dividers, DELAY
                { "- BEND -", column (3), kRow1 - 25.0f, small, true }, { "- MOD -", column (3), kRow2 - 25.0f, small, true },
                { "VOLUME", column (5), kRow3 - 26.0f, small + 0.8f, false },
                { "FIX", column (4) + 19.0f, kRow1 - 29.0f, small - 0.8f, true },
                { "NO TRACK", column (9) + 17.0f, kRow1 - 29.0f, small - 0.8f, true },
                { "HOLD", column (14) + 19.0f, kRow1 - 29.0f, small - 0.8f, true },
                { "EXTERNAL TRIGGER DIVIDE", column (12), kRow1 - 29.6f, small - 1.2f, true },
                { "EXT", column (12) - 26.0f, kRow1 + 26.0f, small - 0.6f, true },
                { "DELAY", (column (13) + column (14)) * 0.5f, kRow3 - 27.0f, small - 0.6f, true },
                // SEMITONE
                { "TUNE /", column (0), kBelow + 4.5f, name, false }, { "TRANSPOSE", column (0), kBelow + 12.0f, name, false },
                { "OSC 2", column (1), kBelow + 4.5f, name, false }, { "INTERVAL", column (1), kBelow + 12.0f, name, false },
                // WAVEFORMS
                { "OSC 1", column (2), kAbove, name, false }, { "INS", column (2), kBelow, name, false },
                { "OSC 2", column (3), kAbove, name, false }, { "DEL", column (3), kBelow, name, false },
                { "CLEAR", (column (2) + column (3)) * 0.5f, 286.0f, small, false },
                { "EDIT", (column (2) + column (3)) * 0.5f, 293.0f, small, false },
                { "HARMONICS", (column (2) + column (3)) * 0.5f, kBelow + 9.0f, name, false },
                // STORE AND RECALL
                { "VOICE", column (5), kAbove, name, false }, { "(PANEL)", column (5), kBelow, name, false },
                { "STORE", column (6), kBelow, name, false },
                { "SEQ", column (7), kAbove, name, false }, { "(RESET)", column (7), kBelow, name, false },
                { "EDIT", (column (6) + column (7)) * 0.5f, 283.0f, small, false },
                // SEQUENCE EDITING
                { "REPEAT", column (9), kAbove - 7.5f, name, false }, { "EVENT", column (9), kAbove, name, false },
                { "(JUMP TO END)", column (9), kBelow, name, false },
                { "INSERT", column (10), kAbove, name, false }, { "DELETE", column (11), kAbove, name, false },
                { "CLEAR", (column (10) + column (11)) * 0.5f, 286.0f, small, false },
                { "SEQ", (column (10) + column (11)) * 0.5f, 293.0f, small, false },
                { "STEP", mid12, kAbove, name, false },
                { "SINGLE /", column (12) - 27.0f, 286.0f, small - 0.4f, false },
                { "STOP", column (12) - 27.0f, 293.0f, small - 0.4f, false },
                { "START /", column (13) + 27.0f, 286.0f, small - 0.4f, false },
                { "REPEAT", column (13) + 27.0f, 293.0f, small - 0.4f, false },
                { "END", mid12, 286.0f, small + 0.5f, false }, { "EDIT", mid12, 293.0f, small + 0.5f, false },
                { "BEAT", column (14), 266.0f, name + 0.6f, false },
                // the block at the left
                { "BEND", 72.0f, 25.0f, head + 1.0f, false }, { "MOD", 128.0f, 25.0f, head + 1.0f, false },
                { "+", 100.0f, 60.0f, head, false }, { "0", 100.0f, 118.0f, head - 1.0f, false }, { "-", 100.0f, 176.0f, head, false },
                { "OCTAVE", 100.0f, 233.0f, head + 1.0f, false },
                // the block at the right
                { "MUSIC SYNTHESISER", kNameBlock.getCentreX(), 294.0f, head + 1.0f, false },
            };
        }

        std::vector<Bar> buildBars()
        {
            const float y = 330.0f, h = 16.0f;
            return {
                { "SEMITONE", { column (0) - 31.0f, y, column (1) - column (0) + 62.0f, h } },
                { "WAVEFORMS", { column (2) - 31.0f, y, column (3) - column (2) + 62.0f, h } },
                { "STORE AND RECALL", { column (5) - 31.0f, y, column (7) - column (5) + 62.0f, h } },
                { "SEQUENCE EDITING", { column (9) - 31.0f, y, column (13) - column (9) + 62.0f, h } },
                { "GLIDE", { column (4) - 24.0f, 14.0f, 48.0f, 14.0f } },
                { "SPACE", { 54.0f, 299.0f, 40.0f, 14.0f } },
                { "PROGRAMMABLE", { 1226.0f, 246.0f, 215.0f, 26.0f } },
            };
        }

        std::vector<Arrow> buildArrows()
        {
            return {
                { { (column (7) + column (8)) * 0.5f, kRow1 - 2.0f }, 1 }, { { (column (8) + column (9)) * 0.5f, kRow1 - 2.0f }, 1 },
                { { (column (6) + column (7)) * 0.5f, kRow3 - 2.0f }, -1 }, { { (column (9) + column (10)) * 0.5f, kRow3 - 2.0f }, -1 },
                { { (column (10) + column (11)) * 0.5f, kRow3 - 2.0f }, -1 },
                { { (column (5) + column (6)) * 0.5f, kButtons }, -1 }, { { (column (6) + column (7)) * 0.5f, kButtons + 1.0f }, 1 },
                { { (column (12) + column (13)) * 0.5f - 22.0f, kAbove }, -1 }, { { (column (12) + column (13)) * 0.5f + 22.0f, kAbove }, 1 },
                { { 78.0f, 245.0f }, -1 }, { { 122.0f, 245.0f }, 1 },
            };
        }

        std::vector<Line> buildLines()
        {
            // from VOLUME's FILTER DRIVE to STORE: "hold the STORE button down (as indicated by the arrow on the panel)"
            return { { { column (5) + 16.0f, kRow3 + 37.0f }, { column (6) - 12.0f, kButtons - 9.0f } } };
        }
    }

    const std::vector<Part>& parts()
    {
        static const std::vector<Part> list = build();
        return list;
    }

    const Part* partFor (const juce::String& id)
    {
        for (const auto& part : parts())
            if (part.id == id)
                return &part;
        return nullptr;
    }

    int positionsOf (const Part& part)
    {
        if (part.param < 0)
            return 2;
        return juce::roundToInt (info (part.param).maximum - info (part.param).minimum) + 1;
    }

    float turnOf (const Part& part)
    {
        // 30 degrees a step
        return juce::jmin (280.0f, 30.0f * (float) (positionsOf (part) - 1));
    }

    const std::vector<Place>& field()
    {
        static const std::vector<Place> list = buildField();
        return list;
    }

    const std::vector<Place>& plates()
    {
        static const std::vector<Place> list = buildPlates();
        return list;
    }

    Place plateOf (const Part& knob)
    {
        const auto centre = knob.place.getCentre();
        return plateAt (centre.x, centre.y);
    }

    const std::vector<Print>& prints()
    {
        static const std::vector<Print> list = buildPrints();
        return list;
    }

    const std::vector<Bar>& bars()
    {
        static const std::vector<Bar> list = buildBars();
        return list;
    }

    const std::vector<Arrow>& arrows()
    {
        static const std::vector<Arrow> list = buildArrows();
        return list;
    }

    const std::vector<Line>& lines()
    {
        static const std::vector<Line> list = buildLines();
        return list;
    }

    // ---- the keys' numbers ----

    bool blackKey (int key)
    {
        const int semitone = ((key % 12) + 12) % 12;
        return semitone == 1 || semitone == 3 || semitone == 6 || semitone == 8 || semitone == 10;
    }

    float keyX (int key)
    {
        // 22 white keys from -12 to 24; a black key's number between the white keys round it
        static constexpr int kWhiteOf[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
        const int from = key - kLowestKey;
        const int white = (from / 12) * 7 + kWhiteOf[from % 12];
        const float width = (kKeyBand.getWidth() - 16.0f) / 22.0f;
        const float x = kKeyBand.getX() + 8.0f + width * ((float) white + 0.5f);
        return blackKey (key) ? x + width * 0.5f : x;
    }
}
