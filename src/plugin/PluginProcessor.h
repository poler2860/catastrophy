#pragma once

#include "core/PedalRegistry.h"
#include "engine/AudioEngine.h"
#include "engine/ParameterPool.h"
#include "engine/PeakMeter.h"
#include "state/BoardModel.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace cp
{

// The plugin. Owns the registry, host parameters (APVTS + pool), the board model and
// the audio engine. Board edits go through the methods below so parameters reset to
// the new pedal's defaults; host state loads go straight to the BoardModel.
class PluginProcessor final : public juce::AudioProcessor,
                              private BoardModel::Listener
{
public:
    PluginProcessor();
    ~PluginProcessor() override;

    // --- AudioProcessor
    void prepareToPlay (double sampleRate, int maxBlockSize) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return CP_PRODUCT_NAME; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return tailSeconds; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- Board editing (message thread, user actions)
    int  addPedal (const juce::String& typeId, int position = -1); // returns slot or -1
    void replacePedal (int slot, const juce::String& typeId);
    void removePedal (int slot);
    void movePedal (int slot, int newPosition);

    // --- Access
    juce::AudioProcessorValueTreeState& getState() noexcept { return state; }
    PedalRegistry& getRegistry() noexcept                    { return registry; }
    BoardModel&    getBoard() noexcept                       { return board; }
    AudioEngine&   getEngine() noexcept                      { return engine; }
    ParameterPool& getPool() noexcept                        { return pool; }
    PeakMeter&     getInputMeter() noexcept                  { return inputMeter; }  // after input gain
    PeakMeter&     getOutputMeter() noexcept                 { return outputMeter; } // after output gain

    static constexpr int kStateSchema = 1;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void boardChanged() override;

    PedalRegistry                      registry;
    juce::AudioProcessorValueTreeState state;
    ParameterPool                      pool;
    BoardModel                         board;
    AudioEngine                        engine;

    std::atomic<float>* inGainDb  = nullptr;
    std::atomic<float>* outGainDb = nullptr;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> inGain { 1.0f }, outGain { 1.0f };
    double tailSeconds = 0.0;
    PeakMeter inputMeter, outputMeter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};

// Defined by the plugin target (PluginEditor.cpp). Test builds provide their own.
juce::AudioProcessorEditor* createPluginEditor (PluginProcessor&);

} // namespace cp
