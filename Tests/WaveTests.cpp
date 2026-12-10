#include "Core/Wave/Oscillator.h"
#include "Core/Wave/WavetableBank.h"
#include "TestSupport.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <vector>

using Catch::Approx;

namespace
{
constexpr double testRate = 48000.0;
constexpr int analysisSize = 65536;

std::vector<float> renderLeft(int tableIndex, ASM::OscillatorSettings settings, int samples, float sweepTo = -1.0f,
                              int modulatorIndex = 0)
{
    const auto& bank = ASM::WavetableBank::shared();
    ASM::Oscillator oscillator;
    ASM::Random random(1);
    oscillator.prepare(testRate);
    oscillator.start(0.0f, 0.0f, random);

    std::vector<float> output(static_cast<std::size_t>(samples), 0.0f);
    std::vector<float> right(static_cast<std::size_t>(samples), 0.0f);
    const float sweepFrom = settings.wtPos;

    for (int start = 0; start < samples; start += ASM::maximumRenderBlock)
    {
        const int count = std::min(ASM::maximumRenderBlock, samples - start);

        if (sweepTo >= 0.0f)
        {
            settings.wtPosStep = (sweepTo - sweepFrom) / static_cast<float>(samples);
            settings.wtPos = sweepFrom + settings.wtPosStep * static_cast<float>(start);
        }

        oscillator.render(bank.table(tableIndex), &bank.table(modulatorIndex), settings, output.data() + start,
                          right.data() + start, count);
    }

    return output;
}

ASM::OscillatorSettings noteSettings(double note)
{
    ASM::OscillatorSettings settings;
    settings.frequency = static_cast<float>(ASM::noteToHz(note));
    settings.modulatorFrequency = settings.frequency;
    return settings;
}
}

TEST_CASE("Factory bank frames are centred and normalised", "[wave]")
{
    const auto& bank = ASM::WavetableBank::shared();
    int badFrames = 0;

    for (int index = 0; index < ASM::factoryTableCount; ++index)
    {
        const auto& table = bank.table(index);
        CHECK(table.frameCount() >= 16);

        for (int frame = 0; frame < table.frameCount(); ++frame)
        {
            const float* data = table.data(0, frame);
            double sum = 0.0;
            double peak = 0.0;

            for (int sample = 0; sample < ASM::frameSize; ++sample)
            {
                sum += data[sample];
                peak = std::max(peak, std::abs(static_cast<double>(data[sample])));
            }

            if (std::abs(sum / ASM::frameSize) >= 1.0e-4 || peak < 0.5 || peak > 1.0)
            {
                ++badFrames;
                UNSCOPED_INFO(ASM::WavetableBank::name(index) << " frame " << frame << " peak " << peak);
            }
        }
    }

    CHECK(badFrames == 0);
}

TEST_CASE("Factory bank generation is deterministic", "[wave]")
{
    const ASM::WavetableBank first;
    const ASM::WavetableBank second;
    bool identical = true;

    for (int index = 0; index < ASM::factoryTableCount; ++index)
        identical = identical && first.table(index) == second.table(index);

    CHECK(identical);
}

TEST_CASE("Sine oscillator is in tune and clean", "[wave]")
{
    const auto output = renderLeft(0, noteSettings(69.0), analysisSize);
    double firstCrossing = -1.0;
    double lastCrossing = -1.0;
    int cycles = -1;

    for (std::size_t index = 1; index < output.size(); ++index)
    {
        if (output[index - 1] < 0.0f && output[index] >= 0.0f)
        {
            const double position = static_cast<double>(index - 1)
                                    + output[index - 1] / (output[index - 1] - output[index]);
            firstCrossing = firstCrossing < 0.0 ? position : firstCrossing;
            lastCrossing = position;
            ++cycles;
        }
    }

    const double frequency = cycles * testRate / (lastCrossing - firstCrossing);
    CHECK(std::abs(frequency - 440.0) < 0.01);
    CHECK(ASM::Test::loudestOutsideHarmonicsDecibels(output, 440.0, testRate, 2) < -80.0);
}

