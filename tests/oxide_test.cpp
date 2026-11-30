// OxideTest: the checks of Oxide without a DAW, and its tools.
//   OxideTest [folder]                     the checks; with a folder the window's snapshots are written there
//   OxideTest --window <folder>            the sequencer (an edit, entries, END EDIT, STEP->, kept as text), the special
//                                          waveforms and the arpeggiator's modes (buttons + keys, a wave built from
//                                          harmonics, the memory running on), the wavetables (WAV files of the
//                                          usual makes read, played, kept), the plugin and its window: a note sounds,
//                                          the panel at three sizes, the ARP and PRESETS tabs, every skin of
//                                          Documents\Oxide\Skins
//   OxideTest --skin-template <folder>     the built-in look as a skin folder, as Export Skin writes it
//   OxideTest --profile                    what a block costs: a held note, the heavy settings, silence
//   OxideTest --render <wav>               a short line of notes of the Init sound, for listening
//   OxideTest --loudness <plan> <out>      how loud each voice of a list plays (loudness.h)
// The sound checks: A 440, the OCTAVE register, a filter section's low-pass and its slope, a section singing by itself
// with Q at its end and ringing out below that, the envelopes' ranges, a released note dying and the engine going
// quiet.
#include "loudness.h"

#include "engine/engine.h"
#include "engine/envelope.h"
#include "engine/knobs.h"
#include "engine/oscar_filter.h"
#include "plugin/plugin_processor.h"
#include "ui/plugin_editor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <iostream>
#include <vector>

using namespace oxide;

namespace
{
    int failures = 0;

    void check (bool ok, const juce::String& what)
    {
        std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl;
        if (! ok)
            ++failures;
    }

    // A held note rendered for `seconds` (the output); the settings as given
    std::vector<float> play (const Settings& settings, int note, double seconds, double rate = 48000.0)
    {
        Engine engine;
        engine.prepare (rate);
        engine.setSettings (settings);
        std::vector<float> left ((size_t) (seconds * rate), 0.0f), right (left.size(), 0.0f);
        engine.noteOn (note, 1.0f, 0);
        const int total = (int) left.size();
        for (int start = 0; start < total; start += Engine::kMaxBlock)
            engine.render (left.data() + start, right.data() + start, std::min (Engine::kMaxBlock, total - start));
        return left;
    }

    // The frequency of a steady wave, from its rising zero crossings over the second half
    double frequencyOf (const std::vector<float>& wave, double rate)
    {
        const size_t from = wave.size() / 2;
        double first = -1.0, last = -1.0;
        int crossings = 0;
        for (size_t i = from + 1; i < wave.size(); ++i)
            if (wave[i - 1] < 0.0f && wave[i] >= 0.0f)
            {
                const double at = (double) (i - 1) + wave[i - 1] / (wave[i - 1] - wave[i]);
                if (first < 0.0)
                    first = at;
                last = at;
                ++crossings;
            }
        return crossings > 1 ? (crossings - 1) * rate / (last - first) : 0.0;
    }

    double rms (const std::vector<float>& wave, size_t from, size_t to)
    {
        double sum = 0.0;
        to = std::min (to, wave.size());
        for (size_t i = from; i < to; ++i)
            sum += wave[i] * wave[i];
        return to > from ? std::sqrt (sum / (double) (to - from)) : 0.0;
    }

    double cents (double f, double reference)               { return 1200.0 * std::log2 (f / reference); }

    // Oscillator 1's sawtooth alone through the open filter, the volume held
    Settings plainSaw()
    {
        Settings s;
        s.oscBalance = 0.0f;
        s.frequency = 1.0f;
        s.envAmount = 0.5f;
        s.q = 0.0f;
        s.sustain[0] = 1.0f;
        return s;
    }

    // One filter section alone: its low-pass' gain at `hertz` for a quiet sine, at a cutoff and a resonance current
    double sectionGain (double cutoff, double resonance, double hertz)
    {
        const double rate = 192000.0;
        FilterSection section;
        const double g = std::tan (3.14159265358979 * cutoff / rate);
        double peak = 0.0;
        const int n = (int) (rate * 0.5);
        for (int i = 0; i < n; ++i)
        {
            section.process (0.01 * std::sin (2.0 * 3.14159265358979 * hertz * i / rate), g, resonance);
            if (i > n / 2)
                peak = std::max (peak, std::abs (section.lowPass()));
        }
        return peak / 0.01;
    }

