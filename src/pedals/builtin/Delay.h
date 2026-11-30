#pragma once

#include "core/Pedal.h"
#include "dsp/DelayLine.h"
#include "dsp/OnePole.h"

namespace cp::pedals
{

// Digital / ping-pong delay with a low-pass in the feedback path.
// Outputs dry + echoes (Level sets the echo level), like a hardware delay pedal.
class Delay final : public Pedal
{
public:
    enum Param { Time, Feedback, Level, Tone, Mode };
    enum ModeChoice { Digital, PingPong };

    static constexpr double kMaxDelaySeconds = 2.0;

    static const PedalDescriptor& staticDescriptor();
    const PedalDescriptor& descriptor() const noexcept override { return staticDescriptor(); }

    void prepare (const ProcessSpec&) override;
    void reset() noexcept override;
    void process (juce::dsp::AudioBlock<float>&, const ParamView&) noexcept override;
    double tailSeconds() const noexcept override { return 10.0; }

private:
    std::array<dsp::DelayLine, kNumChannels> lines;
    std::array<dsp::OnePole, kNumChannels>   feedbackLp;
    juce::SmoothedValue<float> delaySamples { 1.0f }, feedback, level;
    double sampleRate = 48000.0;
    bool   snapSmoothers = true; // set by reset(): first block jumps to the current params
    float  lastTone   = -1.0f;
};

} // namespace cp::pedals
