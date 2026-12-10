#include "Core/Voice/Voice.h"

#include "Core/Dsp/Division.h"
#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr float middleNote = 60.0f;
constexpr float keyTrackRange = 60.0f;
constexpr float pitchModulationRange = 48.0f;
constexpr float voiceHeadroom = 0.35f;
constexpr float velocityFloor = 0.3f;
constexpr float centreGain = 0.7071067811865476f;
constexpr float highestAmpScale = 2.0f;

float modulation(const ModOffsets& offsets, ModDestination destination) noexcept
{
    return offsets[static_cast<std::size_t>(destination)];
}

ModDestination shifted(ModDestination first, int which, ModDestination second) noexcept
{
    return which == 0 ? first : second;
}

std::size_t source(ModSource value) noexcept
{
    return static_cast<std::size_t>(value);
}

EnvelopeSettings readEnvelope(const Patch& patch, int which) noexcept
{
    const auto at = [&](int field) { return patch.get(Index::envelope(which, field)); };
    return {at(Field::envAttack), at(Field::envDecay), at(Field::envSustain), at(Field::envRelease),
            at(Field::envCurve)};
}

FilterSettings readFilter(const Patch& patch, int which, const ModOffsets& offsets, float note) noexcept
{
    using enum ModDestination;
    const auto at = [&](int field) { return patch.get(Index::filter(which, field)); };
    const bool first = which == 0;

    FilterSettings settings;
    settings.on = patch.enabled(Index::filter(which, Field::filterOn));
    settings.type = static_cast<FilterType>(patch.integer(Index::filter(which, Field::filterType)));
    settings.cutoff = modulateExponential(at(Field::filterCutoff),
                                          modulation(offsets, first ? filter1Cutoff : filter2Cutoff), lowestCutoff,
                                          highestCutoff);
    settings.resonance = modulateLinear(at(Field::filterResonance),
                                        modulation(offsets, first ? filter1Resonance : filter2Resonance), 0.0f, 1.0f);
    settings.drive =
        modulateLinear(at(Field::filterDrive), modulation(offsets, first ? filter1Drive : filter2Drive), 0.0f, 1.0f);
    settings.keyTracking = at(Field::filterKeyTrack);
    settings.mix = modulateLinear(at(Field::filterMix), modulation(offsets, first ? filter1Mix : filter2Mix), 0.0f, 1.0f);
    settings.note = note;
    return settings;
}
}

ModSlots readSlots(const Patch& patch) noexcept
{
    ModSlots slots{};

    for (int which = 0; which < modSlotCount; ++which)
    {
        auto& slot = slots[static_cast<std::size_t>(which)];
        slot.source = static_cast<ModSource>(patch.integer(Index::slot(which, Field::slotSource)));
        slot.destination = static_cast<ModDestination>(patch.integer(Index::slot(which, Field::slotDestination)));
        slot.amount = patch.get(Index::slot(which, Field::slotAmount));
    }

    return slots;
}

LfoSettings readLfo(const Patch& patch, int which) noexcept
{
    const auto index = [which](int field) { return Index::lfo(which, field); };

    LfoSettings settings;
    settings.shape = static_cast<LfoShape>(patch.integer(index(Field::lfoShapeField)));
    settings.sync = patch.enabled(index(Field::lfoSync));
    settings.rate = patch.get(index(Field::lfoRate));
    settings.division = patch.integer(index(Field::lfoDivision));
    settings.phase = patch.get(index(Field::lfoPhase));
    settings.delay = patch.get(index(Field::lfoDelay));
    settings.mode = static_cast<LfoMode>(patch.integer(index(Field::lfoModeField)));
    return settings;
}

void Voice::prepare(double rate)
{
    sampleRate = rate;

    for (auto& oscillator : oscillators)
        oscillator.prepare(rate);

    sub.prepare(rate);
    noise.prepare(rate);
    filters.prepare(rate);

    for (auto& envelope : envelopes)
        envelope.prepare(rate);

    reset();
}

void Voice::reset() noexcept
{
    for (auto& envelope : envelopes)
        envelope.reset();

    filters.reset();
    active = false;
    released = false;
    fading = false;
    sustained = false;
}

void Voice::start(int note, float noteVelocity, float glideFrom, std::uint64_t seed,
                  const ControlContext& context) noexcept
{
    reset();
    Random random(seed);

    for (int which = 0; which < oscillatorCount; ++which)
        oscillators[static_cast<std::size_t>(which)].start(
            context.patch->get(Index::oscillator(which, Field::oscPhase)),
            context.patch->get(Index::oscillator(which, Field::oscRandomPhase)), random);

    sub.start();
    noise.start(random.next());
    randomValue = random.bipolar();

    for (auto& lfo : lfos)
        lfo.start(random.next());

    currentNote = note;
    velocity = noteVelocity;
    order = seed;
    pitch = glideFrom;
    pitchStart = glideFrom;
    glidePosition = 0;
    offsets = {};
    lfoRates = {};
    sinceControl = 0;
    active = true;
    fresh = true;

    for (int which = 0; which < envelopeCount; ++which)
    {
        envelopes[static_cast<std::size_t>(which)].set(readEnvelope(*context.patch, which));
        envelopes[static_cast<std::size_t>(which)].noteOn();
    }

    updateControl(context);
}

