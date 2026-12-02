#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace cp::ui
{

namespace colours
{
    inline const juce::Colour background { 0xff15171b };
    inline const juce::Colour board      { 0xff23262c };
    inline const juce::Colour panel      { 0xff1d2025 };
    inline const juce::Colour edge       { 0xff2f333b };
    inline const juce::Colour text       { 0xffe8e6e3 };
    inline const juce::Colour dim        { 0xff8a8f98 };
    inline const juce::Colour accent     { 0xffe8a33d };
    inline const juce::Colour ledOn      { 0xffff4433 };
    inline const juce::Colour fault      { 0xffffb020 };
    inline const juce::Colour cable      { 0xff0c0d0f };
    inline const juce::Colour knob       { 0xff26282c };
}

// Base canvas size. The editor scales this uniformly to the window.
constexpr int kCanvasWidth  = 1280;
constexpr int kCanvasHeight = 720;

// Pedal enclosure size on the board, in canvas units.
constexpr int kPedalWidth  = 150;
constexpr int kPedalHeight = 270;

// Ink that reads well on an enclosure of the given colour.
inline juce::Colour inkFor (juce::Colour enclosure)
{
    return enclosure.getPerceivedBrightness() > 0.6f ? juce::Colour (0xff1a1a1a) : juce::Colour (0xfff2f0ec);
}

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float startAngle, float endAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& background,
                               bool highlighted, bool down) override;

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
};

} // namespace cp::ui
