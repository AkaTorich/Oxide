// Oxide: the panel's moving parts. Each one is a part of the list in layout.h and a component of its own; it is
// opaque: it paints its own piece of the panel's still picture and its moving part over it, and repaints only when
// what it shows changed. A control follows its parameter when the window's timer asks (sync, 15 times a second), so
// an automated knob does not wake the window more often than that.
#pragma once

#include "art.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>

namespace oxide::ui
{
    // What the parts need from the window
    class Panel
    {
    public:
        virtual ~Panel() = default;
        virtual void paintBehind (juce::Graphics&, juce::Component&) = 0;   // the still picture under a component
        virtual const Art& art() const = 0;
        virtual void touched (int param) = 0;                               // the hand moved this control
    };

    class PartComponent : public juce::Component
    {
    public:
        PartComponent (Panel& p, const Part& part) : panel (p), info (part)
        {
            setOpaque (true);
            setRepaintsOnMouseActivity (false);
        }

        const Part& part() const { return info; }

    protected:
        Panel& panel;
        const Part info;
    };

    // A knob or a rotary switch: what stands on a parameter. A knob with a second parameter turns that one while
    // `useSecond` says so (VOLUME sets FILTER DRIVE while STORE is held) and shows it meanwhile.
    class ParamControl : public PartComponent
    {
    public:
        ParamControl (Panel& panel, juce::AudioProcessorValueTreeState& state, const Part& part);

        void setSecond (juce::RangedAudioParameter* second, int secondParam, std::function<bool()> when);
        void sync();
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    private:
        int position() const;                       // a rotary's position
        void setPosition (int position);
        void setNormalised (float value);
        juce::RangedAudioParameter* target() const; // the parameter the hand turns now
        int targetParam() const;

        juce::RangedAudioParameter* parameter = nullptr;
        juce::RangedAudioParameter* second = nullptr;
        int secondParam = -1;
        std::function<bool()> useSecond;
        float shown = -1.0f, dragStart = 0.0f;
        bool dragging = false, showingSecond = false;
        juce::RangedAudioParameter* turning = nullptr;
    };

    // A push button with an action: the arrows beside the display, OCTAVE's, the sequencer's. `onClick` when it goes
    // down, `onRelease` when it comes up; it stays pressed in while `heldWhen` says so (a sequencer's button waiting for
    // its key).
    class PushButton : public PartComponent
    {
    public:
        PushButton (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        std::function<void()> onClick, onRelease;
        std::function<bool()> heldWhen;
        void sync();
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        bool down = false, held = false;
    };

    // A lamp alone, lit while `litWhen` says so
    class Light : public PartComponent
    {
    public:
        Light (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        std::function<bool()> litWhen;
        void sync();
        void paint (juce::Graphics&) override;

    private:
        bool lit = false;
    };

    // A wheel: dragged up and down; the BEND wheel springs back to its middle when let go
    class Wheel : public PartComponent
    {
    public:
        Wheel (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        std::function<float()> value;               // -1 ... 1 (BEND), 0 ... 1 (MOD)
        std::function<void (float)> setValue;
        void sync();
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        bool bipolar() const                        { return info.action == kBendWheel; }
        float shown = -2.0f, dragStart = 0.0f;
    };

    class Display : public PartComponent
    {
    public:
        Display (Panel& panel, const Part& part) : PartComponent (panel, part) {}

        void setLines (const juce::String& upper, const juce::String& lower);
        std::function<void()> onClick;
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;

    private:
        juce::String upperLine, lowerLine;
    };
}
