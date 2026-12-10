#pragma once

#include <array>

namespace ASM
{
class Halfband
{
public:
    static constexpr int tapCount = 63;

    Halfband() noexcept;

    void reset() noexcept;
    float process(float input) noexcept;
    void upsample(float input, float& first, float& second) noexcept;
    float downsample(float first, float second) noexcept;

private:
    static constexpr int historySize = 64;
    static constexpr int historyMask = historySize - 1;
    static constexpr int centre = (tapCount - 1) / 2;

    void push(float input) noexcept;
    float convolve() const noexcept;

    std::array<float, tapCount> taps{};
    std::array<float, historySize> history{};
    int writeIndex = 0;
};
}
