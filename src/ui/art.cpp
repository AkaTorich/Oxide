#include "art.h"

#if __has_include (<OxideFonts.h>)
 #include <OxideFonts.h>
 #define OXIDE_HAS_FONTS 1
#endif

namespace oxide::ui
{
    namespace
    {
        constexpr float kPi = 3.14159265f;
        // the instrument's colours, from photographs of it: the cream panel and plates, the navy field, the dark and
        // the light print, the dark grey end cheeks, the red lamps
        const juce::Colour kCream (0xffdcd2c1), kCreamLight (0xffe6ddce), kCreamEdge (0xffb7ac98),
                           kNavy (0xff3a3b4a), kNavyLight (0xff45465a), kNavyDark (0xff2b2c38),
                           kInk (0xff2a2b37), kPrint (0xffece6da),
                           kCheekLight (0xff57585e), kCheekMid (0xff38393e), kCheekDark (0xff1d1e21),
                           kLampOn (0xffff3a2a), kLampOff (0xff4e1d17);

        void fitted (juce::Graphics& g, const juce::Image& image, Place bounds)
        {
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);                        // a picture is drawn as strongly as the last colour set
            g.drawImage (image, bounds);
        }

        // A picture strip's frame for a position 0 ... 1, top to bottom
        void frameOf (juce::Graphics& g, const Picture& picture, Place bounds, float position)
        {
            const auto& image = picture.image;
            const int frames = juce::jmax (1, picture.frames);
            const int frameHeight = image.getHeight() / frames;
            const int frame = juce::jlimit (0, frames - 1, juce::roundToInt (position * (float) (frames - 1)));
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);
            g.drawImage (image, juce::roundToInt (bounds.getX()), juce::roundToInt (bounds.getY()),
                         juce::roundToInt (bounds.getWidth()), juce::roundToInt (bounds.getHeight()),
                         0, frame * frameHeight, image.getWidth(), frameHeight);
        }

        // One picture pointing straight up, turned about its middle
        void turned (juce::Graphics& g, const juce::Image& image, Place bounds, float degrees)
        {
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.setOpacity (1.0f);
            g.drawImageTransformed (image, juce::AffineTransform::scale (bounds.getWidth() / (float) image.getWidth(),
                                                                         bounds.getHeight() / (float) image.getHeight())
                                               .translated (bounds.getX(), bounds.getY())
                                               .rotated (degrees * kPi / 180.0f, bounds.getCentreX(), bounds.getCentreY()));
        }

        juce::Point<float> around (juce::Point<float> centre, float radius, float degrees)
        {
            const float a = degrees * kPi / 180.0f;
            return { centre.x + std::sin (a) * radius, centre.y - std::cos (a) * radius };
        }

        Place disc (float radius, juce::Point<float> at)     { return Place (radius * 2.0f, radius * 2.0f).withCentre (at); }

        // A small waveform drawn as a mark of the waveform switches: ~tri, ~saw, ~sqr, ~pw
        bool drawWave (juce::Graphics& g, const juce::String& mark, juce::Point<float> at, juce::Justification where)
        {
            if (! mark.startsWithChar ('~'))
                return false;
            const float w = 8.0f, h = 4.4f;
            float x = at.x - w * 0.5f;
            if (where.testFlags (juce::Justification::right))
                x = at.x - w;
            else if (where.testFlags (juce::Justification::left))
                x = at.x;
            const float y = at.y - h * 0.5f;
            juce::Path p;
            if (mark == "~tri")
            {
                p.startNewSubPath (x, y + h);
                p.lineTo (x + w * 0.5f, y);
                p.lineTo (x + w, y + h);
            }
            else if (mark == "~saw")
            {
                p.startNewSubPath (x, y + h);
                p.lineTo (x + w * 0.5f, y);
                p.lineTo (x + w * 0.5f, y + h);
                p.lineTo (x + w, y);
                p.lineTo (x + w, y + h);
            }
            else
            {
                const float high = mark == "~pw" ? w * 0.28f : w * 0.5f;
                p.startNewSubPath (x, y + h);
                p.lineTo (x, y);
                p.lineTo (x + high, y);
                p.lineTo (x + high, y + h);
                p.lineTo (x + w, y + h);
                p.lineTo (x + w, y);
            }
            g.strokePath (p, juce::PathStrokeType (0.8f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
            return true;
        }

        void arrowHead (juce::Graphics& g, juce::Point<float> at, int direction, float size)
        {
            juce::Path a;
            const float s = size * (float) direction;
            a.addTriangle (at.x - s * 0.6f, at.y - size * 0.55f, at.x - s * 0.6f, at.y + size * 0.55f, at.x + s * 0.6f, at.y);
            g.fillPath (a);
        }
    }

    float rotaryDegrees (const Part& part, int position)
    {
        const int positions = juce::jmax (2, positionsOf (part));
        const float turn = turnOf (part);
        return -0.5f * turn + turn * (float) juce::jlimit (0, positions - 1, position) / (float) (positions - 1);
    }

    bool centredKnob (int param)
    {
        return param == kDetune || param == kFineTune || param == kLfoPitch || param == kLfoFilter || param == kModPitch
            || param == kModFilter || param == kEnvAmount || param == kOscBalance || param == kNoiseBalance;
    }

    Art::Art()
    {
       #if OXIDE_HAS_FONTS
        panelFace = juce::Typeface::createSystemTypefaceFor (oxidefonts::OxidePanel_ttf, (size_t) oxidefonts::OxidePanel_ttfSize);
        displayFace = juce::Typeface::createSystemTypefaceFor (oxidefonts::Afterglow_ttf, (size_t) oxidefonts::Afterglow_ttfSize);
       #endif
    }

    juce::Font Art::panelFont (float height) const
    {
        if (panelFace != nullptr)
            return juce::Font (juce::FontOptions (panelFace).withHeight (height));
        return juce::Font (juce::FontOptions (height, juce::Font::bold));
    }

    juce::Font Art::displayFont (float height) const
    {
        if (displayFace != nullptr)
            return juce::Font (juce::FontOptions (displayFace).withHeight (height));
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), height, juce::Font::bold));
    }

    void Art::print (juce::Graphics& g, const juce::String& text, float x, float y, float size, juce::Colour colour,
                     juce::Justification where) const
    {
        g.setColour (colour);
        g.setFont (panelFont (size).withExtraKerningFactor (0.06f));
        const auto lines = juce::StringArray::fromTokens (text, "|", {});
        const float row = size * 1.15f;
        float top = y - row * (float) lines.size() * 0.5f;
        for (const auto& line : lines)
        {
            Place box (x - 200.0f, top, 400.0f, row);
            if (where.testFlags (juce::Justification::right))
                box = Place (x - 400.0f, top, 400.0f, row);
            else if (where.testFlags (juce::Justification::left))
                box = Place (x, top, 400.0f, row);
            g.drawText (line, box, where.getOnlyHorizontalFlags() | juce::Justification::verticallyCentred, false);
            top += row;
        }
    }

    // ---- places ----

    Place Art::place (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                if (look->placed)
                    return look->place;
        return part.place;
    }

    bool Art::hidden (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                return look->hidden;
        return false;
    }

    float Art::sweep (const Part& part) const
    {
        if (current != nullptr)
            if (const auto* look = current->lookOf (part))
                if (look->hasSweep)
                    return look->sweep;
        return kSweepDegrees;
    }

    // ---- the still picture ----

    juce::Image Art::backdrop (float pixels) const
    {
        juce::Image image (juce::Image::RGB, juce::jmax (1, juce::roundToInt (width() * pixels)),
                           juce::jmax (1, juce::roundToInt (height() * pixels)), true, juce::SoftwareImageType());
        juce::Graphics g (image);
        if (current != nullptr && current->panel.isValid())
        {
            g.fillAll (juce::Colours::black);
            fitted (g, current->panel, image.getBounds().toFloat());
            return image;
        }
        g.addTransform (juce::AffineTransform::scale (pixels));
        drawPanel (g);
        return image;
    }

    void Art::drawPanel (juce::Graphics& g) const
    {
        const float w = (float) kWidth, h = (float) kHeight;
        // the cream panel, a little lighter at the top
        g.setGradientFill (juce::ColourGradient (kCreamLight, 0.0f, 0.0f, kCream, 0.0f, h, false));
        g.fillRect (Place (0.0f, 0.0f, w, h));

        // the dark grey end cheeks, lit from the upper left, rounded at their outer corners
        for (int side = 0; side < 2; ++side)
        {
            const Place cheek = side == 0 ? Place (0.0f, 0.0f, kCheek, h) : Place (w - kCheek, 0.0f, kCheek, h);
            juce::Path moulding;
            moulding.addRoundedRectangle (cheek.getX(), cheek.getY(), cheek.getWidth(), cheek.getHeight(), 9.0f, 9.0f,
                                          side == 0, side == 1, side == 0, side == 1);
            g.setGradientFill (juce::ColourGradient (side == 0 ? kCheekLight : kCheekMid, cheek.getX(), 0.0f,
                                                     side == 0 ? kCheekMid : kCheekDark, cheek.getRight(), 0.0f, false));
            g.fillPath (moulding);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.08f), 0.0f, 0.0f,
                                                     juce::Colours::black.withAlpha (0.3f), 0.0f, h, false));
            g.fillPath (moulding);
            const float seam = side == 0 ? cheek.getRight() - 0.75f : cheek.getX() + 0.75f;
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawLine (seam, 0.0f, seam, h, 1.5f);
        }

        // the navy: the field (its rectangles laid one over the other), the blocks at both ends
        g.setColour (kNavy);
        for (const auto& box : field())
            g.fillRoundedRectangle (box, 7.0f);
        g.fillRoundedRectangle (kWheelBlock, 7.0f);
        g.fillRoundedRectangle (kNameBlock, 7.0f);

        // the cream plates under the knobs; SEMITONE's buttons hang on stems from the plates over them; VOLUME stands
        // on the navy in a light frame
        for (const auto& part : parts())
        {
            if (part.stem)
            {
                const auto centre = part.place.getCentre();
                g.setColour (kCream);
                g.fillRect (Place (centre.x - 6.0f, centre.y - 40.0f, 12.0f, 40.0f));
                g.fillEllipse (disc (17.0f, centre));
            }
            else if (part.onNavy)
            {
                g.setColour (kCream);
                g.drawRoundedRectangle (plateOf (part).reduced (2.0f, 0.0f).withTrimmedBottom (4.0f), 6.0f, 1.3f);
            }
        }
        for (const auto& plate : plates())
        {
            g.setColour (kCream);
            g.fillRoundedRectangle (plate, 5.0f);
            g.setColour (kCreamEdge.withAlpha (0.6f));
            g.drawRoundedRectangle (plate.reduced (0.4f), 5.0f, 0.7f);
        }

        // the scales, the switches' positions and the names on the plates
        for (const auto& part : parts())
            if (part.kind == Kind::Knob || part.kind == Kind::Rotary)
                drawScale (g, part);

        // the words, the bars, the arrows, the line from FILTER DRIVE to STORE
        for (const auto& p : prints())
            print (g, p.text, p.x, p.y, p.size, p.dark ? kInk : kPrint);
        for (const auto& bar : bars())
        {
            g.setColour (kCream);
            g.fillRoundedRectangle (bar.box, bar.box.getHeight() * 0.28f);
            print (g, bar.title, bar.box.getCentreX(), bar.box.getCentreY() + 0.3f, bar.box.getHeight() * 0.56f, kInk);
        }
        g.setColour (kPrint);
        for (const auto& arrow : arrows())
            arrowHead (g, arrow.at, arrow.direction, 6.0f);
        for (const auto& line : lines())
        {
            g.drawLine (line.from.x, line.from.y, line.to.x, line.to.y, 1.1f);
            const auto way = (line.to - line.from) / line.from.getDistanceFrom (line.to);
            juce::Path head;
            const auto tip = line.to, back = tip - way * 6.0f;
            const juce::Point<float> side (-way.y * 3.0f, way.x * 3.0f);
            head.addTriangle (tip.x, tip.y, back.x + side.x, back.y + side.y, back.x - side.x, back.y - side.y);
            g.fillPath (head);
        }

        // the OCTAVE lamps' dark strip; BEAT's frame
        g.setColour (juce::Colour (0xff141416));
        g.fillRoundedRectangle (kOctaveStrip, 4.0f);
        g.setColour (kPrint.withAlpha (0.85f));
        g.drawRoundedRectangle (kBeatBox, 2.5f, 0.9f);

        // the wheels' framed slots, the push buttons' openings
        for (const auto& part : parts())
        {
            if (part.kind == Kind::Wheel)
            {
                const Place frame = part.place.expanded (4.0f, 5.0f);
                g.setColour (kCreamLight);
                g.fillRoundedRectangle (frame, 4.0f);
                g.setColour (juce::Colours::black);
                g.fillRoundedRectangle (part.place.expanded (1.0f, 1.5f), 2.5f);
            }
            else if (part.kind == Kind::Button && ! part.legend)
            {
                g.setColour (juce::Colours::black.withAlpha (0.45f));
                g.fillEllipse (part.place.expanded (2.0f).translated (0.0f, 0.8f));
            }
        }

        drawName (g);
        drawKeyStrip (g);
    }

    void Art::drawScale (juce::Graphics& g, const Part& part) const
    {
        const auto centre = part.place.getCentre();
        const float r = part.place.getWidth() * 0.5f;
        const auto ink = part.onNavy ? kPrint : kInk;
        g.setColour (ink);
        if (part.kind == Kind::Knob)
        {
            // the ring round the knob over its turn
            juce::Path ring;
            const float half = 0.5f * kSweepDegrees * kPi / 180.0f;
            ring.addCentredArc (centre.x, centre.y, r + 4.0f, r + 4.0f, 0.0f, -half, half, true);
            g.strokePath (ring, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
            if (part.onNavy)
            {
                print (g, part.label, centre.x, centre.y + r + 9.0f, 5.2f, ink);
                return;
            }
            if (part.marks.size() == 3)
            {
                // the ends and the middle: - 0 +, 1 = 2, OSC = NOISE; the ends' marks beside the ring's ends
                print (g, part.marks[0], centre.x - 14.0f, centre.y + r + 3.0f, 4.6f, kInk, juce::Justification::right);
                print (g, part.marks[2], centre.x + 14.0f, centre.y + r + 3.0f, 4.6f, kInk, juce::Justification::left);
                print (g, part.marks[1], centre.x, centre.y - r - 9.0f, 5.6f, kInk);
            }
            else if (part.marks.size() == 8)
            {
                // TEMPO: EXT's dividers round it, light numbers on dark spots
                for (int k = 0; k < 8; ++k)
                {
                    const float degrees = ((float) k + 0.5f) / 8.0f * kSweepDegrees - 0.5f * kSweepDegrees;
                    const auto spot = around (centre, r + 7.0f, degrees);
                    g.setColour (kInk);
                    g.fillEllipse (disc (3.7f, spot));
                    print (g, part.marks[k], spot.x, spot.y + 0.2f, part.marks[k].length() > 1 ? 3.6f : 4.4f, kCream);
                }
            }
            print (g, part.label, centre.x, centre.y + r + 10.0f, 6.3f, kInk);
            return;
        }

        // a rotary switch: a tick at every position, its name beyond it
        for (int p = 0; p < positionsOf (part); ++p)
        {
            const float degrees = rotaryDegrees (part, p);
            const auto from = around (centre, r + 1.0f, degrees), to = around (centre, r + 3.5f, degrees);
            g.setColour (kInk);
            g.drawLine (from.x, from.y, to.x, to.y, 0.9f);
            if (p >= part.marks.size() || part.marks[p].isEmpty())
                continue;
            const auto spot = around (centre, r + 5.0f, degrees);
            const auto where = degrees < -5.0f ? juce::Justification::right
                             : (degrees > 5.0f ? juce::Justification::left : juce::Justification::centred);
            const float x = degrees < -5.0f ? spot.x - 0.3f : (degrees > 5.0f ? spot.x + 0.3f : spot.x);
            if (! drawWave (g, part.marks[p], { x, spot.y }, where))
                print (g, part.marks[p], x, spot.y, part.marks[p].containsChar ('|') ? 4.0f : 4.6f, kInk, where);
        }
        print (g, part.label, centre.x, centre.y + r + 10.0f, 6.3f, kInk);
    }

    void Art::drawName (juce::Graphics& g) const
    {
        // the name in large outlined letters across the block, as the instrument has its own
        const Place block = kNameBlock;
        juce::GlyphArrangement letters;
        letters.addLineOfText (panelFont (60.0f).withExtraKerningFactor (0.04f), "OXIDE", 0.0f, 0.0f);
        juce::Path outline;
        letters.createPath (outline);
        const Place room (block.getX() + 16.0f, block.getY() + 18.0f, block.getWidth() - 32.0f, 80.0f);
        outline.applyTransform (outline.getTransformToScaleToFit (room, false));
        g.setColour (kCream);
        g.strokePath (outline, juce::PathStrokeType (4.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (kNavy);
        g.strokePath (outline, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void Art::drawKeyStrip (juce::Graphics& g) const
    {
        // the notes at the left: what the numbered keys choose
        g.setColour (kCreamLight);
        g.fillRoundedRectangle (kKeyNotes, 5.0f);
        g.setColour (kInk);
        g.drawRoundedRectangle (kKeyNotes.reduced (0.6f), 5.0f, 1.0f);
        const float left = kKeyNotes.getX() + 9.0f;
        print (g, "PRESET VOICES AND HARMONICS 1 to 24", left, kKeyNotes.getY() + 11.0f, 5.6f, kInk, juce::Justification::left);
        print (g, "PROGRAMMABLE VOICES -1 to -12", left, kKeyNotes.getY() + 23.0f, 5.6f, kInk, juce::Justification::left);
        print (g, "PROGRAMMABLE WAVEFORMS -8 to -12", left, kKeyNotes.getY() + 35.0f, 5.6f, kInk, juce::Justification::left);

        // the band of the keys' numbers: a white key's number in a cream box, a black key's on the navy; over and
        // under them the ranges
        const Place band = kKeyBand;
        g.setColour (kNavy);
        g.fillRoundedRectangle (band, 6.0f);
        const float numbers = band.getY() + 25.0f;
        for (int key = kLowestKey; key <= kHighestKey; ++key)
        {
            const float x = keyX (key);
            const juce::String text = key > 0 ? juce::String (key) : (key == 0 ? juce::String ("0") : "-" + juce::String (-key));
            if (blackKey (key))
                print (g, text, x, numbers - 1.0f, 5.4f, kPrint);
            else
            {
                const Place box = Place (24.0f, 12.0f).withCentre ({ x, numbers });
                g.setColour (key == 0 ? kCreamLight : kCream);
                g.fillRoundedRectangle (box, 2.5f);
                print (g, text, x, numbers + 0.3f, key == 0 ? 7.0f : 5.8f, kInk);
            }
        }
        // the key 0's pointer
        {
            juce::Path pointer;
            const float x = keyX (0), y = numbers + 7.0f;
            pointer.addTriangle (x - 4.0f, y, x + 4.0f, y, x, y + 4.5f);
            g.setColour (kCreamLight);
            g.fillPath (pointer);
        }
        auto range = [&] (int from, int to, const char* name, float y)
        {
            const float x0 = keyX (from) - 8.0f, x1 = keyX (to) + 8.0f;
            print (g, name, (x0 + x1) * 0.5f, y, 5.6f, kPrint);
            g.setColour (kPrint);
            const float half = 0.5f * (float) juce::String (name).length() * 4.6f + 10.0f;
            g.drawLine (x0 + 6.0f, y, (x0 + x1) * 0.5f - half, y, 0.8f);
            g.drawLine ((x0 + x1) * 0.5f + half, y, x1 - 6.0f, y, 0.8f);
            arrowHead (g, { x0 + 3.0f, y }, -1, 4.5f);
            arrowHead (g, { x1 - 3.0f, y }, 1, 4.5f);
        };
        range (-12, -3, "WAVEFORMS", band.getY() + 9.0f);
        range (1, 12, "SEQUENCES", band.getY() + 9.0f);
        range (15, 24, "CHAINS", band.getY() + 9.0f);
        range (-7, 7, "TUNE AND TRANSPOSE RANGE", band.getBottom() - 6.5f);
    }

    // ---- the moving parts ----

    void Art::drawKnobFace (juce::Graphics& g, Place bounds, float degrees) const
    {
        const auto centre = bounds.getCentre();
        const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float angle = degrees * kPi / 180.0f;
        // the shadow, the skirt, the knurled body, the top with its white line
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (disc (r * 0.98f, centre.translated (r * 0.07f, r * 0.12f)));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3c3c40), centre.x - r * 0.5f, centre.y - r, juce::Colour (0xff0b0b0c), centre.x + r * 0.5f, centre.y + r, false));
        g.fillEllipse (disc (r * 0.96f, centre));
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        for (int k = 0; k < 24; ++k)
        {
            const auto from = around (centre, r * 0.74f, (float) k * 15.0f), to = around (centre, r * 0.94f, (float) k * 15.0f);
            g.drawLine (from.x, from.y, to.x, to.y, juce::jmax (0.5f, r * 0.04f));
        }
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff48484d), centre.x - r * 0.3f, centre.y - r * 0.7f, juce::Colour (0xff121214), centre.x + r * 0.3f, centre.y + r * 0.7f, false));
        g.fillEllipse (disc (r * 0.7f, centre));
        g.setColour (juce::Colours::white.withAlpha (0.1f));
        g.drawEllipse (disc (r * 0.7f, centre), 0.7f);
        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.drawLine (centre.x + std::sin (angle) * r * 0.12f, centre.y - std::cos (angle) * r * 0.12f,
                    centre.x + std::sin (angle) * r * 0.68f, centre.y - std::cos (angle) * r * 0.68f, juce::jmax (1.3f, r * 0.11f));
    }

    void Art::drawRotaryFace (juce::Graphics& g, Place bounds, float degrees) const
    {
        // the switches have the same black knobs as the pots
        drawKnobFace (g, bounds, degrees);
    }

    void Art::drawKnob (juce::Graphics& g, Place bounds, const Part& part, float position) const
    {
        const float degrees = (juce::jlimit (0.0f, 1.0f, position) - 0.5f) * sweep (part);
        const Picture* picture = current != nullptr ? current->pictureFor (part) : nullptr;
        if (picture != nullptr)
        {
            if (picture->frames > 1)
                frameOf (g, *picture, bounds, position);
            else
                turned (g, picture->image, bounds, degrees);
            return;
        }
        drawKnobFace (g, bounds, degrees);
    }

    void Art::drawRotary (juce::Graphics& g, Place bounds, const Part& part, int position) const
    {
        const float degrees = rotaryDegrees (part, position);
        const Picture* picture = current != nullptr ? current->pictureFor (part) : nullptr;
        if (picture != nullptr)
        {
            if (picture->frames > 1)
                frameOf (g, *picture, bounds, (float) position / (float) juce::jmax (1, positionsOf (part) - 1));
            else
                turned (g, picture->image, bounds, degrees);
            return;
        }
        drawRotaryFace (g, bounds, degrees);
    }

    void Art::drawCap (juce::Graphics& g, Place bounds, bool down) const
    {
        // a round black push button in a grey ring; pressed, it sinks and its top darkens
        const auto centre = bounds.getCentre();
        const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9b6b0), centre.x, centre.y - r, juce::Colour (0xff4f4d4a), centre.x, centre.y + r, false));
        g.fillEllipse (disc (r * 0.98f, centre));
        g.setColour (juce::Colours::black);
        g.fillEllipse (disc (r * 0.8f, centre));
        const auto top = centre.translated (0.0f, down ? r * 0.06f : 0.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (down ? 0xff1c1c1e : 0xff38383c), top.x, top.y - r * 0.7f,
                                                 juce::Colour (0xff09090a), top.x, top.y + r * 0.7f, false));
        g.fillEllipse (disc (r * (down ? 0.68f : 0.72f), top));
        g.setColour (juce::Colours::white.withAlpha (down ? 0.05f : 0.16f));
        g.drawEllipse (disc (r * 0.62f, top.translated (0.0f, -r * 0.05f)), 0.7f);
    }

    void Art::drawButton (juce::Graphics& g, Place bounds, const Part& part, bool down) const
    {
        if (part.legend)
        {
            // only its printed words: pressed, a light frame round them
            if (down)
            {
                g.setColour (kPrint.withAlpha (0.8f));
                g.drawRoundedRectangle (bounds.reduced (1.0f), 3.0f, 1.0f);
            }
            return;
        }
        juce::Image cap;
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            if (look != nullptr && (down ? look->second : look->first).isValid())
                cap = down ? look->second : look->first;
            else
                cap = down ? current->buttonDown : current->buttonUp;
        }
        if (cap.isValid())
            fitted (g, cap, bounds);
        else
            drawCap (g, bounds, down);
        if (part.sign != 0)
        {
            const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            g.setColour (kPrint.withAlpha (0.9f));
            arrowHead (g, bounds.getCentre().translated (0.0f, down ? r * 0.06f : 0.0f), part.sign, r * 0.62f);
        }
    }

    void Art::drawLight (juce::Graphics& g, Place bounds, bool lit) const
    {
        const Place spot = bounds.reduced (bounds.getWidth() * 0.12f);
        if (lit)
        {
            g.setColour (kLampOn.withAlpha (0.3f));
            g.fillEllipse (spot.expanded (spot.getWidth() * 0.5f));
            g.setColour (kLampOn);
            g.fillEllipse (spot);
            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.fillEllipse (spot.reduced (spot.getWidth() * 0.34f).translated (-spot.getWidth() * 0.1f, -spot.getHeight() * 0.1f));
        }
        else
        {
            g.setColour (kLampOff);
            g.fillEllipse (spot);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.fillEllipse (spot.reduced (spot.getWidth() * 0.34f).translated (-spot.getWidth() * 0.1f, -spot.getHeight() * 0.1f));
        }
    }

    void Art::drawLamp (juce::Graphics& g, Place bounds, const Part& part, bool lit) const
    {
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            const auto& own = look != nullptr ? (lit ? look->second : look->first) : juce::Image();
            const auto& picture = own.isValid() ? own : (lit ? current->lampOn : current->lampOff);
            if (picture.isValid())
            {
                fitted (g, picture, bounds);
                return;
            }
        }
        drawLight (g, bounds, lit);
    }

    void Art::drawWheelFace (juce::Graphics& g, Place bounds, float roll) const
    {
        // a ribbed cylinder seen from above: light along its middle, dark at its ends
        g.setColour (juce::Colour (0xff0b0b0c));
        g.fillRoundedRectangle (bounds, 3.0f);
        juce::ColourGradient body (juce::Colour (0xff060607), 0.0f, bounds.getY(), juce::Colour (0xff060607), 0.0f, bounds.getBottom(), false);
        body.addColour (0.5, juce::Colour (0xff3c3c40));
        g.setGradientFill (body);
        g.fillRoundedRectangle (bounds.reduced (1.5f, 0.5f), 3.0f);
        // the ribs roll by as it turns
        const float pitch = 5.0f;
        float offset = std::fmod (roll, pitch);
        if (offset < 0.0f)
            offset += pitch;
        for (float y = bounds.getY() + offset; y < bounds.getBottom(); y += pitch)
        {
            const float shade = 1.0f - std::abs ((y - bounds.getCentreY()) / (bounds.getHeight() * 0.5f));
            g.setColour (juce::Colours::black.withAlpha (0.25f + 0.4f * shade));
            g.drawLine (bounds.getX() + 3.0f, y, bounds.getRight() - 3.0f, y, 1.0f);
        }
    }

    void Art::drawWheel (juce::Graphics& g, Place bounds, const Part& part, float position) const
    {
        const float roll = (juce::jlimit (0.0f, 1.0f, position) - 0.5f) * bounds.getHeight() * 0.9f;
        const Picture* picture = current != nullptr ? current->pictureFor (part) : nullptr;
        if (picture != nullptr)
        {
            // the skin's face, rolled: its picture shifted within the slot
            g.saveState();
            g.reduceClipRegion (bounds.toNearestInt());
            const float h = bounds.getHeight();
            float offset = std::fmod (-roll, h);
            if (offset < 0.0f)
                offset += h;
            fitted (g, picture->image, bounds.translated (0.0f, offset));
            fitted (g, picture->image, bounds.translated (0.0f, offset - h));
            g.restoreState();
        }
        else
            drawWheelFace (g, bounds, -roll);
        // the white mark that shows where the wheel stands
        const float y = bounds.getCentreY() - roll;
        if (y > bounds.getY() + 2.0f && y < bounds.getBottom() - 2.0f)
        {
            g.setColour (kPrint.withAlpha (0.9f));
            g.fillRect (Place (bounds.getX() + 3.0f, y - 1.2f, bounds.getWidth() - 6.0f, 2.4f));
        }
    }

    void Art::drawDisplay (juce::Graphics& g, Place bounds, const Part& part, const juce::String& upper, const juce::String& lower) const
    {
        const auto ink = current != nullptr ? current->displayInk : juce::Colour (kDisplayInk);
        // the display's own picture (the window, unlit), the skin's, or the built-in drawing
        juce::Image picture;
        if (current != nullptr)
        {
            const PartLook* look = current->lookOf (part);
            picture = look != nullptr && look->image.valid() ? look->image.image : current->display;
        }
        if (picture.isValid())
            fitted (g, picture, bounds);
        else
        {
            g.setColour (juce::Colour (0xff1b1b1f));
            g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.1f);
            g.setColour (current != nullptr ? current->displayGround : juce::Colour (kDisplayGround));
            g.fillRoundedRectangle (bounds.reduced (bounds.getHeight() * 0.06f), bounds.getHeight() * 0.08f);
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.fillRect (bounds.reduced (bounds.getHeight() * 0.1f).withHeight (bounds.getHeight() * 0.25f));
        }
        if (upper.isEmpty() && lower.isEmpty())
            return;
        const Place inner = bounds.reduced (bounds.getHeight() * 0.2f, bounds.getHeight() * 0.12f);
        const float row = inner.getHeight() * 0.5f;
        g.setFont (displayFont (row * 0.82f));
        g.setColour (ink.withAlpha (0.78f));
        g.drawText (upper.toUpperCase(), inner.withHeight (row), juce::Justification::centredLeft, true);
        g.setColour (ink);
        g.drawText (lower.toUpperCase(), inner.withTrimmedTop (row), juce::Justification::centredLeft, true);
    }
}
