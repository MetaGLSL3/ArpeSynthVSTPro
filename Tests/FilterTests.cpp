#include "Core/Dsp/Math.h"
#include "Core/Dsp/Random.h"
#include "Core/Voice/Filter.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

namespace
{
constexpr double testRate = 48000.0;
constexpr int settleSamples = 24000;
constexpr int measureSamples = 24000;
constexpr int controlBlock = 32;

ASM::FilterSettings makeSettings(ASM::FilterType type, float cutoff = 1000.0f, float resonance = 0.0f)
{
    ASM::FilterSettings settings;
    settings.on = true;
    settings.type = type;
    settings.cutoff = cutoff;
    settings.resonance = resonance;
    return settings;
}

double responseDecibels(const ASM::FilterSettings& settings, double frequency)
{
    ASM::Filter filter;
    filter.prepare(testRate);
    filter.set(settings);
    double inputEnergy = 0.0;
    double outputEnergy = 0.0;

    for (int index = 0; index < settleSamples + measureSamples; ++index)
    {
        const auto input = static_cast<float>(0.25 * std::sin(ASM::twoPi * frequency * index / testRate));
        float left = input;
        float right = input;
        filter.process(left, right);

        if (index >= settleSamples)
        {
            inputEnergy += input * input;
            outputEnergy += left * left;
        }
    }

    return ASM::gainToDecibels(std::sqrt(outputEnergy / inputEnergy));
}
}

TEST_CASE("Low and high pass slopes match Butterworth targets", "[filter]")
{
    using enum ASM::FilterType;

    CHECK(std::abs(responseDecibels(makeSettings(lowPass12), 1000.0) + 3.0) < 0.5);
    CHECK(responseDecibels(makeSettings(lowPass12), 8000.0) <= -34.0);
    CHECK(std::abs(responseDecibels(makeSettings(lowPass24), 1000.0) + 3.0) < 0.5);
    CHECK(responseDecibels(makeSettings(lowPass24), 8000.0) <= -68.0);
    CHECK(std::abs(responseDecibels(makeSettings(highPass12), 1000.0) + 3.0) < 0.5);
    CHECK(responseDecibels(makeSettings(highPass12), 125.0) <= -34.0);
    CHECK(std::abs(responseDecibels(makeSettings(highPass24), 1000.0) + 3.0) < 0.5);
    CHECK(responseDecibels(makeSettings(highPass24), 125.0) <= -68.0);
}

TEST_CASE("Band pass, notch, comb and formant shape the spectrum", "[filter]")
{
    using enum ASM::FilterType;

    CHECK(std::abs(responseDecibels(makeSettings(bandPass12), 1000.0)) < 0.5);
    CHECK(responseDecibels(makeSettings(bandPass12), 62.5) < -18.0);
    CHECK(responseDecibels(makeSettings(notch), 1000.0) < -40.0);
    CHECK(std::abs(responseDecibels(makeSettings(notch), 62.5)) < 0.5);

    const auto positive = makeSettings(combPositive, 1000.0f, 0.8f);
    const auto negative = makeSettings(combNegative, 1000.0f, 0.8f);
    CHECK(responseDecibels(positive, 1000.0) - responseDecibels(positive, 1500.0) > 12.0);
    CHECK(responseDecibels(negative, 500.0) - responseDecibels(negative, 1000.0) > 12.0);

    const auto vowel = makeSettings(formant, 20.0f, 0.5f);
    CHECK(responseDecibels(vowel, 730.0) - responseDecibels(vowel, 200.0) > 15.0);
}

TEST_CASE("Resonance, key tracking and mix behave as specified", "[filter]")
{
    using enum ASM::FilterType;

    CHECK(responseDecibels(makeSettings(lowPass12, 1000.0f, 1.0f), 1000.0) > 12.0);

    auto tracked = makeSettings(lowPass12);
    tracked.keyTracking = 1.0f;
    tracked.note = 72.0f;
    CHECK(std::abs(responseDecibels(tracked, 2000.0) + 3.0) < 0.5);

    auto dry = makeSettings(lowPass24, 100.0f);
    dry.mix = 0.0f;
    CHECK(std::abs(responseDecibels(dry, 5000.0)) < 0.01);
}

TEST_CASE("Filters stay bounded under random modulation", "[filter]")
{
    for (int type = 0; type <= static_cast<int>(ASM::FilterType::formant); ++type)
    {
        ASM::Filter filter;
        filter.prepare(testRate);
        ASM::Random random(static_cast<std::uint64_t>(type) + 1);
        auto settings = makeSettings(static_cast<ASM::FilterType>(type));
        bool finite = true;
        float peak = 0.0f;

        for (int index = 0; index < 480000; ++index)
        {
            if (index % controlBlock == 0)
            {
                settings.cutoff = 20.0f * std::pow(1000.0f, random.unipolar());
                settings.resonance = random.unipolar();
                settings.drive = random.unipolar();
                filter.set(settings);
            }

            float left = random.bipolar();
            float right = index % 200 < 100 ? 1.0f : -1.0f;
            filter.process(left, right);
            finite = finite && std::isfinite(left) && std::isfinite(right);
            peak = std::max({peak, std::abs(left), std::abs(right)});
        }

        CHECK(finite);
        CHECK(peak < 8.0f);
    }
}

TEST_CASE("Routing combines the filters and keeps the direct signal untouched", "[filter]")
{
    using enum ASM::FilterType;
    ASM::FilterPair pair;
    pair.prepare(testRate);

    const auto run = [&pair](ASM::FilterRouting routing)
    {
        pair.reset();
        pair.set(makeSettings(lowPass24, 100.0f), makeSettings(highPass24, 8000.0f), routing);
        std::vector<float> left(4800);
        std::vector<float> right(4800);

        for (std::size_t index = 0; index < left.size(); ++index)
        {
            left[index] = static_cast<float>(std::sin(ASM::twoPi * 40.0 * index / testRate));
            right[index] = left[index];
        }

        pair.process(left.data(), right.data(), nullptr, static_cast<int>(left.size()));
        float peak = 0.0f;

        for (std::size_t index = 2400; index < left.size(); ++index)
            peak = std::max(peak, std::abs(left[index]));

        return peak;
    };

    CHECK(run(ASM::FilterRouting::serial) < 0.01f);
    CHECK(run(ASM::FilterRouting::parallel) > 0.4f);

    pair.reset();
    pair.set(makeSettings(lowPass24, 20.0f), {}, ASM::FilterRouting::serial);
    std::vector<float> left(64, 0.0f);
    std::vector<float> right(64, 0.0f);
    const std::vector<float> direct(64, 0.5f);
    pair.process(left.data(), right.data(), direct.data(), 64);
    CHECK(left.back() == 0.5f);
    CHECK(right.back() == 0.5f);
}
