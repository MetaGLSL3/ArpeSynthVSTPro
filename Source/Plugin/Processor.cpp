#include "Plugin/Processor.h"

#include "BinaryData.h"
#include "Core/Product.h"
#include "Plugin/Parameters.h"
#include "Ui/Editor.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr double tailSeconds = 10.0;
constexpr float pitchWheelCentre = 8192.0f;
constexpr float controllerRange = 127.0f;

juce::String toString(std::string_view text)
{
    return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}

bool translate(const juce::MidiMessage& message, Event& event) noexcept
{
    if (message.isNoteOn())
        event = {0, EventType::noteOn, message.getNoteNumber(), message.getFloatVelocity()};
    else if (message.isNoteOff())
        event = {0, EventType::noteOff, message.getNoteNumber(), 0.0f};
    else if (message.isAllSoundOff())
        event = {0, EventType::allSoundOff, 0, 0.0f};
    else if (message.isAllNotesOff())
        event = {0, EventType::allNotesOff, 0, 0.0f};
    else if (message.isController())
        event = {0, EventType::controller, message.getControllerNumber(),
                 static_cast<float>(message.getControllerValue()) / controllerRange};
    else if (message.isPitchWheel())
        event = {0, EventType::pitchBend, 0,
                 (static_cast<float>(message.getPitchWheelValue()) - pitchWheelCentre) / pitchWheelCentre};
    else if (message.isChannelPressure())
        event = {0, EventType::aftertouch, 0,
                 static_cast<float>(message.getChannelPressureValue()) / controllerRange};
    else if (message.isAftertouch())
        event = {0, EventType::aftertouch, 0, static_cast<float>(message.getAfterTouchValue()) / controllerRange};
    else
        return false;

    return true;
}
}

Processor::Processor(juce::File libraryRoot)
    : juce::AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "parameters", createParameterLayout()),
      library(std::move(libraryRoot), ASMAssets::factory_bank_json_gz, ASMAssets::factory_bank_json_gzSize)
{
    const auto& table = parameterTable();

    for (std::size_t index = 0; index < values.size(); ++index)
        values[index] = parameters.getRawParameterValue(juce::String(table[index].id));
}

Patch Processor::currentPatch() const noexcept
{
    Patch patch;

    for (std::size_t index = 0; index < values.size(); ++index)
        patch.values[index] = values[index]->load(std::memory_order_relaxed);

    return patch;
}

void Processor::applyPatch(const Patch& patch, const juce::String& presetId)
{
    incoming.write(patch);
    sequence.fetch_add(1, std::memory_order_acq_rel);
    const auto& table = parameterTable();

    for (std::size_t index = 0; index < values.size(); ++index)
    {
        auto* parameter = parameters.getParameter(juce::String(table[index].id));
        parameter->setValueNotifyingHost(parameter->convertTo0to1(patch.values[index]));
    }

    currentPresetId = presetId;
    sequence.fetch_add(1, std::memory_order_acq_rel);
}

bool Processor::loadPreset(int position)
{
    if (!library.isReady() || position < 0 || position >= library.index().size())
        return false;

    const auto& preset = library.preset(position);
    applyPatch(preset.toPatch(), juce::String(preset.info.id));
    return true;
}

void Processor::prepareToPlay(double rate, int)
{
    sampleRate = rate;
    fadeLength = std::max(1, static_cast<int>(std::lround(swapFadeSeconds * rate)));
    fade = Fade::none;
    applied = sequence.load();
    playing = currentPatch();
    engine.prepare(rate);
    engine.setPatch(playing);
    bridge.prepare(rate);
}

void Processor::releaseResources()
{
    engine.reset();
}

void Processor::reset()
{
    engine.reset();
}

bool Processor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

int Processor::collectEvents(const juce::MidiBuffer& midi, int sampleCount) noexcept
{
    int count = 0;

    while (count < eventCapacity && interfaceEvents.pop(events[static_cast<std::size_t>(count)]))
        events[static_cast<std::size_t>(count++)].offset = 0;

    for (const auto metadata : midi)
    {
        if (count >= eventCapacity)
            break;

        if (metadata.numBytes > 3)
            continue;

        Event event;

        if (translate(metadata.getMessage(), event))
        {
            event.offset = juce::jlimit(0, std::max(0, sampleCount - 1), metadata.samplePosition);
            events[static_cast<std::size_t>(count++)] = event;
        }
    }

    return count;
}

