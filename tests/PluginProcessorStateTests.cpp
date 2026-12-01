#include <juce_core/juce_core.h>

#include <algorithm>
#include <array>

#include "NeoRiemannian.h"
#include "TriadState.h"

namespace
{
using namespace tonnetz;

std::array<int, 3> sortedTriad (std::array<int, 3> pcs)
{
    std::sort (pcs.begin(), pcs.end());
    return pcs;
}

class PluginProcessorStateTests : public juce::UnitTest
{
public:
    PluginProcessorStateTests() : juce::UnitTest ("PluginProcessorState", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("pack/unpack round-trips root, mode and active flag");
        for (int root = 0; root < 12; ++root)
        {
            for (auto mode : { Mode::Major, Mode::Minor })
            {
                for (bool active : { false, true })
                {
                    const auto state = unpackTriad (packTriad (root, mode, active));
                    expectEquals (state.rootPc, root);
                    expect (state.mode == mode);
                    expect (state.active == active);
                }
            }
        }

        beginTest ("inactive state packs to zero");
        expectEquals (static_cast<int> (packTriad (0, Mode::Major, false)), 0);

        beginTest ("triangleForTriad has the requested root and mode");
        for (int root = 0; root < 12; ++root)
        {
            for (auto mode : { Mode::Major, Mode::Minor })
            {
                const auto triangle = triangleForTriad (root, mode);
                expectEquals (triangleRoot (triangle), root);
                expect (triangle.mode == mode);
            }
        }

        beginTest ("triangleForTriad really spells that triad");
        for (int root = 0; root < 12; ++root)
        {
            for (auto mode : { Mode::Major, Mode::Minor })
            {
                const int third = mode == Mode::Major ? 4 : 3;
                const std::array<int, 3> expected { root, (root + third) % 12, (root + 7) % 12 };
                expect (sortedTriad (trianglePitchClasses (triangleForTriad (root, mode)))
                        == sortedTriad (expected));
            }
        }
    }
};

PluginProcessorStateTests pluginProcessorStateTests;
}
