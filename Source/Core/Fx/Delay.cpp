#include "Core/Fx/Delay.h"

#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr double glideSeconds = 0.05;

float onePole(double cutoff, double sampleRate) noexcept
{
    return static_cast<float>(1.0 - std::exp(-twoPi * std::min(cutoff, 0.45 * sampleRate) / sampleRate));
}
}

void Delay::prepare(double rate)
{
    sampleRate = rate;
    length = static_cast<int>(std::ceil(maximumSeconds * rate)) + 2;
    glideCoefficient = 1.0 - std::exp(-1.0 / (glideSeconds * rate));
    amount.prepare(rate);

    for (auto& channel : channels)
        channel.line.assign(static_cast<std::size_t>(length), 0.0f);

    reset();
}

void Delay::reset() noexcept
{
    for (auto& channel : channels)
    {
        std::fill(channel.line.begin(), channel.line.end(), 0.0f);
        channel.lowState = 0.0f;
        channel.highState = 0.0f;
    }

    amount.reset(current.on ? current.mix : 0.0f);
    writeIndex = 0;
    fresh = true;
}

void Delay::set(const DelaySettings& settings) noexcept
{
    current = settings;
    amount.setTarget(settings.on ? settings.mix : 0.0f);
    targetSamples = std::clamp(settings.seconds * sampleRate, 1.0, maximumSeconds * sampleRate);

    if (std::abs(targetSamples - std::round(targetSamples)) < 1.0e-2)
        targetSamples = std::round(targetSamples);

    lowCoefficient = onePole(settings.lowCut, sampleRate);
    highCoefficient = onePole(settings.highCut, sampleRate);
}

float Delay::read(const Channel& channel) const noexcept
{
    double position = static_cast<double>(writeIndex) - delaySamples;

    if (position < 0.0)
        position += length;

    const int index = static_cast<int>(position);
    const auto fraction = static_cast<float>(position - index);
    const float older = channel.line[static_cast<std::size_t>(index)];
    const float newer = channel.line[static_cast<std::size_t>(index + 1 == length ? 0 : index + 1)];
    return older + (newer - older) * fraction;
}

float Delay::filter(Channel& channel, float input) noexcept
{
    channel.highState += highCoefficient * (input - channel.highState);
    channel.lowState += lowCoefficient * (channel.highState - channel.lowState);
    return channel.highState - channel.lowState;
}

void Delay::process(float* left, float* right, int count) noexcept
{
    if (amount.value() == 0.0f && !amount.isSmoothing())
    {
        fresh = true;
        return;
    }

    if (fresh)
        delaySamples = targetSamples;

    fresh = false;
    const float feedback = std::clamp(current.feedback, 0.0f, 0.95f);

    for (int index = 0; index < count; ++index)
    {
        const float wetAmount = amount.next();
        delaySamples += (targetSamples - delaySamples) * glideCoefficient;
        const float echoLeft = read(channels[0]);
        const float echoRight = read(channels[1]);
        const float returnLeft = filter(channels[0], echoLeft) * feedback;
        const float returnRight = filter(channels[1], echoRight) * feedback;
        const auto position = static_cast<std::size_t>(writeIndex);

        if (current.pingPong)
        {
            channels[0].line[position] = 0.5f * (left[index] + right[index]) + returnRight;
            channels[1].line[position] = returnLeft;
        }
        else
        {
            channels[0].line[position] = left[index] + returnLeft;
            channels[1].line[position] = right[index] + returnRight;
        }

        left[index] += echoLeft * wetAmount;
        right[index] += echoRight * wetAmount;
        writeIndex = writeIndex + 1 == length ? 0 : writeIndex + 1;
    }
}
}
