#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>

#include "NeoRiemannian.h"

juce::String chordName (const tonnetz::Triangle& triangle);

class TonnetzGrid : public juce::Component
{
public:
    TonnetzGrid();

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    std::function<void (const tonnetz::Triangle&)> onSelectionChanged;

private:
    double cellSize() const;
    juce::Point<float> latticeToLocal (double u, double v) const;
    std::optional<tonnetz::Triangle> triangleAtPixel (juce::Point<float>) const;
    void select (const tonnetz::Triangle&);

    double zoom = 1.0;
    juce::Point<float> offset { 0.0f, 0.0f };
    bool centred = false;

    tonnetz::Triangle current { 0, 0, tonnetz::Mode::Major };
    std::optional<tonnetz::Triangle> selected;

    juce::Point<float> mouseDownPos;
    juce::Point<float> offsetAtMouseDown;
    bool dragStartedOnTriangle = false;
    bool panning = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzGrid)
};
