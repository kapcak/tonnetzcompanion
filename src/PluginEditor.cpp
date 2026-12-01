#include "PluginEditor.h"

#include <cmath>

#include "MidiExport.h"
#include "Presets.h"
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

const char* const groupLabels[] = { "PRESET", "ROOT", "TRANSPORT", "LENGTH", "SOUND", "EXPORT", "FILE" };

const char* const progressionNoteNames[] = { "C", "C#", "D", "D#", "E", "F",
                                             "F#", "G", "G#", "A", "A#", "B" };

juce::String triadLabel (const tonnetz::Triad& triad)
{
    return juce::String (progressionNoteNames[triad.rootPc])
           + (triad.mode == tonnetz::Mode::Major ? "" : "m");
}

juce::String relationText (tonnetz::Relation relation)
{
    switch (relation)
    {
        case tonnetz::Relation::P: return "P";
        case tonnetz::Relation::L: return "L";
        case tonnetz::Relation::R: return "R";
    }

    return "?";
}
}

namespace
{
constexpr float historyChipPadding = 5.0f;
constexpr float historyChipHeight = 20.0f;
constexpr float historySeparatorWidth = 10.0f;

juce::Font historyFont()
{
    return tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 10.5f);
}

constexpr int helpPanelWidth = 560;
constexpr int helpPanelHeight = 440;
constexpr int helpPadding = 26;
constexpr int helpHeaderHeight = 40;

const char* const helpText =
    "TONNETZ GRID\n"
    "  Up triangles = minor chords (blue), down = major (orange).\n"
    "  Nodes are notes; rows move by fifths, diagonals by thirds.\n"
    "  Click a triangle: selects it and plays a preview sound.\n"
    "\n"
    "STATUS\n"
    "  SELECTED - the last clicked chord (also the export source).\n"
    "  CURRENT - the chord detected from live MIDI on the track.\n"
    "\n"
    "PROGRESSION\n"
    "  Chord history and transformation tokens (32 each). Clicks and\n"
    "  live MIDI both feed it. Undo steps back; Reset clears.\n"
    "  Scroll with the mouse wheel; \">> N new\" jumps to the newest.\n"
    "\n"
    "PRESET / ROOT\n"
    "  Famous progressions (pop, film, games, J-pop). ROOT picks the\n"
    "  key; choosing a preset fills the progression and highlights\n"
    "  the path with arrows on the grid.\n"
    "\n"
    "TRANSPORT / LENGTH / SOUND\n"
    "  Play loops the progression through the preview synth at the\n"
    "  host tempo; LENGTH is the chord duration (beats), SOUND is\n"
    "  the preview timbre (8 presets).\n"
    "\n"
    "EXPORT / FILE\n"
    "  Drag the handle to drop the selected chord as a .mid clip\n"
    "  into the DAW, or use SAVE to write a .mid file.\n";

std::vector<juce::String> splitHelpLines (const juce::String& text)
{
    std::vector<juce::String> lines;
    juce::String current;

    for (int i = 0; i < text.length(); ++i)
    {
        const auto c = text[i];

        if (c == '\n')
        {
            lines.push_back (current);
            current.clear();
        }
        else
        {
            current += c;
        }
    }

    if (current.isNotEmpty())
        lines.push_back (current);

    return lines;
}

std::vector<juce::String> wrapHelpLine (const juce::String& text, const juce::Font& font,
                                        float tracking, float maxWidth)
{
    juce::StringArray words;
    words.addTokens (text, " ", "");
    words.removeEmptyStrings();

    std::vector<juce::String> lines;
    juce::String current;

    for (const auto& word : words)
    {
        const auto candidate = current.isEmpty() ? word : current + " " + word;

        if (current.isNotEmpty()
            && tonnetz::theme::trackedWidth (candidate, font, tracking) > maxWidth)
        {
            lines.push_back (current);
            current = word;
        }
        else
        {
            current = candidate;
        }
    }

    if (current.isNotEmpty())
        lines.push_back (current);

    return lines;
}
}

