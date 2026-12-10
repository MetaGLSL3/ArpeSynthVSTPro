#pragma once

#include "Plugin/BrowserModel.h"
#include "Ui/Theme.h"

namespace ASM
{
class Overlay : public juce::Component
{
public:
    Overlay(const juce::String& title, int boxWidth, int boxHeight);

    void paint(juce::Graphics& graphics) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void open();
    void close();

protected:
    juce::Rectangle<int> box() const noexcept;

private:
    juce::String heading;
    int width;
    int height;
};

class AboutPanel final : public Overlay
{
public:
    AboutPanel();

    void resized() override;
    juce::String text() const { return notices.getText(); }

private:
    juce::TextEditor notices;
    juce::TextButton done{"Close"};
};

class SaveDialog final : public Overlay
{
public:
    explicit SaveDialog(BrowserModel& browser);

    void resized() override;
    void prepare();
    void submit();

    std::function<void()> onSaved;

    juce::TextEditor name;
    juce::ComboBox category;
    juce::ComboBox subcategory;
    juce::TextEditor tags;
    juce::Label message;
    juce::TextButton confirm{"Save"};
    juce::TextButton cancel{"Cancel"};

private:
    void fillSubcategories();
    void resetConfirmation();

    BrowserModel& model;
    juce::OwnedArray<juce::Label> captions;
    bool replacing = false;
};
}
