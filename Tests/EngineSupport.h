#pragma once

#include "Core/Engine.h"

#include <algorithm>
#include <memory>
#include <string_view>
#include <vector>

namespace ASM::Test
{
struct Stereo
{
    std::vector<float> left;
    std::vector<float> right;

    float peak(std::size_t from = 0) const
    {
        float result = 0.0f;

        for (std::size_t index = from; index < left.size(); ++index)
            result = std::max({result, std::abs(left[index]), std::abs(right[index])});

        return result;
    }
};

inline void setValue(Patch& patch, std::string_view id, float value)
{
    patch.set(findParameter(id), value);
}

inline Event noteOn(int offset, int note, float velocity = 0.8f)
{
    return {offset, EventType::noteOn, note, velocity};
}

inline Event noteOff(int offset, int note)
{
    return {offset, EventType::noteOff, note, 0.0f};
}

inline std::unique_ptr<Engine> makeEngine(const Patch& patch, double sampleRate = 48000.0)
{
    auto engine = std::make_unique<Engine>();
    engine->prepare(sampleRate);
    engine->setPatch(patch);
    return engine;
}

inline Stereo run(Engine& engine, int samples, const std::vector<Event>& events = {}, int blockSize = 128,
                  Transport transport = {}, double sampleRate = 48000.0)
{
    Stereo output{std::vector<float>(static_cast<std::size_t>(samples)),
                  std::vector<float>(static_cast<std::size_t>(samples))};
    const double startBeats = transport.beats;

    for (int start = 0; start < samples; start += blockSize)
    {
        const int count = std::min(blockSize, samples - start);
        std::vector<Event> local;

        for (const auto& event : events)
            if (event.offset >= start && event.offset < start + count)
                local.push_back({event.offset - start, event.type, event.data, event.value});

        transport.beats = startBeats + start * transport.bpm / (60.0 * sampleRate);
        engine.process(output.left.data() + start, output.right.data() + start, count, local.data(),
                       static_cast<int>(local.size()), transport);
    }

    return output;
}
}
