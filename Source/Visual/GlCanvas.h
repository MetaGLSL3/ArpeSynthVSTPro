#pragma once

#include "Plugin/SnapshotBridge.h"
#include "Visual/Geometry.h"

#include <juce_opengl/juce_opengl.h>

#include <array>
#include <atomic>
#include <memory>

namespace ASM
{
struct VisualState
{
    UiSnapshot snapshot;
    std::array<int, oscillatorCount> tables{};
    std::array<float, oscillatorCount> positions{};
    std::array<bool, oscillatorCount> enabled{};
};

class GlCanvas final : public juce::Component, private juce::OpenGLRenderer
{
public:
    static constexpr int requiredMajor = 3;
    static constexpr int requiredMinor = 2;

    GlCanvas();
    ~GlCanvas() override;

    void resized() override;
    void update(const VisualState& state);
    bool acceptVersion(int major, int minor);
    bool showsFallback() const noexcept { return fallback.isVisible(); }
    void requestCapture() noexcept { captureWanted.store(true); }
    juce::Image capture() const;

    bool forceUnsupported = false;

private:
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;
    bool createResources();
    void buildMesh(const VisualState& state);
    void fail();
    void showFallback();
    void readPixels(int width, int height);

    juce::OpenGLContext context;
    juce::Label fallback;
    juce::CriticalSection stateLock;
    VisualState shared;
    VisualState drawn;
    Mesh mesh;
    std::unique_ptr<juce::OpenGLShaderProgram> program;
    GLuint vertexArray = 0;
    GLuint vertexBuffer = 0;
    std::atomic<bool> usable{false};
    std::atomic<bool> captureWanted{false};
    std::atomic<int> pixelWidth{0};
    std::atomic<int> pixelHeight{0};
    mutable juce::CriticalSection captureLock;
    juce::Image captured;

    JUCE_DECLARE_WEAK_REFERENCEABLE(GlCanvas)
};
}
