#pragma once

#include "Core/Voice/ModMatrix.h"

#include <string>
#include <string_view>
#include <vector>

namespace ASM
{
enum class ParameterKind
{
    real,
    integer,
    toggle,
    choice
};

struct ParameterSpec
{
    std::string id;
    std::string name;
    ParameterKind kind = ParameterKind::real;
    float minimum = 0.0f;
    float maximum = 1.0f;
    float defaultValue = 0.0f;
    float skewCentre = 0.0f;
    std::vector<std::string> choices;
};

inline constexpr int oscillatorCount = 2;
inline constexpr int filterCount = 2;
inline constexpr int envelopeCount = 3;
inline constexpr int lfoCount = 4;
inline constexpr int macroCount = 4;
inline constexpr int arpStepCount = 16;

namespace Field
{
enum Oscillator
{
    oscOn,
    oscTable,
    oscWtPos,
    oscWarp,
    oscWarpAmount,
    oscOctave,
    oscSemi,
    oscFine,
    oscLevel,
    oscPan,
    oscUnison,
    oscDetune,
    oscSpread,
    oscBlend,
    oscPhase,
    oscRandomPhase,
    oscillatorFields
};

enum Sub
{
    subOn,
    subShape,
    subOctave,
    subLevel,
    subDirect,
    subFields
};

enum Noise
{
    noiseOn,
    noiseType,
    noiseLevel,
    noiseTone,
    noiseFields
};

enum Filter
{
    filterOn,
    filterType,
    filterCutoff,
    filterResonance,
    filterDrive,
    filterKeyTrack,
    filterMix,
    filterFields
};

enum Envelope
{
    envAttack,
    envDecay,
    envSustain,
    envRelease,
    envCurve,
    envelopeFields
};

enum Lfo
{
    lfoShapeField,
    lfoSync,
    lfoRate,
    lfoDivision,
    lfoPhase,
    lfoDelay,
    lfoModeField,
    lfoFields
};

enum Slot
{
    slotSource,
    slotDestination,
    slotAmount,
    slotFields
};

enum Distortion
{
    distOn,
    distMode,
    distDrive,
    distTone,
    distMix,
    distortionFields
};

enum Chorus
{
    chorusOn,
    chorusMode,
    chorusRate,
    chorusDepth,
    chorusFeedback,
    chorusWidth,
    chorusMix,
    chorusFields
};

enum Delay
{
    delayOn,
    delaySync,
    delayTime,
    delayDivision,
    delayFeedback,
    delayPingPong,
    delayLowCut,
    delayHighCut,
    delayMix,
    delayFields
};

enum Reverb
{
    reverbOn,
    reverbSize,
    reverbDamping,
    reverbPreDelay,
    reverbWidth,
    reverbMix,
    reverbFields
};

enum Arp
{
    arpOn,
    arpMode,
    arpDivision,
    arpGate,
    arpOctaves,
    arpSwing,
    arpLatch,
    arpLength,
    arpTempo,
    arpFields
};

enum Step
{
    stepOn,
    stepVelocity,
    stepTie,
    stepFields
};

enum Master
{
    masterVolume,
    masterPolyphony,
    masterMode,
    masterGlide,
    masterBend,
    masterFields
};
}

namespace Index
{
inline constexpr int oscillators = 0;
inline constexpr int sub = oscillators + oscillatorCount * Field::oscillatorFields;
inline constexpr int noise = sub + Field::subFields;
inline constexpr int filters = noise + Field::noiseFields;
inline constexpr int routing = filters + filterCount * Field::filterFields;
inline constexpr int envelopes = routing + 1;
inline constexpr int lfos = envelopes + envelopeCount * Field::envelopeFields;
inline constexpr int slots = lfos + lfoCount * Field::lfoFields;
inline constexpr int macros = slots + modSlotCount * Field::slotFields;
inline constexpr int distortion = macros + macroCount;
inline constexpr int chorus = distortion + Field::distortionFields;
inline constexpr int delay = chorus + Field::chorusFields;
inline constexpr int reverb = delay + Field::delayFields;
inline constexpr int arp = reverb + Field::reverbFields;
inline constexpr int steps = arp + Field::arpFields;
inline constexpr int master = steps + arpStepCount * Field::stepFields;
inline constexpr int count = master + Field::masterFields;

constexpr int oscillator(int which, int field) noexcept { return oscillators + which * Field::oscillatorFields + field; }
constexpr int filter(int which, int field) noexcept { return filters + which * Field::filterFields + field; }
constexpr int envelope(int which, int field) noexcept { return envelopes + which * Field::envelopeFields + field; }
constexpr int lfo(int which, int field) noexcept { return lfos + which * Field::lfoFields + field; }
constexpr int slot(int which, int field) noexcept { return slots + which * Field::slotFields + field; }
constexpr int step(int which, int field) noexcept { return steps + which * Field::stepFields + field; }
}

const std::vector<ParameterSpec>& parameterTable();
int findParameter(std::string_view id);
float constrainValue(const ParameterSpec& spec, float value) noexcept;
}
