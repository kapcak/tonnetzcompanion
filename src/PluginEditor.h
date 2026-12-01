#pragma once

#include <functional>
#include <memory>
#include <optional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "TonnetzGrid.h"

class ExportDragHandle : public juce::Component
{
public:
    ExportDragHandle();

    void setAvailable (bool shouldBeAvailable);

    std::function<juce::String()> makeDragUrl;
    std::function<juce::Image()> makeDragImage;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    bool available = false;
    bool dragStarted = false;
};

class TonnetzAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer,
                                    public juce::DragAndDropContainer
{
public:
    explicit TonnetzAudioProcessorEditor (TonnetzAudioProcessor&);
    ~TonnetzAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&,
                                               juce::StringArray& files,
                                               bool& canMoveFiles) override;

private:
    void timerCallback() override;

    std::optional<tonnetz::Triangle> exportTarget() const;
    juce::String exportFileName (const tonnetz::Triangle&) const;
    juce::String prepareDragUrl();
    juce::Image makeDragImage() const;
    void updateExportControls();
    void saveChord();
    int lengthChoiceIndex() const;
    double chordLengthBeats() const;

    TonnetzAudioProcessor& processorRef;

    TonnetzGrid grid;
    juce::Label selectedLabel;
    juce::Label currentLabel;

    juce::ComboBox lengthCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lengthAttachment;
    juce::ComboBox soundCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> soundAttachment;
    ExportDragHandle dragHandle;
    juce::TextButton saveButton { "Save .mid..." };

    std::unique_ptr<juce::FileChooser> fileChooser;

    std::optional<tonnetz::Triangle> currentTriangle;

    std::uint16_t lastPackedTriad = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzAudioProcessorEditor)
};