Transport Processor::readTransport() const noexcept
{
    Transport transport;
    transport.bpm = playing.get(Index::arp + Field::arpTempo);

    if (wrapperType == wrapperType_Standalone)
        return transport;

    if (auto* head = getPlayHead())
    {
        if (const auto position = head->getPosition())
        {
            if (const auto bpm = position->getBpm())
                transport.bpm = *bpm;

            if (const auto beats = position->getPpqPosition())
            {
                transport.beats = *beats;
                transport.playing = position->getIsPlaying();
            }
        }
    }

    return transport;
}

void Processor::refreshPatch() noexcept
{
    const auto before = sequence.load(std::memory_order_acquire);

    if (before > applied)
    {
        if (fade != Fade::out)
        {
            fadePosition = fade == Fade::in ? fadeLength - fadePosition : 0;
            fade = Fade::out;
        }

        return;
    }

    if (before != applied || fade == Fade::out)
        return;

    const auto patch = currentPatch();

    if (sequence.load(std::memory_order_acquire) != before)
        return;

    playing = patch;
    engine.setPatch(playing);
}

void Processor::swapPatch() noexcept
{
    const auto latest = sequence.load(std::memory_order_acquire);
    incoming.read(playing);
    applied = latest + (latest & 1u);
    engine.reset();
    engine.setPatch(playing);
}

void Processor::render(float* left, float* right, int count, int eventCount, Transport transport) noexcept
{
    int position = 0;
    int nextEvent = 0;
    const double beatsPerSample = transport.bpm / (60.0 * sampleRate);

    while (position < count)
    {
        int length = count - position;

        if (fade != Fade::none)
            length = std::min(length, fadeLength - fadePosition);

        int local = 0;

        while (nextEvent < eventCount && events[static_cast<std::size_t>(nextEvent)].offset < position + length)
        {
            auto event = events[static_cast<std::size_t>(nextEvent++)];
            event.offset -= position;
            shifted[static_cast<std::size_t>(local++)] = event;
        }

        auto span = transport;
        span.beats += beatsPerSample * position;
        engine.process(left + position, right + position, length, shifted.data(), local, span);

        if (fade != Fade::none)
        {
            for (int index = 0; index < length; ++index)
            {
                const float ramp = static_cast<float>(fadePosition + index + 1) / static_cast<float>(fadeLength);
                const float gain = fade == Fade::out ? 1.0f - ramp : ramp;
                left[position + index] *= gain;
                right[position + index] *= gain;
            }

            fadePosition += length;

            if (fadePosition >= fadeLength)
            {
                fadePosition = 0;

                if (fade == Fade::out)
                {
                    swapPatch();
                    fade = Fade::in;
                }
                else
                {
                    fade = Fade::none;
                }
            }
        }

        position += length;
    }
}

void Processor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    const juce::ScopedNoDenormals noDenormals;

    if (audio.getNumChannels() < 2)
    {
        audio.clear();
        return;
    }

    const int count = audio.getNumSamples();
    bypassed = false;
    refreshPatch();
    const int eventCount = collectEvents(midi, count);
    render(audio.getWritePointer(0), audio.getWritePointer(1), count, eventCount, readTransport());
    bridge.push(audio.getReadPointer(0), audio.getReadPointer(1), count, engine.status());
    midi.clear();
}

void Processor::processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    if (!bypassed)
    {
        engine.reset();
        engine.setPatch(playing);
        bypassed = true;
    }

    for (Event ignored; interfaceEvents.pop(ignored);)
    {
    }

    audio.clear();
}

juce::AudioProcessorEditor* Processor::createEditor()
{
    return new Editor(*this);
}

bool Processor::hasEditor() const
{
    return true;
}

const juce::String Processor::getName() const
{
    return toString(productName());
}

bool Processor::acceptsMidi() const
{
    return true;
}

bool Processor::producesMidi() const
{
    return false;
}

double Processor::getTailLengthSeconds() const
{
    return tailSeconds;
}

int Processor::getNumPrograms()
{
    return 1;
}

int Processor::getCurrentProgram()
{
    return 0;
}

void Processor::setCurrentProgram(int)
{
}

const juce::String Processor::getProgramName(int)
{
    return "Default";
}

void Processor::changeProgramName(int, const juce::String&)
{
}

void Processor::getStateInformation(juce::MemoryBlock& destination)
{
    writeState({currentPatch(), currentPresetId, editorScale}, destination);
}

void Processor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto loaded = readState(data, sizeInBytes))
    {
        editorScale = loaded->editorScale;
        applyPatch(loaded->patch, loaded->presetId);
    }
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ASM::Processor();
}
