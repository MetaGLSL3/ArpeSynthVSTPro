#pragma once

#include "Core/Library/ParameterTable.h"

#include <array>

namespace ASM
{
struct Patch
{
    std::array<float, Index::count> values{};

    static Patch defaults()
    {
        Patch patch;
        const auto& table = parameterTable();

        for (std::size_t index = 0; index < patch.values.size(); ++index)
            patch.values[index] = table[index].defaultValue;

        return patch;
    }

    float get(int index) const noexcept { return values[static_cast<std::size_t>(index)]; }
    int integer(int index) const noexcept { return static_cast<int>(get(index) + (get(index) < 0.0f ? -0.5f : 0.5f)); }
    bool enabled(int index) const noexcept { return get(index) >= 0.5f; }
    void set(int index, float value) noexcept { values[static_cast<std::size_t>(index)] = value; }
};
}
