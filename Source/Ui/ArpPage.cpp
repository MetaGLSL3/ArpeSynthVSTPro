#include "Ui/Pages.h"

namespace ASM
{
namespace
{
constexpr int controlsHeight = 150;
constexpr int stepLeft = 8;
constexpr int stepWidth = 79;
constexpr int faderTop = 90;
constexpr int faderHeight = 300;
}

ArpPage::ArpPage(Processor& owner) : Page(owner)
{
    addControls();
    addSteps();
}

void ArpPage::addControls()
{
    auto& panel = addPanel("Arpeggiator", {0, 0, pageWidth, controlsHeight});
    panel.add("arp.on", "On", {20, 44, 90, rowHeight});
    panel.add("arp.latch", "Latch", {20, 84, 90, rowHeight});
    panel.addText("Mode", {130, 36, 160, labelHeight});
    panel.add("arp.mode", "Mode", {130, 56, 160, rowHeight});
    panel.addText("Division", {310, 36, 160, labelHeight});
    panel.add("arp.div", "Division", {310, 56, 160, rowHeight});

    constexpr std::array<std::pair<const char*, const char*>, 5> knobs{
        {{"gate", "Gate"}, {"octaves", "Octaves"}, {"swing", "Swing"}, {"length", "Steps"}, {"tempo", "Tempo"}}};

    for (std::size_t index = 0; index < knobs.size(); ++index)
        panel.add(juce::String("arp.") + knobs[index].first, knobs[index].second,
                  {520 + static_cast<int>(index) * 100, 36, knobWidth + 8, knobHeight + 8});
}

void ArpPage::addSteps()
{
    auto& panel = addPanel("Steps", {0, controlsHeight, pageWidth, pageHeight - controlsHeight});

    for (int which = 0; which < arpStepCount; ++which)
    {
        const juce::String number(which + 1);
        const juce::String prefix = "arp.step" + number + ".";
        const int x = stepLeft + which * stepWidth;
        numbers[static_cast<std::size_t>(which)] = &panel.addText(number, {x + 8, 28, stepWidth - 16, 20});
        panel.add(prefix + "on", "On", {x + 10, 54, stepWidth - 20, rowHeight});
        panel.add(prefix + "vel", {}, {x + 20, faderTop, stepWidth - 40, faderHeight}, ControlStyle::verticalFader);
        panel.add(prefix + "tie", "Tie", {x + 10, faderTop + faderHeight + 12, stepWidth - 20, rowHeight});
    }
}

void ArpPage::refresh(const UiSnapshot& snapshot)
{
    if (snapshot.status.arpStep == shownStep)
        return;

    shownStep = snapshot.status.arpStep;

    for (int which = 0; which < arpStepCount; ++which)
        numbers[static_cast<std::size_t>(which)]->setColour(
            juce::Label::backgroundColourId, which == shownStep ? Palette::amber : juce::Colour());
}
}
