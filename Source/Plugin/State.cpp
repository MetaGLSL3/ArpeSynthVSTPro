#include "Plugin/State.h"

#include <cmath>

namespace ASM
{
namespace
{
constexpr double resolution = 1.0e-5;
constexpr int significantDecimals = 7;
constexpr double lowestScale = 0.75;
constexpr double highestScale = 2.0;

const juce::String rootTag{"ArpeSynthState"};
const juce::String parameterTag{"p"};
const juce::String versionKey{"version"};
const juce::String presetKey{"preset"};
const juce::String scaleKey{"scale"};
const juce::String idKey{"id"};
const juce::String valueKey{"value"};

juce::String format(const ParameterSpec& spec, float value)
{
    if (spec.kind != ParameterKind::real)
        return juce::String(juce::roundToInt(value));

    const double step = (static_cast<double>(spec.maximum) - spec.minimum) * resolution;
    return juce::String(std::round(value / step) * step, significantDecimals);
}
}

void writeState(const PluginState& state, juce::MemoryBlock& destination)
{
    juce::XmlElement root(rootTag);
    root.setAttribute(versionKey, stateVersion);
    root.setAttribute(presetKey, state.presetId);
    root.setAttribute(scaleKey, juce::String(state.editorScale, 3));
    const auto& table = parameterTable();

    for (std::size_t index = 0; index < table.size(); ++index)
    {
        auto* child = root.createNewChildElement(parameterTag);
        child->setAttribute(idKey, juce::String(table[index].id));
        child->setAttribute(valueKey, format(table[index], state.patch.values[index]));
    }

    juce::AudioProcessor::copyXmlToBinary(root, destination);
}

std::optional<PluginState> readState(const void* data, int sizeInBytes)
{
    const auto root = juce::AudioProcessor::getXmlFromBinary(data, sizeInBytes);

    if (root == nullptr || !root->hasTagName(rootTag))
        return std::nullopt;

    PluginState state;
    state.presetId = root->getStringAttribute(presetKey);
    state.editorScale = juce::jlimit(lowestScale, highestScale, root->getDoubleAttribute(scaleKey, 1.0));
    const auto& table = parameterTable();

    for (const auto* child : root->getChildWithTagNameIterator(parameterTag))
    {
        const int index = findParameter(child->getStringAttribute(idKey).toStdString());

        if (index < 0 || !child->hasAttribute(valueKey))
            continue;

        const auto value = static_cast<float>(child->getDoubleAttribute(valueKey));
        state.patch.set(index, constrainValue(table[static_cast<std::size_t>(index)], value));
    }

    return state;
}
}
