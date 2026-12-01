#include <juce_core/juce_core.h>

#include <vector>

#include "Progression.h"

namespace
{
using namespace tonnetz;

bool tokenEquals (const TransformToken& token, TransformToken::Kind kind,
                  Relation relation, int rootPc, Mode mode)
{
    return token.kind == kind
           && token.relation == relation
           && token.chord.rootPc == rootPc
           && token.chord.mode == mode;
}

class ProgressionTests : public juce::UnitTest
{
public:
    ProgressionTests() : juce::UnitTest ("Progression", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("chords keep only the newest 32");
        {
            Progression progression;

            for (int i = 0; i < 34; ++i)
                progression.push ({ i % 12, i % 2 == 0 ? Mode::Major : Mode::Minor });

            const auto chords = progression.chords();
            expectEquals (static_cast<int> (chords.size()), 32);
            expectEquals (chords.front().rootPc, 2);
            expect (chords.front().mode == Mode::Major);
            expectEquals (chords.back().rootPc, 9);
            expect (chords.back().mode == Mode::Minor);
        }

        beginTest ("transform tokens keep only the newest 32");
        {
            Progression progression;

            for (int i = 0; i < 34; ++i)
                progression.push ({ 0, Mode::Major });

            const auto tokens = progression.transformTokens();
            expectEquals (static_cast<int> (tokens.size()), 32);
            expect (tokenEquals (tokens.back(), TransformToken::Kind::Chord, Relation::P,
                                 0, Mode::Major));
        }

        beginTest ("P relation derives from C major to C minor");
        {
            Progression progression;
            progression.push ({ 0, Mode::Major });
            progression.push ({ 0, Mode::Minor });

            const auto tokens = progression.transformTokens();
            expectEquals (static_cast<int> (tokens.size()), 2);
            expect (tokenEquals (tokens[0], TransformToken::Kind::Chord, Relation::P,
                                 0, Mode::Major));
            expect (tokenEquals (tokens[1], TransformToken::Kind::Relation, Relation::P,
                                 0, Mode::Minor));
        }

        beginTest ("L relation derives from C major to E minor");
        {
            Progression progression;
            progression.push ({ 0, Mode::Major });
            progression.push ({ 4, Mode::Minor });

            const auto tokens = progression.transformTokens();
            expectEquals (static_cast<int> (tokens.size()), 2);
            expect (tokenEquals (tokens[1], TransformToken::Kind::Relation, Relation::L,
                                 4, Mode::Minor));
        }

        beginTest ("R relation derives from C major to A minor");
        {
            Progression progression;
            progression.push ({ 0, Mode::Major });
            progression.push ({ 9, Mode::Minor });

            const auto tokens = progression.transformTokens();
            expectEquals (static_cast<int> (tokens.size()), 2);
            expect (tokenEquals (tokens[1], TransformToken::Kind::Relation, Relation::R,
                                 9, Mode::Minor));
        }

        beginTest ("non-relation step is a jump carrying the chord label");
        {
            Progression progression;
            progression.push ({ 0, Mode::Major });
            progression.push ({ 7, Mode::Major });

            const auto tokens = progression.transformTokens();
            expectEquals (static_cast<int> (tokens.size()), 2);
            expect (tokenEquals (tokens[1], TransformToken::Kind::Chord, Relation::P,
                                 7, Mode::Major));
        }

        beginTest ("mixed sequence C, P, L, jump");
        {
            Progression progression;
            progression.push ({ 0, Mode::Major });
            progression.push ({ 0, Mode::Minor });
            progression.push ({ 8, Mode::Major });
            progression.push ({ 2, Mode::Major });

            const auto tokens = progression.transformTokens();
            expectEquals (static_cast<int> (tokens.size()), 4);
            expect (tokenEquals (tokens[0], TransformToken::Kind::Chord, Relation::P,
                                 0, Mode::Major));
            expect (tokenEquals (tokens[1], TransformToken::Kind::Relation, Relation::P,
                                 0, Mode::Minor));
            expect (tokenEquals (tokens[2], TransformToken::Kind::Relation, Relation::L,
                                 8, Mode::Major));
            expect (tokenEquals (tokens[3], TransformToken::Kind::Chord, Relation::P,
                                 2, Mode::Major));
        }

        beginTest ("undo restores the previous token list exactly");
        {
            Progression progression;
            progression.push ({ 0, Mode::Major });
            progression.push ({ 0, Mode::Minor });
            progression.push ({ 2, Mode::Major }); // jump

            const auto before = progression.transformTokens();
            progression.push ({ 4, Mode::Major });
            progression.undo();

            const auto after = progression.transformTokens();
            expectEquals (progression.size(), static_cast<std::size_t> (3));
            expectEquals (static_cast<int> (after.size()),
                          static_cast<int> (before.size()));

            for (std::size_t i = 0; i < before.size(); ++i)
            {
                expect (tokenEquals (after[i], before[i].kind, before[i].relation,
                                     before[i].chord.rootPc, before[i].chord.mode));
            }
        }

        beginTest ("adjacent step picks the edge-adjacent occurrence");
        {
            const auto previous = triangleForTriad (0, Mode::Major);
            const auto step = placeStep (previous, { 0, Mode::Minor }, {});

            expect (! step.jump);
            expect (step.triangle == (Triangle { 3, 1, Mode::Minor }));
        }

        beginTest ("jump step picks the nearest visible occurrence");
        {
            const auto previous = triangleForTriad (0, Mode::Major);
            const std::vector<Triangle> visible {
                { 17, 0, Mode::Major },
                { 5, 0, Mode::Major }
            };

            const auto step = placeStep (previous, { 2, Mode::Major }, visible);

            expect (step.jump);
            expect (step.triangle == (Triangle { 5, 0, Mode::Major }));
        }

        beginTest ("empty visible set falls back to the canonical cell");
        {
            const auto previous = triangleForTriad (0, Mode::Major);
            const auto step = placeStep (previous, { 2, Mode::Major }, {});

            expect (step.jump);
            expect (step.triangle == triangleForTriad (2, Mode::Major));
        }

        beginTest ("first step picks nearest visible without being a jump");
        {
            const std::vector<Triangle> visible { { 17, 0, Mode::Major } };
            const auto step = placeStep (std::nullopt, { 2, Mode::Major }, visible);

            expect (! step.jump);
            expect (step.triangle == (Triangle { 17, 0, Mode::Major }));

            const auto fallback = placeStep (std::nullopt, { 2, Mode::Major }, {});
            expect (! fallback.jump);
            expect (fallback.triangle == triangleForTriad (2, Mode::Major));
        }
    }
};

ProgressionTests progressionTests;
}
