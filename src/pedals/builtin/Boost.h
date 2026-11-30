#pragma once

#include "core/Pedal.h"
#include "dsp/LinearRamp.h"
#include "dsp/OnePole.h"

namespace cp::pedals
{

// Clean boost with an optional treble lift ("Bright").
class Boost final : public Pedal
{
public:
    enum Param { Gain, Bright };

    static const PedalDescriptor& staticDescriptor();
    const PedalDescriptor& descriptor() const noexcept override { return staticDescriptor(); }

    void prepare (const ProcessSpec&) override;
    void reset() noexcept override;
    void process (juce::dsp::AudioBlock<float>&, const ParamView&) noexcept override;

private:
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> gain { 1.0f };
    dsp::LinearRamp bright;
    std::array<dsp::OnePole, kNumChannels> trebleHp;
    double sampleRate = 48000.0;
    bool   snapSmoothers = true; // set by reset(): first block jumps to the current params
};

} // namespace cp::pedals
