#include "Plugin/Processor.h"

#include "Core/Product.h"
#include "Core/Wave/WavetableBank.h"
#include "Ui/Editor.h"

namespace ASM
{
namespace
{
juce::String toString(std::string_view text)
{
    return juce::String::fromUTF8(text.data(), static_cast<int>(text.size()));
}
}

Processor::Processor()
    : juce::AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void Processor::prepareToPlay(double, int)
{
    WavetableBank::shared();
}

void Processor::releaseResources()
{
}

bool Processor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Processor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    audio.clear();
}

juce::AudioProcessorEditor* Processor::createEditor()
{
    return new Editor(*this);
}

bool Processor::hasEditor() const
{
    return true;
}

const juce::String Processor::getName() const
{
    return toString(productName());
}

bool Processor::acceptsMidi() const
{
    return true;
}

bool Processor::producesMidi() const
{
    return false;
}

double Processor::getTailLengthSeconds() const
{
    return 0.0;
}

int Processor::getNumPrograms()
{
    return 1;
}

int Processor::getCurrentProgram()
{
    return 0;
}

void Processor::setCurrentProgram(int)
{
}

const juce::String Processor::getProgramName(int)
{
    return "Default";
}

void Processor::changeProgramName(int, const juce::String&)
{
}

void Processor::getStateInformation(juce::MemoryBlock&)
{
}

void Processor::setStateInformation(const void*, int)
{
}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ASM::Processor();
}
