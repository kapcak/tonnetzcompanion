#include <juce_core/juce_core.h>

#include <array>

#include "NeoRiemannian.h"

namespace
{
using namespace tonnetz;

class NeoRiemannianTests : public juce::UnitTest
{
public:
    NeoRiemannianTests() : juce::UnitTest ("NeoRiemannian", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("pitchClass wraps negative coordinates");
        expectEquals (pitchClass (0, 0), 0);
        expectEquals (pitchClass (1, 0), 7);
        expectEquals (pitchClass (0, 1), 4);
        expectEquals (pitchClass (-1, 0), 5);
        expectEquals (pitchClass (0, -1), 8);

        beginTest ("up triangle at origin is C major");
        const Triangle up { 0, 0, Mode::Major };
        const auto upPcs = trianglePitchClasses (up);
        expectEquals (upPcs[0], 0);
        expectEquals (upPcs[1], 7);
        expectEquals (upPcs[2], 4);
        expectEquals (triangleRoot (up), 0);

        beginTest ("down triangle at origin is E minor");
        const Triangle down { 0, 0, Mode::Minor };
        const auto downPcs = trianglePitchClasses (down);
        expectEquals (downPcs[0], 7);
        expectEquals (downPcs[1], 4);
        expectEquals (downPcs[2], 11);
        expectEquals (triangleRoot (down), 4);

        beginTest ("relation table major -> minor");
        const Triangle cMajor { 0, 0, Mode::Major };
        const Triangle cMinor { 0, -1, Mode::Minor }; // root 0
        const Triangle eMinor { 0, 0, Mode::Minor };  // root 4
        const Triangle aMinor { -1, 0, Mode::Minor }; // root 9
        expect (relation (cMajor, cMinor) == Relation::P);
        expect (relation (cMajor, eMinor) == Relation::L);
        expect (relation (cMajor, aMinor) == Relation::R);

        beginTest ("relation table minor -> major");
        expect (relation (eMinor, cMajor) == Relation::L);
        expect (relation (eMinor, Triangle { 1, 0, Mode::Major }) == Relation::R); // G major
        expect (relation (eMinor, Triangle { 0, 1, Mode::Major }) == Relation::P); // E major

        beginTest ("P/L/R are symmetric");
        expect (relation (cMinor, cMajor) == Relation::P);
        expect (relation (aMinor, cMajor) == Relation::R);

        beginTest ("non-neighbour / same-mode moves are not NRT relations");
        expect (! relation (cMajor, Triangle { 1, 0, Mode::Major }).has_value());
        expect (! relation (cMajor, cMajor).has_value());

        beginTest ("every triangle has three edge-neighbours with distinct P/L/R");
        for (int u = -3; u <= 3; ++u)
        {
            for (int v = -3; v <= 3; ++v)
            {
                for (auto mode : { Mode::Major, Mode::Minor })
                {
                    const Triangle t { u, v, mode };
                    const auto neighbors = edgeNeighbors (t);
                    bool seen[3] = { false, false, false };
                    int found = 0;

                    for (const auto& nb : neighbors)
                    {
                        expect (! (nb == t));

                        const auto r = relation (t, nb);
                        expect (r.has_value());
                        if (r.has_value())
                        {
                            const int index = static_cast<int> (*r);
                            if (! seen[index])
                            {
                                seen[index] = true;
                                ++found;
                            }
                        }
                    }

                    expectEquals (found, 3);
                }
            }
        }
    }
};

NeoRiemannianTests neoRiemannianTests;
}
