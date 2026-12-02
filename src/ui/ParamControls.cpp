#include "ui/ParamControls.h"

namespace cp::ui
{

namespace
{
    int choiceIndex (const juce::RangedAudioParameter& p, const ParamSpec& spec, float value)
    {
        return static_cast<int> (spec.toPlain (p.convertTo0to1 (value)));
    }

    float choiceValue (const juce::RangedAudioParameter& p, const ParamSpec& spec, int index)
    {
        return p.convertFrom0to1 (spec.toNormalised (static_cast<float> (index)));
    }
}

// --- ParamKnob --------------------------------------------------------------------

ParamKnob::ParamKnob (juce::RangedAudioParameter& p, float defaultNormalised, Style style)
    : Slider (juce::Slider::RotaryHorizontalVerticalDrag,
              style == Style::Detail ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox),
      attachment (p, *this)
{
    setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    setDoubleClickReturnValue (true, static_cast<double> (p.convertFrom0to1 (defaultNormalised)));
    setMouseDragSensitivity (200);
    setVelocityBasedMode (false);

    if (style == Style::Face)
        setPopupDisplayEnabled (true, false, nullptr);
    else
    {
        setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::black.withAlpha (0.25f));
    }
}

// --- ChoiceButton -----------------------------------------------------------------

ChoiceButton::ChoiceButton (juce::RangedAudioParameter& p, const ParamSpec& s)
    : param (p), spec (s), attachment (p, [this] (float v) { update (v); })
{
    setTooltip (spec.name);
    onClick = [this] { step(); };
    attachment.sendInitialUpdate();
}

void ChoiceButton::step()
{
    const int count = std::max (1, spec.choices.size());
    attachment.setValueAsCompleteGesture (choiceValue (param, spec, (index + 1) % count));
}

void ChoiceButton::update (float value)
{
    index = choiceIndex (param, spec, value);
    setButtonText (spec.choices[index]);
}

// --- ChoiceBox --------------------------------------------------------------------

ChoiceBox::ChoiceBox (juce::RangedAudioParameter& p, const ParamSpec& s)
    : param (p), spec (s),
      attachment (p, [this] (float v)
                  { setSelectedItemIndex (choiceIndex (param, spec, v), juce::dontSendNotification); })
{
    addItemList (spec.choices, 1);
    onChange = [this]
    {
        if (const int i = getSelectedItemIndex(); i >= 0)
            attachment.setValueAsCompleteGesture (choiceValue (param, spec, i));
    };
    attachment.sendInitialUpdate();
}

// --- ToggleSwitch -----------------------------------------------------------------

ToggleSwitch::ToggleSwitch (juce::RangedAudioParameter& p, const juce::String& buttonText)
    : TextButton (buttonText), attachment (p, *this)
{
    setClickingTogglesState (true);
}

} // namespace cp::ui
