#pragma once

#include "Plugin/BrowserModel.h"
#include "Ui/BottomBar.h"
#include "Ui/BrowserPage.h"
#include "Ui/Header.h"
#include "Ui/Overlays.h"
#include "Ui/Pages.h"
#include "Ui/Theme.h"
#include "Ui/ViewPage.h"

#include <memory>

namespace ASM
{
class Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int referenceWidth = 1280;
    static constexpr int referenceHeight = 800;
    static constexpr double smallestScale = 0.75;
    static constexpr double largestScale = 2.0;

    explicit Editor(Processor& owner);
    ~Editor() override;

    void paint(juce::Graphics& graphics) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;
    bool keyStateChanged(bool isKeyDown) override;
    void focusOfChildComponentChanged(FocusChangeType cause) override;
    void parentHierarchyChanged() override;

    void showPage(int index);
    void panic();
    int pageCount() const noexcept { return pages.size(); }
    juce::String pageName(int index) const { return tabs[index]->getButtonText(); }
    void refresh();

    BrowserModel& browser() noexcept { return model; }
    SaveDialog& saveDialog() noexcept { return saving; }
    AboutPanel& aboutPanel() noexcept { return about; }
    BrowserPage& browserPage() noexcept { return *presetPage; }
    ViewPage& viewPage() noexcept { return *visualPage; }

private:
    void timerCallback() override;
    void addPage(const juce::String& title, std::unique_ptr<Page> page);
    void presetChanged();

    Processor& processor;
    Theme theme;
    BrowserModel model;
    juce::Component content;
    Header header;
    BottomBar bottom;
    juce::OwnedArray<juce::TextButton> tabs;
    juce::OwnedArray<Page> pages;
    BrowserPage* presetPage = nullptr;
    ViewPage* visualPage = nullptr;
    AboutPanel about;
    SaveDialog saving;
    juce::TooltipWindow tooltips;
    UiSnapshot snapshot;
    juce::String shownPreset;
    bool libraryShown = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Editor)
};
}
