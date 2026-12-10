#include "Core/Library/ParameterTable.h"
#include "Ui/Editor.h"
#include "UiSupport.h"

#include <catch2/catch_test_macros.hpp>

#include <map>

namespace
{
juce::File temporaryRoot()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("asm-editor-" + juce::Uuid().toString());
}

template <typename Type, typename Visitor>
void visit(juce::Component& root, const Visitor& visitor)
{
    for (auto* child : root.getChildren())
    {
        if (auto* found = dynamic_cast<Type*>(child))
            visitor(*found);

        visit<Type>(*child, visitor);
    }
}

struct Session
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File root = temporaryRoot();
    ASM::Processor processor{root};
    std::unique_ptr<ASM::Editor> editor;

    Session()
    {
        REQUIRE(processor.presets().waitUntilReady(30000));
        editor = std::make_unique<ASM::Editor>(processor);
        editor->refresh();
    }

    ~Session()
    {
        editor.reset();
        root.deleteRecursively();
    }
};

float normalised(juce::AudioProcessor& processor, const juce::String& id)
{
    for (auto* parameter : processor.getParameters())
        if (auto* named = dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter))
            if (named->paramID == id)
                return parameter->getValue();

    return -1.0f;
}
}

TEST_CASE("Every parameter has a control that round-trips with the host", "[editor]")
{
    Session session;
    std::map<juce::String, ASM::ParameterControl*> controls;
    visit<ASM::ParameterControl>(*session.editor, [&](ASM::ParameterControl& control)
    { controls[control.getComponentID()] = &control; });

    for (const auto& spec : ASM::parameterTable())
    {
        const juce::String id(spec.id);
        INFO(spec.id);
        REQUIRE(controls.count(id) == 1);
        auto& widget = controls[id]->widget();
        auto* parameter = session.processor.state().getParameter(id);
        const float initial = parameter->getValue();

        if (auto* slider = dynamic_cast<juce::Slider*>(&widget))
        {
            const auto target = slider->getValue() > slider->getMinimum() ? slider->getMinimum()
                                                                          : slider->getMaximum();
            slider->setValue(target, juce::sendNotificationSync);
            CHECK(normalised(session.processor, id) != initial);
            parameter->setValueNotifyingHost(initial);
            CHECK(std::abs(parameter->convertTo0to1(static_cast<float>(slider->getValue())) - initial) < 1.0e-3f);
        }
        else if (auto* box = dynamic_cast<juce::ComboBox*>(&widget))
        {
            const int index = box->getSelectedItemIndex();
            box->setSelectedItemIndex((index + 1) % box->getNumItems(), juce::sendNotificationSync);
            CHECK(normalised(session.processor, id) != initial);
            parameter->setValueNotifyingHost(initial);
            CHECK(box->getSelectedItemIndex() == index);
        }
        else
        {
            auto& button = dynamic_cast<juce::Button&>(widget);
            const bool state = button.getToggleState();
            button.setToggleState(!state, juce::sendNotificationSync);
            CHECK(normalised(session.processor, id) != initial);
            parameter->setValueNotifyingHost(initial);
            CHECK(button.getToggleState() == state);
        }
    }
}

TEST_CASE("Every interactive control is named, described and reachable by keyboard", "[editor]")
{
    Session session;
    int checked = 0;
    const auto check = [&](juce::Component& component, juce::SettableTooltipClient& tooltip)
    {
        INFO(component.getTitle() << " / " << component.getName());
        CHECK((component.getTitle().isNotEmpty() || component.getName().isNotEmpty()));
        CHECK(tooltip.getTooltip().isNotEmpty());
        CHECK((component.getWantsKeyboardFocus() || !component.isEnabled()));
        ++checked;
    };

    visit<juce::Slider>(*session.editor, [&](juce::Slider& slider) { check(slider, slider); });
    visit<juce::Button>(*session.editor, [&](juce::Button& button)
    {
        if (button.getTitle().isNotEmpty() || dynamic_cast<ASM::ParameterControl*>(button.getParentComponent()))
            check(button, button);
    });
    visit<juce::ComboBox>(*session.editor, [&](juce::ComboBox& box) { check(box, box); });
    CHECK(checked > static_cast<int>(ASM::parameterTable().size()));
}

TEST_CASE("Editor keeps its ratio and stores its scale", "[editor]")
{
    Session session;
    session.editor->setSize(1920, 1200);
    CHECK(session.processor.scale() == 1.5);

    juce::MemoryBlock state;
    session.processor.getStateInformation(state);
    ASM::Processor other(session.root);
    other.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    CHECK(other.scale() == 1.5);

    ASM::Editor restored(other);
    CHECK(restored.getWidth() == 1920);
    CHECK(restored.getHeight() == 1200);
}

TEST_CASE("About panel carries the owner, version and licences", "[editor]")
{
    Session session;
    const auto text = session.editor->aboutPanel().text();

    for (const auto* expected : {"Patrick JAILLET", "1.0.0", "JUCE", "Source-Available License"})
    {
        INFO(expected);
        CHECK(text.contains(expected));
    }
}

TEST_CASE("Editor pages and overlays are rendered for inspection", "[editor]")
{
    Session session;
    CHECK(session.editor->browser().step(1));
    session.editor->refresh();

    for (int page = 0; page < session.editor->pageCount(); ++page)
    {
        session.editor->showPage(page);
        const auto image = TestSupport::snapshot(*session.editor, "page_" + session.editor->pageName(page));
        CHECK(image.getWidth() == ASM::Editor::referenceWidth);
    }

    session.editor->aboutPanel().open();
    TestSupport::snapshot(*session.editor, "about");
    session.editor->aboutPanel().close();
    session.editor->saveDialog().prepare();
    session.editor->saveDialog().open();
    TestSupport::snapshot(*session.editor, "save");
}
