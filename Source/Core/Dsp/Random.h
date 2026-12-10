#pragma once

#include <cstdint>

namespace ASM
{
class Random
{
public:
    explicit Random(std::uint64_t seed = 1) noexcept { reseed(seed); }

    void reseed(std::uint64_t seed) noexcept
    {
        first = splitMix(seed);
        second = splitMix(seed);
    }

    std::uint64_t next() noexcept
    {
        std::uint64_t x = first;
        const std::uint64_t y = second;
        first = y;
        x ^= x << 23;
        second = x ^ y ^ (x >> 17) ^ (y >> 26);
        return second + y;
    }

    float unipolar() noexcept
    {
        constexpr int discardedBits = 40;
        constexpr float scale = 1.0f / 16777216.0f;
        return static_cast<float>(next() >> discardedBits) * scale;
    }

    float bipolar() noexcept { return unipolar() * 2.0f - 1.0f; }

private:
    static std::uint64_t splitMix(std::uint64_t& state) noexcept
    {
        state += 0x9e3779b97f4a7c15ULL;
        std::uint64_t z = state;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    std::uint64_t first = 0;
    std::uint64_t second = 0;
};
}
