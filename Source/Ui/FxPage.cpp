#include "Ui/Pages.h"

namespace ASM
{
namespace
{
constexpr int panelWidth = pageWidth / 4;
constexpr int left = 20;
constexpr int top = 36;
constexpr int comboTop = 72;
constexpr int comboWidth = panelWidth - 2 * left;
constexpr int knobTop = 150;
constexpr int knobStep = 110;
constexpr int columnStep = 100;
constexpr int perRow = 3;

struct Entry
{
    const char* id;
    const char* caption;
};

juce::Rectangle<int> knobBounds(int index)
{
    return {left + (index % perRow) * columnStep, knobTop + (index / perRow) * knobStep, knobWidth + 8,
            knobHeight + 10};
}

void addKnobs(Panel& panel, const juce::String& prefix, std::initializer_list<Entry> knobs)
{
    int index = 0;

    for (const auto& knob : knobs)
        panel.add(prefix + knob.id, knob.caption, knobBounds(index++));
}
}

FxPage::FxPage(Processor& owner) : Page(owner)
{
    addDistortion();
    addChorus();
    addDelay();
    addReverb();
}

void FxPage::addDistortion()
{
    auto& panel = addPanel("Distortion", {0, 0, panelWidth, pageHeight});
    panel.add("dist.on", "On", {left, top, 90, rowHeight});
    panel.add("dist.mode", "Mode", {left, comboTop, comboWidth, rowHeight});
    addKnobs(panel, "dist.", {{"drive", "Drive"}, {"tone", "Tone"}, {"mix", "Mix"}});
}

void FxPage::addChorus()
{
    auto& panel = addPanel("Chorus", {panelWidth, 0, panelWidth, pageHeight});
    panel.add("chorus.on", "On", {left, top, 90, rowHeight});
    panel.add("chorus.mode", "Mode", {left, comboTop, comboWidth, rowHeight});
    addKnobs(panel, "chorus.",
             {{"rate", "Rate"}, {"depth", "Depth"}, {"feedback", "Feedback"}, {"width", "Width"}, {"mix", "Mix"}});
}

void FxPage::addDelay()
{
    auto& panel = addPanel("Delay", {2 * panelWidth, 0, panelWidth, pageHeight});
    panel.add("delay.on", "On", {left, top, 70, rowHeight});
    panel.add("delay.sync", "Sync", {left + 78, top, 80, rowHeight});
    panel.add("delay.pingpong", "Ping Pong", {left + 166, top, 114, rowHeight});
    panel.add("delay.div", "Division", {left, comboTop, comboWidth, rowHeight});
    addKnobs(panel, "delay.",
             {{"time", "Time ms"}, {"feedback", "Feedback"}, {"lowcut", "Low Cut"}, {"highcut", "High Cut"},
              {"mix", "Mix"}});
}

void FxPage::addReverb()
{
    auto& panel = addPanel("Reverb", {3 * panelWidth, 0, panelWidth, pageHeight});
    panel.add("reverb.on", "On", {left, top, 90, rowHeight});
    addKnobs(panel, "reverb.",
             {{"size", "Size"}, {"damping", "Damping"}, {"predelay", "Pre-delay"}, {"width", "Width"}, {"mix", "Mix"}});
}
}
