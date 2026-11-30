#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"

namespace cp
{

namespace
{
    constexpr int kStateSchema = 1;
    constexpr float kGainSmoothingSeconds = 0.02f;
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Params", createLayout())
{
    inGainDb  = state.getRawParameterValue ("in_gain");
    outGainDb = state.getRawParameterValue ("out_gain");
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    const auto dbRange = juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f);
    const auto dbAttrs = juce::AudioParameterFloatAttributes().withLabel ("dB");

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "in_gain", 1 },
                                                             "Input Gain", dbRange, 0.0f, dbAttrs));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "out_gain", 1 },
                                                             "Output Gain", dbRange, 0.0f, dbAttrs));
    return layout;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    return out == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    inGain.reset (sampleRate, kGainSmoothingSeconds);
    outGain.reset (sampleRate, kGainSmoothingSeconds);
    inGain.setCurrentAndTargetValue  (juce::Decibels::decibelsToGain (inGainDb->load()));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outGainDb->load()));
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n      = buffer.getNumSamples();

    // Mono input → dual-mono.
    if (numIn == 1 && numOut >= 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    for (int ch = std::max (numIn, 2); ch < numOut; ++ch)
        buffer.clear (ch, 0, n);

    inGain.setTargetValue  (juce::Decibels::decibelsToGain (inGainDb->load  (std::memory_order_relaxed)));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (outGainDb->load (std::memory_order_relaxed)));

    // M0 chain is empty, so input and output gain collapse into one ramp.
    auto* left  = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        const float g = inGain.getNextValue() * outGain.getNextValue();
        left[i]  *= g;
        right[i] *= g;
    }
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement root ("CatastrophyPedals");
    root.setAttribute ("schema", kStateSchema);
    root.setAttribute ("appVersion", JucePlugin_VersionString);

    if (auto params = state.copyState().createXml())
        root.addChildElement (params.release());

    copyXmlToBinary (root, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto root = getXmlFromBinary (data, sizeInBytes);
    if (root == nullptr || ! root->hasTagName ("CatastrophyPedals"))
        return;

    if (auto* params = root->getChildByName (state.state.getType()))
        state.replaceState (juce::ValueTree::fromXml (*params));
}

} // namespace cp

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new cp::PluginProcessor();
}
