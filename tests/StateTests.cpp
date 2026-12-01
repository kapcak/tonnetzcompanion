#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>

#include <array>
#include <cstdint>

#include "MidiExport.h"
#include "PluginProcessor.h"

namespace
{
class StateTests : public juce::UnitTest
{
public:
    StateTests() : juce::UnitTest ("State", "Tonnetz") {}

    void runTest() override
    {
        beginTest ("beatsForChoiceIndex maps every choice");
        const std::array<double, 7> expected { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };

        for (int index = 0; index < static_cast<int> (expected.size()); ++index)
            expectEquals (tonnetz::beatsForChoiceIndex (index), expected[static_cast<std::size_t> (index)]);

        beginTest ("APVTS state round-trips the chord length choice");
        {
            TonnetzAudioProcessor first;
            auto* choice = dynamic_cast<juce::AudioParameterChoice*> (
                first.getValueTreeState().getParameter (tonnetz::chordLengthParamId));
            expect (choice != nullptr);

            if (choice != nullptr)
                choice->setValueNotifyingHost (choice->convertTo0to1 (1.0f));

            juce::MemoryBlock state;
            first.getStateInformation (state);
            expect (state.getSize() > 0);

            TonnetzAudioProcessor second;
            second.setStateInformation (state.getData(), static_cast<int> (state.getSize()));

            const auto* raw = second.getValueTreeState()
                                  .getRawParameterValue (tonnetz::chordLengthParamId);
            expect (raw != nullptr);

            if (raw != nullptr)
                expectEquals (static_cast<int> (raw->load()), 1);
        }

        beginTest ("preview sound parameter has eight choices and defaults to Sine");
        {
            TonnetzAudioProcessor processor;
            auto* sound = dynamic_cast<juce::AudioParameterChoice*> (
                processor.getValueTreeState().getParameter (tonnetz::previewSoundParamId));
            expect (sound != nullptr);

            if (sound != nullptr)
            {
                expectEquals (sound->choices.size(), 8);
                expectEquals (sound->getIndex(), tonnetz::defaultPreviewSoundIndex);
            }
        }

        beginTest ("APVTS state round-trips the preview sound choice");
        {
            TonnetzAudioProcessor first;
            auto* sound = dynamic_cast<juce::AudioParameterChoice*> (
                first.getValueTreeState().getParameter (tonnetz::previewSoundParamId));
            expect (sound != nullptr);

            if (sound != nullptr)
                sound->setValueNotifyingHost (sound->convertTo0to1 (3.0f));

            juce::MemoryBlock state;
            first.getStateInformation (state);

            TonnetzAudioProcessor second;
            second.setStateInformation (state.getData(), static_cast<int> (state.getSize()));

            if (const auto* raw = second.getValueTreeState()
                                      .getRawParameterValue (tonnetz::previewSoundParamId))
                expectEquals (static_cast<int> (raw->load()), 3);
        }

        beginTest ("garbage state data is ignored without crashing");
        {
            TonnetzAudioProcessor processor;
            const std::uint8_t garbage[] = { 0x12, 0x34, 0x56 };

            processor.setStateInformation (garbage, static_cast<int> (sizeof (garbage)));
            processor.setStateInformation (nullptr, 0);
            processor.setStateInformation (nullptr, 32);

            const auto* raw = processor.getValueTreeState()
                                  .getRawParameterValue (tonnetz::chordLengthParamId);
            expect (raw != nullptr);

            if (raw != nullptr)
                expectEquals (static_cast<int> (raw->load()), tonnetz::defaultChordLengthIndex);
        }
    }
};

StateTests stateTests;
}
