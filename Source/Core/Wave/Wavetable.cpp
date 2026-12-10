#include "Core/Wave/Wavetable.h"

#include "Core/Dsp/Fft.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace ASM
{
namespace
{
constexpr double targetPeak = 0.9;
constexpr double silentPeak = 1.0e-9;

using Spectrum = std::vector<std::complex<double>>;

Spectrum analyse(const Fft& fft, const std::vector<float>& frame)
{
    Spectrum spectrum(frame.begin(), frame.end());
    fft.forward(spectrum);
    spectrum[0] = 0.0;
    spectrum[static_cast<std::size_t>(harmonicLimit)] = 0.0;
    return spectrum;
}

Spectrum resynthesise(const Fft& fft, const Spectrum& source, int harmonics)
{
    const int length = fft.size();
    Spectrum target(static_cast<std::size_t>(length));
    const int highest = std::min({harmonics, length / 2 - 1, harmonicLimit - 1});
    const double scale = static_cast<double>(length) / frameSize;

    for (int harmonic = 1; harmonic <= highest; ++harmonic)
    {
        const auto value = source[static_cast<std::size_t>(harmonic)] * scale;
        target[static_cast<std::size_t>(harmonic)] = value;
        target[static_cast<std::size_t>(length - harmonic)] = std::conj(value);
    }

    fft.inverse(target);
    return target;
}
}

Wavetable::Wavetable(const std::vector<std::vector<float>>& source)
    : frames(std::min(static_cast<int>(source.size()), maximumFrames))
{
    std::size_t total = 0;

    for (int level = 0; level < mipLevels; ++level)
    {
        offsets[static_cast<std::size_t>(level)] = total;
        total += static_cast<std::size_t>(levelLength(level)) * static_cast<std::size_t>(frames);
    }

    samples.assign(total, 0.0f);
    std::vector<Fft> transforms;

    for (int level = 0; level < mipLevels; ++level)
        transforms.emplace_back(levelLength(level));

    for (int frame = 0; frame < frames; ++frame)
    {
        const auto spectrum = analyse(transforms[0], source[static_cast<std::size_t>(frame)]);
        double gain = 1.0;

        for (int level = 0; level < mipLevels; ++level)
        {
            const auto& transform = transforms[static_cast<std::size_t>(level)];
            const auto wave = resynthesise(transform, spectrum, levelHarmonics(level));

            if (level == 0)
            {
                double peak = 0.0;

                for (const auto& value : wave)
                    peak = std::max(peak, std::abs(value.real()));

                gain = peak > silentPeak ? targetPeak / peak : 0.0;
            }

            auto* destination = samples.data() + offsets[static_cast<std::size_t>(level)]
                                + static_cast<std::size_t>(frame) * static_cast<std::size_t>(levelLength(level));

            for (std::size_t index = 0; index < wave.size(); ++index)
                destination[index] = static_cast<float>(wave[index].real() * gain);
        }
    }
}
}
