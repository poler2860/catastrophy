#pragma once

#include "core/Pedal.h"
#include "dsp/OnePole.h"

namespace cp::pedals
{

// Mid-focused overdrive: pre-emphasis high-pass, oversampled asymmetric soft clip,
// DC blocker, tone low-pass and output level.
class Overdrive final : public Pedal
{
public:
    enum Param { Drive, Tone, Level, Mode };
    enum ModeChoice { Warm, Bright };

    static constexpr int kBaseOversamplingLog2 = 2; // 4x at Normal quality

    static const PedalDescriptor& staticDescriptor();
    const PedalDescriptor& descriptor() const noexcept override { return staticDescriptor(); }

    void prepare (const ProcessSpec&) override;
    void reset() noexcept override;
    void process (juce::dsp::AudioBlock<float>&, const ParamView&) noexcept override;
    int  latencySamples() const noexcept override { return latency; }

private:
    void updateFilters (int mode, float tone) noexcept;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> driveGain { 1.0f }, levelGain { 1.0f };

    std::array<dsp::OnePole, kNumChannels> preHp, dcBlock, toneLp;
    double sampleRate = 48000.0;
    bool   snapSmoothers = true; // set by reset(): first block jumps to the current params
    int    latency    = 0;
    int    lastMode   = -1;
    float  lastTone   = -1.0f;
};

} // namespace cp::pedals
