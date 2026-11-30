#include "pedals/builtin/Overdrive.h"

namespace cp::pedals
{

namespace
{
    constexpr float kMaxDriveDb  = 45.0f;
    constexpr float kClipBias    = 0.2f;   // asymmetry of the clipper
    constexpr float kLowKeep     = 0.3f;   // share of the lows that still reach the clipper
    constexpr float kOutputTrim  = 0.5f;   // -6 dB so Level 0 dB is near unity loudness

    constexpr float kClipOffset  = 0.19737532f; // tanh (kClipBias), so clip (0) == 0

    float clip (float x) noexcept
    {
        return std::tanh (x + kClipBias) - kClipOffset;
    }
}

const PedalDescriptor& Overdrive::staticDescriptor()
{
    static const PedalDescriptor d = []
    {
        PedalDescriptor desc;
        desc.typeId   = "builtin.overdrive";
        desc.version  = 1;
        desc.name     = "Overdrive";
        desc.category = "Drive";
        desc.colour   = 0xff3f8f4f;
        desc.params   = {
            ParamSpec::continuous ("drive", "Drive", 0.0f, 100.0f, 50.0f, "%"),
            ParamSpec::continuous ("tone",  "Tone",  0.0f, 100.0f, 50.0f, "%"),
            ParamSpec::continuous ("level", "Level", -24.0f, 12.0f, 0.0f, "dB"),
            ParamSpec::choice ("mode", "Mode", { "Warm", "Bright" }, Warm),
        };
        return desc;
    }();
    return d;
}

void Overdrive::prepare (const ProcessSpec& spec)
{
    sampleRate = spec.sampleRate;

    const int factorLog2 = scaledOversamplingLog2 (kBaseOversamplingLog2, spec.oversampling);
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        static_cast<size_t> (kNumChannels), static_cast<size_t> (factorLog2),
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampler->initProcessing (static_cast<size_t> (spec.maxBlockSize));
    latency = static_cast<int> (std::lround (oversampler->getLatencyInSamples()));

    driveGain.reset (spec.sampleRate, 0.02);
    levelGain.reset (spec.sampleRate, 0.02);

    for (auto& f : dcBlock)
        f.setCutoff (10.0, spec.sampleRate);

    lastMode = -1;
    lastTone = -1.0f;
    reset();
}

void Overdrive::reset() noexcept
{
    if (oversampler != nullptr)
        oversampler->reset();

    snapSmoothers = true;

    for (auto* bank : { &preHp, &dcBlock, &toneLp })
        for (auto& f : *bank)
            f.reset();
}

void Overdrive::updateFilters (int mode, float tone) noexcept
{
    if (mode != lastMode)
    {
        const double hz = mode == Bright ? 720.0 : 300.0;
        for (auto& f : preHp)
            f.setCutoff (hz, sampleRate);
        lastMode = mode;
    }

    if (std::abs (tone - lastTone) > 1.0e-4f)
    {
        const double hz = 800.0 * std::pow (10.0, static_cast<double> (tone)); // 800 Hz .. 8 kHz
        for (auto& f : toneLp)
            f.setCutoff (hz, sampleRate);
        lastTone = tone;
    }
}

void Overdrive::process (juce::dsp::AudioBlock<float>& block, const ParamView& params) noexcept
{
    const auto n = block.getNumSamples();

    updateFilters (params.getChoice (Mode), params.get (Tone) / 100.0f);
    driveGain.setTargetValue (juce::Decibels::decibelsToGain (params.get (Drive) / 100.0f * kMaxDriveDb));
    levelGain.setTargetValue (juce::Decibels::decibelsToGain (params.get (Level)) * kOutputTrim);

    if (std::exchange (snapSmoothers, false))
    {
        driveGain.setCurrentAndTargetValue (driveGain.getTargetValue());
        levelGain.setCurrentAndTargetValue (levelGain.getTargetValue());
    }

    // Base rate: tighten the lows, then apply drive gain.
    for (size_t i = 0; i < n; ++i)
    {
        const float g = driveGain.getNextValue();
        for (size_t ch = 0; ch < static_cast<size_t> (kNumChannels); ++ch)
        {
            auto& x = block.getChannelPointer (ch)[i];
            x = g * (kLowKeep * x + preHp[ch].highpass (x));
        }
    }

    // Oversampled rate: the clipper.
    auto up = oversampler->processSamplesUp (juce::dsp::AudioBlock<const float> (block));
    for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
    {
        auto* d = up.getChannelPointer (ch);
        for (size_t i = 0; i < up.getNumSamples(); ++i)
            d[i] = clip (d[i]);
    }
    oversampler->processSamplesDown (block);

    // Base rate: remove DC from the asymmetric clip, tone, level.
    for (size_t i = 0; i < n; ++i)
    {
        const float g = levelGain.getNextValue();
        for (size_t ch = 0; ch < static_cast<size_t> (kNumChannels); ++ch)
        {
            auto& x = block.getChannelPointer (ch)[i];
            x = g * toneLp[ch].lowpass (dcBlock[ch].highpass (x));
        }
    }
}

} // namespace cp::pedals
