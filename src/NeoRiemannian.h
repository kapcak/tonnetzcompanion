#pragma once

#include <array>
#include <optional>
#include <utility>

namespace tonnetz
{
enum class Mode { Major, Minor };
enum class Relation { P, L, R };

struct Triangle
{
    int u;
    int v;
    Mode mode;
};

inline bool operator== (const Triangle& a, const Triangle& b)
{
    return a.u == b.u && a.v == b.v && a.mode == b.mode;
}

int pitchClass (int u, int v);

std::array<int, 3> trianglePitchClasses (const Triangle& t);
int triangleRoot (const Triangle& t);

std::array<Triangle, 3> edgeNeighbors (const Triangle& t);

std::optional<Relation> relation (const Triangle& a, const Triangle& b);

Triangle triangleAt (double uf, double vf);

// Canonical lattice cell for a triad: an up-triangle on v = 0 for major,
// a down-triangle on v = 0 for minor.
Triangle triangleForTriad (int rootPc, Mode mode);

std::pair<double, double> latticeFromLocal (double x, double y, double cell);
}
