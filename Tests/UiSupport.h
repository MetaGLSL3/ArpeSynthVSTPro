#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace TestSupport
{
inline juce::Image snapshot(juce::Component& component, const juce::String& name)
{
    const auto image = component.createComponentSnapshot(component.getLocalBounds(), false);
    const juce::File folder{juce::String(ASM_SNAPSHOT_DIR)};
    folder.createDirectory();
    const auto file = folder.getChildFile(name + ".png");
    file.deleteFile();
    juce::FileOutputStream stream(file);
    juce::PNGImageFormat().writeImageToStream(image, stream);
    return image;
}
}
