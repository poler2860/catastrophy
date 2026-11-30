#include "plugin/PluginEditor.h"
#include "plugin/PluginProcessor.h"

namespace cp
{

namespace
{
    void setUpKnob (juce::Slider& knob, juce::Label& label, const juce::String& text)
    {
        knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
    }
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (p),
      inGainAttachment  (p.getState(), "in_gain",  inGainKnob),
      outGainAttachment (p.getState(), "out_gain", outGainKnob)
{
    setUpKnob (inGainKnob,  inGainLabel,  "Input");
    setUpKnob (outGainKnob, outGainLabel, "Output");

    for (auto* c : std::initializer_list<juce::Component*> { &inGainKnob, &outGainKnob, &inGainLabel, &outGainLabel })
        addAndMakeVisible (c);

    setResizable (true, true);
    setResizeLimits (480, 270, 1920, 1080);
    getConstrainer()->setFixedAspectRatio (16.0 / 9.0);
    setSize (640, 360);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1d22));

    g.setColour (juce::Colour (0xffe8e6e3));
    g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.drawText ("Catastrophy Pedals", getLocalBounds().removeFromTop (getHeight() / 3),
                juce::Justification::centred);

    g.setColour (juce::Colour (0xff8a8f98));
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("v" JucePlugin_VersionString " · pass-through skeleton",
                getLocalBounds().removeFromBottom (28), juce::Justification::centred);
}

void PluginEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (getHeight() / 3).withTrimmedBottom (28).reduced (24);
    const int w = std::min (area.getWidth() / 2, 160);

    auto knobs = area.withSizeKeepingCentre (w * 2, area.getHeight());
    for (auto [knob, label] : { std::pair { &inGainKnob, &inGainLabel }, std::pair { &outGainKnob, &outGainLabel } })
    {
        auto col = knobs.removeFromLeft (w);
        label->setBounds (col.removeFromTop (20));
        knob->setBounds (col);
    }
}

} // namespace cp
