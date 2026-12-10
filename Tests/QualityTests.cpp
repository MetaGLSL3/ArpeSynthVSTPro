#include "BinaryData.h"
#include "EngineSupport.h"
#include "Plugin/PresetIo.h"
#include "Plugin/Processor.h"

#include <catch2/catch_test_macros.hpp>

#define NOMINMAX
#include <windows.h>
#include <psapi.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <random>
#include <thread>
#include <vector>

namespace
{
constexpr double rate = 48000.0;
constexpr int block = 128;

ASM::Patch heavyPatch(int unison)
{
    auto patch = ASM::Patch::defaults();
    const auto set = [&patch](const char* id, float value) { patch.set(ASM::findParameter(id), value); };
    set("oscA.on", 1);
    set("oscB.on", 1);
    set("oscA.unison", static_cast<float>(unison));
    set("oscB.unison", static_cast<float>(unison));
    set("oscA.table", 1);
    set("oscB.table", 11);
    set("flt1.on", 1);
    set("flt2.on", 1);
    set("flt1.cutoff", 3000);
    set("flt2.cutoff", 6000);
    set("master.poly", 32);

    for (const char* id : {"dist.on", "chorus.on", "delay.on", "reverb.on"})
        set(id, 1);

    return patch;
}

double load(int voices, int unison)
{
    auto engine = std::make_unique<ASM::Engine>();
    engine->prepare(rate);
    engine->setPatch(heavyPatch(unison));
    std::vector<ASM::Event> events;

    for (int voice = 0; voice < voices; ++voice)
        events.push_back({0, ASM::EventType::noteOn, 36 + voice * 3, 0.8f});

    std::vector<float> left(block);
    std::vector<float> right(block);
    const ASM::Transport transport;
    constexpr int blocks = 1500;
    engine->process(left.data(), right.data(), block, events.data(), static_cast<int>(events.size()), transport);
    double best = 1.0e9;

    for (int pass = 0; pass < 3; ++pass)
    {
        const auto start = std::chrono::steady_clock::now();

        for (int index = 0; index < blocks; ++index)
            engine->process(left.data(), right.data(), block, nullptr, 0, transport);

        const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
        best = std::min(best, elapsed.count() / (blocks * block / rate));
    }

    CHECK(engine->activeVoices() == voices);
    return best;
}

std::size_t privateBytes()
{
    PROCESS_MEMORY_COUNTERS_EX counters{};
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                         sizeof(counters));
    return counters.PrivateUsage;
}

struct SoakResult
{
    int hanging = 0;
    bool finite = true;
};

SoakResult soak(const std::vector<ASM::Preset>& presets, unsigned int seed, double hours)
{
    std::mt19937 random(seed);
    const auto pick = [&random](int low, int high) { return std::uniform_int_distribution<int>(low, high)(random); };
    auto engine = std::make_unique<ASM::Engine>();
    engine->prepare(rate);
    std::vector<float> left(1024);
    std::vector<float> right(1024);
    std::vector<ASM::Event> events;
    events.reserve(16);
    SoakResult result;
    const auto total = static_cast<long long>(hours * 3600.0 * rate);
    const auto segment = static_cast<long long>(60.0 * rate);
    long long done = 0;

    while (done < total)
    {
        auto patch = presets[static_cast<std::size_t>(pick(0, static_cast<int>(presets.size()) - 1))].toPatch();
        patch.set(ASM::findParameter("arp.latch"), 0.0f);
        engine->setPatch(patch);
        std::vector<int> held;
        const ASM::Transport transport;
        const auto run = [&](long long samples, bool play)
        {
            for (long long position = 0; position < samples;)
            {
                const int size = pick(1, 1024);
                events.clear();

                if (play && pick(0, 20) == 0)
                {
                    const int note = pick(24, 96);
                    held.push_back(note);
                    events.push_back({0, ASM::EventType::noteOn, note, 0.7f});
                }

                if (play && !held.empty() && pick(0, 12) == 0)
                {
                    events.push_back({size - 1, ASM::EventType::noteOff, held.back(), 0.0f});
                    held.pop_back();
                }

                if (play && pick(0, 200) == 0)
                    events.push_back({size - 1, ASM::EventType::controller, ASM::sustainController, 0.0f});

                engine->process(left.data(), right.data(), size, events.data(), static_cast<int>(events.size()),
                                transport);

                for (int index = 0; index < size; ++index)
                    result.finite = result.finite && std::isfinite(left[static_cast<std::size_t>(index)])
                                    && std::abs(left[static_cast<std::size_t>(index)]) <= 1.0f;

                position += size;
            }
        };

        run(segment, true);

        for (const int note : held)
        {
            const ASM::Event off{0, ASM::EventType::noteOff, note, 0.0f};
            engine->process(left.data(), right.data(), 1, &off, 1, transport);
        }

        held.clear();
        run(static_cast<long long>(25.0 * rate), false);
        result.hanging += engine->activeVoices();
        done += segment;
    }

    return result;
}

