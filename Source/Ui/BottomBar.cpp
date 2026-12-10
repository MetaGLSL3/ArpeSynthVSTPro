#include "Ui/BottomBar.h"

namespace ASM
{
namespace
{
constexpr int wheelWidth = 30;
constexpr int keyboardLeft = 90;
constexpr int width = 1280;
constexpr int margin = 8;
constexpr int lowestKey = 24;
constexpr int highestKey = 108;
constexpr float keyWidth = 24.0f;
constexpr int typingOctave = 4;
}

BottomBar::BottomBar(Processor& owner)
    : processor(owner), keyboard(state, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setUpWheel(pitchWheel, "Pitch wheel", -1.0, margin);
    setUpWheel(modWheel, "Modulation wheel", 0.0, margin + wheelWidth + margin);

    pitchWheel.onValueChange = [this]
    { processor.postEvent({0, EventType::pitchBend, 0, static_cast<float>(pitchWheel.getValue())}); };
    pitchWheel.onDragEnd = [this] { pitchWheel.setValue(0.0, juce::sendNotificationSync); };
    modWheel.onValueChange = [this]
    { processor.postEvent({0, EventType::controller, modWheelController, static_cast<float>(modWheel.getValue())}); };

    keyboard.setAvailableRange(lowestKey, highestKey);
    keyboard.setKeyWidth(keyWidth);
    keyboard.setLowestVisibleKey(lowestKey);
    keyboard.setKeyPressBaseOctave(typingOctave);
    keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, Palette::amber);
    keyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, Palette::amber.withAlpha(0.4f));
    keyboard.setTitle("Keyboard");
    keyboard.setWantsKeyboardFocus(true);
    addAndMakeVisible(keyboard);
    keyboard.setBounds(keyboardLeft, margin, width - keyboardLeft - margin, height - 2 * margin);
    state.addListener(this);
}

BottomBar::~BottomBar()
{
    state.allNotesOff(0);
    state.removeListener(this);
}

void BottomBar::setUpWheel(juce::Slider& wheel, const juce::String& title, double minimum, int x)
{
    wheel.setSliderStyle(juce::Slider::LinearVertical);
    wheel.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    wheel.setRange(minimum, 1.0);
    wheel.setValue(0.0, juce::dontSendNotification);
    wheel.setTitle(title);
    wheel.setTooltip(title);
    wheel.setWantsKeyboardFocus(true);
    addAndMakeVisible(wheel);
    wheel.setBounds(x, margin, wheelWidth, height - 2 * margin);
}

void BottomBar::handleNoteOn(juce::MidiKeyboardState*, int, int note, float velocity)
{
    processor.postEvent({0, EventType::noteOn, note, velocity});
}

void BottomBar::handleNoteOff(juce::MidiKeyboardState*, int, int note, float)
{
    processor.postEvent({0, EventType::noteOff, note, 0.0f});
}

void BottomBar::paint(juce::Graphics& graphics)
{
    fillMetal(graphics, getLocalBounds(), Metal::dark);
    drawEdge(graphics, getLocalBounds(), false);
}
}
