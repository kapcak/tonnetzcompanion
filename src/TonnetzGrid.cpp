#include "TonnetzGrid.h"

#include <algorithm>
#include <cmath>

#include "UiTheme.h"

namespace
{
const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

char relationLetter (tonnetz::Relation relation)
{
    switch (relation)
    {
        case tonnetz::Relation::P: return 'P';
        case tonnetz::Relation::L: return 'L';
        case tonnetz::Relation::R: return 'R';
    }

    return '?';
}
}

juce::String chordName (const tonnetz::Triangle& triangle)
{
    const auto root = tonnetz::triangleRoot (triangle);
    return juce::String (noteNames[root])
           + (triangle.mode == tonnetz::Mode::Major ? " major" : " minor");
}

juce::String chordShortName (const tonnetz::Triangle& triangle)
{
    return juce::String (noteNames[tonnetz::triangleRoot (triangle)])
           + (triangle.mode == tonnetz::Mode::Major ? "maj" : "min");
}

TonnetzGrid::TonnetzGrid()
{
    setOpaque (false);
}

double TonnetzGrid::cellSize() const
{
    return 64.0 * zoom;
}

juce::Point<float> TonnetzGrid::latticeToLocal (double u, double v) const
{
    const double cell = cellSize();
    return { static_cast<float> ((u + 0.5 * v) * cell),
             static_cast<float> (-(std::sqrt (3.0) / 2.0) * v * cell) };
}

tonnetz::Triangle TonnetzGrid::triangleAtPixel (juce::Point<float> pixel) const
{
    const auto [u, v] = tonnetz::latticeFromLocal (pixel.x - offset.x, pixel.y - offset.y, cellSize());
    return tonnetz::triangleAt (u, v);
}

void TonnetzGrid::ensureCentred()
{
    if (! centred && getWidth() > 0 && getHeight() > 0)
    {
        offset = { getWidth() * 0.5f, getHeight() * 0.5f };
        centred = true;
    }
}

TonnetzGrid::LatticeRange TonnetzGrid::visibleRange() const
{
    const double cell = cellSize();
    double minU = 1.0e9, maxU = -1.0e9, minV = 1.0e9, maxV = -1.0e9;

    for (const auto x : { 0.0f, static_cast<float> (getWidth()) })
    {
        for (const auto y : { 0.0f, static_cast<float> (getHeight()) })
        {
            const auto [u, v] = tonnetz::latticeFromLocal (x - offset.x, y - offset.y, cell);
            minU = std::min (minU, u);
            maxU = std::max (maxU, u);
            minV = std::min (minV, v);
            maxV = std::max (maxV, v);
        }
    }

    return { static_cast<int> (std::floor (minU)) - 2,
             static_cast<int> (std::ceil (maxU)) + 2,
             static_cast<int> (std::floor (minV)) - 2,
             static_cast<int> (std::ceil (maxV)) + 2 };
}

std::vector<tonnetz::Triangle> TonnetzGrid::visibleTriangles()
{
    ensureCentred();

    const auto range = visibleRange();
    std::vector<tonnetz::Triangle> triangles;

    for (int v = range.v0; v <= range.v1; ++v)
        for (int u = range.u0; u <= range.u1; ++u)
            for (const auto mode : { tonnetz::Mode::Major, tonnetz::Mode::Minor })
                triangles.push_back ({ u, v, mode });

    return triangles;
}

void TonnetzGrid::setTrails (std::vector<tonnetz::TrailStep> steps)
{
    trail = std::move (steps);
    repaint();
}

void TonnetzGrid::setPlayhead (std::optional<tonnetz::Triangle> triangle)
{
    playhead = triangle;
    repaint();
}

void TonnetzGrid::centerOn (const tonnetz::Triangle& triangle)
{
    ensureCentred();

    if (getWidth() <= 0 || getHeight() <= 0)
        return;

    const auto [localX, localY] = tonnetz::triangleCentroidLocal (triangle);
    const auto cell = static_cast<float> (cellSize());
    const juce::Point<float> centroid { static_cast<float> (localX) * cell,
                                        static_cast<float> (localY) * cell };
    const auto centre = juce::Point<float> (getWidth() * 0.5f, getHeight() * 0.5f);

    // Already comfortably framed: no need to re-tween (avoids holding-chord jitter).
    const juce::Rectangle<float> central { centre.x - getWidth() * 0.25f,
                                           centre.y - getHeight() * 0.25f,
                                           getWidth() * 0.5f, getHeight() * 0.5f };

    if (central.contains (centroid + offset))
    {
        panTarget.reset();
        return;
    }

    panTarget = centre - centroid;
}

