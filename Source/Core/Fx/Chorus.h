#pragma once

#include "Core/Dsp/Smoother.h"

#include <array>
#include <vector>

namespace ASM
{
enum class ChorusMode
{
    chorus,
    dimension
};

struct ChorusSettings
{
    bool on = false;
    ChorusMode mode = ChorusMode::chorus;
    float rate = 0.8f;
    float depth = 0.5f;
    float feedback = 0.0f;
    float width = 1.0f;
    float mix = 0.5f;
};

class Chorus
{
public:
    void prepare(double sampleRate);
    void reset() noexcept;
    void set(const ChorusSettings& settings) noexcept;
    void process(float* left, float* right, int count) noexcept;

private:
    float read(int channel, double delaySamples) const noexcept;

    std::array<std::vector<float>, 2> lines;
    ChorusSettings current{};
    Smoother amount;
    double phase = 0.0;
    int writeIndex = 0;
    double sampleRate = 48000.0;
};
}
