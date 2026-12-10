#pragma once

#include "Core/Library/Patch.h"

#include <array>
#include <cstdint>
#include <limits>

namespace ASM
{
enum class ArpMode
{
    up,
    down,
    upDown,
    asPlayed,
    random,
    chord
};

struct ArpStep
{
    bool on = true;
    float velocity = 100.0f / 127.0f;
    bool tie = false;
};

struct ArpSettings
{
    bool on = false;
    ArpMode mode = ArpMode::up;
    double stepBeats = 0.25;
    double gate = 0.5;
    int octaves = 1;
    double swing = 0.5;
    bool latch = false;
    int length = arpStepCount;
    std::array<ArpStep, arpStepCount> steps{};
};

ArpSettings readArp(const Patch& patch) noexcept;

struct ArpNote
{
    bool on = false;
    int note = 0;
    float velocity = 0.0f;
};

inline constexpr int arpChordLimit = 16;
inline constexpr int arpHeldLimit = 32;

struct ArpNotes
{
    std::array<ArpNote, arpChordLimit * 3> notes{};
    int count = 0;

    void add(const ArpNote& note) noexcept
    {
        if (count < static_cast<int>(notes.size()))
            notes[static_cast<std::size_t>(count++)] = note;
    }
};

class Arpeggiator
{
public:
    static constexpr double never = std::numeric_limits<double>::infinity();

    void set(const ArpSettings& settings, ArpNotes& output) noexcept;
    void keyDown(int note, double beats, bool freeRunning) noexcept;
    void keyUp(int note, ArpNotes& output) noexcept;
    void resync(double beats, ArpNotes& output) noexcept;
    void clear(ArpNotes& output) noexcept;
    void collect(double beats, double tolerance, ArpNotes& output) noexcept;
    double nextEventBeat() const noexcept;

    bool isOn() const noexcept { return settings.on; }
    int currentStep() const noexcept { return settings.on && keyCount > 0 ? shownStep : -1; }

private:
    struct Key
    {
        int note = 0;
        bool down = false;
    };

    double stepStart(std::int64_t step) const noexcept;
    std::int64_t stepAtOrAfter(double beats) const noexcept;
    const ArpStep& pattern(std::int64_t step) const noexcept;
    void releaseSounding(ArpNotes& output) noexcept;
    void playStep(ArpNotes& output) noexcept;
    void sound(int note, float velocity, ArpNotes& output) noexcept;
    void removeKey(int index) noexcept;
    int keysDown() const noexcept;

    ArpSettings settings{};
    std::array<Key, arpHeldLimit> keys{};
    int keyCount = 0;
    int shownStep = -1;
    std::array<int, arpChordLimit> sounding{};
    int soundingCount = 0;
    std::int64_t nextStep = 0;
    std::int64_t played = 0;
    double origin = 0.0;
    double offBeat = never;
};
}