    void soundChecks()
    {
        std::cout << "Sound" << std::endl;
        const double rate = 48000.0;
        {
            const double f = frequencyOf (play (plainSaw(), 69, 1.0, rate), rate);
            check (std::abs (cents (f, 440.0)) < 2.0, "A 440: " + juce::String (f, 3) + " Hz");
        }
        {
            auto s = plainSaw();
            s.octave = 3;                                       // 4': an octave up
            const double f = frequencyOf (play (s, 57, 1.0, rate), rate);
            check (std::abs (cents (f, 440.0)) < 2.0, "OCTAVE 4' plays an octave up (" + juce::String (f, 1) + " Hz)");
        }
        {
            const double passes = sectionGain (1000.0, cal::kResonanceMost, 100.0);
            const double stops = sectionGain (1000.0, cal::kResonanceMost, 8000.0);
            check (passes > 0.9 && passes < 1.1, "a section's low-pass passes below its frequency (" + juce::String (passes, 3) + ")");
            check (stops < 0.03, "and falls 12 dB an octave above it (" + juce::String (stops, 4) + " at 3 octaves)");
        }
        {
            // Q all the way: a struck section sings on by itself; a little below its singing point it rings and dies
            for (const double knob : { 1.0, 0.7 })
            {
                const double rate2 = 192000.0;
                FilterSection section;
                const double g = std::tan (3.14159265358979 * 500.0 / rate2);
                const double current = cal::kResonanceMost * std::pow (cal::kResonanceLeast / cal::kResonanceMost, knob);
                section.process (2.0, g, current);
                double early = 0.0, late = 0.0;
                for (int i = 0; i < (int) (rate2 * 3.0); ++i)
                {
                    section.process (0.0, g, current);
                    const double y = std::abs (section.bandPass());
                    if (i > (int) (rate2 * 0.5) && i < (int) (rate2 * 0.6)) early = std::max (early, y);
                    if (i > (int) (rate2 * 2.9)) late = std::max (late, y);
                }
                if (knob == 1.0)
                    check (late > 0.1 && late < cal::kOpAmpSwing && std::isfinite (late),
                           "Q all the way: the section sings by itself (" + juce::String (late, 3) + " V)");
                else
                    check (late < early * 0.5 + 1.0e-6, "Q at 7: it rings and dies (" + juce::String (early, 4) + " V -> " + juce::String (late, 6) + " V)");
            }
        }
        {
            const double a0 = Envelope::timeSeconds (0.0, cal::kVolumeAttackLongest), a1 = Envelope::timeSeconds (1.0, cal::kVolumeAttackLongest);
            const double d0 = Envelope::timeSeconds (0.0, cal::kTimeLongest), d1 = Envelope::timeSeconds (1.0, cal::kTimeLongest);
            check (a0 < 0.001 && a1 > 15.0, "the volume ATTACK " + juce::String (a0 * 1000.0, 1) + " ms ... " + juce::String (a1, 1) + " s");
            check (d0 < 0.001 && d1 > 60.0, "DECAY, RELEASE " + juce::String (d0 * 1000.0, 1) + " ms ... " + juce::String (d1, 1) + " s");
        }
        {
            // a released note dies, and then nothing is computed
            Engine engine;
            engine.prepare (rate);
            engine.setSettings (plainSaw());
            std::vector<float> left ((size_t) Engine::kMaxBlock), right ((size_t) Engine::kMaxBlock);
            engine.noteOn (60, 1.0f, 0);
            for (int i = 0; i < 40; ++i)
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
            engine.noteOff (60, 0);
            for (int i = 0; i < 20000 && ! engine.silent(); ++i)
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
            check (engine.silent() && engine.activeVoices() == 0, "a released note dies and the engine goes quiet");
        }
        {
            // a voice that waits for the host's clock is heard with the host stopped: the clock runs on at its tempo
            auto s = plainSaw();
            s.triggering = kExternal;
            s.tempo = 0.05f;                                    // every one of the host's sixteenths
            s.gateTime = 0.2f;
            Engine engine;
            engine.prepare (rate);
            engine.setSettings (s);
            std::vector<float> out ((size_t) rate), right ((size_t) Engine::kMaxBlock);
            engine.noteOn (60, 1.0f, 0);
            for (size_t start = 0; start + Engine::kMaxBlock <= out.size(); start += Engine::kMaxBlock)
            {
                engine.hostClock (false, 0.0, 140.0);
                engine.render (out.data() + start, right.data(), Engine::kMaxBlock);
            }
            check (rms (out, out.size() / 4, out.size()) > 0.003, "TRIGGERING at EXT sounds while the host stands still");
        }
    }

