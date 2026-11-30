#include "wavetable_file.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace oxide
{
    namespace
    {
        constexpr size_t kLargestFile = 256u * 1024u * 1024u;
        constexpr int kUsualFrame = 2048;
        constexpr int kLongestCycle = 1 << 20;          // samples in one frame, at the very most

        // A RIFF file's bytes, read in its byte order
        struct Bytes
        {
            const std::uint8_t* data = nullptr;
            size_t size = 0;
            bool big = false;                           // RIFX

            bool has (size_t at, size_t count) const    { return at <= size && count <= size - at; }
            bool is (size_t at, const char* tag) const  { return has (at, 4) && std::memcmp (data + at, tag, 4) == 0; }
            std::uint32_t u16 (size_t at) const
            {
                return big ? (std::uint32_t) (data[at] << 8 | data[at + 1]) : (std::uint32_t) (data[at] | data[at + 1] << 8);
            }
            std::uint32_t u32 (size_t at) const
            {
                return big ? ((std::uint32_t) data[at] << 24 | (std::uint32_t) data[at + 1] << 16 | (std::uint32_t) data[at + 2] << 8 | data[at + 3])
                           : ((std::uint32_t) data[at + 3] << 24 | (std::uint32_t) data[at + 2] << 16 | (std::uint32_t) data[at + 1] << 8 | data[at]);
            }
            std::uint64_t u64 (size_t at) const
            {
                return big ? ((std::uint64_t) u32 (at) << 32 | u32 (at + 4)) : ((std::uint64_t) u32 (at + 4) << 32 | u32 (at));
            }
        };

        enum Coding { kPcm = 1, kFloat = 3, kALaw = 6, kMuLaw = 7, kExtensible = 0xFFFE };

        float fromALaw (std::uint8_t code)
        {
            int a = code ^ 0x55;
            const int sign = a & 0x80;
            a &= 0x7f;
            const int segment = a >> 4;
            int value = ((a & 0x0f) << 4) + 8;
            if (segment >= 1)
                value = (value + 0x100) << (segment - 1);
            return (float) (sign != 0 ? value : -value) / 32768.0f;
        }

        float fromMuLaw (std::uint8_t code)
        {
            const int u = ~code & 0xff;
            const int value = (((u & 0x0f) << 3) + 0x84) << ((u & 0x70) >> 4);
            return (float) ((u & 0x80) != 0 ? 0x84 - value : value - 0x84) / 32768.0f;
        }

        // One sample at `at`, -1 ... 1
        float sampleAt (const Bytes& b, size_t at, int coding, int bytes)
        {
            const std::uint8_t* p = b.data + at;
            if (coding == kALaw)
                return fromALaw (p[0]);
            if (coding == kMuLaw)
                return fromMuLaw (p[0]);
            if (coding == kFloat)
            {
                if (bytes == 4)
                {
                    const std::uint32_t bits = b.u32 (at);
                    float value;
                    std::memcpy (&value, &bits, 4);
                    return std::isfinite (value) ? value : 0.0f;
                }
                const std::uint64_t bits = b.u64 (at);
                double value;
                std::memcpy (&value, &bits, 8);
                return std::isfinite (value) ? (float) value : 0.0f;
            }
            switch (bytes)
            {
                case 1:     return ((float) p[0] - 128.0f) / 128.0f;                       // 8 bits are unsigned
                case 2:     return (float) (std::int16_t) b.u16 (at) / 32768.0f;
                case 3:
                {
                    const std::uint32_t raw = b.big ? ((std::uint32_t) p[0] << 16 | (std::uint32_t) p[1] << 8 | p[2])
                                                    : ((std::uint32_t) p[2] << 16 | (std::uint32_t) p[1] << 8 | p[0]);
                    return (float) ((std::int32_t) (raw << 8) >> 8) / 8388608.0f;
                }
                default:    return (float) ((double) (std::int32_t) b.u32 (at) / 2147483648.0);
            }
        }

        // The digits after "<!>" of Serum's mark: the frame's length
        int clmLength (const Bytes& b, size_t at, size_t size)
        {
            if (size < 4 || std::memcmp (b.data + at, "<!>", 3) != 0)
                return 0;
            int value = 0;
            for (size_t i = 3; i < size && b.data[at + i] >= '0' && b.data[at + i] <= '9' && value < 1000000; ++i)
                value = value * 10 + (b.data[at + i] - '0');
            return value;
        }

        // Cue points set evenly apart: their distance
        int cueLength (const Bytes& b, size_t at, size_t size)
        {
            if (size < 4)
                return 0;
            const size_t count = std::min<size_t> (b.u32 (at), (size - 4) / 24);
            if (count < 2)
                return 0;
            std::vector<std::uint32_t> places;
            for (size_t i = 0; i < count; ++i)
                places.push_back (b.u32 (at + 4 + i * 24 + 20));
            std::sort (places.begin(), places.end());
            const std::uint32_t step = places[1] - places[0];
            for (size_t i = 2; i < places.size(); ++i)
                if (places[i] - places[i - 1] != step)
                    return 0;
            return step >= 2 && step <= 1000000 ? (int) step : 0;
        }

        // The file's length alone: how long a frame is
        int guessedLength (int samples)
        {
            for (const int length : { 2048, 1024, 512, 256 })
                if (samples % length == 0)
                    return length;
            return samples <= 4 * kUsualFrame ? samples : kUsualFrame;
        }
    }

    WavetableRead readWavetable (const void* data, size_t size, const juce::String& name, int frameLength)
    {
        WavetableRead read;
        Bytes b;
        b.data = static_cast<const std::uint8_t*> (data);
        b.size = size;
        const bool rf64 = b.is (0, "RF64");
        b.big = b.is (0, "RIFX");
        if (! (b.is (0, "RIFF") || b.big || rf64) || ! b.is (8, "WAVE"))
        {
            read.error = "Not a WAV file";
            return read;
        }

        // the chunks: the format, the sound, the wavetable makers' marks
        int coding = 0, channels = 0, bits = 0, align = 0;
        size_t soundAt = 0, soundSize = 0;
        std::uint64_t longSize = 0;
        int marked = 0, cues = 0, loop = 0;
        bool haveFormat = false, haveSound = false;
        for (size_t at = 12; b.has (at, 8);)
        {
            const size_t body = at + 8;
            size_t length = b.u32 (at + 4);
            const bool sound = b.is (at, "data");
            if (sound && (length == 0xffffffffu || length == 0) && longSize > 0)
                length = (size_t) std::min<std::uint64_t> (longSize, size);     // RF64: the size is in "ds64"
            if (! b.has (body, length))
                length = size - body;                   // a size that runs past the file's end: what is there
            if (b.is (at, "fmt ") && length >= 16)
            {
                coding = (int) b.u16 (body);
                channels = (int) b.u16 (body + 2);
                align = (int) b.u16 (body + 12);
                bits = (int) b.u16 (body + 14);
                if (coding == kExtensible && length >= 26)
                    coding = (int) b.u16 (body + 24);   // the sub-format's first two bytes
                haveFormat = true;
            }
            else if (b.is (at, "ds64") && length >= 16)
                longSize = b.u64 (body + 8);
            else if (sound && ! haveSound)
            {
                soundAt = body;
                soundSize = length;
                haveSound = true;
            }
            else if (b.is (at, "clm "))
                marked = marked > 0 ? marked : clmLength (b, body, length);
            else if (b.is (at, "srge") && length >= 8)
                marked = marked > 0 ? marked : (int) std::min<std::uint32_t> (b.u32 (body + 4), 1000000u);
            else if (b.is (at, "uhWT"))
                marked = marked > 0 ? marked : kUsualFrame;
            else if (b.is (at, "cue "))
                cues = cueLength (b, body, length);
            else if (b.is (at, "smpl") && length >= 60 && b.u32 (body + 28) == 1)
            {
                const std::uint32_t from = b.u32 (body + 44), to = b.u32 (body + 48);
                if (to > from && to - from < 1000000u)
                    loop = (int) (to - from + 1);
            }
            at = body + length + (length & 1);          // chunks start at even places
            if (sound && length >= size - body)
                break;
        }

        const int bytes = channels > 0 ? align / channels : 0;
        const bool known = (coding == kPcm && bytes >= 1 && bytes <= 4) || (coding == kFloat && (bytes == 4 || bytes == 8))
                        || ((coding == kALaw || coding == kMuLaw) && bytes == 1);
        if (! haveFormat || ! known || bits <= 0)
        {
            read.error = "This WAV's coding is not one a wavetable comes in";
            return read;
        }
        const size_t total = haveSound ? soundSize / (size_t) align : 0;
        if (total < 2)
        {
            read.error = "The WAV holds no sound";
            return read;
        }
        const int samples = (int) std::min<size_t> (total, (size_t) 1 << 30);

        // how long a frame is
        int length = frameLength;
        if (length == kFrameWholeFile)
            length = samples;
        else if (length <= 0)
        {
            length = marked >= 2 ? marked : (cues >= 2 ? cues : 0);
            if (length == 0 && loop >= 2 && samples % loop == 0)
                length = loop;
            if (length == 0)
                length = guessedLength (samples);
        }
        length = juce::jlimit (2, std::min (samples, kLongestCycle), length);
        read.frameLength = length;
        read.framesInFile = samples / length;

        // the frames the table takes (of more than it holds: that many, evenly from the first to the last), the first
        // channel of each
        const int taken = std::min (read.framesInFile, (int) Wavetable::kMaxFrames);
        std::vector<float> sound ((size_t) taken * (size_t) length);
        for (int f = 0; f < taken; ++f)
        {
            const int source = taken == read.framesInFile || taken < 2 ? f
                             : (int) std::lround ((double) f * (double) (read.framesInFile - 1) / (double) (taken - 1));
            const size_t from = soundAt + (size_t) source * (size_t) length * (size_t) align;
            for (int n = 0; n < length; ++n)
                sound[(size_t) f * (size_t) length + (size_t) n] = sampleAt (b, from + (size_t) n * (size_t) align, coding, bytes);
        }
        read.table = Wavetable::fromSamples (sound.data(), length, taken, name.toStdString());
        if (read.table == nullptr)
            read.error = "The WAV holds no wave";
        return read;
    }

    WavetableRead readWavetableFile (const juce::File& file, int frameLength)
    {
        WavetableRead read;
        if (! file.existsAsFile())
        {
            read.error = "No such file";
            return read;
        }
        if ((size_t) file.getSize() > kLargestFile)
        {
            read.error = "The file is too large for a wavetable";
            return read;
        }
        juce::MemoryBlock bytes;
        if (! file.loadFileAsData (bytes) || bytes.getSize() < 12)
        {
            read.error = "The file could not be read";
            return read;
        }
        return readWavetable (bytes.getData(), bytes.getSize(), file.getFileNameWithoutExtension(), frameLength);
    }

    // ---- as a preset keeps it ----

    std::unique_ptr<juce::XmlElement> wavetableXml (const Wavetable& table, int which)
    {
        auto xml = std::make_unique<juce::XmlElement> (kWavetableTag);
        xml->setAttribute ("osc", which + 1);
        xml->setAttribute ("name", juce::String (table.name()));
        xml->setAttribute ("frames", table.frames());
        juce::MemoryOutputStream packed;
        {
            juce::GZIPCompressorOutputStream zip (packed, 9);
            zip.write (table.codes().data(), table.codes().size());
        }
        xml->addTextElement (juce::Base64::toBase64 (packed.getData(), packed.getDataSize()));
        return xml;
    }

    std::shared_ptr<const Wavetable> wavetableFromXml (const juce::XmlElement& xml, int& which)
    {
        which = juce::jlimit (0, 1, xml.getIntAttribute ("osc", 1) - 1);
        const int frames = xml.getIntAttribute ("frames", 0);
        if (frames < 1 || frames > Wavetable::kMaxFrames)
            return nullptr;
        juce::MemoryOutputStream packed;
        if (! juce::Base64::convertFromBase64 (packed, xml.getAllSubText().removeCharacters (" \t\r\n")))
            return nullptr;
        juce::MemoryInputStream in (packed.getData(), packed.getDataSize(), false);
        juce::GZIPDecompressorInputStream unzip (in);
        juce::MemoryBlock codes;
        unzip.readIntoMemoryBlock (codes, (juce::ssize_t) Wavetable::kMaxFrames * Wavetable::kSteps + 1);
        if (codes.getSize() != (size_t) frames * (size_t) Wavetable::kSteps)
            return nullptr;
        return Wavetable::fromCodes (static_cast<const std::uint8_t*> (codes.getData()), frames, xml.getStringAttribute ("name").toStdString());
    }
}
