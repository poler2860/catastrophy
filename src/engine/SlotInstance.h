#pragma once

#include "core/Pedal.h"
#include "dsp/DelayLine.h"
#include "dsp/LinearRamp.h"

#include <memory>

namespace cp
{

// A pedal placed in a slot, plus everything the slot adds around it:
//   in ──┬──► pedal ──► wet/dry mix ──┐
//        └──► latency-matched dry ────┴──► bypass crossfade ──► out
//
// Created and prepared on the message thread, then never modified there again while
// an RtChain points at it. Replacing the pedal in a slot creates a new SlotInstance.
class SlotInstance
{
public:
    SlotInstance (int slotId, std::unique_ptr<Pedal>, ParamView view,
                  const std::atomic<float>* bypass, const std::atomic<float>* mix);

    // Message thread, while no chain that the audio thread can see points at this.
    void prepare (const ProcessSpec&);

    // Audio thread.
    void process (juce::dsp::AudioBlock<float>& block) noexcept;

    int          slotId() const noexcept         { return id; }
    const juce::String& typeId() const noexcept  { return pedal->descriptor().typeId; }
    Pedal&       getPedal() noexcept             { return *pedal; }
    int          latencySamples() const noexcept { return latency; }

    // Set by the NaN guard on the audio thread; read and cleared by the UI.
    std::atomic<bool> faulted { false };

    static constexpr double kBypassFadeSeconds = 0.010;
    static constexpr double kMixFadeSeconds    = 0.020;

private:
    void processSleeping (juce::dsp::AudioBlock<float>& block) noexcept;

    const int                 id;
    std::unique_ptr<Pedal>    pedal;
    const ParamView           params;
    const std::atomic<float>* bypassValue;
    const std::atomic<float>* mixValue;

    juce::AudioBuffer<float>                 dry;
    std::array<dsp::DelayLine, kNumChannels> dryDelay; // only used when latency > 0
    dsp::LinearRamp active, mix;
    int  latency  = 0;
    bool sleeping = false; // fully bypassed: the pedal is not processed
};

} // namespace cp