void TonnetzGrid::tickPan()
{
    if (! panTarget.has_value())
        return;

    offset = offset + (*panTarget - offset) * 0.35f;

    if (offset.getDistanceFrom (*panTarget) < 0.5f)
    {
        offset = *panTarget;
        panTarget.reset();
    }

    repaint();

    if (onViewChanged)
        onViewChanged();
}

void TonnetzGrid::paint (juce::Graphics& g)
{
    ensureCentred();

    auto toPixel = [this] (double u, double v)
    {
        const auto local = latticeToLocal (u, v);
        return juce::Point<float> (local.x + offset.x, local.y + offset.y);
    };

    auto trianglePoints = [&toPixel] (const tonnetz::Triangle& t)
    {
        std::array<juce::Point<float>, 3> points;

        if (t.mode == tonnetz::Mode::Minor)
        {
            // Up-triangle: (u,v), (u+1,v), (u,v+1).
            points[0] = toPixel (t.u, t.v);
            points[1] = toPixel (t.u + 1, t.v);
            points[2] = toPixel (t.u, t.v + 1);
        }
        else
        {
            // Down-triangle: (u+1,v), (u,v+1), (u+1,v+1).
            points[0] = toPixel (t.u + 1, t.v);
            points[1] = toPixel (t.u, t.v + 1);
            points[2] = toPixel (t.u + 1, t.v + 1);
        }

        return points;
    };

    auto trianglePath = [&trianglePoints] (const tonnetz::Triangle& t)
    {
        const auto points = trianglePoints (t);

        juce::Path path;
        path.startNewSubPath (points[0]);
        path.lineTo (points[1]);
        path.lineTo (points[2]);
        path.closeSubPath();
        return path;
    };

    auto triangleCentroid = [&trianglePoints] (const tonnetz::Triangle& t)
    {
        const auto p = trianglePoints (t);
        return juce::Point<float> ((p[0].x + p[1].x + p[2].x) / 3.0f,
                                   (p[0].y + p[1].y + p[2].y) / 3.0f);
    };

    auto triangleNodes = [] (const tonnetz::Triangle& t)
    {
        std::array<std::pair<int, int>, 3> nodes;

        if (t.mode == tonnetz::Mode::Minor)
            nodes = { { { t.u, t.v }, { t.u + 1, t.v }, { t.u, t.v + 1 } } };
        else
            nodes = { { { t.u + 1, t.v }, { t.u, t.v + 1 }, { t.u + 1, t.v + 1 } } };

        return nodes;
    };

    auto sharedEdgeMidpoint = [&toPixel, &triangleNodes] (const tonnetz::Triangle& a,
                                                         const tonnetz::Triangle& b)
    {
        const auto na = triangleNodes (a);
        const auto nb = triangleNodes (b);
        std::vector<juce::Point<float>> shared;

        for (const auto& pa : na)
            for (const auto& pb : nb)
                if (pa == pb)
                    shared.push_back (toPixel (pa.first, pa.second));

        if (shared.size() != 2)
            return std::optional<juce::Point<float>> {};

        return std::optional<juce::Point<float>> { (shared[0] + shared[1]) * 0.5f };
    };

    auto drawArrowhead = [&g] (juce::Point<float> tip, juce::Point<float> direction,
                                juce::Colour colour, float scale)
    {
        const float head = tonnetz::theme::trailArrowHead * scale;
        const float halfWidth = head * 0.45f;
        const auto base = tip - direction * head;
        const juce::Point<float> perpendicular { -direction.y, direction.x };

        juce::Path path;
        path.startNewSubPath (tip);
        path.lineTo (base + perpendicular * halfWidth);
        path.lineTo (base - perpendicular * halfWidth);
        path.closeSubPath();

        g.setColour (colour);
        g.fillPath (path);
    };

    const auto range = visibleRange();
    const int u0 = range.u0;
    const int u1 = range.u1;
    const int v0 = range.v0;
    const int v1 = range.v1;

    auto chordLabel = [] (const tonnetz::Triangle& triangle)
    {
        return juce::String (noteNames[tonnetz::triangleRoot (triangle)])
               + (triangle.mode == tonnetz::Mode::Major ? "" : "m");
    };

    const bool hasCurrent = current.has_value();
    const int currentRoot = hasCurrent ? tonnetz::triangleRoot (*current) : -1;
    const auto currentMode = hasCurrent ? current->mode : tonnetz::Mode::Major;
    const auto canonical = hasCurrent
                               ? tonnetz::triangleForTriad (currentRoot, currentMode)
                               : tonnetz::Triangle {};
    const auto neighborTriangles = hasCurrent ? tonnetz::edgeNeighbors (canonical)
                                              : std::array<tonnetz::Triangle, 3> {};

    auto isNeighbour = [&neighborTriangles] (const tonnetz::Triangle& triangle)
    {
        return triangle == neighborTriangles[0]
               || triangle == neighborTriangles[1]
               || triangle == neighborTriangles[2];
    };

    const float s = static_cast<float> (zoom);
    const float labelWidth = 40.0f * s;
    const float labelHeight = 16.0f * s;
    const auto chordFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::Medium, 9.5f * s);
    const auto nodeFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::SemiBold, 10.5f * s);
    const auto relationFont = tonnetz::theme::fontFor (tonnetz::theme::Weight::Bold, 11.0f * s);

    struct TrailFill
    {
        tonnetz::Triangle triangle;
        juce::Colour colour;
    };

    std::vector<TrailFill> trailFills;

    auto collectTrailFills = [&trailFills] (const std::vector<tonnetz::TrailStep>& steps,
                                            juce::Colour colour)
    {
        std::vector<tonnetz::Triangle> seen;

        for (const auto& step : steps)
        {
            if (std::find (seen.begin(), seen.end(), step.triangle) != seen.end())
                continue;

            seen.push_back (step.triangle);
            trailFills.push_back ({ step.triangle, colour });
        }
    };

    collectTrailFills (trail, tonnetz::theme::trailMidi);

    for (int v = v0; v <= v1; ++v)
    {
        for (int u = u0; u <= u1; ++u)
        {
            for (const auto mode : { tonnetz::Mode::Major, tonnetz::Mode::Minor })
            {
                const tonnetz::Triangle triangle { u, v, mode };
                const auto path = trianglePath (triangle);
                const bool isMajor = mode == tonnetz::Mode::Major;
                const bool isHovered = hovered.has_value() && triangle == *hovered;

                auto fill = isMajor ? tonnetz::theme::majorFill : tonnetz::theme::minorFill;

                if (isHovered)
                    fill = isMajor ? tonnetz::theme::hoverMajorFill : tonnetz::theme::hoverMinorFill;

                g.setColour (fill);
                g.fillPath (path);

                g.setColour (isMajor ? tonnetz::theme::majorStroke : tonnetz::theme::minorStroke);
                g.strokePath (path, juce::PathStrokeType (std::max (1.0f, s)));

                for (const auto& trailFill : trailFills)
                {
                    if (! (trailFill.triangle == triangle))
                        continue;

                    g.setColour (trailFill.colour.withAlpha (tonnetz::theme::trailFillAlpha));
                    g.fillPath (path);
                    g.setColour (trailFill.colour.withAlpha (tonnetz::theme::trailStrokeAlpha));
                    g.strokePath (path, juce::PathStrokeType (tonnetz::theme::trailStrokeWidth * s));
                }

                // The lattice is periodic: highlight every occurrence of the
                // current triad, not just the canonical cell.
                if (hasCurrent && mode == currentMode
                    && tonnetz::triangleRoot (triangle) == currentRoot)
                {
                    g.setColour (isMajor ? tonnetz::theme::curMajorFill : tonnetz::theme::curMinorFill);
                    g.fillPath (path);

                    // Cheap drop-shadow: layered translucent strokes.
                    const auto glow = isMajor ? tonnetz::theme::curMajorStroke
                                              : tonnetz::theme::curMinorStroke;
                    g.setColour (glow.withAlpha (0.08f));
                    g.strokePath (path, juce::PathStrokeType (8.0f * s));
                    g.setColour (glow.withAlpha (0.12f));
                    g.strokePath (path, juce::PathStrokeType (5.0f * s));
                    g.setColour (glow);
                    g.strokePath (path, juce::PathStrokeType (2.2f * s));
                }

                if (playhead.has_value() && *playhead == triangle)
                {
                    g.setColour (tonnetz::theme::playheadFill);
                    g.fillPath (path);
                    g.setColour (tonnetz::theme::playheadStroke);
                    g.strokePath (path, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                              juce::PathStrokeType::rounded));
                }

                // P/L/R letters have priority on the canonical neighbour cells.
                if (zoom >= 0.55 && ! isNeighbour (triangle))
                {
                    const auto centre = triangleCentroid (triangle);
                    tonnetz::theme::drawTracked (
                        g,
                        chordLabel (triangle),
                        chordFont,
                        tonnetz::theme::muted,
                        0.8f * s,
                        juce::Rectangle<float> (centre.x - labelWidth * 0.5f,
                                                centre.y - labelHeight * 0.5f,
                                                labelWidth, labelHeight),
                        juce::Justification::centred);
                }
            }
        }
    }

    auto drawTrailArrows = [&] (const std::vector<tonnetz::TrailStep>& steps,
                                juce::Colour colour)
    {
        for (std::size_t i = 1; i < steps.size(); ++i)
        {
            const auto& previous = steps[i - 1].triangle;
            const auto& currentStep = steps[i].triangle;
            const auto from = triangleCentroid (previous);
            const auto to = triangleCentroid (currentStep);
            const auto delta = to - from;
            const auto length = delta.getDistanceFromOrigin();

            if (length < 1.0f * s)
                continue;

            const auto direction = delta / length;

            if (const auto midpoint = sharedEdgeMidpoint (previous, currentStep))
            {
                const auto halfShaft = tonnetz::theme::trailArrowShaft * s * 0.5f;
                const auto start = *midpoint - direction * halfShaft;
                const auto end = *midpoint + direction * halfShaft;
                const auto arrowColour = colour.withAlpha (0.85f);

                g.setColour (arrowColour);
                g.drawLine ({ start, end }, tonnetz::theme::trailArrowStroke * s);
                drawArrowhead (end, direction, arrowColour, s);
            }
            else
            {
                juce::Path line;
                line.startNewSubPath (from);
                line.lineTo (to);

                juce::Path dashed;
                const float dashes[] = { tonnetz::theme::jumpDashOn * s,
                                         tonnetz::theme::jumpDashOff * s };
                juce::PathStrokeType (tonnetz::theme::trailArrowStroke * s)
                    .createDashedStroke (dashed, line, dashes, 2);

                g.setColour (colour.withAlpha (tonnetz::theme::jumpDashAlpha));
                g.strokePath (dashed, juce::PathStrokeType (tonnetz::theme::trailArrowStroke * s));
                drawArrowhead (to, direction, colour.withAlpha (0.85f), s);
            }
        }
    };

    drawTrailArrows (trail, tonnetz::theme::trailMidi);

    if (hasCurrent)
    {
        for (const auto& neighbour : neighborTriangles)
        {
            const auto path = trianglePath (neighbour);
            g.setColour (tonnetz::theme::neighborStroke.withAlpha (0.75f));
            g.strokePath (path, juce::PathStrokeType (1.8f * s));

            if (const auto rel = tonnetz::relation (canonical, neighbour))
            {
                const auto centre = triangleCentroid (neighbour);
                tonnetz::theme::drawTrackedWithHalo (
                    g,
                    juce::String::charToString (relationLetter (*rel)),
                    relationFont,
                    tonnetz::theme::accent,
                    tonnetz::theme::bg,
                    0.0f,
                    juce::Rectangle<float> (centre.x - 10.0f * s, centre.y - 10.0f * s,
                                            20.0f * s, 20.0f * s));
            }
        }
    }

    if (selected.has_value())
    {
        g.setColour (tonnetz::theme::selectedStroke);
        g.strokePath (trianglePath (*selected), juce::PathStrokeType (2.4f * s));
    }

    for (int v = v0 - 1; v <= v1 + 1; ++v)
    {
        for (int u = u0 - 1; u <= u1 + 1; ++u)
        {
            const auto node = toPixel (u, v);
            const float radius = 11.0f * s;

            g.setColour (tonnetz::theme::nodeFill);
            g.fillEllipse (node.x - radius, node.y - radius, radius * 2.0f, radius * 2.0f);
            g.setColour (tonnetz::theme::nodeStroke);
            g.drawEllipse (node.x - radius, node.y - radius, radius * 2.0f, radius * 2.0f,
                           std::max (1.0f, s));

            if (zoom >= 0.55)
            {
                tonnetz::theme::drawTracked (
                    g,
                    noteNames[tonnetz::pitchClass (u, v)],
                    nodeFont,
                    tonnetz::theme::nodeText,
                    0.5f * s,
                    juce::Rectangle<float> (node.x - radius, node.y - radius,
                                            radius * 2.0f, radius * 2.0f),
                    juce::Justification::centred);
            }
        }
    }
}

