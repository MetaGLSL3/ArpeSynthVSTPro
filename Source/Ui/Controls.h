#pragma once

#include "Plugin/Processor.h"
#include "Ui/Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <functional>
#include <memory>

namespace ASM
{
inline constexpr int labelHeight = 15;
inline constexpr int knobWidth = 72;
inline constexpr int knobHeight = 82;
inline constexpr int rowHeight = 26;

enum class ControlStyle
{
    automatic,
    verticalFader,
    horizontalFader
};

class ParameterControl final : public juce::Component
{
public:
    ParameterControl(Processor& processor, const juce::String& id, const juce::String& caption,
                     ControlStyle style = ControlStyle::automatic);

    void resized() override;

    juce::Component& widget() noexcept { return *input; }

private:
    class Knob final : public juce::Slider
    {
    public:
        std::function<void()> onHoverChange;

        void mouseEnter(const juce::MouseEvent& event) override;
        void mouseExit(const juce::MouseEvent& event) override;
        void focusGained(FocusChangeType cause) override;
        void focusLost(FocusChangeType cause) override;

    private:
        void changed();
    };

    void createSlider(Processor& processor, const juce::String& id, ControlStyle style);
    void createChoice(Processor& processor, const juce::String& id, const juce::StringArray& choices);
    void createToggle(Processor& processor, const juce::String& id, const juce::String& caption);
    void showCaption();

    juce::String name;
    juce::Label label;
    std::unique_ptr<juce::Component> input;
    std::unique_ptr<juce::SliderParameterAttachment> sliderLink;
    std::unique_ptr<juce::ComboBoxParameterAttachment> choiceLink;
    std::unique_ptr<juce::ButtonParameterAttachment> toggleLink;
};

class Panel final : public juce::Component
{
public:
    Panel(Processor& owner, const juce::String& title);

    void paint(juce::Graphics& graphics) override;

    ParameterControl& add(const juce::String& id, const juce::String& caption, juce::Rectangle<int> bounds,
                          ControlStyle style = ControlStyle::automatic);
    juce::Label& addText(const juce::String& text, juce::Rectangle<int> bounds);

private:
    Processor& processor;
    juce::String heading;
    juce::OwnedArray<ParameterControl> controls;
    juce::OwnedArray<juce::Label> texts;
};
}
