#include "ui/TopBar.h"

#include "ui/Theme.h"

namespace cp::ui
{

namespace
{
    juce::RangedAudioParameter& param (PluginProcessor& p, const juce::String& id)
    {
        auto* rp = p.getState().getParameter (id);
        jassert (rp != nullptr);
        return *rp;
    }

    const juce::String kArrowRight = juce::String::fromUTF8 ("\xe2\x86\x92");
    const juce::String kArrowLeft  = juce::String::fromUTF8 ("\xe2\x86\x90");
}

// --- LevelMeter -------------------------------------------------------------------

void LevelMeter::push (float left, float right, double elapsedSeconds)
{
    const float fall = kFallDbPerSecond * static_cast<float> (elapsedSeconds);
    const std::array<float, 2> peaks { left, right };

    for (size_t ch = 0; ch < 2; ++ch)
    {
        const float db = juce::Decibels::gainToDecibels (peaks[ch], kFloorDb);
        levelDb[ch]    = std::max (db, levelDb[ch] - fall);
        clipped        = clipped || peaks[ch] >= 1.0f;
    }
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour (colours::background);
    g.fillRoundedRectangle (area, 3.0f);

    auto clipArea = area.removeFromRight (6.0f).reduced (1.0f);
    g.setColour (clipped ? colours::ledOn : colours::edge);
    g.fillRoundedRectangle (clipArea, 1.5f);

    area = area.reduced (2.0f);
    const float barH = (area.getHeight() - 2.0f) * 0.5f;

    for (size_t ch = 0; ch < 2; ++ch)
    {
        const float norm = juce::jmap (levelDb[ch], kFloorDb, 0.0f, 0.0f, 1.0f);
        auto bar = juce::Rectangle<float> (area.getX(), area.getY() + static_cast<float> (ch) * (barH + 2.0f),
                                           area.getWidth() * std::clamp (norm, 0.0f, 1.0f), barH);
        const auto colour = levelDb[ch] > -1.0f ? colours::ledOn
                          : levelDb[ch] > -12.0f ? colours::accent
                                                 : juce::Colour (0xff4caf6a);
        g.setColour (colour);
        g.fillRect (bar);
    }
}

// --- TopBar -----------------------------------------------------------------------

TopBar::TopBar (PluginProcessor& p)
    : processor (p),
      inGain  (param (p, "in_gain"),  param (p, "in_gain").convertTo0to1 (0.0f),  ParamKnob::Style::Face),
      outGain (param (p, "out_gain"), param (p, "out_gain").convertTo0to1 (0.0f), ParamKnob::Style::Face)
{
    libraryButton.setClickingTogglesState (false);
    libraryButton.onClick = [this] { if (onToggleLibrary) onToggleLibrary(); };
    addAndMakeVisible (libraryButton);

    quality.addItemList ({ "Eco", "Normal", "High" }, 1);
    quality.setTooltip ("Oversampling quality for all pedals");
    quality.onChange = [this]
    {
        const int i = quality.getSelectedItemIndex();
        if (i >= 0)
            processor.getBoard().setOversampling (static_cast<OversamplingQuality> (i));
    };
    qualityLabel.setText ("Quality", juce::dontSendNotification);
    qualityLabel.setColour (juce::Label::textColourId, colours::dim);
    qualityLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (quality);
    addAndMakeVisible (qualityLabel);

    flowButton.setTooltip ("Signal flow direction on screen");
    flowButton.onClick = [this]
    {
        auto& board = processor.getBoard();
        board.setFlowMirrored (! board.flowMirrored());
    };
    addAndMakeVisible (flowButton);

    latencyLabel.setColour (juce::Label::textColourId, colours::dim);
    latencyLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (latencyLabel);

    inGain.setTitle ("Input gain");
    outGain.setTitle ("Output gain");
    for (auto* c : std::initializer_list<juce::Component*> { &inGain, &outGain, &inMeter, &outMeter })
        addAndMakeVisible (c);

    refresh();
}

void TopBar::refresh()
{
    const auto& board = processor.getBoard();
    quality.setSelectedItemIndex (static_cast<int> (board.oversampling()), juce::dontSendNotification);
    flowButton.setButtonText (board.flowMirrored() ? "Flow  OUT " + kArrowLeft + " IN"
                                                   : "Flow  IN " + kArrowRight + " OUT");
}

void TopBar::setLibraryShown (bool shown)
{
    libraryButton.setToggleState (shown, juce::dontSendNotification);
}

void TopBar::tick (double elapsedSeconds)
{
    auto& in  = processor.getInputMeter();
    auto& out = processor.getOutputMeter();
    inMeter.push (in.take (0), in.take (1), elapsedSeconds);
    outMeter.push (out.take (0), out.take (1), elapsedSeconds);

    if (const int latency = processor.getLatencySamples(); latency != shownLatency)
    {
        shownLatency = latency;
        latencyLabel.setText ("Latency " + juce::String (latency) + " smp", juce::dontSendNotification);
    }
}

void TopBar::paint (juce::Graphics& g)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);

    auto area = getLocalBounds().reduced (16, 0);
    g.setColour (colours::text);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("CATASTROPHY", area.removeFromLeft (150), juce::Justification::centredLeft);
    g.setColour (colours::accent);
    g.setFont (juce::FontOptions (20.0f));
    g.drawText ("PEDALS", area.removeFromLeft (90), juce::Justification::centredLeft);

    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (11.0f));
    for (auto* knob : { &inGain, &outGain })
        g.drawText (knob == &inGain ? "IN" : "OUT", knob->getBounds().translated (-30, 0).withWidth (26),
                    juce::Justification::centredRight);
}

void TopBar::resized()
{
    auto area = getLocalBounds().reduced (16, 10);
    area.removeFromLeft (250); // title

    libraryButton.setBounds (area.removeFromLeft (84).withSizeKeepingCentre (84, 28));
    area.removeFromLeft (16);
    qualityLabel.setBounds (area.removeFromLeft (60));
    quality.setBounds (area.removeFromLeft (100).withSizeKeepingCentre (100, 28));
    area.removeFromLeft (12);
    flowButton.setBounds (area.removeFromLeft (150).withSizeKeepingCentre (150, 28));
    area.removeFromLeft (12);
    latencyLabel.setBounds (area.removeFromLeft (130));

    // Right side: OUT [knob][meter], IN [knob][meter] reading left to right.
    auto right = area.removeFromRight (380);
    for (auto [knob, meter] : { std::pair { &inGain, &inMeter }, std::pair { &outGain, &outMeter } })
    {
        auto block = right.removeFromLeft (190);
        block.removeFromLeft (30); // label
        knob->setBounds (block.removeFromLeft (44).withSizeKeepingCentre (44, 44));
        block.removeFromLeft (6);
        meter->setBounds (block.removeFromLeft (100).withSizeKeepingCentre (100, 16));
    }
}

} // namespace cp::ui
