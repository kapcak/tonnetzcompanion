#include "PluginEditor.h"

#include <cmath>

#include "MidiExport.h"
#include "TriadState.h"
#include "UiHelpers.h"
#include "UiTheme.h"

namespace
{
juce::String beatsTag (double beats)
{
    if (beats == std::floor (beats))
        return juce::String (static_cast<int> (beats));

    return juce::String (beats, 2).trimCharactersAtEnd ("0");
}

const char* const groupLabels[] = { "LENGTH", "SOUND", "EXPORT", "FILE" };
}

TonnetzLookAndFeel::TonnetzLookAndFeel()
{
    setColourScheme (getDarkColourScheme());

    setColour (juce::PopupMenu::backgroundColourId, tonnetz::theme::panel);
    setColour (juce::PopupMenu::textColourId, tonnetz::theme::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, tonnetz::theme::hover);
    setColour (juce::PopupMenu::highlightedTextColourId, tonnetz::theme::text);
    setColour (juce::Label::textColourId, tonnetz::theme::text);
}

void TonnetzLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.5f, 0.5f,
                                                static_cast<float> (width) - 1.0f,
                                                static_cast<float> (height) - 1.0f);

    g.setColour (tonnetz::theme::surface);
    g.fillRoundedRectangle (bounds, 10.0f);

    if (box.isMouseOver())
    {
        g.setColour (tonnetz::theme::stateLayer);
        g.fillRoundedRectangle (bounds, 10.0f);
    }

    g.setColour (box.isMouseOver() ? tonnetz::theme::border : tonnetz::theme::hairline);
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);

    const auto cx = static_cast<float> (width) - 18.0f;
    const auto cy = static_cast<float> (height) * 0.5f;

    juce::Path chevron;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.0f);
    chevron.lineTo (cx, cy + 3.0f);
    chevron.lineTo (cx + 4.0f, cy - 2.0f);

    g.setColour (tonnetz::theme::muted);
    g.strokePath (chevron, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
}

void TonnetzLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (14, 0, juce::jmax (0, box.getWidth() - 44), box.getHeight());
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

juce::Font TonnetzLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 13.0f);
}

juce::Font TonnetzLookAndFeel::getPopupMenuFont()
{
    return tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 13.0f);
}

void TonnetzLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                               const juce::Colour&,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);

    g.setColour (tonnetz::theme::surface);
    g.fillRoundedRectangle (bounds, 10.0f);

    if ((shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown) && button.isEnabled())
    {
        g.setColour (tonnetz::theme::stateLayer);
        g.fillRoundedRectangle (bounds, 10.0f);
    }

    g.setColour (shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown
                     ? tonnetz::theme::border
                     : tonnetz::theme::hairline);
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);
}

void TonnetzLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button,
                                         bool, bool)
{
    const auto colour = button.isEnabled() ? tonnetz::theme::text : tonnetz::theme::muted;
    auto area = button.getLocalBounds().toFloat();
    const auto content = button.getButtonText();
    const auto newline = content.indexOfChar ('\n');

    if (newline < 0)
    {
        tonnetz::theme::drawTracked (g, content,
                                     tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 12.5f),
                                     colour, 0.4f, area, juce::Justification::centred);
        return;
    }

    auto microArea = area.removeFromTop (area.getHeight() * 0.5f);
    const auto microColour = button.isEnabled() ? tonnetz::theme::faint : tonnetz::theme::muted;

    tonnetz::theme::drawTracked (g, content.substring (0, newline),
                                 tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, 9.0f),
                                 microColour, tonnetz::theme::trackingMicro, microArea,
                                 juce::Justification::centred);
    tonnetz::theme::drawTracked (g, content.substring (newline + 1),
                                 tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 12.5f),
                                 colour, 0.4f, area, juce::Justification::centred);
}

ExportDragHandle::ExportDragHandle()
{
    setMouseCursor (juce::MouseCursor::NormalCursor);
}

void ExportDragHandle::setAvailable (bool shouldBeAvailable)
{
    if (available == shouldBeAvailable)
        return;

    available = shouldBeAvailable;
    setMouseCursor (available ? juce::MouseCursor::DraggingHandCursor
                              : juce::MouseCursor::NormalCursor);
    repaint();
}

