#pragma once

#include "Core/Dsp/Math.h"

#include <cmath>

namespace ASM
{
enum class WarpMode
{
    off,
    frequencyModulation,
    sync,
    phaseDistortion,
    bend
};

inline constexpr float syncRatioRange = 7.0f;
inline constexpr float distortionRange = 0.49f;
inline constexpr float bendDepth = 0.9f;
inline constexpr float modulationBandwidth = 4.0f;

inline bool needsOversampling(WarpMode mode) noexcept
{
    return mode == WarpMode::frequencyModulation || mode == WarpMode::sync;
}

inline float wrapPhase(float phase) noexcept
{
    return phase - std::floor(phase);
}

inline float warpPhase(WarpMode mode, float phase, float amount, float modulator) noexcept
{
    if (amount <= 0.0f)
        return phase;

    switch (mode)
    {
        case WarpMode::frequencyModulation:
            return wrapPhase(phase + amount * modulator);

        case WarpMode::sync:
            return wrapPhase(phase * (1.0f + syncRatioRange * amount));

        case WarpMode::phaseDistortion:
        {
            const float knee = 0.5f - distortionRange * amount;
            return phase < knee ? 0.5f * phase / knee : 0.5f + 0.5f * (phase - knee) / (1.0f - knee);
        }

        case WarpMode::bend:
        {
            constexpr float scale = bendDepth / static_cast<float>(twoPi);
            return wrapPhase(phase + amount * scale * std::sin(static_cast<float>(twoPi) * phase));
        }

        case WarpMode::off:
            break;
    }

    return phase;
}

inline float warpBandwidth(WarpMode mode, float amount) noexcept
{
    switch (mode)
    {
        case WarpMode::frequencyModulation:
            return 1.0f + modulationBandwidth * amount;

        case WarpMode::sync:
            return 1.0f + syncRatioRange * amount;

        case WarpMode::phaseDistortion:
            return 0.5f / (0.5f - distortionRange * amount);

        case WarpMode::bend:
            return 1.0f + amount;

        case WarpMode::off:
            break;
    }

    return 1.0f;
}
}