TEST_CASE("High sawtooth has no audible aliasing", "[wave]")
{
    const auto output = renderLeft(static_cast<int>(ASM::FactoryTable::sawStack), noteSettings(96.0), analysisSize);
    CHECK(ASM::Test::loudestOutsideHarmonicsDecibels(output, ASM::noteToHz(96.0), testRate, 1000) < -60.0);
}

TEST_CASE("Sweeping the table position stays continuous", "[wave]")
{
    constexpr int samples = 48000;
    const auto settings = noteSettings(36.0);
    const auto output = renderLeft(0, settings, samples, 1.0f);
    const double frequency = ASM::noteToHz(36.0);
    double worst = 0.0;

    for (int index = 1; index < samples; ++index)
    {
        const double phase = std::fmod(index * frequency / testRate, 0.5);

        if (phase > 0.03 && phase < 0.47)
            worst = std::max(worst, std::abs(static_cast<double>(output[static_cast<std::size_t>(index)]
                                                                 - output[static_cast<std::size_t>(index - 1)])));
    }

    CHECK(worst < 0.25);
}

TEST_CASE("Every warp mode is neutral at zero amount and audible when raised", "[wave]")
{
    for (const auto mode : {ASM::WarpMode::frequencyModulation, ASM::WarpMode::sync, ASM::WarpMode::phaseDistortion,
                            ASM::WarpMode::bend})
    {
        float worst = 0.0f;

        for (int step = 0; step < 100; ++step)
        {
            const float phase = static_cast<float>(step) / 100.0f;
            worst = std::max(worst, std::abs(ASM::warpPhase(mode, phase, 0.0f, 0.7f)
                                             - ASM::warpPhase(ASM::WarpMode::off, phase, 0.0f, 0.7f)));
        }

        CHECK(worst < 1.0e-6f);

        auto settings = noteSettings(57.0);
        settings.warp = mode;
        const auto neutral = renderLeft(0, settings, 4096);
        settings.warpAmount = 0.5f;
        const auto warped = renderLeft(0, settings, 4096);
        double difference = 0.0;
        double peak = 0.0;

        for (std::size_t index = 0; index < neutral.size(); ++index)
        {
            difference = std::max(difference, std::abs(static_cast<double>(neutral[index] - warped[index])));
            peak = std::max(peak, std::abs(static_cast<double>(warped[index])));
        }

        CHECK(difference > 0.05);
        CHECK(peak < 1.5);
    }
}

TEST_CASE("Warps without oversampling match Off exactly at zero amount", "[wave]")
{
    for (const auto mode : {ASM::WarpMode::phaseDistortion, ASM::WarpMode::bend})
    {
        auto settings = noteSettings(57.0);
        const auto reference = renderLeft(0, settings, 4096);
        settings.warp = mode;
        CHECK(renderLeft(0, settings, 4096) == reference);
    }
}

TEST_CASE("Unison keeps its power and spreads detuned voices", "[wave]")
{
    for (const int count : {1, 2, 3, 7, 16})
    {
        const auto layout = ASM::makeUnison(count, 0.5f, 1.0f, 0.75f, 0.0f);
        float energy = 0.0f;

        for (int index = 0; index < layout.count; ++index)
            energy += layout.voices[static_cast<std::size_t>(index)].gain
                      * layout.voices[static_cast<std::size_t>(index)].gain;

        CHECK(energy == Approx(1.0f));
    }

    const auto wide = ASM::makeUnison(7, 1.0f, 1.0f, 0.75f, 0.0f);
    CHECK(wide.voices[0].detuneRatio == Approx(std::exp2(-1.0 / 12.0)));
    CHECK(wide.voices[6].detuneRatio == Approx(std::exp2(1.0 / 12.0)));
    CHECK(wide.voices[0].pan == Approx(-1.0f));
    CHECK(wide.voices[6].pan == Approx(1.0f));
    CHECK(wide.voices[3].detuneRatio == Approx(1.0f));
}