void ExportDragHandle::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    const bool hot = available && isMouseOver();

    g.setColour (tonnetz::theme::surface);
    g.fillRoundedRectangle (bounds, 10.0f);

    juce::Path outline;
    outline.addRoundedRectangle (bounds, 10.0f);

    const float dashes[] = { 4.0f, 3.0f };
    juce::Path dashed;
    juce::PathStrokeType (1.0f).createDashedStroke (dashed, outline, dashes, 2);

    g.setColour (hot ? tonnetz::theme::accent : tonnetz::theme::border);
    g.strokePath (dashed, juce::PathStrokeType (1.0f));

    auto inner = getLocalBounds().toFloat().reduced (6.0f);
    auto microArea = inner.removeFromTop (inner.getHeight() * 0.5f);

    const auto microColour = ! available ? tonnetz::theme::faint
                                         : (hot ? tonnetz::theme::text : tonnetz::theme::faint);
    const auto mainColour = ! available ? tonnetz::theme::faint
                                        : (hot ? tonnetz::theme::text : tonnetz::theme::muted);

    tonnetz::theme::drawTracked (g, juce::String::fromUTF8 ("\xe2\xa4\xb3 DRAG"),
                                 tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, 9.0f),
                                 microColour, tonnetz::theme::trackingMicro, microArea,
                                 juce::Justification::centred);

    tonnetz::theme::drawTracked (g, "to DAW",
                                 tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 12.5f),
                                 mainColour, 0.4f, inner, juce::Justification::centred);
}

void ExportDragHandle::mouseDown (const juce::MouseEvent&)
{
    dragStarted = false;
}

void ExportDragHandle::mouseDrag (const juce::MouseEvent& event)
{
    if (! available || dragStarted || event.getDistanceFromDragStart() < 6)
        return;

    if (makeDragUrl == nullptr)
        return;

    const auto url = makeDragUrl();
    if (url.isEmpty())
        return;

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
    {
        dragStarted = true;
        const auto image = makeDragImage != nullptr ? makeDragImage() : juce::Image();
        container->startDragging (url, this, juce::ScaledImage (image), true);
    }
}

void ExportDragHandle::mouseUp (const juce::MouseEvent&)
{
    dragStarted = false;
}

void ExportDragHandle::mouseEnter (const juce::MouseEvent&)
{
    repaint();
}

void ExportDragHandle::mouseExit (const juce::MouseEvent&)
{
    repaint();
}

TonnetzAudioProcessorEditor::TonnetzAudioProcessorEditor (TonnetzAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setName ("Tonnetz Companion");
    setSize (900, 600);
    setResizable (true, true);
    setResizeLimits (600, 400, 1600, 1000);

    setLookAndFeel (&lookAndFeel);

    tonnetz::populateComboBox (
        lengthCombo,
        processorRef.getValueTreeState()
            .getParameter (tonnetz::chordLengthParamId)
            ->getAllValueStrings());

    lengthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processorRef.getValueTreeState(), tonnetz::chordLengthParamId, lengthCombo);
    lengthCombo.setColour (juce::ComboBox::textColourId, tonnetz::theme::text);
    lengthCombo.setColour (juce::ComboBox::backgroundColourId, tonnetz::theme::surface);
    lengthCombo.setColour (juce::ComboBox::outlineColourId, tonnetz::theme::hairline);
    lengthCombo.setColour (juce::ComboBox::arrowColourId, tonnetz::theme::muted);
    addAndMakeVisible (lengthCombo);

    tonnetz::populateComboBox (
        soundCombo,
        processorRef.getValueTreeState()
            .getParameter (tonnetz::previewSoundParamId)
            ->getAllValueStrings());

    soundAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processorRef.getValueTreeState(), tonnetz::previewSoundParamId, soundCombo);
    soundCombo.setColour (juce::ComboBox::textColourId, tonnetz::theme::text);
    soundCombo.setColour (juce::ComboBox::backgroundColourId, tonnetz::theme::surface);
    soundCombo.setColour (juce::ComboBox::outlineColourId, tonnetz::theme::hairline);
    soundCombo.setColour (juce::ComboBox::arrowColourId, tonnetz::theme::muted);
    addAndMakeVisible (soundCombo);

    dragHandle.makeDragUrl = [this] { return prepareDragUrl(); };
    dragHandle.makeDragImage = [this] { return makeDragImage(); };
    addAndMakeVisible (dragHandle);

    saveButton.setButtonText (juce::String::fromUTF8 ("SAVE\n.mid\xe2\x80\xa6"));
    saveButton.onClick = [this] { saveChord(); };
    addAndMakeVisible (saveButton);

    grid.onSelectionChanged = [this] (const tonnetz::Triangle& triangle)
    {
        selectedText = chordName (triangle);
        processorRef.triggerPreview (tonnetz::chordPitches (triangle));
        updateExportControls();
        repaint (statusArea);
    };
    grid.onViewChanged = [this] { processorRef.setViewState (grid.getViewState()); };
    addAndMakeVisible (grid);

    grid.setViewState (processorRef.getViewState());

    if (const auto selected = grid.getSelected())
        selectedText = chordName (*selected);

    updateExportControls();

    startTimerHz (30);
}

