#include "Core/Arp/Arpeggiator.h"
#include "EngineSupport.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using ASM::Test::makeEngine;
using ASM::Test::noteOff;
using ASM::Test::noteOn;
using ASM::Test::run;
using ASM::Test::setValue;

namespace
{
constexpr double beatsPerSample = 120.0 / (60.0 * 48000.0);

struct Played
{
    int sample;
    ASM::ArpNote note;
};

std::vector<Played> play(const ASM::ArpSettings& settings, const std::vector<int>& keys, int samples)
{
    ASM::Arpeggiator arpeggiator;
    ASM::ArpNotes notes;
    arpeggiator.set(settings, notes);

    for (const int key : keys)
        arpeggiator.keyDown(key, 0.0, true);

    std::vector<Played> result;

    for (int sample = 0; sample < samples; ++sample)
    {
        ASM::ArpNotes due;
        arpeggiator.collect(sample * beatsPerSample, beatsPerSample * 1.0e-3, due);

        for (int index = 0; index < due.count; ++index)
            result.push_back({sample, due.notes[static_cast<std::size_t>(index)]});
    }

    return result;
}

std::vector<int> noteOns(const std::vector<Played>& events)
{
    std::vector<int> result;

    for (const auto& event : events)
        if (event.note.on)
            result.push_back(event.note.note);

    return result;
}

ASM::ArpSettings enabled(ASM::ArpMode mode, int octaves = 1)
{
    ASM::ArpSettings settings;
    settings.on = true;
    settings.mode = mode;
    settings.octaves = octaves;
    return settings;
}

ASM::Patch arpPatch()
{
    auto patch = ASM::Patch::defaults();
    setValue(patch, "arp.on", 1.0f);
    setValue(patch, "env1.r", 0.01f);
    return patch;
}
}

TEST_CASE("Sixteenth notes at 120 BPM are 6000 samples apart", "[arp]")
{
    const auto events = play(enabled(ASM::ArpMode::up), {60}, 48000);
    std::vector<int> starts;
    std::vector<int> ends;

    for (const auto& event : events)
        (event.note.on ? starts : ends).push_back(event.sample);

    REQUIRE(starts.size() == 8);

    for (std::size_t index = 0; index < starts.size(); ++index)
    {
        CHECK(std::abs(starts[index] - static_cast<int>(index) * 6000) <= 1);
        CHECK(std::abs(ends[index] - starts[index] - 3000) <= 1);
    }
}

TEST_CASE("Modes order the held notes across octaves", "[arp]")
{
    using enum ASM::ArpMode;
    const std::vector<int> keys{64, 60, 67};
    const auto sequence = [&](ASM::ArpMode mode, int octaves = 1)
    {
        auto notes = noteOns(play(enabled(mode, octaves), keys, 36000));
        return notes;
    };

    CHECK(sequence(up) == std::vector<int>{60, 64, 67, 60, 64, 67});
    CHECK(sequence(down) == std::vector<int>{67, 64, 60, 67, 64, 60});
    CHECK(sequence(upDown) == std::vector<int>{60, 64, 67, 64, 60, 64});
    CHECK(sequence(asPlayed) == std::vector<int>{64, 60, 67, 64, 60, 67});
    CHECK(sequence(up, 2) == std::vector<int>{60, 64, 67, 72, 76, 79});
    CHECK(sequence(chord).size() == 18);
    CHECK(sequence(random) == sequence(random));
}

TEST_CASE("Swing delays off beats and ties and rests shape the pattern", "[arp]")
{
    auto settings = enabled(ASM::ArpMode::up);
    settings.swing = 0.75;
    auto events = play(settings, {60}, 24000);
    std::vector<int> starts;

    for (const auto& event : events)
        if (event.note.on)
            starts.push_back(event.sample);

    REQUIRE(starts.size() == 4);
    CHECK(std::abs(starts[1] - 9000) <= 1);
    CHECK(std::abs(starts[2] - 12000) <= 1);

    settings = enabled(ASM::ArpMode::up);
    settings.length = 4;
    settings.steps[1].tie = true;
    settings.steps[2].on = false;
    events = play(settings, {60}, 24000);
    REQUIRE(noteOns(events).size() == 2);
    CHECK(std::abs(events[1].sample - 9000) <= 1);
    CHECK_FALSE(events[1].note.on);
    CHECK(std::abs(events[2].sample - 18000) <= 1);
}

