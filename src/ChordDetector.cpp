#include "ChordDetector.h"

namespace tonnetz
{
void ChordDetector::noteOn (int pitch)
{
    ++counts[static_cast<std::size_t> (pitchClassOf (pitch))];
}

void ChordDetector::noteOff (int pitch)
{
    auto& count = counts[static_cast<std::size_t> (pitchClassOf (pitch))];
    if (count > 0)
        --count;
}

void ChordDetector::reset()
{
    counts.fill (0);
}

std::optional<Triad> ChordDetector::currentTriad() const
{
    bool present[12] = {};
    int distinct = 0;

    for (int pc = 0; pc < 12; ++pc)
    {
        if (counts[static_cast<std::size_t> (pc)] > 0)
        {
            present[pc] = true;
            ++distinct;
        }
    }

    if (distinct != 3)
        return std::nullopt;

    const auto matches = [&present] (int root, int third, int fifth)
    {
        return present[root] && present[(root + third) % 12] && present[(root + fifth) % 12];
    };

    for (int root = 0; root < 12; ++root)
        if (matches (root, 4, 7))
            return Triad { root, Mode::Major };

    for (int root = 0; root < 12; ++root)
        if (matches (root, 3, 7))
            return Triad { root, Mode::Minor };

    return std::nullopt;
}

int ChordDetector::pitchClassOf (int pitch)
{
    return ((pitch % 12) + 12) % 12;
}
}