juce::Rectangle<float> HistoryField::valuesView() const
{
    const auto content = getLocalBounds().toFloat().reduced (10.0f, 5.0f);
    const auto font = historyFont();
    const auto counter = juce::String (static_cast<int> (entries.size())) + "/"
                         + juce::String (cap);
    const auto counterWidth = tonnetz::theme::trackedWidth (counter, font, 0.3f) + 6.0f;
    return content.withTrimmedRight (counterWidth);
}

float HistoryField::maxOffset() const
{
    const auto view = valuesView();
    if (view.getWidth() <= 0.0f)
        return 0.0f;

    return juce::jmax (0.0f, contentWidth - view.getWidth());
}

void HistoryField::rebuildLayout()
{
    chipWidths.clear();
    chipWidths.reserve (entries.size());

    const auto font = historyFont();
    contentWidth = 0.0f;

    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        const auto width = tonnetz::theme::trackedWidth (entries[i].label, font, 0.3f)
                           + historyChipPadding * 2.0f;
        chipWidths.push_back (width);
        contentWidth += width;

        if (i + 1 < entries.size())
            contentWidth += historySeparatorWidth;
    }
}

void HistoryField::setEntries (std::vector<Entry> newEntries, juce::String newSeparator,
                               int newCap, bool appended)
{
    const auto oldSize = entries.size();
    entries = std::move (newEntries);
    separator = std::move (newSeparator);
    cap = newCap;
    rebuildLayout();

    const auto tail = maxOffset();

    if (entries.empty())
    {
        following = true;
        scrollOffset = 0.0f;
        scrollTarget = 0.0f;
        newCount = 0;
        repaint();
        return;
    }

    if (! appended && entries.size() < oldSize)
    {
        scrollOffset = juce::jlimit (0.0f, tail, scrollOffset);
        scrollTarget = following ? tail : scrollOffset;
        newCount = juce::jmax (0, newCount - 1);
    }
    else if (appended)
    {
        if (following)
        {
            scrollTarget = tail;
            newCount = 0;
        }
        else
        {
            ++newCount;
            scrollTarget = scrollOffset;
        }
    }
    else
    {
        scrollOffset = juce::jlimit (0.0f, tail, scrollOffset);
        scrollTarget = following ? tail : scrollOffset;
    }

    repaint();
}

void HistoryField::resized()
{
    const auto tail = maxOffset();
    scrollOffset = juce::jlimit (0.0f, tail, scrollOffset);
    scrollTarget = following ? tail : juce::jlimit (0.0f, tail, scrollTarget);
    repaint();
}

void HistoryField::tickScroll()
{
    if (std::abs (scrollTarget - scrollOffset) < 0.5f)
        return;

    scrollOffset += (scrollTarget - scrollOffset) * 0.35f;

    if (std::abs (scrollTarget - scrollOffset) < 0.5f)
        scrollOffset = scrollTarget;

    repaint();
}

void HistoryField::scrollToIndex (int index)
{
    if (index < 0 || index >= static_cast<int> (entries.size()))
        return;

    const auto view = valuesView();
    if (contentWidth <= view.getWidth())
        return;

    float x = 0.0f;
    for (int i = 0; i < index; ++i)
        x += chipWidths[static_cast<std::size_t> (i)] + historySeparatorWidth;

    const auto centred = x + chipWidths[static_cast<std::size_t> (index)] * 0.5f
                         - view.getWidth() * 0.5f;

    following = false;
    newCount = 0;
    scrollTarget = juce::jlimit (0.0f, maxOffset(), centred);
    repaint();
}

void HistoryField::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    const auto tail = maxOffset();
    if (tail <= 0.0f)
        return;

    // Windows wheel notch is ~0.234 in JUCE units; scale to ~40 px per notch.
    const auto step = (wheel.deltaX + wheel.deltaY) * 170.0f;
    if (std::abs (step) < 0.01f)
        return;

    scrollOffset = juce::jlimit (0.0f, tail, scrollOffset - step);
    scrollTarget = scrollOffset;
    following = scrollOffset >= tail - 4.0f;

    if (following)
        newCount = 0;

    repaint();
}

void HistoryField::mouseDown (const juce::MouseEvent& event)
{
    if (newCount > 0 && pillBounds().contains (event.position))
    {
        following = true;
        newCount = 0;
        scrollTarget = maxOffset();
        repaint();
    }
}

