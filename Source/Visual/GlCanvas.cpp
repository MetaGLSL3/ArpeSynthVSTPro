#include "Visual/GlCanvas.h"

#include "BinaryData.h"
#include "Core/Wave/WavetableBank.h"
#include "Ui/Theme.h"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace ASM
{
namespace
{
constexpr float fallbackFont = 18.0f;
constexpr int bytesPerPixel = 4;
const juce::Rectangle<float> firstTableArea{-1.0f, -0.3f, 1.0f, 1.3f};
const juce::Rectangle<float> secondTableArea{0.0f, -0.3f, 1.0f, 1.3f};
const juce::Rectangle<float> scopeArea{-0.97f, -0.96f, 1.94f, 0.6f};

bool functionsAvailable() noexcept
{
    using namespace juce::gl;
    return glGenVertexArrays != nullptr && glBindVertexArray != nullptr && glGenBuffers != nullptr
           && glBindBuffer != nullptr && glBufferData != nullptr && glDrawArrays != nullptr
           && glVertexAttribPointer != nullptr && glEnableVertexAttribArray != nullptr
           && glBindAttribLocation != nullptr && glReadPixels != nullptr;
}
}

GlCanvas::GlCanvas()
{
    setTitle("Wavetable and scope view");
    setOpaque(true);
    fallback.setText("Visual engine unavailable", juce::dontSendNotification);
    fallback.setJustificationType(juce::Justification::centred);
    fallback.setFont(juce::FontOptions(fallbackFont, juce::Font::bold));
    fallback.setColour(juce::Label::textColourId, Palette::amber);
    fallback.setColour(juce::Label::backgroundColourId, Palette::well);
    addChildComponent(fallback);

    context.setPreferredVersion({requiredMajor, requiredMinor});
    context.setPreferredProfile(juce::OpenGLProfile::core);
    context.setRenderer(this);
    context.setComponentPaintingEnabled(false);
    context.setContinuousRepainting(true);
    context.attachTo(*this);
}

GlCanvas::~GlCanvas()
{
    context.detach();
    masterReference.clear();
}

void GlCanvas::resized()
{
    fallback.setBounds(getLocalBounds());
}

void GlCanvas::update(const VisualState& state)
{
    const juce::ScopedLock lock(stateLock);
    shared = state;
}

bool GlCanvas::acceptVersion(int major, int minor)
{
    const bool recent = major > requiredMajor || (major == requiredMajor && minor >= requiredMinor);

    if (recent && !forceUnsupported)
        return true;

    fail();
    return false;
}

void GlCanvas::fail()
{
    usable.store(false);

    if (juce::MessageManager::getInstance()->isThisTheMessageThread())
    {
        showFallback();
        return;
    }

    juce::MessageManager::callAsync([safe = juce::WeakReference<GlCanvas>(this)]
    {
        if (safe != nullptr)
            safe->showFallback();
    });
}

void GlCanvas::showFallback()
{
    context.detach();
    fallback.setVisible(true);
    repaint();
}

juce::Image GlCanvas::capture() const
{
    const juce::ScopedLock lock(captureLock);
    return captured;
}

void GlCanvas::newOpenGLContextCreated()
{
    const auto version = context.getVersion();

    if (!acceptVersion(version.major, version.minor))
        return;

    if (functionsAvailable() && createResources())
        usable.store(true);
    else
        fail();
}

bool GlCanvas::createResources()
{
    using namespace juce::gl;
    program = std::make_unique<juce::OpenGLShaderProgram>(context);
    const juce::String vertex(juce::CharPointer_UTF8(ASMAssets::line_vert), static_cast<std::size_t>(ASMAssets::line_vertSize));
    const juce::String fragment(juce::CharPointer_UTF8(ASMAssets::line_frag), static_cast<std::size_t>(ASMAssets::line_fragSize));

    if (!program->addVertexShader(vertex) || !program->addFragmentShader(fragment))
        return false;

    glBindAttribLocation(program->getProgramID(), 0, "position");
    glBindAttribLocation(program->getProgramID(), 1, "colour");

    if (!program->link())
        return false;

    glGenVertexArrays(1, &vertexArray);
    glGenBuffers(1, &vertexBuffer);
    return vertexArray != 0 && vertexBuffer != 0;
}

void GlCanvas::buildMesh(const VisualState& state)
{
    const auto& bank = WavetableBank::shared();
    mesh.clear();

    for (std::size_t which = 0; which < state.tables.size(); ++which)
        addWavetable(mesh, bank.table(state.tables[which]), state.positions[which], state.enabled[which],
                     which == 0 ? firstTableArea : secondTableArea);

    addScope(mesh, state.snapshot.scope.data(), scopeLength, scopeArea);
}

void GlCanvas::renderOpenGL()
{
    using namespace juce::gl;
    juce::OpenGLHelpers::clear(Palette::well);

    if (!usable.load())
        return;

    {
        const juce::ScopedLock lock(stateLock);
        drawn = shared;
    }

    buildMesh(drawn);
    const auto scale = static_cast<float>(context.getRenderingScale());
    const int width = juce::roundToInt(scale * static_cast<float>(getWidth()));
    const int height = juce::roundToInt(scale * static_cast<float>(getHeight()));
    glViewport(0, 0, width, height);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    program->use();
    glBindVertexArray(vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(Vertex)), mesh.vertices.data(),
                 GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, red)));

    for (const auto& strip : mesh.strips)
        glDrawArrays(GL_LINE_STRIP, strip.first, strip.count);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    if (captureWanted.exchange(false))
        readPixels(width, height);
}

void GlCanvas::readPixels(int width, int height)
{
    using namespace juce::gl;

    if (width <= 0 || height <= 0)
        return;

    std::vector<juce::uint8> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * bytesPerPixel);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    juce::Image image(juce::Image::ARGB, width, height, true);

    for (int y = 0; y < height; ++y)
    {
        const auto* row = pixels.data() + static_cast<std::size_t>(height - 1 - y) * static_cast<std::size_t>(width) * bytesPerPixel;

        for (int x = 0; x < width; ++x)
            image.setPixelAt(x, y, juce::Colour(row[x * bytesPerPixel], row[x * bytesPerPixel + 1], row[x * bytesPerPixel + 2]));
    }

    const juce::ScopedLock lock(captureLock);
    captured = image;
}

void GlCanvas::openGLContextClosing()
{
    using namespace juce::gl;
    usable.store(false);
    program.reset();

    if (vertexBuffer != 0)
        glDeleteBuffers(1, &vertexBuffer);

    if (vertexArray != 0)
        glDeleteVertexArrays(1, &vertexArray);

    vertexBuffer = 0;
    vertexArray = 0;
}
}