void TonnetzGrid::setCurrent (std::optional<tonnetz::Triangle> triangle)
{
    current = triangle;
    repaint();
}

juce::var TonnetzGrid::getViewState() const
{
    if (! centred)
        return {};

    auto* object = new juce::DynamicObject();
    object->setProperty ("zoom", zoom);
    object->setProperty ("offsetX", offset.x);
    object->setProperty ("offsetY", offset.y);

    if (selected.has_value())
    {
        object->setProperty ("selectedU", selected->u);
        object->setProperty ("selectedV", selected->v);
        object->setProperty ("selectedMode", selected->mode == tonnetz::Mode::Major ? "major" : "minor");
    }

    return juce::var (object);
}

void TonnetzGrid::setViewState (const juce::var& state)
{
    const auto* object = state.getDynamicObject();
    if (object == nullptr)
        return;

    if (object->hasProperty ("zoom"))
        zoom = juce::jlimit (0.5, 3.0, static_cast<double> (object->getProperty ("zoom")));

    if (object->hasProperty ("offsetX") && object->hasProperty ("offsetY"))
        offset = { static_cast<float> (object->getProperty ("offsetX")),
                   static_cast<float> (object->getProperty ("offsetY")) };

    if (object->hasProperty ("selectedU") && object->hasProperty ("selectedV"))
        selectSilently (tonnetz::Triangle {
            static_cast<int> (object->getProperty ("selectedU")),
            static_cast<int> (object->getProperty ("selectedV")),
            object->getProperty ("selectedMode").toString() == "minor"
                ? tonnetz::Mode::Minor
                : tonnetz::Mode::Major });
    else
        selected = std::nullopt;

    centred = true;
    repaint();
}