juce::Rectangle<float> HistoryField::pillBounds() const
{
    if (newCount <= 0)
        return {};

    const auto view = valuesView();
    const auto font = tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 9.5f);
    const auto text = juce::String::fromUTF8 (">> ") + juce::String (newCount)
                      + " new";
    const auto width = tonnetz::theme::trackedWidth (text, font, 0.3f) + 20.0f;
    const auto height = 18.0f;

    return { view.getRight() - width - 4.0f, view.getCentreY() - height * 0.5f, width, height };
}

void HistoryField::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);

    g.setColour (tonnetz::theme::surface);
    g.fillRoundedRectangle (bounds, 10.0f);
    g.setColour (tonnetz::theme::hairline);
    g.drawRoundedRectangle (bounds, 10.0f, 1.0f);

    const auto content = getLocalBounds().toFloat().reduced (10.0f, 5.0f);
    const auto font = historyFont();

    const auto counter = juce::String (static_cast<int> (entries.size())) + "/"
                         + juce::String (cap);
    const auto counterWidth = tonnetz::theme::trackedWidth (counter, font, 0.3f) + 6.0f;
    const auto valuesArea = content.withTrimmedRight (counterWidth);

    tonnetz::theme::drawTracked (g, counter, font, tonnetz::theme::faint, 0.3f,
                                 content.withLeft (content.getRight() - counterWidth),
                                 juce::Justification::centredRight);

    if (entries.empty() || valuesArea.getWidth() <= 0.0f)
        return;

    const auto viewWidth = valuesArea.getWidth();
    const bool overflow = contentWidth > viewWidth;
    float x = overflow ? valuesArea.getX() - scrollOffset
                       : valuesArea.getRight() - contentWidth;
    const auto centreY = valuesArea.getCentreY();

    g.saveState();
    g.reduceClipRegion (valuesArea.toNearestInt());

    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        const juce::Rectangle<float> chip { x, centreY - historyChipHeight * 0.5f,
                                            chipWidths[i], historyChipHeight };

        g.setColour (tonnetz::theme::hover);
        g.fillRoundedRectangle (chip, 6.0f);
        tonnetz::theme::drawTracked (g, entries[i].label, font,
                                     entries[i].accent ? tonnetz::theme::accent
                                                       : tonnetz::theme::text,
                                     0.3f, chip, juce::Justification::centred);

        x += chipWidths[i];

        if (i + 1 < entries.size())
        {
            tonnetz::theme::drawTracked (g, separator, font, tonnetz::theme::faint, 0.0f,
                                         { x, centreY - 8.0f, historySeparatorWidth, 16.0f },
                                         juce::Justification::centred);
            x += historySeparatorWidth;
        }
    }

    if (scrollOffset > 0.5f)
    {
        const auto fadeRight = valuesArea.getX() + 24.0f;
        juce::ColourGradient fade (tonnetz::theme::surface, valuesArea.getX(), 0.0f,
                                   tonnetz::theme::surface.withAlpha (0.0f), fadeRight, 0.0f,
                                   false);
        g.setGradientFill (fade);
        g.fillRect (valuesArea.withWidth (24.0f));
    }

    if (overflow && scrollOffset < contentWidth - viewWidth - 0.5f)
    {
        const auto fadeLeft = valuesArea.getRight() - 24.0f;
        juce::ColourGradient fade (tonnetz::theme::surface.withAlpha (0.0f), fadeLeft, 0.0f,
                                   tonnetz::theme::surface, valuesArea.getRight(), 0.0f,
                                   false);
        g.setGradientFill (fade);
        g.fillRect (valuesArea.withLeft (fadeLeft));
    }

    g.restoreState();

    if (newCount > 0)
    {
        const auto pill = pillBounds();
        const auto pillFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, 9.5f);
        const auto text = juce::String::fromUTF8 (">> ") + juce::String (newCount)
                          + " new";

        g.setColour (tonnetz::theme::accent.withAlpha (0.18f));
        g.fillRoundedRectangle (pill, 9.0f);
        g.setColour (tonnetz::theme::accent);
        g.drawRoundedRectangle (pill.reduced (0.5f), 9.0f, 1.0f);
        tonnetz::theme::drawTracked (g, text, pillFont, tonnetz::theme::accent, 0.3f, pill,
                                     juce::Justification::centred);
    }
}

