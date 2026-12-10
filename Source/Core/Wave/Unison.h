#pragma once

#include <array>

namespace ASM
{
inline constexpr int maximumUnison = 16;

struct UnisonVoice
{
    float detuneRatio = 1.0f;
    float pan = 0.0f;
    float gain = 0.0f;
};

struct UnisonLayout
{
    std::array<UnisonVoice, maximumUnison> voices{};
    int count = 1;
};

UnisonLayout makeUnison(int count, float detune, float spread, float blend, float pan) noexcept;
}
