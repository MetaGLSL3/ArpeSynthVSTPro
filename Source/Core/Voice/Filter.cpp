#include "Core/Voice/Filter.h"

#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr double butterworthQuality = 0.7071067811865476;
constexpr double firstStageQuality = 0.5411961001461970;
constexpr double secondStageQuality = 1.3065629648763766;
constexpr double highestQuality = 25.0;
constexpr double highestRelativeCutoff = 0.49;
constexpr int combLength = 16384;
constexpr int combMask = combLength - 1;
constexpr float combRange = 0.97f;
constexpr float ceiling = 4.0f;
constexpr float driveGain = 4.0f;
constexpr double formantBaseQuality = 5.0;
constexpr double formantQualityRange = 15.0;

constexpr std::array<std::array<double, formantBands>, 5> formants{{{730.0, 1090.0, 2440.0},
                                                                     {530.0, 1840.0, 2480.0},
                                                                     {270.0, 2290.0, 3010.0},
                                                                     {570.0, 840.0, 2410.0},
                                                                     {300.0, 870.0, 2240.0}}};
constexpr std::array<float, formantBands> formantGains{1.0f, 0.6f, 0.3f};

double resonantQuality(double base, float resonance) noexcept
{
    return base * std::pow(highestQuality / base, static_cast<double>(resonance));
}

float limit(float value) noexcept
{
    const float magnitude = std::abs(value);

    if (magnitude <= ceiling)
        return value;

    return std::copysign(ceiling + ceiling * std::tanh((magnitude - ceiling) / ceiling), value);
}
}

void StateVariable::reset() noexcept
{
    first.fill(0.0f);
    second.fill(0.0f);
}

void StateVariable::set(double cutoff, double quality, double sampleRate) noexcept
{
    const double g = std::tan(pi * std::min(cutoff, highestRelativeCutoff * sampleRate) / sampleRate);
    const double damping = 1.0 / quality;
    const double scale = 1.0 / (1.0 + g * (g + damping));
    k = static_cast<float>(damping);
    a1 = static_cast<float>(scale);
    a2 = static_cast<float>(g * scale);
    a3 = static_cast<float>(g * g * scale);
}

StateVariable::Outputs StateVariable::process(float input, int channel) noexcept
{
    auto& state1 = first[static_cast<std::size_t>(channel)];
    auto& state2 = second[static_cast<std::size_t>(channel)];
    const float difference = input - state2;
    const float band = a1 * state1 + a2 * difference;
    const float low = state2 + a2 * state1 + a3 * difference;
    state1 = 2.0f * band - state1;
    state2 = 2.0f * low - state2;
    return {low, band, input - k * band - low};
}

void Filter::prepare(double rate)
{
    sampleRate = rate;

    for (auto& delay : delays)
        delay.assign(combLength, 0.0f);

    reset();
}

void Filter::reset() noexcept
{
    for (auto& section : sections)
        section.reset();

    for (auto& delay : delays)
        std::fill(delay.begin(), delay.end(), 0.0f);

    combWrite = 0;
}

void Filter::set(const FilterSettings& settings) noexcept
{
    type = settings.type;
    active = settings.on;
    drive = std::clamp(settings.drive, 0.0f, 1.0f);
    mix = std::clamp(settings.mix, 0.0f, 1.0f);

    constexpr double trackingNote = 60.0;
    const double offset = settings.keyTracking * (settings.note - trackingNote) / semitonesPerOctave;
    const double cutoff = std::clamp(settings.cutoff * std::exp2(offset), static_cast<double>(lowestCutoff),
                                     static_cast<double>(highestCutoff));
    const float resonance = std::clamp(settings.resonance, 0.0f, 1.0f);

    switch (type)
    {
        case FilterType::lowPass24:
        case FilterType::highPass24:
            sections[0].set(cutoff, firstStageQuality, sampleRate);
            sections[1].set(cutoff, resonantQuality(secondStageQuality, resonance), sampleRate);
            break;

        case FilterType::combPositive:
        case FilterType::combNegative:
            combDelay = static_cast<float>(std::clamp(sampleRate / cutoff, 2.0, combLength - 2.0));
            combFeedback = resonance * combRange * (type == FilterType::combPositive ? 1.0f : -1.0f);
            break;

        case FilterType::formant:
        {
            const double morph = std::log(cutoff / lowestCutoff) / std::log(highestCutoff / lowestCutoff);
            const double position = morph * (formants.size() - 1);
            const auto lower = std::min(static_cast<std::size_t>(position), formants.size() - 2);
            const double blend = position - static_cast<double>(lower);
            const double quality = formantBaseQuality + formantQualityRange * resonance;

            for (std::size_t band = 0; band < sections.size(); ++band)
            {
                const double frequency =
                    formants[lower][band] + (formants[lower + 1][band] - formants[lower][band]) * blend;
                sections[band].set(frequency, quality, sampleRate);
            }

            break;
        }

        case FilterType::lowPass12:
        case FilterType::highPass12:
        case FilterType::bandPass12:
        case FilterType::notch:
            sections[0].set(cutoff, resonantQuality(butterworthQuality, resonance), sampleRate);
            break;
    }
}

