#include <juce_core/juce_core.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

#include "MidiExport.h"

namespace
{
using Bytes = std::vector<std::uint8_t>;

struct RecordedEvent
{
    int delta;
    std::uint8_t status;
    int note;
    int velocity;
};

int readBe16 (const Bytes& b, std::size_t pos)
{
    return (b[pos] << 8) | b[pos + 1];
}

std::uint32_t readBe32 (const Bytes& b, std::size_t pos)
{
    return (static_cast<std::uint32_t> (b[pos]) << 24)
         | (static_cast<std::uint32_t> (b[pos + 1]) << 16)
         | (static_cast<std::uint32_t> (b[pos + 2]) << 8)
         | static_cast<std::uint32_t> (b[pos + 3]);
}

int readVarint (const Bytes& b, std::size_t& pos, std::size_t end)
{
    int value = 0;
    while (pos < end)
    {
        const std::uint8_t byte = b[pos++];
        value = (value << 7) | (byte & 0x7F);
        if ((byte & 0x80) == 0)
            return value;
    }
    return -1;
}

std::vector<RecordedEvent> parseTrackEvents (const Bytes& bytes)
{
    std::vector<RecordedEvent> events;

    if (bytes.size() < 22)
        return events;

    std::size_t pos = 14;

    if (std::string (reinterpret_cast<const char*> (bytes.data() + pos), 4) != "MTrk")
        return events;
    pos += 4;
    pos += 4; // track length, not needed for this walk

    const std::size_t end = bytes.size();

    while (pos < end)
    {
        const int delta = readVarint (bytes, pos, end);
        if (delta < 0 || pos >= end)
            break;

        const std::uint8_t status = bytes[pos++];

        if (status == 0xFF)
        {
            if (pos >= end)
                break;
            const std::uint8_t metaType = bytes[pos++];
            const int length = readVarint (bytes, pos, end);
            if (length < 0 || pos + static_cast<std::size_t> (length) > end)
                break;
            pos += static_cast<std::size_t> (length);
            if (metaType == 0x2F)
                break;
            continue;
        }

        if (pos + 2 > end)
            break;

        const int note = bytes[pos++];
        const int velocity = bytes[pos++];
        events.push_back ({ delta, status, note, velocity });
    }

    return events;
}

class MidiExportTests : public juce::UnitTest
{
public:
    MidiExportTests() : juce::UnitTest ("MidiExport", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("varint encoding");
        expect (tonnetz::encodeVarint (0) == Bytes { 0x00 });
        expect (tonnetz::encodeVarint (127) == Bytes { 0x7F });
        expect (tonnetz::encodeVarint (128) == Bytes { 0x81, 0x00 });
        expect (tonnetz::encodeVarint (96 * 16) == Bytes { 0x8C, 0x00 });

        beginTest ("SMF header and End of Track");
        {
            const auto bytes = tonnetz::buildChordSmf ({ 60, 64, 67 }, 1.0);
            expect (std::string (reinterpret_cast<const char*> (bytes.data()), 4) == "MThd");
            expectEquals (static_cast<int> (readBe32 (bytes, 4)), 6);
            expectEquals (readBe16 (bytes, 8), 0);  // format 0
            expectEquals (readBe16 (bytes, 10), 1); // one track
            expectEquals (readBe16 (bytes, 12), 96);

            expect (std::string (reinterpret_cast<const char*> (bytes.data() + 14), 4) == "MTrk");
            expectEquals (static_cast<int> (readBe32 (bytes, 18)),
                          static_cast<int> (bytes.size()) - 22);

            expectEquals (static_cast<int> (bytes[bytes.size() - 3]), 0xFF);
            expectEquals (static_cast<int> (bytes[bytes.size() - 2]), 0x2F);
            expectEquals (static_cast<int> (bytes[bytes.size() - 1]), 0x00);
        }

        beginTest ("round-trip notes for various lengths");
        for (double beats : { 0.25, 0.5, 1.0, 4.0, 16.0 })
        {
            const std::array<int, 3> pitches { 60, 64, 67 };
            const auto bytes = tonnetz::buildChordSmf (pitches, beats);
            const auto events = parseTrackEvents (bytes);

            expectEquals (static_cast<int> (events.size()), 6);

            for (int i = 0; i < 3; ++i)
            {
                expectEquals (events[static_cast<std::size_t> (i)].delta, 0);
                expectEquals (static_cast<int> (events[static_cast<std::size_t> (i)].status), 0x90);
                expectEquals (events[static_cast<std::size_t> (i)].note, pitches[static_cast<std::size_t> (i)]);
                expectEquals (events[static_cast<std::size_t> (i)].velocity, 100);
            }

            const int ticks = static_cast<int> (beats * 96);
            int absolute = 0;
            for (int i = 3; i < 6; ++i)
            {
                const auto& e = events[static_cast<std::size_t> (i)];
                absolute += e.delta;
                expectEquals (static_cast<int> (e.status), 0x80);
                expectEquals (e.note, pitches[static_cast<std::size_t> (i - 3)]);
                expectEquals (e.velocity, 0);
                expectEquals (absolute, ticks);
            }
        }

        beginTest ("chord pitches folded examples");
        expect (tonnetz::chordPitches (tonnetz::triangleForTriad (0, tonnetz::Mode::Major))
                == std::array<int, 3> { 60, 64, 67 });   // C major
        expect (tonnetz::chordPitches (tonnetz::triangleForTriad (9, tonnetz::Mode::Minor))
                == std::array<int, 3> { 60, 64, 69 });   // A minor
        expect (tonnetz::chordPitches (tonnetz::triangleForTriad (11, tonnetz::Mode::Major))
                == std::array<int, 3> { 63, 66, 71 });   // B major

        beginTest ("chord pitches for all roots and modes fold into one octave");
        for (int root = 0; root < 12; ++root)
        {
            for (const auto mode : { tonnetz::Mode::Major, tonnetz::Mode::Minor })
            {
                const auto triangle = tonnetz::triangleForTriad (root, mode);
                const auto pitches = tonnetz::chordPitches (triangle);

                // Distinct, sorted ascending, all within C4..B4.
                expect (pitches[0] < pitches[1] && pitches[1] < pitches[2]);
                expect (pitches[0] >= 60 && pitches[2] <= 71);

                // Pitch-class set equals the triangle's triad.
                auto expectedPcs = tonnetz::trianglePitchClasses (triangle);
                std::array<int, 3> actualPcs { pitches[0] % 12, pitches[1] % 12, pitches[2] % 12 };
                std::sort (expectedPcs.begin(), expectedPcs.end());
                std::sort (actualPcs.begin(), actualPcs.end());
                expect (actualPcs == expectedPcs);
            }
        }

        beginTest ("writeChordSmfFile writes the exact SMF bytes");
        {
            const auto expected = tonnetz::buildChordSmf ({ 60, 64, 67 }, 4.0);
            const auto file = juce::File::getCurrentWorkingDirectory().getChildFile ("test_chord.mid");

            file.deleteFile();
            expect (tonnetz::writeChordSmfFile (file, expected));

            juce::MemoryBlock loaded;
            expect (file.loadFileAsData (loaded));
            expectEquals (static_cast<int> (loaded.getSize()), static_cast<int> (expected.size()));
            expect (std::memcmp (loaded.getData(), expected.data(), expected.size()) == 0);

            file.deleteFile();
        }
    }
};

MidiExportTests midiExportTests;
}