void MicroButton::paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown)
{
    getLookAndFeel().drawButtonBackground (g, *this, findColour (juce::TextButton::buttonColourId),
                                           shouldDrawButtonAsHighlighted,
                                           shouldDrawButtonAsDown);

    tonnetz::theme::drawTracked (
        g, getButtonText(),
        tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, 9.0f),
        isEnabled() ? tonnetz::theme::faint : tonnetz::theme::muted,
        tonnetz::theme::trackingMicro, getLocalBounds().toFloat(),
        juce::Justification::centred);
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

    tonnetz::theme::drawTracked (g, juce::String::fromUTF8 ("-> DRAG"),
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

HelpOverlay::XButton::XButton() : juce::Button ("close")
{
}

void HelpOverlay::XButton::paintButton (juce::Graphics& g, bool over, bool)
{
    const auto cross = getLocalBounds().toFloat().reduced (9.0f);
    g.setColour (over ? tonnetz::theme::text : tonnetz::theme::muted);
    g.drawLine (cross.getX(), cross.getY(), cross.getRight(), cross.getBottom(), 1.6f);
    g.drawLine (cross.getRight(), cross.getY(), cross.getX(), cross.getBottom(), 1.6f);
}

void HelpOverlay::Body::paint (juce::Graphics& g)
{
    const auto headingFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, 9.0f);
    const auto bodyFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 11.5f);

    for (const auto& item : items)
    {
        const juce::Rectangle<float> area { 0.0f, item.top,
                                            static_cast<float> (getWidth()), item.height };

        if (item.heading)
            tonnetz::theme::drawTracked (g, item.text, headingFont, tonnetz::theme::faint,
                                         tonnetz::theme::trackingMicro, area,
                                         juce::Justification::centredLeft);
        else
            tonnetz::theme::drawTracked (g, item.text, bodyFont, tonnetz::theme::text, 0.3f,
                                         area, juce::Justification::centredLeft);
    }
}

HelpOverlay::HelpOverlay()
{
    viewport.setScrollBarsShown (true, false);
    viewport.setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);
    viewport.setColour (juce::ScrollBar::thumbColourId, tonnetz::theme::border);
    viewport.setViewedComponent (&body, false);
    addAndMakeVisible (viewport);

    addAndMakeVisible (closeButton);
    closeButton.onClick = [this]
    {
        if (onClose != nullptr)
            onClose();
    };
}

void HelpOverlay::paint (juce::Graphics& g)
{
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.05f));
        g.fillRoundedRectangle (panelArea.toFloat().expanded (static_cast<float> (i)),
                                12.0f + static_cast<float> (i));
    }

    g.setColour (tonnetz::theme::surface.withAlpha (0.97f));
    g.fillRoundedRectangle (panelArea.toFloat(), 12.0f);
    g.setColour (tonnetz::theme::hairline);
    g.drawRoundedRectangle (panelArea.toFloat().reduced (0.5f), 12.0f, 1.0f);

    const auto inner = panelArea.reduced (helpPadding);
    const auto header = inner.withHeight (helpHeaderHeight);

    tonnetz::theme::drawTracked (g, "TONNETZ COMPANION - QUICK HELP",
                                 tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, 9.0f),
                                 tonnetz::theme::faint, tonnetz::theme::trackingMicro,
                                 header.withTrimmedRight (40).toFloat(),
                                 juce::Justification::centredLeft);

    g.setColour (tonnetz::theme::hairline);
    g.fillRect (inner.getX(), header.getBottom(), inner.getWidth(), 1);
}

