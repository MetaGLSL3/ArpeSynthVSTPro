#include "Core/Dsp/Division.h"
#include "Core/Voice/Envelope.h"
#include "Core/Voice/Lfo.h"
#include "Core/Voice/ModMatrix.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>

using Catch::Approx;

namespace
{
constexpr double testRate = 48000.0;
}

TEST_CASE("Envelope times are sample accurate and release frees it", "[envelope]")
{
    ASM::Envelope envelope;
    envelope.prepare(testRate);
    ASM::EnvelopeSettings settings;
    settings.attack = 0.1f;
    settings.decay = 0.05f;
    settings.sustain = 0.5f;
    settings.release = 0.1f;
    envelope.set(settings);
    envelope.noteOn();

    int peakAt = 0;

    for (int sample = 1; sample <= 4900 && peakAt == 0; ++sample)
        if (envelope.next() >= 1.0f)
            peakAt = sample;

    CHECK(std::abs(peakAt - 4800) <= 32);

    for (int sample = 0; sample < 2400; ++sample)
        envelope.next();

    CHECK(envelope.value() == Approx(0.5f));
    envelope.noteOff();

    for (int sample = 0; sample < 4799; ++sample)
        envelope.next();

    CHECK(envelope.isActive());
    envelope.next();
    CHECK_FALSE(envelope.isActive());
    CHECK(envelope.value() == 0.0f);
}

TEST_CASE("Envelope ramps are never shorter than one millisecond and curves bend them", "[envelope]")
{
    ASM::Envelope envelope;
    envelope.prepare(testRate);
    ASM::EnvelopeSettings settings;
    settings.attack = 0.0f;
    envelope.set(settings);
    envelope.noteOn();
    CHECK(envelope.next() == Approx(1.0f / 48.0f));

    settings.attack = 0.1f;
    settings.curve = 1.0f;
    envelope.reset();
    envelope.set(settings);
    envelope.noteOn();

    for (int sample = 0; sample < 2400; ++sample)
        envelope.next();

    CHECK(envelope.value() < 0.2f);
}

TEST_CASE("LFO rates, shapes, delay and modes", "[lfo]")
{
    ASM::LfoSettings settings;
    settings.division = ASM::quarterDivision;
    CHECK(ASM::lfoRateHz(settings, 120.0) == Approx(2.0f));

    for (const auto shape : {ASM::LfoShape::sine, ASM::LfoShape::triangle, ASM::LfoShape::sawUp,
                             ASM::LfoShape::sawDown, ASM::LfoShape::square, ASM::LfoShape::sampleAndHold,
                             ASM::LfoShape::smoothRandom})
        for (int step = 0; step < 400; ++step)
            CHECK(std::abs(ASM::lfoValue(shape, step * 0.037, 3)) <= 1.0f);

    ASM::Lfo lfo;
    lfo.start(5);
    settings.shape = ASM::LfoShape::sawUp;
    settings.delay = 0.5f;
    lfo.advance(12000, 2.0, settings, testRate);
    CHECK(lfo.value(settings, 0.0, testRate) == 0.0f);
    lfo.advance(18000, 2.0, settings, testRate);
    CHECK(lfo.value(settings, 0.0, testRate) == Approx(-0.5f));

    settings.delay = 0.0f;
    settings.mode = ASM::LfoMode::oneShot;
    lfo.advance(96000, 2.0, settings, testRate);
    CHECK(lfo.value(settings, 0.0, testRate) == Approx(1.0f).margin(1.0e-4));

    settings.mode = ASM::LfoMode::free;
    CHECK(lfo.value(settings, 7.25, testRate) == Approx(-0.5f));
    CHECK(lfo.value(settings, 123.75, testRate) == Approx(0.5f));
}

TEST_CASE("Modulation matrix sums slots and clamps at the limits", "[matrix]")
{
    ASM::ModSlots slots{};
    slots[0] = {ASM::ModSource::macro1, ASM::ModDestination::filter1Cutoff, 1.0f};
    slots[1] = {ASM::ModSource::lfo1, ASM::ModDestination::oscAWtPos, 0.5f};
    slots[2] = {ASM::ModSource::velocity, ASM::ModDestination::oscAWtPos, 0.25f};

    ASM::ModSources sources{};
    sources[static_cast<std::size_t>(ASM::ModSource::macro1)] = 1.0f;
    sources[static_cast<std::size_t>(ASM::ModSource::lfo1)] = -1.0f;
    sources[static_cast<std::size_t>(ASM::ModSource::velocity)] = 1.0f;

    const auto offsets = ASM::computeModulation(slots, sources);
    const float cutoff = offsets[static_cast<std::size_t>(ASM::ModDestination::filter1Cutoff)];

    CHECK(offsets[static_cast<std::size_t>(ASM::ModDestination::oscAWtPos)] == Approx(-0.25f));
    CHECK(ASM::modulateExponential(20.0f, cutoff, 20.0f, 20000.0f) == Approx(20000.0f));
    CHECK(ASM::modulateExponential(5000.0f, cutoff, 20.0f, 20000.0f) == 20000.0f);
    CHECK(ASM::modulateExponential(5000.0f, -cutoff, 20.0f, 20000.0f) == 20.0f);
    CHECK(ASM::modulateLinear(0.5f, 2.0f, 0.0f, 1.0f) == 1.0f);
}
