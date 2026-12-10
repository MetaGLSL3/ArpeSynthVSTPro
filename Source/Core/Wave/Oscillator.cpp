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

using Taps = std::array<float, 4>;

float hermite(const Taps& taps, float t) noexcept
{
    const float first = 0.5f * (taps[2] - taps[0]);
    const float second = taps[0] - 2.5f * taps[1] + 2.0f * taps[2] - 0.5f * taps[3];
    const float third = 0.5f * (taps[3] - taps[0]) + 1.5f * (taps[1] - taps[2]);
    return ((third * t + second) * t + first) * t + taps[1];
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

class TableReader
{
public:
    TableReader() = default;

    TableReader(const Wavetable& table, const LevelBlend& levels, const FramePair& frames) noexcept
        : blend(frames.blend), weight(levels.weight)
    {
        const int next = std::min(levels.level + 1, mipLevels - 1);
        layered = weight < 1.0f && next != levels.level;
        low = layer(table, levels.level, frames);

        if (layered)
            high = layer(table, next, frames);

        shared = layered && high.mask == low.mask;
    }

    float read(float phase) const noexcept
    {
        float t = 0.0f;
        Taps taps = gather(low, phase, t);

        if (!layered)
            return hermite(taps, t);

        float upperT = 0.0f;
        const Taps upper = gather(high, phase, upperT);

        if (shared)
        {
            for (std::size_t index = 0; index < taps.size(); ++index)
                taps[index] = upper[index] + (taps[index] - upper[index]) * weight;

            return hermite(taps, t);
        }

        const float fine = hermite(taps, t);
        const float coarse = hermite(upper, upperT);
        return coarse + (fine - coarse) * weight;
    }

private:
    struct Layer
    {
        const float* first = nullptr;
        const float* second = nullptr;
        int mask = 0;
        float length = 0.0f;
    };

    static Layer layer(const Wavetable& table, int level, const FramePair& frames) noexcept
    {
        const int length = levelLength(level);
        return {table.data(level, frames.first), table.data(level, frames.second), length - 1,
                static_cast<float>(length)};
    }

    Taps gather(const Layer& source, float phase, float& t) const noexcept
    {
        const float position = phase * source.length;
        const int index = static_cast<int>(position);
        t = position - static_cast<float>(index);
        const std::array<int, 4> points{(index - 1) & source.mask, index & source.mask, (index + 1) & source.mask,
                                        (index + 2) & source.mask};
        Taps taps;

        for (std::size_t point = 0; point < taps.size(); ++point)
        {
            const float first = source.first[points[point]];
            taps[point] = first + (source.second[points[point]] - first) * blend;
        }

        return taps;
    }

    Layer low;
    Layer high;
    float blend = 0.0f;
    float weight = 1.0f;
    bool layered = false;
    bool shared = false;
};
}

void Oscillator::prepare(double rate) noexcept
{
    sampleRate = rate;
    leftFilter.reset();
    rightFilter.reset();
}

void Oscillator::start(float phase, float randomPhase, Random& random) noexcept
{
    for (auto& value : phases)
        value = toPhase(static_cast<double>(phase) + static_cast<double>(randomPhase * random.unipolar()));

    modulatorPhase = 0;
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
    const float positionStep = settings.wtPosStep * static_cast<float>(sampleRate / rate);
    const bool modulated = settings.warp == WarpMode::frequencyModulation && amount > 0.0f && modulator != nullptr;
    const std::uint64_t modulatorIncrement =
        toPhase(std::min(settings.modulatorFrequency / rate, highestIncrement));
    const std::uint64_t modulatorStart = modulatorPhase;
    std::array<float, oversampledBlock> modulation{};

    if (modulated)
    {
        const TableReader reader(*modulator, selectLevel(settings.modulatorFrequency, rate),
                                 selectFrames(*modulator, 0.0f));
        std::uint64_t shapePhase = modulatorStart;

        for (std::size_t index = 0; index < static_cast<std::size_t>(count); ++index)
        {
            modulation[index] = reader.read(toUnit(shapePhase));
            shapePhase += modulatorIncrement;
        }
    }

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
        const bool moving = positionStep != 0.0f;
        TableReader reader(table, levels, selectFrames(table, settings.wtPos));

        for (int index = 0; index < count; ++index)
        {
            if (moving)
                reader = TableReader(table, levels,
                                     selectFrames(table, settings.wtPos + positionStep * static_cast<float>(index)));

            const float warped = warpPhase(settings.warp, toUnit(phase), amount,
                                           modulation[static_cast<std::size_t>(index)]);
            const float sample = reader.read(warped);
            left[index] += sample * leftGain;
            right[index] += sample * rightGain;
            phase += increment;
        }

        phases[static_cast<std::size_t>(unison)] = phase;
    }

    modulatorPhase = modulatorStart + modulatorIncrement * static_cast<std::uint64_t>(count);
}
}
