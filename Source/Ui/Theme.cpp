#include "Ui/Theme.h"

#include "BinaryData.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr float corner = 4.0f;
constexpr float arcThickness = 3.5f;
constexpr float capShare = 0.78f;
constexpr float pointerInner = 0.35f;
constexpr float pointerOuter = 0.78f;
constexpr float pointerThickness = 2.5f;
constexpr float thumbThickness = 10.0f;
constexpr float trackThickness = 6.0f;
constexpr int screwSize = 11;
constexpr int screwInset = 4;
constexpr int titleHeight = 22;
constexpr float titleFont = 14.0f;
constexpr float controlFont = 13.0f;
constexpr int ledSize = 9;
constexpr int chevronWidth = 18;
constexpr int iconInset = 6;

std::unique_ptr<juce::Drawable> drawable(const char* data, int size)
{
    return juce::Drawable::createFromImageData(data, static_cast<std::size_t>(size));
}

double luminance(juce::Colour colour)
{
    const auto linear = [](float channel)
    {
        const double value = channel;
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };

    return 0.2126 * linear(colour.getFloatRed()) + 0.7152 * linear(colour.getFloatGreen())
           + 0.0722 * linear(colour.getFloatBlue());
}
}

double contrastRatio(juce::Colour first, juce::Colour second)
{
    const double one = luminance(first) + 0.05;
    const double other = luminance(second) + 0.05;
    return std::max(one, other) / std::min(one, other);
}

ThemeAssets::ThemeAssets()
    : cap(drawable(ASMAssets::knob_cap_svg, ASMAssets::knob_cap_svgSize)),
      screwHead(drawable(ASMAssets::screw_svg, ASMAssets::screw_svgSize)),
      mark(drawable(ASMAssets::logo_svg, ASMAssets::logo_svgSize)),
      icons{drawable(ASMAssets::icon_previous_svg, ASMAssets::icon_previous_svgSize),
            drawable(ASMAssets::icon_next_svg, ASMAssets::icon_next_svgSize),
            drawable(ASMAssets::icon_random_svg, ASMAssets::icon_random_svgSize),
            drawable(ASMAssets::icon_favorite_svg, ASMAssets::icon_favorite_svgSize),
            drawable(ASMAssets::icon_save_svg, ASMAssets::icon_save_svgSize),
            drawable(ASMAssets::icon_info_svg, ASMAssets::icon_info_svgSize),
            drawable(ASMAssets::icon_play_svg, ASMAssets::icon_play_svgSize)},
      textures{juce::ImageFileFormat::loadFrom(ASMAssets::metal_panel_png,
                                               static_cast<std::size_t>(ASMAssets::metal_panel_pngSize)),
               juce::ImageFileFormat::loadFrom(ASMAssets::metal_dark_png,
                                               static_cast<std::size_t>(ASMAssets::metal_dark_pngSize)),
               juce::ImageFileFormat::loadFrom(ASMAssets::metal_header_png,
                                               static_cast<std::size_t>(ASMAssets::metal_header_pngSize))}
{
}

void fillMetal(juce::Graphics& graphics, juce::Rectangle<int> bounds, Metal metal)
{
    const juce::SharedResourcePointer<ThemeAssets> assets;
    const juce::Graphics::ScopedSaveState state(graphics);
    graphics.setTiledImageFill(assets->texture(metal), bounds.getX(), bounds.getY(), 1.0f);
    graphics.fillRect(bounds);
}

void drawEdge(juce::Graphics& graphics, juce::Rectangle<int> bounds, bool sunken)
{
    graphics.setColour(sunken ? Palette::bevelDark : Palette::bevelLight);
    graphics.fillRect(bounds.withHeight(1));
    graphics.fillRect(bounds.withWidth(1));
    graphics.setColour(sunken ? Palette::bevelLight : Palette::bevelDark);
    graphics.fillRect(bounds.withTop(bounds.getBottom() - 1));
    graphics.fillRect(bounds.withLeft(bounds.getRight() - 1));
}

void drawWell(juce::Graphics& graphics, juce::Rectangle<int> bounds)
{
    graphics.setColour(Palette::well);
    graphics.fillRect(bounds);
    drawEdge(graphics, bounds, true);
}

