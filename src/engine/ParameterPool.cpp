#include "engine/ParameterPool.h"

namespace cp
{

namespace
{
    constexpr int kParamVersionHint = 1;

    juce::String slotLabel (int slot) { return "S" + juce::String (slot + 1); }

    void setWithGesture (juce::RangedAudioParameter& p, float normalised)
    {
        if (juce::approximatelyEqual (p.getValue(), normalised))
            return;

        p.beginChangeGesture();
        p.setValueNotifyingHost (normalised);
        p.endChangeGesture();
    }
}

// --- SlotParameter --------------------------------------------------------------

SlotParameter::SlotParameter (int slotIndex, int index)
    : juce::AudioParameterFloat (juce::ParameterID { ParameterPool::paramId (slotIndex, index), kParamVersionHint },
                                 slotLabel (slotIndex) + " P" + juce::String (index + 1),
                                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f),
      slot (slotIndex)
{
    describe ({}, nullptr);
}

void SlotParameter::describe (const juce::String& pedalName, const ParamSpec* spec)
{
    auto next = std::make_shared<Info>();
    next->name = spec != nullptr ? slotLabel (slot) + " " + pedalName + ": " + spec->name
                                 : slotLabel (slot) + " -";
    if (spec != nullptr)
        next->spec = *spec;

    info.store (std::shared_ptr<const Info> (std::move (next)));
}

juce::String SlotParameter::getName (int maximumStringLength) const
{
    return loadInfo()->name.substring (0, maximumStringLength);
}

juce::String SlotParameter::getText (float normalisedValue, int maximumStringLength) const
{
    const auto current = loadInfo();
    const auto text = current->spec ? current->spec->format (current->spec->toPlain (normalisedValue))
                                    : juce::String (normalisedValue, 2);
    return maximumStringLength > 0 ? text.substring (0, maximumStringLength) : text;
}

float SlotParameter::getValueForText (const juce::String& text) const
{
    const auto current = loadInfo();
    return current->spec ? current->spec->toNormalised (current->spec->parse (text))
                         : std::clamp (text.getFloatValue(), 0.0f, 1.0f);
}

// --- ParameterPool --------------------------------------------------------------

juce::String ParameterPool::bypassId (int slot)          { return "s" + juce::String (slot) + "_bypass"; }
juce::String ParameterPool::mixId (int slot)             { return "s" + juce::String (slot) + "_mix"; }
juce::String ParameterPool::paramId (int slot, int index) { return "s" + juce::String (slot) + "_p" + juce::String (index); }

void ParameterPool::addToLayout (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    for (int s = 0; s < kMaxSlots; ++s)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { bypassId (s), kParamVersionHint },
                                                                slotLabel (s) + " Bypass", false));

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { mixId (s), kParamVersionHint }, slotLabel (s) + " Mix",
            juce::NormalisableRange<float> (0.0f, 1.0f), 1.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                [] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })));

        for (int p = 0; p < kMaxParamsPerSlot; ++p)
            layout.add (std::make_unique<SlotParameter> (s, p));
    }
}

ParameterPool::ParameterPool (juce::AudioProcessorValueTreeState& state)
{
    for (int s = 0; s < kMaxSlots; ++s)
    {
        const auto si = idx (s);
        bypassParams[si] = state.getParameter (bypassId (s));
        mixParams[si]    = state.getParameter (mixId (s));
        bypass[si]       = state.getRawParameterValue (bypassId (s));
        mix[si]          = state.getRawParameterValue (mixId (s));

        for (int p = 0; p < kMaxParamsPerSlot; ++p)
        {
            params[si][idx (p)] = dynamic_cast<SlotParameter*> (state.getParameter (paramId (s, p)));
            raw[si][idx (p)]    = state.getRawParameterValue (paramId (s, p));
            jassert (params[si][idx (p)] != nullptr && raw[si][idx (p)] != nullptr);
        }
    }
}

ParamView ParameterPool::makeView (int slot, const PedalDescriptor& desc) const
{
    ParamView view;
    const int n = std::min (static_cast<int> (desc.params.size()), kMaxParamsPerSlot);

    for (int p = 0; p < n; ++p)
        view.bind (p, raw[idx (slot)][idx (p)], desc.params[idx (p)].mapping());

    return view;
}

void ParameterPool::describeSlot (int slot, const PedalDescriptor* desc)
{
    for (int p = 0; p < kMaxParamsPerSlot; ++p)
    {
        const bool used = desc != nullptr && p < static_cast<int> (desc->params.size());
        params[idx (slot)][idx (p)]->describe (used ? desc->name : juce::String(),
                                               used ? &desc->params[idx (p)] : nullptr);
    }
}

void ParameterPool::resetSlot (int slot, const PedalDescriptor* desc)
{
    setWithGesture (*bypassParams[idx (slot)], 0.0f);
    setWithGesture (*mixParams[idx (slot)], 1.0f);

    for (int p = 0; p < kMaxParamsPerSlot; ++p)
    {
        const bool used = desc != nullptr && p < static_cast<int> (desc->params.size());
        setWithGesture (*params[idx (slot)][idx (p)], used ? desc->params[idx (p)].defaultNormalised() : 0.0f);
    }
}

} // namespace cp
