#include "plugin/PluginEditor.h"

namespace cp
{

namespace
{
    constexpr int kGap        = 8;
    constexpr int kTopBar     = 64;
    constexpr int kLibrary    = 230;
    constexpr int kDetail     = 200;
    constexpr double kAspect  = static_cast<double> (ui::kCanvasWidth) / ui::kCanvasHeight;
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      topBar (p),
      library (p.getRegistry()),
      board (p),
      detail (p)
{
    setLookAndFeel (&theme);
    tooltips.setLookAndFeel (&theme);

    topBar.onToggleLibrary = [this] { setLibraryShown (! libraryShown); };
    library.onAdd          = [this] (const juce::String& typeId) { addFromLibrary (typeId); };
    board.onSelect         = [this] (int slot) { selectSlot (slot); };
    board.onPedalAdded     = [this] (int slot) { selectSlot (slot); };

    for (auto* c : std::initializer_list<juce::Component*> { &topBar, &library, &board, &detail })
        canvas.addAndMakeVisible (c);

    canvas.setSize (ui::kCanvasWidth, ui::kCanvasHeight);
    addAndMakeVisible (canvas);

    processor.getBoard().addListener (this);
    processor.getRegistry().changes().addChangeListener (this);

    setLibraryShown (true);
    handleAsyncUpdate();

    lastTick = juce::Time::getMillisecondCounterHiRes() * 0.001;
    startTimerHz (kMeterHz);

    setResizable (true, true);
    setResizeLimits (800, 450, 1920, 1080);
    getConstrainer()->setFixedAspectRatio (kAspect);
    setSize (1120, 630);
}

PluginEditor::~PluginEditor()
{
    processor.getRegistry().changes().removeChangeListener (this);
    processor.getBoard().removeListener (this);
    tooltips.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

// --- UI actions -------------------------------------------------------------------

void PluginEditor::selectSlot (int slot)
{
    if (processor.getBoard().typeOf (slot).isEmpty())
        slot = -1;

    if (slot != selectedSlot || detail.getSlot() != slot)
        detail.showSlot (slot);

    selectedSlot = slot;
    board.setSelectedSlot (slot);
}

void PluginEditor::addFromLibrary (const juce::String& typeId)
{
    // New pedals go after the selected one, or at the end of the chain.
    const int selectedPos = selectedSlot >= 0 ? processor.getBoard().positionOf (selectedSlot) : -1;
    const int slot        = processor.addPedal (typeId, selectedPos >= 0 ? selectedPos + 1 : -1);

    if (slot >= 0)
        selectedSlot = slot; // applied to the views by the coming rebuild
}

void PluginEditor::setLibraryShown (bool shown)
{
    libraryShown = shown;
    library.setVisible (shown);
    topBar.setLibraryShown (shown);
    layOutCanvas();
}

// --- Updates ----------------------------------------------------------------------

void PluginEditor::handleAsyncUpdate()
{
    board.rebuild();
    topBar.refresh();

    // Re-show the detail panel: the slot's pedal may have been replaced.
    const int slot = processor.getBoard().typeOf (selectedSlot).isEmpty() ? -1 : selectedSlot;
    detail.showSlot (slot);
    selectedSlot = slot;
    board.setSelectedSlot (slot);

    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    for (int s = 0; s < kMaxSlots; ++s)
        board.setFaulted (s, faultUntil[idx (s)] > now);
}

void PluginEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    library.refresh();
    triggerAsyncUpdate();
}

void PluginEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    topBar.tick (std::clamp (now - lastTick, 0.0, 0.25));
    lastTick = now;

    for (int s = 0; s < kMaxSlots; ++s)
    {
        auto& until = faultUntil[idx (s)];
        if (processor.getEngine().takeFault (s))
        {
            until = now + kFaultShowSeconds;
            board.setFaulted (s, true);
        }
        else if (until > 0.0 && until <= now)
        {
            until = 0.0;
            board.setFaulted (s, false);
        }
    }
}

// --- Layout -----------------------------------------------------------------------

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (ui::colours::background);
}

void PluginEditor::resized()
{
    const float scale = static_cast<float> (getWidth()) / static_cast<float> (ui::kCanvasWidth);
    canvas.setTransform (juce::AffineTransform::scale (scale));
}

void PluginEditor::layOutCanvas()
{
    auto area = canvas.getLocalBounds().reduced (kGap);

    topBar.setBounds (area.removeFromTop (kTopBar));
    area.removeFromTop (kGap);

    if (libraryShown)
    {
        library.setBounds (area.removeFromLeft (kLibrary));
        area.removeFromLeft (kGap);
    }

    detail.setBounds (area.removeFromBottom (kDetail));
    area.removeFromBottom (kGap);
    board.setBounds (area);
}

juce::AudioProcessorEditor* createPluginEditor (PluginProcessor& p)
{
    return new PluginEditor (p);
}

} // namespace cp
