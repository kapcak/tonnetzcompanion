#include "TonnetzGrid.h"

#include <algorithm>
#include <cmath>

namespace
{
const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

const juce::Colour edgeColour { 0xff444444 };
const juce::Colour majorFill { 0x33e08833 };   // down-triangle: orange
const juce::Colour minorFill { 0x333f6fd8 };   // up-triangle: blue
const juce::Colour currentMajorFill { 0x88ffcc66 };
const juce::Colour currentMinorFill { 0x8888ccff };
const juce::Colour currentMajorStroke { 0xffffcc66 };
const juce::Colour currentMinorStroke { 0xff88ccff };
const juce::Colour neighbourStroke { 0xb3ffffff };
const juce::Colour nodeFill { 0xff2a2a2a };
const juce::Colour nodeOutline { 0xff888888 };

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

void TonnetzGrid::paint (juce::Graphics& g)
{
    if (! centred && getWidth() > 0 && getHeight() > 0)
    {
        offset = { getWidth() * 0.5f, getHeight() * 0.5f };
        centred = true;
    }

    const double cell = cellSize();

    auto toPixel = [this] (double u, double v)
    {
        const auto local = latticeToLocal (u, v);
        return juce::Point<float> (local.x + offset.x, local.y + offset.y);
    };

    auto trianglePath = [&toPixel] (const tonnetz::Triangle& t)
    {
        juce::Point<float> points[3];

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

        juce::Path path;
        path.startNewSubPath (points[0]);
        path.lineTo (points[1]);
        path.lineTo (points[2]);
        path.closeSubPath();
        return path;
    };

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

    const int u0 = static_cast<int> (std::floor (minU)) - 2;
    const int u1 = static_cast<int> (std::ceil (maxU)) + 2;
    const int v0 = static_cast<int> (std::floor (minV)) - 2;
    const int v1 = static_cast<int> (std::ceil (maxV)) + 2;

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

    const float labelWidth = static_cast<float> (40.0 * zoom);
    const float labelHeight = static_cast<float> (16.0 * zoom);

    for (int v = v0; v <= v1; ++v)
    {
        for (int u = u0; u <= u1; ++u)
        {
            for (const auto mode : { tonnetz::Mode::Major, tonnetz::Mode::Minor })
            {
                const tonnetz::Triangle triangle { u, v, mode };
                const auto path = trianglePath (triangle);

                g.setColour (mode == tonnetz::Mode::Major ? majorFill : minorFill);
                g.fillPath (path);

                g.setColour (edgeColour);
                g.strokePath (path, juce::PathStrokeType (1.0f));

                // The lattice is periodic: highlight every occurrence of the
                // current triad, not just the canonical cell.
                if (hasCurrent && mode == currentMode
                    && tonnetz::triangleRoot (triangle) == currentRoot)
                {
                    const bool isMajor = mode == tonnetz::Mode::Major;
                    g.setColour (isMajor ? currentMajorFill : currentMinorFill);
                    g.fillPath (path);
                    g.setColour (isMajor ? currentMajorStroke : currentMinorStroke);
                    g.strokePath (path, juce::PathStrokeType (2.0f));
                }

                // P/L/R letters have priority on the canonical neighbour cells.
                if (zoom >= 0.55 && ! isNeighbour (triangle))
                {
                    const auto centre = path.getBounds().getCentre();
                    g.setColour (juce::Colours::white.withAlpha (0.8f));
                    g.setFont (juce::Font (juce::FontOptions (static_cast<float> (11.0 * zoom))));
                    g.drawText (chordLabel (triangle),
                                juce::Rectangle<float> (centre.x - labelWidth * 0.5f,
                                                        centre.y - labelHeight * 0.5f,
                                                        labelWidth, labelHeight),
                                juce::Justification::centred);
                }
            }
        }
    }

    if (hasCurrent)
    {
        for (const auto& neighbour : neighborTriangles)
        {
            const auto path = trianglePath (neighbour);
            g.setColour (neighbourStroke);
            g.strokePath (path, juce::PathStrokeType (2.0f));

            if (const auto rel = tonnetz::relation (canonical, neighbour))
            {
                const auto centre = path.getBounds().getCentre();
                g.setColour (juce::Colours::white);
                g.setFont (juce::Font (juce::FontOptions (14.0f)));
                g.drawText (juce::String::charToString (relationLetter (*rel)),
                            juce::Rectangle<float> (centre.x - 8.0f, centre.y - 8.0f, 16.0f, 16.0f),
                            juce::Justification::centred);
            }
        }
    }

    if (selected.has_value())
    {
        g.setColour (juce::Colours::white);
        g.strokePath (trianglePath (*selected), juce::PathStrokeType (2.0f));
    }

    for (int v = v0 - 1; v <= v1 + 1; ++v)
    {
        for (int u = u0 - 1; u <= u1 + 1; ++u)
        {
            const auto node = toPixel (u, v);
            const float radius = static_cast<float> (12.0 * zoom);

            g.setColour (nodeFill);
            g.fillEllipse (node.x - radius, node.y - radius, radius * 2.0f, radius * 2.0f);
            g.setColour (nodeOutline);
            g.drawEllipse (node.x - radius, node.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);

            if (zoom >= 0.55)
            {
                g.setColour (juce::Colours::white);
                g.setFont (juce::Font (juce::FontOptions (static_cast<float> (12.0 * zoom))));
                g.drawText (noteNames[tonnetz::pitchClass (u, v)],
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
