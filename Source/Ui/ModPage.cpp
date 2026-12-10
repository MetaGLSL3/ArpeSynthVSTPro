#include "Ui/Pages.h"

#include <cmath>

namespace ASM
{
namespace
{
constexpr int lfoWidth = 320;
constexpr int lfoHeight = pageHeight / 2;
constexpr int matrixLeft = 2 * lfoWidth;
constexpr int matrixWidth = 520;
constexpr int macroLeft = matrixLeft + matrixWidth;
constexpr int slotTop = 28;
constexpr int slotStep = 35;
constexpr int previewCycles = 2;
constexpr std::uint64_t previewSeed = 7;
constexpr float markerSize = 7.0f;
constexpr float visibleChange = 0.01f;
}

LfoPreview::LfoPreview(Processor& owner, int which) : processor(owner), number(which)
{
    setTitle("LFO " + juce::String(which + 1) + " shape");
    setInterceptsMouseClicks(false, false);
}

int LfoPreview::currentShape() const noexcept
{
    return processor.currentPatch().integer(Index::lfo(number, Field::lfoShapeField));
}

void LfoPreview::update(float value)
{
    const int current = currentShape();

    if (current != shape || std::abs(value - level) > visibleChange)
    {
        shape = current;
        level = value;
        repaint();
    }
}

void LfoPreview::paint(juce::Graphics& graphics)
{
    drawWell(graphics, getLocalBounds());
    const auto area = getLocalBounds().toFloat().reduced(6.0f);
    const auto wave = static_cast<LfoShape>(currentShape());
    const int width = static_cast<int>(area.getWidth());
    juce::Path path;

    for (int x = 0; x <= width; ++x)
    {
        const double cycles = previewCycles * static_cast<double>(x) / width;
        const float value = lfoValue(wave, cycles, previewSeed);
        const juce::Point<float> point(area.getX() + static_cast<float>(x),
                                       area.getCentreY() - value * area.getHeight() * 0.5f);

        if (x == 0)
            path.startNewSubPath(point);
        else
            path.lineTo(point);
    }

    graphics.setColour(Palette::series[static_cast<std::size_t>(number)]);
    graphics.strokePath(path, juce::PathStrokeType(1.8f));
    graphics.setColour(Palette::amber);
    graphics.fillEllipse(juce::Rectangle<float>(markerSize, markerSize)
                             .withCentre({area.getRight(), area.getCentreY() - level * area.getHeight() * 0.5f}));
}

ModPage::ModPage(Processor& owner) : Page(owner)
{
    for (int which = 0; which < lfoCount; ++which)
        addLfo(which, {(which % 2) * lfoWidth, (which / 2) * lfoHeight, lfoWidth, lfoHeight});

    addMatrix();
    addMacros();
}

void ModPage::addLfo(int which, juce::Rectangle<int> bounds)
{
    const juce::String number(which + 1);
    const juce::String prefix = "lfo" + number + ".";
    auto& panel = addPanel("LFO " + number, bounds);
    auto* preview = previews.add(new LfoPreview(processor, which));
    panel.addAndMakeVisible(preview);
    preview->setBounds(12, 28, lfoWidth - 24, 90);
    panel.add(prefix + "shape", "Shape", {12, 126, 170, rowHeight});
    panel.add(prefix + "mode", "Mode", {190, 126, 118, rowHeight});
    panel.add(prefix + "sync", "Sync", {12, 160, 80, rowHeight});
    panel.add(prefix + "div", "Division", {100, 160, 130, rowHeight});
    panel.add(prefix + "rate", "Rate", {40, 198, knobWidth, knobHeight});
    panel.add(prefix + "phase", "Phase", {124, 198, knobWidth, knobHeight});
    panel.add(prefix + "delay", "Delay", {208, 198, knobWidth, knobHeight});
}

void ModPage::addMatrix()
{
    auto& panel = addPanel("Modulation Matrix", {matrixLeft, 0, matrixWidth, pageHeight});

    for (int which = 0; which < modSlotCount; ++which)
    {
        const juce::String number(which + 1);
        const juce::String prefix = "mod" + number + ".";
        const int y = slotTop + which * slotStep;
        panel.addText(number, {8, y, 28, rowHeight});
        panel.add(prefix + "src", "Source", {38, y, 140, rowHeight});
        panel.add(prefix + "dst", "Destination", {186, y, 180, rowHeight});
        panel.add(prefix + "amt", {}, {374, y, 136, rowHeight}, ControlStyle::horizontalFader);
    }
}

void ModPage::addMacros()
{
    constexpr int width = pageWidth - macroLeft;
    auto& panel = addPanel("Macros", {macroLeft, 0, width, pageHeight});

    for (int which = 0; which < macroCount; ++which)
    {
        const juce::String number(which + 1);
        panel.add("macro" + number, "Macro " + number,
                  {(width - knobWidth) / 2, 48 + which * 130, knobWidth, knobHeight});
    }
}

void ModPage::refresh(const UiSnapshot& snapshot)
{
    for (int which = 0; which < previews.size(); ++which)
        previews[which]->update(snapshot.status.lfo[static_cast<std::size_t>(which)]);
}
}
