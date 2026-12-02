#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/ParamControls.h"

namespace cp::ui
{

// One pedal on the board, drawn from its descriptor: enclosure in the pedal's
// colour, face knobs for the first continuous parameters, small switches for face
// toggles/choices, a status LED and a footswitch that toggles bypass.
//
// Click selects, drag reorders (via the parent DragAndDropContainer), right-click
// opens a menu. Board edits are asynchronous: the board rebuilds its views later.
class PedalView final : public juce::Component
{
public:
    static constexpr int kMaxFaceKnobs    = 4;
    static constexpr int kMaxFaceSwitches = 2;

    PedalView (PluginProcessor&, int slot);
    ~PedalView() override;

    int  getSlot() const noexcept { return slot; }
    void setSelected (bool);
    void setFaulted (bool);

    std::function<void (int slot)> onSelect;

    static juce::String dragDescription (int slot);
    static int          slotFromDragDescription (const juce::var&); // -1 if not a pedal drag

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    class Footswitch;

    void showMenu();
    void toggleBypass();

    PluginProcessor&       processor;
    const int              slot;
    const PedalDescriptor* desc = nullptr;
    juce::String           typeId;
    juce::Colour           enclosure, ink;

    bool bypassed = false;
    bool selected = false;
    bool faulted  = false;
    bool dragging = false;

    struct FaceKnob
    {
        std::unique_ptr<ParamKnob> knob;
        juce::String               name;
        juce::Rectangle<int>       labelArea;
    };
    std::vector<FaceKnob>                     knobs;
    std::vector<std::unique_ptr<juce::Button>> switches;
    std::unique_ptr<Footswitch>               footswitch;
    juce::Rectangle<float>                    ledArea, nameArea;

    std::unique_ptr<juce::ParameterAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PedalView)
};

} // namespace cp::ui
