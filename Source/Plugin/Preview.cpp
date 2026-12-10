#include "Plugin/Preview.h"

#include <algorithm>

namespace ASM
{
namespace
{
constexpr int leadTime = 60;
constexpr int bassLength = 250;
constexpr int bassGap = 40;
constexpr int noteLength = 1500;
constexpr int chordLength = 2000;
constexpr int hitLength = 300;
constexpr int lowC = 24;
constexpr int lowG = 31;
constexpr int middleC = 48;
constexpr int eFlat = 51;
constexpr int middleG = 55;
constexpr float previewVelocity = 0.8f;

int drumNote(std::string_view subcategory) noexcept
{
    if (subcategory == "Kick")
        return 36;

    if (subcategory == "Hat")
        return 72;

    if (subcategory == "Tom")
        return 43;

    if (subcategory == "Percussion")
        return 60;

    return middleC;
}

std::vector<PreviewStep> held(std::initializer_list<int> notes, int length)
{
    std::vector<PreviewStep> steps;

    for (const int note : notes)
        steps.push_back({leadTime, note, true});

    for (const int note : notes)
        steps.push_back({leadTime + length, note, false});

    return steps;
}
}

std::vector<PreviewStep> previewPhrase(std::string_view category, std::string_view subcategory)
{
    if (category == "Bass")
    {
        std::vector<PreviewStep> steps;
        int time = leadTime;

        for (const int note : {lowC, lowC, lowG})
        {
            steps.push_back({time, note, true});
            steps.push_back({time + bassLength, note, false});
            time += bassLength + bassGap;
        }

        return steps;
    }

    if (category == "Pad" || category == "Arp")
        return held({middleC, eFlat, middleG}, chordLength);

    if (category == "Drum")
        return held({drumNote(subcategory)}, hitLength);

    return held({middleC}, noteLength);
}

PreviewPlayer::PreviewPlayer(Processor& owner) : processor(owner)
{
}

PreviewPlayer::~PreviewPlayer()
{
    stop();
}

void PreviewPlayer::play(std::string_view category, std::string_view subcategory)
{
    stop();
    steps = previewPhrase(category, subcategory);
    next = 0;
    elapsed = 0;
    lastTick = juce::Time::getMillisecondCounter();
    startTimer(tickMilliseconds);
}

void PreviewPlayer::send(const PreviewStep& step)
{
    if (step.on)
    {
        sounding.push_back(step.note);
        processor.postEvent({0, EventType::noteOn, step.note, previewVelocity});
        return;
    }

    const auto found = std::find(sounding.begin(), sounding.end(), step.note);

    if (found != sounding.end())
    {
        sounding.erase(found);
        processor.postEvent({0, EventType::noteOff, step.note, 0.0f});
    }
}

void PreviewPlayer::advance(int milliseconds)
{
    elapsed += milliseconds;

    while (next < steps.size() && steps[next].milliseconds <= elapsed)
        send(steps[next++]);

    if (!isPlaying())
        stopTimer();
}

void PreviewPlayer::stop()
{
    stopTimer();

    for (const int note : sounding)
        processor.postEvent({0, EventType::noteOff, note, 0.0f});

    sounding.clear();
    steps.clear();
    next = 0;
}

void PreviewPlayer::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    advance(static_cast<int>(now - lastTick));
    lastTick = now;
}
}
