#include "Core/Arp/Arpeggiator.h"

#include "Core/Dsp/Division.h"
#include "Core/Dsp/Random.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr int highestNote = 127;
constexpr int octaveSemitones = 12;
constexpr double stepTolerance = 1.0e-7;
constexpr float velocityScale = 127.0f;
}

ArpSettings readArp(const Patch& patch) noexcept
{
    const auto index = [](int field) { return Index::arp + field; };

    ArpSettings settings;
    settings.on = patch.enabled(index(Field::arpOn));
    settings.mode = static_cast<ArpMode>(patch.integer(index(Field::arpMode)));
    settings.stepBeats = divisionBeats(patch.integer(index(Field::arpDivision)));
    settings.gate = patch.get(index(Field::arpGate));
    settings.octaves = patch.integer(index(Field::arpOctaves));
    settings.swing = patch.get(index(Field::arpSwing));
    settings.latch = patch.enabled(index(Field::arpLatch));
    settings.length = std::clamp(patch.integer(index(Field::arpLength)), 1, arpStepCount);

    for (int which = 0; which < arpStepCount; ++which)
    {
        auto& step = settings.steps[static_cast<std::size_t>(which)];
        step.on = patch.enabled(Index::step(which, Field::stepOn));
        step.velocity = patch.get(Index::step(which, Field::stepVelocity)) / velocityScale;
        step.tie = patch.enabled(Index::step(which, Field::stepTie));
    }

    return settings;
}

double Arpeggiator::stepStart(std::int64_t step) const noexcept
{
    const double swung = step % 2 != 0 ? (2.0 * settings.swing - 1.0) * settings.stepBeats : 0.0;
    return origin + static_cast<double>(step) * settings.stepBeats + swung;
}

std::int64_t Arpeggiator::stepAtOrAfter(double beats) const noexcept
{
    auto step = static_cast<std::int64_t>(std::floor((beats - origin) / settings.stepBeats)) - 1;
    step = std::max<std::int64_t>(step, 0);

    while (stepStart(step) < beats - stepTolerance)
        ++step;

    return step;
}

const ArpStep& Arpeggiator::pattern(std::int64_t step) const noexcept
{
    return settings.steps[static_cast<std::size_t>(step % settings.length)];
}

void Arpeggiator::releaseSounding(ArpNotes& output) noexcept
{
    for (int index = 0; index < soundingCount; ++index)
        output.add({false, sounding[static_cast<std::size_t>(index)], 0.0f});

    soundingCount = 0;
    offBeat = never;
}

void Arpeggiator::set(const ArpSettings& next, ArpNotes& output) noexcept
{
    const bool restart = next.on != settings.on || next.mode != settings.mode;
    const bool retime = next.stepBeats != settings.stepBeats || next.swing != settings.swing;
    const bool unlatched = settings.latch && !next.latch;
    const double position = stepStart(nextStep);

    if (restart || retime)
        releaseSounding(output);

    settings = next;

    if (restart)
        played = 0;

    if (restart && !settings.on)
        keyCount = 0;

    if (unlatched)
        for (int index = keyCount - 1; index >= 0; --index)
            if (!keys[static_cast<std::size_t>(index)].down)
                removeKey(index);

    if (retime)
        nextStep = stepAtOrAfter(position);

    if (keyCount == 0)
        releaseSounding(output);
}

int Arpeggiator::keysDown() const noexcept
{
    return static_cast<int>(
        std::count_if(keys.begin(), keys.begin() + keyCount, [](const Key& key) { return key.down; }));
}

void Arpeggiator::removeKey(int index) noexcept
{
    std::copy(keys.begin() + index + 1, keys.begin() + keyCount, keys.begin() + index);
    --keyCount;
}

void Arpeggiator::keyDown(int note, double beats, bool freeRunning) noexcept
{
    if (settings.latch && keysDown() == 0)
        keyCount = 0;

    const bool starting = keyCount == 0;

    for (int index = 0; index < keyCount; ++index)
        if (keys[static_cast<std::size_t>(index)].note == note)
        {
            keys[static_cast<std::size_t>(index)].down = true;
            return;
        }

    if (keyCount < arpHeldLimit)
        keys[static_cast<std::size_t>(keyCount++)] = {note, true};

    if (starting && soundingCount == 0)
    {
        origin = freeRunning ? beats : 0.0;
        nextStep = stepAtOrAfter(beats);
        played = 0;
    }
}

