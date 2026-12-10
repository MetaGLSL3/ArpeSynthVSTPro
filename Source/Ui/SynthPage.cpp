#include "Ui/Pages.h"

namespace ASM
{
namespace
{
constexpr int oscillatorWidth = 520;
constexpr int upperHeight = 270;
constexpr int lowerHeight = pageHeight - upperHeight;
constexpr int sourceWidth = pageWidth - 2 * oscillatorWidth;
constexpr int filterWidth = 300;
constexpr int envelopeWidth = 480;
constexpr int voiceWidth = pageWidth - 2 * filterWidth - envelopeWidth;
constexpr int margin = 8;
constexpr int top = 28;
constexpr int envelopeRow = 98;
constexpr int envelopeLabel = 56;
constexpr int envelopeKnob = 80;

using Entry = std::pair<const char*, const char*>;
}

Panel& Page::addPanel(const juce::String& title, juce::Rectangle<int> bounds)
{
    auto* panel = panels.add(new Panel(processor, title));
    addAndMakeVisible(panel);
    panel->setBounds(bounds);
    return *panel;
}

SynthPage::SynthPage(Processor& owner) : Page(owner)
{
    addOscillator("oscA.", "Oscillator A", 0);
    addOscillator("oscB.", "Oscillator B", oscillatorWidth);
    addSources();
    addFilter(0, 0);
    addFilter(1, filterWidth);
    addEnvelopes();
    addVoice();
}

void SynthPage::addOscillator(const juce::String& prefix, const juce::String& title, int x)
{
    auto& panel = addPanel(title, {x, 0, oscillatorWidth, upperHeight});
    panel.add(prefix + "on", "On", {margin, top, 60, rowHeight});
    panel.add(prefix + "table", "Table", {margin + 68, top, 220, rowHeight});
    panel.add(prefix + "warp", "Warp", {margin + 296, top, 140, rowHeight});

    constexpr std::array<Entry, 13> knobs{{{"wtPos", "Position"},
                                           {"warpAmt", "Warp Amt"},
                                           {"octave", "Octave"},
                                           {"semi", "Semi"},
                                           {"fine", "Fine"},
                                           {"level", "Level"},
                                           {"pan", "Pan"},
                                           {"unison", "Unison"},
                                           {"detune", "Detune"},
                                           {"spread", "Spread"},
                                           {"blend", "Blend"},
                                           {"phase", "Phase"},
                                           {"randPhase", "Random"}}};
    constexpr int perRow = 7;
    constexpr int firstRow = 66;
    constexpr int rowStep = 96;

    for (std::size_t index = 0; index < knobs.size(); ++index)
    {
        const int column = static_cast<int>(index) % perRow;
        const int row = static_cast<int>(index) / perRow;
        panel.add(prefix + knobs[index].first, knobs[index].second,
                  {margin + column * knobWidth, firstRow + row * rowStep, knobWidth, knobHeight});
    }
}

void SynthPage::addSources()
{
    constexpr int height = upperHeight / 2;
    constexpr int knobTop = 56;
    constexpr int knobSize = 74;
    auto& sub = addPanel("Sub", {2 * oscillatorWidth, 0, sourceWidth, height});
    sub.add("sub.on", "On", {margin, top, 52, rowHeight - 4});
    sub.add("sub.shape", "Shape", {margin + 58, top, 94, rowHeight - 4});
    sub.add("sub.direct", "Direct", {margin + 158, top, 66, rowHeight - 4});
    sub.add("sub.octave", "Octave", {40, knobTop, knobWidth, knobSize});
    sub.add("sub.level", "Level", {128, knobTop, knobWidth, knobSize});

    auto& noise = addPanel("Noise", {2 * oscillatorWidth, height, sourceWidth, upperHeight - height});
    noise.add("noise.on", "On", {margin, top, 52, rowHeight - 4});
    noise.add("noise.type", "Type", {margin + 58, top, 94, rowHeight - 4});
    noise.add("noise.level", "Level", {40, knobTop, knobWidth, knobSize});
    noise.add("noise.tone", "Tone", {128, knobTop, knobWidth, knobSize});
}

void SynthPage::addFilter(int which, int x)
{
    const juce::String prefix = "flt" + juce::String(which + 1) + ".";
    auto& panel = addPanel("Filter " + juce::String(which + 1), {x, upperHeight, filterWidth, lowerHeight});
    panel.add(prefix + "on", "On", {margin, top, 60, rowHeight});
    panel.add(prefix + "type", "Type", {margin + 68, top, 150, rowHeight});

    constexpr std::array<Entry, 5> knobs{
        {{"cutoff", "Cutoff"}, {"reso", "Resonance"}, {"drive", "Drive"}, {"keytrack", "Key Track"}, {"mix", "Mix"}}};
    constexpr int perRow = 3;
    constexpr int cell = 94;

    for (std::size_t index = 0; index < knobs.size(); ++index)
    {
        const int column = static_cast<int>(index) % perRow;
        const int row = static_cast<int>(index) / perRow;
        panel.add(prefix + knobs[index].first, knobs[index].second, {margin + column * cell, 68 + row * 104, cell, 92});
    }

    if (which == 0)
    {
        panel.addText("Routing", {margin, 284, 80, rowHeight});
        panel.add("flt.routing", "Routing", {margin + 88, 284, 130, rowHeight});
    }
}

void SynthPage::addEnvelopes()
{
    auto& panel = addPanel("Envelopes", {2 * filterWidth, upperHeight, envelopeWidth, lowerHeight});
    constexpr std::array<Entry, 5> knobs{
        {{"a", "Attack"}, {"d", "Decay"}, {"s", "Sustain"}, {"r", "Release"}, {"curve", "Curve"}}};

    for (int which = 0; which < envelopeCount; ++which)
    {
        const int y = top + which * envelopeRow;
        const juce::String number(which + 1);
        panel.addText(which == 0 ? juce::String("Amp") : "Env " + number, {margin, y + 26, envelopeLabel, rowHeight});

        for (std::size_t index = 0; index < knobs.size(); ++index)
            panel.add("env" + number + "." + knobs[index].first, knobs[index].second,
                      {margin + envelopeLabel + static_cast<int>(index) * envelopeKnob, y, envelopeKnob, knobHeight});
    }
}

void SynthPage::addVoice()
{
    auto& panel = addPanel("Voice", {2 * filterWidth + envelopeWidth, upperHeight, voiceWidth, lowerHeight});
    constexpr int left = 20;
    constexpr int second = 108;
    panel.add("master.mode", "Mode", {left, top + 4, voiceWidth - 2 * left, rowHeight});
    panel.add("master.poly", "Voices", {left, 74, knobWidth, knobHeight});
    panel.add("master.glide", "Glide", {second, 74, knobWidth, knobHeight});
    panel.add("master.bend", "Bend", {left, 176, knobWidth, knobHeight});
}
}
