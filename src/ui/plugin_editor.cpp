#include "plugin_editor.h"

#include "tab_look.h"

#include "skinlib/skin_file.h"

namespace oxide::ui
{
    namespace
    {
        constexpr int kTimerHz = 15;
        constexpr int kTouchedTicks = 22;               // how long the display shows a moved control: 1.5 s
        constexpr int kMessageTicks = 30;               // how long the strip shows a message of the PRESETS tab: 2 s
        constexpr int kSkinCheckTicks = 30;             // the skin's folder is looked at every 2 s
        constexpr float kMinScale = 0.6f, kMaxScale = 1.6f;
        const char* const kTabNames[] = { "SYNTH", "ARP", "PRESETS" };

        // the menu's items
        enum
        {
            kSavePreset = 1, kExportSkin, kPrecisionNormal, kPrecisionHigh, kBuiltInSkin = 10, kFirstSkin = 11,
            // the Wavetable part: a WAV into an oscillator, played or not, taken out; the frame's length
            kLoadTable = 900, kPlayTable = 902, kClearTable = 904, kFrameChoice = 910,
            kFirstPreset = 1000
        };
        // the frame lengths the menu offers
        const int kFrameLengths[] = { kFrameFromFile, 256, 512, 1024, 2048, 4096, kFrameWholeFile };
        const char* const kFrameNames[] = { "As the file says", "256", "512", "1024", "2048", "4096", "The whole file is one cycle" };

        juce::File settingsFile()
        {
            return dataFolder().getChildFile ("settings.xml");
        }

        // what the window keeps between its openings, a word each: the skin, the wavetables' folder, the frame's length
        juce::String kept (const char* name)
        {
            if (const auto xml = juce::parseXML (settingsFile()))
                return xml->getStringAttribute (name);
            return {};
        }

        void keep (const char* name, const juce::String& value)
        {
            auto xml = juce::parseXML (settingsFile());
            if (xml == nullptr || ! xml->hasTagName ("Oxide"))
                xml = std::make_unique<juce::XmlElement> ("Oxide");
            xml->setAttribute (name, value);
            settingsFile().getParentDirectory().createDirectory();
            xml->writeTo (settingsFile());
        }

        bool isWav (const juce::String& path)           { return path.endsWithIgnoreCase (".wav") || path.endsWithIgnoreCase (".wave"); }
    }

    std::atomic<int> OxideEditor::windowPaints { 0 }, OxideEditor::partPaints { 0 }, OxideEditor::backdropsMade { 0 },
                     OxideEditor::skinsRead { 0 };

