#include "Ui/Editor.h"

namespace ASM
{
namespace
{
const juce::Colour background{0xff14161a};
}

Editor::Editor(juce::AudioProcessor& owner) : juce::AudioProcessorEditor(owner)
{
    setSize(referenceWidth, referenceHeight);
}

void Editor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(background);
}
}