void HelpOverlay::resized()
{
    const auto area = getLocalBounds();
    const int width = juce::jmin (helpPanelWidth, area.getWidth() - 32);
    const int height = juce::jmin (helpPanelHeight, area.getHeight() - 32);
    panelArea = juce::Rectangle<int> (juce::jmax (200, width), juce::jmax (160, height))
                    .withCentre (area.getCentre());

    auto inner = panelArea.reduced (helpPadding);
    auto header = inner.removeFromTop (helpHeaderHeight);
    closeButton.setBounds (header.removeFromRight (28).withSizeKeepingCentre (28, 28));

    inner.removeFromTop (8);
    viewport.setBounds (inner);

    body.items.clear();

    const int bodyWidth = juce::jmax (100, viewport.getWidth());
    const auto bodyFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 11.5f);
    const auto maxWidth = static_cast<float> (bodyWidth - 16);
    float y = 0.0f;

    for (const auto& line : splitHelpLines (juce::String::fromUTF8 (helpText)))
    {
        if (line.isEmpty())
        {
            y += 10.0f;
            continue;
        }

        if (line.startsWith ("  "))
        {
            for (const auto& wrapped : wrapHelpLine (line.substring (2), bodyFont, 0.3f,
                                                     maxWidth))
            {
                body.items.push_back ({ wrapped, false, y, 16.0f });
                y += 16.0f;
            }
        }
        else
        {
            body.items.push_back ({ line, true, y, 22.0f });
            y += 22.0f;
        }
    }

    body.contentHeight = static_cast<int> (std::ceil (y));
    body.setSize (bodyWidth, body.contentHeight);
}

