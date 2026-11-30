// Oxide: the window. A strip over the panel switches three tabs: SYNTH (the panel), ARP (the arpeggiator with the
// Melody Atoms generators and a piano roll, Code\Libraries\Arpeggiator) and PRESETS (the memory,
// Code\Libraries\PresetMenu); the strip's right end shows the PRESETS tab's messages. The panel is built from the list
// of parts (layout.h): one component a part, placed where the built-in look or the skin puts it. The panel without its
// moving parts is one still picture, drawn once for the window's size; fifteen times a second the timer lets every
// part compare what it shows with what it should show, and only what changed is painted again.
// OCTAVE's buttons step the register (its lamps show it), the wheels stand in for the host's, BEAT lights with the
// tempo clock's pulses. A click on the display opens the menu: presets, the skin, the precision.
// The push buttons are the instrument's, and as on it none has a lamp: a key played while one of them is held makes
// a command, so TUNE / TRANSPOSE, INTERVAL, OSC 1, OSC 2, VOICE, STORE, SEQ, REPEAT EVENT and (editing) INSERT stay
// pressed in when clicked until a key is played or they are clicked again; the STEP buttons and SPACE are down while
// the mouse holds them; DELETE is pressed and let go at once; END EDIT, both STEP buttons at once, is a click on its
// words between them. While STORE is pressed in, VOLUME sets FILTER DRIVE, as the line on the panel says.
// The display (the instrument has none: its OCTAVE lamps blink) says what a held button waits for, where the
// sequencer stands, and what a button set - the arpeggiator's direction and mode, TRANSPOSE, INTERVAL, a special
// waveform. While a sequence is edited the OCTAVE lamps show the register the other way round, as the instrument's.
// The wavetables (which the instrument has not, and the panel has no part for) are worked from the display's menu -
// Wavetable: a WAV into OSC 1 or OSC 2, played or not, taken out, how long a frame is taken to be - or by dropping a
// WAV file on the window. PW then walks through the table's frames and the display says at which it stands.
#pragma once

#include "controls.h"
#include "plugin/plugin_processor.h"

#include "arpeggiator/arp_page.h"
#include "presetmenu/preset_page.h"

namespace oxide::ui
{
    class OxideEditor : public juce::AudioProcessorEditor,
                        public Panel,
                        public juce::FileDragAndDropTarget,
                        private juce::Timer
    {
    public:
        explicit OxideEditor (OxideProcessor&);
        ~OxideEditor() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;

        // a WAV file dropped on the window: a wavetable for OSC 1 or OSC 2
        bool isInterestedInFileDrag (const juce::StringArray& files) override;
        void filesDropped (const juce::StringArray& files, int x, int y) override;

        // Panel
        void paintBehind (juce::Graphics&, juce::Component&) override;
        const Art& art() const override                 { return panelArt; }
        void touched (int param) override;

        // For the checks
        void showTab (int tab);
        void chooseSkin (const juce::String& name);     // empty: the built-in look
        juce::File exportSkinTemplate();
        juce::PopupMenu memoryMenu();
        arpeggiator::ArpPage& arpPage()                 { return *arp; }
        presetmenu::PresetPage& presetPage()            { return *presets; }
        // what the window has drawn so far: whole-window paints, parts painted, still pictures made, skins read
        static std::atomic<int> windowPaints, partPaints, backdropsMade, skinsRead;

    private:
        enum { kSynthTab, kArpTab, kPresetTab, kNumTabs };

        void timerCallback() override;
        void makeBackdrop();
        juce::Rectangle<int> tabBounds (int tab) const;
        juce::Rectangle<int> messageBounds() const;     // the strip's right end
        void menuChosen (int item);
        void pressed (int action);
        void sequencerPressed (int button);
        void sequencerReleased (int button);
        bool sequencerHeld (int button) const;
        // what the sequencer and the held buttons have to say; false when nothing
        bool sequencerLines (juce::String& upper, juce::String& lower) const;
        float valueOf (int param) const;
        void askName (const juce::String& title, const juce::String& initial, std::function<void (const juce::String&)> done);
        static juce::String savedSkin();
        static void rememberSkin (const juce::String& name);
        void chooseWavetable (int which);               // a WAV file asked for, into oscillator 1 or 2 (0, 1)
        void wavetableChosen (int item);                // an item of the menu's Wavetable part
        // PW as the place in the wavetable an oscillator plays: the table's name and the frame; false: none plays one
        bool wavetablePlace (juce::String& upper, juce::String& lower) const;

        OxideProcessor& processor;
        Art panelArt;
        std::unique_ptr<Skin> skin;
        juce::int64 skinStamp = 0;

        juce::Image backdrop;
        float backdropScale = 0.0f, scale = 1.0f;
        juce::Point<int> origin;                        // the panel's corner in the window: under the tab strip

        // the parts, each kind in its own list; `all` holds every one of them in the order of the list of parts
        std::vector<std::unique_ptr<ParamControl>> paramControls;
        std::vector<std::unique_ptr<PushButton>> buttons;
        std::vector<std::unique_ptr<Light>> lights;
        std::vector<std::unique_ptr<Wheel>> wheels;
        std::unique_ptr<Display> display;
        std::vector<PartComponent*> all;
        std::unique_ptr<arpeggiator::ArpPage> arp;
        std::unique_ptr<presetmenu::PresetPage> presets;
        std::unique_ptr<juce::FileChooser> chooser;
        int frameLength = kFrameFromFile;               // how long a wavetable's frame is taken to be (the menu)

        int tab = kSynthTab, ticks = 0, touchedParam = -1, touchedTicks = 0, seenState = -1, seenPreset = -2;
        int seenMessages = 0, messageTicks = 0;         // the PRESETS tab's message: shown for two seconds
        int seenRefused = 0, refusedTicks = 0;          // the sequencer's space ran out: said for two seconds
        // what the buttons set with the keys: shown on the display when it changes (not when a preset brings it)
        static constexpr int kWatched = 6;
        std::array<float, kWatched> watched {};
        bool watching = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OxideEditor)
    };
}
