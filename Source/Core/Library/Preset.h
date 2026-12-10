#pragma once

#include "Core/Library/Patch.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace ASM
{
inline constexpr int presetFormat = 1;
inline constexpr int categoryCount = 9;
inline constexpr std::array<std::string_view, categoryCount> presetCategories{
    "Bass", "Lead", "Pad", "Pluck", "Keys", "Arp", "FX", "Atmosphere", "Drum"};

struct ParameterValue
{
    int index = 0;
    float value = 0.0f;
};

struct PresetInfo
{
    std::string id;
    std::string name;
    std::string category;
    std::string subcategory;
    std::vector<std::string> tags;
    bool factory = false;
};

struct Preset
{
    PresetInfo info;
    std::vector<ParameterValue> values;

    Patch toPatch() const
    {
        Patch patch = Patch::defaults();

        for (const auto& entry : values)
            patch.set(entry.index, entry.value);

        return patch;
    }
};

inline std::vector<ParameterValue> differences(const Patch& patch)
{
    const Patch reference = Patch::defaults();
    std::vector<ParameterValue> result;

    for (int index = 0; index < Index::count; ++index)
        if (patch.get(index) != reference.get(index))
            result.push_back({index, patch.get(index)});

    return result;
}
}
