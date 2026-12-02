#include "ui/Theme.h"

namespace cp::ui
{

LookAndFeel::LookAndFeel()
    : LookAndFeel_V4 (LookAndFeel_V4::ColourScheme {
          colours::panel, colours::background, colours::board,
          colours::edge, colours::text, colours::accent,
          colours::background, colours::board, colours::text })
{
    setColour (juce::Slider::rotarySliderFillColourId, colours::accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colours::black.withAlpha (0.35f));
    setColour (juce::Slider::thumbColourId, colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonColourId, colours::board);
    setColour (juce::TextButton::buttonOnColourId, colours::accent.darker (0.3f));
    setColour (juce::ComboBox::backgroundColourId, colours::board);
    setColour (juce::ComboBox::outlineColourId, colours::edge);
    setColour (juce::TextEditor::backgroundColourId, colours::board);
    setColour (juce::TextEditor::outlineColourId, colours::edge);
    setColour (juce::ListBox::backgroundColourId, colours::panel);
    setColour (juce::BubbleComponent::backgroundColourId, colours::background);
    setColour (juce::BubbleComponent::outlineColourId, colours::edge);
    setColour (juce::TooltipWindow::textColourId, colours::text);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                    float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (2.0f);
    const float size  = std::min (bounds.getWidth(), bounds.getHeight());
    const auto  area  = bounds.withSizeKeepingCentre (size, size);
    const auto  c     = area.getCentre();
    const float arcR  = size * 0.5f - 1.5f;
    const float bodyR = arcR - std::max (3.0f, size * 0.09f);
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const float thick = std::max (1.5f, size * 0.05f);

    // Value track.
    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
    g.strokePath (track, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (slider.isEnabled())
    {
        juce::Path value;
        value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
        g.strokePath (value, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Knob body with a soft top light.
    const auto body = juce::Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (c);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (body.translated (0.0f, size * 0.04f));
    g.setGradientFill (juce::ColourGradient (colours::knob.brighter (0.35f), c.x, body.getY(),
                                             colours::knob.darker (0.4f), c.x, body.getBottom(), false));
    g.fillEllipse (body);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (body, 1.0f);

    // Pointer.
    const auto tip  = c.getPointOnCircumference (bodyR * 0.85f, angle);
    const auto base = c.getPointOnCircumference (bodyR * 0.25f, angle);
    g.setColour (slider.findColour (juce::Slider::thumbColourId));
    g.drawLine ({ base, tip }, std::max (1.5f, size * 0.06f));
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& background,
                                        bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    auto colour = background;
    if (down)             colour = colour.brighter (0.2f);
    else if (highlighted) colour = colour.brighter (0.08f);

    g.setColour (colour);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (colours::edge.brighter (button.getToggleState() ? 0.4f : 0.0f));
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return juce::FontOptions (std::min (14.0f, static_cast<float> (buttonHeight) * 0.6f));
}

} // namespace cp::ui
