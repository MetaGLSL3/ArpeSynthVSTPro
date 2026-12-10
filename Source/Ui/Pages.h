#pragma once

#include "Ui/Controls.h"

#include <array>

namespace ASM
{
inline constexpr int pageWidth = 1280;
inline constexpr int pageHeight = 600;

class Page : public juce::Component
{
public:
    explicit Page(Processor& owner) : processor(owner) {}

    virtual void refresh(const UiSnapshot&) {}

protected:
    Panel& addPanel(const juce::String& title, juce::Rectangle<int> bounds);

    Processor& processor;

private:
    juce::OwnedArray<Panel> panels;
};

class SynthPage final : public Page
{
public:
    explicit SynthPage(Processor& owner);

private:
    void addOscillator(const juce::String& prefix, const juce::String& title, int x);
    void addSources();
    void addFilter(int which, int x);
    void addEnvelopes();
    void addVoice();
};

class LfoPreview final : public juce::Component
{
public:
    LfoPreview(Processor& owner, int which);

    void paint(juce::Graphics& graphics) override;
    void update(float value);

private:
    int currentShape() const noexcept;

    Processor& processor;
    int number;
    int shape = -1;
    float level = 0.0f;
};

class ModPage final : public Page
{
public:
    explicit ModPage(Processor& owner);

    void refresh(const UiSnapshot& snapshot) override;

private:
    void addLfo(int which, juce::Rectangle<int> bounds);
    void addMatrix();
    void addMacros();

    juce::OwnedArray<LfoPreview> previews;
};

class FxPage final : public Page
{
public:
    explicit FxPage(Processor& owner);

private:
    void addDistortion();
    void addChorus();
    void addDelay();
    void addReverb();
};

class ArpPage final : public Page
{
public:
    explicit ArpPage(Processor& owner);

    void refresh(const UiSnapshot& snapshot) override;

private:
    void addControls();
    void addSteps();

    std::array<juce::Label*, arpStepCount> numbers{};
    int shownStep = -1;
};
}
