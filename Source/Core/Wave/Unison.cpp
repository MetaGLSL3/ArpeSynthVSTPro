#include "Core/Wave/Unison.h"

#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
UnisonLayout makeUnison(int count, float detune, float spread, float blend, float pan) noexcept
{
    UnisonLayout layout;
    layout.count = std::clamp(count, 1, maximumUnison);

    const float quarterTurn = static_cast<float>(pi / 2.0);
    const float centreWeight = std::cos(blend * quarterTurn);
    const float sideWeight = std::sin(blend * quarterTurn);
    const int firstCentre = (layout.count - 1) / 2;
    const int lastCentre = layout.count / 2;
    const bool hasSides = layout.count > 2;
    float energy = 0.0f;

    for (int index = 0; index < layout.count; ++index)
    {
        auto& voice = layout.voices[static_cast<std::size_t>(index)];
        const float position =
            layout.count == 1 ? 0.0f : -1.0f + 2.0f * static_cast<float>(index) / static_cast<float>(layout.count - 1);
        const double semitones = static_cast<double>(detune * position);
        const bool isCentre = index == firstCentre || index == lastCentre;

        voice.detuneRatio = static_cast<float>(std::exp2(semitones / semitonesPerOctave));
        voice.pan = std::clamp(pan + spread * position, -1.0f, 1.0f);
        voice.gain = !hasSides ? 1.0f : (isCentre ? centreWeight : sideWeight);
        energy += voice.gain * voice.gain;
    }

    const float normalise = energy > 0.0f ? 1.0f / std::sqrt(energy) : 0.0f;

    for (int index = 0; index < layout.count; ++index)
        layout.voices[static_cast<std::size_t>(index)].gain *= normalise;

    return layout;
}
}
