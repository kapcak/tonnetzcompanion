#pragma once

#include <array>
#include <optional>

#include "NeoRiemannian.h"

namespace tonnetz
{
struct Triad
{
    int rootPc;
    Mode mode;
};

class ChordDetector
{
public:
    void noteOn (int pitch);
    void noteOff (int pitch);
    void reset();

    std::optional<Triad> currentTriad() const;

private:
    std::array<int, 12> counts {};

    static int pitchClassOf (int pitch);
};
}