void Arpeggiator::keyUp(int note, ArpNotes& output) noexcept
{
    for (int index = 0; index < keyCount; ++index)
    {
        auto& key = keys[static_cast<std::size_t>(index)];

        if (key.note != note)
            continue;

        key.down = false;

        if (!settings.latch)
            removeKey(index);

        break;
    }

    if (keyCount == 0)
        releaseSounding(output);
}

void Arpeggiator::resync(double beats, ArpNotes& output) noexcept
{
    releaseSounding(output);
    origin = 0.0;
    nextStep = stepAtOrAfter(beats);
}

void Arpeggiator::clear(ArpNotes& output) noexcept
{
    releaseSounding(output);
    keyCount = 0;
    played = 0;
}

double Arpeggiator::nextEventBeat() const noexcept
{
    if (!settings.on)
        return never;

    const double step = keyCount > 0 ? stepStart(nextStep) : never;
    return std::min(step, offBeat);
}

void Arpeggiator::sound(int note, float velocity, ArpNotes& output) noexcept
{
    if (note > highestNote || soundingCount >= arpChordLimit)
        return;

    sounding[static_cast<std::size_t>(soundingCount++)] = note;
    output.add({true, note, velocity});
}

void Arpeggiator::playStep(ArpNotes& output) noexcept
{
    const std::int64_t step = nextStep++;
    const ArpStep& current = pattern(step);
    shownStep = static_cast<int>(step % settings.length);
    const double start = stepStart(step);
    const double length = stepStart(step + 1) - start;
    const double gateEnd = pattern(step + 1).tie ? never : start + settings.gate * length;

    if (current.tie && soundingCount > 0)
    {
        offBeat = gateEnd;
        return;
    }

    releaseSounding(output);

    if (!current.on || keyCount == 0)
        return;

    std::array<int, arpHeldLimit> notes{};

    for (int index = 0; index < keyCount; ++index)
        notes[static_cast<std::size_t>(index)] = keys[static_cast<std::size_t>(index)].note;

    if (settings.mode != ArpMode::asPlayed)
        std::sort(notes.begin(), notes.begin() + keyCount);

    const std::int64_t held = keyCount;
    const std::int64_t span = held * settings.octaves;
    const std::int64_t sequence = played++;
    std::int64_t position = sequence % span;

    switch (settings.mode)
    {
        case ArpMode::down:
            position = span - 1 - position;
            break;

        case ArpMode::upDown:
            if (span > 1)
            {
                const std::int64_t period = 2 * span - 2;
                const std::int64_t folded = sequence % period;
                position = folded < span ? folded : period - folded;
            }

            break;

        case ArpMode::random:
        {
            Random random(static_cast<std::uint64_t>(step) + 1);
            position = static_cast<std::int64_t>(random.next() % static_cast<std::uint64_t>(span));
            break;
        }

        case ArpMode::chord:
        {
            const int shift = static_cast<int>(sequence % settings.octaves) * octaveSemitones;

            for (int index = 0; index < keyCount; ++index)
                sound(notes[static_cast<std::size_t>(index)] + shift, current.velocity, output);

            offBeat = gateEnd;
            return;
        }

        case ArpMode::up:
        case ArpMode::asPlayed:
            break;
    }

    const int note = notes[static_cast<std::size_t>(position % held)]
                     + static_cast<int>(position / held) * octaveSemitones;
    sound(note, current.velocity, output);
    offBeat = gateEnd;
}

void Arpeggiator::collect(double beats, double tolerance, ArpNotes& output) noexcept
{
    if (!settings.on)
        return;

    if (offBeat <= beats + tolerance)
        releaseSounding(output);

    if (keyCount > 0 && stepStart(nextStep) <= beats + tolerance)
        playStep(output);
}
}
