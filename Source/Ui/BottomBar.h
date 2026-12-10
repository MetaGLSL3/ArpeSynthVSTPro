#pragma once

#include "Plugin/Processor.h"
#include "Ui/Theme.h"

#include <juce_audio_utils/juce_audio_utils.h>

namespace ASM
{
class BottomBar final : public juce::Component, private juce::MidiKeyboardState::Listener
{
public:
    static constexpr int height = 104;

    explicit BottomBar(Processor& owner);
    ~BottomBar() override;

    void paint(juce::Graphics& graphics) override;
    juce::MidiKeyboardComponent& keys() noexcept { return keyboard; }
    void releaseAll() { state.allNotesOff(0); }

private:
    void handleNoteOn(juce::MidiKeyboardState*, int channel, int note, float velocity) override;
    void handleNoteOff(juce::MidiKeyboardState*, int channel, int note, float velocity) override;
    void setUpWheel(juce::Slider& wheel, const juce::String& title, double minimum, int x);

    Processor& processor;
    juce::MidiKeyboardState state;
    juce::MidiKeyboardComponent keyboard;
    juce::Slider pitchWheel;
    juce::Slider modWheel;
};
}
