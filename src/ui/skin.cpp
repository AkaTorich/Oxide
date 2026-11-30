#include "skin.h"

#include "art.h"
#include "plugin/presets.h"

namespace oxide::ui
{
    namespace
    {
        juce::String colourText (juce::Colour colour)
        {
            return "#" + colour.toDisplayString (false).toLowerCase();
        }

        bool save (const juce::Image& image, const juce::File& file)
        {
            return skinlib::savePng (image, file);
        }

        // A picture of moving parts, four pixels to a unit, on a clear ground
        juce::Image drawn (float w, float h, const std::function<void (juce::Graphics&)>& draw)
        {
            return skinlib::drawn (w, h, 4.0f, draw);
        }

        // Written into a skin's folder beside the template: what to draw and how the program uses it
        const char* const kSkinGuide =
            "A skin for Oxide: how to draw it\n"
            "================================\n\n"
            "The window is one still picture of the instrument (panel.png) with the moving parts laid over it by the\n"
            "program: knobs and rotary switches it turns, lamps it lights, wheels it rolls, the display it writes on.\n"
            "guide.png shows where every part stands and its name; skin.xml lists the same parts with their places.\n\n"
            "1. panel.png - the whole instrument seen straight from above, with no perspective, in any light you like.\n"
            "   Leave out everything that moves: no knobs, no button caps, no lamps lit, no wheels (their slots stay\n"
            "   empty), the display's place a plain dark strip. Lettering, the scales round the knobs, the cream plates,\n"
            "   the navy field, the strip of the keys' numbers, the end cheeks stay in. Keep the proportions of the\n"
            "   template (width : height as in skin.xml) or change width and height there. Any pixel size will do: a\n"
            "   picture is stretched onto its place.\n"
            "2. The parts, each on a transparent ground, lit as they would be in that scene:\n"
            "   knob.png - a knob POINTING STRAIGHT UP; the program turns it. If the light on it must not turn with it,\n"
            "     draw a strip of frames instead, top to bottom, from the knob's left end to its right end, and write\n"
            "     frames=\"64\" (or how many) in its line of skin.xml.\n"
            "   rotary.png - the rotary switches' knob (the instrument has the same knobs on them), POINTING STRAIGHT UP.\n"
            "   button_up.png / button_down.png - a round push button in its ring, not pressed and pressed in (a button\n"
            "     waiting for its key stays pressed in; the program draws the arrows on the two beside the display).\n"
            "     The buttons have no lamps, as the instrument's have none.\n"
            "   lamp_off.png / lamp_on.png - a small red lamp, dark and lit (the five OCTAVE lamps and BEAT).\n"
            "   wheel.png - a wheel's ribbed face as it shows in its slot; the program rolls it and draws the white mark.\n"
            "   display.png - the display's window with its frame, unlit (dark glass); the program writes the preset's\n"
            "     name, the values and the sequencer's lines over it in the colour of <display ink=\"#..\">.\n"
            "   end_edit is the words END EDIT between the two STEP buttons: a place to click, nothing is drawn on it.\n"
            "3. Every part can be moved, resized, given pictures of its own or hidden: its <part> line in skin.xml takes\n"
            "   x and y (the centre), w and h, sweep (a knob's turn in degrees), image / frames, up / down, off / on,\n"
            "   hidden=\"1\". So the picture decides where things are: draw first, then set the places to match it.\n"
            "4. <display image=\"display.png\" ground=\"#..\" ink=\"#..\"/> gives the display's picture and the colour of\n"
            "   its letters (ground is used only when there is no picture).\n\n"
            "Put the folder into Documents\\Oxide\\Skins and choose it in the display's menu (Skin). While it is on, the\n"
            "window reads the folder again whenever a file in it changes: save a picture and see it.\n";

