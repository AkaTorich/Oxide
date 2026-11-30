#include "presets.h"

#include "arpeggiator/arp_sequencer.h"

#include "OxideBanks.h"

#include <map>

namespace oxide
{
    juce::File dataFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Oxide");
    }

    SoundValues plainSound()
    {
        SoundValues values;
        for (int i = 0; i < kNumSoundParams; ++i)
            values[(size_t) i] = info (i).initial;
        return values;
    }

    SoundValues soundOf (const Preset& preset)
    {
        SoundValues values = plainSound();
        for (size_t i = 0; i < values.size() && i < preset.values.size(); ++i)
            values[i] = preset.values[i];
        return values;
    }

    std::vector<float> valuesOf (const SoundValues& values)
    {
        return { values.begin(), values.end() };
    }

    namespace
    {
        constexpr const char* kExtrasTag = "Extras";
        // the texts' lines are kept on one line of the file, joined by this
        constexpr const char* kLineJoin = " | ";

        juce::String oneLine (const juce::String& lines)
        {
            return juce::StringArray::fromLines (lines.trimEnd()).joinIntoString (kLineJoin);
        }

        juce::String lines (const juce::String& joined)
        {
            juce::StringArray parts;
            parts.addTokens (joined, "|", "");
            parts.trim();
            parts.removeEmptyStrings();
            return parts.joinIntoString ("\n") + "\n";
        }
    }

    juce::String extrasText (const juce::XmlElement& arp, const juce::String& sequences, const juce::String& waves,
                             const juce::String& arpMemory, const Wavetables& wavetables)
    {
        juce::XmlElement extras (kExtrasTag);
        extras.addChildElement (new juce::XmlElement (arp));
        extras.createNewChildElement ("Sequences")->addTextElement (oneLine (sequences));
        extras.createNewChildElement ("Waves")->addTextElement (oneLine (waves));
        extras.createNewChildElement ("ArpMemory")->addTextElement (arpMemory.trim());
        for (int which = 0; which < (int) wavetables.size(); ++which)
            if (wavetables[(size_t) which] != nullptr)
                extras.addChildElement (wavetableXml (*wavetables[(size_t) which], which).release());
        return extras.toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
    }

    Extras readExtras (const juce::String& text)
    {
        Extras extras;
        const auto xml = juce::parseXML (text);
        if (xml == nullptr || ! xml->hasTagName (kExtrasTag))
            return extras;
        if (const auto* arp = xml->getChildByName (arpeggiator::ArpSequencer::kXmlTag))
            extras.arp = std::make_unique<juce::XmlElement> (*arp);
        if (const auto* sequences = xml->getChildByName ("Sequences"))
        {
            extras.sequences = lines (sequences->getAllSubText());
            extras.hasSequences = true;
        }
        if (const auto* waves = xml->getChildByName ("Waves"))
        {
            extras.waves = lines (waves->getAllSubText());
            extras.hasWaves = true;
        }
        if (const auto* memory = xml->getChildByName ("ArpMemory"))
        {
            extras.arpMemory = memory->getAllSubText().trim();
            extras.hasArpMemory = true;
        }
        for (const auto* child : xml->getChildWithTagNameIterator (kWavetableTag))
        {
            int which = 0;
            if (auto table = wavetableFromXml (*child, which))
                extras.wavetables[(size_t) which] = std::move (table);
        }
        return extras;
    }

    presetmenu::Format memoryFormat()
    {
        presetmenu::Format format;
        format.product = "Oxide";
        format.bankExtension = ".oxidebank";
        format.presetExtension = ".oxidepreset";
        format.initName = "Init";
        format.extraTag = kExtrasTag;
        for (int i = 0; i < kNumSoundParams; ++i)
            format.params.push_back ({ info (i).id, info (i).minimum, info (i).maximum, info (i).initial });
        return format;
    }

    namespace
    {
        // The factory banks the plugin carries (data/banks), in the order of their files' names
        std::vector<presetmenu::FactoryBank> carriedBanks (const presetmenu::Format& format)
        {
            std::map<juce::String, juce::String> files;
            for (int i = 0; i < oxidebanks::namedResourceListSize; ++i)
            {
                int size = 0;
                if (const char* data = oxidebanks::getNamedResource (oxidebanks::namedResourceList[i], size))
                    files[oxidebanks::originalFilenames[i]] = juce::String::fromUTF8 (data, size);
            }
            juce::StringArray names, texts;
            for (const auto& [name, text] : files)
            {
                names.add (name);
                texts.add (text);
            }
            return presetmenu::factoryBanksFrom (format, names, texts);
        }
    }

    OxideMemory::OxideMemory()
        : presetmenu::BankMemory (memoryFormat(), carriedBanks (memoryFormat()))
    {
    }

    int OxideMemory::userBank()
    {
        const int found = findBank (kUserBank);
        return found >= 0 ? found : addBank (kUserBank);
    }
}
