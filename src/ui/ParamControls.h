#pragma once

#include "core/ParamSpec.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace cp::ui
{

// Rotary knob bound to a host parameter. Double-click returns to the spec default.
class ParamKnob final : public juce::Slider
{
public:
    enum class Style { Face, Detail }; // Face: value in a popup; Detail: text box below

    ParamKnob (juce::RangedAudioParameter&, float defaultNormalised, Style);

private:
    juce::SliderParameterAttachment attachment;
};

// Button that shows a choice parameter's current option and steps to the next one.
class ChoiceButton final : public juce::TextButton
{
public:
    ChoiceButton (juce::RangedAudioParameter&, const ParamSpec&);

private:
    void step();
    void update (float value);

    juce::RangedAudioParameter& param;
    const ParamSpec             spec;
    int                         index = 0;
    juce::ParameterAttachment   attachment;
};

// Drop-down for a choice parameter.
class ChoiceBox final : public juce::ComboBox
{
public:
    ChoiceBox (juce::RangedAudioParameter&, const ParamSpec&);

private:
    juce::RangedAudioParameter& param;
    const ParamSpec             spec;
    juce::ParameterAttachment   attachment;
};

// Latching button bound to a toggle parameter.
class ToggleSwitch final : public juce::TextButton
{
public:
    ToggleSwitch (juce::RangedAudioParameter&, const juce::String& buttonText);

private:
    juce::ButtonParameterAttachment attachment;
};

} // namespace cp::ui
