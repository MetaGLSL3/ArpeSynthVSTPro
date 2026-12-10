#include "Plugin/Processor.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <new>

namespace
{
thread_local bool guarding = false;
thread_local int violations = 0;

void* allocate(std::size_t size)
{
    violations += guarding ? 1 : 0;

    if (void* memory = std::malloc(size > 0 ? size : 1))
        return memory;

    throw std::bad_alloc();
}

void release(void* memory) noexcept
{
    violations += guarding && memory != nullptr ? 1 : 0;
    std::free(memory);
}
}

void* operator new(std::size_t size)
{
    return allocate(size);
}

void* operator new[](std::size_t size)
{
    return allocate(size);
}

void operator delete(void* memory) noexcept
{
    release(memory);
}

void operator delete[](void* memory) noexcept
{
    release(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    release(memory);
}

void operator delete[](void* memory, std::size_t) noexcept
{
    release(memory);
}

TEST_CASE("Audio processing never allocates", "[realtime]")
{
    const juce::ScopedJuceInitialiser_GUI initialiser;
    constexpr int largestBlock = 512;
    ASM::Processor processor;
    processor.prepareToPlay(48000.0, largestBlock);

    juce::Random random(41);
    juce::AudioBuffer<float> audio(2, largestBlock);
    juce::MidiBuffer midi;
    midi.ensureSize(4096);
    const auto& table = ASM::parameterTable();
    violations = 0;

    for (int block = 0; block < 20000; ++block)
    {
        if (block % 500 == 0)
        {
            auto patch = ASM::Patch::defaults();

            for (std::size_t index = 0; index < table.size(); ++index)
                if (random.nextFloat() < 0.4f)
                    patch.values[index] = ASM::constrainValue(
                        table[index], juce::jmap(random.nextFloat(), table[index].minimum, table[index].maximum));

            patch.set(ASM::findParameter("master.poly"), 4.0f);
            processor.applyPatch(patch, "random");
        }

        const int size = 1 + random.nextInt(32);
        midi.clear();

        if (random.nextFloat() < 0.2f)
        {
            const int note = 36 + random.nextInt(48);
            const auto message = random.nextBool() ? juce::MidiMessage::noteOn(1, note, 0.7f)
                                                   : juce::MidiMessage::noteOff(1, note);
            midi.addEvent(message, random.nextInt(size));
        }

        if (random.nextFloat() < 0.02f)
            midi.addEvent(juce::MidiMessage::controllerEvent(1, random.nextBool() ? 1 : 64, random.nextInt(128)), 0);

        juce::AudioBuffer<float> view(audio.getArrayOfWritePointers(), 2, size);
        guarding = true;
        processor.processBlock(view, midi);
        guarding = false;
    }

    CHECK(violations == 0);
}
