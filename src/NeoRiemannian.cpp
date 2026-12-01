#include "NeoRiemannian.h"

#include <cmath>

namespace tonnetz
{
namespace
{
int wrap12 (int value)
{
    return ((value % 12) + 12) % 12;
}
}

int pitchClass (int u, int v)
{
    // Rows move by a minor third: v - 1 is -3 semitones from v.
    return wrap12 (7 * u + 3 * v);
}

std::array<int, 3> trianglePitchClasses (const Triangle& t)
{
    const int p = pitchClass (t.u, t.v);

    // Up-triangle (minor) nodes: (u,v), (u+1,v), (u,v+1) -> {p, p+7, p+3}.
    if (t.mode == Mode::Minor)
        return { p, wrap12 (p + 7), wrap12 (p + 3) };

    // Down-triangle (major) nodes: (u+1,v), (u,v+1), (u+1,v+1)
    // -> {p+7, p+3, p+10}.
    return { wrap12 (p + 7), wrap12 (p + 3), wrap12 (p + 10) };
}

int triangleRoot (const Triangle& t)
{
    const int p = pitchClass (t.u, t.v);

    return t.mode == Mode::Major ? wrap12 (p + 3) : p;
}

std::array<Triangle, 3> edgeNeighbors (const Triangle& t)
{
    // Physical adjacency is unchanged; up = minor, down = major.
    if (t.mode == Mode::Major)
        return { Triangle { t.u, t.v, Mode::Minor },
                 Triangle { t.u + 1, t.v, Mode::Minor },
                 Triangle { t.u, t.v + 1, Mode::Minor } };

    return { Triangle { t.u, t.v, Mode::Major },
             Triangle { t.u - 1, t.v, Mode::Major },
             Triangle { t.u, t.v - 1, Mode::Major } };
}

std::optional<Relation> relation (const Triangle& a, const Triangle& b)
{
    if (a.mode == b.mode)
        return std::nullopt;

    const int delta = wrap12 (triangleRoot (b) - triangleRoot (a));

    if (a.mode == Mode::Major)
    {
        if (delta == 0) return Relation::P;
        if (delta == 4) return Relation::L;
        if (delta == 9) return Relation::R;
    }
    else
    {
        if (delta == 0) return Relation::P;
        if (delta == 3) return Relation::R;
        if (delta == 8) return Relation::L;
    }

    return std::nullopt;
}

Triangle triangleAt (double uf, double vf)
{
    const double fu = std::floor (uf);
    const double fv = std::floor (vf);
    const double a = uf - fu;
    const double b = vf - fv;

    // a + b < 1 is the up-triangle (minor); the diagonal belongs to the
    // down-triangle (major).
    const auto mode = a + b < 1.0 ? Mode::Minor : Mode::Major;

    return { static_cast<int> (fu), static_cast<int> (fv), mode };
}

Triangle triangleForTriad (int rootPc, Mode mode)
{
    // 7 is its own inverse mod 12, so the u whose node is pitch class p is 7*p.
    // Minor (up) roots at its base node: p == rootPc.
    if (mode == Mode::Minor)
        return { wrap12 (7 * rootPc), 0, Mode::Minor };

    // Major (down) roots three semitones above its base node: p == rootPc - 3.
    return { wrap12 (7 * wrap12 (rootPc - 3)), 0, Mode::Major };
}

std::pair<double, double> latticeFromLocal (double x, double y, double cell)
{
    const double v = -y / ((std::sqrt (3.0) / 2.0) * cell);
    const double u = x / cell - 0.5 * v;

    return { u, v };
}
}