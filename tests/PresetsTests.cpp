#include <juce_core/juce_core.h>

#include "Presets.h"

namespace
{
using namespace tonnetz;

bool triadEquals (const Triad& triad, int rootPc, Mode mode)
{
    return triad.rootPc == rootPc && triad.mode == mode;
}

class PresetsTests : public juce::UnitTest
{
public:
    PresetsTests() : juce::UnitTest ("Presets", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("17 presets are defined");
        {
            expectEquals (static_cast<int> (presets().size()), 17);
        }

        beginTest ("preset 14 (Mario) resolves against root 0");
        {
            // (0+8)%12=8 Ab major, (0+10)%12=10 Bb major, (0+0)%12=0 C major
            const auto triads = resolve (presets()[13], 0);
            expectEquals (static_cast<int> (triads.size()), 3);
            expect (triadEquals (triads[0], 8, Mode::Major));
            expect (triadEquals (triads[1], 10, Mode::Major));
            expect (triadEquals (triads[2], 0, Mode::Major));
        }

        beginTest ("preset 1 (Axis) resolves against root 7 (G)");
        {
            // (7+0)%12=7 G major, (7+7)%12=2 D major,
            // (7+9)%12=4 E minor, (7+5)%12=0 C major
            const auto triads = resolve (presets()[0], 7);
            expectEquals (static_cast<int> (triads.size()), 4);
            expect (triadEquals (triads[0], 7, Mode::Major));
            expect (triadEquals (triads[1], 2, Mode::Major));
            expect (triadEquals (triads[2], 4, Mode::Minor));
            expect (triadEquals (triads[3], 0, Mode::Major));
        }

        beginTest ("every preset resolves to one triad per step in 0..11");
        {
            for (const auto& preset : presets())
            {
                for (int rootPc = 0; rootPc < 12; ++rootPc)
                {
                    const auto triads = resolve (preset, rootPc);
                    expectEquals (static_cast<int> (triads.size()),
                                  static_cast<int> (preset.steps.size()));

                    for (std::size_t i = 0; i < triads.size(); ++i)
                    {
                        expect (triads[i].rootPc >= 0 && triads[i].rootPc < 12);
                        expect (triads[i].mode == preset.steps[i].mode);
                    }
                }
            }
        }
    }
};

PresetsTests presetsTests;
}
