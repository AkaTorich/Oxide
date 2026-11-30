#include "plugin_processor.h"

#include "engine/calibration.h"
#include "ui/plugin_editor.h"

namespace oxide
{
    namespace
    {
        constexpr const char* kStateTag = "Oxide";
        constexpr const char* kSequencesTag = "Sequences";
        constexpr const char* kWavesTag = "Waves";
        constexpr const char* kArpMemoryTag = "ArpMemory";
        // The project's mark of the output level it was saved with (the output's volts at full scale). A project
        // without it was saved while the plugin came out some 10 dB quieter (line::kOutputVoltsBefore).
        constexpr const char* kLevelMark = "outputVolts";

        int specialParam (int which)                { return which == 0 ? kOsc1Special : kOsc2Special; }
    }

    juce::AudioProcessor::BusesProperties OxideProcessor::buses()
    {
        // the instrument's output, on both channels; it takes no sound in
        return BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    }

    OxideProcessor::OxideProcessor()
        : juce::AudioProcessor (buses()),
          apvts (*this, nullptr, kStateTag, createParameterLayout())
    {
        reader.attach (apvts);
        store->addListener (this);
    }

    OxideProcessor::~OxideProcessor()
    {
        cancelPendingUpdate();
        store->removeListener (this);
    }

    void OxideProcessor::placesMoved (int at, int by)
    {
        // a place held by number stays on its preset; when the one in use is taken out, the panel plays as it stands
        if (presetIndex < 0)
            return;
        if (by > 0)
            presetIndex += presetIndex >= at ? by : 0;
        else if (presetIndex >= at - by)
            presetIndex += by;
        else if (presetIndex >= at)
            presetIndex = -1;
    }

    bool OxideProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
    {
        const auto out = layouts.getMainOutputChannelSet();
        return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    }

    void OxideProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
    {
        preparedRate = juce::jmax (8000.0, sampleRate);
        right.setSize (1, juce::jmax (1, samplesPerBlock));
        prepareEngine();
    }

    void OxideProcessor::prepareEngine()
    {
        preparedPrecision = precision.load();
        engine.prepare (preparedRate, Engine::oversampleFor (preparedRate, preparedPrecision > 0));
        engine.setSettings (reader.settings());
    }

    void OxideProcessor::handle (const juce::MidiMessage& message, int sample)
    {
        if (message.isNoteOn())
            engine.noteOn (message.getNoteNumber(), message.getFloatVelocity(), sample);
        else if (message.isNoteOff())
            engine.noteOff (message.getNoteNumber(), sample);
        else if (message.isPitchWheel())
        {
            const float value = (float) (message.getPitchWheelValue() - 8192) / 8192.0f;
            engine.pitchWheel (value);
            bendWheel.store (value, std::memory_order_relaxed);
        }
        else if (message.isControllerOfType (1))
        {
            const float value = (float) message.getControllerValue() / 127.0f;
            engine.modWheel (value);
            modWheel.store (value, std::memory_order_relaxed);
        }
        else if (message.isSustainPedalOn())
            engine.sustain (true, sample);
        else if (message.isSustainPedalOff())
            engine.sustain (false, sample);
        else if (message.isAllNotesOff() || message.isAllSoundOff())
            engine.allNotesOff (sample);
    }

    void OxideProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        juce::ScopedNoDenormals noDenormals;
        const int numSamples = buffer.getNumSamples();
        if (numSamples <= 0 || buffer.getNumChannels() <= 0)
            return;
        if (precision.load (std::memory_order_relaxed) != preparedPrecision)
            prepareEngine();                            // PRECISION was changed in the menu: the voice starts anew

        // the host's clock; without a host (or without a tempo from it) the sequencer runs at 120
        bool hostPlaying = false;
        double hostQuarters = 0.0, tempo = 120.0;
        if (auto* head = getPlayHead())
            if (const auto position = head->getPosition())
            {
                const auto quarters = position->getPpqPosition();
                const auto bpm = position->getBpm();
                hostPlaying = position->getIsPlaying() && quarters.hasValue();
                hostQuarters = quarters.orFallback (0.0);
                if (bpm.orFallback (0.0) > 1.0)
                    tempo = *bpm;
            }

