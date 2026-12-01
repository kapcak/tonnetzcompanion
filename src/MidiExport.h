#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace tonnetz
{
std::vector<std::uint8_t> encodeVarint (int value);

std::vector<std::uint8_t> buildChordSmf (const std::array<int, 3>& pitches,
                                         double beats,
                                         int velocity = 100,
                                         int ticksPerQuarter = 96);
}
