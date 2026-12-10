#include "Core/Voice/VoiceManager.h"

#include <algorithm>

namespace ASM
{
namespace
{
VoiceMode readMode(const Patch& patch) noexcept
{
    return static_cast<VoiceMode>(patch.integer(Index::master + Field::masterMode));
}
}

void VoiceManager::prepare(double sampleRate)
{
    voices.assign(voicePoolSize, Voice{});

    for (auto& voice : voices)
        voice.prepare(sampleRate);

    reset();
}

void VoiceManager::reset() noexcept
{
    for (auto& voice : voices)
        voice.reset();

    heldNotes = 0;
    sustain = false;
    startedNotes = 0;
    lastPitch = -1.0f;
}

void VoiceManager::removeHeld(int note) noexcept
{
    const auto end = held.begin() + heldNotes;
    const auto kept = std::remove(held.begin(), end, note);
    heldNotes = static_cast<int>(kept - held.begin());
}

Voice* VoiceManager::soloVoice() noexcept
{
    const auto found = std::find_if(voices.begin(), voices.end(),
                                    [](const Voice& voice) { return voice.isActive() && !voice.isReleasing(); });
    return found == voices.end() ? nullptr : &*found;
}

void VoiceManager::makeRoom(int polyphony) noexcept
{
    for (;;)
    {
        int sounding = 0;
        Voice* quietest = nullptr;
        Voice* oldest = nullptr;

        for (auto& voice : voices)
        {
            if (!voice.isActive() || voice.isFading())
                continue;

            ++sounding;

            if (voice.isReleasing() && (quietest == nullptr || voice.loudness() < quietest->loudness()))
                quietest = &voice;

            if (oldest == nullptr || voice.age() < oldest->age())
                oldest = &voice;
        }

        if (sounding < polyphony || oldest == nullptr)
            return;

        (quietest != nullptr ? quietest : oldest)->fadeOut();
    }
}

Voice& VoiceManager::freeVoice() noexcept
{
    Voice* candidate = &voices.front();

    for (auto& voice : voices)
    {
        if (!voice.isActive())
            return voice;

        if (voice.isFading() && (!candidate->isFading() || voice.loudness() < candidate->loudness()))
            candidate = &voice;
    }

    return *candidate;
}

void VoiceManager::startVoice(int note, float velocity, const ControlContext& context) noexcept
{
    const bool glides = context.patch->get(Index::master + Field::masterGlide) > 0.0f && lastPitch >= 0.0f;
    const float from = glides ? lastPitch : static_cast<float>(note);
    freeVoice().start(note, velocity, from, ++startedNotes, context);
}

void VoiceManager::noteOn(int note, float velocity, const ControlContext& context) noexcept
{
    const auto mode = readMode(*context.patch);
    removeHeld(note);

    if (heldNotes < noteRange)
        held[static_cast<std::size_t>(heldNotes++)] = note;

    if (mode == VoiceMode::poly)
    {
        for (auto& voice : voices)
            if (voice.isActive() && voice.note() == note && !voice.isReleasing())
                voice.release();

        makeRoom(context.patch->integer(Index::master + Field::masterPolyphony));
        startVoice(note, velocity, context);
    }
    else if (auto* voice = soloVoice())
    {
        voice->retarget(note, mode == VoiceMode::mono, context);
    }
    else
    {
        makeRoom(1);
        startVoice(note, velocity, context);
    }

    lastPitch = static_cast<float>(note);
}

void VoiceManager::letGo(Voice& voice) noexcept
{
    if (sustain)
        voice.setSustained(true);
    else
        voice.release();
}

void VoiceManager::noteOff(int note, const ControlContext& context) noexcept
{
    const auto mode = readMode(*context.patch);
    removeHeld(note);

    if (mode != VoiceMode::poly && heldNotes > 0)
    {
        if (auto* voice = soloVoice(); voice != nullptr && voice->note() == note)
        {
            const int previous = held[static_cast<std::size_t>(heldNotes - 1)];
            voice->retarget(previous, mode == VoiceMode::mono, context);
            lastPitch = static_cast<float>(previous);
        }

        return;
    }

    for (auto& voice : voices)
        if (voice.isActive() && !voice.isReleasing() && voice.note() == note)
            letGo(voice);
}

void VoiceManager::setSustain(bool down) noexcept
{
    sustain = down;

    if (down)
        return;

    for (auto& voice : voices)
        if (voice.isSustained())
            voice.release();
}

void VoiceManager::releaseAll() noexcept
{
    heldNotes = 0;
    sustain = false;

    for (auto& voice : voices)
        voice.release();
}

void VoiceManager::updateControl(const ControlContext& context) noexcept
{
    for (auto& voice : voices)
        voice.updateControl(context);
}

void VoiceManager::render(const WavetableBank& bank, float* left, float* right, int count) noexcept
{
    for (auto& voice : voices)
        voice.render(bank, left, right, count);
}

int VoiceManager::activeCount() const noexcept
{
    return static_cast<int>(
        std::count_if(voices.begin(), voices.end(), [](const Voice& voice) { return voice.isActive(); }));
}

int VoiceManager::heldCount() const noexcept
{
    return heldNotes;
}

const Voice* VoiceManager::newest() const noexcept
{
    const Voice* result = nullptr;

    for (const auto& voice : voices)
        if (voice.isActive() && (result == nullptr || voice.age() > result->age()))
            result = &voice;

    return result;
}
}
