#include "controls.h"

namespace oxide::ui
{
    namespace
    {
        constexpr float kDragPixels = 220.0f;       // a knob's whole turn, in pixels of the mouse's way
        constexpr float kWheelPixels = 160.0f;      // a wheel's whole travel
    }

    ParamControl::ParamControl (Panel& p, juce::AudioProcessorValueTreeState& state, const Part& part)
        : PartComponent (p, part), parameter (state.getParameter (paramId (part.param)))
    {
    }

    void ParamControl::setSecond (juce::RangedAudioParameter* other, int otherParam, std::function<bool()> when)
    {
        second = other;
        secondParam = otherParam;
        useSecond = std::move (when);
    }

    juce::RangedAudioParameter* ParamControl::target() const
    {
        return second != nullptr && useSecond && useSecond() ? second : parameter;
    }

    int ParamControl::targetParam() const
    {
        return target() == second && second != nullptr ? secondParam : info.param;
    }

    void ParamControl::sync()
    {
        const auto* now = dragging && turning != nullptr ? turning : target();
        const float value = now != nullptr ? now->getValue() : 0.0f;
        const bool onSecond = now == second && second != nullptr;
        if (value != shown || onSecond != showingSecond)
        {
            shown = value;
            showingSecond = onSecond;
            repaint();
        }
    }

    int ParamControl::position() const
    {
        return parameter != nullptr ? juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue())) : 0;
    }

    void ParamControl::setNormalised (float value)
    {
        auto* p = turning != nullptr ? turning : target();
        if (p == nullptr)
            return;
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, value));
        panel.touched (p == second ? secondParam : info.param);
        sync();
    }

    void ParamControl::setPosition (int newPosition)
    {
        if (parameter == nullptr)
            return;
        const auto& p = oxide::info (info.param);
        const float value = juce::jlimit (p.minimum, p.maximum, (float) newPosition);
        parameter->beginChangeGesture();
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
        parameter->endChangeGesture();
        panel.touched (info.param);
        sync();
    }

    void ParamControl::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        const auto bounds = getLocalBounds().toFloat();
        if (info.kind == Kind::Rotary)
            panel.art().drawRotary (g, bounds, info, position());
        else
            panel.art().drawKnob (g, bounds, info, juce::jmax (0.0f, shown));
    }

    void ParamControl::mouseDown (const juce::MouseEvent& e)
    {
        auto* p = target();
        if (p == nullptr || e.mods.isPopupMenu())
            return;
        dragging = true;
        turning = p;
        dragStart = p->getValue();
        p->beginChangeGesture();
        panel.touched (targetParam());
    }

    void ParamControl::mouseDrag (const juce::MouseEvent& e)
    {
        if (! dragging)
            return;
        // a rotary steps a position every so many pixels; a knob turns smoothly (finely with Shift)
        const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
        const float span = info.kind == Kind::Rotary ? juce::jmax (1.0f, (float) (positionsOf (info) - 1)) * 0.25f : 1.0f;
        setNormalised (dragStart - (float) e.getDistanceFromDragStartY() / (kDragPixels * span) * fine);
    }

    void ParamControl::mouseUp (const juce::MouseEvent&)
    {
        if (dragging && turning != nullptr)
            turning->endChangeGesture();
        dragging = false;
        turning = nullptr;
    }

    void ParamControl::mouseDoubleClick (const juce::MouseEvent&)
    {
        auto* p = target();
        if (p == nullptr)
            return;
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
        panel.touched (targetParam());
        sync();
    }

    void ParamControl::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
    {
        auto* p = target();
        if (p == nullptr || wheel.deltaY == 0.0f)
            return;
        if (info.kind == Kind::Rotary)
            setPosition (position() + (wheel.deltaY > 0.0f ? 1 : -1));
        else
        {
            p->beginChangeGesture();
            turning = p;
            setNormalised (p->getValue() + (wheel.deltaY > 0.0f ? 1.0f : -1.0f) * (e.mods.isShiftDown() ? 0.002f : 0.01f));
            turning = nullptr;
            p->endChangeGesture();
        }
    }

    // ---- buttons ----

    void PushButton::sync()
    {
        const bool now = heldWhen ? heldWhen() : false;
        if (now != held)
        {
            held = now;
            repaint();
        }
    }

    void PushButton::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawButton (g, getLocalBounds().toFloat(), info, down || held);
    }

    void PushButton::mouseDown (const juce::MouseEvent&)
    {
        down = true;
        repaint();
        if (onClick)
            onClick();
    }

    void PushButton::mouseUp (const juce::MouseEvent&)
    {
        down = false;
        repaint();
        if (onRelease)
            onRelease();
    }

    // ---- lamps ----

    void Light::sync()
    {
        const bool now = litWhen ? litWhen() : false;
        if (now != lit)
        {
            lit = now;
            repaint();
        }
    }

    void Light::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawLamp (g, getLocalBounds().toFloat(), info, lit);
    }

    // ---- wheels ----

    void Wheel::sync()
    {
        const float now = value ? value() : 0.0f;
        if (now != shown)
        {
            shown = now;
            repaint();
        }
    }

    void Wheel::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        const float v = bipolar() ? (juce::jlimit (-1.0f, 1.0f, shown) + 1.0f) * 0.5f : juce::jlimit (0.0f, 1.0f, shown);
        panel.art().drawWheel (g, getLocalBounds().toFloat(), info, v);
    }

    void Wheel::mouseDown (const juce::MouseEvent&)
    {
        dragStart = value ? value() : 0.0f;
    }

    void Wheel::mouseDrag (const juce::MouseEvent& e)
    {
        // rolled by the hand: up raises it
        const float span = bipolar() ? 2.0f : 1.0f;
        const float now = juce::jlimit (bipolar() ? -1.0f : 0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / kWheelPixels * span);
        if (setValue)
            setValue (now);
        sync();
    }

    void Wheel::mouseUp (const juce::MouseEvent&)
    {
        // the BEND wheel springs back to its middle
        if (bipolar() && setValue)
            setValue (0.0f);
        sync();
    }

    // ---- the display ----

    void Display::setLines (const juce::String& upper, const juce::String& lower)
    {
        if (upper != upperLine || lower != lowerLine)
        {
            upperLine = upper;
            lowerLine = lower;
            repaint();
        }
    }

    void Display::paint (juce::Graphics& g)
    {
        panel.paintBehind (g, *this);
        panel.art().drawDisplay (g, getLocalBounds().toFloat(), info, upperLine, lowerLine);
    }

    void Display::mouseDown (const juce::MouseEvent&)
    {
        if (onClick)
            onClick();
    }
}
