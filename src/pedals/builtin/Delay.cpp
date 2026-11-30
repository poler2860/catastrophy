#include "pedals/builtin/Delay.h"

namespace cp::pedals
{

const PedalDescriptor& Delay::staticDescriptor()
{
    static const PedalDescriptor d = []
    {
        PedalDescriptor desc;
        desc.typeId         = "builtin.delay";
        desc.version        = 1;
        desc.name           = "Delay";
        desc.category       = "Time";
        desc.colour         = 0xff2f5f9f;
        desc.supportsTrails = true;
        desc.params         = {
            ParamSpec::continuous ("time",     "Time",     20.0f, 2000.0f, 400.0f, "ms", 400.0f),
            ParamSpec::continuous ("feedback", "Feedback", 0.0f, 95.0f, 35.0f, "%"),
            ParamSpec::continuous ("level",    "Level",    0.0f, 100.0f, 50.0f, "%"),
            ParamSpec::continuous ("tone",     "Tone",     0.0f, 100.0f, 60.0f, "%"),
            ParamSpec::choice ("mode", "Mode", { "Digital", "Ping-Pong" }, Digital),
        };
        return desc;
    }();
    return d;
}

void Delay::prepare (const ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    for (auto& line : lines)
        line.prepare (static_cast<int> (std::ceil (kMaxDelaySeconds * spec.sampleRate)) + 1);

    delaySamples.reset (spec.sampleRate, 0.15); // glides like a tape delay when Time moves
    feedback.reset (spec.sampleRate, 0.02);
    level.reset (spec.sampleRate, 0.02);
    lastTone = -1.0f;
    reset();
}

void Delay::reset() noexcept
{
    for (auto& line : lines)
        line.reset();
    for (auto& f : feedbackLp)
        f.reset();

    snapSmoothers = true;
}

void Delay::process (juce::dsp::AudioBlock<float>& block, const ParamView& params) noexcept
{
    const float tone = params.get (Tone) / 100.0f;
    if (std::abs (tone - lastTone) > 1.0e-4f)
    {
        const double hz = 1000.0 * std::pow (16.0, static_cast<double> (tone)); // 1 kHz .. 16 kHz
        for (auto& f : feedbackLp)
            f.setCutoff (hz, sampleRate);
        lastTone = tone;
    }

    delaySamples.setTargetValue (static_cast<float> (params.get (Time) * 0.001 * sampleRate));
    feedback.setTargetValue (params.get (Feedback) / 100.0f);
    level.setTargetValue (params.get (Level) / 100.0f);
    const bool pingPong = params.getChoice (Mode) == PingPong;

    if (std::exchange (snapSmoothers, false))
    {
        delaySamples.setCurrentAndTargetValue (delaySamples.getTargetValue());
        feedback.setCurrentAndTargetValue (feedback.getTargetValue());
        level.setCurrentAndTargetValue (level.getTargetValue());
    }

    auto* l = block.getChannelPointer (0);
    auto* r = block.getChannelPointer (1);

    for (size_t i = 0; i < block.getNumSamples(); ++i)
    {
        const float d  = delaySamples.getNextValue() - 1.0f; // read before push
        const float fb = feedback.getNextValue();
        const float lv = level.getNextValue();

        const float echoL = feedbackLp[0].lowpass (lines[0].read (d));
        const float echoR = feedbackLp[1].lowpass (lines[1].read (d));

        if (pingPong)
        {
            lines[0].push (0.5f * (l[i] + r[i]) + fb * echoR);
            lines[1].push (fb * echoL);
        }
        else
        {
            lines[0].push (l[i] + fb * echoL);
            lines[1].push (r[i] + fb * echoR);
        }

        l[i] += lv * echoL;
        r[i] += lv * echoR;
    }
}

} // namespace cp::pedals