TonnetzAudioProcessorEditor::TonnetzAudioProcessorEditor (TonnetzAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setName ("Tonnetz Companion");
    setSize (900, 700);
    setResizable (true, true);
    setResizeLimits (700, 520, 1600, 1000);
    setWantsKeyboardFocus (true);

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

    presetCombo.addItem (juce::String::fromUTF8 ("-- preset --"), 1);
    for (std::size_t i = 0; i < tonnetz::presets().size(); ++i)
        presetCombo.addItem (tonnetz::presets()[i].label, static_cast<int> (i) + 2);
    presetCombo.setSelectedId (1, juce::dontSendNotification);
    presetCombo.onChange = [this]
    {
        if (presetCombo.getSelectedId() > 1)
            applySelectedPreset();
    };
    presetCombo.setColour (juce::ComboBox::textColourId, tonnetz::theme::text);
    presetCombo.setColour (juce::ComboBox::backgroundColourId, tonnetz::theme::surface);
    presetCombo.setColour (juce::ComboBox::outlineColourId, tonnetz::theme::hairline);
    presetCombo.setColour (juce::ComboBox::arrowColourId, tonnetz::theme::muted);
    addAndMakeVisible (presetCombo);

    for (int i = 0; i < 12; ++i)
        rootCombo.addItem (progressionNoteNames[i], i + 1);
    rootCombo.setSelectedId (1, juce::dontSendNotification);
    rootCombo.onChange = [this]
    {
        if (presetCombo.getSelectedId() > 1)
            applySelectedPreset();
    };
    rootCombo.setColour (juce::ComboBox::textColourId, tonnetz::theme::text);
    rootCombo.setColour (juce::ComboBox::backgroundColourId, tonnetz::theme::surface);
    rootCombo.setColour (juce::ComboBox::outlineColourId, tonnetz::theme::hairline);
    rootCombo.setColour (juce::ComboBox::arrowColourId, tonnetz::theme::muted);
    addAndMakeVisible (rootCombo);

    transportButton.setButtonText (juce::String::fromUTF8 ("|> play"));
    transportButton.onClick = [this]
    {
        if (playing)
        {
            playing = false;
            updateTransportButton();
            return;
        }

        if (progression.size() == 0 || trailSteps.empty())
            return;

        if (playStepIndex < 0 || playStepIndex >= static_cast<int> (trailSteps.size()))
            playStepIndex = 0;

        playing = true;
        beatAccumulator = 0.0;
        lastTransportMs = juce::Time::getMillisecondCounterHiRes();
        const auto triangle = trailSteps[static_cast<std::size_t> (playStepIndex)].triangle;
        processorRef.triggerPreview (tonnetz::chordPitches (triangle));
        grid.setPlayhead (triangle);
        chordsField.scrollToIndex (playStepIndex);
        transformsField.scrollToIndex (playStepIndex);
        updateTransportButton();
    };
    addAndMakeVisible (transportButton);

    dragHandle.makeDragUrl = [this] { return prepareDragUrl(); };
    dragHandle.makeDragImage = [this] { return makeDragImage(); };
    addAndMakeVisible (dragHandle);

    saveButton.setButtonText (juce::String::fromUTF8 ("SAVE\n.mid..."));
    saveButton.onClick = [this] { saveChord(); };
    addAndMakeVisible (saveButton);

    helpButton.setButtonText (juce::String::fromUTF8 ("HELP"));
    helpButton.onClick = [this]
    {
        helpOpen = ! helpOpen;
        helpOverlay.setVisible (helpOpen);

        if (helpOpen)
        {
            helpOverlay.toFront (false);
            grabKeyboardFocus();
        }
    };
    addAndMakeVisible (helpButton);

    addAndMakeVisible (chordsField);
    addAndMakeVisible (transformsField);

    undoButton.setButtonText (juce::String::fromUTF8 ("UNDO"));
    undoButton.onClick = [this]
    {
        stopTransport();
        progression.undo();
        refreshProgressionUi();
    };
    addAndMakeVisible (undoButton);

    resetButton.setButtonText (juce::String::fromUTF8 ("RESET"));
    resetButton.onClick = [this]
    {
        stopTransport();
        progression.reset();
        refreshProgressionUi();
    };
    addAndMakeVisible (resetButton);

    grid.onSelectionChanged = [this] (const tonnetz::Triangle& triangle)
    {
        stopTransport();
        selectedText = chordName (triangle);
        processorRef.triggerPreview (tonnetz::chordPitches (triangle));
        progression.push ({ tonnetz::triangleRoot (triangle), triangle.mode }, triangle);
        refreshProgressionUi (true);
        updateExportControls();
        repaint (statusArea);
    };
    grid.onViewChanged = [this]
    {
        processorRef.setViewState (grid.getViewState());
        refreshProgressionUi();
    };
    addAndMakeVisible (grid);

    grid.setViewState (processorRef.getViewState());

    helpOverlay.onClose = [this]
    {
        helpOpen = false;
        helpOverlay.setVisible (false);
    };
    addChildComponent (helpOverlay);

    if (const auto selected = grid.getSelected())
        selectedText = chordName (*selected);

    updateExportControls();
    refreshProgressionUi();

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
    grid.tickPan();
    chordsField.tickScroll();
    transformsField.tickScroll();
    tickTransport();

    const auto packed = processorRef.getPackedTriad();
    if (packed == lastPackedTriad)
        return;

    lastPackedTriad = packed;
    const auto state = tonnetz::unpackTriad (packed);

    if (state.active)
    {
        const auto triangle = tonnetz::triangleForTriad (state.rootPc, state.mode);
        const tonnetz::Triad triad { state.rootPc, state.mode };
        const bool sameAsLast = lastLiveTriad.has_value()
                                && lastLiveTriad->rootPc == triad.rootPc
                                && lastLiveTriad->mode == triad.mode;

        if (! sameAsLast)
        {
            stopTransport();
            progression.push (triad);
            refreshProgressionUi (true);

            const auto steps = buildTrail();
            if (! steps.empty())
                grid.centerOn (steps.back().triangle);
        }

        lastLiveTriad = triad;
        currentTriangle = triangle;
        grid.setCurrent (triangle);
        currentText = chordName (triangle);
    }
    else
    {
        lastLiveTriad = std::nullopt;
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

    const auto currentValue = currentText.isEmpty() ? juce::String::fromUTF8 ("-")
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
        tonnetz::theme::drawTracked (g, juce::String::fromUTF8 ("- live"), unitFont,
                                     tonnetz::theme::muted, 0.5f,
                                     valueRect.withX (suffixX),
                                     juce::Justification::centredLeft);
    }
}