        // the ARP tab's sequencer: with it on, the notes that came in are the tonic and its pattern is what plays
        sequencer.process (midi, numSamples, preparedRate, tempo, hostPlaying, hostQuarters);
        engine.setSettings (reader.settings());
        engine.hostClock (hostPlaying, hostQuarters, tempo);

        // the window's wheels
        const int moves = wheelMoves.load (std::memory_order_relaxed);
        if (moves != seenWheelMoves)
        {
            seenWheelMoves = moves;
            engine.pitchWheel (bendWheel.load (std::memory_order_relaxed));
            engine.modWheel (modWheel.load (std::memory_order_relaxed));
        }
        // the sequencer's buttons pressed in the window
        {
            const auto taken = buttonFifo.read (buttonFifo.getNumReady());
            for (int i = 0; i < taken.blockSize1; ++i)
                engine.sequencerButton (buttonQueue[(size_t) (taken.startIndex1 + i)] / 2, buttonQueue[(size_t) (taken.startIndex1 + i)] % 2 == 1);
            for (int i = 0; i < taken.blockSize2; ++i)
                engine.sequencerButton (buttonQueue[(size_t) (taken.startIndex2 + i)] / 2, buttonQueue[(size_t) (taken.startIndex2 + i)] % 2 == 1);
        }

        // the block in Vital's pieces, each key and wheel at its own sample
        if (right.getNumSamples() < numSamples)
            right.setSize (1, numSamples, false, false, true);
        float* outLeft = buffer.getWritePointer (0);
        float* outRight = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : right.getWritePointer (0);
        auto event = midi.cbegin();
        for (int start = 0; start < numSamples; start += Engine::kMaxBlock)
        {
            const int count = juce::jmin (Engine::kMaxBlock, numSamples - start);
            for (; event != midi.cend() && (*event).samplePosition < start + count; ++event)
                handle ((*event).getMessage(), juce::jmax (0, (*event).samplePosition - start));
            engine.render (outLeft + start, outRight + start, count);
        }
        for (; event != midi.cend(); ++event)
            handle ((*event).getMessage(), 0);

        for (int channel = 2; channel < buffer.getNumChannels(); ++channel)
            buffer.clear (channel, 0, numSamples);
        gateLight.store (engine.activeVoices() > 0, std::memory_order_relaxed);
        beatLight.store (engine.beat(), std::memory_order_relaxed);

        // what the sequencer shows; the voice changes it asked for go to the message thread
        const auto status = engine.sequencerStatus();
        shownSequencer.editing.store (status.editing, std::memory_order_relaxed);
        shownSequencer.running.store (status.running, std::memory_order_relaxed);
        shownSequencer.repeat.store (status.repeat, std::memory_order_relaxed);
        shownSequencer.replacing.store (status.replacing, std::memory_order_relaxed);
        shownSequencer.chain.store (status.chain, std::memory_order_relaxed);
        shownSequencer.number.store (status.number, std::memory_order_relaxed);
        shownSequencer.place.store (status.place, std::memory_order_relaxed);
        shownSequencer.size.store (status.size, std::memory_order_relaxed);
        shownSequencer.free.store (status.free, std::memory_order_relaxed);
        shownSequencer.held.store (status.held, std::memory_order_relaxed);
        shownSequencer.refused.store (status.refused, std::memory_order_relaxed);
        const int change = engine.takeVoiceChange(), place = engine.takeStore();
        if (change != Sequencer::kNoVoice || place != Sequencer::kNoVoice)
        {
            if (change != Sequencer::kNoVoice)
                pendingVoice.store (change);
            if (place != Sequencer::kNoVoice)
                pendingStore.store (place);
            triggerAsyncUpdate();
        }
        buildingLight.store (engine.buildingWave(), std::memory_order_relaxed);

