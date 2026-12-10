#pragma once

#include "Plugin/Processor.h"

#include <juce_events/juce_events.h>

#include <string_view>
#include <vector>

namespace ASM
{
struct PreviewStep
{
    int milliseconds = 0;
    int note = 0;
    bool on = false;
};

std::vector<PreviewStep> previewPhrase(std::string_view category, std::string_view subcategory);

class PreviewPlayer final : private juce::Timer
{
public:
    static constexpr int tickMilliseconds = 10;

    explicit PreviewPlayer(Processor& owner);
    ~PreviewPlayer() override;

    void play(std::string_view category, std::string_view subcategory);
    void advance(int milliseconds);
    void stop();
    bool isPlaying() const noexcept { return next < steps.size(); }

private:
    void timerCallback() override;
    void send(const PreviewStep& step);

    Processor& processor;
    std::vector<PreviewStep> steps;
    std::vector<int> sounding;
    std::size_t next = 0;
    int elapsed = 0;
    juce::uint32 lastTick = 0;
};
}
