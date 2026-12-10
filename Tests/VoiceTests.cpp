#include "EngineSupport.h"
#include "TestSupport.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

using ASM::Test::makeEngine;
using ASM::Test::noteOff;
using ASM::Test::noteOn;
using ASM::Test::run;
using ASM::Test::setValue;

namespace
{
ASM::Patch busyPatch()
{
    auto patch = ASM::Patch::defaults();
    setValue(patch, "oscA.table", 8.0f);
    setValue(patch, "oscA.warp", 1.0f);
    setValue(patch, "oscA.warpAmt", 0.3f);
    setValue(patch, "oscA.unison", 5.0f);
    setValue(patch, "oscB.on", 1.0f);
    setValue(patch, "oscB.warp", 4.0f);
    setValue(patch, "oscB.warpAmt", 0.5f);
    setValue(patch, "sub.on", 1.0f);
    setValue(patch, "sub.direct", 1.0f);
    setValue(patch, "noise.on", 1.0f);
    setValue(patch, "noise.tone", -0.5f);
    setValue(patch, "flt1.cutoff", 900.0f);
    setValue(patch, "flt1.reso", 0.5f);
    setValue(patch, "master.glide", 0.05f);
    setValue(patch, "lfo1.sync", 0.0f);
    setValue(patch, "lfo1.rate", 7.0f);
    setValue(patch, "lfo2.mode", 0.0f);
    setValue(patch, "mod1.src", 4.0f);
    setValue(patch, "mod1.dst", 1.0f);
    setValue(patch, "mod1.amt", 0.8f);
    setValue(patch, "mod2.src", 5.0f);
    setValue(patch, "mod2.dst", 15.0f);
    setValue(patch, "mod2.amt", 0.2f);
    return patch;
}

std::vector<ASM::Event> phrase()
{
    return {noteOn(0, 48), noteOn(7, 60), noteOn(1001, 67), noteOff(5003, 48), noteOn(9000, 72), noteOff(12345, 60),
            noteOff(15000, 67), noteOff(16001, 72)};
}
}

TEST_CASE("A note sounds and ends after its release", "[voice]")
{
    const auto engine = makeEngine(ASM::Patch::defaults());
    const auto held = run(*engine, 24000, {noteOn(0, 69)});
    CHECK(held.peak() > 0.05f);
    CHECK(held.peak() <= 1.0f);
    CHECK(engine->activeVoices() == 1);

    run(*engine, 24000, {noteOff(0, 69)});
    CHECK(engine->activeVoices() == 0);
}

TEST_CASE("Output does not depend on the block size", "[voice]")
{
    const auto patch = busyPatch();
    const auto reference = run(*makeEngine(patch), 20000, phrase(), 1);
    CHECK(reference.peak() > 0.05f);

    for (const int blockSize : {32, 64, 441, 2048})
    {
        const auto output = run(*makeEngine(patch), 20000, phrase(), blockSize);
        float worst = 0.0f;

        for (std::size_t index = 0; index < output.left.size(); ++index)
            worst = std::max({worst, std::abs(output.left[index] - reference.left[index]),
                              std::abs(output.right[index] - reference.right[index])});

        INFO("block size " << blockSize);
        CHECK(worst < 1.0e-6f);
    }
}

TEST_CASE("Polyphony limit holds when notes are stolen", "[voice]")
{
    const auto engine = makeEngine(ASM::Patch::defaults());
    std::vector<ASM::Event> events;

    for (int index = 0; index < 40; ++index)
        events.push_back(noteOn(index * 10, 36 + index));

    const auto output = run(*engine, 4800, events);
    CHECK(engine->activeVoices() == 16);
    CHECK(output.peak() <= 1.0f);

    std::vector<ASM::Event> releases;

    for (int index = 0; index < 40; ++index)
        releases.push_back(noteOff(index, 36 + index));

    run(*engine, 24000, releases);
    CHECK(engine->activeVoices() == 0);
}

TEST_CASE("Mono and legato keep one voice and return to the held note", "[voice]")
{
    for (const float mode : {1.0f, 2.0f})
    {
        auto patch = ASM::Patch::defaults();
        setValue(patch, "master.mode", mode);
        const auto engine = makeEngine(patch);
        run(*engine, 4800, {noteOn(0, 57), noteOn(2000, 69)});
        CHECK(engine->activeVoices() == 1);

        const auto back = run(*engine, 65536, {noteOff(0, 69)});
        CHECK(engine->activeVoices() == 1);
        CHECK(ASM::Test::loudestOutsideHarmonicsDecibels(back.left, 220.0, 48000.0, 2) < -40.0);

        run(*engine, 24000, {noteOff(0, 57)});
        CHECK(engine->activeVoices() == 0);
    }
}

TEST_CASE("Sustain pedal, all notes off and all sound off", "[voice]")
{
    const auto engine = makeEngine(ASM::Patch::defaults());
    const ASM::Event pedalDown{0, ASM::EventType::controller, ASM::sustainController, 1.0f};
    const ASM::Event pedalUp{0, ASM::EventType::controller, ASM::sustainController, 0.0f};

    run(*engine, 24000, {pedalDown, noteOn(1, 60), noteOff(100, 60)});
    CHECK(engine->activeVoices() == 1);
    run(*engine, 24000, {pedalUp});
    CHECK(engine->activeVoices() == 0);

    run(*engine, 128, {noteOn(0, 60), noteOn(0, 64)});
    run(*engine, 24000, {{0, ASM::EventType::allNotesOff, 0, 0.0f}});
    CHECK(engine->activeVoices() == 0);

    run(*engine, 128, {noteOn(0, 60)});
    run(*engine, 128, {{0, ASM::EventType::allSoundOff, 0, 0.0f}});
    CHECK(engine->activeVoices() == 0);
}

TEST_CASE("Pitch bend follows the bend range", "[voice]")
{
    auto patch = ASM::Patch::defaults();
    setValue(patch, "master.bend", 12.0f);
    const auto engine = makeEngine(patch);
    const auto output = run(*engine, 65536, {{0, ASM::EventType::pitchBend, 0, 1.0f}, noteOn(1, 57)});
    CHECK(ASM::Test::loudestOutsideHarmonicsDecibels(output.left, 440.0, 48000.0, 2) < -40.0);
}
