#pragma once

#include "core/ParamView.h"
#include "core/PedalDescriptor.h"

#include <juce_data_structures/juce_data_structures.h>
#include <juce_dsp/juce_dsp.h>

namespace cp
{

// Global oversampling quality. Each nonlinear pedal declares a base factor and this
// setting scales it (Eco = base / 2, Normal = base, High = base * 2).
enum class OversamplingQuality { Eco, Normal, High };

inline int scaledOversamplingLog2 (int baseLog2, OversamplingQuality q) noexcept
{
    switch (q)
    {
        case OversamplingQuality::Eco:  return std::max (0, baseLog2 - 1);
        case OversamplingQuality::High: return std::min (4, baseLog2 + 1);
        case OversamplingQuality::Normal: break;
    }
    return baseLog2;
}

struct ProcessSpec
{
    double              sampleRate   = 48000.0;
    int                 maxBlockSize = 512;
    int                 numChannels  = kNumChannels;
    OversamplingQuality oversampling = OversamplingQuality::Normal;
};

class Pedal
{
public:
    virtual ~Pedal() = default;

    virtual const PedalDescriptor& descriptor() const noexcept = 0;

    // Message thread or background thread, never while the audio thread processes
    // this instance. May allocate.
    virtual void prepare (const ProcessSpec&) = 0;

    // Any thread, including the audio thread (NaN guard, re-enable after bypass).
    // Must be real-time safe: no allocation, locks or I/O.
    virtual void reset() noexcept = 0;

    // Audio thread. Must not allocate, lock or do I/O. The block is always stereo and
    // never longer than ProcessSpec::maxBlockSize.
    virtual void process (juce::dsp::AudioBlock<float>& block, const ParamView& params) noexcept = 0;

    // Valid after prepare(); must not change until the next prepare().
    virtual int    latencySamples() const noexcept { return 0; }
    virtual double tailSeconds() const noexcept    { return 0.0; }

    // Non-parameter state (file paths, embedded models). Message thread.
    virtual juce::ValueTree saveExtraState() const { return {}; }
    virtual void loadExtraState (const juce::ValueTree&) {}
};

} // namespace cp