    // The sequencer worked as the instrument's: an edit, entries from the keys and the buttons, END EDIT, STEP->
    void sequencerChecks()
    {
        std::cout << "Sequencer" << std::endl;
        Engine engine;
        engine.prepare (48000.0);
        Settings s;
        s.tempo = 0.8f;                                 // about 12 beats a second
        engine.setSettings (s);
        std::vector<float> left ((size_t) Engine::kMaxBlock), right ((size_t) Engine::kMaxBlock);
        auto block = [&] { engine.render (left.data(), right.data(), Engine::kMaxBlock); };
        auto tap = [&] (int note) { engine.noteOn (note, 1.0f, 0); block(); engine.noteOff (note, 0); block(); };
        auto click = [&] (int button) { engine.sequencerButton (button, true); engine.sequencerButton (button, false); block(); };

        // SEQ + STORE + key 1: sequence 1 edited
        engine.sequencerButton (Sequencer::kSeq, true);
        engine.sequencerButton (Sequencer::kStore, true);
        block();
        tap (key::kZero + 1);
        auto status = engine.sequencerStatus();
        check (status.editing && status.number == 1, "SEQ + STORE + key 1 edits sequence 1");

        // three notes, a space, the space repeated to three
        for (const int note : { 60, 64, 67 })
            tap (note);
        click (Sequencer::kSpace);
        engine.sequencerButton (Sequencer::kRepeatEvent, true);
        block();
        tap (key::kZero + 3);
        status = engine.sequencerStatus();
        check (status.size == 5, "three notes, a space and its repeat entered: " + juce::String (status.size) + " events");

        // END EDIT, then STEP-> plays it through
        click (Sequencer::kEndEdit);
        engine.sequencerButton (Sequencer::kStepOn, true);
        engine.sequencerButton (Sequencer::kStepOn, false);
        double energy = 0.0;
        bool numbers = true;
        for (int i = 0; i < 200; ++i)
        {
            block();
            for (const float v : left)
            {
                energy += (double) v * v;
                numbers = numbers && std::isfinite (v);
            }
        }
        status = engine.sequencerStatus();
        check (! status.editing && numbers && energy > 1.0e-3, "STEP-> plays it (energy " + juce::String (energy, 3) + ")");

        // the sequences as the project keeps them
        const auto text = engine.sequencesText();
        Engine other;
        other.setSequencesText (text);
        check (other.sequencesText() == text, "the sequences kept and read back: " + juce::String (text).replace ("\n", " | "));
    }

    // A WAV file's bytes: one channel of `bits` (32 with `floats`: floats), with a chunk of a wavetable maker's before
    // the sound when one is given
    juce::MemoryBlock wavBytes (const std::vector<float>& samples, int bits, bool floats, const char* mark = nullptr,
                                const juce::MemoryBlock& markBody = {})
    {
        juce::MemoryOutputStream out;
        const int bytes = bits / 8, soundSize = (int) samples.size() * bytes;
        const int markSize = mark != nullptr ? 8 + (int) markBody.getSize() + ((int) markBody.getSize() & 1) : 0;
        out.write ("RIFF", 4);
        out.writeInt (4 + 24 + markSize + 8 + soundSize);
        out.write ("WAVE", 4);
        out.write ("fmt ", 4);
        out.writeInt (16);
        out.writeShort ((short) (floats ? 3 : 1));
        out.writeShort (1);
        out.writeInt (44100);
        out.writeInt (44100 * bytes);
        out.writeShort ((short) bytes);
        out.writeShort ((short) bits);
        if (mark != nullptr)
        {
            out.write (mark, 4);
            out.writeInt ((int) markBody.getSize());
            out.write (markBody.getData(), markBody.getSize());
            if ((markBody.getSize() & 1) != 0)
                out.writeByte (0);
        }
        out.write ("data", 4);
        out.writeInt (soundSize);
        for (const float v : samples)
        {
            if (floats)
                out.writeFloat (v);
            else if (bits == 8)
                out.writeByte ((char) (unsigned char) std::lround (v * 127.0f + 128.0f));
            else if (bits == 16)
                out.writeShort ((short) std::lround (v * 32767.0f));
            else if (bits == 24)
            {
                const int i = (int) std::lround (v * 8388607.0f);
                out.writeByte ((char) (i & 0xff));
                out.writeByte ((char) ((i >> 8) & 0xff));
                out.writeByte ((char) ((i >> 16) & 0xff));
            }
            else
                out.writeInt ((int) std::lround ((double) v * 2147483647.0));
        }
        return out.getMemoryBlock();
    }

