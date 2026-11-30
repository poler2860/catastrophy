#pragma once

#include "core/Limits.h"
#include "core/ParamView.h"
#include "core/PedalDescriptor.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>

namespace cp
{

// One generic host parameter s{S}_p{P}, normalised 0..1. Its name, value text and
// parsing follow whatever pedal currently sits in slot S.
class SlotParameter final : public juce::AudioParameterFloat
{
public:
    SlotParameter (int slot, int index);

    // Message thread. nullptr spec = unused parameter.
    void describe (const juce::String& pedalName, const ParamSpec* spec);

    juce::String getName (int maximumStringLength) const override;
    juce::String getLabel() const override { return {}; }
    juce::String getText (float normalisedValue, int maximumStringLength) const override;
    float getValueForText (const juce::String& text) const override;

private:
    struct Info
    {
        juce::String name;
        std::optional<ParamSpec> spec;
    };

    std::shared_ptr<const Info> loadInfo() const { return info.load(); }

    const int slot;
    std::atomic<std::shared_ptr<const Info>> info; // hosts may read names from any thread
};

// The fixed host parameter pool (226 parameters):
//   in_gain, out_gain, then per slot S: s{S}_bypass, s{S}_mix, s{S}_p0 .. s{S}_p11
class ParameterPool
{
public:
    static juce::String bypassId (int slot);
    static juce::String mixId (int slot);
    static juce::String paramId (int slot, int index);

    // Adds all slot parameters to a layout, in a fixed order.
    static void addToLayout (juce::AudioProcessorValueTreeState::ParameterLayout&);

    // Call after the APVTS is constructed.
    explicit ParameterPool (juce::AudioProcessorValueTreeState&);

    // Message thread: binds slot S's generic parameters to a pedal's specs.
    ParamView makeView (int slot, const PedalDescriptor&) const;

    const std::atomic<float>* bypassValue (int slot) const noexcept { return bypass[idx (slot)]; }
    const std::atomic<float>* mixValue (int slot) const noexcept    { return mix[idx (slot)]; }

    // Message thread: renames slot S's parameters (desc == nullptr: unused slot).
    void describeSlot (int slot, const PedalDescriptor* desc);

    // Message thread: sets slot S to the pedal's defaults (bypass off, mix 100 %),
    // each change wrapped in a host gesture.
    void resetSlot (int slot, const PedalDescriptor* desc);

    juce::RangedAudioParameter& parameter (int slot, int index) const { return *params[idx (slot)][idx (index)]; }
    juce::RangedAudioParameter& bypassParameter (int slot) const      { return *bypassParams[idx (slot)]; }
    juce::RangedAudioParameter& mixParameter (int slot) const         { return *mixParams[idx (slot)]; }

private:
    using Row = std::array<SlotParameter*, kMaxParamsPerSlot>;

    std::array<Row, kMaxSlots>                         params {};
    std::array<juce::RangedAudioParameter*, kMaxSlots> bypassParams {}, mixParams {};
    std::array<const std::atomic<float>*, kMaxSlots>   bypass {}, mix {};
    std::array<std::array<const std::atomic<float>*, kMaxParamsPerSlot>, kMaxSlots> raw {};
};

} // namespace cp
