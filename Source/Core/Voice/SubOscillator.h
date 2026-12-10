#pragma once

#include "Core/Wave/Oscillator.h"

namespace ASM
{
enum class SubShape
{
    sine,
    triangle,
    square
};

struct SubSettings
{
    SubShape shape = SubShape::sine;
    float frequency = 440.0f;
    int octave = -1;
    float level = 0.5f;
    bool direct = false;
};

inline constexpr int lowestSubOctave = -2;

class SubOscillator
{
public:
    void prepare(double sampleRate) noexcept;
    void start() noexcept;
    void render(const Wavetable& shapes, const SubSettings& settings, float* mono, int count) noexcept;

private:
    Oscillator oscillator;
    Random random;
};
}
