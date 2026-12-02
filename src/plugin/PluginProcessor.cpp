#include "plugin/PluginProcessor.h"

#include "pedals/builtin/RegisterBuiltins.h"

namespace cp
{

namespace
{
    constexpr float kGainSmoothingSeconds = 0.02f;
    const juce::Identifier kRootTag { "CatastrophyPedals" };
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "Params", createLayout()),
      pool (state),
      engine (registry, pool)
{
    registerBuiltinPedals (registry);

    inGainDb  = state.getRawParameterValue ("in_gain");
    outGainDb = state.getRawParameterValue ("out_gain");

    board.addListener (this);
    boardChanged();
}

PluginProcessor::~PluginProcessor()
{
    board.removeListener (this);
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
    ParameterPool::addToLayout (layout);
    return layout;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    return out == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void PluginProcessor::prepareToPlay (double sampleRate, int maxBlockSize)
{
    inGain.reset (sampleRate, kGainSmoothingSeconds);
    outGain.reset (sampleRate, kGainSmoothingSeconds);
    inGain.setCurrentAndTargetValue  (juce::Decibels::decibelsToGain (inGainDb->load()));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outGainDb->load()));

    engine.prepare ({ sampleRate, maxBlockSize, kNumChannels, board.oversampling() });
    setLatencySamples (engine.latencySamples());
}

void PluginProcessor::releaseResources()
{
    engine.release();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n      = buffer.getNumSamples();

    if (buffer.getNumChannels() < kNumChannels || n == 0)
        return;

    // Mono input → dual-mono. Internal processing is always stereo.
    if (numIn == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, n);

    for (int ch = std::max (numIn, kNumChannels); ch < numOut; ++ch)
        buffer.clear (ch, 0, n);

    inGain.setTargetValue  (juce::Decibels::decibelsToGain (inGainDb->load  (std::memory_order_relaxed)));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (outGainDb->load (std::memory_order_relaxed)));

    if (inGain.isSmoothing())
        inGain.applyGain (buffer, n);
    else
        buffer.applyGain (inGain.getTargetValue());

    inputMeter.push (buffer);
    engine.process (buffer);

    if (outGain.isSmoothing())
        outGain.applyGain (buffer, n);
    else
        buffer.applyGain (outGain.getTargetValue());

    outputMeter.push (buffer);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return createPluginEditor (*this);
}

// --- Board editing -----------------------------------------------------------------

int PluginProcessor::addPedal (const juce::String& typeId, int position)
{
    const auto* desc = registry.find (typeId);
    const int   slot = board.freeSlot();
    if (desc == nullptr || slot < 0)
        return -1;

    pool.resetSlot (slot, desc); // before the board change, so the engine sees defaults
    return board.addPedal (typeId, desc->version, position);
}

void PluginProcessor::replacePedal (int slot, const juce::String& typeId)
{
    const auto* desc = registry.find (typeId);
    if (desc == nullptr || board.typeOf (slot).isEmpty())
        return;

    pool.resetSlot (slot, desc);
    board.replacePedal (slot, typeId, desc->version);
}

void PluginProcessor::removePedal (int slot)
{
    board.removePedal (slot);
    pool.resetSlot (slot, nullptr);
}

void PluginProcessor::movePedal (int slot, int newPosition)
{
    board.movePedal (slot, newPosition);
}

void PluginProcessor::boardChanged()
{
    engine.sync (board);

    double tail = 0.0;
    for (int s = 0; s < kMaxSlots; ++s)
    {
        pool.describeSlot (s, registry.find (board.typeOf (s)));

        if (auto* inst = engine.instance (s))
            tail = std::max (tail, inst->getPedal().tailSeconds());
    }
    tailSeconds = tail;

    setLatencySamples (engine.latencySamples());
    updateHostDisplay (ChangeDetails().withParameterInfoChanged (true));
}

// --- State -------------------------------------------------------------------------

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement root (kRootTag);
    root.setAttribute ("schema", kStateSchema);
    root.setAttribute ("appVersion", CP_VERSION_STRING);

    root.addChildElement (board.toXml().release());

    if (auto params = state.copyState().createXml())
        root.addChildElement (params.release());

    copyXmlToBinary (root, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto root = getXmlFromBinary (data, sizeInBytes);
    if (root == nullptr || ! root->hasTagName (kRootTag))
        return;

    // Parameters first, so the rebuilt chain starts with the saved values.
    if (auto* params = root->getChildByName (state.state.getType()))
        state.replaceState (juce::ValueTree::fromXml (*params));

    if (auto* boardXml = root->getChildByName ("Board"))
        board.fromXml (*boardXml);
    else
        board.clear(); // M0 sessions had no board
}

} // namespace cp
