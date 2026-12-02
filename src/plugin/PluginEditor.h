#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/BoardView.h"
#include "ui/DetailPanel.h"
#include "ui/LibraryPanel.h"
#include "ui/Theme.h"
#include "ui/TopBar.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace cp
{

// The pedalboard editor. Laid out on a fixed 1280x720 canvas that is scaled to the
// window, so every size keeps the same proportions:
//
//   +------------------------------------------------------------+
//   | top bar: library, quality, flow, latency, in/out + meters  |
//   +-----------+------------------------------------------------+
//   | library   | board (scrolls horizontally)                   |
//   |           +------------------------------------------------+
//   |           | detail panel of the selected pedal             |
//   +-----------+------------------------------------------------+
class PluginEditor final : public juce::AudioProcessorEditor,
                           public juce::DragAndDropContainer,
                           private BoardModel::Listener,
                           private juce::ChangeListener,
                           private juce::AsyncUpdater,
                           private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void resized() override;
    void paint (juce::Graphics&) override;

    // UI actions, also used by tests.
    void selectSlot (int slot);
    int  getSelectedSlot() const noexcept { return selectedSlot; }
    void addFromLibrary (const juce::String& typeId);
    void setLibraryShown (bool);

    // Tests: apply pending board updates now instead of on the next message loop turn.
    void flushPendingUpdates() { handleUpdateNowIfNeeded(); }

    ui::BoardView&    getBoardView() noexcept    { return board; }
    ui::DetailPanel&  getDetailPanel() noexcept  { return detail; }
    ui::LibraryPanel& getLibraryPanel() noexcept { return library; }

private:
    void boardChanged() override { triggerAsyncUpdate(); }
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void handleAsyncUpdate() override;
    void timerCallback() override;
    void layOutCanvas();

    static constexpr int kMeterHz = 30;
    static constexpr double kFaultShowSeconds = 3.0;

    PluginProcessor& processor;
    ui::LookAndFeel  theme; // outlives every child below

    juce::Component  canvas;
    ui::TopBar       topBar;
    ui::LibraryPanel library;
    ui::BoardView    board;
    ui::DetailPanel  detail;
    juce::TooltipWindow tooltips { this, 600 };

    int  selectedSlot = -1;
    bool libraryShown = true;
    std::array<double, kMaxSlots> faultUntil {};
    double lastTick = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

} // namespace cp
