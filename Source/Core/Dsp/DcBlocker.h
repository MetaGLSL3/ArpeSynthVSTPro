#pragma once

#include <numbers>

namespace ASM
{
class DcBlocker
{
public:
    static constexpr double cutoffHertz = 5.0;

    void prepare(double sampleRate) noexcept
    {
        pole = 1.0 - 2.0 * std::numbers::pi * cutoffHertz / sampleRate;
        reset();
    }

    void reset() noexcept
    {
        previousInput = 0.0;
        previousOutput = 0.0;
    }

    float process(float input) noexcept
    {
        previousOutput = input - previousInput + pole * previousOutput;
        previousInput = input;
        return static_cast<float>(previousOutput);
    }

private:
    double pole = 1.0;
    double previousInput = 0.0;
    double previousOutput = 0.0;
};
}
