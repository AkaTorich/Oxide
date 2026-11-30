// Oxide: the colours of the window's tabs beside the panel (ARP, PRESETS) and of the strip that switches them: the
// black of the instrument's panel, its white lettering, the red of its lamps and end cheeks for what is on.
#pragma once

#include "arpeggiator/arp_host.h"
#include "presetmenu/preset_host.h"

namespace oxide::ui::tab
{
    const juce::Colour kStrip (0xff0d0d0e), kPlate (0xff1f1f21), kCell (0xff0b0b0c), kText (0xffeceae4),
                       kValue (0xffcfccc5), kActive (0xffe2432f);

    // the same colours as the libraries' tabs take them
    inline arpeggiator::TabColours arpColours()     { return { kStrip, kPlate, kCell, kText, kValue, kActive }; }
    inline presetmenu::TabColours presetColours()   { return { kStrip, kPlate, kCell, kText, kValue, kActive }; }
}
