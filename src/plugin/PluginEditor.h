#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace cp
{

class PluginProcessor;

// M0 placeholder editor: title plus input/output gain knobs.
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    juce::Slider inGainKnob, outGainKnob;
    juce::Label inGainLabel, outGainLabel;
    SliderAttachment inGainAttachment, outGainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

} // namespace cp
