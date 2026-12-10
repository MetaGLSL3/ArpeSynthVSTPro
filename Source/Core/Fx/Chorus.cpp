#include "Core/Fx/Chorus.h"

#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr int lineLength = 16384;
constexpr int lineMask = lineLength - 1;
constexpr double baseSeconds = 0.012;
constexpr double sweepSeconds = 0.008;
constexpr double dimensionSweep = 0.35;
constexpr double quadrature = 0.25;
constexpr double opposite = 0.5;
}

void Chorus::prepare(double rate)
{
    sampleRate = rate;
    amount.prepare(rate);

    for (auto& line : lines)
        line.assign(lineLength, 0.0f);

    reset();
}

void Chorus::reset() noexcept
{
    for (auto& line : lines)
        std::fill(line.begin(), line.end(), 0.0f);

    amount.reset(current.on ? current.mix : 0.0f);
    phase = 0.0;
    writeIndex = 0;
}

void Chorus::set(const ChorusSettings& settings) noexcept
{
    current = settings;
    amount.setTarget(settings.on ? settings.mix : 0.0f);
}

float Chorus::read(int channel, double delaySamples) const noexcept
{
    const double position = static_cast<double>(writeIndex + lineLength) - delaySamples;
    const int index = static_cast<int>(position);
    const auto fraction = static_cast<float>(position - index);
    const auto& line = lines[static_cast<std::size_t>(channel)];
    const float older = line[static_cast<std::size_t>(index & lineMask)];
    const float newer = line[static_cast<std::size_t>((index + 1) & lineMask)];
    return older + (newer - older) * fraction;
}

void Chorus::process(float* left, float* right, int count) noexcept
{
    if (amount.value() == 0.0f && !amount.isSmoothing())
        return;

    const bool dimension = current.mode == ChorusMode::dimension;
    const double offset = dimension ? opposite : quadrature * current.width;
    const double sweep = sweepSeconds * current.depth * (dimension ? dimensionSweep : 1.0);
    const float feedback = dimension ? 0.0f : std::clamp(current.feedback, 0.0f, 0.9f);

    for (int index = 0; index < count; ++index)
    {
        const float wetAmount = amount.next();
        const double first = (baseSeconds + sweep * std::sin(twoPi * phase)) * sampleRate;
        const double second = (baseSeconds + sweep * std::sin(twoPi * (phase + offset))) * sampleRate;
        const float wetLeft = read(0, first);
        const float wetRight = read(1, second);
        lines[0][static_cast<std::size_t>(writeIndex)] = left[index] + wetLeft * feedback;
        lines[1][static_cast<std::size_t>(writeIndex)] = right[index] + wetRight * feedback;

        const float middle = 0.5f * (wetLeft + wetRight);
        const float side = 0.5f * (wetLeft - wetRight) * current.width;
        left[index] += (middle + side - left[index]) * wetAmount;
        right[index] += (middle - side - right[index]) * wetAmount;

        writeIndex = (writeIndex + 1) & lineMask;
        phase += current.rate / sampleRate;
        phase -= std::floor(phase);
    }
}
}