TEST_CASE("Latch keeps notes until a new chord is played", "[arp]")
{
    auto settings = enabled(ASM::ArpMode::up);
    settings.latch = true;
    ASM::Arpeggiator arpeggiator;
    ASM::ArpNotes notes;
    arpeggiator.set(settings, notes);
    arpeggiator.keyDown(60, 0.0, true);
    arpeggiator.keyUp(60, notes);
    CHECK(arpeggiator.nextEventBeat() != ASM::Arpeggiator::never);

    arpeggiator.keyDown(72, 1.0, true);
    ASM::ArpNotes due;
    arpeggiator.collect(1.0, 1.0e-6, due);
    REQUIRE(due.count == 1);
    CHECK(due.notes[0].note == 72);

    settings.latch = false;
    arpeggiator.keyUp(72, notes);
    ASM::ArpNotes released;
    arpeggiator.set(settings, released);
    CHECK(released.count == 1);
    CHECK(arpeggiator.nextEventBeat() == ASM::Arpeggiator::never);
}

TEST_CASE("Engine arpeggiator never leaves a note hanging", "[arp]")
{
    const ASM::Transport playing{true, 120.0, 0.0};
    const ASM::Transport stopped{false, 120.0, 0.0};

    SECTION("release of the keys")
    {
        const auto engine = makeEngine(arpPatch());
        CHECK(run(*engine, 24000, {noteOn(0, 60), noteOn(0, 64)}).peak() > 0.05f);
        run(*engine, 12000, {noteOff(0, 60), noteOff(0, 64)});
        CHECK(engine->activeVoices() == 0);
    }

    SECTION("transport stop, jump and loop")
    {
        const auto engine = makeEngine(arpPatch());
        run(*engine, 7000, {noteOn(0, 60)}, 128, playing);
        run(*engine, 7000, {}, 128, {true, 120.0, 32.1});
        run(*engine, 7000, {}, 128, {true, 120.0, 0.0});
        run(*engine, 7000, {}, 128, stopped);
        run(*engine, 12000, {noteOff(0, 60)}, 128, stopped);
        CHECK(engine->activeVoices() == 0);
    }

    SECTION("bypass, mode change and panic")
    {
        for (const int action : {0, 1, 2})
        {
            auto patch = arpPatch();
            setValue(patch, "arp.gate", 1.0f);
            const auto engine = makeEngine(patch);
            run(*engine, 7000, {noteOn(0, 60)});

            if (action == 0)
                setValue(patch, "arp.on", 0.0f);
            else if (action == 1)
                setValue(patch, "arp.mode", 3.0f);

            engine->setPatch(patch);

            if (action == 1)
                run(*engine, 100, {noteOff(0, 60)});
            else if (action == 2)
                run(*engine, 100, {{0, ASM::EventType::allNotesOff, 0, 0.0f}});

            run(*engine, 12000);
            CHECK(engine->activeVoices() == 0);
        }
    }
}

TEST_CASE("Arpeggiated output does not depend on the block size", "[arp]")
{
    const std::vector<ASM::Event> events{noteOn(0, 60), noteOn(100, 67), noteOff(30000, 60), noteOff(30000, 67)};
    const auto reference = run(*makeEngine(arpPatch()), 36000, events, 1);

    for (const int blockSize : {64, 2048})
    {
        const auto output = run(*makeEngine(arpPatch()), 36000, events, blockSize);
        float worst = 0.0f;

        for (std::size_t index = 0; index < output.left.size(); ++index)
            worst = std::max(worst, std::abs(output.left[index] - reference.left[index]));

        CHECK(worst < 1.0e-6f);
    }
}
