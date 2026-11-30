// Oxide: a look made of pictures (the way of Lyserginum, Expanse and Polaris). A skin is a folder in
// Documents\Oxide\Skins with a skin.xml and PNG files. It is modular: the window is a list of parts (layout.h), and the
// skin may give every part, by its name, a place of its own, a size, pictures of its own, or hide it. So a skin can
// keep the built-in arrangement and only redraw it, or lay the whole instrument out anew. "Export Skin" in the
// display's menu writes the built-in look as such a folder, with every part listed, to start from. While a skin is
// on, the window reads its folder again whenever a file in it changes.
//
// skin.xml:
//   <skin name="My skin" width="1500" height="412">      the panel's size in the skin's own units; every place
//                                                         below is in these units, pictures may be larger
//     <panel image="panel.png"/>                          the panel without its moving parts
//   Pictures for a kind of part (each may be left out: the built-in drawing is used):
//     <knob image="knob.png" frames="1"/>                 the knobs. frames="1": one picture, pointing straight up,
//                                                         turned by the program; more: a strip of frames, top to
//                                                         bottom, from the knob's left end to its right end
//     <rotary image="rotary.png"/>                        the rotary switches' knob, pointing straight up
//     <button up="button_up.png" down="button_down.png"/> the round push buttons, out and pressed in (the program
//                                                         draws the arrows of the two beside the display)
//     <lamp off="lamp_off.png" on="lamp_on.png"/>         the lamps (OCTAVE, BEAT)
//     <wheel image="wheel.png"/>                          a wheel's ribbed face; the program rolls it
//     <display image="display.png" ground="#170504" ink="#ff3a24"/>
//                                                         the display: its window, unlit (the program writes its
//                                                         lines over it in the ink's colour); without a picture the
//                                                         window is drawn in the ground's colour
//   Any part, by its name (the names: Export Skin lists them all):
//     <part id="frequency" x= y= w= h=                    its centre and size
//           sweep="300"                                   a knob's turn, degrees
//           image="" frames=""                            a knob's, rotary's or wheel's own picture
//           up="" down="" off="" on=""                    a button's or a lamp's own pictures
//           hidden="1"/>                                  the part is not shown
//   </skin>
// Anything left out keeps the built-in look's place or drawing.
// Reading the folder, the parts' looks and the pieces of a template are Code\Libraries\SkinLibrary's, the same for
// every synth of the line; what kinds of parts there are and their pictures are Oxide's own, here.
#pragma once

#include "layout.h"

#include "skinlib/skin_file.h"

namespace oxide::ui
{
    class Art;

    // the built-in display's colours: a dark red ground, red segments
    constexpr juce::uint32 kDisplayGround = 0xff170504, kDisplayInk = 0xffff3a24;

    using Picture = skinlib::Picture;
    using PartLook = skinlib::PartLook;             // what a skin says about one part

    // A skin as read: the library's (its name, folder, size, panel, the parts' looks) and the pictures of Oxide's
    // kinds of parts
    struct Skin : skinlib::SkinFile
    {
        Picture knob, rotary, wheel;
        juce::Image buttonUp, buttonDown, lampOff, lampOn, display;
        juce::Colour displayGround { kDisplayGround }, displayInk { kDisplayInk };

        using skinlib::SkinFile::lookOf;
        const PartLook* lookOf (const Part& part) const     { return lookOf (juce::String (part.id)); }
        // The picture a knob, a rotary or a wheel is drawn with (null: the built-in drawing)
        const Picture* pictureFor (const Part& part) const;

        // Reads a skin folder; null when it has no readable skin.xml
        static std::unique_ptr<Skin> load (const juce::File& folder);

        static juce::File skinsFolder();            // Documents\Oxide\Skins
        static juce::StringArray available();       // the folders there that hold a skin.xml
        // Changes when a file of the skin is written again: the window then reads the skin anew
        static juce::int64 stampOf (const juce::File& folder)   { return skinlib::stampOf (folder); }
    };

    // Writes the built-in look as a skin folder: every picture and a skin.xml with every part
    bool exportSkin (const juce::File& folder);
}
