// OxideTest's loudness meter: how loud each voice of a list plays, so that the factory voices can be set to one
// loudness with their VOLUME (tools/make_factory.py asks for the figures and writes the knob).
//   OxideTest --loudness <plan> <out>      every line of the plan played by the plugin itself, as a host would with
//                                          its transport stopped at 140 beats a minute (so the clocked voices run
//                                          on the plugin's own count of the host's tempo)
// A line of the plan:  name <tab> phrase <tab> id=value id=value ...   (the values that differ from the Init sound).
// A phrase is how such a sound is played: bass, roll, lead, line, pad, fx, arp (a chord held for the arpeggiator) or
// duo (two keys), with ":+12" or ":-12" after it to move it by half steps.
// A line of the result: name <tab> the loudest 200 ms in LUFS (ITU-R BS.1770's K-weighting, both channels; a shorter
// window than its 400 ms, so that a short sound is not taken for a quiet one) <tab> the peak in dB of full scale
// <tab> how bright it is (the share above 2 kHz, dB) <tab> the seconds until it is heard (within 20 dB of its
// loudest) <tab> the seconds played.
#pragma once

#include <juce_core/juce_core.h>

namespace oxide::loudness
{
    int measurePlan (const juce::File& plan, const juce::File& out);
}
