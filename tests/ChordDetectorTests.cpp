#include <juce_core/juce_core.h>

#include "ChordDetector.h"

namespace
{
using namespace tonnetz;

class ChordDetectorTests : public juce::UnitTest
{
public:
    ChordDetectorTests() : juce::UnitTest ("ChordDetector", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("C major and A minor are detected");
        {
            ChordDetector d;
            d.noteOn (60);
            d.noteOn (64);
            d.noteOn (67);
            const auto t = d.currentTriad();
            expect (t.has_value());
            expectEquals (t->rootPc, 0);
            expect (t->mode == Mode::Major);
        }
        {
            ChordDetector d;
            d.noteOn (69); // A
            d.noteOn (57); // A
            d.noteOff (57);
            d.noteOn (60); // C
            d.noteOn (64); // E
            const auto t = d.currentTriad();
            expect (t.has_value());
            expectEquals (t->rootPc, 9);
            expect (t->mode == Mode::Minor);
        }

        beginTest ("wrong note counts are not triads");
        {
            ChordDetector d;
            d.noteOn (60);
            d.noteOn (64);
            expect (! d.currentTriad().has_value());
        }
        {
            ChordDetector d;
            for (int p : { 60, 64, 67, 70 })
                d.noteOn (p);
            expect (! d.currentTriad().has_value());
        }
        {
            ChordDetector d;
            for (int p : { 55, 60, 64, 67, 70 })
                d.noteOn (p);
            expect (! d.currentTriad().has_value());
        }

        beginTest ("doubled octave still counts as three pitch classes");
        {
            ChordDetector d;
            d.noteOn (48); // C3
            d.noteOn (60); // C4
            d.noteOn (64); // E4
            d.noteOn (67); // G4
            const auto t = d.currentTriad();
            expect (t.has_value());
            expectEquals (t->rootPc, 0);
            expect (t->mode == Mode::Major);
        }

        beginTest ("overlapping same-pitch notes use a counter");
        {
            ChordDetector d;
            d.noteOn (60);
            d.noteOn (60);
            d.noteOn (64);
            d.noteOn (67);
            d.noteOff (60);
            expect (d.currentTriad().has_value());
            d.noteOff (60);
            expect (! d.currentTriad().has_value());
        }

        beginTest ("note-off of a silent pitch is safe");
        {
            ChordDetector d;
            d.noteOn (60);
            d.noteOn (64);
            d.noteOn (67);
            d.noteOff (70); // never sounded
            d.noteOff (60);
            d.noteOff (60); // extra off, must not go negative
            expect (! d.currentTriad().has_value());
            d.noteOn (60);
            const auto t2 = d.currentTriad();
            expect (t2.has_value());
            expectEquals (t2->rootPc, 0);
        }

        beginTest ("reset clears all notes");
        {
            ChordDetector d;
            d.noteOn (60);
            d.noteOn (64);
            d.noteOn (67);
            d.reset();
            expect (! d.currentTriad().has_value());
        }
    }
};

ChordDetectorTests chordDetectorTests;
}
