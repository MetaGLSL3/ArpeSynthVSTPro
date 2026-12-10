#pragma once

#include <cmath>

namespace ASM
{
class Smoother
{
public:
    static constexpr double rampSeconds = 0.02;

    void prepare(double sampleRate) noexcept
    {
        rampLength = static_cast<int>(std::lround(rampSeconds * sampleRate));
        reset(target);
    }

    void reset(float value) noexcept
    {
        current = value;
        target = value;
        remaining = 0;
    }

    void setTarget(float value) noexcept
    {
        if (value == target)
            return;

        target = value;

        if (rampLength <= 0)
        {
            reset(value);
            return;
        }

        remaining = rampLength;
        step = (target - current) / static_cast<float>(rampLength);
    }

    float next() noexcept
    {
        if (remaining > 0)
        {
            --remaining;
            current = remaining == 0 ? target : current + step;
        }

        return current;
    }

    float value() const noexcept { return current; }
    bool isSmoothing() const noexcept { return remaining > 0; }

private:
    float current = 0.0f;
    float target = 0.0f;
    float step = 0.0f;
    int rampLength = 0;
    int remaining = 0;
};
}
