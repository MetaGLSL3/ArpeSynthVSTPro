#pragma once

#include "Core/Library/PresetIndex.h"
#include "Plugin/UserLibrary.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <vector>

namespace ASM
{
class PresetLoader final : private juce::Thread
{
public:
    PresetLoader(juce::File root, const void* bank, std::size_t bankSize);
    ~PresetLoader() override;

    void load();
    bool isReady() const noexcept { return ready.load(std::memory_order_acquire); }
    bool waitUntilReady(int milliseconds);
    bool isStarted() const noexcept { return started; }

    const PresetIndex& index() const noexcept { return presets; }
    UserLibrary& user() noexcept { return library; }
    const Preset& preset(int position) const noexcept { return entries[static_cast<std::size_t>(position)]; }
    int save(const Preset& preset);

private:
    void run() override;
    void add(Preset preset);

    UserLibrary library;
    const void* bankData;
    std::size_t bankBytes;
    PresetIndex presets;
    std::vector<Preset> entries;
    std::atomic<bool> ready{false};
    bool started = false;
};
}
