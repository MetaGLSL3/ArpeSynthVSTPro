#pragma once

#include "Core/Dsp/Smoother.h"

#include <array>
#include <vector>

namespace ASM
{
struct ReverbSettings
{
    bool on = false;
    float size = 0.5f;
    float damping = 0.5f;
    float preDelayMilliseconds = 20.0f;
    float width = 1.0f;
    float mix = 0.25f;
};

class Reverb
{
public:
    static constexpr int lineCount = 8;

    void prepare(double sampleRate);
    void reset() noexcept;
    void set(const ReverbSettings& settings) noexcept;
    void process(float* left, float* right, int count) noexcept;

private:
    struct Line
    {
        std::vector<float> samples;
        int index = 0;
        float state = 0.0f;
        float gain = 0.0f;
    };

    std::array<Line, lineCount> lines;
    std::vector<float> preDelay;
    ReverbSettings current{};
    Smoother amount;
    int preIndex = 0;
    int preLength = 0;
    float dampingCoefficient = 0.0f;
    double sampleRate = 48000.0;
};
}
