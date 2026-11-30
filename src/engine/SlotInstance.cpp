#include "engine/SlotInstance.h"

namespace cp
{

SlotInstance::SlotInstance (int slotId, std::unique_ptr<Pedal> p, ParamView view,
                            const std::atomic<float>* bypass, const std::atomic<float>* mixSource)
    : id (slotId), pedal (std::move (p)), params (view), bypassValue (bypass), mixValue (mixSource)
{
    jassert (pedal != nullptr && bypassValue != nullptr && mixValue != nullptr);
}

void SlotInstance::prepare (const ProcessSpec& spec)
{
    pedal->prepare (spec);
    latency = std::max (0, pedal->latencySamples());

    dry.setSize (kNumChannels, spec.maxBlockSize);
    for (auto& d : dryDelay)
        d.prepare (std::max (1, latency));

    active.prepare (spec.sampleRate, kBypassFadeSeconds);
    mix.prepare (spec.sampleRate, kMixFadeSeconds);

    const bool bypassed = bypassValue->load() >= 0.5f;
    active.snap (bypassed ? 0.0f : 1.0f);
    mix.snap (mixValue->load());
    sleeping = bypassed;
}

void SlotInstance::processSleeping (juce::dsp::AudioBlock<float>& block) noexcept
{
    // Fully bypassed: only keep the latency constant.
    if (latency == 0)
        return;

    for (size_t ch = 0; ch < static_cast<size_t> (kNumChannels); ++ch)
    {
        auto* x = block.getChannelPointer (ch);
        for (size_t i = 0; i < block.getNumSamples(); ++i)
        {
            dryDelay[ch].push (x[i]);
            x[i] = dryDelay[ch].readInt (latency);
        }
    }
}

void SlotInstance::process (juce::dsp::AudioBlock<float>& block) noexcept
{
    const auto n = block.getNumSamples();
    const bool bypassed = bypassValue->load (std::memory_order_relaxed) >= 0.5f;

    active.setTarget (bypassed ? 0.0f : 1.0f);
    mix.setTarget (mixValue->load (std::memory_order_relaxed));

    if (sleeping)
    {
        if (bypassed)
        {
            processSleeping (block);
            return;
        }

        // Waking up: start from a clean state so stale delay content does not leak in.
        pedal->reset();
        sleeping = false;
    }

    for (size_t ch = 0; ch < static_cast<size_t> (kNumChannels); ++ch)
        juce::FloatVectorOperations::copy (dry.getWritePointer (static_cast<int> (ch)),
                                           block.getChannelPointer (ch), static_cast<int> (n));

    pedal->process (block, params);

    // NaN/Inf guard: a non-finite sample anywhere makes the sum non-finite.
    float sum = 0.0f;
    for (size_t ch = 0; ch < static_cast<size_t> (kNumChannels); ++ch)
        for (size_t i = 0; i < n; ++i)
            sum += block.getChannelPointer (ch)[i];

    if (! std::isfinite (sum))
    {
        block.clear();
        pedal->reset();
        faulted.store (true, std::memory_order_relaxed);
        return;
    }

    // Align the dry path with the pedal's latency, then mix and crossfade.
    for (size_t ch = 0; ch < static_cast<size_t> (kNumChannels); ++ch)
    {
        auto* d = dry.getWritePointer (static_cast<int> (ch));
        if (latency > 0)
        {
            for (size_t i = 0; i < n; ++i)
            {
                dryDelay[ch].push (d[i]);
                d[i] = dryDelay[ch].readInt (latency);
            }
        }
    }

    auto* wetL = block.getChannelPointer (0);
    auto* wetR = block.getChannelPointer (1);
    const auto* dryL = dry.getReadPointer (0);
    const auto* dryR = dry.getReadPointer (1);

    for (size_t i = 0; i < n; ++i)
    {
        // out = dry + active * mix * (wet - dry)
        const float g = active.next() * mix.next();
        wetL[i] = dryL[i] + g * (wetL[i] - dryL[i]);
        wetR[i] = dryR[i] + g * (wetR[i] - dryR[i]);
    }

    if (bypassed && active.isSettled())
        sleeping = true;
}

} // namespace cp
