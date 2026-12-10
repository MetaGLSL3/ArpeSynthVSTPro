#include "Ui/Theme.h"
#include "UiSupport.h"

#include <catch2/catch_test_macros.hpp>

namespace
{
class Showcase final : public juce::Component
{
public:
    Showcase()
    {
        setLookAndFeel(&theme);
        knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        knob.setRange(0.0, 1.0);
        knob.setValue(0.65);
        fader.setSliderStyle(juce::Slider::LinearVertical);
        fader.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        fader.setRange(0.0, 1.0);
        fader.setValue(0.4);
        bar.setSliderStyle(juce::Slider::LinearHorizontal);
        bar.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        bar.setRange(-1.0, 1.0);
        bar.setValue(0.5);
        combo.addItem("Basic Shapes", 1);
        combo.setSelectedId(1);
        toggle.setToggleState(true, juce::dontSendNotification);
        editor.setText("Search");
        int x = 20;

        for (juce::Component* child : std::initializer_list<juce::Component*>{&knob, &fader, &bar, &combo, &toggle,
                                                                             &button, &icon, &editor})
        {
            addAndMakeVisible(child);
            child->setBounds(x, 50, child == &fader ? 30 : 100, child == &combo || child == &button ? 26 : 70);
            x += child->getWidth() + 16;
        }

        icon.setSize(32, 32);
        editor.setSize(100, 26);
        setSize(x, 150);
    }

    ~Showcase() override { setLookAndFeel(nullptr); }

    void paint(juce::Graphics& graphics) override { ASM::drawPanel(graphics, getLocalBounds(), "Controls"); }

private:
    ASM::Theme theme;
    juce::Slider knob;
    juce::Slider fader;
    juce::Slider bar;
    juce::ComboBox combo;
    juce::ToggleButton toggle{"On"};
    juce::TextButton button{"Save"};
    ASM::IconButton icon{"Next preset", ASM::Icon::next};
    juce::TextEditor editor;
};
}

TEST_CASE("Text colours keep enough contrast", "[theme]")
{
    using namespace ASM::Palette;

    for (const auto& background : {panelBase, headerBase, steelLight, bevelLight, amber, steelMid})
        CHECK(ASM::contrastRatio(ink, background) >= 4.5);

    for (const auto& background : {well, darkBase})
        for (const auto& foreground : {steelLight, amber, cyan, green})
            CHECK(ASM::contrastRatio(foreground, background) >= 4.5);

    CHECK(ASM::contrastRatio(magenta, well) >= 4.5);

    for (const auto& foreground : series)
        CHECK(ASM::contrastRatio(foreground, well) >= 4.5);
}

TEST_CASE("Styled controls are rendered for inspection", "[theme]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    Showcase showcase;
    const auto image = TestSupport::snapshot(showcase, "controls");
    CHECK(image.getWidth() == showcase.getWidth());
}

TEST_CASE("Theme assets decode", "[theme]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    const ASM::ThemeAssets assets;

    for (const auto metal : {ASM::Metal::panel, ASM::Metal::dark, ASM::Metal::header})
        CHECK(assets.texture(metal).getWidth() == 512);

    CHECK(assets.logo().getDrawableBounds().getWidth() > 100.0f);
}
