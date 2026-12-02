#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/ParamControls.h"

namespace cp::ui
{

// Every control of the selected pedal: bypass, mix and all parameters, including the
// ones that do not fit on the pedal face.
class DetailPanel final : public juce::Component
{
public:
    explicit DetailPanel (PluginProcessor&);

    // -1 shows the empty state. Call again after the board changes.
    void showSlot (int slot);
    int  getSlot() const noexcept { return slot; }

    // For tests.
    int numParameterControls() const noexcept { return static_cast<int> (cells.size()); }

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Cell
    {
        std::unique_ptr<juce::Component> control;
        juce::String                     label;
        juce::Rectangle<int>             labelArea;
        bool                             isKnob = false;
    };

    void addCell (std::unique_ptr<juce::Component>, const juce::String& label, bool isKnob);

    PluginProcessor&       processor;
    int                    slot = -1;
    const PedalDescriptor* desc = nullptr;
    juce::String           typeId;

    juce::TextButton removeButton { "Remove" };
    std::unique_ptr<ToggleSwitch> bypassButton;
    std::vector<Cell> cells;
};

} // namespace cp::ui
