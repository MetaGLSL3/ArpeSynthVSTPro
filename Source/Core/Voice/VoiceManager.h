#pragma once

#include "Core/Voice/Voice.h"

#include <array>
#include <cstdint>
#include <vector>

namespace ASM
{
enum class VoiceMode
{
    poly,
    mono,
    legato
};

inline constexpr int maximumPolyphony = 32;
inline constexpr int spareVoices = 8;
inline constexpr int voicePoolSize = maximumPolyphony + spareVoices;
inline constexpr int noteRange = 128;

class VoiceManager
{
public:
    void prepare(double sampleRate);
    void reset() noexcept;
    void noteOn(int note, float velocity, const ControlContext& context) noexcept;
    void noteOff(int note, const ControlContext& context) noexcept;
    void setSustain(bool down) noexcept;
    void releaseAll() noexcept;
    void updateControl(const ControlContext& context) noexcept;
    void render(const WavetableBank& bank, float* left, float* right, int count) noexcept;

    int activeCount() const noexcept;
    int heldCount() const noexcept;
    const Voice* newest() const noexcept;

private:
    void startVoice(int note, float velocity, const ControlContext& context) noexcept;
    void makeRoom(int polyphony) noexcept;
    Voice& freeVoice() noexcept;
    Voice* soloVoice() noexcept;
    void removeHeld(int note) noexcept;
    void letGo(Voice& voice) noexcept;

    std::vector<Voice> voices;
    std::array<int, noteRange> held{};
    int heldNotes = 0;
    bool sustain = false;
    std::uint64_t startedNotes = 0;
    float lastPitch = -1.0f;
};
}
