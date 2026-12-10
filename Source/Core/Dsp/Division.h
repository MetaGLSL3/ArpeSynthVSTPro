#pragma once

#include <algorithm>
#include <array>

namespace ASM
{
inline constexpr int divisionBaseCount = 10;
inline constexpr int divisionModifiers = 3;
inline constexpr int divisionCount = divisionBaseCount * divisionModifiers;
inline constexpr double secondsPerMinute = 60.0;

inline constexpr std::array<double, divisionBaseCount> divisionBaseBeats{32.0, 16.0, 8.0, 4.0, 2.0,
                                                                        1.0,  0.5,  0.25, 0.125, 0.0625};

constexpr int divisionIndex(int base, int modifier) noexcept
{
    return base * divisionModifiers + modifier;
}

inline constexpr int quarterDivision = divisionIndex(5, 0);
inline constexpr int eighthDivision = divisionIndex(6, 0);
inline constexpr int sixteenthDivision = divisionIndex(7, 0);

inline double divisionBeats(int index) noexcept
{
    constexpr std::array<double, divisionModifiers> factors{1.0, 1.5, 2.0 / 3.0};
    const int clamped = std::clamp(index, 0, divisionCount - 1);
    return divisionBaseBeats[static_cast<std::size_t>(clamped / divisionModifiers)]
           * factors[static_cast<std::size_t>(clamped % divisionModifiers)];
}
}