void drawPanel(juce::Graphics& graphics, juce::Rectangle<int> bounds, const juce::String& title)
{
    const juce::SharedResourcePointer<ThemeAssets> assets;
    fillMetal(graphics, bounds, Metal::panel);
    drawEdge(graphics, bounds, false);
    const auto inner = bounds.reduced(screwInset);

    for (const int x : {inner.getX(), inner.getRight() - screwSize})
        for (const int y : {inner.getY(), inner.getBottom() - screwSize})
            assets->screw().drawWithin(graphics, juce::Rectangle<int>(x, y, screwSize, screwSize).toFloat(),
                                       juce::RectanglePlacement::centred, 1.0f);

    graphics.setColour(Palette::ink);
    graphics.setFont(juce::FontOptions(titleFont, juce::Font::bold));
    graphics.drawText(title, bounds.withHeight(titleHeight).reduced(screwSize + screwInset * 2, 0),
                      juce::Justification::centredLeft);
}

void drawFocus(juce::Graphics& graphics, const juce::Component& component)
{
    if (!component.hasKeyboardFocus(true))
        return;

    graphics.setColour(Palette::cyan);
    graphics.drawRoundedRectangle(component.getLocalBounds().toFloat().reduced(0.5f), corner, 1.5f);
}

Theme::Theme()
{
    setColour(juce::Label::textColourId, Palette::ink);
    setColour(juce::ComboBox::textColourId, Palette::steelLight);
    setColour(juce::PopupMenu::backgroundColourId, Palette::well);
    setColour(juce::PopupMenu::textColourId, Palette::steelLight);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::amber);
    setColour(juce::PopupMenu::highlightedTextColourId, Palette::ink);
    setColour(juce::TextButton::textColourOffId, Palette::ink);
    setColour(juce::TextButton::textColourOnId, Palette::ink);
    setColour(juce::ToggleButton::textColourId, Palette::ink);
    setColour(juce::TextEditor::backgroundColourId, Palette::well);
    setColour(juce::TextEditor::textColourId, Palette::steelLight);
    setColour(juce::TextEditor::outlineColourId, Palette::bevelDark);
    setColour(juce::TextEditor::focusedOutlineColourId, Palette::cyan);
    setColour(juce::TextEditor::highlightColourId, Palette::amber);
    setColour(juce::TextEditor::highlightedTextColourId, Palette::ink);
    setColour(juce::CaretComponent::caretColourId, Palette::amber);
    setColour(juce::ListBox::backgroundColourId, Palette::well);
    setColour(juce::ListBox::textColourId, Palette::steelLight);
    setColour(juce::ScrollBar::thumbColourId, Palette::steelMid);
    setColour(juce::TooltipWindow::backgroundColourId, Palette::well);
    setColour(juce::TooltipWindow::textColourId, Palette::steelLight);
    setColour(juce::TooltipWindow::outlineColourId, Palette::amber);
    setColour(juce::BubbleComponent::backgroundColourId, Palette::well);
    setColour(juce::BubbleComponent::outlineColourId, Palette::amber);
    setColour(juce::Slider::textBoxTextColourId, Palette::ink);
}

void Theme::drawRotarySlider(juce::Graphics& graphics, int x, int y, int width, int height, float position,
                             float startAngle, float endAngle, juce::Slider& slider)
{
    const auto area = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(arcThickness);
    const float radius = std::min(area.getWidth(), area.getHeight()) * 0.5f;
    const auto centre = area.getCentre();
    const float angle = startAngle + position * (endAngle - startAngle);
    const auto stroke = juce::PathStrokeType(arcThickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    graphics.setColour(Palette::well);
    graphics.strokePath(track, stroke);

    juce::Path value;
    value.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
    graphics.setColour(slider.isEnabled() ? Palette::amber : Palette::steelMid);
    graphics.strokePath(value, stroke);

    const float cap = radius * capShare;
    assets->knobCap().drawWithin(graphics, juce::Rectangle<float>(cap * 2.0f, cap * 2.0f).withCentre(centre),
                                 juce::RectanglePlacement::centred, 1.0f);

    const juce::Point<float> direction(std::sin(angle), -std::cos(angle));
    graphics.setColour(Palette::ink);
    graphics.drawLine({centre + direction * (cap * pointerInner), centre + direction * (cap * pointerOuter)},
                      pointerThickness);
    drawFocus(graphics, slider);
}

void Theme::drawLinearSlider(juce::Graphics& graphics, int x, int y, int width, int height, float position, float,
                             float, juce::Slider::SliderStyle style, juce::Slider& slider)
{
    const auto area = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), static_cast<float>(width),
                                             static_cast<float>(height));
    const bool vertical = style == juce::Slider::LinearVertical;
    const auto track = vertical ? area.withSizeKeepingCentre(trackThickness, area.getHeight())
                                : area.withSizeKeepingCentre(area.getWidth(), trackThickness);
    graphics.setColour(Palette::well);
    graphics.fillRoundedRectangle(track, corner * 0.5f);

    const bool bipolar = slider.getMinimum() < 0.0;
    const float origin = bipolar ? static_cast<float>(slider.getPositionOfValue(0.0))
                                 : (vertical ? area.getBottom() : area.getX());
    const auto filled = vertical
                            ? track.withTop(std::min(origin, position)).withBottom(std::max(origin, position))
                            : track.withLeft(std::min(origin, position)).withRight(std::max(origin, position));
    graphics.setColour(Palette::amber);
    graphics.fillRect(filled);

    const auto thumb = vertical ? juce::Rectangle<float>(area.getWidth() * 0.8f, thumbThickness)
                                      .withCentre({area.getCentreX(), position})
                                : juce::Rectangle<float>(thumbThickness, area.getHeight() * 0.8f)
                                      .withCentre({position, area.getCentreY()});
    graphics.setColour(Palette::steelLight);
    graphics.fillRoundedRectangle(thumb, corner * 0.5f);
    graphics.setColour(Palette::bevelDark);
    graphics.drawRoundedRectangle(thumb, corner * 0.5f, 1.0f);
    drawFocus(graphics, slider);
}

