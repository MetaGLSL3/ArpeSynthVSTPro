#pragma once

#include "Plugin/BrowserModel.h"
#include "Ui/Controls.h"

namespace ASM
{
class Meter final : public juce::Component
{
public:
    Meter();

    void paint(juce::Graphics& graphics) override;
    void update(float peak);

private:
    float shown = 0.0f;
};

class Header final : public juce::Component
{
public:
    static constexpr int height = 64;

    Header(Processor& processor, BrowserModel& model);

    void paint(juce::Graphics& graphics) override;
    void refresh(const UiSnapshot& snapshot);
    void refreshPreset();

    std::function<void()> onAbout;
    std::function<void()> onSave;
    std::function<void()> onPanic;
    std::function<void()> onPresetChange;

private:
    class LogoButton final : public juce::Button
    {
    public:
        LogoButton();
        void paintButton(juce::Graphics& graphics, bool highlighted, bool down) override;

    private:
        juce::SharedResourcePointer<ThemeAssets> assets;
    };

    void changed(bool done);

    BrowserModel& model;
    LogoButton logo;
    juce::Label name;
    IconButton previous{"Previous preset", Icon::previous};
    IconButton next{"Next preset", Icon::next};
    IconButton random{"Random preset", Icon::random};
    IconButton favorite{"Favorite", Icon::favorite};
    IconButton save{"Save preset", Icon::save};
    ParameterControl volume;
    ParameterControl tempo;
    juce::TextButton panic{"Panic"};
    Meter meter;
};
}
