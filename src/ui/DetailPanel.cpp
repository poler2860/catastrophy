#include "ui/DetailPanel.h"

#include "ui/Theme.h"

namespace cp::ui
{

namespace
{
    constexpr int kInfoWidth = 200;
    constexpr int kCellWidth = 88;
}

DetailPanel::DetailPanel (PluginProcessor& p)
    : processor (p)
{
    removeButton.onClick = [this]
    {
        if (slot >= 0)
            processor.removePedal (slot); // the editor rebuilds asynchronously
    };
    addChildComponent (removeButton);
}

void DetailPanel::showSlot (int newSlot)
{
    cells.clear();
    bypassButton.reset();

    typeId = newSlot >= 0 ? processor.getBoard().typeOf (newSlot) : juce::String();
    slot   = typeId.isNotEmpty() ? newSlot : -1;
    desc   = slot >= 0 ? processor.getRegistry().find (typeId) : nullptr;

    removeButton.setVisible (slot >= 0);

    if (slot >= 0)
    {
        auto& pool   = processor.getPool();
        bypassButton = std::make_unique<ToggleSwitch> (pool.bypassParameter (slot), "Bypass");
        addAndMakeVisible (*bypassButton);

        if (desc != nullptr)
        {
            addCell (std::make_unique<ParamKnob> (pool.mixParameter (slot), 1.0f, ParamKnob::Style::Detail), "Mix", true);

            for (int i = 0; i < static_cast<int> (desc->params.size()); ++i)
            {
                const auto& spec  = desc->params[idx (i)];
                auto&       param = pool.parameter (slot, i);

                switch (spec.kind)
                {
                    case ParamKind::Continuous:
                        addCell (std::make_unique<ParamKnob> (param, spec.defaultNormalised(), ParamKnob::Style::Detail),
                                 spec.name, true);
                        break;
                    case ParamKind::Choice:
                        addCell (std::make_unique<ChoiceBox> (param, spec), spec.name, false);
                        break;
                    case ParamKind::Toggle:
                        addCell (std::make_unique<ToggleSwitch> (param, spec.name), spec.name, false);
                        break;
                }
            }
        }
    }

    resized();
    repaint();
}

void DetailPanel::addCell (std::unique_ptr<juce::Component> control, const juce::String& label, bool isKnob)
{
    control->setTitle (label);
    addAndMakeVisible (*control);
    cells.push_back ({ std::move (control), label, {}, isKnob });
}

void DetailPanel::paint (juce::Graphics& g)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);

    auto info = getLocalBounds().reduced (14, 12).removeFromLeft (kInfoWidth);

    if (slot < 0)
    {
        g.setColour (colours::dim);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText ("Select a pedal to see all of its controls", getLocalBounds(), juce::Justification::centred);
        return;
    }

    const auto colour = desc != nullptr ? juce::Colour (desc->colour) : juce::Colours::grey;
    g.setColour (colour);
    g.fillRoundedRectangle (info.removeFromTop (6).toFloat(), 3.0f);
    info.removeFromTop (8);

    g.setColour (colours::text);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText (desc != nullptr ? desc->name : "Missing pedal", info.removeFromTop (26), juce::Justification::centredLeft);

    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (12.0f));
    const auto sub = desc != nullptr ? desc->category + "  -  slot " + juce::String (slot + 1)
                                     : typeId + " is not installed";
    g.drawText (sub, info.removeFromTop (18), juce::Justification::centredLeft);

    g.setColour (colours::edge);
    g.fillRect (getLocalBounds().reduced (0, 12).withX (kInfoWidth + 22).withWidth (1));

    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (11.0f));
    for (const auto& c : cells)
        g.drawFittedText (c.label.toUpperCase(), c.labelArea, juce::Justification::centred, 1);
}

void DetailPanel::resized()
{
    auto area = getLocalBounds().reduced (14, 12);
    auto info = area.removeFromLeft (kInfoWidth);
    info.removeFromTop (64);

    auto buttons = info.removeFromBottom (28);
    if (bypassButton != nullptr)
        bypassButton->setBounds (buttons.removeFromLeft (96));
    buttons.removeFromLeft (8);
    removeButton.setBounds (buttons.removeFromLeft (96));

    area.removeFromLeft (24);

    // One row of cells; wraps to a second row when a pedal has many parameters.
    const int perRow = std::max (1, area.getWidth() / kCellWidth);
    const int rows   = (static_cast<int> (cells.size()) + perRow - 1) / perRow;
    const int rowH   = rows > 1 ? area.getHeight() / rows : std::min (area.getHeight(), 130);
    auto grid        = area.withSizeKeepingCentre (area.getWidth(), rowH * std::max (1, rows)).withX (area.getX());

    for (size_t i = 0; i < cells.size(); ++i)
    {
        const int col  = static_cast<int> (i) % perRow;
        const int row  = static_cast<int> (i) / perRow;
        auto cell      = juce::Rectangle<int> (grid.getX() + col * kCellWidth, grid.getY() + row * rowH, kCellWidth, rowH).reduced (4, 2);
        auto& c        = cells[i];
        c.labelArea    = cell.removeFromTop (16);

        if (c.isKnob)
            c.control->setBounds (cell);
        else
            c.control->setBounds (cell.withSizeKeepingCentre (cell.getWidth(), 26));
    }
}

} // namespace cp::ui