float Filter::comb(float input, int channel) noexcept
{
    auto& delay = delays[static_cast<std::size_t>(channel)];
    const float readPosition = static_cast<float>(combWrite + combLength) - combDelay;
    const int index = static_cast<int>(readPosition);
    const float fraction = readPosition - static_cast<float>(index);
    const float older = delay[static_cast<std::size_t>(index & combMask)];
    const float newer = delay[static_cast<std::size_t>((index + 1) & combMask)];
    const float delayed = older + (newer - older) * fraction;
    const float output = limit(input + combFeedback * delayed);
    delay[static_cast<std::size_t>(combWrite)] = output;
    return output * (1.0f - 0.5f * std::abs(combFeedback));
}

float Filter::processChannel(float input, int channel) noexcept
{
    switch (type)
    {
        case FilterType::lowPass12:
            return sections[0].process(input, channel).low;

        case FilterType::lowPass24:
            return sections[1].process(sections[0].process(input, channel).low, channel).low;

        case FilterType::highPass12:
            return sections[0].process(input, channel).high;

        case FilterType::highPass24:
            return sections[1].process(sections[0].process(input, channel).high, channel).high;

        case FilterType::bandPass12:
            return sections[0].process(input, channel).band * sections[0].damping();

        case FilterType::notch:
        {
            const auto outputs = sections[0].process(input, channel);
            return outputs.low + outputs.high;
        }

        case FilterType::combPositive:
        case FilterType::combNegative:
            return comb(input, channel);

        case FilterType::formant:
            break;
    }

    float sum = 0.0f;

    for (std::size_t band = 0; band < sections.size(); ++band)
        sum += sections[band].process(input, channel).band * sections[band].damping() * formantGains[band];

    return sum;
}

void Filter::process(float& left, float& right) noexcept
{
    if (!active)
        return;

    std::array<float*, filterChannels> samples{&left, &right};

    for (int channel = 0; channel < filterChannels; ++channel)
    {
        float& sample = *samples[static_cast<std::size_t>(channel)];
        const float dry = sample;
        const float driven = drive > 0.0f ? dry + (std::tanh(dry * driveGain) - dry) * drive : dry;
        const float wet = limit(processChannel(driven, channel));
        sample = dry + (wet - dry) * mix;
    }

    combWrite = (combWrite + 1) & combMask;
}

void FilterPair::prepare(double sampleRate)
{
    firstFilter.prepare(sampleRate);
    secondFilter.prepare(sampleRate);
}

void FilterPair::reset() noexcept
{
    firstFilter.reset();
    secondFilter.reset();
}

void FilterPair::set(const FilterSettings& first, const FilterSettings& second, FilterRouting newRouting) noexcept
{
    firstFilter.set(first);
    secondFilter.set(second);
    firstOn = first.on;
    secondOn = second.on;
    routing = newRouting;
}

void FilterPair::process(float* left, float* right, const float* direct, int count) noexcept
{
    const bool parallel = routing == FilterRouting::parallel && firstOn && secondOn;

    for (int index = 0; index < count; ++index)
    {
        if (parallel)
        {
            float otherLeft = left[index];
            float otherRight = right[index];
            firstFilter.process(left[index], right[index]);
            secondFilter.process(otherLeft, otherRight);
            left[index] = 0.5f * (left[index] + otherLeft);
            right[index] = 0.5f * (right[index] + otherRight);
        }
        else
        {
            firstFilter.process(left[index], right[index]);
            secondFilter.process(left[index], right[index]);
        }

        if (direct != nullptr)
        {
            left[index] += direct[index];
            right[index] += direct[index];
        }
    }
}
}