    // The wavetables: WAV files of the usual makes read, their frames played through the instrument's steps, kept by a
    // preset and by the project
    void wavetableChecks()
    {
        std::cout << "Wavetables" << std::endl;
        // four frames of 2048: the fundamental alone, then harmonics 2, 3 and 4 alone
        constexpr int length = 2048, frames = 4;
        std::vector<float> samples ((size_t) (length * frames));
        for (int f = 0; f < frames; ++f)
            for (int n = 0; n < length; ++n)
                samples[(size_t) (f * length + n)] = 0.8f * (float) std::sin (juce::MathConstants<double>::twoPi * (f + 1) * n / length);
        auto readBytes = [] (const juce::MemoryBlock& bytes, int frameLength = kFrameFromFile)
        {
            return readWavetable (bytes.getData(), bytes.getSize(), "Harmonics", frameLength);
        };

        // every usual coding, no mark in the file: a multiple of 2048 is frames of 2048
        bool codings = true;
        for (const auto& [bits, floats] : std::vector<std::pair<int, bool>> { { 8, false }, { 16, false }, { 24, false }, { 32, false }, { 32, true } })
        {
            const auto read = readBytes (wavBytes (samples, bits, floats));
            codings = codings && read.table != nullptr && read.table->frames() == frames && read.frameLength == length;
        }
        check (codings, "a WAV of 8, 16, 24, 32 bits or floats is read: 4 frames of 2048");

        // the makers' marks: "clm " says 1024, "srge" 512; a length asked for goes before them; the whole file a cycle
        {
            const juce::MemoryBlock clm ("<!>1024 10000000 wavetable (test)", 33);
            juce::MemoryOutputStream surge;
            surge.writeInt (1);
            surge.writeInt (512);
            const auto serum = readBytes (wavBytes (samples, 16, false, "clm ", clm));
            const auto surged = readBytes (wavBytes (samples, 16, false, "srge", surge.getMemoryBlock()));
            const auto asked = readBytes (wavBytes (samples, 16, false, "clm ", clm), 4096);
            const auto whole = readBytes (wavBytes (samples, 16, false), kFrameWholeFile);
            check (serum.frameLength == 1024 && serum.framesInFile == 8 && surged.frameLength == 512 && surged.framesInFile == 16
                   && asked.frameLength == 4096 && asked.framesInFile == 2 && whole.framesInFile == 1 && whole.table != nullptr,
                   "the frame's length: from \"clm \" (" + juce::String (serum.frameLength) + "), from \"srge\" ("
                   + juce::String (surged.frameLength) + "), as asked (" + juce::String (asked.frameLength) + "), the whole file");
        }
        {
            // a single cycle of 600 samples; more frames than a table holds; no WAV at all
            std::vector<float> cycle (600), many (256 * 300);
            for (size_t n = 0; n < cycle.size(); ++n)
                cycle[n] = (float) std::sin (juce::MathConstants<double>::twoPi * (double) n / 600.0);
            for (size_t n = 0; n < many.size(); ++n)
                many[n] = (float) std::sin (juce::MathConstants<double>::twoPi * (double) (n % 256) / 256.0);
            const auto single = readBytes (wavBytes (cycle, 16, false));
            const auto long1 = readBytes (wavBytes (many, 16, false), 256);
            const char junk[] = "this is no wave file at all, only words";
            const auto none = readWavetable (junk, sizeof (junk), "junk");
            check (single.table != nullptr && single.table->frames() == 1 && single.frameLength == 600
                   && long1.table != nullptr && long1.framesInFile == 300 && long1.table->frames() == Wavetable::kMaxFrames
                   && none.table == nullptr && none.error.isNotEmpty(),
                   "a single cycle of 600 samples is one frame; 300 frames give 256; what is no WAV is refused (" + none.error + ")");
        }

        // played: PW at its left is the first frame (the fundamental), at its right the last (the fourth harmonic); at
        // PWM the oscillator sweeps through the frames
        const auto read = readBytes (wavBytes (samples, 16, false));
        Settings s;
        s.osc1Special = kWavetable1;
        s.oscBalance = 0.0f;
        s.frequency = 1.0f;
        s.envAmount = 0.5f;
        s.q = 0.0f;
        int made = 0;
        auto played = [&] (float pw, int wave)
        {
            Engine engine;
            engine.prepare (48000.0);
            engine.setWavetable (0, read.table);
            Settings now = s;
            now.pulseWidth = pw;
            now.osc1Wave = wave;
            engine.setSettings (now);
            std::vector<float> left (48000, 0.0f), right (48000, 0.0f);
            engine.noteOn (48, 1.0f, 0);
            for (int start = 0; start < 48000; start += Engine::kMaxBlock)
                engine.render (left.data() + start, right.data() + start, std::min (Engine::kMaxBlock, 48000 - start));
            made = engine.frameTablesMade();
            return left;
        };
        const double first = frequencyOf (played (0.0f, kSaw), 48000.0);
        const int madeStill = made;
        const double last = frequencyOf (played (1.0f, kSaw), 48000.0);
        const auto swept = played (1.0f, kPwm);
        bool numbers = true;
        double energy = 0.0;
        for (const float v : swept)
        {
            numbers = numbers && std::isfinite (v);
            energy += (double) v * v;
        }
        check (std::abs (first - 130.81) < 1.0 && std::abs (last - 4.0 * 130.81) < 4.0,
               "PW walks through the frames: " + juce::String (first, 1) + " Hz at its left, " + juce::String (last, 1) + " Hz at its right");
        check (madeStill == 1 && made >= frames && numbers && energy > 1.0,
               "a frame's table is made when the oscillator comes to it (" + juce::String (madeStill) + " standing still, "
               + juce::String (made) + " sweeping at PWM)");

        // through the plugin: loaded from a file into oscillator 2, kept by a preset and by the project
        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("OxideTest wavetable.wav");
        const auto bytes = wavBytes (samples, 24, false);
        file.replaceWithData (bytes.getData(), bytes.getSize());
        OxideProcessor processor;
        const bool loaded = processor.loadWavetable (1, file, kFrameFromFile);
        file.deleteFile();
        const auto mine = processor.wavetable (1);
        OxideProcessor other, third;
        other.applySound (processor.panelSound());
        juce::MemoryBlock project;
        processor.getStateInformation (project);
        third.setStateInformation (project.getData(), (int) project.getSize());
        const auto theirs = other.wavetable (1), kept = third.wavetable (1);
        check (loaded && mine != nullptr && theirs != nullptr && kept != nullptr && mine->codes() == theirs->codes()
               && mine->codes() == kept->codes() && theirs->name() == "OxideTest wavetable"
               && juce::roundToInt (other.state().getRawParameterValue ("osc2_special")->load()) == kWavetable2
               && juce::roundToInt (third.state().getRawParameterValue ("osc2_special")->load()) == kWavetable2,
               "a WAV loaded into oscillator 2 plays there; a preset and the project keep the table");
    }

