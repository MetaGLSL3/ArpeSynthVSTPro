#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ASM
{
inline constexpr int parameterVersion = 1;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
