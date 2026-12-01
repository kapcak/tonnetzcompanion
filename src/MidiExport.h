#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include <juce_core/juce_core.h>

#include "NeoRiemannian.h"

namespace tonnetz
{
std::vector<std::uint8_t> encodeVarint (int value);

// Index 0..6 selects 1/4, 1/2, 1, 2, 4, 8, 16 beats.
double beatsForChoiceIndex (int index);

std::array<int, 3> chordPitches (const Triangle& triangle);

std::vector<std::uint8_t> buildChordSmf (const std::array<int, 3>& pitches,
                                         double beats,
                                         int velocity = 100,
                                         int ticksPerQuarter = 96);

bool writeChordSmfFile (const juce::File& file, const std::vector<std::uint8_t>& bytes);
}
