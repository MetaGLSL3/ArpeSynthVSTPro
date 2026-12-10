#include "Core/Voice/SubOscillator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace ASM
{
namespace
{
constexpr int basicShapeSteps = 3;
constexpr int sineStep = 0;
constexpr int triangleStep = 1;
constexpr int squareStep = 3;

float shapePosition(SubShape shape) noexcept
{
    const int step = shape == SubShape::sine ? sineStep : (shape == SubShape::triangle ? triangleStep : squareStep);
    return static_cast<float>(step) / basicShapeSteps;
}
}

void SubOscillator::prepare(double sampleRate) noexcept
{
    oscillator.prepare(sampleRate);
}

void SubOscillator::start() noexcept
{
    oscillator.start(0.0f, 0.0f, random);
}

void SubOscillator::render(const Wavetable& shapes, const SubSettings& settings, float* mono, int count) noexcept
{
    count = std::min(count, maximumRenderBlock);
    OscillatorSettings voice;
    voice.frequency = settings.frequency
                      * std::exp2(static_cast<float>(std::clamp(settings.octave, lowestSubOctave, 0)));
    voice.wtPos = shapePosition(settings.shape);
    voice.level = settings.level * std::numbers::sqrt2_v<float>;

    std::array<float, maximumRenderBlock> unused{};
    oscillator.render(shapes, nullptr, voice, mono, unused.data(), count);
}
}
