#include "Core/Wave/WavetableBank.h"

#include "Core/Dsp/Math.h"
#include "Core/Dsp/Random.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace ASM
{
namespace
{
constexpr int shortMorph = 16;
constexpr int longMorph = 32;
constexpr int highestHarmonic = harmonicLimit - 1;

using Frames = std::vector<std::vector<float>>;

template <typename Shape>
Frames fromWaveform(int frames, Shape shape)
{
    Frames result(static_cast<std::size_t>(frames), std::vector<float>(frameSize));

    for (int frame = 0; frame < frames; ++frame)
    {
        const double morph = static_cast<double>(frame) / (frames - 1);

        for (int index = 0; index < frameSize; ++index)
        {
            const double phase = static_cast<double>(index) / frameSize;
            result[static_cast<std::size_t>(frame)][static_cast<std::size_t>(index)] =
                static_cast<float>(shape(phase, morph));
        }
    }

    return result;
}

template <typename Amplitude>
Frames fromHarmonics(int frames, int harmonics, Amplitude amplitude)
{
    std::vector<double> sine(frameSize);

    for (int index = 0; index < frameSize; ++index)
        sine[static_cast<std::size_t>(index)] = std::sin(twoPi * index / frameSize);

    Frames result(static_cast<std::size_t>(frames), std::vector<float>(frameSize));

    for (int frame = 0; frame < frames; ++frame)
    {
        const double morph = static_cast<double>(frame) / (frames - 1);
        std::vector<double> sum(frameSize, 0.0);

        for (int harmonic = 1; harmonic <= harmonics; ++harmonic)
        {
            const double level = amplitude(harmonic, morph);

            if (level == 0.0)
                continue;

            for (int index = 0; index < frameSize; ++index)
                sum[static_cast<std::size_t>(index)] +=
                    level * sine[static_cast<std::size_t>((harmonic * index) % frameSize)];
        }

        std::transform(sum.begin(), sum.end(), result[static_cast<std::size_t>(frame)].begin(),
                       [](double value) { return static_cast<float>(value); });
    }

    return result;
}

double peakAround(double harmonic, double centre, double width) noexcept
{
    const double distance = (harmonic - centre) / width;
    return std::exp(-distance * distance);
}

double sineShape(int harmonic) noexcept
{
    return harmonic == 1 ? 1.0 : 0.0;
}

double triangleShape(int harmonic) noexcept
{
    if (harmonic % 2 == 0)
        return 0.0;

    const double sign = (harmonic / 2) % 2 == 0 ? 1.0 : -1.0;
    return sign / (static_cast<double>(harmonic) * harmonic);
}

double sawShape(int harmonic) noexcept
{
    return 1.0 / harmonic;
}

double squareShape(int harmonic) noexcept
{
    return harmonic % 2 == 0 ? 0.0 : 1.0 / harmonic;
}

double basicShape(int harmonic, double morph) noexcept
{
    constexpr int shapes = 3;
    const double position = morph * shapes;
    const int lower = std::min(static_cast<int>(position), shapes - 1);
    const double blend = position - lower;
    const std::array<double, shapes + 1> amplitudes{sineShape(harmonic), triangleShape(harmonic), sawShape(harmonic),
                                                    squareShape(harmonic)};
    return amplitudes[static_cast<std::size_t>(lower)] * (1.0 - blend)
           + amplitudes[static_cast<std::size_t>(lower + 1)] * blend;
}

struct Vowel
{
    double first;
    double second;
    double third;
};

constexpr std::array<Vowel, 5> vowels{{{7.0, 11.0, 26.0}, {5.0, 18.0, 25.0}, {3.0, 23.0, 30.0},
                                       {5.0, 8.0, 24.0}, {3.0, 7.0, 22.0}}};

double vowelAmplitude(int harmonic, double morph, double width) noexcept
{
    const double position = morph * (vowels.size() - 1);
    const auto lower = std::min(static_cast<std::size_t>(position), vowels.size() - 2);
    const double blend = position - static_cast<double>(lower);
    const auto mix = [blend](double from, double to) { return from + (to - from) * blend; };
    const Vowel& from = vowels[lower];
    const Vowel& to = vowels[lower + 1];
    const double envelope = peakAround(harmonic, mix(from.first, to.first), width)
                            + 0.6 * peakAround(harmonic, mix(from.second, to.second), width)
                            + 0.3 * peakAround(harmonic, mix(from.third, to.third), width);
    return (envelope + 0.02) / std::sqrt(static_cast<double>(harmonic));
}

double frequencyModulation(double phase, double depth, double ratio) noexcept
{
    return std::sin(twoPi * phase + depth * std::sin(twoPi * ratio * phase));
}

double fold(double value) noexcept
{
    return std::sin(value * pi / 2.0);
}

Frames organ()
{
    constexpr std::array<int, 9> drawbars{1, 3, 2, 4, 6, 8, 10, 12, 16};
    return fromHarmonics(shortMorph, 16, [&drawbars](int harmonic, double morph)
    {
        for (std::size_t index = 0; index < drawbars.size(); ++index)
            if (drawbars[index] == harmonic)
                return 0.25 + 0.75 * peakAround(static_cast<double>(index), morph * (drawbars.size() - 1), 2.5);

        return 0.0;
    });
}

Frames spectralNoise()
{
    constexpr int harmonics = 256;
    constexpr std::uint64_t seed = 0x5eed;
    Random random(seed);
    std::array<double, harmonics + 1> start{};
    std::array<double, harmonics + 1> finish{};

    for (int harmonic = 1; harmonic <= harmonics; ++harmonic)
    {
        start[static_cast<std::size_t>(harmonic)] = random.bipolar();
        finish[static_cast<std::size_t>(harmonic)] = random.bipolar();
    }

    return fromHarmonics(shortMorph, harmonics, [&](int harmonic, double morph)
    {
        const auto index = static_cast<std::size_t>(harmonic);
        const double value = start[index] + (finish[index] - start[index]) * morph;
        return value / std::sqrt(static_cast<double>(harmonic));
    });
}

Frames build(FactoryTable table)
{
    switch (table)
    {
        case FactoryTable::basicShapes:
            return fromHarmonics(shortMorph, highestHarmonic, basicShape);

        case FactoryTable::sawStack:
            return fromHarmonics(shortMorph, highestHarmonic, [](int harmonic, double morph)
            {
                const double octave = harmonic % 2 == 0 ? 2.0 * morph / harmonic : 0.0;
                const double twelfth = harmonic % 3 == 0 ? 1.5 * morph / harmonic : 0.0;
                return sawShape(harmonic) + octave + twelfth;
            });

        case FactoryTable::squarePwm:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                return phase < 0.5 - 0.45 * morph ? 1.0 : -1.0;
            });

        case FactoryTable::triangleFold:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                const double triangle = 1.0 - 4.0 * std::abs(phase - 0.5);
                return fold(triangle * (1.0 + 6.0 * morph));
            });

        case FactoryTable::harmonicSweep:
            return fromHarmonics(longMorph, 64, [](int harmonic, double morph)
            {
                return peakAround(harmonic, 1.0 + 40.0 * morph, 2.0) + (harmonic == 1 ? 0.5 : 0.0);
            });

        case FactoryTable::oddHarmonics:
            return fromHarmonics(shortMorph, 255, [](int harmonic, double morph)
            {
                return harmonic % 2 == 0 ? 0.0 : std::pow(harmonic, -(2.0 - 1.5 * morph));
            });

        case FactoryTable::octaveBlocks:
            return fromHarmonics(shortMorph, 128, [](int harmonic, double morph)
            {
                if ((harmonic & (harmonic - 1)) != 0)
                    return 0.0;

                return 0.2 + peakAround(std::log2(harmonic), 7.0 * morph, 1.2);
            });

        case FactoryTable::organDrawbars:
            return organ();

        case FactoryTable::vowelMorph:
            return fromHarmonics(longMorph, 96, [](int harmonic, double morph)
            {
                return vowelAmplitude(harmonic, morph, 2.0);
            });

        case FactoryTable::choir:
            return fromHarmonics(longMorph, 96, [](int harmonic, double morph)
            {
                return vowelAmplitude(harmonic, morph, 4.0) * (1.0 + 0.3 * std::cos(harmonic * 2.4));
            });

        case FactoryTable::reese:
            return fromHarmonics(longMorph, 255, [](int harmonic, double morph)
            {
                return std::cos(pi * morph * harmonic * 0.13) / harmonic;
            });

        case FactoryTable::growl:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                const double carrier = frequencyModulation(phase, 1.0 + 4.0 * morph, 3.0);
                return std::tanh(2.5 * carrier + std::sin(twoPi * phase * 2.0) * morph);
            });

        case FactoryTable::acid:
            return fromHarmonics(longMorph, 255, [](int harmonic, double morph)
            {
                return sawShape(harmonic) * (1.0 + 5.0 * peakAround(harmonic, 2.0 + 30.0 * morph, 2.5));
            });

        case FactoryTable::metallic:
            return fromHarmonics(shortMorph, 64, [](int harmonic, double morph)
            {
                const bool partial = harmonic == 1 || harmonic % 7 == 0 || harmonic % 11 == 0 || harmonic % 17 == 0;
                return partial ? std::pow(harmonic, -(1.0 - 0.7 * morph)) : 0.0;
            });

        case FactoryTable::bell:
            return fromHarmonics(shortMorph, 32, [](int harmonic, double morph)
            {
                constexpr std::array<int, 7> partials{1, 3, 5, 9, 14, 19, 27};

                for (std::size_t index = 0; index < partials.size(); ++index)
                    if (partials[index] == harmonic)
                        return std::exp(-static_cast<double>(index) * (1.0 - morph) * 0.7);

                return 0.0;
            });

        case FactoryTable::glass:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                return std::sin(twoPi * phase) + 0.4 * std::sin(twoPi * phase * 9.0) * morph
                       + 0.25 * std::sin(twoPi * phase * 13.0) * (1.0 - morph);
            });

        case FactoryTable::fmUnison:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                return frequencyModulation(phase, 5.0 * morph, 1.0);
            });

        case FactoryTable::fmOctave:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                return frequencyModulation(phase, 5.0 * morph, 2.0);
            });

        case FactoryTable::fmSeventh:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                return frequencyModulation(phase, 3.0 * morph, 7.0);
            });

        case FactoryTable::syncSaw:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                const double slave = phase * (1.0 + 5.0 * morph);
                return 2.0 * (slave - std::floor(slave)) - 1.0;
            });

        case FactoryTable::syncSquare:
            return fromWaveform(longMorph, [](double phase, double morph)
            {
                const double slave = phase * (1.0 + 5.0 * morph);
                return slave - std::floor(slave) < 0.5 ? 1.0 : -1.0;
            });

        case FactoryTable::bitSteps:
            return fromWaveform(shortMorph, [](double phase, double morph)
            {
                const double steps = std::round(32.0 - 29.0 * morph);
                return std::sin(twoPi * std::floor(phase * steps) / steps);
            });

        case FactoryTable::combSeries:
            return fromHarmonics(longMorph, 255, [](int harmonic, double morph)
            {
                return std::abs(std::cos(pi * harmonic * (0.05 + 0.4 * morph))) / harmonic;
            });

        case FactoryTable::formantSweep:
            return fromHarmonics(longMorph, 128, [](int harmonic, double morph)
            {
                return peakAround(harmonic, 3.0 + 40.0 * morph, 4.0) + 0.3 / harmonic;
            });

        case FactoryTable::spectralNoise:
            return spectralNoise();

        case FactoryTable::digitalGrit:
            return fromWaveform(shortMorph, [](double phase, double morph)
            {
                const int step = static_cast<int>(phase * 64.0);
                const int mask = 1 + static_cast<int>(62.0 * morph);
                return ((step ^ mask) % 64) / 31.5 - 1.0;
            });

        case FactoryTable::softPad:
            return fromHarmonics(shortMorph, 32, [](int harmonic, double morph)
            {
                return std::exp(-(harmonic - 1) * (0.7 - 0.5 * morph)) / std::sqrt(static_cast<double>(harmonic));
            });

        case FactoryTable::stringEnsemble:
            return fromHarmonics(shortMorph, 255, [](int harmonic, double morph)
            {
                return (1.0 + 0.5 * std::sin(harmonic * (1.7 + morph))) / std::pow(harmonic, 1.1);
            });

        case FactoryTable::brass:
            return fromHarmonics(shortMorph, 128, [](int harmonic, double morph)
            {
                const double rolloff = 4.0 + 28.0 * morph;
                return std::exp(-harmonic / rolloff) / std::sqrt(static_cast<double>(harmonic));
            });

        case FactoryTable::pluckHarmonics:
            return fromHarmonics(shortMorph, 128, [](int harmonic, double morph)
            {
                return std::sin(pi * harmonic * (0.12 + 0.3 * morph)) / (static_cast<double>(harmonic) * std::sqrt(harmonic));
            });

        case FactoryTable::electricKeys:
            return fromWaveform(shortMorph, [](double phase, double morph)
            {
                return frequencyModulation(phase, 0.3 + 1.5 * morph, 1.0)
                       + 0.15 * morph * std::sin(twoPi * phase * 14.0);
            });

        case FactoryTable::subHarmonics:
        case FactoryTable::count:
            break;
    }

    return fromHarmonics(shortMorph, 8, [](int harmonic, double morph)
    {
        return std::pow(0.15 + 0.6 * morph, harmonic - 1);
    });
}

