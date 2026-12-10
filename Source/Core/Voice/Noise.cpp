#include "Core/Voice/Noise.h"

#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr double clickSeconds = 0.001;
constexpr double burstSeconds = 0.03;
constexpr double darkestCutoff = 200.0;
constexpr double brightestCutoff = 20000.0;
constexpr double lowestHighPass = 20.0;
constexpr double highestHighPass = 5000.0;
constexpr float pinkScale = 0.11f;

struct PinkPole
{
    float feedback;
    float gain;
};

constexpr std::array<PinkPole, 6> pinkPoles{{{0.99886f, 0.0555179f}, {0.99332f, 0.0750759f},
                                             {0.96900f, 0.1538520f}, {0.86650f, 0.3104856f},
                                             {0.55000f, 0.5329522f}, {-0.7616f, -0.0168980f}}};
}

void Noise::prepare(double rate) noexcept
{
    sampleRate = rate;
    clickLength = std::max(1, static_cast<int>(std::lround(clickSeconds * rate)));
    burstDecay = static_cast<float>(std::exp(-1.0 / (burstSeconds * rate)));
}

void Noise::start(std::uint64_t seed) noexcept
{
    random.reseed(seed);
    pinkState.fill(0.0f);
    toneState = 0.0f;
    burstGain = 1.0f;
    age = 0;
}

float Noise::pink() noexcept
{
    constexpr float directGain = 0.5362f;
    constexpr float delayedGain = 0.115926f;
    const float white = random.bipolar();
    float sum = pinkState.back() + white * directGain;

    for (std::size_t index = 0; index < pinkPoles.size(); ++index)
    {
        pinkState[index] = pinkPoles[index].feedback * pinkState[index] + white * pinkPoles[index].gain;
        sum += pinkState[index];
    }

    pinkState.back() = white * delayedGain;
    return sum * pinkScale;
}

float Noise::source(NoiseType type) noexcept
{
    switch (type)
    {
        case NoiseType::pink:
            return pink();

        case NoiseType::click:
            return age < clickLength ? static_cast<float>(std::sin(pi * (age + 0.5) / clickLength)) : 0.0f;

        case NoiseType::burst:
        {
            const float value = random.bipolar() * burstGain;
            burstGain *= burstDecay;
            return value;
        }

        case NoiseType::white:
            break;
    }

    return random.bipolar();
}

void Noise::render(const NoiseSettings& settings, float* mono, int count) noexcept
{
    const float tone = std::clamp(settings.tone, -1.0f, 1.0f);
    const float depth = std::abs(tone);
    const double cutoff = tone < 0.0f ? brightestCutoff * std::pow(darkestCutoff / brightestCutoff, depth)
                                      : lowestHighPass * std::pow(highestHighPass / lowestHighPass, depth);
    const float coefficient = static_cast<float>(1.0 - std::exp(-twoPi * std::min(cutoff, 0.45 * sampleRate) / sampleRate));

    for (int index = 0; index < count; ++index)
    {
        const float input = source(settings.type);
        toneState += coefficient * (input - toneState);
        const float filtered = tone < 0.0f ? toneState : input - toneState;
        mono[index] += (input + (filtered - input) * std::min(1.0f, depth * 4.0f)) * settings.level;
        ++age;
    }
}
}
