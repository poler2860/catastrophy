#include "ui/LibraryPanel.h"

#include "ui/BoardView.h"
#include "ui/Theme.h"

namespace cp::ui
{

LibraryPanel::LibraryPanel (const PedalRegistry& r)
    : registry (r)
{
    search.setTextToShowWhenEmpty ("Search pedals", colours::dim);
    search.setTitle ("Search pedals");
    search.onTextChange = [this] { filter(); };
    search.onReturnKey  = [this]
    {
        // Enter adds the first match.
        for (const auto& row : rows)
            if (! row.header)
            {
                if (onAdd) onAdd (row.typeId);
                return;
            }
    };
    addAndMakeVisible (search);

    list.setModel (this);
    list.setRowHeight (26);
    list.setTitle ("Pedal library");
    addAndMakeVisible (list);

    refresh();
}

void LibraryPanel::refresh()
{
    all = registry.list();
    filter();
}

void LibraryPanel::setSearchText (const juce::String& text)
{
    search.setText (text, false); // the change message would arrive asynchronously
    filter();
}

juce::StringArray LibraryPanel::visibleTypeIds() const
{
    juce::StringArray ids;
    for (const auto& row : rows)
        if (! row.header)
            ids.add (row.typeId);
    return ids;
}

void LibraryPanel::filter()
{
    const auto query = search.getText().trim();
    rows.clear();

    juce::String category;
    for (const auto& d : all)
    {
        if (query.isNotEmpty() && ! d.name.containsIgnoreCase (query) && ! d.category.containsIgnoreCase (query))
            continue;

        if (d.category != category)
        {
            category = d.category;
            rows.push_back ({ true, category, {}, {} });
        }
        rows.push_back ({ false, d.name, d.typeId, juce::Colour (d.colour) });
    }

    list.updateContent();
    list.deselectAllRows();
    list.repaint();
}

void LibraryPanel::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= getNumRows())
        return;

    const auto& r = rows[idx (row)];
    if (r.header)
    {
        g.setColour (colours::dim);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText (r.text.toUpperCase(), 10, 0, width - 20, height, juce::Justification::bottomLeft);
        return;
    }

    if (selected)
    {
        g.setColour (colours::edge);
        g.fillRoundedRectangle (4.0f, 1.0f, static_cast<float> (width - 8), static_cast<float> (height - 2), 4.0f);
    }

    g.setColour (r.colour);
    g.fillRoundedRectangle (14.0f, static_cast<float> (height) * 0.5f - 6.0f, 9.0f, 12.0f, 2.0f);
    g.setColour (colours::text);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (r.text, 32, 0, width - 40, height, juce::Justification::centredLeft);
}

void LibraryPanel::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    returnKeyPressed (row);
}

void LibraryPanel::returnKeyPressed (int row)
{
    if (row >= 0 && row < getNumRows() && ! rows[idx (row)].header && onAdd)
        onAdd (rows[idx (row)].typeId);
}

juce::var LibraryPanel::getDragSourceDescription (const juce::SparseSet<int>& selected)
{
    if (selected.size() != 1)
        return {};

    const int row = selected[0];
    if (row < 0 || row >= getNumRows() || rows[idx (row)].header)
        return {};

    return libraryDragDescription (rows[idx (row)].typeId);
}

juce::String LibraryPanel::getNameForRow (int row)
{
    return row >= 0 && row < getNumRows() ? rows[idx (row)].text : juce::String();
}

void LibraryPanel::paint (juce::Graphics& g)
{
    g.setColour (colours::panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);

    g.setColour (colours::text);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("LIBRARY", getLocalBounds().reduced (12, 0).removeFromTop (32), juce::Justification::centredLeft);
}

void LibraryPanel::resized()
{
    auto area = getLocalBounds().reduced (8);
    area.removeFromTop (24);
    search.setBounds (area.removeFromTop (28));
    area.removeFromTop (6);
    list.setBounds (area);
}

} // namespace cp::ui