    OxideEditor::OxideEditor (OxideProcessor& p)
        : juce::AudioProcessorEditor (p), processor (p)
    {
        setOpaque (true);
        for (const auto& part : parts())
        {
            PartComponent* made = nullptr;
            switch (part.kind)
            {
                case Kind::Knob:
                case Kind::Rotary:
                    paramControls.push_back (std::make_unique<ParamControl> (*this, processor.state(), part));
                    // "to alter the filter drive, hold the STORE button down (as indicated by the arrow on the panel);
                    // this holds the volume steady while filter drive is adjusted"
                    if (part.param == kVolume)
                        paramControls.back()->setSecond (processor.state().getParameter (paramId (kDrive)), kDrive,
                                                         [this] { return sequencerHeld (Sequencer::kStore); });
                    made = paramControls.back().get();
                    break;
                case Kind::Button:
                {
                    buttons.push_back (std::make_unique<PushButton> (*this, part));
                    auto* button = buttons.back().get();
                    const int action = part.action;
                    if (action >= kSequencerButtons)
                    {
                        const int which = action - kSequencerButtons;
                        button->onClick = [this, which] { sequencerPressed (which); };
                        button->onRelease = [this, which] { sequencerReleased (which); };
                        // a button waiting for its key stays pressed in
                        button->heldWhen = [this, which] { return sequencerHeld (which); };
                    }
                    else
                        button->onClick = [this, action] { pressed (action); };
                    made = button;
                    break;
                }
                case Kind::Lamp:
                {
                    lights.push_back (std::make_unique<Light> (*this, part));
                    auto* light = lights.back().get();
                    if (part.action == kBeat)
                        light->litWhen = [this] { return processor.beatLight.load (std::memory_order_relaxed); };
                    else
                    {
                        // the register's lamp; while a sequence is edited the display shows it the other way round;
                        // while a wave is built from harmonics they blink
                        const int param = part.param, position = part.position;
                        light->litWhen = [this, param, position]
                        {
                            if (processor.buildingLight.load (std::memory_order_relaxed))
                                return (ticks / 3 + position) % 2 == 0;
                            const bool on = juce::roundToInt (valueOf (param)) == position;
                            return processor.shownSequencer.editing.load (std::memory_order_relaxed) ? ! on : on;
                        };
                    }
                    made = light;
                    break;
                }
                case Kind::Wheel:
                {
                    wheels.push_back (std::make_unique<Wheel> (*this, part));
                    auto* wheel = wheels.back().get();
                    auto& value = part.action == kBendWheel ? processor.bendWheel : processor.modWheel;
                    wheel->value = [&value] { return value.load (std::memory_order_relaxed); };
                    wheel->setValue = [this, &value] (float v)
                    {
                        value.store (v, std::memory_order_relaxed);
                        processor.wheelMoves.fetch_add (1);
                    };
                    made = wheel;
                    break;
                }
                case Kind::Display:
                    display = std::make_unique<Display> (*this, part);
                    display->onClick = [this]
                    {
                        const juce::Component::SafePointer<OxideEditor> safe (this);
                        // drawn inside the plugin's own window, as in the rest of the line: a menu in a window of its
                        // own flickers in a host
                        memoryMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (display.get()).withParentComponent (this),
                                                    [safe] (int item)
                                                    {
                                                        if (safe != nullptr && item != 0)
                                                            safe->menuChosen (item);
                                                    });
                    };
                    made = display.get();
                    break;
            }
            if (made != nullptr)
            {
                addAndMakeVisible (*made);
                all.push_back (made);
            }
        }

        // the ARP and PRESETS tabs, the libraries' own, in the panel's lettering and colours
        const auto font = [this] (float height) { return panelArt.panelFont (height); };
        arpeggiator::Host arpHost;
        arpHost.sequencer = &processor.arp();
        arpHost.dataFolder = dataFolder();
        arpHost.extension = ".oxidearp";
        arpHost.colours = tab::arpColours();
        arpHost.font = font;
        arp = std::make_unique<arpeggiator::ArpPage> (arpHost);
        addChildComponent (*arp);
        presets = std::make_unique<presetmenu::PresetPage> (processor, presetmenu::Look { tab::presetColours(), font });
        presets->onLoaded = [this] { timerCallback(); };
        addChildComponent (*presets);
        seenMessages = processor.messages;
        // the frame's length as it was last chosen
        const int wanted = kept ("frame").getIntValue();
        for (const int length : kFrameLengths)
            if (length == wanted)
                frameLength = length;

