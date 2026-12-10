#include "Core/Fx/Reverb.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr std::array<double, Reverb::lineCount> lineSeconds{0.0297, 0.0371, 0.0411, 0.0437,
                                                            0.0533, 0.0599, 0.0677, 0.0797};
constexpr double shortestDecay = 0.3;
constexpr double longestDecay = 10.0;
constexpr double longestPreDelayMilliseconds = 200.0;
constexpr float dampingRange = 0.8f;
constexpr float inputGain = 0.35f;
constexpr float outputGain = 0.5f;
constexpr float reflection = 2.0f / Reverb::lineCount;
constexpr float denormalGuard = 1.0e-15f;
}

void Reverb::prepare(double rate)
{
    sampleRate = rate;
    amount.prepare(rate);

    for (std::size_t which = 0; which < lines.size(); ++which)
        lines[which].samples.assign(static_cast<std::size_t>(std::lround(lineSeconds[which] * rate)), 0.0f);

    preDelay.assign(static_cast<std::size_t>(std::lround(longestPreDelayMilliseconds * 0.001 * rate)) + 1, 0.0f);
    reset();
}

void Reverb::reset() noexcept
{
    for (auto& line : lines)
    {
        std::fill(line.samples.begin(), line.samples.end(), 0.0f);
        line.index = 0;
        line.state = 0.0f;
    }

    std::fill(preDelay.begin(), preDelay.end(), 0.0f);
    preIndex = 0;
    amount.reset(current.on ? current.mix : 0.0f);
}

void Reverb::set(const ReverbSettings& settings) noexcept
{
    current = settings;
    amount.setTarget(settings.on ? settings.mix : 0.0f);
    dampingCoefficient = std::clamp(settings.damping, 0.0f, 1.0f) * dampingRange;
    preLength = std::clamp(static_cast<int>(std::lround(settings.preDelayMilliseconds * 0.001 * sampleRate)), 0,
                           std::max(0, static_cast<int>(preDelay.size()) - 1));
    const double decay =
        shortestDecay * std::pow(longestDecay / shortestDecay, static_cast<double>(std::clamp(settings.size, 0.0f, 1.0f)));

    for (auto& line : lines)
        line.gain = static_cast<float>(
            std::pow(10.0, -3.0 * static_cast<double>(line.samples.size()) / (decay * sampleRate)));
}

void Reverb::process(float* left, float* right, int count) noexcept
{
    if (amount.value() == 0.0f && !amount.isSmoothing())
        return;

    const int capacity = static_cast<int>(preDelay.size());

    for (int index = 0; index < count; ++index)
    {
        const float wetAmount = amount.next();
        preDelay[static_cast<std::size_t>(preIndex)] = 0.5f * (left[index] + right[index]);
        const float input = preDelay[static_cast<std::size_t>((preIndex - preLength + capacity) % capacity)] * inputGain;
        preIndex = (preIndex + 1) % capacity;

        std::array<float, lineCount> outputs{};
        float sum = 0.0f;

        for (std::size_t which = 0; which < lines.size(); ++which)
        {
            auto& line = lines[which];
            const float delayed = line.samples[static_cast<std::size_t>(line.index)];
            line.state = delayed + (line.state - delayed) * dampingCoefficient + denormalGuard;
            outputs[which] = line.state * line.gain;
            sum += outputs[which];
        }

        float wetLeft = 0.0f;
        float wetRight = 0.0f;

        for (std::size_t which = 0; which < lines.size(); ++which)
        {
            auto& line = lines[which];
            const float sign = which % 2 == 0 ? 1.0f : -1.0f;
            line.samples[static_cast<std::size_t>(line.index)] = outputs[which] - reflection * sum + input * sign;
            line.index = line.index + 1 == static_cast<int>(line.samples.size()) ? 0 : line.index + 1;
            (which % 4 < 2 ? wetLeft : wetRight) += outputs[which] * sign;
        }

        const float middle = 0.5f * (wetLeft + wetRight);
        const float side = 0.5f * (wetLeft - wetRight) * current.width;
        left[index] += ((middle + side) * outputGain - left[index]) * wetAmount;
        right[index] += ((middle - side) * outputGain - right[index]) * wetAmount;
    }
}
}