std::vector<tonnetz::TrailStep> TonnetzAudioProcessorEditor::buildTrail()
{
    const auto window = progression.steps();
    const auto visible = grid.visibleTriangles();

    std::vector<tonnetz::TrailStep> steps;
    steps.reserve (window.size());
    std::optional<tonnetz::Triangle> previous;

    for (const auto& entry : window)
    {
        if (entry.pinned.has_value())
        {
            const bool jump = previous.has_value()
                              && ! tonnetz::relation (*previous, *entry.pinned).has_value();
            steps.push_back ({ *entry.pinned, jump });
            previous = *entry.pinned;
        }
        else
        {
            const auto step = tonnetz::placeStep (previous, entry.chord, visible);
            steps.push_back (step);
            previous = step.triangle;
        }
    }

    return steps;
}

void TonnetzAudioProcessorEditor::applySelectedPreset()
{
    const int presetIndex = presetCombo.getSelectedId() - 2;
    if (presetIndex < 0 || presetIndex >= static_cast<int> (tonnetz::presets().size()))
        return;

    const int rootPc = rootCombo.getSelectedId() - 1;
    const auto chords = tonnetz::resolve (tonnetz::presets()[presetIndex], rootPc);

    stopTransport();
    progression.reset();

    if (! chords.empty())
    {
        const auto& first = chords.front();
        progression.push (first, tonnetz::triangleForTriad (first.rootPc, first.mode));

        for (std::size_t i = 1; i < chords.size(); ++i)
            progression.push (chords[i]);
    }

    refreshProgressionUi();

    const auto steps = buildTrail();
    if (! steps.empty())
        grid.centerOn (steps.back().triangle);
}

void TonnetzAudioProcessorEditor::updateProgressionControls()
{
    const bool canUndo = progression.size() > 0;
    undoButton.setEnabled (canUndo);
    undoButton.setAlpha (canUndo ? 1.0f : 0.5f);

    transportButton.setEnabled (canUndo);
    transportButton.setAlpha (canUndo ? 1.0f : 0.5f);
}

void TonnetzAudioProcessorEditor::updateTransportButton()
{
    transportButton.setButtonText (playing
                                       ? juce::String::fromUTF8 ("|| pause")
                                       : juce::String::fromUTF8 ("|> play"));
}

void TonnetzAudioProcessorEditor::tickTransport()
{
    if (! playing)
        return;

    const auto now = juce::Time::getMillisecondCounterHiRes();
    const auto delta = juce::jlimit (0.0, 0.25, (now - lastTransportMs) / 1000.0);
    lastTransportMs = now;

    beatAccumulator += delta * processorRef.getHostBpm() / 60.0;

    const auto stepBeats = chordLengthBeats();

    while (playing && beatAccumulator >= stepBeats)
    {
        beatAccumulator -= stepBeats;
        advancePlayStep();
    }
}

void TonnetzAudioProcessorEditor::advancePlayStep()
{
    if (trailSteps.empty())
    {
        stopTransport();
        return;
    }

    playStepIndex = (playStepIndex + 1) % static_cast<int> (trailSteps.size());
    const auto triangle = trailSteps[static_cast<std::size_t> (playStepIndex)].triangle;
    processorRef.triggerPreview (tonnetz::chordPitches (triangle));
    grid.setPlayhead (triangle);
    chordsField.scrollToIndex (playStepIndex);
    transformsField.scrollToIndex (playStepIndex);
}

void TonnetzAudioProcessorEditor::stopTransport()
{
    playing = false;
    playStepIndex = -1;
    beatAccumulator = 0.0;
    grid.setPlayhead (std::nullopt);
    updateTransportButton();
}

void TonnetzAudioProcessorEditor::refreshProgressionUi (bool appended)
{
    auto chordEntries = [] (const std::vector<tonnetz::Triad>& chords)
    {
        std::vector<HistoryField::Entry> entries;
        entries.reserve (chords.size());

        for (const auto& chord : chords)
            entries.push_back ({ triadLabel (chord), false });

        return entries;
    };

    auto tokenEntries = [] (const std::vector<tonnetz::TransformToken>& tokens)
    {
        std::vector<HistoryField::Entry> entries;
        entries.reserve (tokens.size());

        for (const auto& token : tokens)
        {
            if (token.kind == tonnetz::TransformToken::Kind::Relation)
                entries.push_back ({ relationText (token.relation), true });
            else
                entries.push_back ({ triadLabel (token.chord), false });
        }

        return entries;
    };

    chordsField.setEntries (chordEntries (progression.chords()),
                            juce::String::fromUTF8 (">"),
                            static_cast<int> (tonnetz::progressionChordCap), appended);
    transformsField.setEntries (tokenEntries (progression.transformTokens()),
                                juce::String::fromUTF8 ("."),
                                static_cast<int> (tonnetz::progressionTransformCap), appended);

    trailSteps = buildTrail();
    grid.setTrails (trailSteps);
    updateProgressionControls();
}

