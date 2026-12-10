#pragma once

#include "Core/Dsp/Fft.h"
#include "Core/Dsp/Math.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

namespace ASM::Test
{
inline std::vector<double> magnitudeSpectrum(const std::vector<float>& signal)
{
    constexpr double first = 0.35875;
    constexpr double second = 0.48829;
    constexpr double third = 0.14128;
    constexpr double fourth = 0.01168;

    const int size = static_cast<int>(signal.size());
    std::vector<std::complex<double>> data(signal.size());

    for (int index = 0; index < size; ++index)
    {
        const double angle = twoPi * index / size;
        const double window = first - second * std::cos(angle) + third * std::cos(2.0 * angle)
                              - fourth * std::cos(3.0 * angle);
        data[static_cast<std::size_t>(index)] = window * signal[static_cast<std::size_t>(index)];
    }

    Fft(size).forward(data);
    std::vector<double> magnitudes(signal.size() / 2);

    for (std::size_t index = 0; index < magnitudes.size(); ++index)
        magnitudes[index] = std::abs(data[index]);

    return magnitudes;
}

inline double loudestOutsideHarmonicsDecibels(const std::vector<float>& signal, double fundamental, double sampleRate,
                                              int firstExcludedHarmonic)
{
    constexpr int mainLobeBins = 6;
    const auto magnitudes = magnitudeSpectrum(signal);
    const double binWidth = sampleRate / static_cast<double>(signal.size());
    double reference = 0.0;
    double loudest = 0.0;

    for (std::size_t bin = 0; bin < magnitudes.size(); ++bin)
    {
        const double harmonic = std::round(static_cast<double>(bin) * binWidth / fundamental);
        const double distance = std::abs(static_cast<double>(bin) - harmonic * fundamental / binWidth);
        const bool nearHarmonic = distance <= mainLobeBins;

        if (nearHarmonic && harmonic == 1.0)
            reference = std::max(reference, magnitudes[bin]);

        const bool allowed = nearHarmonic && harmonic < firstExcludedHarmonic;

        if (!allowed && bin > mainLobeBins)
            loudest = std::max(loudest, magnitudes[bin]);
    }

    return gainToDecibels(loudest / reference);
}
}
