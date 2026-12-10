#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>

namespace ASM
{
namespace Palette
{
inline const juce::Colour ink{0xff1c1e22};
inline const juce::Colour steelLight{0xffd9dde2};
inline const juce::Colour steelMid{0xff8d939b};
inline const juce::Colour well{0xff14161a};
inline const juce::Colour amber{0xffffb347};
inline const juce::Colour cyan{0xff38d9ff};
inline const juce::Colour magenta{0xffff4fa3};
inline const juce::Colour green{0xff7cffb2};
inline const juce::Colour bevelLight{0xfff2f4f7};
inline const juce::Colour bevelDark{0xff3a3e45};
inline const juce::Colour panelBase{150, 154, 160};
inline const juce::Colour darkBase{46, 49, 54};
inline const juce::Colour headerBase{178, 182, 188};
inline const std::array<juce::Colour, 8> series{juce::Colour{0xffffb347}, juce::Colour{0xffffd966},
                                                juce::Colour{0xffb8f26b}, juce::Colour{0xff5fe3c0},
                                                juce::Colour{0xff5bc8ff}, juce::Colour{0xff8f9bff},
                                                juce::Colour{0xffc58bff}, juce::Colour{0xffff8a8a}};
}

double contrastRatio(juce::Colour first, juce::Colour second);

enum class Icon
{
    previous,
    next,
    random,
    favorite,
    save,
    info,
    play
};

enum class Metal
{
    panel,
    dark,
    header
};

class ThemeAssets
{
public:
    ThemeAssets();

    const juce::Drawable& knobCap() const noexcept { return *cap; }
    const juce::Drawable& screw() const noexcept { return *screwHead; }
    const juce::Drawable& logo() const noexcept { return *mark; }
    const juce::Drawable& icon(Icon which) const noexcept { return *icons[static_cast<std::size_t>(which)]; }
    const juce::Image& texture(Metal which) const noexcept { return textures[static_cast<std::size_t>(which)]; }

private:
    std::unique_ptr<juce::Drawable> cap;
    std::unique_ptr<juce::Drawable> screwHead;
    std::unique_ptr<juce::Drawable> mark;
    std::array<std::unique_ptr<juce::Drawable>, 7> icons;
    std::array<juce::Image, 3> textures;
};

void fillMetal(juce::Graphics& graphics, juce::Rectangle<int> bounds, Metal metal);
void drawEdge(juce::Graphics& graphics, juce::Rectangle<int> bounds, bool sunken);
void drawWell(juce::Graphics& graphics, juce::Rectangle<int> bounds);
void drawPanel(juce::Graphics& graphics, juce::Rectangle<int> bounds, const juce::String& title);
void drawFocus(juce::Graphics& graphics, const juce::Component& component);

class Theme final : public juce::LookAndFeel_V4
{
public:
    Theme();

    void drawRotarySlider(juce::Graphics& graphics, int x, int y, int width, int height, float position,
                          float startAngle, float endAngle, juce::Slider& slider) override;
    void drawLinearSlider(juce::Graphics& graphics, int x, int y, int width, int height, float position,
                          float minimum, float maximum, juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;
    void drawComboBox(juce::Graphics& graphics, int width, int height, bool down, int buttonX, int buttonY,
                      int buttonWidth, int buttonHeight, juce::ComboBox& box) override;
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int height) override;
    void drawButtonBackground(juce::Graphics& graphics, juce::Button& button, const juce::Colour& colour,
                              bool highlighted, bool down) override;
    void drawToggleButton(juce::Graphics& graphics, juce::ToggleButton& button, bool highlighted,
                          bool down) override;

private:
    juce::SharedResourcePointer<ThemeAssets> assets;
};

class IconButton final : public juce::Button
{
public:
    IconButton(const juce::String& title, Icon which);

    void paintButton(juce::Graphics& graphics, bool highlighted, bool down) override;

private:
    juce::SharedResourcePointer<ThemeAssets> assets;
    Icon icon;
};
}
