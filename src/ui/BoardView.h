#pragma once

#include "ui/BoardLayout.h"
#include "ui/PedalView.h"

namespace cp::ui
{

// The pedalboard: a horizontally scrolling row of PedalViews joined by cables, with
// IN and OUT jacks at the ends. Accepts drops of pedals (reorder) and of library
// entries (add at the drop position).
class BoardView final : public juce::Component
{
public:
    explicit BoardView (PluginProcessor&);
    ~BoardView() override;

    // Recreates the pedal views from the board model.
    void rebuild();

    void setSelectedSlot (int slot);
    void setFaulted (int slot, bool);
    PedalView* viewForSlot (int slot) const;

    std::function<void (int slot)> onSelect;      // a pedal was clicked
    std::function<void (int slot)> onPedalAdded;  // a library entry was dropped

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class Canvas;

    PluginProcessor&        processor;
    juce::Viewport          viewport;
    std::unique_ptr<Canvas> canvas;
};

// Library entries are dragged with this description.
juce::String libraryDragDescription (const juce::String& typeId);
juce::String typeIdFromDragDescription (const juce::var&); // empty if not a library drag

} // namespace cp::ui
