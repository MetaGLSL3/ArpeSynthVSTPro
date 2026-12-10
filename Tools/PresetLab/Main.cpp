#include "Core/Dsp/Fft.h"
#include "Core/Engine.h"
#include "Core/Library/ParameterTable.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <iostream>
#include <memory>
#include <numbers>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace
{
constexpr double sampleRate = 48000.0;
constexpr int blockSize = 512;
constexpr float renderVolume = -24.0f;
constexpr float velocity = 0.8f;
constexpr double analysedRelease = 2.0;
constexpr double tailDelay = 10.0;
constexpr double tailLength = 0.1;
constexpr double leadLength = 0.5;
constexpr double loudnessWindow = 0.4;
constexpr double attackWindow = 0.01;
constexpr double attackShare = 0.9;
constexpr double quietStop = 2.5;
constexpr double quietLevel = 1.6e-5;
constexpr double floorLevel = -200.0;
constexpr int fftSize = 4096;
constexpr int bandCount = 24;
constexpr int envelopeSegments = 8;
constexpr int centroidWindows = 3;
constexpr double lowestBand = 30.0;
constexpr double highestBand = 18000.0;
constexpr double bandFloor = -60.0;
constexpr double envelopeFloor = -48.0;

struct Candidate
{
    double hold = 2.0;
    std::vector<int> notes;
    ASM::Patch patch = ASM::Patch::defaults();
};

struct Render
{
    std::vector<double> mono;
    std::vector<double> power;
    double peak = 0.0;
    double side = 0.0;
    double tail = 0.0;
    double lead = 0.0;
    bool finite = true;
};

double decibels(double value) noexcept
{
    return value > 0.0 ? std::max(floorLevel, 20.0 * std::log10(value)) : floorLevel;
}

std::size_t samples(double seconds) noexcept
{
    return static_cast<std::size_t>(seconds * sampleRate);
}

bool parseCandidate(const std::string& line, Candidate& candidate)
{
    std::istringstream stream(line);
    std::string notes;

    if (!(stream >> candidate.hold >> notes))
        return false;

    std::istringstream noteStream(notes);

    for (std::string note; std::getline(noteStream, note, ',');)
        candidate.notes.push_back(std::stoi(note));

    for (std::string pair; stream >> pair;)
    {
        const auto separator = pair.find('=');
        const int index = separator == std::string::npos ? -1 : ASM::findParameter(pair.substr(0, separator));

        if (index < 0)
            return false;

        candidate.patch.set(index, std::stof(pair.substr(separator + 1)));
    }

    return true;
}

Render render(const Candidate& candidate)
{
    auto engine = std::make_unique<ASM::Engine>();
    engine->prepare(sampleRate);
    ASM::Patch patch = candidate.patch;
    patch.set(ASM::Index::master + ASM::Field::masterVolume, renderVolume);
    engine->setPatch(patch);

    const ASM::Transport transport{false, patch.get(ASM::Index::arp + ASM::Field::arpTempo), 0.0};
    const std::size_t release = samples(candidate.hold);
    const std::size_t analysed = release + samples(analysedRelease);
    const std::size_t tailStart = release + samples(tailDelay);
    const std::size_t total = tailStart + samples(tailLength);

    Render result;
    result.mono.reserve(analysed);
    result.power.reserve(analysed);
    std::array<float, blockSize> left{};
    std::array<float, blockSize> right{};
    std::vector<ASM::Event> events;
    std::size_t position = 0;
    std::size_t quiet = 0;
    bool released = false;

    for (const int note : candidate.notes)
        events.push_back({0, ASM::EventType::noteOn, note, velocity});

    while (position < total)
    {
        if (!released && position >= release)
        {
            released = true;

            for (const int note : candidate.notes)
                events.push_back({0, ASM::EventType::noteOff, note, 0.0f});
        }

        engine->process(left.data(), right.data(), blockSize, events.data(), static_cast<int>(events.size()), transport);
        events.clear();
        double blockPeak = 0.0;

        for (int index = 0; index < blockSize; ++index, ++position)
        {
            const double first = left[static_cast<std::size_t>(index)];
            const double second = right[static_cast<std::size_t>(index)];
            const double level = std::max(std::abs(first), std::abs(second));
            result.finite = result.finite && std::isfinite(first) && std::isfinite(second);
            blockPeak = std::max(blockPeak, level);

            if (position < analysed)
            {
                result.mono.push_back(0.5 * (first + second));
                result.power.push_back(0.5 * (first * first + second * second));
                result.side += 0.25 * (first - second) * (first - second);
            }

            if (position < samples(leadLength))
                result.lead = std::max(result.lead, level);

            if (position >= tailStart && position < total)
                result.tail = std::max(result.tail, level);

            result.peak = std::max(result.peak, level);
        }

        quiet = released && blockPeak < quietLevel ? quiet + blockSize : 0;

        if (quiet >= samples(quietStop))
            break;
    }

    result.mono.resize(analysed, 0.0);
    result.power.resize(analysed, 0.0);
    return result;
}

double loudest(const std::vector<double>& power, std::size_t window)
{
    double sum = 0.0;
    double best = 0.0;

    for (std::size_t index = 0; index < power.size(); ++index)
    {
        sum += power[index];

        if (index >= window)
            sum -= power[index - window];

        best = std::max(best, sum);
    }

    return std::sqrt(std::max(0.0, best) / static_cast<double>(window));
}

double attackSeconds(const std::vector<double>& power)
{
    const std::size_t window = samples(attackWindow);
    std::vector<double> levels;

    for (std::size_t start = 0; start + window <= power.size(); start += window)
    {
        double sum = 0.0;

        for (std::size_t index = start; index < start + window; ++index)
            sum += power[index];

        levels.push_back(sum);
    }

    const double highest = *std::max_element(levels.begin(), levels.end());
    const auto found = std::find_if(levels.begin(), levels.end(),
                                    [highest](double level) { return level >= highest * attackShare * attackShare; });
    return static_cast<double>(found - levels.begin()) * attackWindow;
}

std::vector<double> spectrum(const ASM::Fft& fft, const std::vector<double>& signal, std::size_t begin,
                             std::size_t end)
{
    std::vector<double> power(fftSize / 2, 0.0);
    std::vector<std::complex<double>> frame(fftSize);

    for (std::size_t start = begin; start < end; start += fftSize)
    {
        for (std::size_t index = 0; index < fftSize; ++index)
        {
            const double window =
                0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(index) / fftSize);
            frame[index] = start + index < end ? signal[start + index] * window : 0.0;
        }

        fft.forward(frame);

        for (std::size_t bin = 1; bin < power.size(); ++bin)
            power[bin] += std::norm(frame[bin]);
    }

    return power;
}

