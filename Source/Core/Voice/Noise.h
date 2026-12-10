#pragma once

#include "Core/Dsp/Random.h"

#include <array>
#include <cstdint>

namespace ASM
{
enum class NoiseType
{
    white,
    pink,
    click,
    burst
};

struct NoiseSettings
{
    NoiseType type = NoiseType::white;
    float level = 0.25f;
    float tone = 0.0f;
};

class Noise
{
public:
    void prepare(double sampleRate) noexcept;
    void start(std::uint64_t seed) noexcept;
    void render(const NoiseSettings& settings, float* mono, int count) noexcept;

private:
    float source(NoiseType type) noexcept;
    float pink() noexcept;

    Random random;
    std::array<float, 7> pinkState{};
    float toneState = 0.0f;
    float burstGain = 1.0f;
    float burstDecay = 0.0f;
    int clickLength = 48;
    int age = 0;
    double sampleRate = 48000.0;
};
}
