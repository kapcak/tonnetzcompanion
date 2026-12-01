#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "Progression.h"
#include "TonnetzGrid.h"

class TonnetzLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TonnetzLookAndFeel();

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;
};

class HoverComboBox : public juce::ComboBox
{
public:
    void mouseEnter (const juce::MouseEvent& event) override
    {
        juce::ComboBox::mouseEnter (event);
        repaint();
    }

    void mouseExit (const juce::MouseEvent& event) override
    {
        juce::ComboBox::mouseExit (event);
        repaint();
    }
};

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
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    bool available = false;
    bool dragStarted = false;
};

class HistoryField : public juce::Component
{
public:
    struct Entry
    {
        juce::String label;
        bool accent = false;
    };

    void setEntries (std::vector<Entry> newEntries, juce::String newSeparator, int newCap);

    void paint (juce::Graphics&) override;

private:
    std::vector<Entry> entries;
    juce::String separator;
    int cap = 0;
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
    struct GroupLayout
    {
        juce::Rectangle<int> label;
        juce::Rectangle<int> control;
        int dividerX = 0;
        int dividerTop = 0;
        int dividerBottom = 0;
        bool showDivider = false;
    };

    void timerCallback() override;

    std::optional<tonnetz::Triangle> exportTarget() const;
    juce::String exportFileName (const tonnetz::Triangle&) const;
    juce::String prepareDragUrl();
    juce::Image makeDragImage() const;
    void updateExportControls();
    void saveChord();
    int lengthChoiceIndex() const;
    double chordLengthBeats() const;
    void paintStatus (juce::Graphics&, juce::Rectangle<int> area) const;
    void paintProgressionRows (juce::Graphics&) const;
    std::vector<tonnetz::TrailStep> buildTrail (const tonnetz::Progression&);
    void refreshProgressionUi();
    void updateProgressionControls();

    TonnetzAudioProcessor& processorRef;

    TonnetzLookAndFeel lookAndFeel;
    TonnetzGrid grid;

    juce::String selectedText { "none" };
    juce::String currentText;

    HoverComboBox lengthCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lengthAttachment;
    HoverComboBox soundCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> soundAttachment;
    ExportDragHandle dragHandle;
    juce::TextButton saveButton;

    struct TrackerRow
    {
        juce::Rectangle<int> label;
        juce::Colour colour;
        juce::String name;
    };

    HistoryField liveChordsField;
    HistoryField liveTransformsField;
    HistoryField manualChordsField;
    HistoryField manualTransformsField;
    juce::TextButton liveResetButton;
    juce::TextButton manualUndoButton;
    juce::TextButton manualResetButton;

    tonnetz::Progression liveProgression;
    tonnetz::Progression manualProgression;
    std::optional<tonnetz::Triad> lastLiveTriad;

    std::vector<GroupLayout> groupLayouts;
    std::vector<TrackerRow> trackerRows;
    juce::Rectangle<int> statusArea;

    std::unique_ptr<juce::FileChooser> fileChooser;

    std::optional<tonnetz::Triangle> currentTriangle;

    std::uint16_t lastPackedTriad = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzAudioProcessorEditor)
};
