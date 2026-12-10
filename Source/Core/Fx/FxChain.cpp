#include "Core/Fx/FxChain.h"

#include "Core/Dsp/Division.h"

#include <algorithm>

namespace ASM
{
namespace
{
float modulated(const Patch& patch, int index, const ModOffsets& offsets, ModDestination destination,
                float highest = 1.0f) noexcept
{
    return modulateLinear(patch.get(index), offsets[static_cast<std::size_t>(destination)], 0.0f, highest);
}

DistortionSettings readDistortion(const Patch& patch, const ModOffsets& offsets) noexcept
{
    const auto index = [](int field) { return Index::distortion + field; };
    DistortionSettings settings;
    settings.on = patch.enabled(index(Field::distOn));
    settings.mode = static_cast<DistortionMode>(patch.integer(index(Field::distMode)));
    settings.drive = modulated(patch, index(Field::distDrive), offsets, ModDestination::distortionDrive);
    settings.tone = patch.get(index(Field::distTone));
    settings.mix = modulated(patch, index(Field::distMix), offsets, ModDestination::distortionMix);
    return settings;
}

ChorusSettings readChorus(const Patch& patch, const ModOffsets& offsets) noexcept
{
    const auto index = [](int field) { return Index::chorus + field; };
    ChorusSettings settings;
    settings.on = patch.enabled(index(Field::chorusOn));
    settings.mode = static_cast<ChorusMode>(patch.integer(index(Field::chorusMode)));
    settings.rate = patch.get(index(Field::chorusRate));
    settings.depth = patch.get(index(Field::chorusDepth));
    settings.feedback = patch.get(index(Field::chorusFeedback));
    settings.width = patch.get(index(Field::chorusWidth));
    settings.mix = modulated(patch, index(Field::chorusMix), offsets, ModDestination::chorusMix);
    return settings;
}

DelaySettings readDelay(const Patch& patch, const ModOffsets& offsets, double bpm) noexcept
{
    constexpr float highestFeedback = 0.95f;
    const auto index = [](int field) { return Index::delay + field; };
    const double synced = divisionBeats(patch.integer(index(Field::delayDivision))) * secondsPerMinute / bpm;
    const double free = patch.get(index(Field::delayTime)) * 0.001;

    DelaySettings settings;
    settings.on = patch.enabled(index(Field::delayOn));
    settings.seconds = static_cast<float>(patch.enabled(index(Field::delaySync)) ? synced : free);
    settings.feedback =
        modulated(patch, index(Field::delayFeedback), offsets, ModDestination::delayFeedback, highestFeedback);
    settings.pingPong = patch.enabled(index(Field::delayPingPong));
    settings.lowCut = patch.get(index(Field::delayLowCut));
    settings.highCut = patch.get(index(Field::delayHighCut));
    settings.mix = modulated(patch, index(Field::delayMix), offsets, ModDestination::delayMix);
    return settings;
}

ReverbSettings readReverb(const Patch& patch, const ModOffsets& offsets) noexcept
{
    const auto index = [](int field) { return Index::reverb + field; };
    ReverbSettings settings;
    settings.on = patch.enabled(index(Field::reverbOn));
    settings.size = modulated(patch, index(Field::reverbSize), offsets, ModDestination::reverbSize);
    settings.damping = patch.get(index(Field::reverbDamping));
    settings.preDelayMilliseconds = patch.get(index(Field::reverbPreDelay));
    settings.width = patch.get(index(Field::reverbWidth));
    settings.mix = modulated(patch, index(Field::reverbMix), offsets, ModDestination::reverbMix);
    return settings;
}
}

void FxChain::prepare(double sampleRate)
{
    distortion.prepare(sampleRate);
    chorus.prepare(sampleRate);
    delay.prepare(sampleRate);
    reverb.prepare(sampleRate);
}

void FxChain::reset() noexcept
{
    distortion.reset();
    chorus.reset();
    delay.reset();
    reverb.reset();
}

void FxChain::set(const Patch& patch, const ModOffsets& offsets, double bpm) noexcept
{
    distortion.set(readDistortion(patch, offsets));
    chorus.set(readChorus(patch, offsets));
    delay.set(readDelay(patch, offsets, bpm));
    reverb.set(readReverb(patch, offsets));
}

void FxChain::process(float* left, float* right, int count) noexcept
{
    distortion.process(left, right, count);
    chorus.process(left, right, count);
    delay.process(left, right, count);
    reverb.process(left, right, count);
}
}