TonnetzAudioProcessorEditor::~TonnetzAudioProcessorEditor()
{
    processorRef.setViewState (grid.getViewState());
    setLookAndFeel (nullptr);
}

int TonnetzAudioProcessorEditor::lengthChoiceIndex() const
{
    if (const auto* value = processorRef.getValueTreeState()
                                .getRawParameterValue (tonnetz::chordLengthParamId))
        return static_cast<int> (std::lround (value->load()));

    return tonnetz::defaultChordLengthIndex;
}

double TonnetzAudioProcessorEditor::chordLengthBeats() const
{
    return tonnetz::beatsForChoiceIndex (lengthChoiceIndex());
}

void TonnetzAudioProcessorEditor::timerCallback()
{
    const auto packed = processorRef.getPackedTriad();
    if (packed == lastPackedTriad)
        return;

    lastPackedTriad = packed;
    const auto state = tonnetz::unpackTriad (packed);

    if (state.active)
    {
        const auto triangle = tonnetz::triangleForTriad (state.rootPc, state.mode);
        currentTriangle = triangle;
        grid.setCurrent (triangle);
        currentText = chordName (triangle);
    }
    else
    {
        currentTriangle = std::nullopt;
        grid.setCurrent (std::nullopt);
        currentText = {};
    }

    updateExportControls();
    repaint (statusArea);
}

std::optional<tonnetz::Triangle> TonnetzAudioProcessorEditor::exportTarget() const
{
    if (const auto selected = grid.getSelected())
        return selected;

    return currentTriangle;
}

juce::String TonnetzAudioProcessorEditor::exportFileName (const tonnetz::Triangle& triangle) const
{
    return "TonnetzCompanion_" + chordShortName (triangle) + "_" + beatsTag (chordLengthBeats())
           + "b.mid";
}

juce::String TonnetzAudioProcessorEditor::prepareDragUrl()
{
    const auto target = exportTarget();
    if (! target.has_value())
        return {};

    const auto bytes = tonnetz::buildChordSmf (tonnetz::chordPitches (*target), chordLengthBeats());
    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile (exportFileName (*target));

    if (! tonnetz::writeChordSmfFile (file, bytes))
        return {};

    return juce::URL (file).toString (true);
}

juce::Image TonnetzAudioProcessorEditor::makeDragImage() const
{
    juce::Image image (juce::Image::ARGB, 160, 48, true);
    juce::Graphics g (image);

    g.setColour (tonnetz::theme::panel);
    g.fillRoundedRectangle (image.getBounds().toFloat(), 8.0f);

    if (const auto target = exportTarget())
    {
        g.setColour (tonnetz::theme::text);
        g.setFont (tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, 16.0f));
        g.drawText (chordName (*target), juce::Rectangle<int> (10, 5, 140, 22),
                    juce::Justification::centredLeft);

        g.setColour (tonnetz::theme::muted);
        g.setFont (tonnetz::theme::fontFor (tonnetz::theme::Weight::Regular, 12.0f));
        const auto beats = chordLengthBeats();
        g.drawText (beatsTag (beats) + " beat" + (beats == 1.0 ? "" : "s"),
                    juce::Rectangle<int> (10, 25, 140, 18), juce::Justification::centredLeft);
    }

    return image;
}

void TonnetzAudioProcessorEditor::updateExportControls()
{
    const bool hasTarget = exportTarget().has_value();
    dragHandle.setAvailable (hasTarget);
    saveButton.setEnabled (hasTarget);
}

