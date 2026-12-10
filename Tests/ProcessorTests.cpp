#include "Core/Product.h"
#include "Plugin/Processor.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
constexpr double testSampleRate = 48000.0;
constexpr int testBlockSize = 128;
constexpr int stereoChannels = 2;
}

TEST_CASE("Processor renders silence on a stereo output", "[processor]")
{
    ASM::Processor processor;
    processor.prepareToPlay(testSampleRate, testBlockSize);

    juce::AudioBuffer<float> audio(stereoChannels, testBlockSize);
    audio.setSample(0, 0, 1.0f);
    juce::MidiBuffer midi;
    processor.processBlock(audio, midi);

    CHECK(processor.getTotalNumOutputChannels() == stereoChannels);
    CHECK(audio.getMagnitude(0, testBlockSize) == 0.0f);
}

TEST_CASE("Product metadata names the owner", "[metadata]")
{
    CHECK(ASM::productName() == "ArpeSynthVST Pro");
    CHECK(ASM::copyrightNotice() == "Copyright (c) 2026 Patrick JAILLET - MetaGLSL");
}