std::vector<float> renderThrough(bool nonRealtime, int blockSize)
{
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("asm-determinism");
    ASM::Processor processor(root);
    auto patch = heavyPatch(3);
    patch.set(ASM::findParameter("arp.on"), 1.0f);
    processor.applyPatch(patch, {});
    processor.setNonRealtime(nonRealtime);
    processor.prepareToPlay(rate, blockSize);
    constexpr int length = 96000;
    std::vector<float> result;
    result.reserve(length);

    for (int position = 0; position < length; position += blockSize)
    {
        const int size = std::min(blockSize, length - position);
        juce::AudioBuffer<float> audio(2, size);
        juce::MidiBuffer midi;

        if (position == 0)
            midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.8f), 0);

        if (position <= 48000 && 48000 < position + size)
            midi.addEvent(juce::MidiMessage::noteOff(1, 48), 48000 - position);

        processor.processBlock(audio, midi);
        result.insert(result.end(), audio.getReadPointer(0), audio.getReadPointer(0) + size);
    }

    return result;
}
}

TEST_CASE("Eight unison voices stay under fifteen percent of real time", "[.benchmark]")
{
    const double used = load(8, 4);
    std::printf("8 voices x 4 unison: %.1f %%\n", used * 100.0);
    CHECK(used < 0.15);
}

TEST_CASE("Sixteen voices with sixteen unison stay under sixty percent", "[.benchmark]")
{
    const double used = load(16, 16);
    std::printf("16 voices x 16 unison: %.1f %%\n", used * 100.0);
    CHECK(used < 0.60);
}

TEST_CASE("Eight simulated hours leave no hanging note and no memory growth", "[.soak]")
{
    const auto presets = ASM::readFactoryBank(ASMAssets::factory_bank_json_gz,
                                              static_cast<std::size_t>(ASMAssets::factory_bank_json_gzSize));
    constexpr int instances = 4;
    const auto pass = [&presets](unsigned int seed, double hours)
    {
        std::array<SoakResult, instances> results{};
        std::vector<std::thread> workers;

        for (unsigned int worker = 0; worker < instances; ++worker)
            workers.emplace_back([&, worker] { results[worker] = soak(presets, seed + worker, hours); });

        for (auto& worker : workers)
            worker.join();

        for (const auto& result : results)
        {
            CHECK(result.hanging == 0);
            CHECK(result.finite);
        }
    };

    pass(1, 0.25);
    const auto before = privateBytes();
    pass(100, 2.0);
    CHECK(privateBytes() < before + 32u * 1024u * 1024u);
}

TEST_CASE("Hosts can run many instances at any sample rate", "[quality]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("asm-hosts");
    std::vector<std::unique_ptr<ASM::Processor>> processors;

    for (int index = 0; index < 8; ++index)
        processors.push_back(std::make_unique<ASM::Processor>(root));

    juce::MidiBuffer midi;

    for (const double sampleRate : {44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0})
    {
        for (auto& processor : processors)
        {
            processor->prepareToPlay(sampleRate, 256);
            juce::AudioBuffer<float> audio(2, 256);
            midi.clear();
            midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
            float peak = 0.0f;

            for (int turn = 0; turn < 20; ++turn)
            {
                processor->processBlock(audio, midi);
                peak = std::max(peak, audio.getMagnitude(0, 256));
            }

            CHECK(peak > 0.01f);
            CHECK(peak <= 1.0f);
            processor->releaseResources();
        }
    }

    CHECK_FALSE(root.exists());
}

TEST_CASE("Offline and realtime rendering give the same samples", "[quality]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto realtime = renderThrough(false, 64);
    CHECK(renderThrough(true, 64) == realtime);
    CHECK(renderThrough(true, 4096) == realtime);
}
