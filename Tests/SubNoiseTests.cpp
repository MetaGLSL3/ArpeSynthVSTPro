#include "Core/Voice/Noise.h"
#include "Core/Voice/SubOscillator.h"
#include "Core/Wave/WavetableBank.h"
#include "TestSupport.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

namespace
{
constexpr double testRate = 48000.0;

std::vector<float> renderNoise(ASM::NoiseSettings settings, int samples)
{
    ASM::Noise noise;
    noise.prepare(testRate);
    noise.start(99);
    std::vector<float> output(static_cast<std::size_t>(samples), 0.0f);
    noise.render(settings, output.data(), samples);
    return output;
}

std::vector<float> renderSub(ASM::SubShape shape, double note, int octave, int samples)
{
    ASM::SubOscillator sub;
    sub.prepare(testRate);
    sub.start();
    ASM::SubSettings settings;
    settings.shape = shape;
    settings.octave = octave;
    settings.level = 1.0f;
    settings.frequency = static_cast<float>(ASM::noteToHz(note));
    std::vector<float> output(static_cast<std::size_t>(samples), 0.0f);

    for (int start = 0; start < samples; start += ASM::maximumRenderBlock)
        sub.render(ASM::WavetableBank::shared().table(0), settings, output.data() + start,
                   std::min(ASM::maximumRenderBlock, samples - start));

    return output;
}

double slopePerOctave(const std::vector<float>& signal, double lowest, double highest)
{
    constexpr int segment = 8192;
    std::vector<double> power(segment / 2, 0.0);

    for (std::size_t start = 0; start + segment <= signal.size(); start += segment)
    {
        const auto first = signal.begin() + static_cast<std::ptrdiff_t>(start);
        const auto magnitudes = ASM::Test::magnitudeSpectrum(std::vector<float>(first, first + segment));

        for (std::size_t bin = 0; bin < power.size(); ++bin)
            power[bin] += magnitudes[bin] * magnitudes[bin];
    }

    double count = 0.0;
    double sumX = 0.0;
    double sumY = 0.0;
    double sumXX = 0.0;
    double sumXY = 0.0;

    for (double band = lowest; band < highest; band *= std::exp2(1.0 / 3.0))
    {
        const auto from = static_cast<std::size_t>(band * segment / testRate);
        const auto to = static_cast<std::size_t>(std::min(band * std::exp2(1.0 / 3.0), highest) * segment / testRate);

        if (to <= from)
            continue;

        double total = 0.0;

        for (std::size_t bin = from; bin < to; ++bin)
            total += power[bin];

        const double x = std::log2(band);
        const double y = 10.0 * std::log10(total / static_cast<double>(to - from));
        count += 1.0;
        sumX += x;
        sumY += y;
        sumXX += x * x;
        sumXY += x * y;
    }

    return (count * sumXY - sumX * sumY) / (count * sumXX - sumX * sumX);
}
}

TEST_CASE("White noise is flat and pink noise falls three decibels per octave", "[noise]")
{
    ASM::NoiseSettings settings;
    settings.level = 1.0f;
    const double white = slopePerOctave(renderNoise(settings, 8192 * 64), 100.0, 10000.0);
    settings.type = ASM::NoiseType::pink;
    const double pink = slopePerOctave(renderNoise(settings, 8192 * 64), 100.0, 10000.0);

    CHECK(std::abs(white) < 0.5);
    CHECK(std::abs(pink + 3.0) < 0.5);
}

TEST_CASE("Click ends within two milliseconds and burst decays", "[noise]")
{
    ASM::NoiseSettings settings;
    settings.level = 1.0f;
    settings.type = ASM::NoiseType::click;
    const auto click = renderNoise(settings, 4800);
    double early = 0.0;
    double late = 0.0;

    for (std::size_t index = 0; index < click.size(); ++index)
        (index < 96 ? early : late) += click[index] * click[index];

    CHECK(early > 1.0);
    CHECK(late == 0.0);

    settings.type = ASM::NoiseType::burst;
    const auto burst = renderNoise(settings, 14400);
    double head = 0.0;
    double tail = 0.0;

    for (std::size_t index = 0; index < 1440; ++index)
    {
        head += burst[index] * burst[index];
        tail += burst[burst.size() - 1 - index] * burst[burst.size() - 1 - index];
    }

    CHECK(tail < head * 1.0e-5);
}

TEST_CASE("Noise tone darkens and brightens the spectrum", "[noise]")
{
    ASM::NoiseSettings settings;
    settings.level = 1.0f;
    settings.tone = -1.0f;
    const double dark = slopePerOctave(renderNoise(settings, 8192 * 16), 400.0, 10000.0);
    settings.tone = 1.0f;
    const double bright = slopePerOctave(renderNoise(settings, 8192 * 16), 100.0, 2000.0);

    CHECK(dark < -4.0);
    CHECK(bright > 3.0);
}

TEST_CASE("Sub oscillator plays its octave and stays band limited", "[sub]")
{
    constexpr int samples = 65536;

    for (const auto shape : {ASM::SubShape::sine, ASM::SubShape::triangle, ASM::SubShape::square})
    {
        const auto output = renderSub(shape, 96.0, -1, samples);
        CHECK(ASM::Test::loudestOutsideHarmonicsDecibels(output, ASM::noteToHz(84.0), testRate, 1000) < -60.0);
    }

    const auto sine = renderSub(ASM::SubShape::sine, 69.0, -2, samples);
    CHECK(ASM::Test::loudestOutsideHarmonicsDecibels(sine, 110.0, testRate, 2) < -80.0);
}
