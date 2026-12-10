#include "Core/Voice/Lfo.h"

#include "Core/Dsp/Division.h"
#include "Core/Dsp/Math.h"
#include "Core/Dsp/Random.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr double lastCyclePosition = 1.0 - 1.0e-6;

float heldValue(std::int64_t cycle, std::uint64_t seed) noexcept
{
    constexpr std::uint64_t spread = 0xd1b54a32d192ed03ULL;
    Random random(seed + static_cast<std::uint64_t>(cycle) * spread);
    return random.bipolar();
}
}

float lfoRateHz(const LfoSettings& settings, double bpm) noexcept
{
    if (!settings.sync)
        return std::clamp(settings.rate, lowestLfoRate, highestLfoRate);

    return static_cast<float>(bpm / (secondsPerMinute * divisionBeats(settings.division)));
}

float lfoValue(LfoShape shape, double cycles, std::uint64_t seed) noexcept
{
    const double whole = std::floor(cycles);
    const auto position = static_cast<float>(cycles - whole);
    const auto cycle = static_cast<std::int64_t>(whole);

    switch (shape)
    {
        case LfoShape::sine:
            return std::sin(static_cast<float>(twoPi) * position);

        case LfoShape::triangle:
            return position < 0.25f ? 4.0f * position
                                    : (position < 0.75f ? 2.0f - 4.0f * position : 4.0f * position - 4.0f);

        case LfoShape::sawUp:
            return 2.0f * position - 1.0f;

        case LfoShape::sawDown:
            return 1.0f - 2.0f * position;

        case LfoShape::square:
            return position < 0.5f ? 1.0f : -1.0f;

        case LfoShape::sampleAndHold:
            return heldValue(cycle, seed);

        case LfoShape::smoothRandom:
        {
            const float from = heldValue(cycle, seed);
            const float to = heldValue(cycle + 1, seed);
            const float eased = position * position * (3.0f - 2.0f * position);
            return from + (to - from) * eased;
        }
    }

    return 0.0f;
}

void Lfo::start(std::uint64_t seed) noexcept
{
    cycles = 0.0;
    elapsed = 0;
    randomSeed = seed;
}

void Lfo::advance(int samples, double rateHz, const LfoSettings& settings, double sampleRate) noexcept
{
    const auto delaySamples = static_cast<std::int64_t>(std::llround(settings.delay * sampleRate));
    const std::int64_t before = elapsed;
    elapsed += samples;
    const std::int64_t running = elapsed - std::max(before, delaySamples);

    if (running > 0)
        cycles += static_cast<double>(running) * rateHz / sampleRate;
}

float Lfo::value(const LfoSettings& settings, double freeCycles, double sampleRate) const noexcept
{
    if (elapsed < static_cast<std::int64_t>(std::llround(settings.delay * sampleRate)))
        return 0.0f;

    double position = settings.mode == LfoMode::free ? freeCycles : cycles;

    if (settings.mode == LfoMode::oneShot)
        position = std::min(position, lastCyclePosition);

    const std::uint64_t seed = settings.mode == LfoMode::free ? 0 : randomSeed;
    return lfoValue(settings.shape, position + settings.phase, seed);
}
}
