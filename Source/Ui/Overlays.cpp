#include "Ui/Overlays.h"

#include "BinaryData.h"
#include "Core/Product.h"

namespace ASM
{
namespace
{
constexpr int aboutWidth = 720;
constexpr int aboutHeight = 560;
constexpr int saveWidth = 480;
constexpr int saveHeight = 330;
constexpr int margin = 20;
constexpr int titleSpace = 34;
constexpr int fieldHeight = 28;
constexpr int fieldStep = 40;
constexpr int captionWidth = 110;
constexpr int buttonWidth = 110;

juce::String view(std::string_view text)
{
    return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}

juce::String aboutText()
{
    return view(productName()) + " " + JucePlugin_VersionString + "\n" + view(copyrightNotice()) + "\n\n"
           + juce::String::fromUTF8(ASMAssets::NOTICE, ASMAssets::NOTICESize) + "\n"
           + juce::String::fromUTF8(ASMAssets::LICENSE, ASMAssets::LICENSESize);
}
}

Overlay::Overlay(const juce::String& title, int boxWidth, int boxHeight)
    : heading(title), width(boxWidth), height(boxHeight)
{
    setTitle(title);
    setWantsKeyboardFocus(true);
    setFocusContainerType(juce::Component::FocusContainerType::keyboardFocusContainer);
}

juce::Rectangle<int> Overlay::box() const noexcept
{
    return getLocalBounds().withSizeKeepingCentre(width, height);
}

void Overlay::paint(juce::Graphics& graphics)
{
    graphics.fillAll(Palette::well.withAlpha(0.75f));
    drawPanel(graphics, box(), heading);
}

bool Overlay::keyPressed(const juce::KeyPress& key)
{
    if (key != juce::KeyPress::escapeKey)
        return false;

    close();
    return true;
}

void Overlay::open()
{
    setVisible(true);
    toFront(true);
}

void Overlay::close()
{
    setVisible(false);
}

AboutPanel::AboutPanel() : Overlay("About", aboutWidth, aboutHeight)
{
    notices.setMultiLine(true, true);
    notices.setReadOnly(true);
    notices.setScrollbarsShown(true);
    notices.setText(aboutText(), false);
    notices.setTitle("Licence notices");
    done.setTooltip("Close");
    done.onClick = [this] { close(); };
    addAndMakeVisible(notices);
    addAndMakeVisible(done);
}

void AboutPanel::resized()
{
    auto area = box().reduced(margin);
    area.removeFromTop(titleSpace - margin);
    done.setBounds(area.removeFromBottom(fieldHeight).removeFromRight(buttonWidth));
    area.removeFromBottom(margin / 2);
    notices.setBounds(area);
}

SaveDialog::SaveDialog(BrowserModel& browser) : Overlay("Save Preset", saveWidth, saveHeight), model(browser)
{
    int index = 0;

    for (const auto* caption : {"Name", "Category", "Subcategory", "Tags"})
    {
        captions.add(new juce::Label({}, caption));
        addAndMakeVisible(captions[index++]);
    }

    name.setTitle("Preset name");
    category.setTitle("Category");
    subcategory.setTitle("Subcategory");
    subcategory.setEditableText(true);
    subcategory.setWantsKeyboardFocus(true);
    tags.setTitle("Tags, separated by commas");
    category.setTooltip("Category");
    subcategory.setTooltip("Subcategory");
    name.setTooltip("Preset name");
    tags.setTooltip("Tags, separated by commas");
    confirm.setTooltip("Save the preset");
    cancel.setTooltip("Cancel");
    message.setColour(juce::Label::textColourId, Palette::ink);

    int item = 1;

    for (const auto& entry : presetCategories)
        category.addItem(view(entry), item++);

    category.setSelectedId(1, juce::dontSendNotification);
    category.onChange = [this] { fillSubcategories(); };
    name.onTextChange = [this] { resetConfirmation(); };
    confirm.onClick = [this] { submit(); };
    cancel.onClick = [this] { close(); };

    for (juce::Component* child : std::initializer_list<juce::Component*>{&name, &category, &subcategory, &tags,
                                                                         &message, &confirm, &cancel})
        addAndMakeVisible(child);
}

void SaveDialog::resized()
{
    auto area = box().reduced(margin);
    area.removeFromTop(titleSpace - margin);
    const std::array<juce::Component*, 4> fields{&name, &category, &subcategory, &tags};

    for (std::size_t index = 0; index < fields.size(); ++index)
    {
        auto row = area.removeFromTop(fieldStep).withHeight(fieldHeight);
        captions[static_cast<int>(index)]->setBounds(row.removeFromLeft(captionWidth));
        fields[index]->setBounds(row);
    }

    auto buttons = area.removeFromBottom(fieldHeight);
    confirm.setBounds(buttons.removeFromRight(buttonWidth));
    buttons.removeFromRight(margin / 2);
    cancel.setBounds(buttons.removeFromRight(buttonWidth));
    message.setBounds(area.removeFromTop(fieldStep));
}

void SaveDialog::fillSubcategories()
{
    const auto typed = subcategory.getText();
    subcategory.clear(juce::dontSendNotification);
    int item = 1;

    for (const auto& entry : model.subcategories(category.getText()))
        subcategory.addItem(view(entry), item++);

    subcategory.setText(typed, juce::dontSendNotification);
}

void SaveDialog::resetConfirmation()
{
    replacing = false;
    confirm.setButtonText("Save");
    message.setText({}, juce::dontSendNotification);
}

void SaveDialog::prepare()
{
    const int position = model.current();
    resetConfirmation();

    if (position >= 0)
    {
        const auto& info = model.preset(position).info;
        name.setText(view(info.name), false);
        category.setText(view(info.category), juce::dontSendNotification);
        fillSubcategories();
        subcategory.setText(view(info.subcategory), juce::dontSendNotification);
        juce::StringArray joined;

        for (const auto& tag : info.tags)
            joined.add(view(tag));

        tags.setText(joined.joinIntoString(", "), false);
    }
    else
    {
        name.setText({}, false);
        fillSubcategories();
    }
}

void SaveDialog::submit()
{
    const auto result =
        model.save({name.getText(), category.getText(), subcategory.getText(), tags.getText()}, replacing);

    if (result == SaveResult::exists)
    {
        replacing = true;
        confirm.setButtonText("Replace");
        message.setText("A preset with this name already exists. Replace it?", juce::dontSendNotification);
    }
    else if (result == SaveResult::failed)
    {
        message.setText("The preset could not be saved. Check the name.", juce::dontSendNotification);
    }
    else
    {
        close();
        juce::NullCheckedInvocation::invoke(onSaved);
    }
}
}
