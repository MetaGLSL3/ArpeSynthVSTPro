#pragma once

#include "Core/Library/PresetIndex.h"
#include "Core/Library/RandomPicker.h"
#include "Plugin/Processor.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace ASM
{
enum class SaveResult
{
    saved,
    exists,
    failed
};

struct SaveRequest
{
    juce::String name;
    juce::String category;
    juce::String subcategory;
    juce::String tags;
};

class BrowserModel
{
public:
    explicit BrowserModel(Processor& owner);

    bool isReady() const noexcept;
    void refresh();
    const std::vector<int>& results() const noexcept { return matches; }
    const Preset& preset(int position) const noexcept;
    int current() const;
    juce::String currentName() const;
    bool load(int position);
    bool step(int direction);
    bool random();
    Annotation annotation(int position) const;
    void setFavorite(int position, bool favorite);
    void setRating(int position, int rating);
    SaveResult save(const SaveRequest& request, bool overwrite);
    std::vector<std::string> subcategories(const juce::String& category) const;

    PresetFilter filter;

private:
    void annotate(int position, const Annotation& value);
    int userPresetNamed(const juce::String& name) const;

    Processor& processor;
    std::vector<int> matches;
    RandomPicker picker;
};
}
