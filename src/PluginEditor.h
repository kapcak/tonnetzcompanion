#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "TonnetzGrid.h"

class TonnetzAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit TonnetzAudioProcessorEditor (TonnetzAudioProcessor&);
    ~TonnetzAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    TonnetzAudioProcessor& processorRef;

    TonnetzGrid grid;
    juce::Label selectedLabel;
    juce::Label currentLabel;

    std::uint16_t lastPackedTriad = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzAudioProcessorEditor)
};
