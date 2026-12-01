#include "PluginEditor.h"

#include <cmath>

#include "MidiExport.h"
#include "TriadState.h"

namespace
{
struct LengthOption
{
    const char* label;
    double beats;
};

const LengthOption lengthOptions[] = {
    { "1/4 beat", 0.25 },
    { "1/2 beat", 0.5 },
    { "1 beat", 1.0 },
    { "2 beats", 2.0 },
    { "4 beats", 4.0 },
    { "8 beats", 8.0 },
    { "16 beats", 16.0 },
};

juce::String beatsTag (double beats)
{
    if (beats == std::floor (beats))
        return juce::String (static_cast<int> (beats));

    return juce::String (beats, 2).trimCharactersAtEnd ("0");
}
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
    const auto bounds = getLocalBounds().toFloat().reduced (1.0f);

    g.setColour (juce::Colour (0xff2f2f2f));
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (juce::Colour (0xff6a6a6a));
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

    g.setColour (juce::Colours::white.withAlpha (available ? 1.0f : 0.5f));
    g.setFont (juce::Font (juce::FontOptions (14.0f)));
    g.drawText (available ? juce::String::fromUTF8 ("\xe2\xa4\xb3 drag to DAW")
                          : juce::String ("select a chord"),
                getLocalBounds(), juce::Justification::centred);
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

    currentLabel.setText (juce::String::fromUTF8 ("Current: \xe2\x80\x94"), juce::dontSendNotification);
    currentLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    currentLabel.setFont (juce::Font (juce::FontOptions (14.0f)));
    currentLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (currentLabel);

    for (int i = 0; i < juce::numElementsInArray (lengthOptions); ++i)
        lengthCombo.addItem (lengthOptions[i].label, i + 1);

    lengthCombo.setSelectedId (5, juce::dontSendNotification); // 4 beats
    lengthCombo.onChange = [this]
    {
        const auto index = lengthCombo.getSelectedId() - 1;

        if (index >= 0 && index < juce::numElementsInArray (lengthOptions))
            chordLengthBeats = lengthOptions[index].beats;
    };
    lengthCombo.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff2f2f2f));
    lengthCombo.setColour (juce::ComboBox::textColourId, juce::Colours::white);
    lengthCombo.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff6a6a6a));
    lengthCombo.setColour (juce::ComboBox::arrowColourId, juce::Colours::white);
    addAndMakeVisible (lengthCombo);

    dragHandle.makeDragUrl = [this] { return prepareDragUrl(); };
    dragHandle.makeDragImage = [this] { return makeDragImage(); };
    addAndMakeVisible (dragHandle);

    saveButton.onClick = [this] { saveChord(); };
    saveButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2f2f2f));
    saveButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible (saveButton);

    grid.onSelectionChanged = [this] (const tonnetz::Triangle& triangle)
    {
        selectedLabel.setText ("Selected: " + chordName (triangle), juce::dontSendNotification);
        updateExportControls();
    };
    addAndMakeVisible (grid);

    updateExportControls();

    startTimerHz (30);
}

TonnetzAudioProcessorEditor::~TonnetzAudioProcessorEditor() = default;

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
        currentLabel.setText ("Current: " + chordName (triangle), juce::dontSendNotification);
    }
    else
    {
        currentTriangle = std::nullopt;
        grid.setCurrent (std::nullopt);
        currentLabel.setText (juce::String::fromUTF8 ("Current: \xe2\x80\x94"),
                              juce::dontSendNotification);
    }

    updateExportControls();
}

std::optional<tonnetz::Triangle> TonnetzAudioProcessorEditor::exportTarget() const
{
    if (const auto selected = grid.getSelected())
        return selected;

    return currentTriangle;
}

juce::String TonnetzAudioProcessorEditor::exportFileName (const tonnetz::Triangle& triangle) const
{
    return "TonnetzCompanion_" + chordShortName (triangle) + "_" + beatsTag (chordLengthBeats)
           + "b.mid";
}

juce::String TonnetzAudioProcessorEditor::prepareDragUrl()
{
    const auto target = exportTarget();
    if (! target.has_value())
        return {};

    const auto bytes = tonnetz::buildChordSmf (tonnetz::chordPitches (*target), chordLengthBeats);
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

    g.setColour (juce::Colour (0xff202020));
    g.fillRoundedRectangle (image.getBounds().toFloat(), 6.0f);

    if (const auto target = exportTarget())
    {
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::FontOptions (16.0f)));
        g.drawText (chordName (*target), juce::Rectangle<int> (10, 5, 140, 22),
                    juce::Justification::centredLeft);

        g.setColour (juce::Colours::lightgrey);
        g.setFont (juce::Font (juce::FontOptions (12.0f)));
        g.drawText (beatsTag (chordLengthBeats) + " beat" + (chordLengthBeats == 1.0 ? "" : "s"),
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

    const auto bytes = tonnetz::buildChordSmf (tonnetz::chordPitches (*target), chordLengthBeats);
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

void TonnetzAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1a1a));

    g.setColour (juce::Colour (0xff222222));
    g.fillRect (getLocalBounds().removeFromTop (72));
}

void TonnetzAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto controls = area.removeFromTop (72);

    auto topRow = controls.removeFromTop (36).reduced (12, 0);
    selectedLabel.setBounds (topRow.removeFromLeft (topRow.getWidth() / 2));
    currentLabel.setBounds (topRow);

    auto bottomRow = controls.reduced (12, 4);
    lengthCombo.setBounds (bottomRow.removeFromLeft (110));
    bottomRow.removeFromLeft (8);
    saveButton.setBounds (bottomRow.removeFromRight (110));
    bottomRow.removeFromRight (8);
    dragHandle.setBounds (bottomRow);

    grid.setBounds (area);
}
