#include "Plugin/UserLibrary.h"

#include "Core/Product.h"
#include "Plugin/PresetIo.h"

#include <algorithm>

namespace ASM
{
namespace
{
const juce::String presetExtension{".preset"};
const juce::String presetPattern{"*.preset"};
const juce::String annotationName{"library.json"};
const juce::String corruptSuffix{".corrupt"};
const juce::Identifier favoriteKey{"favorite"};
const juce::Identifier ratingKey{"rating"};

bool writeAtomically(const juce::File& target, const juce::String& content)
{
    if (!target.getParentDirectory().createDirectory())
        return false;

    const juce::TemporaryFile temporary(target);
    return temporary.getFile().replaceWithText(content, false, false, "\n") && temporary.overwriteTargetFileWithTemporary();
}
}

UserLibrary::UserLibrary(juce::File root) : folder(std::move(root))
{
}

juce::File UserLibrary::defaultRoot()
{
    const auto name = productName();
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile(juce::String::fromUTF8(name.data(), static_cast<int>(name.size())));
}

juce::File UserLibrary::presetFolder() const
{
    return folder.getChildFile("Presets");
}

juce::File UserLibrary::annotationFile() const
{
    return folder.getChildFile(annotationName);
}

std::vector<Preset> UserLibrary::loadPresets() const
{
    std::vector<Preset> presets;
    auto files = presetFolder().findChildFiles(juce::File::findFiles, false, presetPattern);
    files.sort();

    for (const auto& file : files)
        if (auto preset = parsePresetText(file.loadFileAsString()))
            presets.push_back(std::move(*preset));

    return presets;
}

bool UserLibrary::savePreset(const Preset& preset) const
{
    const auto fileName = juce::File::createLegalFileName(juce::String(preset.info.name));

    if (fileName.isEmpty())
        return false;

    return writeAtomically(presetFolder().getChildFile(fileName + presetExtension), writePreset(preset));
}

void UserLibrary::loadAnnotations()
{
    entries.clear();
    const auto file = annotationFile();

    if (!file.existsAsFile())
        return;

    const auto parsed = juce::JSON::parse(file.loadFileAsString());
    const auto* object = parsed.getDynamicObject();

    if (object == nullptr)
    {
        file.moveFileTo(file.getSiblingFile(file.getFileName() + corruptSuffix));
        saveAnnotations();
        return;
    }

    for (const auto& property : object->getProperties())
    {
        Annotation annotation;
        annotation.favorite = static_cast<bool>(property.value.getProperty(favoriteKey, false));
        annotation.rating = std::clamp(static_cast<int>(property.value.getProperty(ratingKey, 0)), 0, highestRating);
        entries[property.name.toString().toStdString()] = annotation;
    }
}

bool UserLibrary::setAnnotation(const std::string& id, const Annotation& annotation)
{
    if (!juce::Identifier::isValidIdentifier(juce::String(id)))
        return false;

    if (annotation.favorite || annotation.rating > 0)
        entries[id] = {annotation.favorite, std::clamp(annotation.rating, 0, highestRating)};
    else
        entries.erase(id);

    return saveAnnotations();
}

bool UserLibrary::saveAnnotations() const
{
    auto* root = new juce::DynamicObject();

    for (const auto& [id, annotation] : entries)
    {
        auto* value = new juce::DynamicObject();
        value->setProperty(favoriteKey, annotation.favorite);
        value->setProperty(ratingKey, annotation.rating);
        root->setProperty(juce::Identifier(juce::String(id)), juce::var(value));
    }

    return writeAtomically(annotationFile(), juce::JSON::toString(juce::var(root)));
}
}
