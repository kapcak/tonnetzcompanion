#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "TonnetzGrid.h"

class TonnetzAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit TonnetzAudioProcessorEditor (TonnetzAudioProcessor&);
    ~TonnetzAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    TonnetzAudioProcessor& processorRef;

    TonnetzGrid grid;
    juce::Label selectedLabel;
    juce::Label currentLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzAudioProcessorEditor)
};