    // The special waveforms and the arpeggiator's modes, worked with the buttons and the keys as on the instrument
    void waveAndArpChecks()
    {
        std::cout << "Special waveforms and the arpeggiator" << std::endl;
        Engine engine;
        engine.prepare (48000.0);
        Settings s;
        s.tempo = 0.8f;
        engine.setSettings (s);
        std::vector<float> left ((size_t) Engine::kMaxBlock), right ((size_t) Engine::kMaxBlock);
        auto block = [&] { engine.render (left.data(), right.data(), Engine::kMaxBlock); };
        auto tap = [&] (int note) { engine.noteOn (note, 1.0f, 0); block(); engine.noteOff (note, 0); block(); };
        std::array<Voice::Request, Voice::kMaxRequests> requests {};
        auto requested = [&] (int kind) -> int
        {
            const int count = engine.takeRequests (requests);
            int value = -1;
            for (int r = 0; r < count; ++r)
                if (requests[(size_t) r].kind == kind)
                    value = requests[(size_t) r].value;
            return value;
        };

        // OSC 1 + key -3: FULL ORGAN for oscillator 1
        engine.sequencerButton (Sequencer::kOsc1, true);
        block();
        tap (key::kZero - 3);
        check (requested (Voice::kRequestOsc1Special) == kFullOrgan, "OSC 1 + key -3 chooses FULL ORGAN");

        // SEMITONE's buttons: TUNE / TRANSPOSE + key 5 tunes both oscillators five semitones up, INTERVAL + key -7
        // oscillator 2 seven down; a key outside -7 ... 7 does nothing; let go without a key, back to 0
        engine.sequencerButton (Sequencer::kTune, true);
        block();
        tap (key::kZero + 5);
        const int transposed = requested (Voice::kRequestTranspose);
        engine.sequencerButton (Sequencer::kInterval, true);
        block();
        tap (key::kZero - 7);
        const int interval = requested (Voice::kRequestInterval);
        engine.sequencerButton (Sequencer::kTune, true);
        block();
        tap (key::kZero + 9);
        const int outside = requested (Voice::kRequestTranspose);
        engine.sequencerButton (Sequencer::kTune, true);
        block();
        engine.sequencerButton (Sequencer::kTune, false);
        block();
        const int back = requested (Voice::kRequestTranspose);
        check (transposed == 12 && interval == 0 && outside == -1 && back == 7,
               "TUNE / TRANSPOSE + key 5, INTERVAL + key -7, a key outside the range, let go without a key");

        // INS (OSC 1) + key 3 twice, then OSC 1 + STORE + key -8: the edit waveform into programmable place 1
        engine.sequencerButton (Sequencer::kOsc1, true);
        block();
        tap (key::kZero + 3);
        tap (key::kZero + 3);
        engine.sequencerButton (Sequencer::kOsc1, false);
        engine.sequencerButton (Sequencer::kOsc1, true);
        engine.sequencerButton (Sequencer::kStore, true);
        block();
        tap (key::kZero - 8);
        const std::string waves = engine.wavesText();
        check (waves.find ("edit 1:1 3:2") != std::string::npos && waves.find ("wave 1 1:1 3:2") != std::string::npos,
               "INS + key 3 twice, stored into -8: " + juce::String (waves).replace ("\n", " | "));

        // the edit waveform on oscillator 1: built while it plays, then heard
        s.osc1Special = kEditWave;
        s.oscBalance = 0.0f;
        engine.setSettings (s);
        engine.noteOn (48, 1.0f, 0);
        bool sawBuilding = false, numbers = true;
        double energy = 0.0;
        for (int i = 0; i < 400; ++i)
        {
            block();
            sawBuilding = sawBuilding || engine.buildingWave();
            for (const float v : left)
            {
                numbers = numbers && std::isfinite (v);
                if (i > 200)
                    energy += (double) v * v;
            }
        }
        engine.noteOff (48, 0);
        check (sawBuilding && ! engine.buildingWave() && numbers && energy > 1.0e-3,
               "the edit waveform is built and plays (energy " + juce::String (energy, 3) + ")");
        s.osc1Special = kSwitchWave;

        // the arpeggiator: INSERT let go sets MEMORY, STEP-> with a key held sets UP and leaves the sequencer alone
        s.function = kArp;
        engine.setSettings (s);
        block();
        engine.sequencerButton (Sequencer::kInsert, true);
        engine.sequencerButton (Sequencer::kInsert, false);
        block();
        check (requested (Voice::kRequestArpMemory) == 1, "INSERT sets the arpeggiator's MEMORY mode");
        engine.noteOn (60, 1.0f, 0);
        block();
        engine.sequencerButton (Sequencer::kStepOn, true);
        block();
        engine.sequencerButton (Sequencer::kStepOn, false);
        block();
        engine.noteOff (60, 0);
        block();
        check (requested (Voice::kRequestArpDirection) == kArpUp && ! engine.sequencerStatus().running,
               "STEP-> with a key held sets UP; the sequencer does not start");

        // MEMORY: three keys played and let go, the arpeggio steps on through them
        s.arpMemory = true;
        s.function = kArpHold;
        s.tempo = 0.5f;                                 // about 2.6 beats a second
        engine.setSettings (s);
        for (const int note : { 60, 64, 67 })
            engine.noteOn (note, 1.0f, 0);
        block();
        for (const int note : { 60, 64, 67 })
            engine.noteOff (note, 0);
        std::vector<float> heard;
        for (int i = 0; i < 400; ++i)
        {
            block();
            heard.insert (heard.end(), left.begin(), left.end());
        }
        // the pitch at the start and somewhat later, from the zero crossings of short pieces
        auto pitchAt = [&] (size_t from)
        {
            std::vector<float> piece (heard.begin() + (long) from, heard.begin() + (long) from + 4800);
            return frequencyOf (piece, 48000.0);
        };
        double lowest = 1.0e9, highest = 0.0;
        for (size_t at = 4800; at + 4800 < heard.size(); at += 1600)
        {
            const double f = pitchAt (at);
            if (f > 50.0)
            {
                lowest = std::min (lowest, f);
                highest = std::max (highest, f);
            }
        }
        check (highest > lowest * 1.15, "MEMORY: the arpeggio runs on with the keys let go (" + juce::String (lowest, 0)
                                        + " ... " + juce::String (highest, 0) + " Hz)");
    }