double binFrequency(std::size_t bin) noexcept
{
    return static_cast<double>(bin) * sampleRate / fftSize;
}

double centroid(const std::vector<double>& power)
{
    double total = 0.0;
    double weighted = 0.0;

    for (std::size_t bin = 1; bin < power.size(); ++bin)
    {
        total += power[bin];
        weighted += power[bin] * binFrequency(bin);
    }

    return total > 0.0 ? weighted / total : 0.0;
}

std::array<double, bandCount> bands(const std::vector<double>& power)
{
    std::array<double, bandCount> energies{};
    double total = 0.0;
    const double span = std::log(highestBand / lowestBand);

    for (std::size_t bin = 1; bin < power.size(); ++bin)
    {
        const double position = std::log(binFrequency(bin) / lowestBand) / span * bandCount;
        const int band = std::clamp(static_cast<int>(std::floor(position)), 0, bandCount - 1);
        energies[static_cast<std::size_t>(band)] += power[bin];
        total += power[bin];
    }

    for (auto& energy : energies)
        energy = total > 0.0 && energy > 0.0 ? std::max(bandFloor, 10.0 * std::log10(energy / total)) : bandFloor;

    return energies;
}

std::string analyse(const Candidate& candidate)
{
    const Render result = render(candidate);
    const ASM::Fft fft(fftSize);
    const std::size_t length = result.mono.size();
    double mean = 0.0;
    double energy = 0.0;

    for (std::size_t index = 0; index < length; ++index)
    {
        mean += result.mono[index];
        energy += result.power[index];
    }

    std::ostringstream line;
    line << (result.finite ? 1 : 0) << ' ' << decibels(result.peak) << ' '
         << decibels(loudest(result.power, samples(loudnessWindow))) << ' '
         << std::abs(mean / static_cast<double>(length)) << ' ' << attackSeconds(result.power) << ' '
         << decibels(result.lead) << ' ' << decibels(result.tail) << ' '
         << (energy > 0.0 ? result.side / energy : 0.0);

    for (int window = 0; window < centroidWindows; ++window)
    {
        const std::size_t begin = length * static_cast<std::size_t>(window) / centroidWindows;
        const std::size_t end = length * static_cast<std::size_t>(window + 1) / centroidWindows;
        line << ' ' << centroid(spectrum(fft, result.mono, begin, end));
    }

    for (const double value : bands(spectrum(fft, result.mono, 0, length)))
        line << ' ' << value;

    std::array<double, envelopeSegments> envelope{};

    for (std::size_t index = 0; index < length; ++index)
        envelope[index * envelopeSegments / length] += result.power[index];

    const double highest = *std::max_element(envelope.begin(), envelope.end());

    for (const double value : envelope)
        line << ' ' << (highest > 0.0 && value > 0.0 ? std::max(envelopeFloor, 10.0 * std::log10(value / highest))
                                                     : envelopeFloor);

    return line.str();
}

void printParameters()
{
    for (const auto& spec : ASM::parameterTable())
        std::printf("%s %d %.9g %.9g %.9g\n", spec.id.c_str(), spec.kind == ASM::ParameterKind::real ? 0 : 1,
                    static_cast<double>(spec.minimum), static_cast<double>(spec.maximum),
                    static_cast<double>(spec.defaultValue));
}
}

int main(int argumentCount, char** arguments)
{
    if (argumentCount > 1 && std::string(arguments[1]) == "--parameters")
    {
        printParameters();
        return 0;
    }

    std::vector<Candidate> candidates;

    for (std::string line; std::getline(std::cin, line);)
    {
        Candidate candidate;

        if (!parseCandidate(line, candidate))
        {
            std::cerr << "Invalid candidate: " << line << '\n';
            return 1;
        }

        candidates.push_back(std::move(candidate));
    }

    std::vector<std::string> results(candidates.size());
    std::atomic<std::size_t> next{0};
    std::vector<std::thread> workers;

    for (unsigned int worker = 0; worker < std::max(1u, std::thread::hardware_concurrency()); ++worker)
        workers.emplace_back([&candidates, &results, &next]
        {
            for (auto index = next++; index < candidates.size(); index = next++)
                results[index] = analyse(candidates[index]);
        });

    for (auto& worker : workers)
        worker.join();

    for (const auto& result : results)
        std::cout << result << '\n';

    return 0;
}
