#include "Core/Fx/Distortion.h"

#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr float driveRange = 15.0f;
constexpr float tubeBias = 0.2f;
constexpr float highestBits = 12.0f;
constexpr float lowestBits = 3.0f;
constexpr double darkestTone = 500.0;
constexpr double brightestTone = 20000.0;
constexpr int referencePoints = 64;
constexpr float referenceLevel = 0.25118864f;

float shape(DistortionMode mode, float input, float drive) noexcept
{
    const float gain = 1.0f + driveRange * drive;

    switch (mode)
    {
        case DistortionMode::soft:
            return std::tanh(input * gain);

        case DistortionMode::hard:
            return std::clamp(input * gain, -1.0f, 1.0f);

        case DistortionMode::tube:
            return std::tanh(input * gain + tubeBias) - std::tanh(tubeBias);

        case DistortionMode::fold:
            return std::sin(input * gain * static_cast<float>(pi / 2.0));

        case DistortionMode::bitCrush:
        {
            const float steps = std::exp2(highestBits - (highestBits - lowestBits) * drive - 1.0f);
            return std::round(input * steps) / steps;
        }
    }

    return input;
}

float makeupGain(DistortionMode mode, float drive) noexcept
{
    float reference = 0.0f;
    float shaped = 0.0f;
    float mean = 0.0f;
    std::array<float, referencePoints> output{};

    for (int index = 0; index < referencePoints; ++index)
    {
        const float input = referenceLevel * std::sin(static_cast<float>(twoPi) * (static_cast<float>(index) + 0.5f)
                                                      / referencePoints);
        output[static_cast<std::size_t>(index)] = shape(mode, input, drive);
        mean += output[static_cast<std::size_t>(index)] / referencePoints;
        reference += input * input;
    }

    for (const float value : output)
        shaped += (value - mean) * (value - mean);

    constexpr float silence = 1.0e-9f;
    return shaped > silence ? std::sqrt(reference / shaped) : 1.0f;
}
}

void Distortion::prepare(double rate) noexcept
{
    sampleRate = rate;
    amount.prepare(rate);
    reset();
}

void Distortion::reset() noexcept
{
    for (auto& channel : channels)
    {
        channel.up.reset();
        channel.down.reset();
        channel.dry.fill(0.0f);
        channel.toneState = 0.0f;
    }

    amount.reset(current.on ? 1.0f : 0.0f);
    writeIndex = 0;
}

void Distortion::set(const DistortionSettings& settings) noexcept
{
    current = settings;
    amount.setTarget(settings.on ? 1.0f : 0.0f);
    makeup = makeupGain(settings.mode, settings.drive);
    const double cutoff = darkestTone * std::pow(brightestTone / darkestTone, static_cast<double>(settings.tone));
    toneCoefficient =
        static_cast<float>(1.0 - std::exp(-twoPi * std::min(cutoff, 0.45 * sampleRate) / sampleRate));
}

float Distortion::processWet(Channel& channel, float input) noexcept
{
    float first = 0.0f;
    float second = 0.0f;
    channel.up.upsample(input, first, second);
    first = shape(current.mode, first, current.drive);
    second = shape(current.mode, second, current.drive);
    const float wet = channel.down.downsample(first, second) * makeup;
    channel.toneState += toneCoefficient * (wet - channel.toneState);
    return current.tone >= 1.0f ? wet : channel.toneState;
}

void Distortion::process(float* left, float* right, int count) noexcept
{
    if (amount.value() == 0.0f && !amount.isSmoothing())
        return;

    const std::array<float*, 2> buffers{left, right};

    for (int index = 0; index < count; ++index)
    {
        const float engaged = amount.next();

        for (std::size_t side = 0; side < channels.size(); ++side)
        {
            auto& channel = channels[side];
            float& sample = buffers[side][index];
            const float delayed = channel.dry[static_cast<std::size_t>(writeIndex)];
            channel.dry[static_cast<std::size_t>(writeIndex)] = sample;
            const float wet = processWet(channel, sample);
            const float mixed = delayed + (wet - delayed) * current.mix;
            sample += (mixed - sample) * engaged;
        }

        writeIndex = (writeIndex + 1) % latency;
    }
}
}
