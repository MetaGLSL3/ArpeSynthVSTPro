#pragma once

#include "Core/Wave/Wavetable.h"

#include <string_view>
#include <vector>

namespace ASM
{
enum class FactoryTable
{
    basicShapes,
    sawStack,
    squarePwm,
    triangleFold,
    harmonicSweep,
    oddHarmonics,
    octaveBlocks,
    organDrawbars,
    vowelMorph,
    choir,
    reese,
    growl,
    acid,
    metallic,
    bell,
    glass,
    fmUnison,
    fmOctave,
    fmSeventh,
    syncSaw,
    syncSquare,
    bitSteps,
    combSeries,
    formantSweep,
    spectralNoise,
    digitalGrit,
    softPad,
    stringEnsemble,
    brass,
    pluckHarmonics,
    electricKeys,
    subHarmonics,
    count
};

inline constexpr int factoryTableCount = static_cast<int>(FactoryTable::count);

class WavetableBank
{
public:
    WavetableBank();

    static const WavetableBank& shared();
    static std::string_view name(int index) noexcept;

    const Wavetable& table(int index) const noexcept;

private:
    std::vector<Wavetable> tables;
};
}
