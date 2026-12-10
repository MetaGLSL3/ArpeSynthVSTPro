#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace ASM
{
inline constexpr double pi = std::numbers::pi;
inline constexpr double twoPi = 2.0 * std::numbers::pi;
inline constexpr double referenceFrequency = 440.0;
inline constexpr double referenceNote = 69.0;
inline constexpr double semitonesPerOctave = 12.0;
inline constexpr double centsPerSemitone = 100.0;
inline constexpr double amplitudeDecibelScale = 20.0;

inline double noteToHz(double note) noexcept
{
    return referenceFrequency * std::exp2((note - referenceNote) / semitonesPerOctave);
}

inline double decibelsToGain(double decibels) noexcept
{
    return std::pow(10.0, decibels / amplitudeDecibelScale);
}

inline double gainToDecibels(double gain) noexcept
{
    constexpr double silence = 1.0e-12;
    return amplitudeDecibelScale * std::log10(std::max(gain, silence));
}

struct StereoGain
{
    float left;
    float right;
};

inline StereoGain equalPowerPan(float pan) noexcept
{
    const float angle = (std::clamp(pan, -1.0f, 1.0f) + 1.0f) * static_cast<float>(pi / 4.0);
    return {std::cos(angle), std::sin(angle)};
}
}