        setResizable (true, true);
        if (processor.editorWidth.load() > 0)           // opened again: the size it had
            setSize (processor.editorWidth.load(), 10);
        else
            setSize (kWidth, 10);
        chooseSkin (savedSkin());
        showTab (juce::jlimit (0, (int) kNumTabs - 1, processor.shownTab.load()));
        timerCallback();                                // everything shows its value from the first picture on
        startTimerHz (kTimerHz);
    }

    OxideEditor::~OxideEditor()
    {
        stopTimer();
    }

    // ---- the look ----

    juce::String OxideEditor::savedSkin()                       { return kept ("skin"); }
    void OxideEditor::rememberSkin (const juce::String& name)   { keep ("skin", name); }

    void OxideEditor::chooseSkin (const juce::String& name)
    {
        std::unique_ptr<Skin> loaded;
        if (name.isNotEmpty())
        {
            loaded = Skin::load (Skin::skinsFolder().getChildFile (name));
            ++skinsRead;
        }
        panelArt.setSkin (loaded.get());
        skin = std::move (loaded);
        skinStamp = skin != nullptr ? Skin::stampOf (skin->folder) : 0;
        backdrop = {};

        // the window keeps the panel's proportions, whatever the skin's units are
        const float w = panelArt.width(), h = panelArt.height() + (float) kTabStrip;
        const float now = getWidth() > 0 ? (float) getWidth() / w : 0.8f;
        if (auto* limits = getConstrainer())
        {
            limits->setFixedAspectRatio ((double) w / (double) h);
            limits->setSizeLimits (juce::roundToInt (w * kMinScale), juce::roundToInt (h * kMinScale),
                                   juce::roundToInt (w * kMaxScale), juce::roundToInt (h * kMaxScale));
        }
        setSize (juce::roundToInt (w * now), juce::roundToInt (h * now));
        resized();
        showTab (tab);                                  // a skin may hide parts
        repaint();
    }

    juce::File OxideEditor::exportSkinTemplate()
    {
        // a new folder every time: what is being drawn in an older one is never written over
        const auto folder = skinlib::newTemplateFolder (dataFolder());
        return exportSkin (folder) ? folder : juce::File();
    }

    void OxideEditor::makeBackdrop()
    {
        // drawn in the screen's own pixels, so it stays sharp on a scaled display
        const float pixels = scale * (float) juce::Component::getApproximateScaleFactorForComponent (this);
        if (backdrop.isValid() && pixels == backdropScale)
            return;
        backdropScale = pixels;
        backdrop = panelArt.backdrop (pixels);
        ++backdropsMade;
    }

    void OxideEditor::paintBehind (juce::Graphics& g, juce::Component& component)
    {
        makeBackdrop();
        ++partPaints;
        const auto area = component.getBounds() - origin;
        const float ratio = backdropScale / scale;
        g.setOpacity (1.0f);                            // a picture is drawn as strongly as the last colour set
        g.drawImage (backdrop, 0, 0, component.getWidth(), component.getHeight(),
                     juce::roundToInt ((float) area.getX() * ratio), juce::roundToInt ((float) area.getY() * ratio),
                     juce::roundToInt ((float) area.getWidth() * ratio), juce::roundToInt ((float) area.getHeight() * ratio));
    }

    // ---- the window ----

    juce::Rectangle<int> OxideEditor::tabBounds (int index) const
    {
        const int width = juce::roundToInt (96.0f * scale);
        return { juce::roundToInt (10.0f * scale) + index * width, 0, width, origin.y };
    }

    juce::Rectangle<int> OxideEditor::messageBounds() const
    {
        const int left = tabBounds (kNumTabs - 1).getRight() + juce::roundToInt (20.0f * scale);
        return { left, 0, juce::jmax (0, getWidth() - left - juce::roundToInt (14.0f * scale)), origin.y };
    }

    void OxideEditor::paint (juce::Graphics& g)
    {
        ++windowPaints;
        // the strip of tabs
        g.setColour (tab::kStrip);
        g.fillRect (0, 0, getWidth(), origin.y);
        g.setFont (panelArt.panelFont (12.0f * scale).withExtraKerningFactor (0.12f));
        for (int i = 0; i < kNumTabs; ++i)
        {
            const auto area = tabBounds (i);
            if (i == tab)
            {
                g.setColour (tab::kPlate);
                g.fillRect (area.withTrimmedTop (juce::roundToInt (3.0f * scale)));
                g.setColour (tab::kActive);
                g.fillRect (area.withHeight (juce::roundToInt (3.0f * scale)));
            }
            g.setColour (i == tab ? tab::kText : tab::kValue.withAlpha (0.6f));
            g.drawText (kTabNames[i], area, juce::Justification::centred, false);
        }
        if (messageTicks > 0)
        {
            g.setColour (tab::kActive);
            g.drawText (processor.message.toUpperCase(), messageBounds(), juce::Justification::centredRight, true);
        }

        if (tab == kSynthTab)
        {
            makeBackdrop();
            g.setOpacity (1.0f);
            g.drawImage (backdrop, juce::Rectangle<float> ((float) origin.x, (float) origin.y,
                                                           panelArt.width() * scale, panelArt.height() * scale));
        }
    }

    void OxideEditor::resized()
    {
        scale = (float) getWidth() / panelArt.width();
        origin = { 0, juce::roundToInt ((float) kTabStrip * scale) };
        for (auto* component : all)
        {
            const Place at = panelArt.place (component->part());
            component->setBounds (juce::Rectangle<float> (at.getX() * scale, at.getY() * scale, at.getWidth() * scale, at.getHeight() * scale)
                                      .translated ((float) origin.x, (float) origin.y).toNearestInt());
        }
        if (arp != nullptr)
            arp->setBounds (0, origin.y, getWidth(), getHeight() - origin.y);
        if (presets != nullptr)
            presets->setBounds (0, origin.y, getWidth(), getHeight() - origin.y);
        processor.editorWidth.store (getWidth());
    }

    void OxideEditor::showTab (int index)
    {
        tab = juce::jlimit (0, (int) kNumTabs - 1, index);
        processor.shownTab.store (tab);
        const bool synth = tab == kSynthTab;
        for (auto* component : all)
            component->setVisible (synth && ! panelArt.hidden (component->part()));
        if (arp != nullptr)
            arp->setVisible (tab == kArpTab);
        if (presets != nullptr)
        {
            if (tab == kPresetTab)
                presets->refresh();
            presets->setVisible (tab == kPresetTab);
        }
        repaint();
    }

    void OxideEditor::mouseDown (const juce::MouseEvent& e)
    {
        for (int i = 0; i < kNumTabs; ++i)
            if (tabBounds (i).contains (e.getPosition()))
                showTab (i);
    }

    void OxideEditor::touched (int param)
    {
        touchedParam = param;
        touchedTicks = kTouchedTicks;
        // "disturbing the switch makes it release the special waveform" - one of the instrument's; a wavetable stays,
        // its switch says whether PW sets the place in it or (PWM) the oscillator sweeps through it
        const auto instruments = [this] (int special)
        {
            const int now = juce::roundToInt (valueOf (special));
            return now > kSwitchWave && now < kWavetable1;
        };
        if (param == kOsc1Wave && instruments (kOsc1Special))
            setParam (processor.state(), kOsc1Special, 0.0f);
        else if (param == kOsc2Wave && instruments (kOsc2Special))
            setParam (processor.state(), kOsc2Special, 0.0f);
    }

    float OxideEditor::valueOf (int param) const
    {
        return processor.state().getRawParameterValue (paramId (param))->load();
    }

    // ---- the buttons ----

    void OxideEditor::pressed (int action)
    {
        switch (action)
        {
            case kPresetPrevious:
            case kPresetNext:
                processor.stepPreset (action == kPresetPrevious ? -1 : 1);
                break;
            case kOctaveDown:
            case kOctaveUp:
            {
                // "lowers / raises the octave setting of the oscillators each time it is pressed until the limit is
                // reached"
                const int now = juce::roundToInt (valueOf (kOctave));
                setParam (processor.state(), kOctave, (float) juce::jlimit (0, 4, now + (action == kOctaveUp ? 1 : -1)));
                touched (kOctave);
                break;
            }
            default:
                break;
        }
        timerCallback();
    }

    // ---- the sequencer's buttons and display ----

    void OxideEditor::sequencerPressed (int button)
    {
        const auto held = [this] (int which) { return ((processor.shownSequencer.held.load() >> which) & 1) != 0; };
        const bool editing = processor.shownSequencer.editing.load();
        switch (button)
        {
            case Sequencer::kSeq:
            case Sequencer::kStore:
            case Sequencer::kVoice:
            case Sequencer::kRepeatEvent:
            case Sequencer::kOsc1:
            case Sequencer::kOsc2:
            case Sequencer::kTune:
            case Sequencer::kInterval:
                // held down until a key is played with it, or let go with a second click
                processor.sequencerButton (button, ! held (button));
                break;
            case Sequencer::kInsert:
                // editing, INSERT waits for the entry it puts in; else a click sets the arpeggiator's MEMORY mode
                if (editing)
                    processor.sequencerButton (button, ! held (button));
                else
                {
                    processor.sequencerButton (button, true);
                    processor.sequencerButton (button, false);
                }
                break;
            case Sequencer::kStepBack:
            case Sequencer::kStepOn:
            case Sequencer::kSpace:
                processor.sequencerButton (button, true);      // let go with the mouse
                break;
            default:
                processor.sequencerButton (button, true);
                processor.sequencerButton (button, false);
                break;
        }
    }

    void OxideEditor::sequencerReleased (int button)
    {
        if (button == Sequencer::kStepBack || button == Sequencer::kStepOn || button == Sequencer::kSpace)
            processor.sequencerButton (button, false);
    }

    bool OxideEditor::sequencerHeld (int button) const
    {
        return ((processor.shownSequencer.held.load (std::memory_order_relaxed) >> button) & 1) != 0;
    }

    bool OxideEditor::sequencerLines (juce::String& upper, juce::String& lower) const
    {
        const auto& shown = processor.shownSequencer;
        const auto isHeld = [this] (int which) { return sequencerHeld (which); };
        const bool editing = shown.editing.load(), chain = shown.chain.load(), running = shown.running.load();
        const int number = shown.number.load(), place = shown.place.load(), size = shown.size.load();
        const juce::String name = juce::String (chain ? "CHAIN " : "SEQ ") + juce::String (number);
        const auto value = [this] (int param) { return valueText (param, valueOf (param)); };

        // SEMITONE's buttons: what stands now, what a key does
        if (isHeld (Sequencer::kTune) || isHeld (Sequencer::kInterval))
        {
            const bool interval = isHeld (Sequencer::kInterval);
            upper = (interval ? "INTERVAL  " : "TRANSPOSE  ") + value (interval ? kInterval : kTranspose);
            lower = "KEY -7..7  OR LET GO: 0";
            return true;
        }
        // the waveform buttons: what each oscillator plays, what a key does now
        const bool osc1 = isHeld (Sequencer::kOsc1), osc2 = isHeld (Sequencer::kOsc2);
        if (osc1 || osc2)
        {
            upper = (osc1 && osc2) ? juce::String ("OSC 1 + 2")
                                   : (osc1 ? "OSC 1  " + value (kOsc1Special) : "OSC 2  " + value (kOsc2Special));
            if (isHeld (Sequencer::kStore))
                lower = "STORE EDIT: KEY -8..-12";
            else if (osc1 && osc2)
                lower = "KEY -3..-12, 0  OR CLEAR";
            else
                lower = osc1 ? "KEY -3..-12, 0  INS 1-24" : "KEY -3..-12, 0  DEL 1-24";
            return true;
        }

        upper = editing ? "EDIT " + name : name + (running ? (shown.repeat.load() ? "  REPEAT" : "  PLAY") : "  READY");
        if (isHeld (Sequencer::kSeq) && isHeld (Sequencer::kStore))
            lower = "EDIT: KEY 1-12, 15-24";
        else if (isHeld (Sequencer::kVoice) && isHeld (Sequencer::kStore))
            lower = "STORE: KEY -1..-12";
        else if (isHeld (Sequencer::kSeq))
            lower = editing && chain ? "KEY 1-12 INTO THE CHAIN" : "KEY 1-12 15-24 -1..-12";
        else if (isHeld (Sequencer::kVoice))
            lower = "VOICE: KEY -12..24";
        else if (isHeld (Sequencer::kStore))
        {
            upper = "STORE";
            lower = "VOLUME SETS FILTER DRIVE";
        }
        else if (isHeld (Sequencer::kRepeatEvent))
            lower = editing ? "REPEATS: KEY 1..24" : "";
        else if (isHeld (Sequencer::kInsert))
            lower = "INSERT: NEXT ENTRY";
        else if (refusedTicks > 0)
            lower = "NO SPACE LEFT";
        else if (editing)
        {
            const juce::String where = shown.replacing.load() ? "EVENT " + juce::String (place + 1)
                                     : (place >= size ? juce::String ("END") : "BEFORE " + juce::String (place + 1));
            lower = where + " / " + juce::String (size) + "  FREE " + juce::String (shown.free.load());
        }
        else if (running)
            lower = "EVENT " + juce::String (place) + " OF " + juce::String (size);
        else
            return false;                               // nothing held, nothing edited, nothing played
        return true;
    }

    void OxideEditor::timerCallback()
    {
        ++ticks;
        const int state = processor.stateVersion.load();
        const bool brought = state != seenState || processor.presetIndex != seenPreset;    // a preset or a project came
        if (state != seenState)
        {
            seenState = state;
            arp->loadFromSequencer();
        }

        // what a button set with a key - the arpeggiator's direction and mode, TRANSPOSE, INTERVAL, a special
        // waveform - is said on the display, as a knob turned is (a preset bringing them is not)
        static constexpr int kWatchedParams[kWatched] = { kArpDirection, kArpMemory, kTranspose, kInterval, kOsc1Special, kOsc2Special };
        for (int k = 0; k < kWatched; ++k)
        {
            const float now = valueOf (kWatchedParams[k]);
            if (watching && ! brought && tab == kSynthTab && now != watched[(size_t) k])
            {
                touchedParam = kWatchedParams[k];
                touchedTicks = kTouchedTicks;
            }
            watched[(size_t) k] = now;
        }
        watching = true;

        // the sequencer's space ran out: said on its display for two seconds
        const int refused = processor.shownSequencer.refused.load();
        if (refused != seenRefused)
        {
            seenRefused = refused;
            refusedTicks = kMessageTicks;
        }
        else if (refusedTicks > 0)
            --refusedTicks;

        if (tab == kSynthTab)
        {
            for (auto& control : paramControls)
                control->sync();
            for (auto& light : lights)
                light->sync();
            for (auto& wheel : wheels)
                wheel->sync();
            for (auto& button : buttons)
                button->sync();
            if (display != nullptr)
            {
                // a control just moved; else what the buttons and the sequencer have to say; else the sound's name
                juce::String upper, lower;
                if (touchedTicks > 0 && touchedParam >= 0)
                {
                    --touchedTicks;
                    // PW with a wavetable playing is the place in it
                    if (touchedParam != kPulseWidth || ! wavetablePlace (upper, lower))
                    {
                        upper = info (touchedParam).shown;
                        lower = valueText (touchedParam, valueOf (touchedParam));
                    }
                    display->setLines (upper, lower);
                }
                else if (sequencerLines (upper, lower))
                    display->setLines (upper, lower);
                else
                    display->setLines (processor.soundName, processor.gateLight.load (std::memory_order_relaxed) ? "PLAYING" : "");
            }
        }

        // a message of the PRESETS tab: on the strip's right end for two seconds
        if (processor.messages != seenMessages)
        {
            seenMessages = processor.messages;
            messageTicks = kMessageTicks;
            repaint (messageBounds());
        }
        else if (messageTicks > 0 && --messageTicks == 0)
            repaint (messageBounds());

        // the PRESETS tab marks the sound on the panel, however it was loaded
        if (processor.presetIndex != seenPreset)
        {
            seenPreset = processor.presetIndex;
            if (tab == kPresetTab)
                presets->repaint();
        }

        // a skin being drawn: a picture written into its folder shows at once
        if (skin != nullptr && ticks % kSkinCheckTicks == 0 && Skin::stampOf (skin->folder) != skinStamp)
            chooseSkin (skin->folder.getFileName());
    }

    // ---- the menu ----

    juce::PopupMenu OxideEditor::memoryMenu()
    {
        auto& memory = processor.memory();

        juce::PopupMenu menu, presetsMenu, skins;
        for (int bank = 0; bank < memory.numBanks(); ++bank)
        {
            // a bank's presets, under its categories when it files them under several
            juce::PopupMenu bankMenu;
            const auto categories = memory.categories (bank);
            auto addPlaces = [&] (juce::PopupMenu& to, int first, int count)
            {
                for (int place = first; place < first + count; ++place)
                {
                    const int index = memory.indexOf (bank, place);
                    to.addItem (kFirstPreset + index, memory.get (index).name, true, index == processor.presetIndex);
                }
            };
            if (categories.empty())
                addPlaces (bankMenu, 0, memory.bankSize (bank));
            for (const auto& category : categories)
            {
                juce::PopupMenu places;
                addPlaces (places, category.first, category.count);
                bankMenu.addSubMenu (category.title.isNotEmpty() ? category.title : memory.bankName (bank), places);
            }
            presetsMenu.addSubMenu (memory.bankName (bank), bankMenu);
        }
        menu.addSubMenu ("Presets", presetsMenu);
        menu.addItem (kSavePreset, "Save Preset As...");
        menu.addSeparator();

        // the wavetables: a WAV into an oscillator; the tables loaded, ticked while their oscillator plays them (a
        // click sets it playing or back to its switch's wave); taken out; how long a frame is taken to be
        juce::PopupMenu tables, frames;
        for (int which = 0; which < 2; ++which)
            tables.addItem (kLoadTable + which, "Load WAV into OSC " + juce::String (which + 1) + "...");
        tables.addSeparator();
        for (int which = 0; which < 2; ++which)
        {
            const auto table = processor.wavetable (which);
            const bool plays = juce::roundToInt (valueOf (which == 0 ? kOsc1Special : kOsc2Special)) == kWavetable1 + which;
            const juce::String what = table != nullptr ? juce::String (table->name()) + "  (" + juce::String (table->frames())
                                                           + (table->frames() == 1 ? " frame)" : " frames)")
                                                       : juce::String ("none");
            tables.addItem (kPlayTable + which, "OSC " + juce::String (which + 1) + ": " + what, table != nullptr, plays);
        }
        tables.addSeparator();
        for (int which = 0; which < 2; ++which)
            tables.addItem (kClearTable + which, "Clear OSC " + juce::String (which + 1), processor.wavetable (which) != nullptr);
        for (int i = 0; i < (int) std::size (kFrameLengths); ++i)
            frames.addItem (kFrameChoice + i, kFrameNames[i], true, frameLength == kFrameLengths[i]);
        tables.addSubMenu ("Frame Length", frames);
        menu.addSubMenu ("Wavetable", tables);
        menu.addSeparator();

        const auto names = Skin::available();
        skins.addItem (kBuiltInSkin, "Built-in", true, skin == nullptr);
        for (int i = 0; i < names.size(); ++i)
            skins.addItem (kFirstSkin + i, names[i], true, skin != nullptr && skin->folder.getFileName() == names[i]);
        menu.addSubMenu ("Skin", skins);
        menu.addItem (kExportSkin, "Export Skin");

        // how finely the voice is stepped: the same circuit either way, High costs twice the work
        juce::PopupMenu precision;
        precision.addItem (kPrecisionNormal, "Normal", true, processor.precision.load() == 0);
        precision.addItem (kPrecisionHigh, "High", true, processor.precision.load() != 0);
        menu.addSubMenu ("Precision", precision);
        return menu;
    }

    void OxideEditor::askName (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done)
    {
        auto* window = new juce::AlertWindow (title, {}, juce::MessageBoxIconType::NoIcon, this);
        window->addTextEditor ("name", initial);
        window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        const juce::Component::SafePointer<juce::AlertWindow> safe (window);
        window->enterModalState (true, juce::ModalCallbackFunction::create (
            [safe, done] (int result)
            {
                if (result == 1 && safe != nullptr)
                {
                    const auto name = safe->getTextEditorContents ("name").trim();
                    if (name.isNotEmpty())
                        done (name);
                }
            }), true);
    }

    void OxideEditor::menuChosen (int item)
    {
        const juce::Component::SafePointer<OxideEditor> safe (this);
        if (item >= kFirstPreset)
            processor.loadPreset (item - kFirstPreset);
        else if (item >= kLoadTable)
            wavetableChosen (item);
        else if (item >= kFirstSkin)
        {
            const auto names = Skin::available();
            if (item - kFirstSkin < names.size())
            {
                rememberSkin (names[item - kFirstSkin]);
                chooseSkin (names[item - kFirstSkin]);
            }
        }
        else if (item == kBuiltInSkin)
        {
            rememberSkin ({});
            chooseSkin ({});
        }
        else if (item == kSavePreset)
            askName ("Save Preset", processor.soundName, [safe] (const juce::String& name)
            {
                if (safe != nullptr)
                {
                    safe->processor.savePreset (name);
                    safe->processor.say ("Saved to User");
                }
            });
        else if (item == kPrecisionNormal || item == kPrecisionHigh)
            processor.precision.store (item == kPrecisionHigh ? 1 : 0);
        else if (item == kExportSkin)
        {
            const auto folder = exportSkinTemplate();
            if (folder != juce::File())
                folder.revealToUser();
        }
    }

    // ---- the wavetables ----

    void OxideEditor::wavetableChosen (int item)
    {
        if (item >= kFrameChoice && item < kFrameChoice + (int) std::size (kFrameLengths))
        {
            frameLength = kFrameLengths[item - kFrameChoice];
            keep ("frame", juce::String (frameLength));
        }
        else if (item == kLoadTable || item == kLoadTable + 1)
            chooseWavetable (item - kLoadTable);
        else if (item == kPlayTable || item == kPlayTable + 1)
        {
            // a click on a loaded table: its oscillator plays it, or goes back to its switch's wave
            const int which = item - kPlayTable;
            const bool plays = juce::roundToInt (valueOf (which == 0 ? kOsc1Special : kOsc2Special)) == kWavetable1 + which;
            processor.playWavetable (which, ! plays);
        }
        else if (item == kClearTable || item == kClearTable + 1)
            processor.clearWavetable (item - kClearTable);
        timerCallback();
    }

    void OxideEditor::chooseWavetable (int which)
    {
        // from the folder the last one came from
        juce::File start (kept ("wavetables"));
        if (! start.isDirectory())
            start = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
        chooser = std::make_unique<juce::FileChooser> ("A wavetable for OSC " + juce::String (which + 1), start, "*.wav;*.wave");
        const juce::Component::SafePointer<OxideEditor> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe, which] (const juce::FileChooser& chosen)
                              {
                                  const auto file = chosen.getResult();
                                  if (safe == nullptr || file == juce::File())
                                      return;
                                  keep ("wavetables", file.getParentDirectory().getFullPathName());
                                  safe->processor.loadWavetable (which, file, safe->frameLength);
                                  safe->timerCallback();
                              });
    }

    bool OxideEditor::isInterestedInFileDrag (const juce::StringArray& files)
    {
        for (const auto& path : files)
            if (isWav (path))
                return true;
        return false;
    }

    void OxideEditor::filesDropped (const juce::StringArray& files, int x, int y)
    {
        juce::File file;
        for (const auto& path : files)
            if (isWav (path) && file == juce::File())
                file = juce::File (path);
        if (file == juce::File())
            return;
        // which oscillator takes it
        juce::PopupMenu menu;
        menu.addItem (1, file.getFileNameWithoutExtension() + ": into OSC 1");
        menu.addItem (2, file.getFileNameWithoutExtension() + ": into OSC 2");
        const juce::Component::SafePointer<OxideEditor> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (juce::Rectangle<int> (x, y, 1, 1)))
                                                      .withParentComponent (this),
                            [safe, file] (int item)
                            {
                                if (safe == nullptr || item == 0)
                                    return;
                                safe->processor.loadWavetable (item - 1, file, safe->frameLength);
                                safe->timerCallback();
                            });
    }

    bool OxideEditor::wavetablePlace (juce::String& upper, juce::String& lower) const
    {
        // the first oscillator that plays a wavetable (oscillator 2 at OSC1 follows oscillator 1)
        for (int osc = 0; osc < 2; ++osc)
        {
            const int special = juce::roundToInt (valueOf (osc == 0 ? kOsc1Special : kOsc2Special));
            if (special != kWavetable1 && special != kWavetable2)
                continue;
            const auto table = processor.wavetable (special - kWavetable1);
            if (table == nullptr)
                continue;
            const bool sweeps = juce::roundToInt (valueOf (osc == 0 ? kOsc1Wave : kOsc2Wave)) == kPwm;
            const int frame = 1 + juce::roundToInt (valueOf (kPulseWidth) * (float) (table->frames() - 1));
            upper = juce::String (table->name()).substring (0, 24);
            lower = juce::String (sweeps ? "SWEEP TO " : "FRAME ") + juce::String (frame) + " OF " + juce::String (table->frames());
            return true;
        }
        return false;
    }
}
