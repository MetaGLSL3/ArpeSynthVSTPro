#pragma once

#include "Core/Fx/Chorus.h"
#include "Core/Fx/Delay.h"
#include "Core/Fx/Distortion.h"
#include "Core/Fx/Reverb.h"
#include "Core/Library/Patch.h"
#include "Core/Voice/ModMatrix.h"

namespace ASM
{
class FxChain
{
public:
    void prepare(double sampleRate);
    void reset() noexcept;
    void set(const Patch& patch, const ModOffsets& offsets, double bpm) noexcept;
    void process(float* left, float* right, int count) noexcept;

private:
    Distortion distortion;
    Chorus chorus;
    Delay delay;
    Reverb reverb;
};
}
