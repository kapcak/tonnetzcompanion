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
inline constexpr std::size_t progressionChordCap = 16;
inline constexpr std::size_t progressionTransformCap = 32;

struct TransformToken
{
    enum class Kind { Relation, Chord };

    Kind kind = Kind::Chord;
    Relation relation = Relation::P;
    Triad chord {};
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
    void push (const Triad& chord)
    {
        chords_.push_back (chord);
    }

    void undo()
    {
        if (! chords_.empty())
            chords_.pop_back();
    }

    void reset()
    {
        chords_.clear();
    }

    std::size_t size() const
    {
        return chords_.size();
    }

    // Newest chords, capped for the history field.
    std::vector<Triad> chords() const
    {
        const std::size_t keep = std::min (chords_.size(), progressionChordCap);
        return { chords_.end() - static_cast<std::ptrdiff_t> (keep), chords_.end() };
    }

    // Derived from the chord sequence (never stored), capped for the field.
    std::vector<TransformToken> transformTokens() const
    {
        std::vector<TransformToken> tokens;

        if (chords_.empty())
            return tokens;

        tokens.push_back ({ TransformToken::Kind::Chord, Relation::P, chords_.front() });

        for (std::size_t i = 1; i < chords_.size(); ++i)
        {
            const auto previous = triangleForTriad (chords_[i - 1].rootPc, chords_[i - 1].mode);
            const auto current = triangleForTriad (chords_[i].rootPc, chords_[i].mode);

            if (const auto rel = relation (previous, current))
                tokens.push_back ({ TransformToken::Kind::Relation, *rel, chords_[i] });
            else
                tokens.push_back ({ TransformToken::Kind::Chord, Relation::P, chords_[i] });
        }

        if (tokens.size() > progressionTransformCap)
            tokens.erase (tokens.begin(),
                          tokens.begin() + static_cast<std::ptrdiff_t> (tokens.size()
                                                                        - progressionTransformCap));

        return tokens;
    }

private:
    std::vector<Triad> chords_;
};
}
