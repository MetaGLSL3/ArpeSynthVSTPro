#pragma once

#include "Core/Dsp/Halfband.h"
#include "Core/Dsp/Random.h"
#include "Core/Wave/Unison.h"
#include "Core/Wave/Warp.h"
#include "Core/Wave/Wavetable.h"

#include <array>
#include <cstdint>

namespace ASM
{
inline constexpr int maximumRenderBlock = 32;

struct OscillatorSettings
{
    float frequency = 440.0f;
    float wtPos = 0.0f;
    WarpMode warp = WarpMode::off;
    float warpAmount = 0.0f;
    float modulatorFrequency = 440.0f;
    float level = 1.0f;
    float pan = 0.0f;
    int unison = 1;
    float detune = 0.0f;
    float spread = 0.0f;
    float blend = 0.75f;
};

class Oscillator
{
public:
    void prepare(double sampleRate) noexcept;
    void start(float phase, float randomPhase, Random& random) noexcept;
    void render(const Wavetable& table, const Wavetable* modulator, const OscillatorSettings& settings, float* left,
                float* right, int count) noexcept;

private:
    static constexpr int oversampledBlock = maximumRenderBlock * 2;

    void renderRaw(const Wavetable& table, const Wavetable* modulator, const OscillatorSettings& settings, float* left,
                   float* right, int count, double rate) noexcept;

    std::array<std::uint64_t, maximumUnison> phases{};
    std::uint64_t modulatorPhase = 0;
    double sampleRate = 48000.0;
    float lastPosition = -1.0f;
    Halfband leftFilter;
    Halfband rightFilter;
};
}
