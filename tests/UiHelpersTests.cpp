#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "UiHelpers.h"

namespace
{
class UiHelpersTests : public juce::UnitTest
{
public:
    UiHelpersTests() : juce::UnitTest ("UiHelpers", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("populateComboBox adds items with ids 1..N");
        {
            juce::ComboBox box;
            tonnetz::populateComboBox (box, { "a", "b", "c" });

            expectEquals (box.getNumItems(), 3);
            expectEquals (box.getItemId (0), 1);
            expectEquals (box.getItemId (1), 2);
            expectEquals (box.getItemId (2), 3);
            expectEquals (box.getItemText (2), juce::String ("c"));
        }

        beginTest ("re-populating clears the previous items");
        {
            juce::ComboBox box;
            tonnetz::populateComboBox (box, { "a", "b", "c" });
            tonnetz::populateComboBox (box, { "x" });

            expectEquals (box.getNumItems(), 1);
            expectEquals (box.getItemText (0), juce::String ("x"));
        }

        beginTest ("choice parameter labels feed the combo box");
        {
            const juce::StringArray choices { "one", "two", "three", "four", "five", "six", "seven" };
            const juce::AudioParameterChoice parameter { "test", "Test", choices, 0 };

            juce::ComboBox box;
            tonnetz::populateComboBox (box, parameter.getAllValueStrings());

            expectEquals (box.getNumItems(), 7);

            for (int i = 0; i < choices.size(); ++i)
                expectEquals (box.getItemText (i), choices[i]);
        }
    }
};

UiHelpersTests uiHelpersTests;
}
