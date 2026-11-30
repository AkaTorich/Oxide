#include "voice.h"

#include "knobs.h"

#include <algorithm>
#include <cmath>

namespace oxide
{
    namespace
    {
        constexpr double kPi = 3.14159265358979323846;
        // The waves keep their harmonics under this share of the voice's rate
        constexpr double kBand = 0.42;
        // The summing amps' gains for their inputs: each oscillator through 68K into the first, the first's output
        // through 33K into the second, 33K in their feedback
        constexpr double kInGain1 = parts::kSumFeedback / parts::kSumOscillator;
        constexpr double kInGain2 = parts::kSumFeedback / parts::kSumLink;
        // The input nodes C1 and C7 see: the oscillators' 68K, R2 (10K); R31 (33K), R32 (100K)
        constexpr double kInNode1 = 1.0 / (2.0 / parts::kSumOscillator + 1.0 / parts::kInputShunt1);
        constexpr double kInNode2 = 1.0 / (1.0 / parts::kSumLink + 1.0 / parts::kInputShunt2);

        double triangle (double phase)              { return phase < 0.5 ? 4.0 * phase - 1.0 : 3.0 - 4.0 * phase; }

        // A pulse's low part in whole steps of the cycle (one at least, one short of the cycle at most)
        int lowSteps (double width, int points)
        {
            return std::clamp ((int) std::lround (width * (double) points), 1, points - 1);
        }
    }

    Voice::Voice()
    {
        // the tables, made now and not when the first note plays
        Waveforms::get();
        BandNode::get();
        prepare (rate_);
        setSettings (s_);
    }

    void Voice::prepare (double sampleRate)
    {
        rate_ = sampleRate;
        vca_.prepare (rate_);
        inCap1_.set (kInNode1, parts::kInputCap, rate_);
        inCap2_.set (kInNode2, parts::kInputCap, rate_);
        inCap1_.reset();
        inCap2_.reset();
        section1_.reset();
        section2_.reset();
        volume_.reset();
        filter_.reset();
        gateLeft1_ = gateLeft2_ = beatLeft_ = 0;
        tick_ = 0;
    }

    bool Voice::clocked1() const
    {
        return s_.triggering == kRepeat1 || s_.triggering == kRepeatBoth || s_.triggering == kExternal;
    }

    bool Voice::clocked2() const
    {
        return s_.triggering == kRepeat2 || s_.triggering == kRepeatBoth || s_.triggering == kExternal;
    }