    void windowChecks (const juce::File& folder)
    {
        std::cout << "Plugin and window" << std::endl;
        OxideProcessor processor;
        processor.setPlayConfigDetails (0, 2, 48000.0, 256);
        processor.prepareToPlay (48000.0, 256);
        {
            // a note through the plugin: it sounds, and every sample is a number
            juce::AudioBuffer<float> buffer (2, 256);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            double sum = 0.0;
            bool numbers = true;
            int samples = 0;
            for (int block = 0; block < 60; ++block)
            {
                buffer.clear();
                processor.processBlock (buffer, midi);
                midi.clear();
                for (int i = 0; i < 256; ++i)
                {
                    const float v = buffer.getSample (0, i);
                    numbers = numbers && std::isfinite (v);
                    sum += (double) v * v;
                    ++samples;
                }
            }
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
            processor.processBlock (buffer, midi);
            const double level = std::sqrt (sum / samples);
            check (numbers && level > 1.0e-3 && level < 1.0, "a note sounds through the plugin (rms " + juce::String (level, 4) + ")");
        }

        // the memory (Code\Libraries\PresetMenu): the factory banks the plugin carries are there
        auto& memory = processor.memory();
        check (memory.numBanks() >= 10 && memory.size() >= 512,
               "the memory: " + juce::String (memory.numBanks()) + " banks, " + juce::String (memory.size()) + " presets");
        {
            // a project saved before the output level was raised sounds as it was saved: the plugin reads its own
            // project with the level's mark taken out, as 0.1.0 wrote it, and turns VOLUME down by as much
            const float before = 0.8f, now = volumeFromBefore (before);
            const double was = knobs::volumeDb (before) - 20.0 * std::log10 (line::kOutputVoltsBefore);
            const double is = knobs::volumeDb (now) - 20.0 * std::log10 (line::kOutputVoltsAtFullScale);
            OxideProcessor writer;
            setParam (writer.state(), kVolume, before);
            juce::MemoryBlock saved, unmarked;
            writer.getStateInformation (saved);
            auto xml = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
            const bool marked = xml != nullptr && xml->hasAttribute ("outputVolts");
            if (xml != nullptr)
            {
                xml->removeAttribute ("outputVolts");
                juce::AudioProcessor::copyXmlToBinary (*xml, unmarked);
            }
            OxideProcessor older, same;
            older.setStateInformation (unmarked.getData(), (int) unmarked.getSize());
            same.setStateInformation (saved.getData(), (int) saved.getSize());
            const float read = older.state().getRawParameterValue (paramId (kVolume))->load();
            const float kept = same.state().getRawParameterValue (paramId (kVolume))->load();
            check (std::abs (was - is) < 1.0e-6 && marked && std::abs (read - now) < 1.0e-4f && std::abs (kept - before) < 1.0e-4f,
                   "an older project's VOLUME " + juce::String (before, 2) + " is read as " + juce::String (read, 3)
                       + " (as loud as it was), the plugin's own as " + juce::String (kept, 2));
        }

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
        auto save = [&] (const juce::Image& snapshot, const juce::String& name)
        {
            if (folder == juce::File())
                return;
            folder.createDirectory();
            const auto file = folder.getChildFile (juce::File::createLegalFileName (name) + ".png");
            file.deleteFile();
            juce::FileOutputStream stream (file);
            if (stream.openedOk())
                juce::PNGImageFormat().writeImageToStream (snapshot, stream);
        };
        auto* window = dynamic_cast<ui::OxideEditor*> (editor.get());
        check (window != nullptr, "the window is Oxide's");
        if (window == nullptr)
            return;
        // the built-in look at three sizes, whatever skin the player has chosen (the choice itself is left as it is)
        window->chooseSkin ({});
        for (const float scale : { 0.6f, 0.8f, 1.2f })
        {
            editor->setSize (juce::roundToInt ((float) ui::kWidth * scale), juce::roundToInt ((float) (ui::kHeight + ui::kTabStrip) * scale));
            const auto snapshot = editor->createComponentSnapshot (editor->getLocalBounds());
            check (snapshot.isValid(), "the window at " + juce::String (editor->getWidth()) + " x " + juce::String (editor->getHeight()));
            save (snapshot, "window_" + juce::String (editor->getWidth()));
        }

        // the ARP and PRESETS tabs (Code\Libraries\Arpeggiator, Code\Libraries\PresetMenu)
        editor->setSize (ui::kWidth, ui::kHeight + ui::kTabStrip);
        window->showTab (1);
        window->arpPage().generate();
        check (! processor.arp().getNotes().empty(), "the ARP tab writes a melody: " + juce::String ((int) processor.arp().getNotes().size()) + " notes");
        save (editor->createComponentSnapshot (editor->getLocalBounds()), "tab_arp");
        window->showTab (2);
        const int place = memory.indexOf (0, 5);
        window->presetPage().showBank (0);
        window->presetPage().choosePlace (place);
        check (processor.presetIndex == place && processor.soundName == memory.get (place).name,
               "the PRESETS tab loads a preset: " + processor.soundName);
        save (editor->createComponentSnapshot (editor->getLocalBounds()), "tab_presets");
        window->showTab (0);

        {
            // a preset carries what makes the sound and the melodies: handed on, it plays the same
            auto& engine = processor.engineForTests();
            engine.setSequencesText ("selected 2\n2 N60 N62 T R N67\n15 C2 V3 C2\n");
            engine.setWavesText ("edit 1:1 2:1 5:4\n");
            engine.setArpMemoryText ("60 64 67");
            processor.arp().setEnabled (true);
            setParam (processor.state(), kTempo, 0.7f);
            const auto preset = processor.panelSound();
            OxideProcessor other;
            other.applySound (preset);
            auto& otherEngine = other.engineForTests();
            const bool same = otherEngine.sequencesText() == engine.sequencesText() && otherEngine.wavesText() == engine.wavesText()
                           && otherEngine.arpMemoryText() == "60 64 67" && other.arp().isEnabled()
                           && std::abs (other.state().getRawParameterValue ("tempo")->load() - 0.7f) < 1.0e-4f;
            check (same, "a preset carries the sequences, the waves, the arpeggiator's notes, the ARP tab switched on, TEMPO");
            processor.arp().setEnabled (false);
        }

        // every skin in Documents\Oxide\Skins: read and drawn (the folders are only read)
        for (const auto& name : ui::Skin::available())
        {
            window->chooseSkin (name);
            const auto snapshot = editor->createComponentSnapshot (editor->getLocalBounds());
            check (snapshot.isValid(), "the skin " + name + " is read and drawn");
            save (snapshot, "skin_" + name);
        }
        window->chooseSkin ({});
    }

