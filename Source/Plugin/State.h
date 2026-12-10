#pragma once

#include "Core/Library/Patch.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <optional>

namespace ASM
{
inline constexpr int stateVersion = 1;

struct PluginState
{
    Patch patch = Patch::defaults();
    juce::String presetId;
    double editorScale = 1.0;
};

void writeState(const PluginState& state, juce::MemoryBlock& destination);
std::optional<PluginState> readState(const void* data, int sizeInBytes);
}