    void Voice::setSettings (const Settings& s)
    {
        s_ = s;
        volume_.set (s.attack[0], s.decay[0], s.sustain[0], s.release[0], rate_);
        filter_.set (s.attack[1], s.decay[1], s.sustain[1], s.release[1], rate_);
        glide1_.setTime (s.glideTime, rate_);
        glide2_.setTime (s.glideTime, rate_);
        applyKeys (keys_.setMode (s.function, s.arpDirection, s.arpMemory), false);
        if (! keys_.held() && seqGateLeft_ == 0)
            gatesOff();

        // the oscillators: OFF; OSC1 takes oscillator 1's wave - its special waveform too, unless oscillator 2 has one
        // of its own; the steps of their registers
        wave1_ = s.osc1Wave;
        wave2_ = s.osc2Wave == kWaveOff ? s.osc1Wave : s.osc2Wave;
        special1_ = s.osc1Special;
        special2_ = s.osc2Special != kSwitchWave ? s.osc2Special : (s.osc2Wave == kWaveOff ? s.osc1Special : kSwitchWave);
        points1_ = cal::kPoints[std::clamp (s.octave, 0, 4)];
        points2_ = cal::kPoints[std::clamp (s.octave + s.osc2Octave - 2, 0, 4)];
        width_ = knobs::pulseWidth (s.pulseWidth);
        place_ = std::clamp ((double) s.pulseWidth, 0.0, 1.0);
        registerSemis_ = 12.0 * (s.octave - 2);
        tuneSemis_ = s.transpose + knobs::fineSemitones (s.fineTune);
        osc2Semis_ = 12.0 * (s.osc2Octave - 2) + s.interval + knobs::detuneSemitones (s.detune);
        bendSemis_ = s.bendAmount * cal::kBendSemitones;

        // the mix: OSC BALANCE and NOISE BALANCE keep both at full level in the middle; FILTER DRIVE sets the whole
        const double drive = knobs::driveOff (s.drive) ? 0.0 : std::pow (10.0, knobs::driveDb (s.drive) / 20.0);
        const double oscillators = std::min (1.0, 2.0 * (1.0 - s.noiseBalance));
        level1_ = cal::kOscillatorVolts * drive * oscillators * std::min (1.0, 2.0 * (1.0 - s.oscBalance));
        level2_ = cal::kOscillatorVolts * drive * oscillators * std::min (1.0, 2.0 * s.oscBalance);
        levelNoise_ = cal::kNoiseVolts * drive * std::min (1.0, 2.0 * s.noiseBalance);

        // the filter: TYPE, the CVs' knobs
        tracks_ = s.filterType < kLowPassNoTrack;
        const int type = s.filterType % 3;
        highPass1_ = type != kLowPass;                  // HP and BP take the first section's high-pass
        highPass2_ = type == kHighPass;                 // BP the second's low-pass
        frequency_ = s.frequency * cal::kCutoffOctaves;
        envOctaves_ = knobs::bothWays (s.envAmount, cal::kAmountOctaves);
        separation_ = s.separation * cal::kSeparationOctaves;
        resonance_ = knobs::resonanceAmps (s.q);

        // the LFO, INTRO, the wheels' amounts
        lfoIncrement_ = Lfo::rateHertz (s.lfoRate) / rate_;
        introDelay_ = knobs::introSeconds (s.intro);
        lfoPitch_ = knobs::bothWays (s.lfoPitch, cal::kPitchModSemitones);
        modPitch_ = knobs::bothWays (s.modPitch, cal::kPitchModSemitones);
        lfoFilter_ = knobs::bothWays (s.lfoFilter, cal::kAmountOctaves);
        modFilter_ = knobs::bothWays (s.modFilter, cal::kAmountOctaves);

        // VOLUME into the VCA's CV; the repeats' gate; the tempo clock (none of its own on EXT)
        volumeDb_ = knobs::volumeOff (s.volume) ? cal::kVcaOffDb : knobs::volumeDb (s.volume);
        gateSamples_ = knobs::gateSeconds (s.gateTime) * rate_;
        const bool external = s.triggering == kExternal || knobs::tempoExternal (s.tempo);
        clockIncrement_ = external ? 0.0 : knobs::tempoHertz (s.tempo) / rate_;
    }

    // ---- the keys ----

    void Voice::applyKeys (const Keys::Effect& effect, bool pressed)
    {
        if (effect.moved)
        {
            glide1_.start (keys_.key1(), s_.glideType, s_.glideTime, effect.legato, rate_);
            glide2_.start (keys_.key2(), s_.glideType, s_.glideTime, effect.legato, rate_);
        }
        // the envelopes the keyboard triggers: SGL only a key played with none down, MULT (and the envelope that does
        // not repeat) every key that takes effect; INTRO starts again with them
        const bool triggers = s_.triggering == kSingle ? pressed && effect.alone : effect.took;
        if (triggers)
        {
            if (! clocked1())
                volume_.trigger();
            if (! clocked2())
                filter_.trigger();
            introTime_ = 0.0;
        }
        // the tempo clock starts with the first key: the repeats and the arpeggio begin at once
        if (pressed && effect.alone && clockIncrement_ > 0.0)
        {
            clockPhase_ = 0.0;
            pulse();
        }
    }

    void Voice::gatesOff()
    {
        if (! clocked1())
            volume_.gateOff();
        if (! clocked2())
            filter_.gateOff();
    }

    void Voice::press (int key)
    {
        // a key the sequencer takes for a command does not sound
        if (sequencerUsable_ && sequencer_.key (key, true))
            return;
        applyKeys (keys_.press (key), true);
    }

    void Voice::release (int key)
    {
        if (sequencerUsable_ && sequencer_.key (key, false))
            return;
        applyKeys (keys_.release (key), false);
        if (! keys_.held() && seqGateLeft_ == 0)
            gatesOff();
    }

    void Voice::pedal (bool down)
    {
        applyKeys (keys_.pedal (down), false);
        if (! keys_.held() && seqGateLeft_ == 0)
            gatesOff();
    }

    void Voice::allOff()
    {
        keys_.clear();
        sequencer_.keysUp();
        volume_.gateOff();
        filter_.gateOff();
        gateLeft1_ = gateLeft2_ = seqGateLeft_ = 0;
    }

    // ---- the sequencer ----

    void Voice::sequencerButton (int button, bool down)
    {
        if (down)
            sequencer_.press (button);
        else
            sequencer_.release (button);
    }

