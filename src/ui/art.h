// Oxide: how the window is drawn. The built-in look is drawn here after the instrument of 1983: a cream panel between
// dark grey end cheeks, a navy field on it with cream plates under the knobs, dark lettering and scales on the plates,
// light lettering on the navy, cream bars naming the rows of buttons, chunky black knobs with a white line, round black
// push buttons in grey rings, small red lamps, the wheels in framed slots, the name in large outlined letters in the
// navy block at the right, the keys' numbers in the strip under it all. When a skin is set, its pictures and places are
// used instead, part by part (skin.h). The panel without its moving parts is one still picture; the moving parts are
// drawn over pieces of it.
#pragma once

#include "skin.h"

namespace oxide::ui
{
    class Art
    {
    public:
        Art();

        void setSkin (const Skin* skin)             { current = skin; }
        const Skin* skin() const                    { return current; }

        juce::Font panelFont (float height) const;      // the lettering
        juce::Font displayFont (float height) const;    // the display's segment letters

        // The panel's size and a part's place on it, in units: the skin's, or the built-in look's
        float width() const                         { return current != nullptr ? current->width : (float) kWidth; }
        float height() const                        { return current != nullptr ? current->height : (float) kHeight; }
        Place place (const Part& part) const;
        bool hidden (const Part& part) const;
        float sweep (const Part& part) const;

        // The panel without its moving parts, `pixels` to a unit
        juce::Image backdrop (float pixels) const;

        // The moving parts, drawn into `bounds` (in the graphics' own coordinates)
        void drawKnob (juce::Graphics&, Place bounds, const Part&, float position) const;      // position 0 ... 1
        void drawRotary (juce::Graphics&, Place bounds, const Part&, int position) const;
        void drawButton (juce::Graphics&, Place bounds, const Part&, bool down) const;
        void drawLamp (juce::Graphics&, Place bounds, const Part&, bool lit) const;
        void drawWheel (juce::Graphics&, Place bounds, const Part&, float position) const;     // 0 bottom ... 1 top
        void drawDisplay (juce::Graphics&, Place bounds, const Part&, const juce::String& upper, const juce::String& lower) const;

        // The pieces the skin template draws on their own: a knob's and a rotary's face pointing at `degrees`, a
        // button's cap, a lamp, a wheel's face
        void drawKnobFace (juce::Graphics&, Place bounds, float degrees) const;
        void drawRotaryFace (juce::Graphics&, Place bounds, float degrees) const;
        void drawCap (juce::Graphics&, Place bounds, bool down) const;
        void drawLight (juce::Graphics&, Place bounds, bool lit) const;
        void drawWheelFace (juce::Graphics&, Place bounds, float roll) const;

    private:
        void drawPanel (juce::Graphics&) const;         // in units
        void drawScale (juce::Graphics&, const Part&) const;
        void drawName (juce::Graphics&) const;
        void drawKeyStrip (juce::Graphics&) const;
        // words centred on a point; a '|' starts a second line under the first
        void print (juce::Graphics&, const juce::String& text, float x, float y, float size, juce::Colour colour,
                    juce::Justification = juce::Justification::centred) const;

        const Skin* current = nullptr;
        juce::Typeface::Ptr panelFace, displayFace;
    };

    // The degrees a rotary points at in a position (0 is straight up)
    float rotaryDegrees (const Part& part, int position);
    // The knobs whose rest is in the middle (their scale has a middle mark)
    bool centredKnob (int param);
}
