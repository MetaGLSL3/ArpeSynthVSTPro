#include "Core/Dsp/SpscQueue.h"
#include "Core/Dsp/TripleBuffer.h"
#include "Plugin/Processor.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <thread>

TEST_CASE("Triple buffer never hands out a torn value", "[bridge]")
{
    using Block = std::array<std::uint64_t, 64>;
    constexpr std::uint64_t swaps = 1000000;
    auto buffer = std::make_unique<ASM::TripleBuffer<Block>>();
    std::atomic<bool> done{false};
    std::uint64_t torn = 0;
    std::uint64_t backwards = 0;
    std::uint64_t last = 0;

    std::thread consumer([&]
    {
        Block block{};
        const auto check = [&]
        {
            if (!buffer->read(block))
                return;

            torn += std::all_of(block.begin(), block.end(), [&](auto value) { return value == block[0]; }) ? 0u : 1u;
            backwards += block[0] < last ? 1u : 0u;
            last = block[0];
        };

        while (!done.load())
            check();

        check();
    });

    Block block{};

    for (std::uint64_t turn = 1; turn <= swaps; ++turn)
    {
        block.fill(turn);
        buffer->write(block);
    }

    done.store(true);
    consumer.join();
    CHECK(torn == 0);
    CHECK(backwards == 0);
    CHECK(last == swaps);
}

TEST_CASE("Queue keeps every message in order across threads", "[bridge]")
{
    constexpr int messages = 200000;
    ASM::SpscQueue<int, 32> queue;
    int wrong = 0;

    std::thread consumer([&]
    {
        for (int expected = 0; expected < messages;)
        {
            int value = 0;

            if (queue.pop(value))
                wrong += value == expected++ ? 0 : 1;
        }
    });

    for (int value = 0; value < messages;)
        if (queue.push(value))
            ++value;

    consumer.join();
    CHECK(wrong == 0);
}

TEST_CASE("Interface notes sound and reach the snapshot", "[bridge]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    ASM::Processor processor;
    processor.prepareToPlay(48000.0, 512);
    CHECK(processor.postEvent({0, ASM::EventType::noteOn, 60, 0.8f}));

    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;

    for (int block = 0; block < 8; ++block)
        processor.processBlock(audio, midi);

    ASM::UiSnapshot snapshot;
    REQUIRE(processor.readSnapshot(snapshot));
    CHECK(snapshot.status.voices == 1);
    CHECK(snapshot.peak > 0.01f);
    CHECK(snapshot.status.arpStep == -1);
    CHECK(std::any_of(snapshot.scope.begin(), snapshot.scope.end(), [](float value) { return value != 0.0f; }));
}
