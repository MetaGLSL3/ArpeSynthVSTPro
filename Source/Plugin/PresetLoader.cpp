#include "Plugin/PresetLoader.h"

#include "Plugin/PresetIo.h"

namespace ASM
{
namespace
{
constexpr int waitForever = -1;
}

PresetLoader::PresetLoader(juce::File root, const void* bank, std::size_t bankSize)
    : juce::Thread("Preset loader"), library(std::move(root)), bankData(bank), bankBytes(bankSize)
{
}

PresetLoader::~PresetLoader()
{
    stopThread(waitForever);
}

void PresetLoader::load()
{
    if (started)
        return;

    started = true;
    startThread();
}

bool PresetLoader::waitUntilReady(int milliseconds)
{
    load();
    waitForThreadToExit(milliseconds);
    return isReady();
}

void PresetLoader::add(Preset preset)
{
    const int position = presets.add(preset.info);

    if (position == static_cast<int>(entries.size()))
        entries.push_back(std::move(preset));
    else
        entries[static_cast<std::size_t>(position)] = std::move(preset);
}

void PresetLoader::run()
{
    for (auto& preset : readFactoryBank(bankData, bankBytes))
    {
        if (threadShouldExit())
            return;

        add(std::move(preset));
    }

    for (auto& preset : library.loadPresets())
        if (!threadShouldExit() && presets.find(preset.info.id) < 0)
            add(std::move(preset));

    if (threadShouldExit())
        return;

    library.loadAnnotations();
    ready.store(true, std::memory_order_release);
}

int PresetLoader::save(const Preset& preset)
{
    if (!isReady() || !library.savePreset(preset))
        return -1;

    add(preset);
    return presets.find(preset.info.id);
}
}
