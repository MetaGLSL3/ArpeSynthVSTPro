#include "Plugin/PresetIo.h"

namespace ASM
{
namespace
{
const juce::Identifier formatKey{"format"};
const juce::Identifier idKey{"id"};
const juce::Identifier nameKey{"name"};
const juce::Identifier categoryKey{"category"};
const juce::Identifier subcategoryKey{"subcategory"};
const juce::Identifier tagsKey{"tags"};
const juce::Identifier paramsKey{"params"};

std::string text(const juce::var& source, const juce::Identifier& key)
{
    return source.getProperty(key, {}).toString().toStdString();
}
}

std::optional<Preset> parsePreset(const juce::var& source)
{
    if (source.getDynamicObject() == nullptr || static_cast<int>(source.getProperty(formatKey, 0)) != presetFormat)
        return std::nullopt;

    Preset preset;
    preset.info.id = text(source, idKey);
    preset.info.name = text(source, nameKey);
    preset.info.category = text(source, categoryKey);
    preset.info.subcategory = text(source, subcategoryKey);

    if (preset.info.id.empty() || preset.info.name.empty())
        return std::nullopt;

    if (const auto* tags = source.getProperty(tagsKey, {}).getArray())
        for (const auto& tag : *tags)
            preset.info.tags.push_back(tag.toString().toStdString());

    const auto parameters = source.getProperty(paramsKey, {});

    if (const auto* object = parameters.getDynamicObject())
    {
        const auto& table = parameterTable();

        for (const auto& property : object->getProperties())
        {
            const int index = findParameter(property.name.toString().toStdString());

            if (index < 0 || !(property.value.isDouble() || property.value.isInt() || property.value.isInt64()
                               || property.value.isBool()))
                continue;

            const auto value = static_cast<float>(static_cast<double>(property.value));
            preset.values.push_back({index, constrainValue(table[static_cast<std::size_t>(index)], value)});
        }
    }

    return preset;
}

std::optional<Preset> parsePresetText(const juce::String& source)
{
    return parsePreset(juce::JSON::parse(source));
}

juce::String writePreset(const Preset& preset)
{
    auto* root = new juce::DynamicObject();
    root->setProperty(formatKey, presetFormat);
    root->setProperty(idKey, juce::String(preset.info.id));
    root->setProperty(nameKey, juce::String(preset.info.name));
    root->setProperty(categoryKey, juce::String(preset.info.category));
    root->setProperty(subcategoryKey, juce::String(preset.info.subcategory));

    juce::Array<juce::var> tags;

    for (const auto& tag : preset.info.tags)
        tags.add(juce::String(tag));

    root->setProperty(tagsKey, tags);
    auto* parameters = new juce::DynamicObject();

    for (const auto& entry : preset.values)
        parameters->setProperty(juce::Identifier(juce::String(parameterTable()[static_cast<std::size_t>(entry.index)].id)),
                                static_cast<double>(entry.value));

    root->setProperty(paramsKey, juce::var(parameters));
    return juce::JSON::toString(juce::var(root));
}

std::vector<Preset> readFactoryBank(const void* data, std::size_t size)
{
    juce::MemoryInputStream compressed(data, size, false);
    juce::GZIPDecompressorInputStream decompressed(&compressed, false,
                                                   juce::GZIPDecompressorInputStream::gzipFormat);
    const auto parsed = juce::JSON::parse(decompressed.readEntireStreamAsString());
    std::vector<Preset> presets;

    if (const auto* entries = parsed.getArray())
    {
        presets.reserve(static_cast<std::size_t>(entries->size()));

        for (const auto& entry : *entries)
        {
            if (auto preset = parsePreset(entry))
            {
                preset->info.factory = true;
                presets.push_back(std::move(*preset));
            }
        }
    }

    return presets;
}
}
