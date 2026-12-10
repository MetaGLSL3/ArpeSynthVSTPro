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
    reset();
}

void Engine::reset() noexcept
{
    voices.reset();
    effects.reset();
    effectOffsets = {};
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
    const int mode = patch.integer(Index::master + Field::masterMode);

    if (mode != voiceMode)
    {
        voiceMode = mode;
        voices.releaseAll();
    }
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
            voices.noteOn(event.data, event.value, context());
            break;

        case EventType::noteOff:
            voices.noteOff(event.data, context());
            break;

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
            voices.releaseAll();
            break;

        case EventType::allSoundOff:
            voices.reset();
            break;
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

    if (transport.playing)
        songBeats = transport.beats;

    const double beatsPerSample = bpm / (secondsPerMinute * sampleRate);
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

        int segment = std::min(count - position, untilControl);

        if (nextEvent < eventCount)
            segment = std::min(segment, events[nextEvent].offset - position);

        voices.render(*bank, left + position, right + position, segment);
        effects.process(left + position, right + position, segment);

        for (int index = position; index < position + segment; ++index)
        {
            const float gain = volume.next();
            left[index] = safetyClip(left[index] * gain);
            right[index] = safetyClip(right[index] * gain);
        }

        position += segment;
        untilControl -= segment;
        songBeats += beatsPerSample * segment;
    }

    while (nextEvent < eventCount)
        handle(events[nextEvent++]);
}
}
