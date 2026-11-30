// Oxide: the panel as a list of parts. Everything the window shows over its still picture is a part: a knob, a rotary
// switch, a button, a lamp, a wheel, the display. A part has a name, a kind, a place, and what it stands on (a
// parameter, and for a lamp the position it shows) or does (an action). The window is built from this list alone,
// and a skin may move, resize, redraw or hide any part by its name (skin.h), so any arrangement is possible.
// The built-in arrangement is the instrument's of 1983, control for control (the control board's sheet: 28 pots, 8
// rotary switches, 12 push buttons, the five OCTAVE lamps and BEAT): a cream panel with a navy field on it, every knob
// on a cream plate of its own, in a grid of fifteen columns and three rows with the push buttons under them - OSC 1 and
// OSC 2 with OCTAVE, SEMITONE (TUNE / TRANSPOSE, INTERVAL) and WAVEFORMS (OSC 1 / INS, OSC 2 / DEL); WHEELS, GLIDE and
// MIX with VOLUME and STORE AND RECALL; LFO and FILTER with SEQUENCE EDITING; ENVELOPES AND TRIGGERING with BEAT. The
// field leaves cream gaps where the instrument's crossbars stand (the bars themselves are not drawn). The wheels,
// OCTAVE's buttons and SPACE, which the instrument has beside its keyboard, stand in a block of their own at the left;
// the name, the display and the arrows through the presets in the block at the right where the instrument has its
// name; under all of it the strip that numbers the keys. Dark grey end cheeks close it at both sides.
// Places are in the panel's own units; the window scales them.
#pragma once

#include "plugin/parameters.h"

#include <juce_graphics/juce_graphics.h>

#include <vector>

namespace oxide::ui
{
    constexpr int kWidth = 1500, kHeight = 412;
    constexpr int kTabStrip = 24;                   // the strip over the panel that switches SYNTH, ARP, PRESETS
    constexpr float kSweepDegrees = 300.0f;         // a knob's turn from end to end
    constexpr float kCheek = 34.0f;                 // the end cheeks

    using Place = juce::Rectangle<float>;

    // Knob: a parameter's knob; Rotary: a switch's rotary knob, a step of its turn a position; Lamp: a lamp alone, lit
    // when its parameter stands at its position (OCTAVE) or by the window (BEAT); Button: a push button with an action;
    // Wheel: a wheel (BEND springs back to its middle); Display
    enum class Kind { Knob, Rotary, Lamp, Button, Wheel, Display };

    // What a button does, what a lamp, a wheel or a display stands for. A sequencer's button: kSequencerButtons plus
    // its Sequencer::Button
    enum Action
    {
        kNoAction, kPresetPrevious, kPresetNext, kOctaveDown, kOctaveUp, kBeat, kBendWheel, kModWheel,
        kMenuDisplay,
        kSequencerButtons = 100
    };

    struct Part
    {
        juce::String id;                            // its name in skin.xml
        Kind kind = Kind::Button;
        Place place;
        int param = -1;                             // a knob, a rotary, an OCTAVE lamp: the parameter
        int position = 0;                           // an OCTAVE lamp: the position it shows
        int action = kNoAction;                     // a button, the BEAT lamp, a wheel
        juce::String label;                         // the built-in look's lettering under a knob
        juce::StringArray marks;                    // a rotary's names of its positions (an empty one: a tick alone)
        int sign = 0;                               // a button's arrow: -1 back, +1 on
        bool legend = false;                        // a button that is only its printed words (END EDIT: both STEPs)
        bool stem = false;                          // a button joined to the knob's plate over it (SEMITONE's)
        bool onNavy = false;                        // a knob that stands on the navy in a light frame (VOLUME)
    };

    const std::vector<Part>& parts();
    const Part* partFor (const juce::String& id);
    int positionsOf (const Part& part);             // a rotary's positions
    float turnOf (const Part& part);                // a rotary's turn from its first position to its last, degrees

    // ---- the built-in look's print ----

    // The navy field (its rectangles, drawn rounded one over the other), the blocks at both ends, the cream plates
    // under the knobs, the cream bars that name a row of buttons
    const std::vector<Place>& field();
    const Place kWheelBlock (44.0f, 8.0f, 112.0f, 344.0f);
    const Place kNameBlock (1211.0f, 8.0f, 245.0f, 344.0f);
    const std::vector<Place>& plates();
    Place plateOf (const Part& knob);               // the plate a knob of the grid stands on

    // A word printed on the panel, centred on its point: dark on cream, or light on the navy
    struct Print
    {
        juce::String text;
        float x, y, size;
        bool dark;
    };
    const std::vector<Print>& prints();

    struct Bar
    {
        const char* title;
        Place box;
    };
    const std::vector<Bar>& bars();

    // The arrows printed between the plates and the buttons (light on the navy): a point and where it points
    struct Arrow
    {
        juce::Point<float> at;
        int direction;                              // -1 left, +1 right
    };
    const std::vector<Arrow>& arrows();

    // The line from VOLUME's FILTER DRIVE to STORE, as the instrument has it
    struct Line
    {
        juce::Point<float> from, to;
    };
    const std::vector<Line>& lines();

    // The strip under the field that numbers the keys -12 ... 24, and what its ranges are
    const Place kKeyNotes (166.0f, 360.0f, 232.0f, 46.0f);
    const Place kKeyBand (406.0f, 360.0f, 1050.0f, 46.0f);
    constexpr int kLowestKey = -12, kHighestKey = 24;
    float keyX (int key);                           // the middle of a key's number on the band
    bool blackKey (int key);

    // The OCTAVE lamps' dark strip, BEAT's box
    const Place kOctaveStrip (173.5f, 142.5f, 54.0f, 15.0f);
    const Place kBeatBox (1149.5f, 259.0f, 34.0f, 14.0f);
}
