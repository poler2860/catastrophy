#include "TestSupport.h"

#include <stdexcept>

namespace cp
{
// The test binary has no editor.
juce::AudioProcessorEditor* createPluginEditor (PluginProcessor&) { return nullptr; }
}

namespace cp::test
{

Rig::Rig (double sr, int block)
    : proc (std::make_unique<PluginProcessor>()), sampleRate (sr), blockSize (block)
{
    proc->setPlayConfigDetails (2, 2, sampleRate, blockSize);
    proc->prepareToPlay (sampleRate, blockSize);
}

void Rig::setParam (int slot, int index, float plain)
{
    const auto* desc = proc->getRegistry().find (proc->getBoard().typeOf (slot));
    if (desc == nullptr)
        throw std::runtime_error ("no pedal in slot");

    proc->getPool().parameter (slot, index).setValueNotifyingHost (desc->params[idx (index)].toNormalised (plain));
}

void Rig::setBypass (int slot, bool bypassed)
{
    proc->getPool().bypassParameter (slot).setValueNotifyingHost (bypassed ? 1.0f : 0.0f);
}

void Rig::setMix (int slot, float mix01)
{
    proc->getPool().mixParameter (slot).setValueNotifyingHost (mix01);
}

juce::AudioBuffer<float> Rig::run (const juce::AudioBuffer<float>& input)
{
    juce::AudioBuffer<float> out (input);
    juce::MidiBuffer midi;

    for (int start = 0; start < out.getNumSamples(); start += blockSize)
    {
        const int n = std::min (blockSize, out.getNumSamples() - start);
        juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), out.getNumChannels(), start, n);
        proc->processBlock (view, midi);
    }

    return out;
}

juce::AudioBuffer<float> Rig::runSilence (int numSamples)
{
    juce::AudioBuffer<float> silence (2, numSamples);
    silence.clear();
    return run (silence);
}

juce::AudioBuffer<float> sine (double sampleRate, double hz, int numSamples, float amplitude)
{
    juce::AudioBuffer<float> b (2, numSamples);
    for (int i = 0; i < numSamples; ++i)
    {
        const auto v = amplitude * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * hz * i / sampleRate));
        b.setSample (0, i, v);
        b.setSample (1, i, v);
    }
    return b;
}

juce::AudioBuffer<float> impulse (int numSamples, int at)
{
    juce::AudioBuffer<float> b (2, numSamples);
    b.clear();
    b.setSample (0, at, 1.0f);
    b.setSample (1, at, 1.0f);
    return b;
}

int samples (double sampleRate, double seconds)
{
    return static_cast<int> (std::lround (sampleRate * seconds));
}

float maxDiff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int start, int end)
{
    return maxDiffDelayed (a, b, 0, start, end);
}

float maxDiffDelayed (const juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, int delay, int start, int end)
{
    float m = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = std::max (start, delay); i < end; ++i)
            m = std::max (m, std::abs (out.getSample (ch, i) - in.getSample (ch, i - delay)));
    return m;
}

float peak (const juce::AudioBuffer<float>& a, int start, int end)
{
    float m = 0.0f;
    for (int ch = 0; ch < a.getNumChannels(); ++ch)
        for (int i = start; i < end; ++i)
            m = std::max (m, std::abs (a.getSample (ch, i)));
    return m;
}

bool allFinite (const juce::AudioBuffer<float>& a)
{
    for (int ch = 0; ch < a.getNumChannels(); ++ch)
        for (int i = 0; i < a.getNumSamples(); ++i)
            if (! std::isfinite (a.getSample (ch, i)))
                return false;
    return true;
}

} // namespace cp::test