    void Voice::seqNote (int key, bool trigger)
    {
        // the sequence's key on both oscillators; a legato note glides as a key played legato does
        glide1_.start (key, s_.glideType, s_.glideTime, ! trigger, rate_);
        glide2_.start (key, s_.glideType, s_.glideTime, ! trigger, rate_);
        if (trigger)
        {
            if (! clocked1())
                volume_.trigger();
            if (! clocked2())
                filter_.trigger();
            introTime_ = 0.0;
        }
        seqGateLeft_ = -1;
    }

    void Voice::seqGate (bool hold)
    {
        seqGateLeft_ = hold ? -1 : std::max (1, (int) gateSamples_);
    }

    void Voice::seqRelease()
    {
        seqGateLeft_ = 0;
        if (! keys_.held())
            gatesOff();
    }

    void Voice::seqNoise()
    {
        noiseLeft_ = (int) (cal::kNoiseBurstSeconds * rate_);
    }

    void Voice::seqFlash()
    {
        beatLeft_ = std::max (beatLeft_, (int) (0.08 * rate_));
    }

    void Voice::seqStartClock()
    {
        // the internal tempo clock starts again with its beat at once; the external one beats when it beats
        if (clockIncrement_ > 0.0)
        {
            clockPhase_ = 0.0;
            pulse();
        }
    }

    // ---- the waveform buttons, the arpeggiator's modes ----

    void Voice::request (int kind, int value)
    {
        // a newer request of the same kind replaces the older one
        for (int r = 0; r < requestCount_; ++r)
            if (requests_[(size_t) r].kind == kind)
            {
                requests_[(size_t) r].value = value;
                return;
            }
        if (requestCount_ < kMaxRequests)
            requests_[(size_t) requestCount_++] = { kind, value };
    }

    int Voice::takeRequests (std::array<Request, kMaxRequests>& out)
    {
        const int count = requestCount_;
        for (int r = 0; r < count; ++r)
            out[(size_t) r] = requests_[(size_t) r];
        requestCount_ = 0;
        return count;
    }

    void Voice::seqWave (int oscillators, int special)
    {
        // the special waveform takes over from the WAVEFORM switch (the window lets go of it when the switch is
        // turned again)
        if ((oscillators & 1) != 0)
            request (kRequestOsc1Special, special);
        if ((oscillators & 2) != 0)
            request (kRequestOsc2Special, special);
    }

    void Voice::workWaves()
    {
        if (! sequencerUsable_)
            return;
        // a wave an oscillator chose is built at once, whether a note plays or not
        for (const int special : { special1_, special2_ })
            if (special >= kProgrammable1 && special <= kEditWave)
                waves_.prepare (special - kProgrammable1);
        waves_.work();
    }

    void Voice::seqHarmonic (int harmonic, bool insert)
    {
        if (insert)
            waves_.insert (harmonic);
        else
            waves_.erase (harmonic);
    }

    void Voice::seqArp (int button)
    {
        // "they will only affect the mode if the arpeggiator is actually operating"
        if (s_.function % 3 != kArp)
            return;
        switch (button)
        {
            case Sequencer::kStepBack:  request (kRequestArpDirection, kArpDown); break;
            case Sequencer::kStepOn:    request (kRequestArpDirection, kArpUp); break;
            case Sequencer::kEndEdit:   request (kRequestArpDirection, kArpUpDown); break;
            case Sequencer::kInsert:    request (kRequestArpMemory, 1); break;
            case Sequencer::kDelete:    request (kRequestArpMemory, 0); break;
            default:                    break;
        }
    }

    // ---- the clock ----

    void Voice::externalPulse (long long index)
    {
        if (s_.triggering == kExternal)
        {
            // TEMPO divides the external pulses
            if (index % knobs::externalDivide (s_.tempo) == 0)
                pulse();
        }
        else if (knobs::tempoExternal (s_.tempo))
            pulse();
    }

    void Voice::pulse()
    {
        // the BEAT lamp: "it stays on during automatic GATE TIME"
        beatLeft_ = std::max ((int) gateSamples_, (int) (0.05 * rate_));
        // the sequencer's beat
        if (sequencerUsable_)
            sequencer_.beat();
        // the arpeggio's next key: of the keys held, or of its memory, held or not
        const Keys::Effect stepped = keys_.step();
        if (stepped.moved)
        {
            glide1_.start (keys_.key1(), s_.glideType, s_.glideTime, true, rate_);
            glide2_.start (keys_.key2(), s_.glideType, s_.glideTime, true, rate_);
        }
        // the repeats, each with its gate, while the gate is on
        if (! keys_.held())
            return;
        if (clocked1())
        {
            volume_.trigger();
            gateLeft1_ = (int) gateSamples_;
        }
        if (clocked2())
        {
            filter_.trigger();
            gateLeft2_ = (int) gateSamples_;
        }
    }

