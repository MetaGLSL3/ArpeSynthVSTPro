#include "Plugin/Parameters.h"

#include "Core/Library/ParameterTable.h"

namespace ASM
{
namespace
{
std::unique_ptr<juce::RangedAudioParameter> createParameter(const ParameterSpec& spec)
{
    const juce::ParameterID id{spec.id, parameterVersion};
    const juce::String name{spec.name};

    switch (spec.kind)
    {
        case ParameterKind::toggle:
            return std::make_unique<juce::AudioParameterBool>(id, name, spec.defaultValue >= 0.5f);

        case ParameterKind::integer:
            return std::make_unique<juce::AudioParameterInt>(id, name, static_cast<int>(spec.minimum),
                                                             static_cast<int>(spec.maximum),
                                                             static_cast<int>(spec.defaultValue));

        case ParameterKind::choice:
        {
            juce::StringArray choices;

            for (const auto& choice : spec.choices)
                choices.add(juce::String(choice));

            return std::make_unique<juce::AudioParameterChoice>(id, name, choices,
                                                                static_cast<int>(spec.defaultValue));
        }

        case ParameterKind::real:
            break;
    }

    juce::NormalisableRange<float> range(spec.minimum, spec.maximum);

    if (spec.skewCentre > spec.minimum)
        range.setSkewForCentre(spec.skewCentre);

    return std::make_unique<juce::AudioParameterFloat>(id, name, range, spec.defaultValue);
}
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (const auto& spec : parameterTable())
        layout.add(createParameter(spec));

    return layout;
}
}