        // what the buttons set with the keys - a special waveform, the arpeggiator's modes, TRANSPOSE and INTERVAL -
        // into their parameters (the host hears of it as of a knob turned)
        std::array<Voice::Request, Voice::kMaxRequests> requests {};
        const int count = engine.takeRequests (requests);
        for (int r = 0; r < count; ++r)
        {
            const auto& request = requests[(size_t) r];
            int param = kArpMemory;
            switch (request.kind)
            {
                case Voice::kRequestOsc1Special:    param = kOsc1Special; break;
                case Voice::kRequestOsc2Special:    param = kOsc2Special; break;
                case Voice::kRequestArpDirection:   param = kArpDirection; break;
                case Voice::kRequestTranspose:      param = kTranspose; break;
                case Voice::kRequestInterval:       param = kInterval; break;
                default:                            break;
            }
            if (auto* parameter = apvts.getParameter (paramId (param)))
                parameter->setValueNotifyingHost (parameter->convertTo0to1 ((float) request.value));
        }
        midi.clear();
    }

    // ---- the sequencer ----

    void OxideProcessor::sequencerButton (int button, bool down)
    {
        const auto room = buttonFifo.write (1);
        if (room.blockSize1 > 0)
            buttonQueue[(size_t) room.startIndex1] = button * 2 + (down ? 1 : 0);
        else if (room.blockSize2 > 0)
            buttonQueue[(size_t) room.startIndex2] = button * 2 + (down ? 1 : 0);
    }

    void OxideProcessor::handleAsyncUpdate()
    {
        const int place = pendingStore.exchange (Sequencer::kNoVoice);
        if (place != Sequencer::kNoVoice)
            storeVoice (place);
        const int change = pendingVoice.exchange (Sequencer::kNoVoice);
        if (change != Sequencer::kNoVoice)
            changeVoice (change);
    }

    void OxideProcessor::changeVoice (int key)
    {
        // the PANEL voice (and key 0): the panel plays as it stands
        if (key == Sequencer::kPanelVoice || key == 0)
            return;
        auto& memory = *store;
        int index = -1;
        if (key > 0)
        {
            // a pre-set voice: the key's place in the bank in use (the first bank when none is)
            const int bank = juce::isPositiveAndBelow (presetIndex, memory.size()) ? memory.where (presetIndex).bank : 0;
            if (juce::isPositiveAndBelow (bank, memory.numBanks()) && key <= memory.bankSize (bank))
                index = memory.indexOf (bank, key - 1);
        }
        else
        {
            // a programmable voice: the User bank's
            const int bank = memory.findBank (OxideMemory::kUserBank);
            if (bank >= 0 && -key <= memory.bankSize (bank))
                index = memory.indexOf (bank, -key - 1);
        }
        // a voice change takes the voice's sound only: the sequences that play it (a chain changing voices) and the
        // rest of the synthesizer stay as they are
        if (index >= 0)
        {
            presetIndex = index;
            putOnPanel (memory.get (index), false);
        }
    }

    void OxideProcessor::storeVoice (int place)
    {
        // VOICE + STORE + key -1 ... -12: the panel into that place of the User bank; the places before it that are
        // not there yet get the Init sound
        auto& memory = *store;
        const int bank = memory.userBank();
        const int at = juce::jlimit (1, 12, place) - 1;
        while (memory.bankSize (bank) <= at)
        {
            Preset plain = memory.initPreset();
            plain.name = "Voice " + juce::String (memory.bankSize (bank) + 1);
            memory.add (bank, plain);
        }
        Preset preset = panelSound();
        preset.name = "Voice " + juce::String (at + 1);
        presetIndex = memory.indexOf (bank, at);
        memory.set (presetIndex, preset);
        soundName = preset.name;
        say ("Stored in User " + juce::String (at + 1));
    }

    juce::AudioProcessorEditor* OxideProcessor::createEditor()
    {
        return new ui::OxideEditor (*this);
    }

    // ---- the memory ----

    SoundValues OxideProcessor::sound() const
    {
        SoundValues values;
        for (int i = 0; i < kNumSoundParams; ++i)
            values[(size_t) i] = reader.get (i);
        return values;
    }

    void OxideProcessor::setSound (const SoundValues& values)
    {
        for (int i = 0; i < kNumSoundParams; ++i)
            setParam (apvts, i, values[(size_t) i]);
    }

    Preset OxideProcessor::panelSound() const
    {
        // everything the synthesizer holds: every parameter, the ARP tab whole, the sequences, the waves built from
        // harmonics, the arpeggiator's memory
        Preset preset;
        preset.name = soundName;
        preset.values = valuesOf (sound());
        // of the wavetables, those an oscillator plays
        Wavetables played;
        for (int which = 0; which < 2; ++which)
            if (juce::roundToInt (reader.get (kOsc1Special)) == kWavetable1 + which
                || juce::roundToInt (reader.get (kOsc2Special)) == kWavetable1 + which)
                played[(size_t) which] = engine.wavetable (which);
        preset.extra = extrasText (*sequencer.toXml(), juce::String (engine.sequencesText()), juce::String (engine.wavesText()),
                                   juce::String (engine.arpMemoryText()), played);
        return preset;
    }

    void OxideProcessor::putOnPanel (const Preset& preset, bool whole)
    {
        setSound (soundOf (preset));
        soundName = preset.name;
        if (! whole || preset.extra.isEmpty())
            return;
        // the rest of what the preset holds; a part it does not hold stays as it is
        const auto extras = readExtras (preset.extra);
        if (extras.arp != nullptr)
            sequencer.fromXml (*extras.arp);
        if (extras.hasSequences)
            engine.setSequencesText (extras.sequences.toStdString());
        if (extras.hasWaves)
            engine.setWavesText (extras.waves.toStdString());
        if (extras.hasArpMemory)
            engine.setArpMemoryText (extras.arpMemory.toStdString());
        for (int which = 0; which < 2; ++which)
            if (extras.wavetables[(size_t) which] != nullptr)
                engine.setWavetable (which, extras.wavetables[(size_t) which]);
        stateVersion.fetch_add (1);
    }

    // ---- the wavetables ----

    bool OxideProcessor::loadWavetable (int which, const juce::File& file, int frameLength)
    {
        const auto read = readWavetableFile (file, frameLength);
        if (read.table == nullptr)
        {
            say (read.error);
            return false;
        }
        engine.setWavetable (which, read.table);
        playWavetable (which, true);
        say ("OSC " + juce::String (which + 1) + ": " + juce::String (read.table->name()) + ", "
             + juce::String (read.table->frames()) + (read.table->frames() == 1 ? " frame" : " frames") + " of "
             + juce::String (read.frameLength));
        return true;
    }

    void OxideProcessor::playWavetable (int which, bool play)
    {
        // the oscillator's special waveform: its wavetable, or back to its switch's wave
        const int param = specialParam (which);
        const bool plays = juce::roundToInt (reader.get (param)) == kWavetable1 + which;
        if (play != plays)
            setParam (apvts, param, play ? (float) (kWavetable1 + which) : (float) kSwitchWave);
    }

    void OxideProcessor::clearWavetable (int which)
    {
        // whichever oscillator plays it goes back to its switch's wave
        for (const int param : { kOsc1Special, kOsc2Special })
            if (juce::roundToInt (reader.get (param)) == kWavetable1 + which)
                setParam (apvts, param, (float) kSwitchWave);
        engine.setWavetable (which, nullptr);
    }

    void OxideProcessor::loadPreset (int index)
    {
        if (! juce::isPositiveAndBelow (index, store->size()))
            return;
        presetIndex = index;
        putOnPanel (store->get (index), true);
    }

    void OxideProcessor::applySound (const Preset& preset)
    {
        // a sound from a file is no program of the memory: the panel plays it as it stands
        putOnPanel (preset, true);
        presetIndex = -1;
    }

    void OxideProcessor::initSound()
    {
        putOnPanel (store->initPreset(), true);
        presetIndex = -1;
    }

    void OxideProcessor::storePreset (int index)
    {
        if (! juce::isPositiveAndBelow (index, store->size()))
            return;
        // the place keeps the category it is filed under
        Preset preset = panelSound();
        preset.category = store->get (index).category;
        store->set (index, preset);
        presetIndex = index;
    }

    int OxideProcessor::storeNewPreset (int bank)
    {
        // the new place joins the bank's last sounds under their category
        Preset preset = panelSound();
        if (juce::isPositiveAndBelow (bank, store->numBanks()) && store->bankSize (bank) > 0)
            preset.category = store->get (store->indexOf (bank, store->bankSize (bank) - 1)).category;
        presetIndex = store->add (bank, preset);
        return presetIndex;
    }

    void OxideProcessor::say (const juce::String& text)
    {
        message = text;
        ++messages;
    }

    void OxideProcessor::stepPreset (int delta)
    {
        const int count = store->size();
        if (count > 0)
            loadPreset (((presetIndex < 0 ? (delta > 0 ? -1 : 0) : presetIndex) + delta + count) % count);
    }

    void OxideProcessor::savePreset (const juce::String& name)
    {
        const int bank = store->userBank();
        Preset preset = panelSound();
        preset.name = name.substring (0, store->format().nameLength);
        int at = -1;
        for (int place = 0; place < store->bankSize (bank); ++place)
            if (store->get (store->indexOf (bank, place)).name == preset.name)
                at = store->indexOf (bank, place);
        if (at >= 0)
            store->set (at, preset);
        else
            at = store->add (bank, preset);
        presetIndex = at;
        soundName = preset.name;
    }

    // ---- the project ----

    void OxideProcessor::getStateInformation (juce::MemoryBlock& destination)
    {
        const auto xml = apvts.copyState().createXml();
        if (xml == nullptr)
            return;
        xml->setAttribute ("presetName", soundName);
        xml->setAttribute ("presetIndex", presetIndex);
        // the place in use also by its bank and its number there: the row's own count moves as banks come and go
        if (juce::isPositiveAndBelow (presetIndex, store->size()))
        {
            const auto where = store->where (presetIndex);
            xml->setAttribute ("presetBank", store->bankName (where.bank));
            xml->setAttribute ("presetPlace", where.place);
        }
        xml->setAttribute ("precision", precision.load());
        xml->setAttribute (kLevelMark, line::kOutputVoltsAtFullScale);
        xml->addChildElement (sequencer.toXml().release());
        // the instrument's sequences, as the sequencer writes them; its waves built from harmonics
        xml->createNewChildElement (kSequencesTag)->addTextElement (juce::String (engine.sequencesText()));
        xml->createNewChildElement (kWavesTag)->addTextElement (juce::String (engine.wavesText()));
        xml->createNewChildElement (kArpMemoryTag)->addTextElement (juce::String (engine.arpMemoryText()));
        // the wavetables loaded, played or not
        for (int which = 0; which < 2; ++which)
            if (const auto table = engine.wavetable (which))
                xml->addChildElement (wavetableXml (*table, which).release());
        copyXmlToBinary (*xml, destination);
    }

    void OxideProcessor::setStateInformation (const void* data, int size)
    {
        auto xml = getXmlFromBinary (data, size);
        if (xml == nullptr)
            return;
        soundName = xml->getStringAttribute ("presetName", soundName);
        presetIndex = xml->getIntAttribute ("presetIndex", -1);
        if (presetIndex >= store->size())
            presetIndex = -1;
        const int bank = store->findBank (xml->getStringAttribute ("presetBank"));
        const int place = xml->getIntAttribute ("presetPlace", -1);
        if (bank >= 0 && juce::isPositiveAndBelow (place, store->bankSize (bank)))
            presetIndex = store->indexOf (bank, place);
        precision.store (juce::jlimit (0, 1, xml->getIntAttribute ("precision", 0)));
        if (auto* arpXml = xml->getChildByName (ArpSequencer::kXmlTag))
        {
            sequencer.fromXml (*arpXml);
            xml->removeChildElement (arpXml, true);
        }
        if (auto* sequences = xml->getChildByName (kSequencesTag))
        {
            engine.setSequencesText (sequences->getAllSubText().toStdString());
            xml->removeChildElement (sequences, true);
        }
        if (auto* waves = xml->getChildByName (kWavesTag))
        {
            engine.setWavesText (waves->getAllSubText().toStdString());
            xml->removeChildElement (waves, true);
        }
        if (auto* memory = xml->getChildByName (kArpMemoryTag))
        {
            engine.setArpMemoryText (memory->getAllSubText().toStdString());
            xml->removeChildElement (memory, true);
        }
        // the project's wavetables: the ones it holds, none where it holds none
        Wavetables tables;
        while (auto* tableXml = xml->getChildByName (kWavetableTag))
        {
            int which = 0;
            if (auto table = wavetableFromXml (*tableXml, which))
                tables[(size_t) which] = std::move (table);
            xml->removeChildElement (tableXml, true);
        }
        for (int which = 0; which < 2; ++which)
            engine.setWavetable (which, tables[(size_t) which]);
        // a project saved before the output level was raised: its VOLUME is turned down by as much, so it sounds
        // as it was saved
        if (! xml->hasAttribute (kLevelMark))
            for (auto* param : xml->getChildWithTagNameIterator ("PARAM"))
                if (param->getStringAttribute ("id") == paramId (kVolume))
                    param->setAttribute ("value", (double) volumeFromBefore ((float) param->getDoubleAttribute ("value", 0.8)));
        xml->removeAttribute (kLevelMark);
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
        stateVersion.fetch_add (1);
    }
}
