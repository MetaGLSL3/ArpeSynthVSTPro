#pragma once

#include "Core/Dsp/SpscQueue.h"
#include "Core/Dsp/TripleBuffer.h"
#include "Core/Engine.h"
#include "Plugin/PresetLoader.h"
#include "Plugin/SnapshotBridge.h"
#include "Plugin/State.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace ASM
{
class Processor final : public juce::AudioProcessor
{
public:
    static constexpr int eventCapacity = 2048;
    static constexpr double swapFadeSeconds = 0.005;
    static constexpr int interfaceCapacity = 256;

    explicit Processor(juce::File libraryRoot = UserLibrary::defaultRoot());

    void prepareToPlay(double sampleRate, int maximumBlockSize) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override;
    void processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void applyPatch(const Patch& patch, const juce::String& presetId);
    Patch currentPatch() const noexcept;
    juce::AudioProcessorValueTreeState& state() noexcept { return parameters; }
    const juce::String& presetId() const noexcept { return currentPresetId; }
    PresetLoader& presets() noexcept { return library; }
    void setPresetId(const juce::String& id) { currentPresetId = id; }
    bool loadPreset(int position);
    bool postEvent(const Event& event) noexcept { return interfaceEvents.push(event); }
    bool readSnapshot(UiSnapshot& destination) noexcept { return bridge.read(destination); }
    double scale() const noexcept { return editorScale; }
    void setScale(double value) noexcept { editorScale = value; }

    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;

private:
    enum class Fade
    {
        none,
        out,
        in
    };

    int collectEvents(const juce::MidiBuffer& midi, int sampleCount) noexcept;
    Transport readTransport() const noexcept;
    void refreshPatch() noexcept;
    void render(float* left, float* right, int count, int eventCount, Transport transport) noexcept;
    void swapPatch() noexcept;

    juce::AudioProcessorValueTreeState parameters;
    std::array<std::atomic<float>*, Index::count> values{};
    Engine engine;
    Patch playing = Patch::defaults();
    TripleBuffer<Patch> incoming;
    std::atomic<std::uint32_t> sequence{0};
    std::uint32_t applied = 0;
    std::array<Event, eventCapacity> events{};
    std::array<Event, eventCapacity> shifted{};
    Fade fade = Fade::none;
    int fadeLength = 240;
    int fadePosition = 0;
    bool bypassed = false;
    double sampleRate = 48000.0;
    juce::String currentPresetId;
    double editorScale = 1.0;
    PresetLoader library;
    SpscQueue<Event, interfaceCapacity> interfaceEvents;
    SnapshotBridge bridge;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};
}
