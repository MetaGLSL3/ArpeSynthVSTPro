#include "Plugin/BrowserModel.h"

#include <algorithm>

namespace ASM
{
namespace
{
const juce::String initialName{"Init"};
const juce::String userPrefix{"user-"};
const juce::String tagSeparators{",;"};
}

BrowserModel::BrowserModel(Processor& owner)
    : processor(owner), picker(static_cast<std::uint64_t>(juce::Time::getHighResolutionTicks()))
{
}

bool BrowserModel::isReady() const noexcept
{
    return processor.presets().isReady();
}

void BrowserModel::refresh()
{
    matches.clear();

    if (isReady())
        matches = processor.presets().index().query(filter, processor.presets().user().annotations());
}

const Preset& BrowserModel::preset(int position) const noexcept
{
    return processor.presets().preset(position);
}

int BrowserModel::current() const
{
    return isReady() ? processor.presets().index().find(processor.presetId().toStdString()) : -1;
}

juce::String BrowserModel::currentName() const
{
    const int position = current();
    return position < 0 ? initialName : juce::String::fromUTF8(preset(position).info.name.c_str());
}

bool BrowserModel::load(int position)
{
    return processor.loadPreset(position);
}

bool BrowserModel::step(int direction)
{
    if (matches.empty())
        return false;

    const int count = static_cast<int>(matches.size());
    const auto found = std::find(matches.begin(), matches.end(), current());
    int next = direction > 0 ? 0 : count - 1;

    if (found != matches.end())
        next = (static_cast<int>(found - matches.begin()) + direction + count) % count;

    return load(matches[static_cast<std::size_t>(next)]);
}

bool BrowserModel::random()
{
    auto candidates = matches;

    if (candidates.size() > 1)
        candidates.erase(std::remove(candidates.begin(), candidates.end(), current()), candidates.end());

    const int position = picker.pick(candidates);
    return position >= 0 && load(position);
}

Annotation BrowserModel::annotation(int position) const
{
    if (!isReady() || position < 0)
        return {};

    const auto& entries = processor.presets().user().annotations();
    const auto found = entries.find(preset(position).info.id);
    return found == entries.end() ? Annotation{} : found->second;
}

void BrowserModel::annotate(int position, const Annotation& value)
{
    if (isReady() && position >= 0)
        processor.presets().user().setAnnotation(preset(position).info.id, value);
}

void BrowserModel::setFavorite(int position, bool favorite)
{
    auto value = annotation(position);
    value.favorite = favorite;
    annotate(position, value);
}

void BrowserModel::setRating(int position, int rating)
{
    auto value = annotation(position);
    value.rating = std::clamp(rating, 0, highestRating);
    annotate(position, value);
}

int BrowserModel::userPresetNamed(const juce::String& name) const
{
    const auto fileName = juce::File::createLegalFileName(name);
    const int count = processor.presets().index().size();

    for (int position = 0; position < count; ++position)
    {
        const auto& info = preset(position).info;

        if (!info.factory
            && juce::File::createLegalFileName(juce::String::fromUTF8(info.name.c_str())).equalsIgnoreCase(fileName))
            return position;
    }

    return -1;
}

SaveResult BrowserModel::save(const SaveRequest& request, bool overwrite)
{
    const auto name = request.name.trim();

    if (!isReady() || juce::File::createLegalFileName(name).isEmpty())
        return SaveResult::failed;

    const int existing = userPresetNamed(name);

    if (existing >= 0 && !overwrite)
        return SaveResult::exists;

    Preset saved;
    saved.info.id = existing >= 0 ? preset(existing).info.id
                                  : (userPrefix + juce::Uuid().toString()).toStdString();
    saved.info.name = name.toStdString();
    saved.info.category = request.category.toStdString();
    saved.info.subcategory = request.subcategory.trim().toStdString();

    for (const auto& tag : juce::StringArray::fromTokens(request.tags, tagSeparators, {}))
        if (tag.trim().isNotEmpty())
            saved.info.tags.push_back(tag.trim().toLowerCase().toStdString());

    saved.values = differences(processor.currentPatch());

    if (processor.presets().save(saved) < 0)
        return SaveResult::failed;

    processor.setPresetId(juce::String(saved.info.id));
    refresh();
    return SaveResult::saved;
}

std::vector<std::string> BrowserModel::subcategories(const juce::String& category) const
{
    if (!isReady())
        return {};

    return processor.presets().index().subcategories(category.toStdString());
}
}
