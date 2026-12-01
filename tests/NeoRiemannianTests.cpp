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
        // pitchClass(u,v) = ((7*u + 3*v) % 12 + 12) % 12.
        beginTest ("pitchClass wraps negative coordinates");
        expectEquals (pitchClass (0, 0), 0);   // 0
        expectEquals (pitchClass (1, 0), 7);   // 7
        expectEquals (pitchClass (0, 1), 3);   // 3
        expectEquals (pitchClass (-1, 0), 5);  // -7 -> 5
        expectEquals (pitchClass (0, -1), 9);  // -3 -> 9

        beginTest ("sanity rows: v=0 is C G D A");
        // 7*u for u=0..3 -> 0 7 14->2 21->9.
        expectEquals (pitchClass (0, 0), 0);
        expectEquals (pitchClass (1, 0), 7);
        expectEquals (pitchClass (2, 0), 2);
        expectEquals (pitchClass (3, 0), 9);

        beginTest ("sanity rows: v=-1 is A E B F#");
        // 7*u - 3 for u=0..3 -> -3->9 4 11 18->6.
        expectEquals (pitchClass (0, -1), 9);
        expectEquals (pitchClass (1, -1), 4);
        expectEquals (pitchClass (2, -1), 11);
        expectEquals (pitchClass (3, -1), 6);

        beginTest ("sanity rows: v=+1 is D# A# F C");
        // 7*u + 3 for u=0..3 -> 3 10 17->5 24->0.
        expectEquals (pitchClass (0, 1), 3);
        expectEquals (pitchClass (1, 1), 10);
        expectEquals (pitchClass (2, 1), 5);
        expectEquals (pitchClass (3, 1), 0);

        // Up nodes (u,v),(u+1,v),(u,v+1) = {p, p+7, p+3} = minor rooted at p.
        beginTest ("up triangle at origin is C minor");
        const Triangle up { 0, 0, Mode::Minor };
        const auto upPcs = trianglePitchClasses (up);
        expectEquals (upPcs[0], 0);   // p
        expectEquals (upPcs[1], 7);   // p+7
        expectEquals (upPcs[2], 3);   // p+3
        expectEquals (triangleRoot (up), 0);

        // Down nodes (u+1,v),(u,v+1),(u+1,v+1) = {p+7, p+3, p+10} = major rooted at p+3.
        beginTest ("down triangle at origin is Eb major");
        const Triangle down { 0, 0, Mode::Major };
        const auto downPcs = trianglePitchClasses (down);
        expectEquals (downPcs[0], 7);   // p+7
        expectEquals (downPcs[1], 3);   // p+3
        expectEquals (downPcs[2], 10);  // p+10
        expectEquals (triangleRoot (down), 3); // p+3 = Eb

        beginTest ("relation table major -> minor");
        const Triangle cMajor = triangleForTriad (0, Mode::Major);
        const Triangle cMinor = triangleForTriad (0, Mode::Minor);
        const Triangle eMinor = triangleForTriad (4, Mode::Minor);
        const Triangle aMinor = triangleForTriad (9, Mode::Minor);
        expect (relation (cMajor, cMinor) == Relation::P);
        expect (relation (cMajor, eMinor) == Relation::L);
        expect (relation (cMajor, aMinor) == Relation::R);

        beginTest ("relation table minor -> major");
        const Triangle eMajor = triangleForTriad (4, Mode::Major);
        const Triangle gMajor = triangleForTriad (7, Mode::Major);
        expect (relation (eMinor, cMajor) == Relation::L);
        expect (relation (eMinor, gMajor) == Relation::R);
        expect (relation (eMinor, eMajor) == Relation::P);

        beginTest ("P/L/R are symmetric");
        expect (relation (cMinor, cMajor) == Relation::P);
        expect (relation (aMinor, cMajor) == Relation::R);

        beginTest ("non-neighbour / same-mode moves are not NRT relations");
        expect (! relation (cMajor, gMajor).has_value());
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
