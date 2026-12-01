#pragma once

#include <vector>

#include "ChordDetector.h"

namespace tonnetz
{
struct PresetStep
{
    int offset;
    Mode mode;
};

struct Preset
{
    const char* label;
    std::vector<PresetStep> steps;
};

// Every entry is (semitone offset from the tonic, mode). The root is the tonal
// centre: the major tonic for major-key rows, the minor tonic for i-based rows.
// The first chord is NOT always the root. Examples below are in C major / A minor.
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> table {
        // 1: C G Am F
        { "Pop - I-V-vi-IV (Axis)",
          { { 0, Mode::Major }, { 7, Mode::Major }, { 9, Mode::Minor }, { 5, Mode::Major } } },
        // 2: Am F C G
        { "Pop - vi-IV-I-V (Sensitive)",
          { { 9, Mode::Minor }, { 5, Mode::Major }, { 0, Mode::Major }, { 7, Mode::Major } } },
        // 3: C Am F G
        { "Pop - I-vi-IV-V (50s Doo-wop)",
          { { 0, Mode::Major }, { 9, Mode::Minor }, { 5, Mode::Major }, { 7, Mode::Major } } },
        // 4: C F G
        { "Pop - I-IV-V (Three-chord)",
          { { 0, Mode::Major }, { 5, Mode::Major }, { 7, Mode::Major } } },
        // 5: C G Am Em F C F G
        { "Baroque - Canon (Pachelbel)",
          { { 0, Mode::Major }, { 7, Mode::Major }, { 9, Mode::Minor }, { 4, Mode::Minor },
            { 5, Mode::Major }, { 0, Mode::Major }, { 5, Mode::Major }, { 7, Mode::Major } } },
        // 6: Dm G C
        { "Jazz - ii-V-I",
          { { 2, Mode::Minor }, { 7, Mode::Major }, { 0, Mode::Major } } },
        // 7: C Bb F C
        { "Rock - I-" "bVII-IV-I (Mixolydian)",
          { { 0, Mode::Major }, { 10, Mode::Major }, { 5, Mode::Major }, { 0, Mode::Major } } },
        // 8: Am G F E (root = minor tonic)
        { "Rock - i-VII-VI-V (Andalusian)",
          { { 0, Mode::Minor }, { 10, Mode::Major }, { 8, Mode::Major }, { 7, Mode::Major } } },
        // 9: Am F C G (root = minor tonic)
        { "Minor pop - i-VI-III-VII",
          { { 0, Mode::Minor }, { 8, Mode::Major }, { 3, Mode::Major }, { 10, Mode::Major } } },
        // 10: F G Em Am
        { "J-pop - IV-V-iii-vi (Royal Road)",
          { { 5, Mode::Major }, { 7, Mode::Major }, { 4, Mode::Minor }, { 9, Mode::Minor } } },
        // 11: Am F G C
        { "J-pop - vi-IV-V-I (Komuro)",
          { { 9, Mode::Minor }, { 5, Mode::Major }, { 7, Mode::Major }, { 0, Mode::Major } } },
        // 12: F E Am
        { "J-pop - IV-III7-vi (Marusa)",
          { { 5, Mode::Major }, { 4, Mode::Major }, { 9, Mode::Minor } } },
        // 13: F Em Am Dm G
        { "J-pop - IV-iii-vi-ii-V (Evangelion)",
          { { 5, Mode::Major }, { 4, Mode::Minor }, { 9, Mode::Minor }, { 2, Mode::Minor },
            { 7, Mode::Major } } },
        // 14: Ab Bb C
        { "Game - bVI-" "bVII-I (Mario)",
          { { 8, Mode::Major }, { 10, Mode::Major }, { 0, Mode::Major } } },
        // 15: C Bb Ab G
        { "Game - I-" "bVII-" "bVI-V (Zelda)",
          { { 0, Mode::Major }, { 10, Mode::Major }, { 8, Mode::Major }, { 7, Mode::Major } } },
        // 16: Bb C Dm (root = minor tonic)
        { "Film - VI-VII-i (Epic rise)",
          { { 8, Mode::Major }, { 10, Mode::Major }, { 0, Mode::Minor } } },
        // 17: F G Am (root = minor tonic)
        { "Film - IV-V-vi (Interstellar)",
          { { 5, Mode::Major }, { 7, Mode::Major }, { 9, Mode::Minor } } }
    };

    return table;
}

inline std::vector<Triad> resolve (const Preset& preset, int rootPc)
{
    std::vector<Triad> triads;
    triads.reserve (preset.steps.size());

    for (const auto& step : preset.steps)
        triads.push_back ({ ((rootPc + step.offset) % 12 + 12) % 12, step.mode });

    return triads;
}
}
