#pragma once

#include "Core/Library/PresetIndex.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace ASM
{
class UserLibrary
{
public:
    explicit UserLibrary(juce::File root);

    static juce::File defaultRoot();

    juce::File presetFolder() const;
    juce::File annotationFile() const;
    std::vector<Preset> loadPresets() const;
    bool savePreset(const Preset& preset) const;
    void loadAnnotations();
    bool setAnnotation(const std::string& id, const Annotation& annotation);
    const Annotations& annotations() const noexcept { return entries; }

private:
    bool saveAnnotations() const;

    juce::File folder;
    Annotations entries;
};
}
