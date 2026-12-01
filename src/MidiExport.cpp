#include "MidiExport.h"

#include <algorithm>
#include <cmath>

namespace tonnetz
{
namespace
{
void appendBe16 (std::vector<std::uint8_t>& out, int value)
{
    out.push_back (static_cast<std::uint8_t> ((value >> 8) & 0xFF));
    out.push_back (static_cast<std::uint8_t> (value & 0xFF));
}

void appendBe32 (std::vector<std::uint8_t>& out, std::uint32_t value)
{
    out.push_back (static_cast<std::uint8_t> ((value >> 24) & 0xFF));
    out.push_back (static_cast<std::uint8_t> ((value >> 16) & 0xFF));
    out.push_back (static_cast<std::uint8_t> ((value >> 8) & 0xFF));
    out.push_back (static_cast<std::uint8_t> (value & 0xFF));
}

void appendText (std::vector<std::uint8_t>& out, const char* text, int length)
{
    for (int i = 0; i < length; ++i)
        out.push_back (static_cast<std::uint8_t> (text[i]));
}

void appendVarint (std::vector<std::uint8_t>& out, int value)
{
    const auto bytes = encodeVarint (value);
    out.insert (out.end(), bytes.begin(), bytes.end());
}
}

std::vector<std::uint8_t> encodeVarint (int value)
{
    std::vector<std::uint8_t> bytes;
    bytes.push_back (static_cast<std::uint8_t> (value & 0x7F));

    for (value >>= 7; value > 0; value >>= 7)
        bytes.push_back (static_cast<std::uint8_t> ((value & 0x7F) | 0x80));

    std::reverse (bytes.begin(), bytes.end());
    return bytes;
}

double beatsForChoiceIndex (int index)
{
    return std::pow (2.0, juce::jlimit (0, 6, index) - 2);
}

std::array<int, 3> chordPitches (const Triangle& triangle)
{
    const int root = triangleRoot (triangle);
    const int third = root + (triangle.mode == Mode::Major ? 4 : 3);
    const int fifth = root + 7;

    // Fold every pitch class into C4..B4 (60 + pc) and sort ascending.
    std::array<int, 3> pitches { 60 + root % 12,
                                 60 + third % 12,
                                 60 + fifth % 12 };
    std::sort (pitches.begin(), pitches.end());
    return pitches;
}

std::vector<std::uint8_t> buildChordSmf (const std::array<int, 3>& pitches,
                                         double beats,
                                         int velocity,
                                         int ticksPerQuarter)
{
    auto notes = pitches;
    std::sort (notes.begin(), notes.end());

    const int ticks = static_cast<int> (std::lround (beats * ticksPerQuarter));

    std::vector<std::uint8_t> track;

    for (const int note : notes)
    {
        appendVarint (track, 0);
        track.push_back (0x90);
        track.push_back (static_cast<std::uint8_t> (note & 0x7F));
        track.push_back (static_cast<std::uint8_t> (velocity & 0x7F));
    }

    // Simultaneous note-offs: full delta on the first, then zero deltas.
    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        appendVarint (track, i == 0 ? ticks : 0);
        track.push_back (0x80);
        track.push_back (static_cast<std::uint8_t> (notes[i] & 0x7F));
        track.push_back (0x00);
    }

    track.push_back (0xFF);
    track.push_back (0x2F);
    track.push_back (0x00);

    std::vector<std::uint8_t> out;
    appendText (out, "MThd", 4);
    appendBe32 (out, 6);
    appendBe16 (out, 0);
    appendBe16 (out, 1);
    appendBe16 (out, ticksPerQuarter);

    appendText (out, "MTrk", 4);
    appendBe32 (out, static_cast<std::uint32_t> (track.size()));
    out.insert (out.end(), track.begin(), track.end());

    return out;
}

bool writeChordSmfFile (const juce::File& file, const std::vector<std::uint8_t>& bytes)
{
    return file.replaceWithData (bytes.data(), bytes.size());
}
}
