#pragma once

#include "Core/Arp/Arpeggiator.h"
#include "Core/Dsp/DcBlocker.h"
#include "Core/Dsp/Smoother.h"
#include "Core/Fx/FxChain.h"
#include "Core/Library/Patch.h"
#include "Core/Voice/VoiceManager.h"

namespace ASM
{
enum class EventType
{
    noteOn,
    noteOff,
    controller,
    pitchBend,
    aftertouch,
    allNotesOff,
    allSoundOff
};

struct Event
{
    int offset = 0;
    EventType type = EventType::noteOn;
    int data = 0;
    float value = 0.0f;
};

struct Transport
{
    bool playing = false;
    double bpm = 120.0;
    double beats = 0.0;
};

struct EngineStatus
{
    std::array<float, oscillatorCount> wavetablePosition{};
    std::array<float, lfoCount> lfo{};
    int voices = 0;
    int arpStep = -1;
};

inline constexpr int modWheelController = 1;
inline constexpr int sustainController = 64;

class Engine
{
public:
    void prepare(double sampleRate);
    void reset() noexcept;
    void setPatch(const Patch& newPatch) noexcept;
    void process(float* left, float* right, int count, const Event* events, int eventCount,
                 const Transport& transport) noexcept;

    int activeVoices() const noexcept { return voices.activeCount(); }
    EngineStatus status() const noexcept;

private:
    ControlContext context() noexcept;
    void handle(const Event& event) noexcept;
    void playArp(const ArpNotes& notes) noexcept;
    void follow(const Transport& transport) noexcept;
    void panic() noexcept;
    void updateControl() noexcept;

    const WavetableBank* bank = nullptr;
    Patch patch;
    VoiceManager voices;
    FxChain effects;
    Arpeggiator arpeggiator;
    ModOffsets effectOffsets{};
    Smoother volume;
    DcBlocker leftBlocker;
    DcBlocker rightBlocker;
    double sampleRate = 48000.0;
    double bpm = 120.0;
    double songBeats = 0.0;
    int untilControl = 0;
    bool playing = false;
    int voiceMode = 0;
    float modWheel = 0.0f;
    float pressure = 0.0f;
    float bend = 0.0f;
    bool volumeNeedsReset = true;
};
}
