#include "Ui/Controls.h"

#include <cmath>

namespace ASM
{
namespace
{
constexpr float captionFont = 12.0f;
constexpr double coarseValue = 100.0;
constexpr double mediumValue = 10.0;
constexpr int dragPixels = 200;

juce::String formatted(double value)
{
    const double magnitude = std::abs(value);
    const int decimals = magnitude >= coarseValue ? 0 : (magnitude >= mediumValue ? 1 : 2);
    return decimals == 0 ? juce::String(juce::roundToInt(value)) : juce::String(value, decimals);
}
}

void ParameterControl::Knob::changed()
{
    juce::NullCheckedInvocation::invoke(onHoverChange);
    repaint();
}

void ParameterControl::Knob::mouseEnter(const juce::MouseEvent& event)
{
    juce::Slider::mouseEnter(event);
    changed();
}

void ParameterControl::Knob::mouseExit(const juce::MouseEvent& event)
{
    juce::Slider::mouseExit(event);
    changed();
}

void ParameterControl::Knob::focusGained(FocusChangeType cause)
{
    juce::Slider::focusGained(cause);
    changed();
}

void ParameterControl::Knob::focusLost(FocusChangeType cause)
{
    juce::Slider::focusLost(cause);
    changed();
}

ParameterControl::ParameterControl(Processor& processor, const juce::String& id, const juce::String& caption,
                                   ControlStyle style)
    : name(caption)
{
    const int index = findParameter(id.toStdString());
    jassert(index >= 0);
    const auto& spec = parameterTable()[static_cast<std::size_t>(index)];
    setComponentID(id);

    if (spec.kind == ParameterKind::toggle)
    {
        createToggle(processor, id, caption);
    }
    else if (spec.kind == ParameterKind::choice)
    {
        juce::StringArray choices;

        for (const auto& choice : spec.choices)
            choices.add(juce::String(choice));

        createChoice(processor, id, choices);
    }
    else
    {
        createSlider(processor, id, style);
    }

    input->setTitle(juce::String(spec.name));

    if (auto* tooltip = dynamic_cast<juce::SettableTooltipClient*>(input.get()))
        tooltip->setTooltip(juce::String(spec.name));

    input->setWantsKeyboardFocus(true);
    addAndMakeVisible(*input);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(juce::FontOptions(captionFont));
    label.setBorderSize({});
    label.setMinimumHorizontalScale(0.7f);
    label.setInterceptsMouseClicks(false, false);
    label.setText(name, juce::dontSendNotification);

    const bool numeric = spec.kind == ParameterKind::real || spec.kind == ParameterKind::integer;

    if (numeric && name.isNotEmpty())
        addAndMakeVisible(label);
}

void ParameterControl::createSlider(Processor& processor, const juce::String& id, ControlStyle style)
{
    auto slider = std::make_unique<Knob>();
    auto* knob = slider.get();
    knob->setSliderStyle(style == ControlStyle::verticalFader     ? juce::Slider::LinearVertical
                         : style == ControlStyle::horizontalFader ? juce::Slider::LinearHorizontal
                                                                  : juce::Slider::RotaryHorizontalVerticalDrag);
    knob->setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    knob->setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    knob->setMouseDragSensitivity(dragPixels);
    sliderLink = std::make_unique<juce::SliderParameterAttachment>(*processor.state().getParameter(id), *knob);
    knob->textFromValueFunction = [](double value) { return formatted(value); };
    knob->onValueChange = [this] { showCaption(); };
    knob->onDragEnd = [this] { showCaption(); };
    knob->onHoverChange = [this] { showCaption(); };
    input = std::move(slider);
}

void ParameterControl::createChoice(Processor& processor, const juce::String& id, const juce::StringArray& choices)
{
    auto box = std::make_unique<juce::ComboBox>();
    box->addItemList(choices, 1);
    choiceLink = std::make_unique<juce::ComboBoxParameterAttachment>(*processor.state().getParameter(id), *box);
    input = std::move(box);
}

void ParameterControl::createToggle(Processor& processor, const juce::String& id, const juce::String& caption)
{
    auto button = std::make_unique<juce::ToggleButton>(caption);
    toggleLink = std::make_unique<juce::ButtonParameterAttachment>(*processor.state().getParameter(id), *button);
    input = std::move(button);
}

void ParameterControl::showCaption()
{
    const auto* slider = dynamic_cast<juce::Slider*>(input.get());

    if (slider == nullptr)
        return;

    const bool active = slider->isMouseOverOrDragging() || slider->hasKeyboardFocus(false);
    label.setText(active ? formatted(slider->getValue()) : name, juce::dontSendNotification);
}

void ParameterControl::resized()
{
    auto bounds = getLocalBounds();

    if (label.getParentComponent() == this)
        label.setBounds(bounds.removeFromBottom(labelHeight));

    input->setBounds(bounds);
}

Panel::Panel(Processor& owner, const juce::String& title) : processor(owner), heading(title)
{
    setTitle(title);
}

void Panel::paint(juce::Graphics& graphics)
{
    drawPanel(graphics, getLocalBounds(), heading);
}

ParameterControl& Panel::add(const juce::String& id, const juce::String& caption, juce::Rectangle<int> bounds,
                             ControlStyle style)
{
    auto* control = controls.add(new ParameterControl(processor, id, caption, style));
    addAndMakeVisible(control);
    control->setBounds(bounds);
    return *control;
}

juce::Label& Panel::addText(const juce::String& text, juce::Rectangle<int> bounds)
{
    auto* label = texts.add(new juce::Label({}, text));
    label->setFont(juce::FontOptions(captionFont, juce::Font::bold));
    label->setJustificationType(juce::Justification::centred);
    label->setInterceptsMouseClicks(false, false);
    addAndMakeVisible(label);
    label->setBounds(bounds);
    return *label;
}
}
