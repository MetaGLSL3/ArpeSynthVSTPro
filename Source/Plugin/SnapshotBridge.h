#pragma once

#include "Core/Dsp/TripleBuffer.h"
#include "Core/Engine.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace ASM
{
inline constexpr int scopeLength = 1024;

struct UiSnapshot
{
    std::array<float, scopeLength> scope{};
    EngineStatus status{};
    float peak = 0.0f;
};

class SnapshotBridge
{
public:
    static constexpr double peakFallPerSecond = 0.05;

    void prepare(double sampleRate) noexcept
    {
        rate = sampleRate;
        ring = {};
        position = 0;
        peak = 0.0f;
    }

    void push(const float* left, const float* right, int count, const EngineStatus& status) noexcept
    {
        float blockPeak = 0.0f;

        for (int index = 0; index < count; ++index)
        {
            blockPeak = std::max({blockPeak, std::abs(left[index]), std::abs(right[index])});
            ring[position] = 0.5f * (left[index] + right[index]);
            position = (position + 1) % ring.size();
        }

        peak = std::max(blockPeak, peak * static_cast<float>(std::pow(peakFallPerSecond, count / rate)));
        const auto split = ring.begin() + static_cast<std::ptrdiff_t>(position);
        std::rotate_copy(ring.begin(), split, ring.end(), working.scope.begin());
        working.status = status;
        working.peak = peak;
        buffer.write(working);
    }

    bool read(UiSnapshot& destination) noexcept { return buffer.read(destination); }

private:
    std::array<float, scopeLength> ring{};
    std::size_t position = 0;
    float peak = 0.0f;
    double rate = 48000.0;
    UiSnapshot working;
    TripleBuffer<UiSnapshot> buffer;
};
}
