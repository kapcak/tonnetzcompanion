#include <juce_core/juce_core.h>

#include <cmath>

#include "NeoRiemannian.h"

namespace
{
using namespace tonnetz;

class TonnetzGridTests : public juce::UnitTest
{
public:
    TonnetzGridTests() : juce::UnitTest ("TonnetzGrid", "Tonnetz") {}

    void checkTriangle (double uf, double vf, int expectedU, int expectedV, Mode expectedMode)
    {
        const auto triangle = triangleAt (uf, vf);
        expectEquals (triangle.u, expectedU);
        expectEquals (triangle.v, expectedV);
        expect (triangle.mode == expectedMode);
    }

    void runTest() override
    {
        // a + b < 1 is the up-triangle (minor); otherwise the down (major) one.
        beginTest ("triangleAt selects minor up or major down cells");
        checkTriangle (0.2, 0.2, 0, 0, Mode::Minor);
        checkTriangle (0.8, 0.8, 0, 0, Mode::Major);
        checkTriangle (1.2, 0.2, 1, 0, Mode::Minor);
        checkTriangle (0.2, 1.2, 0, 1, Mode::Minor);
        checkTriangle (0.8, 1.8, 0, 1, Mode::Major);

        beginTest ("diagonal resolves to the down (major) triangle");
        checkTriangle (0.5, 0.5, 0, 0, Mode::Major);
        checkTriangle (2.5, 3.5, 2, 3, Mode::Major);

        beginTest ("latticeFromLocal inverts the node transform");
        const double cell = 64.0;
        const double sqrt3Over2 = std::sqrt (3.0) / 2.0;

        for (int u = -4; u <= 4; ++u)
        {
            for (int v = -4; v <= 4; ++v)
            {
                const double x = (u + 0.5 * v) * cell;
                const double y = -sqrt3Over2 * v * cell;

                const auto [recoveredU, recoveredV] = latticeFromLocal (x, y, cell);
                expect (std::abs (recoveredU - u) < 1.0e-6);
                expect (std::abs (recoveredV - v) < 1.0e-6);
            }
        }
    }
};

TonnetzGridTests tonnetzGridTests;
}
