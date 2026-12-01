#include "PluginEditor.h"

TonnetzAudioProcessorEditor::TonnetzAudioProcessorEditor (TonnetzAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setName ("Tonnetz Companion");
    setSize (900, 600);
    setResizable (true, true);
    setResizeLimits (600, 400, 1600, 1000);
}

TonnetzAudioProcessorEditor::~TonnetzAudioProcessorEditor() = default;

void TonnetzAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1a1a));
}

void TonnetzAudioProcessorEditor::resized()
{
}
