#include "Ui/Header.h"

#include "Core/Product.h"

#include <cmath>

namespace ASM
{
namespace
{
constexpr int buttonSize = 40;
constexpr int buttonTop = 12;
constexpr int buttonLeft = 640;
constexpr int buttonStep = 46;
constexpr int titleLeft = 66;
constexpr int titleWidth = 190;
constexpr float titleFont = 18.0f;
constexpr float nameFont = 17.0f;
constexpr float lowestDecibels = -48.0f;
constexpr float warningDecibels = -3.0f;
}

Meter::Meter()
{
    setTitle("Output level");
    setInterceptsMouseClicks(false, false);
}

void Meter::update(float peak)
{
    if (std::abs(peak - shown) > 0.001f)
    {
        shown = peak;
        repaint();
    }
}

void Meter::paint(juce::Graphics& graphics)
{
    drawWell(graphics, getLocalBounds());
    const float decibels = juce::Decibels::gainToDecibels(shown, lowestDecibels);
    const float share = juce::jlimit(0.0f, 1.0f, 1.0f - decibels / lowestDecibels);
    const auto area = getLocalBounds().reduced(2);
    graphics.setColour(decibels > warningDecibels ? Palette::magenta : Palette::green);
    graphics.fillRect(area.withWidth(juce::roundToInt(share * static_cast<float>(area.getWidth()))));
}

Header::LogoButton::LogoButton() : juce::Button("About")
{
    setTitle("About");
    setTooltip("About");
}

void Header::LogoButton::paintButton(juce::Graphics& graphics, bool, bool down)
{
    const auto area = getLocalBounds().toFloat().reduced(down ? 2.0f : 1.0f);
    assets->logo().drawWithin(graphics, area, juce::RectanglePlacement::centred, 1.0f);
    drawFocus(graphics, *this);
}

Header::Header(Processor& processor, BrowserModel& browser)
    : model(browser),
      volume(processor, "master.volume", "Volume"),
      tempo(processor, "arp.tempo", "Tempo")
{
    for (juce::Component* child : std::initializer_list<juce::Component*>{&logo, &name, &previous, &next, &random,
                                                                         &favorite, &save, &volume, &meter, &panic})
        addAndMakeVisible(child);

    addChildComponent(tempo);
    tempo.setVisible(processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone);

    logo.setBounds(10, 8, 48, 48);
    name.setBounds(titleLeft + titleWidth, buttonTop, buttonLeft - titleLeft - titleWidth - 12, buttonSize);
    name.setJustificationType(juce::Justification::centred);
    name.setColour(juce::Label::textColourId, Palette::amber);
    name.setColour(juce::Label::backgroundColourId, Palette::well);
    name.setFont(juce::FontOptions(nameFont, juce::Font::bold));
    name.setTitle("Preset name");
    int x = buttonLeft;

    for (juce::Button* button : std::initializer_list<juce::Button*>{&previous, &next, &random, &favorite, &save})
    {
        button->setBounds(x, buttonTop, buttonSize, buttonSize);
        x += buttonStep;
    }

    volume.setBounds(880, 4, 60, 56);
    tempo.setBounds(950, 4, 60, 56);
    panic.setBounds(1020, buttonTop, 70, buttonSize);
    meter.setBounds(1102, 24, 166, 16);
    panic.setTitle("Panic");
    panic.setTooltip("Stop every sound");
    panic.onClick = [this] { juce::NullCheckedInvocation::invoke(onPanic); };

    logo.onClick = [this] { juce::NullCheckedInvocation::invoke(onAbout); };
    save.onClick = [this] { juce::NullCheckedInvocation::invoke(onSave); };
    previous.onClick = [this] { changed(model.step(-1)); };
    next.onClick = [this] { changed(model.step(1)); };
    random.onClick = [this] { changed(model.random()); };
    favorite.onClick = [this]
    {
        const int position = model.current();
        model.setFavorite(position, !model.annotation(position).favorite);
        changed(true);
    };
    refreshPreset();
}

void Header::changed(bool done)
{
    if (!done)
        return;

    refreshPreset();
    juce::NullCheckedInvocation::invoke(onPresetChange);
}

void Header::refreshPreset()
{
    name.setText(model.currentName(), juce::dontSendNotification);
    favorite.setToggleState(model.annotation(model.current()).favorite, juce::dontSendNotification);

    for (juce::Button* button : std::initializer_list<juce::Button*>{&previous, &next, &random, &save})
        button->setEnabled(model.isReady());

    favorite.setEnabled(model.current() >= 0);
}

void Header::refresh(const UiSnapshot& snapshot)
{
    meter.update(snapshot.peak);
}

void Header::paint(juce::Graphics& graphics)
{
    fillMetal(graphics, getLocalBounds(), Metal::header);
    drawEdge(graphics, getLocalBounds(), false);
    graphics.setColour(Palette::ink);
    graphics.setFont(juce::FontOptions(titleFont, juce::Font::bold));
    const auto title = productName();
    graphics.drawText(juce::String::fromUTF8(title.data(), static_cast<int>(title.size())), titleLeft, 0, titleWidth,
                      height, juce::Justification::centredLeft);
}
}
