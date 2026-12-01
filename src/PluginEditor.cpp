#include "PluginEditor.h"

TonnetzAudioProcessorEditor::TonnetzAudioProcessorEditor (TonnetzAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setName ("Tonnetz Companion");
    setSize (900, 600);
    setResizable (true, true);
    setResizeLimits (600, 400, 1600, 1000);

    selectedLabel.setText ("Selected: none", juce::dontSendNotification);
    selectedLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    selectedLabel.setFont (juce::Font (juce::FontOptions (14.0f)));
    selectedLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (selectedLabel);

    currentLabel.setText ("Current: C major (preview)", juce::dontSendNotification);
    currentLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    currentLabel.setFont (juce::Font (juce::FontOptions (14.0f)));
    currentLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (currentLabel);

    grid.onSelectionChanged = [this] (const tonnetz::Triangle& triangle)
    {
        selectedLabel.setText ("Selected: " + chordName (triangle), juce::dontSendNotification);
    };
    addAndMakeVisible (grid);
}

TonnetzAudioProcessorEditor::~TonnetzAudioProcessorEditor() = default;

void TonnetzAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1a1a));

    g.setColour (juce::Colour (0xff222222));
    g.fillRect (getLocalBounds().removeFromTop (36));
}

void TonnetzAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto bar = area.removeFromTop (36).reduced (12, 0);

    selectedLabel.setBounds (bar.removeFromLeft (bar.getWidth() / 2));
    currentLabel.setBounds (bar);

    grid.setBounds (area);
}