    // ---- what the processor computes every fourth sample ----

    double Voice::coefficient (double octaves) const
    {
        const double hertz = std::clamp (cal::kCutoffLowest * circuit::exp2 (octaves), 2.0, cal::kCutoffTop * rate_);
        return circuit::tan (kPi * hertz / rate_);
    }

    void Voice::setWave (Oscillator& oscillator, int which, int wave, int special, int points, double increment, double pwmPhase)
    {
        const auto& waves = Waveforms::get();
        const int level = Waveforms::levelFor (increment, kBand);
        // a PRE-SET special waveform; a PROGRAMMABLE one or the edit waveform, once its tables are made (till then
        // the oscillator plays what it played before it, or its switch's wave)
        if (special >= kFullOrgan && special <= kRandomWave)
        {
            waves_.leave (which);
            oscillator.plain (waves.table ((Waveforms::Shape) (Waveforms::kOrgan + special - kFullOrgan), points, level));
            return;
        }
        // a loaded wavetable: the two frames the place stands between, each the staircase of its own 8-bit steps.
        // PW is the place; at PWM the oscillator's slow LFO sweeps from the first frame as far as PW says, and back.
        // With no table loaded the switch's wave plays.
        if (special == kWavetable1 || special == kWavetable2)
            if (const Wavetable* table = wavetables_[(size_t) (special - kWavetable1)].get())
            {
                waves_.leave (which);
                const double sweep = wave == kPwm ? 0.5 * (1.0 + triangle (pwmPhase)) : 1.0;
                const double place = place_ * sweep * (double) (table->frames() - 1);
                const int first = std::clamp ((int) place, 0, table->frames() - 1);
                const int second = std::min (first + 1, table->frames() - 1);
                const int size = staircase::sizeOf (points);
                const double mix = place - (double) first;
                auto& kept = frameTables_[(size_t) which];
                const float* a = kept.get (*table, first, size, level, frameScratch_);
                const float* b = mix > 0.0 && second != first ? kept.get (*table, second, size, level, frameScratch_) : a;
                oscillator.between (a, b, mix);
                return;
            }
        if (special >= kProgrammable1 && special <= kEditWave)
        {
            const float* tables = sequencerUsable_ ? waves_.want (which, special - kProgrammable1) : waves_.current (which);
            if (tables != nullptr)
            {
                oscillator.plain (tables + staircase::offsetOf (staircase::sizeOf (points), level));
                return;
            }
        }
        else
            waves_.leave (which);
        switch (wave)
        {
            case kTri:      oscillator.plain (waves.table (Waveforms::kTriangle, points, level)); break;
            case kSaw:      oscillator.plain (waves.table (Waveforms::kSawtooth, points, level)); break;
            case kSquare:   oscillator.plain (waves.table (Waveforms::kSquare, points, level)); break;
            case kPw:       oscillator.pulse (waves.table (Waveforms::kRamp, points, level), lowSteps (width_, points), points); break;
            case kPwm:
            {
                // PWM swings the width above and below 50 %, as far as PW would set it
                const double width = 0.5 + (0.5 - width_) * triangle (pwmPhase);
                oscillator.pulse (waves.table (Waveforms::kRamp, points, level), lowSteps (width, points), points);
                break;
            }
            default:        oscillator.silent(); break;
        }
    }