void Voice::retarget(int note, bool retrigger, const ControlContext& context) noexcept
{
    pitchStart = pitch;
    glidePosition = 0;
    currentNote = note;
    released = false;
    sustained = false;

    if (retrigger)
        for (auto& envelope : envelopes)
            envelope.noteOn();

    updateControl(context);
}

void Voice::release() noexcept
{
    if (!active || released)
        return;

    released = true;
    sustained = false;

    for (auto& envelope : envelopes)
        envelope.noteOff();
}

void Voice::fadeOut() noexcept
{
    if (!active || fading)
        return;

    released = true;
    fading = true;
    sustained = false;
    envelopes[0].kill(stealFadeSeconds);
}

void Voice::updatePitch(float glideSeconds, int elapsed) noexcept
{
    const auto target = static_cast<float>(currentNote);
    const int length = static_cast<int>(std::lround(glideSeconds * sampleRate));
    glidePosition = std::min(glidePosition + elapsed, length);

    if (length <= 0 || glidePosition >= length)
        pitch = target;
    else
        pitch = pitchStart + (target - pitchStart) * static_cast<float>(glidePosition) / static_cast<float>(length);
}

ModSources Voice::gatherSources(const ControlContext& context) const noexcept
{
    ModSources values = context.globals;
    values[source(ModSource::env1)] = envelopes[0].value();
    values[source(ModSource::env2)] = envelopes[1].value();
    values[source(ModSource::env3)] = envelopes[2].value();
    values[source(ModSource::velocity)] = velocity;
    values[source(ModSource::keyTrack)] = std::clamp((static_cast<float>(currentNote) - middleNote) / keyTrackRange, -1.0f, 1.0f);
    values[source(ModSource::random)] = randomValue;
    return values;
}

