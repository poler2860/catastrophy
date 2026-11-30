#pragma once

#include "plugin/PluginProcessor.h"

#include <memory>

namespace cp::test
{

// A prepared processor plus helpers to drive it like a host would.
struct Rig
{
    explicit Rig (double sampleRate = 48000.0, int blockSize = 256);

    // Plain value, e.g. setParam (slot, Delay::Time, 250.0f) for 250 ms.
    void setParam (int slot, int index, float plain);
    void setBypass (int slot, bool bypassed);
    void setMix (int slot, float mix01);

    // Runs `input` through processBlock in host-sized blocks; returns the output.
    juce::AudioBuffer<float> run (const juce::AudioBuffer<float>& input);
    juce::AudioBuffer<float> runSilence (int numSamples);

    std::unique_ptr<PluginProcessor> proc;
    double sampleRate;
    int    blockSize;
};

juce::AudioBuffer<float> sine (double sampleRate, double hz, int numSamples, float amplitude = 0.5f);
juce::AudioBuffer<float> impulse (int numSamples, int at = 0);
int samples (double sampleRate, double seconds);

// Largest absolute difference between a and b over [start, end).
float maxDiff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int start, int end);
// Same, comparing a[i] with b[i - delay].
float maxDiffDelayed (const juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, int delay, int start, int end);
float peak (const juce::AudioBuffer<float>& a, int start, int end);
bool  allFinite (const juce::AudioBuffer<float>& a);

} // namespace cp::test