void Theme::drawComboBox(juce::Graphics& graphics, int width, int height, bool, int, int, int, int,
                         juce::ComboBox& box)
{
    drawWell(graphics, {0, 0, width, height});
    const auto arrow = juce::Rectangle<int>(width - chevronWidth, 0, chevronWidth, height).toFloat();
    juce::Path chevron;
    chevron.startNewSubPath(arrow.getCentreX() - 4.0f, arrow.getCentreY() - 2.0f);
    chevron.lineTo(arrow.getCentreX(), arrow.getCentreY() + 2.5f);
    chevron.lineTo(arrow.getCentreX() + 4.0f, arrow.getCentreY() - 2.0f);
    graphics.setColour(Palette::amber);
    graphics.strokePath(chevron, juce::PathStrokeType(1.8f));
    drawFocus(graphics, box);
}

void Theme::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(1, 1, box.getWidth() - chevronWidth, box.getHeight() - 2);
    label.setFont(getComboBoxFont(box));
    label.setMinimumHorizontalScale(0.7f);
}

juce::Font Theme::getComboBoxFont(juce::ComboBox&)
{
    return juce::FontOptions(controlFont);
}

juce::Font Theme::getTextButtonFont(juce::TextButton&, int)
{
    return juce::FontOptions(controlFont, juce::Font::bold);
}

void Theme::drawButtonBackground(juce::Graphics& graphics, juce::Button& button, const juce::Colour&,
                                 bool highlighted, bool down)
{
    const bool pressed = down || button.getToggleState();
    auto bounds = button.getLocalBounds();

    if (pressed)
        bounds = bounds.withTrimmedTop(1).withTrimmedLeft(1);

    graphics.setColour(button.getToggleState() ? Palette::amber
                                               : (highlighted ? Palette::bevelLight : Palette::steelLight));
    graphics.fillRect(bounds);
    drawEdge(graphics, bounds, pressed);
    drawFocus(graphics, button);
}

void Theme::drawToggleButton(juce::Graphics& graphics, juce::ToggleButton& button, bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds();

    if (down)
        bounds = bounds.withTrimmedTop(1).withTrimmedLeft(1);

    graphics.setColour(highlighted ? Palette::bevelLight : Palette::steelLight);
    graphics.fillRect(bounds);
    drawEdge(graphics, bounds, down);

    auto content = bounds.reduced(4, 0);
    const auto led = content.removeFromLeft(ledSize).withSizeKeepingCentre(ledSize, ledSize).toFloat();
    graphics.setColour(button.getToggleState() ? Palette::amber : Palette::well);
    graphics.fillEllipse(led);
    graphics.setColour(Palette::bevelDark);
    graphics.drawEllipse(led, 1.0f);

    graphics.setColour(Palette::ink);
    graphics.setFont(juce::FontOptions(controlFont, juce::Font::bold));
    graphics.drawFittedText(button.getButtonText(), content.withTrimmedLeft(3), juce::Justification::centred, 1);
    drawFocus(graphics, button);
}

IconButton::IconButton(const juce::String& title, Icon which) : juce::Button(title), icon(which)
{
    setTitle(title);
    setTooltip(title);
}

void IconButton::paintButton(juce::Graphics& graphics, bool highlighted, bool down)
{
    getLookAndFeel().drawButtonBackground(graphics, *this, {}, highlighted, down);
    assets->icon(icon).drawWithin(graphics, getLocalBounds().reduced(iconInset).toFloat(),
                                  juce::RectanglePlacement::centred, isEnabled() ? 1.0f : 0.35f);
}
}
