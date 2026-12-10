#include "Core/Product.h"
#include "Plugin/Parameters.h"
#include "Plugin/Processor.h"

#include <catch2/catch_test_macros.hpp>

#include <set>

namespace
{
constexpr double testSampleRate = 48000.0;
constexpr int testBlockSize = 128;
constexpr int stereoChannels = 2;

float renderBlock(ASM::Processor& processor, juce::MidiBuffer& midi, std::vector<float>* capture = nullptr)
{
    juce::AudioBuffer<float> audio(stereoChannels, testBlockSize);
    processor.processBlock(audio, midi);

    if (capture != nullptr)
        capture->insert(capture->end(), audio.getReadPointer(0), audio.getReadPointer(0) + testBlockSize);

    return audio.getMagnitude(0, testBlockSize);
}

juce::MidiBuffer noteOnBuffer(int note)
{
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, note, 1.0f), 0);
    return midi;
}

void randomise(ASM::Processor& processor, juce::Random& random)
{
    for (auto* parameter : processor.getParameters())
        parameter->setValueNotifyingHost(random.nextFloat());
}
}

TEST_CASE("Processor is silent until a note arrives", "[processor]")
{
    const juce::ScopedJuceInitialiser_GUI initialiser;
    ASM::Processor processor;
    processor.prepareToPlay(testSampleRate, testBlockSize);

    juce::MidiBuffer empty;
    CHECK(processor.getTotalNumOutputChannels() == stereoChannels);
    CHECK(renderBlock(processor, empty) == 0.0f);

    auto midi = noteOnBuffer(60);
    renderBlock(processor, midi);
    CHECK(renderBlock(processor, empty) > 0.05f);

    juce::AudioBuffer<float> audio(stereoChannels, testBlockSize);
    processor.processBlockBypassed(audio, empty);
    CHECK(audio.getMagnitude(0, testBlockSize) == 0.0f);
    CHECK(renderBlock(processor, empty) == 0.0f);
}

TEST_CASE("Product metadata names the owner", "[metadata]")
{
    CHECK(ASM::productName() == "ArpeSynthVST Pro");
    CHECK(ASM::copyrightNotice() == "Copyright (c) 2026 Patrick JAILLET - MetaGLSL");
}

TEST_CASE("Parameter table is consistent and fully exposed", "[parameters]")
{
    const juce::ScopedJuceInitialiser_GUI initialiser;
    ASM::Processor processor;
    const auto& table = ASM::parameterTable();
    std::set<std::string> ids;

    CHECK(table.size() == static_cast<std::size_t>(ASM::Index::count));
    CHECK(processor.getParameters().size() == ASM::Index::count);

    for (const auto& spec : table)
    {
        ids.insert(spec.id);
        CHECK(spec.defaultValue >= spec.minimum);
        CHECK(spec.defaultValue <= spec.maximum);

        const auto* parameter = processor.state().getParameter(juce::String(spec.id));
        REQUIRE(parameter != nullptr);
        CHECK(parameter->getVersionHint() == ASM::parameterVersion);
    }

    CHECK(ids.size() == table.size());
    CHECK(table[static_cast<std::size_t>(ASM::Index::master)].id == "master.volume");
    CHECK(table[static_cast<std::size_t>(ASM::Index::slot(0, 0))].id == "mod1.src");
    CHECK(table[static_cast<std::size_t>(ASM::Index::step(15, 2))].id == "arp.step16.tie");
}

TEST_CASE("State survives a round trip byte for byte", "[state]")
{
    const juce::ScopedJuceInitialiser_GUI initialiser;
    juce::Random random(11);

    for (int trial = 0; trial < 20; ++trial)
    {
        ASM::Processor source;
        ASM::Processor target;
        randomise(source, random);

        juce::MemoryBlock first;
        source.getStateInformation(first);
        target.setStateInformation(first.getData(), static_cast<int>(first.getSize()));
        juce::MemoryBlock second;
        target.getStateInformation(second);

        CHECK(first == second);
    }
}

TEST_CASE("Random state data never crashes the loader", "[state]")
{
    const juce::ScopedJuceInitialiser_GUI initialiser;
    ASM::Processor processor;
    juce::MemoryBlock valid;
    processor.getStateInformation(valid);
    juce::Random random(23);

    for (int trial = 0; trial < 1000; ++trial)
    {
        juce::MemoryBlock blob(static_cast<std::size_t>(random.nextInt(512)));

        for (std::size_t index = 0; index < blob.getSize(); ++index)
            blob[index] = static_cast<char>(random.nextInt(256));

        if (trial % 2 == 0)
        {
            blob = valid;

            for (int change = 0; change < 32; ++change)
                blob[static_cast<std::size_t>(random.nextInt(static_cast<int>(blob.getSize())))] =
                    static_cast<char>(random.nextInt(256));
        }

        processor.setStateInformation(blob.getData(), static_cast<int>(blob.getSize()));
    }

    const auto patch = processor.currentPatch();

    for (std::size_t index = 0; index < patch.values.size(); ++index)
    {
        CHECK(patch.values[index] >= ASM::parameterTable()[index].minimum);
        CHECK(patch.values[index] <= ASM::parameterTable()[index].maximum);
    }
}

TEST_CASE("Switching presets while playing fades without a jump", "[processor]")
{
    const juce::ScopedJuceInitialiser_GUI initialiser;
    ASM::Processor processor;

    auto first = ASM::Patch::defaults();
    first.set(ASM::findParameter("master.volume"), 6.0f);
    first.set(ASM::findParameter("oscA.level"), 1.0f);
    first.set(ASM::findParameter("oscA.randPhase"), 0.0f);
    auto second = first;
    second.set(ASM::findParameter("oscA.octave"), 1.0f);

    processor.applyPatch(first, "first");
    processor.prepareToPlay(testSampleRate, testBlockSize);

    std::vector<float> output;
    juce::MidiBuffer empty;
    auto midi = noteOnBuffer(57);
    renderBlock(processor, midi, &output);

    for (int block = 0; block < 40; ++block)
        renderBlock(processor, empty, &output);

    processor.applyPatch(second, "second");

    for (int block = 0; block < 10; ++block)
        renderBlock(processor, empty, &output);

    midi = noteOnBuffer(57);
    renderBlock(processor, midi, &output);

    for (int block = 0; block < 10; ++block)
        renderBlock(processor, empty, &output);

    float worst = 0.0f;

    for (std::size_t index = 1; index < output.size(); ++index)
        worst = std::max(worst, std::abs(output[index] - output[index - 1]));

    CHECK(worst < 0.2f);
    CHECK(std::abs(output[output.size() - 200]) + std::abs(output[output.size() - 100]) > 0.01f);
    CHECK(processor.presetId() == "second");
    CHECK(processor.currentPatch().get(ASM::findParameter("oscA.octave")) == 1.0f);
}
