#include "Core/Dsp/Math.h"
#include "Core/Dsp/Random.h"
#include "Core/Library/ParameterTable.h"
#include "EngineSupport.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

namespace
{
constexpr double testRate = 48000.0;
constexpr int blockSize = 32;

template <typename Effect>
void processInBlocks(Effect& effect, std::vector<float>& left, std::vector<float>& right)
{
    const int total = static_cast<int>(left.size());

    for (int start = 0; start < total; start += blockSize)
        effect.process(left.data() + start, right.data() + start, std::min(blockSize, total - start));
}

std::vector<float> sine(int samples, float level, double frequency = 440.0)
{
    std::vector<float> signal(static_cast<std::size_t>(samples));

    for (int index = 0; index < samples; ++index)
        signal[static_cast<std::size_t>(index)] =
            level * static_cast<float>(std::sin(ASM::twoPi * frequency * index / testRate));

    return signal;
}

double energy(const std::vector<float>& signal, std::size_t from, std::size_t to)
{
    double total = 0.0;

    for (std::size_t index = from; index < to; ++index)
        total += static_cast<double>(signal[index]) * signal[index];

    return total / static_cast<double>(to - from);
}
}

TEST_CASE("Distortion keeps its level within three decibels", "[fx]")
{
    const auto input = sine(48000, static_cast<float>(ASM::decibelsToGain(-12.0)));

    for (const auto mode : {ASM::DistortionMode::soft, ASM::DistortionMode::hard, ASM::DistortionMode::tube,
                            ASM::DistortionMode::fold, ASM::DistortionMode::bitCrush})
        for (const float drive : {0.0f, 0.5f, 1.0f})
        {
            ASM::Distortion distortion;
            distortion.prepare(testRate);
            distortion.set({true, mode, drive, 1.0f, 1.0f});
            distortion.reset();
            auto left = input;
            auto right = input;
            processInBlocks(distortion, left, right);
            const double change =
                10.0 * std::log10(energy(left, 4800, left.size()) / energy(input, 4800, input.size()));
            INFO("mode " << static_cast<int>(mode) << " drive " << drive);
            CHECK(std::abs(change) < 3.0);
        }
}

TEST_CASE("Switched off effects leave the signal untouched", "[fx]")
{
    ASM::FxChain chain;
    chain.prepare(testRate);
    chain.set(ASM::Patch::defaults(), {}, 120.0);
    const auto input = sine(4800, 0.5f);
    auto left = input;
    auto right = input;
    processInBlocks(chain, left, right);
    CHECK(left == input);
    CHECK(right == input);
}

TEST_CASE("Bypass crossfades over twenty milliseconds without a jump", "[fx]")
{
    ASM::Reverb reverb;
    reverb.prepare(testRate);
    reverb.set({true, 0.5f, 0.5f, 0.0f, 1.0f, 1.0f});
    reverb.reset();
    auto left = sine(9600, 0.5f, 100.0);
    auto right = left;
    processInBlocks(reverb, left, right);
    reverb.set({false, 0.5f, 0.5f, 0.0f, 1.0f, 1.0f});
    auto nextLeft = sine(9600, 0.5f, 100.0);
    auto nextRight = nextLeft;
    processInBlocks(reverb, nextLeft, nextRight);

    CHECK(std::abs(nextLeft.front() - left.back()) < 0.2f);
    CHECK(std::abs(nextLeft.back() - sine(9600, 0.5f, 100.0).back()) < 1.0e-6f);
}

TEST_CASE("Delay repeats exactly on the tempo grid", "[fx]")
{
    auto patch = ASM::Patch::defaults();
    ASM::Test::setValue(patch, "delay.on", 1.0f);
    ASM::Test::setValue(patch, "delay.mix", 1.0f);
    ASM::Test::setValue(patch, "delay.lowcut", 20.0f);
    ASM::Test::setValue(patch, "delay.highcut", 20000.0f);
    ASM::FxChain chain;
    chain.prepare(testRate);
    chain.set(patch, {}, 120.0);
    chain.reset();

    std::vector<float> left(30000, 0.0f);
    left[0] = 1.0f;
    auto right = left;
    processInBlocks(chain, left, right);

    const auto first = std::find_if(left.begin() + 1, left.end(), [](float value) { return std::abs(value) > 0.01f; });
    CHECK(first - left.begin() == 12000);
    CHECK(std::abs(left[24000]) > 0.05f);
}

TEST_CASE("Maximum reverb decays and stays silent", "[fx]")
{
    ASM::Reverb reverb;
    reverb.prepare(testRate);
    reverb.set({true, 1.0f, 0.0f, 200.0f, 1.0f, 1.0f});
    reverb.reset();

    std::vector<float> left(static_cast<std::size_t>(testRate * 12), 0.0f);
    ASM::Random random(5);

    for (std::size_t index = 0; index < 4800; ++index)
        left[index] = random.bipolar();

    auto right = left;
    processInBlocks(reverb, left, right);
    const double early = energy(left, 12000, 16800);
    const double late = energy(left, left.size() - 4800, left.size());
    CHECK(10.0 * std::log10(late / early) < -60.0);

    std::vector<float> silenceLeft(static_cast<std::size_t>(testRate * 60), 0.0f);
    auto silenceRight = silenceLeft;
    processInBlocks(reverb, silenceLeft, silenceRight);
    CHECK(energy(silenceLeft, silenceLeft.size() - 48000, silenceLeft.size()) < 1.0e-20);
}

TEST_CASE("Random patches never exceed full scale", "[fx]")
{
    const auto& table = ASM::parameterTable();
    ASM::Random random(17);
    int loud = 0;

    for (int trial = 0; trial < 40; ++trial)
    {
        auto patch = ASM::Patch::defaults();

        for (std::size_t index = 0; index < table.size(); ++index)
        {
            const auto& spec = table[index];
            const float value = spec.minimum + random.unipolar() * (spec.maximum - spec.minimum);
            patch.set(static_cast<int>(index), ASM::constrainValue(spec, value));
        }

        patch.set(ASM::findParameter("master.volume"), 6.0f);
        const auto engine = ASM::Test::makeEngine(patch);
        const auto output = ASM::Test::run(*engine, 9600, {ASM::Test::noteOn(0, 36), ASM::Test::noteOn(0, 64)});

        if (!(output.peak() <= 1.0f))
            ++loud;
    }

    CHECK(loud == 0);
}
