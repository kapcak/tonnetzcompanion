#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "ChordDetector.h"
#include "NeoRiemannian.h"

namespace tonnetz
{
inline constexpr std::size_t progressionChordCap = 32;
inline constexpr std::size_t progressionTransformCap = 32;

struct TransformToken
{
    enum class Kind { Relation, Chord };

    Kind kind = Kind::Chord;
    Relation relation = Relation::P;
    Triad chord {};
};

// One progression entry. Manual clicks pin the exact clicked occurrence;
// live steps leave it empty so the trail places them via placeStep.
struct ProgressionStep
{
    Triad chord {};
    std::optional<Triangle> pinned;
};

// A chord placed on a concrete lattice occurrence for trail rendering.
struct TrailStep
{
    Triangle triangle {};
    bool jump = false;
};

inline std::pair<double, double> triangleCentroidLocal (const Triangle& t)
{
    const double u = static_cast<double> (t.u);
    const double v = static_cast<double> (t.v);
    const double du = u + (t.mode == Mode::Minor ? 1.0 / 3.0 : 2.0 / 3.0);
    const double dv = v + (t.mode == Mode::Minor ? 1.0 / 3.0 : 2.0 / 3.0);

    // Same local transform the grid uses (latticeFromLocal inverse, unit cell).
    return { du + 0.5 * dv, -(std::sqrt (3.0) / 2.0) * dv };
}

inline double centroidDistance (const Triangle& a, const Triangle& b)
{
    const auto pa = triangleCentroidLocal (a);
    const auto pb = triangleCentroidLocal (b);
    const double dx = pa.first - pb.first;
    const double dy = pa.second - pb.second;

    return std::sqrt (dx * dx + dy * dy);
}

inline TrailStep placeStep (const std::optional<Triangle>& prevOccurrence,
                            const Triad& newChord,
                            const std::vector<Triangle>& visibleTriangles)
{
    const Triangle canonical = triangleForTriad (newChord.rootPc, newChord.mode);

    const auto matches = [&newChord] (const Triangle& t)
    {
        return t.mode == newChord.mode && triangleRoot (t) == newChord.rootPc;
    };

    if (! prevOccurrence.has_value())
    {
        const Triangle* nearest = nullptr;
        double nearestDistance = 0.0;

        for (const auto& candidate : visibleTriangles)
        {
            if (! matches (candidate))
                continue;

            const double distance = centroidDistance (candidate, canonical);

            if (nearest == nullptr || distance < nearestDistance)
            {
                nearest = &candidate;
                nearestDistance = distance;
            }
        }

        return { nearest != nullptr ? *nearest : canonical, false };
    }

    std::optional<Triangle> adjacent;

    for (const auto& neighbour : edgeNeighbors (*prevOccurrence))
    {
        if (! matches (neighbour))
            continue;

        if (! adjacent.has_value()
            || std::make_pair (neighbour.v, neighbour.u)
                   < std::make_pair (adjacent->v, adjacent->u))
            adjacent = neighbour;
    }

    if (adjacent.has_value())
        return { *adjacent, false };

    const Triangle* nearest = nullptr;
    double nearestDistance = 0.0;

    for (const auto& candidate : visibleTriangles)
    {
        if (! matches (candidate))
            continue;

        const double distance = centroidDistance (candidate, *prevOccurrence);

        if (nearest == nullptr || distance < nearestDistance)
        {
            nearest = &candidate;
            nearestDistance = distance;
        }
    }

    return { nearest != nullptr ? *nearest : canonical, true };
}

class Progression
{
public:
    void push (const Triad& chord, std::optional<Triangle> pinned = std::nullopt)
    {
        steps_.push_back ({ chord, pinned });
    }

    void undo()
    {
        if (! steps_.empty())
            steps_.pop_back();
    }

    void reset()
    {
        steps_.clear();
    }

    std::size_t size() const
    {
        return steps_.size();
    }

    // Newest steps, capped for the history field and trail.
    std::vector<ProgressionStep> steps() const
    {
        const std::size_t keep = std::min (steps_.size(), progressionChordCap);
        return { steps_.end() - static_cast<std::ptrdiff_t> (keep), steps_.end() };
    }

    std::vector<Triad> chords() const
    {
        std::vector<Triad> chords;
        const auto window = steps();
        chords.reserve (window.size());

        for (const auto& step : window)
            chords.push_back (step.chord);

        return chords;
    }

    // Derived from the chord sequence (never stored), capped for the field.
    std::vector<TransformToken> transformTokens() const
    {
        std::vector<TransformToken> tokens;
        const auto window = steps();

        if (window.empty())
            return tokens;

        tokens.push_back ({ TransformToken::Kind::Chord, Relation::P, window.front().chord });

        for (std::size_t i = 1; i < window.size(); ++i)
        {
            const auto previous = triangleForTriad (window[i - 1].chord.rootPc,
                                                    window[i - 1].chord.mode);
            const auto current = triangleForTriad (window[i].chord.rootPc,
                                                   window[i].chord.mode);

            if (const auto rel = relation (previous, current))
                tokens.push_back ({ TransformToken::Kind::Relation, *rel, window[i].chord });
            else
                tokens.push_back ({ TransformToken::Kind::Chord, Relation::P, window[i].chord });
        }

        if (tokens.size() > progressionTransformCap)
            tokens.erase (tokens.begin(),
                          tokens.begin() + static_cast<std::ptrdiff_t> (tokens.size()
                                                                        - progressionTransformCap));

        return tokens;
    }

private:
    std::vector<ProgressionStep> steps_;
};
}
