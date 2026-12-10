#pragma once

#include <array>

namespace ASM
{
enum class ModSource
{
    none,
    env1,
    env2,
    env3,
    lfo1,
    lfo2,
    lfo3,
    lfo4,
    velocity,
    keyTrack,
    modWheel,
    aftertouch,
    pitchBend,
    macro1,
    macro2,
    macro3,
    macro4,
    random,
    count
};

enum class ModDestination
{
    none,
    oscAWtPos,
    oscAWarp,
    oscAPitch,
    oscALevel,
    oscAPan,
    oscADetune,
    oscBWtPos,
    oscBWarp,
    oscBPitch,
    oscBLevel,
    oscBPan,
    oscBDetune,
    subLevel,
    noiseLevel,
    filter1Cutoff,
    filter1Resonance,
    filter1Drive,
    filter1Mix,
    filter2Cutoff,
    filter2Resonance,
    filter2Drive,
    filter2Mix,
    lfo1Rate,
    lfo2Rate,
    lfo3Rate,
    lfo4Rate,
    amp,
    pan,
    distortionMix,
    chorusMix,
    delayMix,
    reverbMix,
    distortionDrive,
    delayFeedback,
    reverbSize,
    count
};

inline constexpr int modSourceCount = static_cast<int>(ModSource::count);
inline constexpr int modDestinationCount = static_cast<int>(ModDestination::count);
inline constexpr int modSlotCount = 16;

struct ModSlot
{
    ModSource source = ModSource::none;
    ModDestination destination = ModDestination::none;
    float amount = 0.0f;
};

using ModSources = std::array<float, modSourceCount>;
using ModOffsets = std::array<float, modDestinationCount>;
using ModSlots = std::array<ModSlot, modSlotCount>;

ModOffsets computeModulation(const ModSlots& slots, const ModSources& sources) noexcept;
float modulateLinear(float base, float offset, float lowest, float highest) noexcept;
float modulateExponential(float base, float offset, float lowest, float highest) noexcept;
}
