#include "engine.h"

#include "calibration.h"
#include "voice.h"
#include "vital/decimator.h"
#include "vital/processor.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace oxide
{
    // The voice's samples as Vital's decimator takes them: the output of a processor running at the voice's rate
    class VoiceOutput : public vital::Processor
    {
    public:
        VoiceOutput() : vital::Processor (0, 1) {}

        vital::Processor* clone() const override        { return new VoiceOutput (*this); }
        void process (int) override                     {}
    };

    Engine::Engine()
        : voice_ (std::make_unique<Voice>()),
          output_ (std::make_unique<VoiceOutput>()),
          decimator_ (std::make_unique<vital::Decimator> (3))
    {
        decimator_->plug (output_->output (0), vital::Decimator::kAudio);
        decimator_->init();
        prepare (sampleRate_);
    }

    Engine::~Engine() = default;

    int Engine::oversampleFor (double sampleRate, bool high)
    {
        int oversample = 1;
        while (sampleRate * oversample < line::kVoiceRate && oversample < 8)
            oversample *= 2;
        return high ? std::min (8, oversample * 2) : oversample;
    }

    void Engine::prepare (double sampleRate, int oversample)
    {
        sampleRate_ = sampleRate;
        oversample_ = oversample > 0 ? std::min (8, oversample) : oversampleFor (sampleRate, false);
        const int rate = (int) std::lround (sampleRate);
        output_->setOversampleAmount (oversample_);
        output_->setSampleRate (rate);
        decimator_->setSampleRate (rate);
        voice_->prepare (sampleRate * oversample_);
        voice_->setSettings (settings_);
        rendered_.assign ((size_t) (kMaxBlock * oversample_), 0.0f);
        eventCount_ = 0;
        quietBlocks_ = kQuietBlocks;
    }

    void Engine::setSettings (const Settings& settings)
    {
        settings_ = settings;
        voice_->setSettings (settings_);
    }

    void Engine::add (int sample, int kind, long long value)
    {
        if (eventCount_ >= kMaxEvents)
            return;
        // in the order of their samples; at one sample in the order they came
        int at = eventCount_;
        while (at > 0 && events_[(size_t) at - 1].sample > sample)
        {
            events_[(size_t) at] = events_[(size_t) at - 1];
            --at;
        }
        events_[(size_t) at] = { sample, kind, value };
        ++eventCount_;
    }

    void Engine::noteOn (int note, float, int sample)       { add (sample, kOn, note); }
    void Engine::noteOff (int note, int sample)             { add (sample, kOff, note); }
    void Engine::allNotesOff (int sample)                   { add (sample, kAllOff, 0); }
    void Engine::sustain (bool down, int sample)            { add (sample, down ? kPedalDown : kPedalUp, 0); }
    void Engine::pitchWheel (float value)                   { voice_->bend (value); }
    void Engine::modWheel (float value)                     { voice_->wheel (value); }

    void Engine::hostClock (bool playing, double quarters, double bpm)
    {
        hostPlaying_ = playing && bpm > 1.0;
        hostQuarters_ = quarters;
        if (bpm > 1.0)
            hostBpm_ = bpm;                     // a host that names no tempo leaves the last one
    }

    void Engine::apply (const Event& event)
    {
        switch (event.kind)
        {
            case kOn:           voice_->press ((int) event.value); break;
            case kOff:          voice_->release ((int) event.value); break;
            case kAllOff:       voice_->allOff(); break;
            case kPedalDown:    voice_->pedal (true); break;
            case kPedalUp:      voice_->pedal (false); break;
            case kPulse:        voice_->externalPulse (event.value); break;
            case kButton:       voice_->sequencerButton ((int) (event.value / 2), event.value % 2 == 1); break;
            default:            break;
        }
    }

    int Engine::activeVoices() const                        { return voice_->sounding() ? 1 : 0; }
    bool Engine::beat() const                               { return voice_->beat(); }

    // ---- the sequencer ----

    void Engine::sequencerButton (int button, bool down)    { add (0, kButton, (long long) button * 2 + (down ? 1 : 0)); }
    Sequencer::Status Engine::sequencerStatus() const       { return voice_->sequencerStatus(); }
    int Engine::takeVoiceChange()                           { return voice_->takeVoiceChange(); }
    int Engine::takeStore()                                 { return voice_->takeStore(); }

    std::string Engine::sequencesText() const
    {
        const std::lock_guard<std::mutex> lock (sequences_);
        return voice_->sequencesText();
    }

    void Engine::setSequencesText (const std::string& text)
    {
        const std::lock_guard<std::mutex> lock (sequences_);
        voice_->setSequencesText (text);
    }

    int Engine::takeRequests (std::array<Voice::Request, Voice::kMaxRequests>& out)    { return voice_->takeRequests (out); }
    bool Engine::buildingWave() const                       { return voice_->buildingWave(); }

    std::string Engine::wavesText() const
    {
        const std::lock_guard<std::mutex> lock (sequences_);
        return voice_->wavesText();
    }

    void Engine::setWavesText (const std::string& text)
    {
        const std::lock_guard<std::mutex> lock (sequences_);
        voice_->setWavesText (text);
    }

    std::string Engine::arpMemoryText() const
    {
        const std::lock_guard<std::mutex> lock (sequences_);
        std::string text;
        for (int i = 0; i < memoryShownCount_; ++i)
            text += (i > 0 ? " " : "") + std::to_string (memoryShown_[(size_t) i]);
        return text;
    }

    void Engine::setArpMemoryText (const std::string& text)
    {
        const std::lock_guard<std::mutex> lock (sequences_);
        std::istringstream words (text);
        int key = 0;
        memoryGivenCount_ = 0;
        while (words >> key && memoryGivenCount_ < key::kMaxHeld)
            memoryGiven_[(size_t) memoryGivenCount_++] = key;
        ++memoryGivenVersion_;
        // shown at once, as it will be
        memoryShown_ = memoryGiven_;
        memoryShownCount_ = memoryGivenCount_;
    }

    void Engine::setWavetable (int which, std::shared_ptr<const Wavetable> table)
    {
        if (which < 0 || which > 1)
            return;
        std::shared_ptr<const Wavetable> gone;
        {
            const std::lock_guard<std::mutex> lock (sequences_);
            gone = std::move (tablesBefore_[(size_t) which]);       // let go of here, outside the lock
            tablesBefore_[(size_t) which] = std::move (tablesGiven_[(size_t) which]);
            tablesGiven_[(size_t) which] = std::move (table);
            ++tablesGivenVersion_;
        }
    }

    std::shared_ptr<const Wavetable> Engine::wavetable (int which) const
    {
        if (which < 0 || which > 1)
            return nullptr;
        const std::lock_guard<std::mutex> lock (sequences_);
        return tablesGiven_[(size_t) which];
    }

    int Engine::frameTablesMade() const                     { return voice_->frameTablesMade(); }

    void Engine::render (float* left, float* right, int numSamples)
    {
        const int n = std::clamp (numSamples, 0, kMaxBlock);
        if (n == 0)
            return;

        // the sequencer's memory, unless the project is reading or writing it right now: then the sequencer is left
        // alone for this block and its buttons wait for the next one
        std::unique_lock<std::mutex> lock (sequences_, std::try_to_lock);
        voice_->sequencerUsable (lock.owns_lock());
        if (lock.owns_lock())
        {
            for (int d = 0; d < deferredCount_; ++d)
                add (0, kButton, deferred_[(size_t) d]);
            deferredCount_ = 0;
            // a slice of a wave being built from harmonics
            voice_->workWaves();
            // the arpeggiator's memory: a new one taken in, the one it holds copied out
            if (memoryTakenVersion_ != memoryGivenVersion_)
            {
                memoryTakenVersion_ = memoryGivenVersion_;
                voice_->setArpMemory (memoryGiven_.data(), memoryGivenCount_);
            }
            memoryShownCount_ = voice_->arpMemory (memoryShown_);
            // new wavetables
            if (tablesTakenVersion_ != tablesGivenVersion_)
            {
                tablesTakenVersion_ = tablesGivenVersion_;
                voice_->setWavetable (0, tablesGiven_[0]);
                voice_->setWavetable (1, tablesGiven_[1]);
            }
        }
        else
        {
            int kept = 0;
            for (int e = 0; e < eventCount_; ++e)
            {
                if (events_[(size_t) e].kind == kButton)
                {
                    if (deferredCount_ < (int) deferred_.size())
                        deferred_[(size_t) deferredCount_++] = events_[(size_t) e].value;
                }
                else
                    events_[(size_t) kept++] = events_[(size_t) e];
            }
            eventCount_ = kept;
        }

        // the external clock: the host's sixteenths in this block, at their samples. While the host stands still
        // the clock runs on by itself at the host's tempo: a voice that waits for the clock (TRIGGERING at EXT, TEMPO
        // at its left end) would be silent when tried with the host stopped, and looks broken then
        bool keys = eventCount_ > 0;
        {
            double& quarters = hostPlaying_ ? hostQuarters_ : freeQuarters_;
            const double perSample = hostBpm_ / 60.0 / sampleRate_ * cal::kPulsesPerQuarter;
            const double start = quarters * cal::kPulsesPerQuarter, end = start + perSample * n;
            for (double next = std::ceil (start - 1.0e-9); next < end; next += 1.0)
                add (std::clamp ((int) std::floor ((next - start) / perSample), 0, n - 1), kPulse, (long long) next);
            quarters += perSample * n / cal::kPulsesPerQuarter;
        }

        // nothing sounds, no key came and the tail has run out: nothing is computed, the clocks only move on
        if (! keys && ! voice_->busy() && quietBlocks_ >= kQuietBlocks)
        {
            for (int e = 0; e < eventCount_; ++e)
                apply (events_[(size_t) e]);
            eventCount_ = 0;
            voice_->idle (n * oversample_);
            std::fill (left, left + n, 0.0f);
            std::fill (right, right + n, 0.0f);
            return;
        }

        // the voice, each event at its sample
        float* out = rendered_.data();
        int done = 0;
        for (int e = 0; e < eventCount_; ++e)
        {
            const int at = std::clamp (events_[(size_t) e].sample, 0, n);
            if (at > done)
            {
                voice_->process (out + done * oversample_, (at - done) * oversample_);
                done = at;
            }
            apply (events_[(size_t) e]);
        }
        if (done < n)
            voice_->process (out + done * oversample_, (n - done) * oversample_);
        eventCount_ = 0;

        // down to the host's rate
        vital::poly_float* buffer = output_->output (0)->buffer;
        for (int i = 0; i < n * oversample_; ++i)
            buffer[i] = vital::poly_float (out[i], out[i], 0.0f, 0.0f);
        decimator_->process (n);
        const vital::poly_float* audio = decimator_->output()->buffer;
        for (int i = 0; i < n; ++i)
        {
            left[i] = audio[i][0];
            right[i] = left[i];
        }
        quietBlocks_ = voice_->busy() ? 0 : quietBlocks_ + 1;
    }
}
