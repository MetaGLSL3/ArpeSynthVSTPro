#include "Visual/Geometry.h"

#include "Ui/Theme.h"

#include <algorithm>
#include <cmath>

namespace ASM
{
namespace
{
constexpr int displayLevel = 3;
constexpr float marginShare = 0.04f;
constexpr float widthShare = 0.68f;
constexpr float depthShiftX = 0.24f;
constexpr float baseHeight = 0.22f;
constexpr float depthShiftY = 0.45f;
constexpr float waveHeight = 0.2f;
constexpr float depthShrink = 0.25f;
constexpr float nearAlpha = 0.65f;
constexpr float farAlpha = 0.2f;
constexpr float highlightOffset = 0.004f;

float sampleAt(const Wavetable& table, int frame, int point)
{
    const int length = levelLength(displayLevel);
    return table.data(displayLevel, frame)[point * length / displayedPoints];
}

void addFrame(Mesh& mesh, const Wavetable& table, float framePosition, float depth, float lift,
              juce::Colour colour, juce::Rectangle<float> area)
{
    const int lower = std::clamp(static_cast<int>(framePosition), 0, table.frameCount() - 1);
    const int upper = std::min(lower + 1, table.frameCount() - 1);
    const float blend = framePosition - static_cast<float>(lower);
    mesh.begin();

    for (int point = 0; point <= displayedPoints; ++point)
    {
        const int wrapped = point % displayedPoints;
        const float value = sampleAt(table, lower, wrapped) * (1.0f - blend) + sampleAt(table, upper, wrapped) * blend;
        const float along = static_cast<float>(point) / displayedPoints;
        const float x = marginShare + widthShare * along + depthShiftX * depth;
        const float y = baseHeight + depthShiftY * depth + waveHeight * value * (1.0f - depthShrink * depth) + lift;
        mesh.add(area.getX() + area.getWidth() * x, area.getY() + area.getHeight() * y, colour);
    }
}
}

void addWavetable(Mesh& mesh, const Wavetable& table, float position, bool enabled, juce::Rectangle<float> area)
{
    const int frames = std::min(table.frameCount(), displayedFrames);
    const float last = static_cast<float>(table.frameCount() - 1);
    const auto body = enabled ? Palette::cyan : Palette::steelMid;

    for (int index = frames - 1; index >= 0; --index)
    {
        const float depth = frames > 1 ? static_cast<float>(index) / static_cast<float>(frames - 1) : 0.0f;
        const auto colour = body.withAlpha(nearAlpha + (farAlpha - nearAlpha) * depth);
        addFrame(mesh, table, depth * last, depth, 0.0f, colour, area);
    }

    if (!enabled)
        return;

    const float depth = std::clamp(position, 0.0f, 1.0f);

    for (int pass = 0; pass < highlightPasses; ++pass)
        addFrame(mesh, table, depth * last, depth, highlightOffset * static_cast<float>(pass - 1), Palette::amber, area);
}

void addScope(Mesh& mesh, const float* samples, int count, juce::Rectangle<float> area)
{
    const float middle = area.getCentreY();
    mesh.begin();
    mesh.add(area.getX(), middle, Palette::steelMid.withAlpha(0.35f));
    mesh.add(area.getRight(), middle, Palette::steelMid.withAlpha(0.35f));
    mesh.begin();

    for (int index = 0; index < count; ++index)
    {
        const float x = area.getX() + area.getWidth() * static_cast<float>(index) / static_cast<float>(count - 1);
        const float value = std::clamp(samples[index], -1.0f, 1.0f);
        mesh.add(x, middle + value * area.getHeight() * 0.5f, Palette::green);
    }
}
}
