#pragma once

#include "Core/Library/Preset.h"

#include <juce_core/juce_core.h>

#include <optional>
#include <vector>

namespace ASM
{
std::optional<Preset> parsePreset(const juce::var& source);
std::optional<Preset> parsePresetText(const juce::String& text);
juce::String writePreset(const Preset& preset);
std::vector<Preset> readFactoryBank(const void* data, std::size_t size);
}
