#include "Ui/Editor.h"

namespace ASM
{
namespace
{
constexpr int tabHeight = 32;
constexpr int tabWidth = 140;
constexpr int tabGroup = 1;
constexpr int refreshRate = 30;
constexpr int pageTop = Header::height + tabHeight;
}

Editor::Editor(Processor& owner)
    : juce::AudioProcessorEditor(owner),
      processor(owner),
      model(owner),
      header(owner, model),
      bottom(owner),
      saving(model),
      tooltips(this)
{
    setLookAndFeel(&theme);
    processor.presets().load();
    const double storedScale = juce::jlimit(smallestScale, largestScale, processor.scale());

    addAndMakeVisible(content);
    content.setBounds(0, 0, referenceWidth, referenceHeight);
    content.addAndMakeVisible(header);
    header.setBounds(0, 0, referenceWidth, Header::height);
    content.addAndMakeVisible(bottom);
    bottom.setBounds(0, referenceHeight - BottomBar::height, referenceWidth, BottomBar::height);

    addPage("Synth", std::make_unique<SynthPage>(processor));
    addPage("Mod", std::make_unique<ModPage>(processor));
    addPage("FX", std::make_unique<FxPage>(processor));
    addPage("Arp", std::make_unique<ArpPage>(processor));
    auto browsing = std::make_unique<BrowserPage>(processor, model);
    presetPage = browsing.get();
    addPage("Browser", std::move(browsing));
    auto viewing = std::make_unique<ViewPage>(processor);
    visualPage = viewing.get();
    addPage("View", std::move(viewing));

    content.addChildComponent(about);
    content.addChildComponent(saving);
    about.setBounds(content.getLocalBounds());
    saving.setBounds(content.getLocalBounds());

    header.onAbout = [this] { about.open(); };
    header.onPanic = [this] { panic(); };
    setWantsKeyboardFocus(true);
    header.onSave = [this]
    {
        saving.prepare();
        saving.open();
    };
    header.onPresetChange = [this]
    {
        presetChanged();
        presetPage->update();
    };
    saving.onSaved = header.onPresetChange;
    presetPage->onPresetChange = [this] { presetChanged(); };
    presetPage->onSave = header.onSave;

    showPage(0);
    setResizable(true, true);
    setResizeLimits(juce::roundToInt(referenceWidth * smallestScale),
                    juce::roundToInt(referenceHeight * smallestScale),
                    juce::roundToInt(referenceWidth * largestScale),
                    juce::roundToInt(referenceHeight * largestScale));
    getConstrainer()->setFixedAspectRatio(static_cast<double>(referenceWidth) / referenceHeight);
    setSize(juce::roundToInt(referenceWidth * storedScale), juce::roundToInt(referenceHeight * storedScale));
    startTimerHz(refreshRate);
}

Editor::~Editor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void Editor::addPage(const juce::String& title, std::unique_ptr<Page> page)
{
    const int index = pages.size();
    auto* added = pages.add(page.release());
    content.addChildComponent(added);
    added->setBounds(0, pageTop, pageWidth, pageHeight);

    auto* tab = tabs.add(new juce::TextButton(title));
    tab->setTooltip(title + " page");
    tab->setTitle(title + " page");
    tab->setRadioGroupId(tabGroup);
    tab->setClickingTogglesState(true);
    tab->onClick = [this, index] { showPage(index); };
    content.addAndMakeVisible(tab);
    tab->setBounds(index * tabWidth, Header::height, tabWidth, tabHeight);
}

void Editor::showPage(int index)
{
    for (int position = 0; position < pages.size(); ++position)
    {
        pages[position]->setVisible(position == index);
        tabs[position]->setToggleState(position == index, juce::dontSendNotification);
    }
}

void Editor::panic()
{
    presetPage->player.stop();
    bottom.releaseAll();
    processor.postEvent({0, EventType::allSoundOff, 0, 0.0f});
}

bool Editor::keyPressed(const juce::KeyPress& key)
{
    return bottom.keys().keyPressed(key);
}

bool Editor::keyStateChanged(bool isKeyDown)
{
    return bottom.keys().keyStateChanged(isKeyDown);
}

void Editor::focusOfChildComponentChanged(FocusChangeType)
{
    if (!hasKeyboardFocus(true))
        bottom.releaseAll();
}

void Editor::parentHierarchyChanged()
{
    if (processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone && isShowing())
        grabKeyboardFocus();
}

void Editor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(Palette::well);
    const auto scale = static_cast<float>(getWidth()) / referenceWidth;
    graphics.addTransform(juce::AffineTransform::scale(scale));
    fillMetal(graphics, {0, Header::height, referenceWidth, tabHeight}, Metal::dark);
}

void Editor::resized()
{
    const double scale = static_cast<double>(getWidth()) / referenceWidth;
    content.setTransform(juce::AffineTransform::scale(static_cast<float>(scale)));
    processor.setScale(scale);
}

void Editor::presetChanged()
{
    shownPreset = processor.presetId();
    header.refreshPreset();
}

void Editor::refresh()
{
    if (shownPreset != processor.presetId() || libraryShown != model.isReady())
    {
        const bool becameReady = !libraryShown && model.isReady();
        libraryShown = model.isReady();

        if (becameReady)
            model.refresh();

        presetChanged();
        presetPage->update();
    }

    if (processor.readSnapshot(snapshot))
        header.refresh(snapshot);

    for (auto* page : pages)
        if (page->isVisible())
            page->refresh(snapshot);
}

void Editor::timerCallback()
{
    refresh();
}
}
