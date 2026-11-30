#include "pedals/builtin/Boost.h"

namespace cp::pedals
{

const PedalDescriptor& Boost::staticDescriptor()
{
    static const PedalDescriptor d = []
    {
        PedalDescriptor desc;
        desc.typeId   = "builtin.boost";
        desc.version  = 1;
        desc.name     = "Boost";
        desc.category = "Utility";
        desc.colour   = 0xffd9d4c7;
        desc.params   = {
            ParamSpec::continuous ("gain", "Gain", -12.0f, 24.0f, 6.0f, "dB"),
            ParamSpec::toggle ("bright", "Bright", false),
        };
        return desc;
    }();
    return d;
}

void Boost::prepare (const ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;
    gain.reset (spec.sampleRate, 0.02);
    bright.prepare (spec.sampleRate, 0.02);

    for (auto& f : trebleHp)
        f.setCutoff (1500.0, spec.sampleRate);

    reset();
}

void Boost::reset() noexcept
{
    snapSmoothers = true;

    for (auto& f : trebleHp)
        f.reset();
}

void Boost::process (juce::dsp::AudioBlock<float>& block, const ParamView& params) noexcept
{
    gain.setTargetValue (juce::Decibels::decibelsToGain (params.get (Gain)));
    bright.setTarget (params.getBool (Bright) ? 1.0f : 0.0f);

    if (std::exchange (snapSmoothers, false))
    {
        gain.setCurrentAndTargetValue (gain.getTargetValue());
        bright.snap (bright.getTarget());
    }

    auto* l = block.getChannelPointer (0);
    auto* r = block.getChannelPointer (1);

    for (size_t i = 0; i < block.getNumSamples(); ++i)
    {
        const float g = gain.getNextValue();
        const float b = bright.next();

        // x + b * highpass(x): a first-order high shelf of up to +6 dB.
        l[i] = g * (l[i] + b * trebleHp[0].highpass (l[i]));
        r[i] = g * (r[i] + b * trebleHp[1].highpass (r[i]));
    }
}

} // namespace cp::pedals
