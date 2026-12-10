#include "Core/Engine.h"

#include "Core/Dsp/Division.h"
#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr float clipKnee = 0.9f;

float safetyClip(float value) noexcept
{
    const float magnitude = std::abs(value);

    if (!std::isfinite(value))
        return 0.0f;

    if (magnitude <= clipKnee)
        return value;

    constexpr float headroom = 1.0f - clipKnee;
    return std::copysign(clipKnee + headroom * std::tanh((magnitude - clipKnee) / headroom), value);
}
}

void Engine::prepare(double rate)
{
    bank = &WavetableBank::shared();
    sampleRate = rate;
    patch = Patch::defaults();
    voices.prepare(rate);
    effects.prepare(rate);
    volume.prepare(rate);
    leftBlocker.prepare(rate);
    rightBlocker.prepare(rate);
    reset();
}

void Engine::reset() noexcept
{
    voices.reset();
    effects.reset();
    leftBlocker.reset();
    rightBlocker.reset();
    effectOffsets = {};
    arpeggiator = {};
    playing = false;
    songBeats = 0.0;
    untilControl = 0;
    modWheel = 0.0f;
    pressure = 0.0f;
    bend = 0.0f;
    volumeNeedsReset = true;
}

void Engine::setPatch(const Patch& newPatch) noexcept
{
    patch = newPatch;
    const bool arpWasOn = arpeggiator.isOn();
    ArpNotes notes;
    arpeggiator.set(readArp(patch), notes);
    playArp(notes);

    if (!arpWasOn && arpeggiator.isOn())
        voices.releaseAll();

    const int mode = patch.integer(Index::master + Field::masterMode);

    if (mode != voiceMode)
    {
        voiceMode = mode;
        voices.releaseAll();
    }
}

EngineStatus Engine::status() const noexcept
{
    EngineStatus result;
    result.voices = voices.activeCount();
    result.arpStep = arpeggiator.currentStep();
    const auto* leader = voices.newest();

    for (int which = 0; which < oscillatorCount; ++which)
        result.wavetablePosition[static_cast<std::size_t>(which)] =
            leader != nullptr ? leader->wavetablePosition(which)
                              : patch.get(Index::oscillator(which, Field::oscWtPos));

    if (leader != nullptr)
        for (std::size_t which = 0; which < result.lfo.size(); ++which)
            result.lfo[which] = leader->sources()[static_cast<std::size_t>(ModSource::lfo1) + which];

    return result;
}

ControlContext Engine::context() noexcept
{
    ControlContext result;
    result.patch = &patch;
    result.bank = bank;
    result.bpm = bpm;
    result.songBeats = songBeats;
    result.globals[static_cast<std::size_t>(ModSource::modWheel)] = modWheel;
    result.globals[static_cast<std::size_t>(ModSource::aftertouch)] = pressure;
    result.globals[static_cast<std::size_t>(ModSource::pitchBend)] = bend;

    for (int which = 0; which < macroCount; ++which)
        result.globals[static_cast<std::size_t>(ModSource::macro1) + static_cast<std::size_t>(which)] =
            patch.get(Index::macros + which);

    return result;
}

void Engine::handle(const Event& event) noexcept
{
    switch (event.type)
    {
        case EventType::noteOn:
            if (arpeggiator.isOn())
                arpeggiator.keyDown(event.data, songBeats, !playing);
            else
                voices.noteOn(event.data, event.value, context());

            break;

        case EventType::noteOff:
        {
            ArpNotes notes;

            if (arpeggiator.isOn())
            {
                arpeggiator.keyUp(event.data, notes);
                playArp(notes);
            }
            else
            {
                voices.noteOff(event.data, context());
            }

            break;
        }

        case EventType::controller:
            if (event.data == modWheelController)
                modWheel = event.value;
            else if (event.data == sustainController)
                voices.setSustain(event.value >= 0.5f);

            break;

        case EventType::pitchBend:
            bend = event.value;
            break;

        case EventType::aftertouch:
            pressure = event.value;
            break;

        case EventType::allNotesOff:
            panic();
            break;

        case EventType::allSoundOff:
            panic();
            voices.reset();
            effects.reset();
            leftBlocker.reset();
            rightBlocker.reset();
            break;
    }
}

void Engine::playArp(const ArpNotes& notes) noexcept
{
    for (int index = 0; index < notes.count; ++index)
    {
        const auto& note = notes.notes[static_cast<std::size_t>(index)];

        if (note.on)
            voices.noteOn(note.note, note.velocity, context());
        else
            voices.noteOff(note.note, context());
    }
}

void Engine::panic() noexcept
{
    ArpNotes notes;
    arpeggiator.clear(notes);
    playArp(notes);
    voices.releaseAll();
}

void Engine::follow(const Transport& transport) noexcept
{
    constexpr double jumpBeats = 0.01;
    const bool jumped = transport.playing && playing && std::abs(transport.beats - songBeats) > jumpBeats;
    const bool changed = transport.playing != playing;

    playing = transport.playing;

    if (playing)
        songBeats = transport.beats;

    if (jumped || changed)
    {
        ArpNotes notes;
        arpeggiator.resync(songBeats, notes);
        playArp(notes);
    }
}

void Engine::updateControl() noexcept
{
    const auto current = context();
    voices.updateControl(current);

    const auto* leader = voices.newest();
    effectOffsets = computeModulation(readSlots(patch), leader != nullptr ? leader->sources() : current.globals);
    effects.set(patch, effectOffsets, bpm);

    if (volumeNeedsReset)
        effects.reset();

    const auto gain = static_cast<float>(decibelsToGain(patch.get(Index::master + Field::masterVolume)));

    if (volumeNeedsReset)
        volume.reset(gain);
    else
        volume.setTarget(gain);

    volumeNeedsReset = false;
    untilControl = controlPeriod;
}

void Engine::process(float* left, float* right, int count, const Event* events, int eventCount,
                     const Transport& transport) noexcept
{
    bpm = transport.bpm > 0.0 ? transport.bpm : 120.0;

    follow(transport);
    const double beatsPerSample = bpm / (secondsPerMinute * sampleRate);
    const double tolerance = beatsPerSample * 1.0e-3;
    std::fill(left, left + count, 0.0f);
    std::fill(right, right + count, 0.0f);
    int position = 0;
    int nextEvent = 0;

    while (position < count)
    {
        while (nextEvent < eventCount && events[nextEvent].offset <= position)
            handle(events[nextEvent++]);

        if (untilControl == 0)
            updateControl();

        ArpNotes notes;
        arpeggiator.collect(songBeats, tolerance, notes);
        playArp(notes);

        int segment = std::min(count - position, untilControl);

        if (nextEvent < eventCount)
            segment = std::min(segment, events[nextEvent].offset - position);

        const double arpSamples = (arpeggiator.nextEventBeat() - songBeats) / beatsPerSample;

        if (arpSamples < segment)
            segment = std::max(1, static_cast<int>(std::ceil(arpSamples - 1.0e-3)));

        voices.render(*bank, left + position, right + position, segment);
        effects.process(left + position, right + position, segment);

        for (int index = position; index < position + segment; ++index)
        {
            const float gain = volume.next();
            left[index] = safetyClip(leftBlocker.process(left[index]) * gain);
            right[index] = safetyClip(rightBlocker.process(right[index]) * gain);
        }

        position += segment;
        untilControl -= segment;
        songBeats += beatsPerSample * segment;
    }

    while (nextEvent < eventCount)
        handle(events[nextEvent++]);
}
}
