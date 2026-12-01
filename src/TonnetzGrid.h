#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>
#include <vector>

#include "NeoRiemannian.h"
#include "Progression.h"

juce::String chordName (const tonnetz::Triangle& triangle);
juce::String chordShortName (const tonnetz::Triangle& triangle);

class TonnetzGrid : public juce::Component
{
public:
    TonnetzGrid();

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    std::function<void (const tonnetz::Triangle&)> onSelectionChanged;
    std::function<void()> onViewChanged;

    void setCurrent (std::optional<tonnetz::Triangle> triangle);
    void setTrails (std::vector<tonnetz::TrailStep> steps);
    void setPlayhead (std::optional<tonnetz::Triangle> triangle);

    // Occurrences currently covered by the viewport (both modes per cell).
    std::vector<tonnetz::Triangle> visibleTriangles();

    // Tween the viewport so the triangle centroid sits at the widget centre.
    void centerOn (const tonnetz::Triangle& triangle);
    void tickPan();

    std::optional<tonnetz::Triangle> getSelected() const { return selected; }

    juce::var getViewState() const;
    void setViewState (const juce::var& state);

private:
    struct LatticeRange
    {
        int u0;
        int u1;
        int v0;
        int v1;
    };

    double cellSize() const;
    juce::Point<float> latticeToLocal (double u, double v) const;
    tonnetz::Triangle triangleAtPixel (juce::Point<float>) const;
    void ensureCentred();
    LatticeRange visibleRange() const;
    void select (const tonnetz::Triangle&);
    void selectSilently (const tonnetz::Triangle&);

    double zoom = 1.0;
    juce::Point<float> offset { 0.0f, 0.0f };
    bool centred = false;

    std::optional<tonnetz::Triangle> current;
    std::optional<tonnetz::Triangle> selected;
    std::optional<tonnetz::Triangle> hovered;

    std::vector<tonnetz::TrailStep> trail;
    std::optional<tonnetz::Triangle> playhead;
    std::optional<juce::Point<float>> panTarget;

    juce::Point<float> mouseDownPos;
    juce::Point<float> offsetAtMouseDown;
    bool panning = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonnetzGrid)
};
