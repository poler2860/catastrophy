#pragma once

#include "plugin/PluginProcessor.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace cp
{

class SlotStrip;

// M1 development editor: a row of slot strips with generic sliders. Replaced by the
// real pedalboard UI in M2.
class PluginEditor final : public juce::AudioProcessorEditor,
                           private BoardModel::Listener,
                           private juce::AsyncUpdater,
                           private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    void boardChanged() override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override { rebuildStrips(); }
    void timerCallback() override;
    void rebuildStrips();
    void refreshAddMenu();

    PluginProcessor& processor;

    juce::Slider inGainKnob, outGainKnob;
    juce::Label inGainLabel, outGainLabel;
    juce::ComboBox addMenu;
    juce::Viewport viewport;
    juce::Component stripHolder;
    std::vector<std::unique_ptr<SlotStrip>> strips;

    SliderAttachment inGainAttachment, outGainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

} // namespace cp
