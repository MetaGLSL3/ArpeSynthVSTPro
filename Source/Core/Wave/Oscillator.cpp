#include "Core/Wave/Oscillator.h"

#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr double phaseRange = 18446744073709551616.0;
constexpr int phaseBits = 64;
constexpr int unitBits = 24;
constexpr float unitScale = 1.0f / 16777216.0f;
constexpr double highestIncrement = 0.49;

std::uint64_t toPhase(double cycles) noexcept
{
    const double wrapped = cycles - std::floor(cycles);
    return wrapped < 1.0 ? static_cast<std::uint64_t>(wrapped * phaseRange) : 0;
}

float toUnit(std::uint64_t phase) noexcept
{
    return static_cast<float>(phase >> (phaseBits - unitBits)) * unitScale;
}

float hermite(const float* data, int mask, float position) noexcept
{
    const int index = static_cast<int>(position);
    const float t = position - static_cast<float>(index);
    const float previous = data[(index - 1) & mask];
    const float current = data[index & mask];
    const float following = data[(index + 1) & mask];
    const float last = data[(index + 2) & mask];
    const float first = 0.5f * (following - previous);
    const float second = previous - 2.5f * current + 2.0f * following - 0.5f * last;
    const float third = 0.5f * (last - previous) + 1.5f * (current - following);
    return ((third * t + second) * t + first) * t + current;
}

struct LevelBlend
{
    int level;
    float weight;
};

LevelBlend selectLevel(double frequency, double rate) noexcept
{
    const double position = std::max(0.0, std::log2(harmonicLimit * frequency / (0.5 * rate)));
    const double upper = std::ceil(position);
    const int level = std::min(static_cast<int>(upper), mipLevels - 1);
    return {level, static_cast<float>(upper - position)};
}

struct FramePair
{
    int first;
    int second;
    float blend;
};

FramePair selectFrames(const Wavetable& table, float wtPos) noexcept
{
    const float position = std::clamp(wtPos, 0.0f, 1.0f) * static_cast<float>(table.frameCount() - 1);
    const int first = static_cast<int>(position);
    const int second = std::min(first + 1, table.frameCount() - 1);
    return {first, second, position - static_cast<float>(first)};
}

float readLevel(const Wavetable& table, int level, const FramePair& frames, float phase) noexcept
{
    const int mask = levelLength(level) - 1;
    const float position = phase * static_cast<float>(levelLength(level));
    const float first = hermite(table.data(level, frames.first), mask, position);
    const float second = hermite(table.data(level, frames.second), mask, position);
    return first + (second - first) * frames.blend;
}

float readTable(const Wavetable& table, const LevelBlend& levels, const FramePair& frames, float phase) noexcept
{
    const float low = readLevel(table, levels.level, frames, phase);
    const int next = std::min(levels.level + 1, mipLevels - 1);

    if (levels.weight >= 1.0f || next == levels.level)
        return low;

    const float high = readLevel(table, next, frames, phase);
    return high + (low - high) * levels.weight;
}
}

void Oscillator::prepare(double rate) noexcept
{
    sampleRate = rate;
    leftFilter.reset();
    rightFilter.reset();
    lastPosition = -1.0f;
}

void Oscillator::start(float phase, float randomPhase, Random& random) noexcept
{
    for (auto& value : phases)
        value = toPhase(static_cast<double>(phase) + static_cast<double>(randomPhase * random.unipolar()));

    modulatorPhase = 0;
    lastPosition = -1.0f;
    leftFilter.reset();
    rightFilter.reset();
}

void Oscillator::render(const Wavetable& table, const Wavetable* modulator, const OscillatorSettings& settings,
                        float* left, float* right, int count) noexcept
{
    count = std::min(count, maximumRenderBlock);

    if (!needsOversampling(settings.warp))
    {
        renderRaw(table, modulator, settings, left, right, count, sampleRate);
        return;
    }

    std::array<float, oversampledBlock> upperLeft{};
    std::array<float, oversampledBlock> upperRight{};
    renderRaw(table, modulator, settings, upperLeft.data(), upperRight.data(), count * 2, sampleRate * 2.0);

    for (int index = 0; index < count; ++index)
    {
        const auto source = static_cast<std::size_t>(index) * 2;
        left[index] += leftFilter.downsample(upperLeft[source], upperLeft[source + 1]);
        right[index] += rightFilter.downsample(upperRight[source], upperRight[source + 1]);
    }
}

void Oscillator::renderRaw(const Wavetable& table, const Wavetable* modulator, const OscillatorSettings& settings,
                           float* left, float* right, int count, double rate) noexcept
{
    const auto layout = makeUnison(settings.unison, settings.detune, settings.spread, settings.blend, settings.pan);
    const float amount = std::clamp(settings.warpAmount, 0.0f, 1.0f);
    const float startPosition = lastPosition < 0.0f ? settings.wtPos : lastPosition;
    const float positionStep = (settings.wtPos - startPosition) / static_cast<float>(count);
    const bool modulated = settings.warp == WarpMode::frequencyModulation && amount > 0.0f && modulator != nullptr;
    const std::uint64_t modulatorIncrement =
        toPhase(std::min(settings.modulatorFrequency / rate, highestIncrement));
    const auto modulatorLevels = selectLevel(settings.modulatorFrequency, rate);
    const std::uint64_t modulatorStart = modulatorPhase;

    for (int unison = 0; unison < layout.count; ++unison)
    {
        const auto& voice = layout.voices[static_cast<std::size_t>(unison)];
        const double frequency = static_cast<double>(settings.frequency) * voice.detuneRatio;
        const std::uint64_t increment = toPhase(std::min(frequency / rate, highestIncrement));
        const auto levels = selectLevel(frequency * warpBandwidth(settings.warp, amount), rate);
        const auto pan = equalPowerPan(voice.pan);
        const float leftGain = pan.left * voice.gain * settings.level;
        const float rightGain = pan.right * voice.gain * settings.level;
        std::uint64_t phase = phases[static_cast<std::size_t>(unison)];
        std::uint64_t shapePhase = modulatorStart;

        for (int index = 0; index < count; ++index)
        {
            const auto frames = selectFrames(table, startPosition + positionStep * static_cast<float>(index + 1));
            float modulation = 0.0f;

            if (modulated)
            {
                modulation = readTable(*modulator, modulatorLevels, selectFrames(*modulator, 0.0f), toUnit(shapePhase));
                shapePhase += modulatorIncrement;
            }

            const float warped = warpPhase(settings.warp, toUnit(phase), amount, modulation);
            const float sample = readTable(table, levels, frames, warped);
            left[index] += sample * leftGain;
            right[index] += sample * rightGain;
            phase += increment;
        }

        phases[static_cast<std::size_t>(unison)] = phase;
    }

    modulatorPhase = modulatorStart + modulatorIncrement * static_cast<std::uint64_t>(count);
    lastPosition = settings.wtPos;
}
}
