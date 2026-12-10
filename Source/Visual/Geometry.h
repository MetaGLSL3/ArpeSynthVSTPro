#pragma once

#include "Core/Wave/Wavetable.h"

#include <juce_graphics/juce_graphics.h>

#include <array>
#include <vector>

namespace ASM
{
inline constexpr int displayedFrames = 32;
inline constexpr int displayedPoints = 128;
inline constexpr int highlightPasses = 3;

struct Vertex
{
    float x = 0.0f;
    float y = 0.0f;
    float red = 0.0f;
    float green = 0.0f;
    float blue = 0.0f;
    float alpha = 1.0f;
};

struct Strip
{
    int first = 0;
    int count = 0;
};

struct Mesh
{
    std::vector<Vertex> vertices;
    std::vector<Strip> strips;

    void clear()
    {
        vertices.clear();
        strips.clear();
    }

    void begin() { strips.push_back({static_cast<int>(vertices.size()), 0}); }

    void add(float x, float y, juce::Colour colour)
    {
        vertices.push_back({x, y, colour.getFloatRed(), colour.getFloatGreen(), colour.getFloatBlue(),
                            colour.getFloatAlpha()});
        ++strips.back().count;
    }
};

void addWavetable(Mesh& mesh, const Wavetable& table, float position, bool enabled, juce::Rectangle<float> area);
void addScope(Mesh& mesh, const float* samples, int count, juce::Rectangle<float> area);
}
