#include "Core/Voice/Envelope.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr float curveSteepness = 5.0f;
constexpr float straightThreshold = 1.0e-3f;
constexpr double completion = 1.0 - 1.0e-9;
}

void Envelope::prepare(double rate) noexcept
{
    sampleRate = rate;
    set({});
    reset();
}

double Envelope::stepFor(double seconds) const noexcept
{
    return 1.0 / std::max(1.0, std::round(std::max(seconds, minimumSeconds) * sampleRate));
}

void Envelope::set(const EnvelopeSettings& settings) noexcept
{
    attackStep = stepFor(settings.attack);
    decayStep = stepFor(settings.decay);
    releaseStep = stepFor(settings.release);
    sustain = std::clamp(settings.sustain, 0.0f, 1.0f);
    curve = std::clamp(settings.curve, -1.0f, 1.0f);
}

void Envelope::reset() noexcept
{
    stage = Stage::idle;
    progress = 0.0;
    level = 0.0f;
    from = 0.0f;
}

void Envelope::enter(Stage next) noexcept
{
    stage = next;
    progress = 0.0;
    from = level;
}

void Envelope::noteOn() noexcept
{
    enter(Stage::attack);
}

void Envelope::noteOff() noexcept
{
    if (stage == Stage::idle || stage == Stage::release)
        return;

    enter(Stage::release);
    activeReleaseStep = 0.0;
}

void Envelope::kill(double seconds) noexcept
{
    if (stage == Stage::idle)
        return;

    enter(Stage::release);
    activeReleaseStep = stepFor(seconds);
}

float Envelope::shape(double position) const noexcept
{
    const float linear = static_cast<float>(position);
    const float steepness = curve * curveSteepness;

    if (std::abs(steepness) < straightThreshold)
        return linear;

    return std::expm1(steepness * linear) / std::expm1(steepness);
}

float Envelope::next() noexcept
{
    switch (stage)
    {
        case Stage::attack:
            progress += attackStep;

            if (progress >= completion)
            {
                level = 1.0f;
                enter(Stage::decay);
            }
            else
            {
                level = from + (1.0f - from) * shape(progress);
            }

            break;

        case Stage::decay:
            progress += decayStep;

            if (progress >= completion)
            {
                level = sustain;
                enter(Stage::sustain);
            }
            else
            {
                level = from + (sustain - from) * shape(progress);
            }

            break;

        case Stage::sustain:
            level = sustain;
            break;

        case Stage::release:
            progress += activeReleaseStep > 0.0 ? activeReleaseStep : releaseStep;

            if (progress >= completion)
                reset();
            else
                level = from * (1.0f - shape(progress));

            break;

        case Stage::idle:
            break;
    }

    return level;
}
}
