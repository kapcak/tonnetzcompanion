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
        { "Pop \xc2\xb7 I\xe2\x80\x93V\xe2\x80\x93vi\xe2\x80\x93IV (Axis)",
          { { 0, Mode::Major }, { 7, Mode::Major }, { 9, Mode::Minor }, { 5, Mode::Major } } },
        // 2: Am F C G
        { "Pop \xc2\xb7 vi\xe2\x80\x93IV\xe2\x80\x93I\xe2\x80\x93V (Sensitive)",
          { { 9, Mode::Minor }, { 5, Mode::Major }, { 0, Mode::Major }, { 7, Mode::Major } } },
        // 3: C Am F G
        { "Pop \xc2\xb7 I\xe2\x80\x93vi\xe2\x80\x93IV\xe2\x80\x93V (50s Doo-wop)",
          { { 0, Mode::Major }, { 9, Mode::Minor }, { 5, Mode::Major }, { 7, Mode::Major } } },
        // 4: C F G
        { "Pop \xc2\xb7 I\xe2\x80\x93IV\xe2\x80\x93V (Three-chord)",
          { { 0, Mode::Major }, { 5, Mode::Major }, { 7, Mode::Major } } },
        // 5: C G Am Em F C F G
        { "Baroque \xc2\xb7 Canon (Pachelbel)",
          { { 0, Mode::Major }, { 7, Mode::Major }, { 9, Mode::Minor }, { 4, Mode::Minor },
            { 5, Mode::Major }, { 0, Mode::Major }, { 5, Mode::Major }, { 7, Mode::Major } } },
        // 6: Dm G C
        { "Jazz \xc2\xb7 ii\xe2\x80\x93V\xe2\x80\x93I",
          { { 2, Mode::Minor }, { 7, Mode::Major }, { 0, Mode::Major } } },
        // 7: C Bb F C
        { "Rock \xc2\xb7 I\xe2\x80\x93" "bVII\xe2\x80\x93IV\xe2\x80\x93I (Mixolydian)",
          { { 0, Mode::Major }, { 10, Mode::Major }, { 5, Mode::Major }, { 0, Mode::Major } } },
        // 8: Am G F E (root = minor tonic)
        { "Rock \xc2\xb7 i\xe2\x80\x93VII\xe2\x80\x93VI\xe2\x80\x93V (Andalusian)",
          { { 0, Mode::Minor }, { 10, Mode::Major }, { 8, Mode::Major }, { 7, Mode::Major } } },
        // 9: Am F C G (root = minor tonic)
        { "Minor pop \xc2\xb7 i\xe2\x80\x93VI\xe2\x80\x93III\xe2\x80\x93VII",
          { { 0, Mode::Minor }, { 8, Mode::Major }, { 3, Mode::Major }, { 10, Mode::Major } } },
        // 10: F G Em Am
        { "J-pop \xc2\xb7 IV\xe2\x80\x93V\xe2\x80\x93iii\xe2\x80\x93vi (Royal Road)",
          { { 5, Mode::Major }, { 7, Mode::Major }, { 4, Mode::Minor }, { 9, Mode::Minor } } },
        // 11: Am F G C
        { "J-pop \xc2\xb7 vi\xe2\x80\x93IV\xe2\x80\x93V\xe2\x80\x93I (Komuro)",
          { { 9, Mode::Minor }, { 5, Mode::Major }, { 7, Mode::Major }, { 0, Mode::Major } } },
        // 12: F E Am
        { "J-pop \xc2\xb7 IV\xe2\x80\x93III7\xe2\x80\x93vi (Marusa)",
          { { 5, Mode::Major }, { 4, Mode::Major }, { 9, Mode::Minor } } },
        // 13: F Em Am Dm G
        { "J-pop \xc2\xb7 IV\xe2\x80\x93iii\xe2\x80\x93vi\xe2\x80\x93ii\xe2\x80\x93V (Evangelion)",
          { { 5, Mode::Major }, { 4, Mode::Minor }, { 9, Mode::Minor }, { 2, Mode::Minor },
            { 7, Mode::Major } } },
        // 14: Ab Bb C
        { "Game \xc2\xb7 bVI\xe2\x80\x93" "bVII\xe2\x80\x93I (Mario)",
          { { 8, Mode::Major }, { 10, Mode::Major }, { 0, Mode::Major } } },
        // 15: C Bb Ab G
        { "Game \xc2\xb7 I\xe2\x80\x93" "bVII\xe2\x80\x93" "bVI\xe2\x80\x93V (Zelda)",
          { { 0, Mode::Major }, { 10, Mode::Major }, { 8, Mode::Major }, { 7, Mode::Major } } },
        // 16: Bb C Dm (root = minor tonic)
        { "Film \xc2\xb7 VI\xe2\x80\x93VII\xe2\x80\x93i (Epic rise)",
          { { 8, Mode::Major }, { 10, Mode::Major }, { 0, Mode::Minor } } },
        // 17: F G Am (root = minor tonic)
        { "Film \xc2\xb7 IV\xe2\x80\x93V\xe2\x80\x93vi (Interstellar)",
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