        // Written beside it: what to ask a picture-making assistant for, message by message
        const char* const kSkinPrompt =
            "Requests for a picture-making assistant (ChatGPT): a photorealistic skin for Oxide\n"
            "==================================================================================\n\n"
            "Send them one at a time. Attach guide.png and panel.png from this folder to the first one, and the\n"
            "picture it returned to each of the next, so every part is lit like the panel.\n\n"
            "--- 1: the panel ---\n"
            "Attached: guide.png (the layout: every part's place is a magenta frame with its name) and panel.png (the\n"
            "same layout drawn plainly). Make a photorealistic picture of this instrument: a British monophonic\n"
            "digital-analog synthesizer of 1983, a cream-coloured metal panel with a dark navy field printed on it, every\n"
            "knob standing on a cream plate of its own with dark lettering and a dark scale ring, light lettering on the\n"
            "navy, a strip numbering the keys along the bottom, thick dark grey rubber end cheeks at the left and the\n"
            "right, photographed from straight above with no perspective and no lens distortion, in a soft even light from\n"
            "the upper left, with the fine scratches, dust and wear of an instrument that has been played for forty years.\n"
            "Keep EXACTLY the layout, proportions (1500 : 412) and lettering of panel.png: every label stays where it is,\n"
            "readable, the name OXIDE in large outlined letters in the navy block at the right, no other brand names or\n"
            "logos. Leave out everything that moves: where a knob stands show only its bare shaft hole, where a push button\n"
            "stands its empty round opening, where a lamp stands its dark hole, the wheel slots empty; where the display\n"
            "stands only a plain black strip (the display is a picture of its own). The picture fills the frame edge to\n"
            "edge, 3000 x 824 pixels. Save as panel.png.\n\n"
            "--- 2: the knobs ---\n"
            "For the panel you made, on a fully transparent ground, seen from straight above, lit by the same light,\n"
            "POINTING STRAIGHT UP: knob.png - a chunky black knob with a knurled side and a white line at twelve o'clock,\n"
            "256 x 256; rotary.png - the same knob for the rotary switches, 256 x 256.\n\n"
            "--- 3: the buttons and the lamps ---\n"
            "On a transparent ground, from straight above, lit the same way: button_up.png / button_down.png - a small\n"
            "round black push button in a grey metal ring, not pressed and pressed in, 96 x 96; lamp_off.png /\n"
            "lamp_on.png - a small round red lamp set in the panel, dark and lit with a soft glow, 48 x 48.\n\n"
            "--- 4: the wheels and the display ---\n"
            "On a transparent ground, from straight above, lit the same way: wheel.png - the ribbed black face of a pitch\n"
            "wheel as it shows in its slot, 96 x 528; display.png - a small segment display window of the instrument's\n"
            "era, unlit: dark smoked red glass in a thin black bezel set into the navy block, a faint reflection of the\n"
            "light from the upper left, no digits on it, 884 x 184 pixels. The program writes the red letters over it.\n\n"
            "Put every picture into this folder under these names. If the panel came out with parts in other places\n"
            "than guide.png shows, change x, y, w, h of those parts' lines in skin.xml to match the picture.\n";

        // The first part of a kind: the one the kind's picture is drawn from
        const Part& sample (Kind kind)
        {
            for (const auto& part : parts())
                if (part.kind == kind)
                    return part;
            return parts().front();
        }
    }

    const Picture* Skin::pictureFor (const Part& part) const
    {
        if (const auto* look = lookOf (part))
            if (look->image.valid())
                return &look->image;
        const Picture* picture = nullptr;
        switch (part.kind)
        {
            case Kind::Knob:    picture = &knob; break;
            case Kind::Rotary:  picture = rotary.valid() ? &rotary : &knob; break;
            case Kind::Wheel:   picture = &wheel; break;
            default:            break;
        }
        return picture != nullptr && picture->valid() ? picture : nullptr;
    }

    juce::File Skin::skinsFolder()
    {
        return skinlib::skinsFolder (dataFolder());
    }

    juce::StringArray Skin::available()
    {
        return skinlib::available (dataFolder());
    }

    std::unique_ptr<Skin> Skin::load (const juce::File& folder)
    {
        // the parts Oxide has, each with its place in the built-in look; a lamp's two pictures are off and on
        auto file = skinlib::SkinFile::read (folder, (float) kWidth, (float) kHeight,
                                             [] (const juce::String& id, skinlib::PartInfo& info)
                                             {
                                                 const auto* part = partFor (id);
                                                 if (part == nullptr)
                                                     return false;
                                                 info.place = part->place;
                                                 info.frames = 1;
                                                 info.offOn = part->kind == Kind::Lamp;
                                                 return true;
                                             });
        if (file == nullptr)
            return nullptr;

        auto skin = std::make_unique<Skin>();
        static_cast<skinlib::SkinFile&> (*skin) = std::move (*file);
        skin->knob = skin->picture ("knob");
        skin->rotary = skin->picture ("rotary");
        skin->wheel = skin->picture ("wheel");
        skin->buttonUp = skin->image ("button", "up");
        skin->buttonDown = skin->image ("button", "down");
        skin->lampOff = skin->image ("lamp", "off");
        skin->lampOn = skin->image ("lamp", "on");
        skin->display = skin->image ("display", "image");
        skin->displayGround = skin->colour ("display", "ground", skin->displayGround);
        skin->displayInk = skin->colour ("display", "ink", skin->displayInk);
        return skin;
    }

