#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/ParamControls.h"

namespace cp::ui
{

// Stereo bar meter. Fed with linear peaks; falls back at a fixed dB rate and holds
// the clip indicator until clicked.
class LevelMeter final : public juce::Component
{
public:
    void push (float left, float right, double elapsedSeconds);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { clipped = false; repaint(); }

    static constexpr float kFloorDb  = -60.0f;
    static constexpr float kFallDbPerSecond = 24.0f;

private:
    std::array<float, 2> levelDb { kFloorDb, kFloorDb };
    bool clipped = false;
};

// Title, library toggle, quality and flow settings, input/output gain with meters
// and the latency readout.
class TopBar final : public juce::Component
{
public:
    explicit TopBar (PluginProcessor&);

    // Called by the editor at the meter rate.
    void tick (double elapsedSeconds);

    // Re-reads board-level settings (quality, flow).
    void refresh();

    std::function<void()> onToggleLibrary;
    void setLibraryShown (bool);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    PluginProcessor& processor;

    juce::TextButton libraryButton { "Library" };
    juce::ComboBox   quality;
    juce::TextButton flowButton;
    juce::Label      qualityLabel, latencyLabel;
    ParamKnob        inGain, outGain;
    LevelMeter       inMeter, outMeter;
    int              shownLatency = -1;
};

} // namespace cp::ui