void TonnetzGrid::select (const tonnetz::Triangle& triangle)
{
    selected = triangle;
    repaint();

    if (onSelectionChanged)
        onSelectionChanged (triangle);

    if (onViewChanged)
        onViewChanged();
}

void TonnetzGrid::selectSilently (const tonnetz::Triangle& triangle)
{
    selected = triangle;
    repaint();
}

void TonnetzGrid::mouseDown (const juce::MouseEvent& event)
{
    mouseDownPos = event.position;
    offsetAtMouseDown = offset;
    panning = false;
}

void TonnetzGrid::mouseDrag (const juce::MouseEvent& event)
{
    if (event.getDistanceFromDragStart() > 2)
        panning = true;

    if (panning)
    {
        offset = offsetAtMouseDown + (event.position - mouseDownPos);
        repaint();

        if (onViewChanged)
            onViewChanged();
    }
}

void TonnetzGrid::mouseUp (const juce::MouseEvent& event)
{
    if (! panning)
        select (triangleAtPixel (event.position));

    panning = false;
}

void TonnetzGrid::mouseMove (const juce::MouseEvent& event)
{
    const auto triangle = triangleAtPixel (event.position);

    if (! hovered.has_value() || ! (*hovered == triangle))
    {
        hovered = triangle;
        repaint();
    }
}

void TonnetzGrid::mouseExit (const juce::MouseEvent&)
{
    if (hovered.has_value())
    {
        hovered = std::nullopt;
        repaint();
    }
}

void TonnetzGrid::mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;

    const auto [u, v] = tonnetz::latticeFromLocal (event.position.x - offset.x,
                                                   event.position.y - offset.y,
                                                   cellSize());

    zoom = juce::jlimit (0.5, 3.0, zoom * (wheel.deltaY > 0.0f ? 1.1 : 0.9));

    const auto local = latticeToLocal (u, v);
    offset = { event.position.x - local.x, event.position.y - local.y };
    repaint();

    if (onViewChanged)
        onViewChanged();
}
