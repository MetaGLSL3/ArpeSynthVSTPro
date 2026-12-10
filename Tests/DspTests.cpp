#include "Core/Dsp/Fft.h"
#include "Core/Dsp/Halfband.h"
#include "Core/Dsp/Math.h"
#include "Core/Dsp/Random.h"
#include "Core/Dsp/Smoother.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <complex>
#include <vector>

using Catch::Approx;

TEST_CASE("Notes, decibels and pan follow their definitions", "[dsp]")
{
    CHECK(ASM::noteToHz(69.0) == Approx(440.0));
    CHECK(ASM::noteToHz(57.0) == Approx(220.0));
    CHECK(ASM::decibelsToGain(-6.0) == Approx(0.501187).epsilon(1.0e-5));
    CHECK(ASM::gainToDecibels(ASM::decibelsToGain(-37.5)) == Approx(-37.5));

    const auto centre = ASM::equalPowerPan(0.0f);
    const auto left = ASM::equalPowerPan(-1.0f);
    CHECK(centre.left == Approx(centre.right));
    CHECK(centre.left * centre.left + centre.right * centre.right == Approx(1.0f));
    CHECK(left.left == Approx(1.0f));
    CHECK(left.right == Approx(0.0f).margin(1.0e-6));
}

TEST_CASE("Smoother reaches its target after exactly twenty milliseconds", "[dsp]")
{
    ASM::Smoother smoother;
    smoother.prepare(48000.0);
    smoother.reset(0.0f);
    smoother.setTarget(1.0f);

    for (int sample = 0; sample < 959; ++sample)
        smoother.next();

    CHECK(smoother.value() < 1.0f);
    CHECK(smoother.next() == 1.0f);
    CHECK_FALSE(smoother.isSmoothing());
}

TEST_CASE("Random sequences repeat with the same seed", "[dsp]")
{
    ASM::Random first(1234);
    ASM::Random second(1234);
    ASM::Random other(1235);
    bool identical = true;
    bool different = false;
    bool inRange = true;

    for (int index = 0; index < 10000; ++index)
    {
        const float value = first.bipolar();
        identical = identical && value == second.bipolar();
        different = different || value != other.bipolar();
        inRange = inRange && value >= -1.0f && value < 1.0f;
    }

    CHECK(identical);
    CHECK(different);
    CHECK(inRange);
}

TEST_CASE("FFT forward then inverse restores the signal", "[dsp]")
{
    constexpr int size = 2048;
    ASM::Random random(7);
    std::vector<std::complex<double>> data(size);

    for (auto& value : data)
        value = random.bipolar();

    const auto original = data;
    const ASM::Fft fft(size);
    fft.forward(data);
    fft.inverse(data);
    double worst = 0.0;

    for (std::size_t index = 0; index < data.size(); ++index)
        worst = std::max(worst, std::abs(data[index] - original[index]));

    CHECK(worst < 1.0e-5);
}

TEST_CASE("Halfband filter is flat in the passband and rejects the stopband", "[dsp]")
{
    constexpr int size = 4096;
    ASM::Halfband filter;
    std::vector<std::complex<double>> response(size);

    for (int index = 0; index < size; ++index)
        response[static_cast<std::size_t>(index)] = filter.process(index == 0 ? 1.0f : 0.0f);

    ASM::Fft(size).forward(response);
    double ripple = 0.0;
    double leak = -200.0;

    for (int bin = 0; bin <= size / 2; ++bin)
    {
        const double frequency = static_cast<double>(bin) / size;
        const double level = ASM::gainToDecibels(std::abs(response[static_cast<std::size_t>(bin)]));

        if (frequency <= 0.2)
            ripple = std::max(ripple, std::abs(level));

        if (frequency >= 0.3)
            leak = std::max(leak, level);
    }

    CHECK(ripple < 0.1);
    CHECK(leak < -70.0);
}
