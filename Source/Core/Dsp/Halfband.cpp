#include "Core/Dsp/Halfband.h"

#include "Core/Dsp/Math.h"

namespace ASM
{
namespace
{
constexpr double kaiserBeta = 8.0;
constexpr int besselTerms = 32;

double besselZero(double x) noexcept
{
    double term = 1.0;
    double sum = 1.0;

    for (int index = 1; index < besselTerms; ++index)
    {
        const double factor = x / (2.0 * index);
        term *= factor * factor;
        sum += term;
    }

    return sum;
}
}

Halfband::Halfband() noexcept
{
    double sum = 0.0;
    std::array<double, tapCount> design{};

    for (int index = 0; index < tapCount; ++index)
    {
        const int offset = index - centre;
        const double ratio = static_cast<double>(offset) / centre;
        const double window = besselZero(kaiserBeta * std::sqrt(1.0 - ratio * ratio)) / besselZero(kaiserBeta);
        const double sinc = offset == 0 ? 0.5 : std::sin(pi * offset / 2.0) / (pi * offset);
        design[static_cast<std::size_t>(index)] = sinc * window;
        sum += sinc * window;
    }

    for (std::size_t index = 0; index < taps.size(); ++index)
        taps[index] = static_cast<float>(design[index] / sum);
}

void Halfband::reset() noexcept
{
    history.fill(0.0f);
    writeIndex = 0;
}

void Halfband::push(float input) noexcept
{
    writeIndex = (writeIndex + 1) & historyMask;
    history[static_cast<std::size_t>(writeIndex)] = input;
}

float Halfband::convolve() const noexcept
{
    const auto at = [this](int delay) { return history[static_cast<std::size_t>((writeIndex - delay) & historyMask)]; };
    float sum = taps[centre] * at(centre);

    for (int offset = 1; offset <= centre; offset += 2)
        sum += taps[static_cast<std::size_t>(centre + offset)] * (at(centre - offset) + at(centre + offset));

    return sum;
}

float Halfband::process(float input) noexcept
{
    push(input);
    return convolve();
}

void Halfband::upsample(float input, float& first, float& second) noexcept
{
    first = process(input * 2.0f);
    second = process(0.0f);
}

float Halfband::downsample(float first, float second) noexcept
{
    push(first);
    const float output = convolve();
    push(second);
    return output;
}
}
