#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace ASM
{
inline constexpr int frameSize = 2048;
inline constexpr int mipLevels = 11;
inline constexpr int maximumFrames = 256;
inline constexpr int harmonicLimit = frameSize / 2;

constexpr int levelHarmonics(int level) noexcept
{
    return harmonicLimit >> level;
}

constexpr int levelLength(int level) noexcept
{
    constexpr int shortest = 256;
    constexpr int fullLengthLevels = 2;
    const int shift = level > fullLengthLevels ? level - fullLengthLevels : 0;
    const int length = frameSize >> shift;
    return length > shortest ? length : shortest;
}

constexpr int levelBits(int level) noexcept
{
    int bits = 0;

    for (int length = levelLength(level); length > 1; length >>= 1)
        ++bits;

    return bits;
}

class Wavetable
{
public:
    Wavetable(const std::vector<std::vector<float>>& frames);

    int frameCount() const noexcept { return frames; }

    const float* data(int level, int frame) const noexcept
    {
        return samples.data() + offsets[static_cast<std::size_t>(level)]
               + static_cast<std::size_t>(frame) * static_cast<std::size_t>(levelLength(level));
    }

    bool operator==(const Wavetable& other) const noexcept { return samples == other.samples; }

private:
    int frames = 0;
    std::array<std::size_t, mipLevels> offsets{};
    std::vector<float> samples;
};
}
