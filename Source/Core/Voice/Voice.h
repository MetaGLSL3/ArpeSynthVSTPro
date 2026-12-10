#pragma once

#include "Core/Library/Patch.h"
#include "Core/Voice/Envelope.h"
#include "Core/Voice/Filter.h"
#include "Core/Voice/Lfo.h"
#include "Core/Voice/ModMatrix.h"
#include "Core/Voice/Noise.h"
#include "Core/Voice/SubOscillator.h"
#include "Core/Wave/Oscillator.h"
#include "Core/Wave/WavetableBank.h"

#include <array>
#include <cstdint>

namespace ASM
{
inline constexpr int controlPeriod = maximumRenderBlock;
inline constexpr double stealFadeSeconds = 0.003;

struct ControlContext
{
    const Patch* patch = nullptr;
    const WavetableBank* bank = nullptr;
    ModSources globals{};
    double bpm = 120.0;
    double songBeats = 0.0;
};

ModSlots readSlots(const Patch& patch) noexcept;
LfoSettings readLfo(const Patch& patch, int which) noexcept;

class Voice
{
public:
    void prepare(double sampleRate);
    void reset() noexcept;
    void start(int note, float velocity, float glideFrom, std::uint64_t seed, const ControlContext& context) noexcept;
    void retarget(int note, bool retrigger, const ControlContext& context) noexcept;
    void release() noexcept;
    void fadeOut() noexcept;
    void updateControl(const ControlContext& context) noexcept;
    void render(const WavetableBank& bank, float* left, float* right, int count) noexcept;

    bool isActive() const noexcept { return active; }
    bool isReleasing() const noexcept { return active && released; }
    bool isFading() const noexcept { return active && fading; }
    bool isSustained() const noexcept { return sustained; }
    void setSustained(bool value) noexcept { sustained = value; }
    int note() const noexcept { return currentNote; }
    std::uint64_t age() const noexcept { return order; }
    float loudness() const noexcept { return envelopes[0].value(); }
    const ModSources& sources() const noexcept { return lastSources; }

    float wavetablePosition(int which) const noexcept
    {
        const auto& settings = oscillatorSettings[static_cast<std::size_t>(which)];
        return settings.wtPos + settings.wtPosStep * static_cast<float>(sinceControl);
    }

private:
    void updatePitch(float glideSeconds, int elapsed) noexcept;
    ModSources gatherSources(const ControlContext& context) const noexcept;

    std::array<Oscillator, oscillatorCount> oscillators{};
    SubOscillator sub;
    Noise noise;
    FilterPair filters;
    std::array<Envelope, envelopeCount> envelopes{};
    std::array<Lfo, lfoCount> lfos{};
    std::array<float, lfoCount> lfoRates{};

    std::array<OscillatorSettings, oscillatorCount> oscillatorSettings{};
    std::array<int, oscillatorCount> tables{};
    std::array<bool, oscillatorCount> oscillatorOn{};
    SubSettings subSettings{};
    NoiseSettings noiseSettings{};
    bool subOn = false;
    bool noiseOn = false;

    ModSources lastSources{};
    ModOffsets offsets{};
    double sampleRate = 48000.0;
    float pitch = 60.0f;
    float pitchStart = 60.0f;
    int glidePosition = 0;
    float velocity = 1.0f;
    float randomValue = 0.0f;
    float gain = 0.0f;
    float gainStep = 0.0f;
    int gainRemaining = 0;
    float panLeft = 1.0f;
    float panRight = 1.0f;
    int sinceControl = 0;
    int currentNote = 60;
    std::uint64_t order = 0;
    bool active = false;
    bool released = false;
    bool fading = false;
    bool sustained = false;
    bool fresh = false;
};
}