void Voice::updateControl(const ControlContext& context) noexcept
{
    if (!active)
        return;

    const Patch& patch = *context.patch;
    const int elapsed = sinceControl;
    sinceControl = 0;
    updatePitch(patch.get(Index::master + Field::masterGlide), elapsed);

    for (int which = 0; which < envelopeCount; ++which)
        envelopes[static_cast<std::size_t>(which)].set(readEnvelope(patch, which));

    auto values = gatherSources(context);

    for (int which = 0; which < lfoCount; ++which)
    {
        const auto position = static_cast<std::size_t>(which);
        const auto settings = readLfo(patch, which);
        auto& lfo = lfos[position];

        if (elapsed > 0)
            lfo.advance(elapsed, lfoRates[position], settings, sampleRate);

        const auto destination = static_cast<ModDestination>(static_cast<int>(ModDestination::lfo1Rate) + which);
        lfoRates[position] = modulateExponential(lfoRateHz(settings, context.bpm), modulation(offsets, destination),
                                                 lowestLfoRate, highestLfoRate);
        const double freeCycles = settings.sync
                                      ? context.songBeats / divisionBeats(settings.division)
                                      : context.songBeats * secondsPerMinute / context.bpm * lfoRates[position];
        values[source(ModSource::lfo1) + position] = lfo.value(settings, freeCycles, sampleRate);
    }

    offsets = computeModulation(readSlots(patch), values);
    lastSources = values;

    const float bend = values[source(ModSource::pitchBend)] * patch.get(Index::master + Field::masterBend);

    for (int which = 0; which < oscillatorCount; ++which)
    {
        using enum ModDestination;
        const auto position = static_cast<std::size_t>(which);
        const auto at = [&](int field) { return patch.get(Index::oscillator(which, field)); };
        const auto offset = [&](ModDestination first, ModDestination second)
        { return modulation(offsets, shifted(first, which, second)); };

        auto& settings = oscillatorSettings[position];
        const float note = pitch + bend + 12.0f * at(Field::oscOctave) + at(Field::oscSemi) + at(Field::oscFine) / 100.0f
                           + offset(oscAPitch, oscBPitch) * pitchModulationRange;
        const float previous = fresh ? -1.0f : settings.wtPos + settings.wtPosStep * static_cast<float>(elapsed);
        const float wanted = modulateLinear(at(Field::oscWtPos), offset(oscAWtPos, oscBWtPos), 0.0f, 1.0f);

        oscillatorOn[position] = patch.enabled(Index::oscillator(which, Field::oscOn));
        tables[position] = patch.integer(Index::oscillator(which, Field::oscTable));
        settings.frequency = static_cast<float>(noteToHz(note));
        settings.wtPos = previous < 0.0f ? wanted : previous;
        settings.wtPosStep = (wanted - settings.wtPos) / static_cast<float>(controlPeriod);
        settings.warp = static_cast<WarpMode>(patch.integer(Index::oscillator(which, Field::oscWarp)));
        settings.warpAmount = modulateLinear(at(Field::oscWarpAmount), offset(oscAWarp, oscBWarp), 0.0f, 1.0f);
        settings.level = modulateLinear(at(Field::oscLevel), offset(oscALevel, oscBLevel), 0.0f, 1.0f);
        settings.pan = modulateLinear(at(Field::oscPan), offset(oscAPan, oscBPan), -1.0f, 1.0f);
        settings.unison = patch.integer(Index::oscillator(which, Field::oscUnison));
        settings.detune = modulateLinear(at(Field::oscDetune), offset(oscADetune, oscBDetune), 0.0f, 1.0f);
        settings.spread = at(Field::oscSpread);
        settings.blend = at(Field::oscBlend);
    }

    oscillatorSettings[0].modulatorFrequency = oscillatorSettings[1].frequency;
    oscillatorSettings[1].modulatorFrequency = oscillatorSettings[0].frequency;

    subOn = patch.enabled(Index::sub + Field::subOn);
    subSettings.shape = static_cast<SubShape>(patch.integer(Index::sub + Field::subShape));
    subSettings.octave = patch.integer(Index::sub + Field::subOctave);
    subSettings.direct = patch.enabled(Index::sub + Field::subDirect);
    subSettings.level =
        modulateLinear(patch.get(Index::sub + Field::subLevel), modulation(offsets, ModDestination::subLevel), 0.0f, 1.0f);
    subSettings.frequency = static_cast<float>(noteToHz(pitch + bend));

    noiseOn = patch.enabled(Index::noise + Field::noiseOn);
    noiseSettings.type = static_cast<NoiseType>(patch.integer(Index::noise + Field::noiseType));
    noiseSettings.level = modulateLinear(patch.get(Index::noise + Field::noiseLevel),
                                         modulation(offsets, ModDestination::noiseLevel), 0.0f, 1.0f);
    noiseSettings.tone = patch.get(Index::noise + Field::noiseTone);

    const auto note = static_cast<float>(currentNote);
    filters.set(readFilter(patch, 0, offsets, note), readFilter(patch, 1, offsets, note),
                static_cast<FilterRouting>(patch.integer(Index::routing)));

    const float pan = std::clamp(modulation(offsets, ModDestination::pan), -1.0f, 1.0f);
    const auto stereo = equalPowerPan(pan);
    panLeft = stereo.left / centreGain;
    panRight = stereo.right / centreGain;

    const float scale = std::clamp(1.0f + modulation(offsets, ModDestination::amp), 0.0f, highestAmpScale);
    const float target = voiceHeadroom * (velocityFloor + (1.0f - velocityFloor) * velocity) * scale;

    if (fresh)
        gain = target;

    gainStep = (target - gain) / static_cast<float>(controlPeriod);
    gainRemaining = controlPeriod;
    fresh = false;
}

void Voice::render(const WavetableBank& bank, float* left, float* right, int count) noexcept
{
    if (!active)
        return;

    std::array<float, maximumRenderBlock> voiceLeft{};
    std::array<float, maximumRenderBlock> voiceRight{};
    std::array<float, maximumRenderBlock> mono{};
    std::array<float, maximumRenderBlock> direct{};

    for (std::size_t which = 0; which < oscillators.size(); ++which)
    {
        if (!oscillatorOn[which])
            continue;

        auto settings = oscillatorSettings[which];
        settings.wtPos += settings.wtPosStep * static_cast<float>(sinceControl);
        oscillators[which].render(bank.table(tables[which]), &bank.table(tables[1 - which]), settings, voiceLeft.data(),
                                  voiceRight.data(), count);
    }

    if (noiseOn)
        noise.render(noiseSettings, mono.data(), count);

    if (subOn)
        sub.render(bank.table(static_cast<int>(FactoryTable::basicShapes)), subSettings,
                   subSettings.direct ? direct.data() : mono.data(), count);

    for (std::size_t index = 0; index < static_cast<std::size_t>(count); ++index)
    {
        voiceLeft[index] += mono[index] * centreGain;
        voiceRight[index] += mono[index] * centreGain;
        direct[index] *= centreGain;
    }

    filters.process(voiceLeft.data(), voiceRight.data(), direct.data(), count);

    for (std::size_t index = 0; index < static_cast<std::size_t>(count); ++index)
    {
        const float amplitude = envelopes[0].next();
        envelopes[1].next();
        envelopes[2].next();

        if (gainRemaining > 0)
        {
            gain += gainStep;
            --gainRemaining;
        }

        left[index] += voiceLeft[index] * amplitude * gain * panLeft;
        right[index] += voiceRight[index] * amplitude * gain * panRight;
    }

    sinceControl += count;

    if (!envelopes[0].isActive())
        active = false;
}
}
