#pragma once

namespace ASM
{
struct EnvelopeSettings
{
    float attack = 0.005f;
    float decay = 0.2f;
    float sustain = 0.8f;
    float release = 0.2f;
    float curve = 0.0f;
};

class Envelope
{
public:
    static constexpr double minimumSeconds = 0.001;

    void prepare(double sampleRate) noexcept;
    void set(const EnvelopeSettings& settings) noexcept;
    void reset() noexcept;
    void noteOn() noexcept;
    void noteOff() noexcept;
    void kill(double seconds) noexcept;
    float next() noexcept;

    float value() const noexcept { return level; }
    bool isActive() const noexcept { return stage != Stage::idle; }
    bool isReleasing() const noexcept { return stage == Stage::release; }

private:
    enum class Stage
    {
        idle,
        attack,
        decay,
        sustain,
        release
    };

    void enter(Stage next) noexcept;
    double stepFor(double seconds) const noexcept;
    float shape(double position) const noexcept;

    Stage stage = Stage::idle;
    double sampleRate = 48000.0;
    double progress = 0.0;
    double attackStep = 0.0;
    double decayStep = 0.0;
    double releaseStep = 0.0;
    double activeReleaseStep = 0.0;
    float sustain = 1.0f;
    float curve = 0.0f;
    float level = 0.0f;
    float from = 0.0f;
};
}