bool TonnetzAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (helpOpen && key == juce::KeyPress::escapeKey)
    {
        helpOpen = false;
        helpOverlay.setVisible (false);
        return true;
    }

    return false;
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

    tonnetz::theme::drawTracked (
        g, "PROGRESSION",
        tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, tonnetz::theme::microHeight),
        tonnetz::theme::faint, tonnetz::theme::trackingMicro,
        progressionLabelArea.toFloat(), juce::Justification::centredLeft);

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
    const int helpY = juce::roundToInt ((tonnetz::theme::titleBarHeight - 26.0f) * 0.5f);
    const int helpRight = getWidth() - tonnetz::theme::sidePadding - 44 - 12;
    helpButton.setBounds (helpRight - 64, helpY, 64, 26);
    helpOverlay.setBounds (getLocalBounds().withTrimmedTop (
        juce::roundToInt (tonnetz::theme::titleBarHeight)));

    auto area = getLocalBounds();
    area.removeFromTop (juce::roundToInt (tonnetz::theme::titleBarHeight));

    const int statusHeight = tonnetz::theme::statusPadTop
                             + juce::roundToInt (tonnetz::theme::microHeight + 3.0f
                                                 + tonnetz::theme::valueHeight)
                             + tonnetz::theme::statusPadBottom;
    statusArea = area.removeFromTop (statusHeight);

    const int progressionHeight = tonnetz::theme::progPadTop
                                  + tonnetz::theme::progRowHeight
                                  + tonnetz::theme::progPadBottom;
    area.removeFromTop (progressionHeight);

    {
        const int left = tonnetz::theme::sidePadding;
        const int right = getWidth() - tonnetz::theme::sidePadding;
        const int rowY = statusArea.getBottom() + tonnetz::theme::progPadTop;

        progressionLabelArea = { left, rowY, tonnetz::theme::progLabelWidth,
                                 tonnetz::theme::progRowHeight };

        int x = left + tonnetz::theme::progLabelWidth + tonnetz::theme::progGap;
        const int buttonsWidth = tonnetz::theme::progButtonWidth * 2
                                 + tonnetz::theme::progGap;
        const int fieldsRight = right - buttonsWidth - tonnetz::theme::progGap;
        const int fieldsWidth = juce::jmax (0, fieldsRight - x);
        const int chordsWidth = static_cast<int> (fieldsWidth * 0.42f);
        const int transformsWidth = fieldsWidth - chordsWidth - tonnetz::theme::progGap;
        const int fieldY = rowY + (tonnetz::theme::progRowHeight
                                   - tonnetz::theme::progFieldHeight) / 2;

        chordsField.setBounds (x, fieldY, chordsWidth, tonnetz::theme::progFieldHeight);
        x += chordsWidth + tonnetz::theme::progGap;
        transformsField.setBounds (x, fieldY, transformsWidth, tonnetz::theme::progFieldHeight);

        int buttonX = right - buttonsWidth;
        undoButton.setBounds (buttonX, fieldY, tonnetz::theme::progButtonWidth,
                              tonnetz::theme::progFieldHeight);
        buttonX += tonnetz::theme::progButtonWidth + tonnetz::theme::progGap;
        resetButton.setBounds (buttonX, fieldY, tonnetz::theme::progButtonWidth,
                               tonnetz::theme::progFieldHeight);
    }

    struct GroupSpec
    {
        int width;
        juce::Component* control;
    };

    const GroupSpec specs[] = {
        { tonnetz::theme::presetComboWidth, &presetCombo },
        { tonnetz::theme::minComboWidth, &rootCombo },
        { tonnetz::theme::transportButtonWidth, &transportButton },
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

    refreshProgressionUi();
}
