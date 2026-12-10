#pragma once

#include <array>
#include <vector>

namespace ASM
{
enum class FilterType
{
    lowPass12,
    lowPass24,
    highPass12,
    highPass24,
    bandPass12,
    notch,
    combPositive,
    combNegative,
    formant
};

enum class FilterRouting
{
    serial,
    parallel
};

struct FilterSettings
{
    bool on = false;
    FilterType type = FilterType::lowPass24;
    float cutoff = 20000.0f;
    float resonance = 0.0f;
    float drive = 0.0f;
    float keyTracking = 0.0f;
    float mix = 1.0f;
    float note = 60.0f;
};

inline constexpr float lowestCutoff = 20.0f;
inline constexpr float highestCutoff = 20000.0f;
inline constexpr int filterChannels = 2;
inline constexpr int formantBands = 3;

class StateVariable
{
public:
    struct Outputs
    {
        float low;
        float band;
        float high;
    };

    void reset() noexcept;
    void set(double cutoff, double quality, double sampleRate) noexcept;
    Outputs process(float input, int channel) noexcept;
    float damping() const noexcept { return k; }

private:
    float k = 1.0f;
    float a1 = 0.0f;
    float a2 = 0.0f;
    float a3 = 0.0f;
    std::array<float, filterChannels> first{};
    std::array<float, filterChannels> second{};
};

class Filter
{
public:
    void prepare(double sampleRate);
    void reset() noexcept;
    void set(const FilterSettings& settings) noexcept;
    void process(float& left, float& right) noexcept;

private:
    float processChannel(float input, int channel) noexcept;
    float comb(float input, int channel) noexcept;

    FilterType type = FilterType::lowPass24;
    bool active = false;
    float drive = 0.0f;
    float mix = 1.0f;
    float combDelay = 100.0f;
    float combFeedback = 0.0f;
    int combWrite = 0;
    double sampleRate = 48000.0;
    std::array<StateVariable, formantBands> sections{};
    std::array<std::vector<float>, filterChannels> delays;
};

class FilterPair
{
public:
    void prepare(double sampleRate);
    void reset() noexcept;
    void set(const FilterSettings& first, const FilterSettings& second, FilterRouting routing) noexcept;
    void process(float* left, float* right, const float* direct, int count) noexcept;

private:
    Filter firstFilter;
    Filter secondFilter;
    FilterRouting routing = FilterRouting::serial;
    bool firstOn = false;
    bool secondOn = false;
};
}