    int skinTemplate (const juce::File& folder)
    {
        if (folder.exists())
        {
            std::cout << "not written: " << folder.getFullPathName() << " is there already" << std::endl;
            return 1;
        }
        const bool ok = ui::exportSkin (folder);
        std::cout << (ok ? "written " : "FAILED ") << folder.getFullPathName() << std::endl;
        return ok ? 0 : 1;
    }

    int profile()
    {
        const double rate = 48000.0;
        const int blocks = (int) (rate * 10.0 / Engine::kMaxBlock);
        auto run = [&] (const char* name, Settings s, bool key, std::shared_ptr<const Wavetable> table = nullptr)
        {
            Engine engine;
            engine.prepare (rate);
            engine.setSettings (s);
            engine.setWavetable (0, table);
            engine.setWavetable (1, table);
            std::vector<float> left ((size_t) Engine::kMaxBlock), right ((size_t) Engine::kMaxBlock);
            if (key)
                engine.noteOn (48, 1.0f, 0);
            const auto start = juce::Time::getHighResolutionTicks();
            for (int i = 0; i < blocks; ++i)
                engine.render (left.data(), right.data(), Engine::kMaxBlock);
            const double seconds = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - start);
            std::cout << "  " << name << ": " << juce::String (seconds / 10.0 * 100.0, 2) << " % of one core" << std::endl;
        };
        Settings plain;
        Settings heavy;
        heavy.q = 0.95f;
        heavy.drive = 1.0f;
        heavy.osc1Wave = kPwm;
        heavy.osc2Wave = kPw;
        heavy.noiseBalance = 0.5f;
        heavy.separation = 0.5f;
        heavy.lfoFilter = 0.8f;
        run ("a held note", plain, true);
        run ("a held note: PWM, PW, noise, resonance, drive, the LFO on the filter", heavy, true);
        run ("silence", plain, false);

