#include "Core/Wave/WavetableBank.h"
#include "Ui/Editor.h"
#include "UiSupport.h"
#include "Visual/GlCanvas.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

TEST_CASE("Wavetable and scope geometry stays inside its area", "[visual]")
{
    ASM::Mesh mesh;
    const juce::Rectangle<float> area{-1.0f, -1.0f, 2.0f, 2.0f};
    const auto& table = ASM::WavetableBank::shared().table(1);
    ASM::addWavetable(mesh, table, 0.5f, true, area);
    const auto frames = static_cast<std::size_t>(std::min(table.frameCount(), ASM::displayedFrames));
    CHECK(mesh.strips.size() == frames + ASM::highlightPasses);

    std::array<float, 1024> samples{};
    samples.fill(4.0f);
    ASM::addScope(mesh, samples.data(), static_cast<int>(samples.size()), area);

    for (const auto& vertex : mesh.vertices)
    {
        REQUIRE(std::abs(vertex.x) <= 1.0f);
        REQUIRE(std::abs(vertex.y) <= 1.0f);
    }

    ASM::Mesh disabled;
    ASM::addWavetable(disabled, table, 0.5f, false, area);
    CHECK(disabled.strips.size() == frames);
}

TEST_CASE("The fallback replaces an unsupported OpenGL version", "[visual]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    ASM::GlCanvas canvas;
    canvas.setSize(400, 300);
    CHECK_FALSE(canvas.showsFallback());
    CHECK(canvas.acceptVersion(4, 6));
    CHECK_FALSE(canvas.acceptVersion(1, 1));
    CHECK(canvas.showsFallback());

    ASM::GlCanvas forced;
    forced.forceUnsupported = true;
    forced.setSize(400, 300);
    CHECK_FALSE(forced.acceptVersion(4, 6));
    CHECK(forced.showsFallback());
    TestSupport::snapshot(forced, "fallback");
}

TEST_CASE("The OpenGL view draws on a real context", "[.gl]")
{
    const juce::ScopedJuceInitialiser_GUI gui;
    ASM::GlCanvas canvas;
    ASM::VisualState state;
    state.tables = {1, 14};
    state.positions = {0.5f, 0.2f};
    state.enabled = {true, true};

    for (std::size_t index = 0; index < state.snapshot.scope.size(); ++index)
        state.snapshot.scope[index] = 0.7f * std::sin(static_cast<float>(index) * 0.03f);

    canvas.update(state);
    canvas.setSize(1264, 544);
    canvas.addToDesktop(0);
    canvas.setVisible(true);
    juce::Image image;

    for (int attempt = 0; attempt < 250 && image.isNull() && !canvas.showsFallback(); ++attempt)
    {
        canvas.requestCapture();
        juce::Thread::sleep(20);
        image = canvas.capture();
    }

    REQUIRE(image.isValid());
    int lit = 0;

    for (int y = 0; y < image.getHeight(); ++y)
        for (int x = 0; x < image.getWidth(); ++x)
            lit += image.getPixelAt(x, y).getBrightness() > 0.4f ? 1 : 0;

    CHECK(lit > 2000);

    const juce::File file = juce::File(juce::String(ASM_SNAPSHOT_DIR)).getChildFile("gl_view.png");
    file.deleteFile();
    juce::FileOutputStream stream(file);
    juce::PNGImageFormat().writeImageToStream(image, stream);
}