    bool exportSkin (const juce::File& folder)
    {
        if (! folder.createDirectory())
            return false;

        // the built-in drawing, not a skin that may be on now
        Art plain;
        bool ok = save (plain.backdrop (2.0f), folder.getChildFile ("panel.png"));

        juce::XmlElement xml ("skin");
        xml.setAttribute ("name", folder.getFileName());
        xml.setAttribute ("width", kWidth);
        xml.setAttribute ("height", kHeight);
        xml.createNewChildElement ("panel")->setAttribute ("image", "panel.png");

        auto face = [&] (Kind kind, const juce::String& file, const std::function<void (juce::Graphics&, Place)>& draw)
        {
            const Place box = sample (kind).place.withZeroOrigin();
            ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { draw (g, box); }), folder.getChildFile (file)) && ok;
        };
        face (Kind::Knob, "knob.png", [&] (juce::Graphics& g, Place box) { plain.drawKnobFace (g, box, 0.0f); });
        {
            auto* e = xml.createNewChildElement ("knob");
            e->setAttribute ("image", "knob.png");
            e->setAttribute ("frames", 1);
        }
        face (Kind::Rotary, "rotary.png", [&] (juce::Graphics& g, Place box) { plain.drawRotaryFace (g, box, 0.0f); });
        xml.createNewChildElement ("rotary")->setAttribute ("image", "rotary.png");
        face (Kind::Button, "button_up.png", [&] (juce::Graphics& g, Place box) { plain.drawCap (g, box, false); });
        face (Kind::Button, "button_down.png", [&] (juce::Graphics& g, Place box) { plain.drawCap (g, box, true); });
        {
            auto* e = xml.createNewChildElement ("button");
            e->setAttribute ("up", "button_up.png");
            e->setAttribute ("down", "button_down.png");
        }
        face (Kind::Lamp, "lamp_off.png", [&] (juce::Graphics& g, Place box) { plain.drawLight (g, box, false); });
        face (Kind::Lamp, "lamp_on.png", [&] (juce::Graphics& g, Place box) { plain.drawLight (g, box, true); });
        {
            auto* e = xml.createNewChildElement ("lamp");
            e->setAttribute ("off", "lamp_off.png");
            e->setAttribute ("on", "lamp_on.png");
        }
        face (Kind::Wheel, "wheel.png", [&] (juce::Graphics& g, Place box) { plain.drawWheelFace (g, box, 0.0f); });
        xml.createNewChildElement ("wheel")->setAttribute ("image", "wheel.png");
        {
            // the display's window, unlit: the program writes its lines over it
            const Part& part = sample (Kind::Display);
            const Place box = part.place.withZeroOrigin();
            ok = save (drawn (box.getWidth(), box.getHeight(), [&] (juce::Graphics& g) { plain.drawDisplay (g, box, part, {}, {}); }),
                       folder.getChildFile ("display.png")) && ok;
        }
        auto* display = xml.createNewChildElement ("display");
        display->setAttribute ("image", "display.png");
        display->setAttribute ("ground", colourText (juce::Colour (kDisplayGround)));
        display->setAttribute ("ink", colourText (juce::Colour (kDisplayInk)));

        // every part with its place: move, resize or hide any of them
        std::vector<skinlib::PartLine> lines;
        for (const auto& part : parts())
            lines.push_back ({ part.id, part.place, part.kind == Kind::Knob ? kSweepDegrees : 0.0f });
        skinlib::addPartLines (xml, lines);
        // the map of the parts: every part's place and name over the panel, for whoever draws
        constexpr float density = 2.0f;
        ok = save (skinlib::guide (plain.backdrop (density), (float) kWidth, (float) kHeight, density, lines, plain.panelFont (5.5f)),
                   folder.getChildFile ("guide.png")) && ok;
        ok = folder.getChildFile ("README.txt").replaceWithText (kSkinGuide) && ok;
        ok = folder.getChildFile ("PROMPT.txt").replaceWithText (kSkinPrompt) && ok;
        return xml.writeTo (folder.getChildFile ("skin.xml")) && ok;
    }
}