void TonnetzAudioProcessorEditor::saveChord()
{
    const auto target = exportTarget();
    if (! target.has_value())
        return;

    const auto bytes = tonnetz::buildChordSmf (tonnetz::chordPitches (*target), chordLengthBeats());
    const auto initialFile = juce::File::getSpecialLocation (juce::File::userDesktopDirectory)
                                 .getChildFile (exportFileName (*target));

    fileChooser = std::make_unique<juce::FileChooser> ("Save chord as MIDI", initialFile, "*.mid");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [bytes] (const juce::FileChooser& chooser)
                              {
                                  const auto file = chooser.getResult();

                                  if (file != juce::File())
                                      tonnetz::writeChordSmfFile (file, bytes);
                              });
}

bool TonnetzAudioProcessorEditor::shouldDropFilesWhenDraggedExternally (
    const juce::DragAndDropTarget::SourceDetails& details,
    juce::StringArray& files,
    bool& canMoveFiles)
{
    const auto file = juce::URL (details.description.toString()).getLocalFile();

    if (! file.existsAsFile())
        return false;

    files.add (file.getFullPathName());
    canMoveFiles = false;
    return true;
}

void TonnetzAudioProcessorEditor::paintStatus (juce::Graphics& g, juce::Rectangle<int> area) const
{
    const auto microFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold,
                                                     tonnetz::theme::microHeight);
    const auto valueFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold,
                                                     tonnetz::theme::valueHeight);
    const auto unitFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::Regular, 11.0f);

    const auto x = static_cast<float> (area.getX() + tonnetz::theme::sidePadding);
    const auto microTop = static_cast<float> (area.getY() + tonnetz::theme::statusPadTop);
    const auto valueTop = microTop + tonnetz::theme::microHeight + 3.0f;

    const juce::Rectangle<float> microRect { x, microTop, 200.0f, tonnetz::theme::microHeight + 4.0f };
    const juce::Rectangle<float> valueRect { x, valueTop, 320.0f, tonnetz::theme::valueHeight + 6.0f };

    tonnetz::theme::drawTracked (g, "SELECTED", microFont, tonnetz::theme::faint,
                                 tonnetz::theme::trackingMicro, microRect,
                                 juce::Justification::centredLeft);
    tonnetz::theme::drawTracked (g, selectedText, valueFont, tonnetz::theme::text,
                                 tonnetz::theme::trackingValue, valueRect,
                                 juce::Justification::centredLeft);

    const auto secondX = x
                         + tonnetz::theme::trackedWidth (selectedText, valueFont,
                                                         tonnetz::theme::trackingValue)
                         + static_cast<float> (tonnetz::theme::statusGap);

    tonnetz::theme::drawTracked (g, "CURRENT", microFont, tonnetz::theme::faint,
                                 tonnetz::theme::trackingMicro,
                                 microRect.withX (secondX), juce::Justification::centredLeft);

    const auto currentValue = currentText.isEmpty() ? juce::String::fromUTF8 ("\xe2\x80\x94")
                                                    : currentText;
    tonnetz::theme::drawTracked (g, currentValue, valueFont, tonnetz::theme::accent,
                                 tonnetz::theme::trackingValue, valueRect.withX (secondX),
                                 juce::Justification::centredLeft);

    if (! currentText.isEmpty())
    {
        const auto suffixX = secondX
                             + tonnetz::theme::trackedWidth (currentText, valueFont,
                                                             tonnetz::theme::trackingValue)
                             + 6.0f;
        tonnetz::theme::drawTracked (g, juce::String::fromUTF8 ("\xc2\xb7 live"), unitFont,
                                     tonnetz::theme::muted, 0.5f,
                                     valueRect.withX (suffixX),
                                     juce::Justification::centredLeft);
    }
}

void TonnetzAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (tonnetz::theme::bg);

    const auto titleBar = getLocalBounds().removeFromTop (
        juce::roundToInt (tonnetz::theme::titleBarHeight));

    g.setColour (tonnetz::theme::panel);
    g.fillRect (titleBar);
    g.setColour (tonnetz::theme::hairline);
    g.fillRect (titleBar.getX(), titleBar.getBottom() - 1, titleBar.getWidth(), 1);

    const auto wordmarkFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::Bold, 12.0f);
    const auto wordmarkThinFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::Regular, 12.0f);
    const auto wordmarkWidth = tonnetz::theme::trackedWidth ("TONNETZ", wordmarkFont,
                                                             tonnetz::theme::trackingWordmark);
    const auto wordmarkX = static_cast<float> (tonnetz::theme::sidePadding);

    tonnetz::theme::drawTracked (g, "TONNETZ", wordmarkFont, tonnetz::theme::text,
                                 tonnetz::theme::trackingWordmark,
                                 { wordmarkX, 0.0f, wordmarkWidth + 12.0f,
                                   tonnetz::theme::titleBarHeight },
                                 juce::Justification::centredLeft);
    tonnetz::theme::drawTracked (g, "COMPANION", wordmarkThinFont, tonnetz::theme::muted,
                                 tonnetz::theme::trackingWordmark,
                                 { wordmarkX + wordmarkWidth + 4.0f, 0.0f, 260.0f,
                                   tonnetz::theme::titleBarHeight },
                                 juce::Justification::centredLeft);

    const auto dotY = tonnetz::theme::titleBarHeight * 0.5f - 4.0f;
    for (int i = 0; i < 3; ++i)
    {
        const auto dotX = static_cast<float> (getWidth() - tonnetz::theme::sidePadding)
                          - 8.0f - static_cast<float> (i) * 16.0f;
        g.setColour (tonnetz::theme::border);
        g.fillEllipse (dotX, dotY, 8.0f, 8.0f);
    }

    paintStatus (g, statusArea);

    const auto labelFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold,
                                                     tonnetz::theme::microHeight);

    for (size_t i = 0; i < groupLayouts.size(); ++i)
    {
        const auto& group = groupLayouts[i];

        tonnetz::theme::drawTracked (g, groupLabels[i], labelFont, tonnetz::theme::faint,
                                     tonnetz::theme::trackingMicro,
                                     group.label.toFloat(), juce::Justification::centredLeft);

        if (group.showDivider)
        {
            g.setColour (tonnetz::theme::hairline);
            g.fillRect (group.dividerX, group.dividerTop, 1,
                        group.dividerBottom - group.dividerTop);
        }
    }
}

void TonnetzAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (juce::roundToInt (tonnetz::theme::titleBarHeight));

    const int statusHeight = tonnetz::theme::statusPadTop
                             + juce::roundToInt (tonnetz::theme::microHeight + 3.0f
                                                 + tonnetz::theme::valueHeight)
                             + tonnetz::theme::statusPadBottom;
    statusArea = area.removeFromTop (statusHeight);

    struct GroupSpec
    {
        int width;
        juce::Component* control;
    };

    const GroupSpec specs[] = {
        { tonnetz::theme::minComboWidth, &lengthCombo },
        { tonnetz::theme::minComboWidth, &soundCombo },
        { tonnetz::theme::dragHandleWidth, &dragHandle },
        { tonnetz::theme::saveButtonWidth, &saveButton }
    };

    const int left = tonnetz::theme::sidePadding;
    const int right = getWidth() - tonnetz::theme::sidePadding;
    const int labelHeight = juce::roundToInt (tonnetz::theme::microHeight);

    int x = left;
    int y = area.getY() + tonnetz::theme::controlsPadTop;
    bool rowFirst = true;

    groupLayouts.clear();

    for (const auto& spec : specs)
    {
        int leftPad = rowFirst ? 0 : tonnetz::theme::groupPadX;
        int groupWidth = leftPad + spec.width + tonnetz::theme::groupPadX;

        if (! rowFirst && x + groupWidth > right)
        {
            x = left;
            y += labelHeight + tonnetz::theme::labelGap + tonnetz::theme::controlHeight
                 + tonnetz::theme::rowGap;
            rowFirst = true;
            leftPad = 0;
            groupWidth = spec.width + tonnetz::theme::groupPadX;
        }

        GroupLayout group;
        group.showDivider = ! rowFirst;
        group.dividerX = x;
        group.dividerTop = y;
        group.dividerBottom = y + labelHeight + tonnetz::theme::labelGap
                              + tonnetz::theme::controlHeight;
        group.label = { x + leftPad, y, spec.width, labelHeight };
        group.control = { x + leftPad, y + labelHeight + tonnetz::theme::labelGap,
                          spec.width, tonnetz::theme::controlHeight };
        groupLayouts.push_back (group);

        spec.control->setBounds (group.control);
        x += groupWidth;
        rowFirst = false;
    }

    const int gridTop = y + labelHeight + tonnetz::theme::labelGap
                        + tonnetz::theme::controlHeight + tonnetz::theme::controlsPadBottom;

    grid.setBounds (area.withTop (gridTop));
}
