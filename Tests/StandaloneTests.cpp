#include "Plugin/Processor.h"
#include "Ui/Editor.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_plugin_client/detail/juce_CreatePluginFilter.h>

#pragma warning(push, 0)
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#pragma warning(pop)

#include <catch2/catch_test_macros.hpp>

#include <windows.h>
#include <psapi.h>

namespace
{
#ifdef __SANITIZE_ADDRESS__
constexpr bool memoryGrowthIsMeaningful = false;
#else
constexpr bool memoryGrowthIsMeaningful = true;
#endif

std::size_t privateBytes()
{
    PROCESS_MEMORY_COUNTERS_EX counters{};
    GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
                         sizeof(counters));
    return counters.PrivateUsage;
}

void startAndStop(const juce::File& settings)
{
    juce::PropertiesFile::Options options;
    auto properties = std::make_unique<juce::PropertiesFile>(settings, options);
    juce::StandalonePluginHolder holder(properties.release(), true);
    holder.stopPlaying();
}
}

TEST_CASE("Standalone wrapper starts and stops twenty times", "[standalone]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto settings = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("asm-standalone-" + juce::Uuid().toString() + ".settings");

    for (int turn = 0; turn < 3; ++turn)
        startAndStop(settings);

    const auto before = privateBytes();

    for (int turn = 0; turn < 20; ++turn)
        startAndStop(settings);


    if (memoryGrowthIsMeaningful)
        CHECK(privateBytes() < before + 64u * 1024u * 1024u);

    CHECK(settings.existsAsFile());
    settings.deleteFile();
}

TEST_CASE("Panic and device changes release every note", "[standalone]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("asm-panic-" + juce::Uuid().toString());
    ASM::Processor processor(root);
    processor.prepareToPlay(48000.0, 512);
    ASM::Editor editor(processor);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    ASM::UiSnapshot snapshot;
    const auto voices = [&]
    {
        processor.processBlock(audio, midi);
        processor.readSnapshot(snapshot);
        return snapshot.status.voices;
    };

    processor.postEvent({0, ASM::EventType::noteOn, 48, 0.8f});
    CHECK(voices() == 1);
    editor.panic();
    CHECK(voices() == 0);

    processor.postEvent({0, ASM::EventType::noteOn, 48, 0.8f});
    CHECK(voices() == 1);
    processor.releaseResources();
    processor.prepareToPlay(44100.0, 256);
    CHECK(voices() == 0);

    REQUIRE(processor.presets().waitUntilReady(30000));
    root.deleteRecursively();
}