        // the wavetables at their heaviest: a table of 256 frames, both oscillators sweeping all of it; and standing
        constexpr int length = 2048, frames = Wavetable::kMaxFrames;
        std::vector<float> samples ((size_t) (length * frames));
        for (int f = 0; f < frames; ++f)
            for (int n = 0; n < length; ++n)
                samples[(size_t) (f * length + n)] = (float) (std::sin (juce::MathConstants<double>::twoPi * n / length)
                                                              + 0.5 * std::sin (juce::MathConstants<double>::twoPi * (1 + f % 31) * n / length));
        const auto table = Wavetable::fromSamples (samples.data(), length, frames, "profile");
        Settings tables;
        tables.osc1Special = kWavetable1;
        tables.osc2Special = kWavetable2;
        tables.pulseWidth = 1.0f;
        run ("a held note: both oscillators on a frame of a wavetable", tables, true, table);
        tables.osc1Wave = tables.osc2Wave = kPwm;
        run ("a held note: both oscillators sweeping a wavetable of 256 frames", tables, true, table);
        const auto start = juce::Time::getHighResolutionTicks();
        const auto again = Wavetable::fromSamples (samples.data(), length, frames, "profile");
        std::cout << "  a wavetable of 256 frames of 2048 made from its samples: "
                  << juce::roundToInt (juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - start) * 1000.0)
                  << " ms" << std::endl;
        return again != nullptr ? 0 : 1;
    }

    int render (const juce::File& file)
    {
        const double rate = 48000.0;
        Engine engine;
        engine.prepare (rate);
        engine.setSettings (Settings());
        const int notes[] = { 36, 43, 48, 51, 55, 60, 63, 67 };
        const int step = (int) (rate * 0.4);
        juce::AudioBuffer<float> out (2, step * 8 + (int) rate);
        out.clear();
        for (int i = 0; i < out.getNumSamples(); i += Engine::kMaxBlock)
        {
            const int count = std::min (Engine::kMaxBlock, out.getNumSamples() - i);
            const int which = i / step;
            if (i % step < Engine::kMaxBlock && which < 8)
                engine.noteOn (notes[which], 1.0f, 0);
            if ((i + step / 3) % step < Engine::kMaxBlock && which < 8)
                engine.noteOff (notes[which], 0);
            engine.render (out.getWritePointer (0) + i, out.getWritePointer (1) + i, count);
        }
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (new juce::FileOutputStream (file), rate, 2, 24, {}, 0));
        return writer != nullptr && writer->writeFromAudioSampleBuffer (out, 0, out.getNumSamples()) ? 0 : 1;
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::StringArray args (argv + 1, argc - 1);
    if (args[0] == "--skin-template" && args.size() > 1)
        return skinTemplate (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if (args[0] == "--profile")
        return profile();
    if (args[0] == "--render" && args.size() > 1)
        return render (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
    if (args[0] == "--loudness" && args.size() > 2)
        return loudness::measurePlan (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]),
                                      juce::File::getCurrentWorkingDirectory().getChildFile (args[2]));
    if (args[0] == "--window" && args.size() > 1)
    {
        sequencerChecks();
        waveAndArpChecks();
        wavetableChecks();
        windowChecks (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
        std::cout << (failures == 0 ? "all checks passed" : juce::String (failures) + " checks failed") << std::endl;
        return failures == 0 ? 0 : 1;
    }

    soundChecks();
    sequencerChecks();
    waveAndArpChecks();
    wavetableChecks();
    windowChecks (args.isEmpty() ? juce::File() : juce::File::getCurrentWorkingDirectory().getChildFile (args[0]));
    std::cout << (failures == 0 ? "all checks passed" : juce::String (failures) + " checks failed") << std::endl;
    return failures == 0 ? 0 : 1;
}
