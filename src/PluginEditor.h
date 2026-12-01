#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "Progression.h"
#include "TonnetzGrid.h"
#include "UiTheme.h"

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

class MicroButton : public juce::TextButton
{
public:
    using juce::TextButton::TextButton;

    void paintButton (juce::Graphics&, bool shouldDrawButtonAsHighlighted,
                      bool shouldDrawButtonAsDown) override;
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

    void setEntries (std::vector<Entry> newEntries, juce::String newSeparator, int newCap,
                     bool appended = false);
    void tickScroll();
    void scrollToIndex (int index);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> valuesView() const;
    juce::Rectangle<float> pillBounds() const;
    float maxOffset() const;
    void rebuildLayout();

    std::vector<Entry> entries;
    std::vector<float> chipWidths;
    juce::String separator;
    int cap = 0;
    float contentWidth = 0.0f;

    float scrollOffset = 0.0f;
    float scrollTarget = 0.0f;
    bool following = true;
    int newCount = 0;
};

class HelpOverlay : public juce::Component
{
public:
    HelpOverlay();

    std::function<void()> onClose;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Body : public juce::Component
    {
        struct Item
        {
            juce::String text;
            bool heading = false;
            float top = 0.0f;
            float height = 0.0f;
        };

        void paint (juce::Graphics&) override;

        std::vector<Item> items;
        int contentHeight = 0;
    };

    class XButton : public juce::Button
    {
    public:
        XButton();
        void paintButton (juce::Graphics&, bool, bool) override;
    };

    Body body;
    juce::Viewport viewport;
    XButton closeButton;
    juce::Rectangle<int> panelArea;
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
    bool keyPressed (const juce::KeyPress&) override;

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
    std::vector<tonnetz::TrailStep> buildTrail();
    void refreshProgressionUi (bool appended = false);
    void updateProgressionControls();
    void applySelectedPreset();
    void tickTransport();
    void advancePlayStep();
    void stopTransport();
    void updateTransportButton();

    TonnetzAudioProcessor& processorRef;

    TonnetzLookAndFeel lookAndFeel;
    TonnetzGrid grid;

    juce::String selectedText { "none" };
    juce::String currentText;

    HoverComboBox lengthCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lengthAttachment;
    HoverComboBox soundCombo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> soundAttachment;
    HoverComboBox presetCombo;
    HoverComboBox rootCombo;
    ExportDragHandle dragHandle;
    juce::TextButton saveButton;
    juce::TextButton transportButton;
    MicroButton helpButton;
    HelpOverlay helpOverlay;
    bool helpOpen = false;

    HistoryField chordsField;
    HistoryField transformsField;
    juce::TextButton undoButton;
    juce::TextButton resetButton;

    tonnetz::Progression progression;
    std::optional<tonnetz::Triad> lastLiveTriad;

    std::vector<tonnetz::TrailStep> trailSteps;
    bool playing = false;
    int playStepIndex = -1;
    double beatAccumulator = 0.0;
    double lastTransportMs = 0.0;

    std::vector<GroupLayout> groupLayouts;
    juce::Rectangle<int> statusArea;
    juce::Rectangle<int> progressionLabelArea;

    std::unique_ptr<juce::FileChooser> fileChooser;

    std::optional<tonnetz::Triangle> currentTriangle;

    std::uint16_t lastPackedTriad = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzAudioProcessorEditor)
};
