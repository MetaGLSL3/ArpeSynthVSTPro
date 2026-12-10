#pragma once

#include "Core/Dsp/Smoother.h"

#include <array>
#include <vector>

namespace ASM
{
struct DelaySettings
{
    bool on = false;
    float seconds = 0.375f;
    float feedback = 0.35f;
    bool pingPong = false;
    float lowCut = 100.0f;
    float highCut = 8000.0f;
    float mix = 0.3f;
};

class Delay
{
public:
    static constexpr double maximumSeconds = 2.0;

    void prepare(double sampleRate);
    void reset() noexcept;
    void set(const DelaySettings& settings) noexcept;
    void process(float* left, float* right, int count) noexcept;

private:
    struct Channel
    {
        std::vector<float> line;
        float lowState = 0.0f;
        float highState = 0.0f;
    };

    float read(const Channel& channel) const noexcept;
    float filter(Channel& channel, float input) noexcept;

    std::array<Channel, 2> channels;
    DelaySettings current{};
    Smoother amount;
    double targetSamples = 1.0;
    double delaySamples = 1.0;
    double glideCoefficient = 1.0;
    float lowCoefficient = 0.0f;
    float highCoefficient = 1.0f;
    int writeIndex = 0;
    int length = 1;
    double sampleRate = 48000.0;
    bool fresh = true;
};
}