constexpr std::array<std::string_view, factoryTableCount> tableNames{
    "Basic Shapes", "Saw Stack", "Square PWM", "Triangle Fold", "Harmonic Sweep", "Odd Harmonics",
    "Octave Blocks", "Organ Drawbars", "Vowel Morph", "Choir", "Reese", "Growl", "Acid", "Metallic", "Bell",
    "Glass", "FM Sine 1:1", "FM Sine 1:2", "FM Sine 1:7", "Sync Saw", "Sync Square", "Bit Steps", "Comb Series",
    "Formant Sweep", "Spectral Noise", "Digital Grit", "Soft Pad", "String Ensemble", "Brass", "Pluck Harmonics",
    "Electric Keys", "Sub Harmonics"};

std::size_t clampedIndex(int index) noexcept
{
    return static_cast<std::size_t>(std::clamp(index, 0, factoryTableCount - 1));
}
}

WavetableBank::WavetableBank()
{
    tables.reserve(factoryTableCount);

    for (int index = 0; index < factoryTableCount; ++index)
        tables.emplace_back(build(static_cast<FactoryTable>(index)));
}

const WavetableBank& WavetableBank::shared()
{
    static const WavetableBank bank;
    return bank;
}

std::string_view WavetableBank::name(int index) noexcept
{
    return tableNames[clampedIndex(index)];
}

const Wavetable& WavetableBank::table(int index) const noexcept
{
    return tables[clampedIndex(index)];
}
}
