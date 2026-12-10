#include "Ui/ViewPage.h"

namespace ASM
{
namespace
{
constexpr int margin = 8;
constexpr int captionTop = 28;
constexpr int captionHeight = 20;
constexpr int canvasTop = captionTop + captionHeight;
constexpr float captionFont = 13.0f;
}

ViewPage::ViewPage(Processor& owner) : Page(owner)
{
    addAndMakeVisible(canvas);
    canvas.setBounds(margin, canvasTop, pageWidth - 2 * margin, pageHeight - canvasTop - margin);
    refresh({});
}

void ViewPage::paint(juce::Graphics& graphics)
{
    drawPanel(graphics, getLocalBounds(), "Wavetables and Output");
    graphics.setColour(Palette::ink);
    graphics.setFont(juce::FontOptions(captionFont, juce::Font::bold));
    graphics.drawText("Oscillator A", 0, captionTop, pageWidth / 2, captionHeight, juce::Justification::centred);
    graphics.drawText("Oscillator B", pageWidth / 2, captionTop, pageWidth / 2, captionHeight,
                      juce::Justification::centred);
}

void ViewPage::refresh(const UiSnapshot& snapshot)
{
    const auto patch = processor.currentPatch();
    VisualState state;
    state.snapshot = snapshot;

    for (int which = 0; which < oscillatorCount; ++which)
    {
        const auto position = static_cast<std::size_t>(which);
        state.tables[position] = patch.integer(Index::oscillator(which, Field::oscTable));
        state.enabled[position] = patch.enabled(Index::oscillator(which, Field::oscOn));
        state.positions[position] = snapshot.status.voices > 0 ? snapshot.status.wavetablePosition[position]
                                                               : patch.get(Index::oscillator(which, Field::oscWtPos));
    }

    canvas.update(state);
}
}
