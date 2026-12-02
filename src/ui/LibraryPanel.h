#pragma once

#include "core/PedalRegistry.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace cp::ui
{

// Searchable list of pedal types grouped by category. Entries can be dragged onto
// the board or double-clicked to add them at the end of the chain.
class LibraryPanel final : public juce::Component,
                           private juce::ListBoxModel
{
public:
    explicit LibraryPanel (const PedalRegistry&);

    // Re-reads the registry (call when it changes).
    void refresh();

    std::function<void (const juce::String& typeId)> onAdd;

    void paint (juce::Graphics&) override;
    void resized() override;

    // For tests: the type ids currently listed, in display order.
    juce::StringArray visibleTypeIds() const;
    void setSearchText (const juce::String&);

private:
    struct Row
    {
        bool         header = false;
        juce::String text;    // category for headers, pedal name otherwise
        juce::String typeId;
        juce::Colour colour;
    };

    int  getNumRows() override { return static_cast<int> (rows.size()); }
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void returnKeyPressed (int lastRowSelected) override;
    juce::var getDragSourceDescription (const juce::SparseSet<int>& selectedRows) override;
    juce::String getNameForRow (int row) override;

    void filter();

    const PedalRegistry& registry;
    std::vector<PedalDescriptor> all;
    std::vector<Row> rows;

    juce::TextEditor search;
    juce::ListBox    list;
};

} // namespace cp::ui
