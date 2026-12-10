#pragma once

#include <cstdint>

namespace ASM
{
enum class LfoShape
{
    sine,
    triangle,
    sawUp,
    sawDown,
    square,
    sampleAndHold,
    smoothRandom
};

enum class LfoMode
{
    free,
    retrigger,
    oneShot
};

struct LfoSettings
{
    LfoShape shape = LfoShape::sine;
    bool sync = true;
    float rate = 2.0f;
    int division = 15;
    float phase = 0.0f;
    float delay = 0.0f;
    LfoMode mode = LfoMode::retrigger;
};

inline constexpr float lowestLfoRate = 0.01f;
inline constexpr float highestLfoRate = 40.0f;

float lfoRateHz(const LfoSettings& settings, double bpm) noexcept;
float lfoValue(LfoShape shape, double cycles, std::uint64_t seed) noexcept;

class Lfo
{
public:
    void start(std::uint64_t seed) noexcept;
    void advance(int samples, double rateHz, const LfoSettings& settings, double sampleRate) noexcept;
    float value(const LfoSettings& settings, double freeCycles, double sampleRate) const noexcept;

private:
    double cycles = 0.0;
    std::int64_t elapsed = 0;
    std::uint64_t randomSeed = 0;
};
}
