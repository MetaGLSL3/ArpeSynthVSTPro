#include "Core/Voice/ModMatrix.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
ModOffsets computeModulation(const ModSlots& slots, const ModSources& sources) noexcept
{
    ModOffsets offsets{};

    for (const auto& slot : slots)
    {
        if (slot.source == ModSource::none || slot.destination == ModDestination::none)
            continue;

        offsets[static_cast<std::size_t>(slot.destination)] +=
            slot.amount * sources[static_cast<std::size_t>(slot.source)];
    }

    return offsets;
}

float modulateLinear(float base, float offset, float lowest, float highest) noexcept
{
    return std::clamp(base + offset * (highest - lowest), lowest, highest);
}

float modulateExponential(float base, float offset, float lowest, float highest) noexcept
{
    const float scaled = offset == 0.0f ? base : base * std::pow(highest / lowest, offset);
    return std::clamp(scaled, lowest, highest);
}
}
