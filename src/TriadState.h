#pragma once

#include <cstdint>

#include "NeoRiemannian.h"

namespace tonnetz
{
struct TriadState
{
    int rootPc = 0;
    Mode mode = Mode::Major;
    bool active = false;
};

inline std::uint16_t packTriad (int rootPc, Mode mode, bool active)
{
    return static_cast<std::uint16_t> ((rootPc & 0x0f)
                                       | (mode == Mode::Minor ? 0x10 : 0x00)
                                       | (active ? 0x100 : 0x00));
}

inline TriadState unpackTriad (std::uint16_t packed)
{
    return { packed & 0x0f,
             (packed & 0x10) != 0 ? Mode::Minor : Mode::Major,
             (packed & 0x100) != 0 };
}
}