    void Voice::control()
    {
        constexpr int samples = 4;
        glide1_.advance (samples);
        glide2_.advance (samples);
        const double key1 = glide1_.value(), key2 = glide2_.value();

        // the LFO through INTRO and through the MOD wheel
        const double keyboard = (key1 - key::kMiddle) / (0.5 * key::kKeyboardSpan);
        const double lfo = lfo_.next (s_.lfoWave, samples * lfoIncrement_, filter_.value(), keyboard);
        introTime_ += samples / rate_;
        const double intro = introDelay_ < 1.0e-4 ? 1.0 : std::clamp ((introTime_ - introDelay_) / introDelay_, 0.0, 1.0);
        const double pitchMod = lfo * (lfoPitch_ * intro + modPitch_ * wheel_);
        const double filterMod = lfo * (lfoFilter_ * intro + modFilter_ * wheel_);

        // the oscillators' pitches
        const double played = registerSemis_ + tuneSemis_ + bend_ * bendSemis_;
        const double note1 = key1 + played + pitchMod;
        const double note2 = key2 + played + pitchMod + osc2Semis_;
        increment1_ = 440.0 * circuit::exp2 ((note1 - 69.0) / 12.0) / rate_;
        increment2_ = 440.0 * circuit::exp2 ((note2 - 69.0) / 12.0) / rate_;
        pwmPhase1_ += samples * cal::kPwmRate * circuit::exp2 ((note1 - key::kMiddle) / 24.0) / rate_;
        pwmPhase2_ += samples * cal::kPwmRate * cal::kPwmRatio * circuit::exp2 ((note2 - key::kMiddle) / 24.0) / rate_;
        pwmPhase1_ -= std::floor (pwmPhase1_);
        pwmPhase2_ -= std::floor (pwmPhase2_);
        setWave (osc1_, 0, wave1_, special1_, points1_, increment1_, pwmPhase1_);
        setWave (osc2_, 1, wave2_, special2_, points2_, increment2_, pwmPhase2_);

        // the cutoff CVs: FREQUENCY, oscillator 1's pitch (unless NO TRACK), the filter envelope, the LFO; the second
        // section SEPARATION above the first
        const double track = tracks_ ? (key1 + played - key::kMiddle) / 12.0 : 0.0;
        const double octaves = frequency_ + track + envOctaves_ * filter_.value() + filterMod;
        g1_ = coefficient (octaves);
        g2_ = coefficient (octaves + separation_);
    }

    // ---- the sound ----

    void Voice::process (float* out, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            if (clockIncrement_ > 0.0)
            {
                clockPhase_ += clockIncrement_;
                if (clockPhase_ >= 1.0)
                {
                    clockPhase_ -= 1.0;
                    pulse();
                }
            }
            if (gateLeft1_ > 0 && --gateLeft1_ == 0)
                volume_.gateOff();
            if (gateLeft2_ > 0 && --gateLeft2_ == 0)
                filter_.gateOff();
            // the sequence's note: its simulated key comes up after GATE TIME (unless a hand holds a key)
            if (seqGateLeft_ > 0 && --seqGateLeft_ == 0 && ! keys_.held())
                gatesOff();
            if (beatLeft_ > 0)
                --beatLeft_;
            if (--tick_ < 0)
            {
                control();
                tick_ = 3;
            }
            filter_.next();
            volume_.next();

            // the mix into the first section: the oscillators and the noise behind C1
            const double mix = level1_ * osc1_.next (increment1_) + level2_ * osc2_.next (increment2_)
                             + levelNoise_ * noise_.normal();
            section1_.process (-kInGain1 * inCap1_ (mix), g1_, resonance_);
            const double between = highPass1_ ? section1_.highPass() : section1_.lowPass();
            section2_.process (-kInGain2 * inCap2_ (between), g2_, resonance_);
            const double filtered = highPass2_ ? section2_.highPass() : section2_.lowPass();

            // the VCA: the volume envelope and VOLUME as its CV
            const double cv = volume_.value() > 0.0 ? volume_.decibels() + volumeDb_ : cal::kVcaOffDb;
            double sound = vca_.process (filtered, cv);
            if (! std::isfinite (sound))
            {
                // a fault of the arithmetic never reaches the host: the filter board starts again from rest
                section1_.reset();
                section2_.reset();
                inCap1_.reset();
                inCap2_.reset();
                vca_.reset();
                sound = 0.0;
            }
            double shown = sound / line::kOutputVoltsAtFullScale;
            // an entered space: a burst of noise, fading
            if (noiseLeft_ > 0)
            {
                const double fade = (double) noiseLeft_ / (cal::kNoiseBurstSeconds * rate_);
                shown += cal::kNoiseBurstLevel * fade * noise_.uniform();
                --noiseLeft_;
            }
            out[i] = (float) shown;
        }
    }

    void Voice::idle (int numSamples)
    {
        lfo_.advance (numSamples * lfoIncrement_);
        introTime_ += numSamples / rate_;
        beatLeft_ = std::max (0, beatLeft_ - numSamples);
        if (clockIncrement_ > 0.0)
        {
            clockPhase_ += numSamples * clockIncrement_;
            if (clockPhase_ >= 1.0)
            {
                clockPhase_ -= std::floor (clockPhase_);
                pulse();                                // no key is held: only the BEAT lamp
            }
        }
    }

    bool Voice::busy() const
    {
        return keys_.held() || ! vca_.shut() || ! volume_.idle() || gateLeft1_ > 0 || seqGateLeft_ != 0 || noiseLeft_ > 0
            || sequencer_.running();
    }
}
