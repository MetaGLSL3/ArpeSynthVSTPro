#pragma once

#include "Core/Dsp/Halfband.h"
#include "Core/Dsp/Smoother.h"

#include <array>

namespace ASM
{
enum class DistortionMode
{
    soft,
    hard,
    tube,
    fold,
    bitCrush
};

struct DistortionSettings
{
    bool on = false;
    DistortionMode mode = DistortionMode::soft;
    float drive = 0.3f;
    float tone = 1.0f;
    float mix = 1.0f;
};

class Distortion
{
public:
    static constexpr int latency = 31;

    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void set(const DistortionSettings& settings) noexcept;
    void process(float* left, float* right, int count) noexcept;

private:
    struct Channel
    {
        Halfband up;
        Halfband down;
        std::array<float, latency> dry{};
        float toneState = 0.0f;
    };

    float processWet(Channel& channel, float input) noexcept;

    std::array<Channel, 2> channels{};
    DistortionSettings current{};
    Smoother amount;
    float makeup = 1.0f;
    float toneCoefficient = 1.0f;
    int writeIndex = 0;
    double sampleRate = 48000.0;
};
}
