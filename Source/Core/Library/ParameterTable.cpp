#include "Core/Library/ParameterTable.h"

#include "Core/Dsp/Division.h"
#include "Core/Voice/ModMatrix.h"
#include "Core/Wave/WavetableBank.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace ASM
{
namespace
{
using Choices = std::vector<std::string>;

class Builder
{
public:
    void real(const std::string& id, const std::string& name, float minimum, float maximum, float value,
              float centre = 0.0f)
    {
        table.push_back({id, name, ParameterKind::real, minimum, maximum, value, centre, {}});
    }

    void integer(const std::string& id, const std::string& name, int minimum, int maximum, int value)
    {
        table.push_back({id, name, ParameterKind::integer, static_cast<float>(minimum), static_cast<float>(maximum),
                         static_cast<float>(value), 0.0f, {}});
    }

    void toggle(const std::string& id, const std::string& name, bool value)
    {
        table.push_back({id, name, ParameterKind::toggle, 0.0f, 1.0f, value ? 1.0f : 0.0f, 0.0f, {}});
    }

    void choice(const std::string& id, const std::string& name, Choices choices, int value)
    {
        const auto highest = static_cast<float>(choices.size() - 1);
        table.push_back({id, name, ParameterKind::choice, 0.0f, highest, static_cast<float>(value), 0.0f,
                         std::move(choices)});
    }

    std::vector<ParameterSpec> table;
};

Choices tableChoices()
{
    Choices choices;

    for (int index = 0; index < factoryTableCount; ++index)
        choices.emplace_back(WavetableBank::name(index));

    return choices;
}

Choices divisionChoices()
{
    const Choices bases{"8/1", "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64"};
    const Choices modifiers{"", " Dotted", " Triplet"};
    Choices choices;

    for (const auto& base : bases)
        for (const auto& modifier : modifiers)
            choices.push_back(base + modifier);

    return choices;
}

Choices sourceChoices()
{
    return {"None",     "Env 1",   "Env 2",     "Env 3",     "LFO 1",      "LFO 2",   "LFO 3",
            "LFO 4",    "Velocity", "Key Track", "Mod Wheel", "Aftertouch", "Pitch Bend", "Macro 1",
            "Macro 2",  "Macro 3", "Macro 4",   "Random"};
}

Choices destinationChoices()
{
    return {"None",         "Osc A Position", "Osc A Warp",    "Osc A Pitch",   "Osc A Level",   "Osc A Pan",
            "Osc A Detune", "Osc B Position", "Osc B Warp",    "Osc B Pitch",   "Osc B Level",   "Osc B Pan",
            "Osc B Detune", "Sub Level",      "Noise Level",   "Filter 1 Cutoff", "Filter 1 Resonance",
            "Filter 1 Drive", "Filter 1 Mix", "Filter 2 Cutoff", "Filter 2 Resonance", "Filter 2 Drive",
            "Filter 2 Mix", "LFO 1 Rate",     "LFO 2 Rate",    "LFO 3 Rate",    "LFO 4 Rate",    "Amp",
            "Pan",          "Distortion Mix", "Chorus Mix",    "Delay Mix",     "Reverb Mix",
            "Distortion Drive", "Delay Feedback", "Reverb Size"};
}

void addOscillators(Builder& builder)
{
    const Choices warps{"Off", "FM", "Sync", "Phase Dist", "Bend"};

    for (int which = 0; which < oscillatorCount; ++which)
    {
        const std::string id = which == 0 ? "oscA." : "oscB.";
        const std::string name = which == 0 ? "Osc A " : "Osc B ";
        builder.toggle(id + "on", name + "On", which == 0);
        builder.choice(id + "table", name + "Table", tableChoices(), 0);
        builder.real(id + "wtPos", name + "Position", 0.0f, 1.0f, 0.0f);
        builder.choice(id + "warp", name + "Warp", warps, 0);
        builder.real(id + "warpAmt", name + "Warp Amount", 0.0f, 1.0f, 0.0f);
        builder.integer(id + "octave", name + "Octave", -4, 4, 0);
        builder.integer(id + "semi", name + "Semitone", -12, 12, 0);
        builder.real(id + "fine", name + "Fine", -100.0f, 100.0f, 0.0f);
        builder.real(id + "level", name + "Level", 0.0f, 1.0f, 0.75f);
        builder.real(id + "pan", name + "Pan", -1.0f, 1.0f, 0.0f);
        builder.integer(id + "unison", name + "Unison", 1, 16, 1);
        builder.real(id + "detune", name + "Detune", 0.0f, 1.0f, 0.2f);
        builder.real(id + "spread", name + "Spread", 0.0f, 1.0f, 0.5f);
        builder.real(id + "blend", name + "Blend", 0.0f, 1.0f, 0.75f);
        builder.real(id + "phase", name + "Phase", 0.0f, 1.0f, 0.0f);
        builder.real(id + "randPhase", name + "Random Phase", 0.0f, 1.0f, 1.0f);
    }
}

void addSources(Builder& builder)
{
    builder.toggle("sub.on", "Sub On", false);
    builder.choice("sub.shape", "Sub Shape", {"Sine", "Triangle", "Square"}, 0);
    builder.integer("sub.octave", "Sub Octave", -2, 0, -1);
    builder.real("sub.level", "Sub Level", 0.0f, 1.0f, 0.5f);
    builder.toggle("sub.direct", "Sub Direct", false);

    builder.toggle("noise.on", "Noise On", false);
    builder.choice("noise.type", "Noise Type", {"White", "Pink", "Click", "Burst"}, 0);
    builder.real("noise.level", "Noise Level", 0.0f, 1.0f, 0.25f);
    builder.real("noise.tone", "Noise Tone", -1.0f, 1.0f, 0.0f);
}

void addFilters(Builder& builder)
{
    const Choices types{"LP12", "LP24", "HP12", "HP24", "BP12", "Notch", "Comb+", "Comb-", "Formant"};

    for (int which = 0; which < filterCount; ++which)
    {
        const std::string id = which == 0 ? "flt1." : "flt2.";
        const std::string name = which == 0 ? "Filter 1 " : "Filter 2 ";
        builder.toggle(id + "on", name + "On", which == 0);
        builder.choice(id + "type", name + "Type", types, 1);
        builder.real(id + "cutoff", name + "Cutoff", 20.0f, 20000.0f, 20000.0f, 1000.0f);
        builder.real(id + "reso", name + "Resonance", 0.0f, 1.0f, 0.0f);
        builder.real(id + "drive", name + "Drive", 0.0f, 1.0f, 0.0f);
        builder.real(id + "keytrack", name + "Key Track", 0.0f, 1.0f, 0.0f);
        builder.real(id + "mix", name + "Mix", 0.0f, 1.0f, 1.0f);
    }

    builder.choice("flt.routing", "Filter Routing", {"Serial", "Parallel"}, 0);
}

void addModulators(Builder& builder)
{
    for (int which = 0; which < envelopeCount; ++which)
    {
        const std::string number = std::to_string(which + 1);
        const std::string id = "env" + number + ".";
        const std::string name = "Env " + number + " ";
        builder.real(id + "a", name + "Attack", 0.0f, 10.0f, 0.005f, 0.5f);
        builder.real(id + "d", name + "Decay", 0.0f, 10.0f, 0.2f, 0.5f);
        builder.real(id + "s", name + "Sustain", 0.0f, 1.0f, 0.8f);
        builder.real(id + "r", name + "Release", 0.0f, 10.0f, 0.2f, 0.5f);
        builder.real(id + "curve", name + "Curve", -1.0f, 1.0f, 0.0f);
    }

    const Choices shapes{"Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Sample&Hold", "Smooth Random"};

    for (int which = 0; which < lfoCount; ++which)
    {
        const std::string number = std::to_string(which + 1);
        const std::string id = "lfo" + number + ".";
        const std::string name = "LFO " + number + " ";
        builder.choice(id + "shape", name + "Shape", shapes, 0);
        builder.toggle(id + "sync", name + "Sync", true);
        builder.real(id + "rate", name + "Rate", 0.01f, 40.0f, 2.0f, 2.0f);
        builder.choice(id + "div", name + "Division", divisionChoices(), quarterDivision);
        builder.real(id + "phase", name + "Phase", 0.0f, 1.0f, 0.0f);
        builder.real(id + "delay", name + "Delay", 0.0f, 5.0f, 0.0f, 0.5f);
        builder.choice(id + "mode", name + "Mode", {"Free", "Retrigger", "One Shot"}, 1);
    }

    for (int which = 0; which < modSlotCount; ++which)
    {
        const std::string number = std::to_string(which + 1);
        const std::string id = "mod" + number + ".";
        const std::string name = "Mod " + number + " ";
        builder.choice(id + "src", name + "Source", sourceChoices(), 0);
        builder.choice(id + "dst", name + "Destination", destinationChoices(), 0);
        builder.real(id + "amt", name + "Amount", -1.0f, 1.0f, 0.0f);
    }

    for (int which = 0; which < macroCount; ++which)
    {
        const std::string number = std::to_string(which + 1);
        builder.real("macro" + number, "Macro " + number, 0.0f, 1.0f, 0.0f);
    }
}

void addEffects(Builder& builder)
{
    builder.toggle("dist.on", "Distortion On", false);
    builder.choice("dist.mode", "Distortion Mode", {"Soft", "Hard", "Tube", "Fold", "Bit Crush"}, 0);
    builder.real("dist.drive", "Distortion Drive", 0.0f, 1.0f, 0.3f);
    builder.real("dist.tone", "Distortion Tone", 0.0f, 1.0f, 1.0f);
    builder.real("dist.mix", "Distortion Mix", 0.0f, 1.0f, 1.0f);

    builder.toggle("chorus.on", "Chorus On", false);
    builder.choice("chorus.mode", "Chorus Mode", {"Chorus", "Dimension"}, 0);
    builder.real("chorus.rate", "Chorus Rate", 0.05f, 8.0f, 0.8f, 1.0f);
    builder.real("chorus.depth", "Chorus Depth", 0.0f, 1.0f, 0.5f);
    builder.real("chorus.feedback", "Chorus Feedback", 0.0f, 0.9f, 0.0f);
    builder.real("chorus.width", "Chorus Width", 0.0f, 1.0f, 1.0f);
    builder.real("chorus.mix", "Chorus Mix", 0.0f, 1.0f, 0.5f);

    builder.toggle("delay.on", "Delay On", false);
    builder.toggle("delay.sync", "Delay Sync", true);
    builder.real("delay.time", "Delay Time", 1.0f, 2000.0f, 375.0f, 300.0f);
    builder.choice("delay.div", "Delay Division", divisionChoices(), eighthDivision);
    builder.real("delay.feedback", "Delay Feedback", 0.0f, 0.95f, 0.35f);
    builder.toggle("delay.pingpong", "Delay Ping Pong", false);
    builder.real("delay.lowcut", "Delay Low Cut", 20.0f, 2000.0f, 100.0f, 200.0f);
    builder.real("delay.highcut", "Delay High Cut", 1000.0f, 20000.0f, 8000.0f, 5000.0f);
    builder.real("delay.mix", "Delay Mix", 0.0f, 1.0f, 0.3f);

    builder.toggle("reverb.on", "Reverb On", false);
    builder.real("reverb.size", "Reverb Size", 0.0f, 1.0f, 0.5f);
    builder.real("reverb.damping", "Reverb Damping", 0.0f, 1.0f, 0.5f);
    builder.real("reverb.predelay", "Reverb Pre-delay", 0.0f, 200.0f, 20.0f);
    builder.real("reverb.width", "Reverb Width", 0.0f, 1.0f, 1.0f);
    builder.real("reverb.mix", "Reverb Mix", 0.0f, 1.0f, 0.25f);
}

void addArpeggiator(Builder& builder)
{
    builder.toggle("arp.on", "Arp On", false);
    builder.choice("arp.mode", "Arp Mode", {"Up", "Down", "Up Down", "As Played", "Random", "Chord"}, 0);
    builder.choice("arp.div", "Arp Division", divisionChoices(), sixteenthDivision);
    builder.real("arp.gate", "Arp Gate", 0.05f, 1.0f, 0.5f);
    builder.integer("arp.octaves", "Arp Octaves", 1, 4, 1);
    builder.real("arp.swing", "Arp Swing", 0.5f, 0.75f, 0.5f);
    builder.toggle("arp.latch", "Arp Latch", false);
    builder.integer("arp.length", "Arp Length", 1, arpStepCount, arpStepCount);
    builder.real("arp.tempo", "Arp Tempo", 20.0f, 300.0f, 120.0f);

    for (int which = 0; which < arpStepCount; ++which)
    {
        const std::string number = std::to_string(which + 1);
        const std::string id = "arp.step" + number + ".";
        const std::string name = "Arp Step " + number + " ";
        builder.toggle(id + "on", name + "On", true);
        builder.integer(id + "vel", name + "Velocity", 1, 127, 100);
        builder.toggle(id + "tie", name + "Tie", false);
    }
}

std::vector<ParameterSpec> buildTable()
{
    Builder builder;
    addOscillators(builder);
    addSources(builder);
    addFilters(builder);
    addModulators(builder);
    addEffects(builder);
    addArpeggiator(builder);
    builder.real("master.volume", "Master Volume", -60.0f, 6.0f, -6.0f);
    builder.integer("master.poly", "Polyphony", 1, 32, 16);
    builder.choice("master.mode", "Voice Mode", {"Poly", "Mono", "Legato"}, 0);
    builder.real("master.glide", "Glide", 0.0f, 2.0f, 0.0f, 0.3f);
    builder.integer("master.bend", "Bend Range", 0, 24, 2);
    return std::move(builder.table);
}
}

const std::vector<ParameterSpec>& parameterTable()
{
    static const std::vector<ParameterSpec> table = buildTable();
    return table;
}

int findParameter(std::string_view id)
{
    static const auto identifiers = []
    {
        std::map<std::string_view, int> result;
        const auto& table = parameterTable();

        for (int index = 0; index < static_cast<int>(table.size()); ++index)
            result.emplace(table[static_cast<std::size_t>(index)].id, index);

        return result;
    }();

    const auto found = identifiers.find(id);
    return found == identifiers.end() ? -1 : found->second;
}

float constrainValue(const ParameterSpec& spec, float value) noexcept
{
    if (!std::isfinite(value))
        return spec.defaultValue;

    const float clamped = std::clamp(value, spec.minimum, spec.maximum);
    return spec.kind == ParameterKind::real ? clamped : std::round(clamped);
}
}
