#pragma once

#include "core/Limits.h"
#include "core/Pedal.h"

#include <juce_data_structures/juce_data_structures.h>

#include <vector>

namespace cp
{

// Single source of truth for the board layout (message thread):
//
//   <Board schema="1" oversampling="normal" flow="ltr">
//     <Order value="2,0,1"/>
//     <Slots>
//       <Slot id="0" typeId="builtin.overdrive" typeVersion="1"/>
//       ...
//
// Slot ids are stable (0..kMaxSlots-1) so host automation follows a pedal when it
// moves; the processing order is a separate list. Parameter values live in the APVTS.
// Slots keep their typeId even if that type is unknown, so no data is lost on save.
class BoardModel
{
public:
    static constexpr int kSchema = 1;

    struct Listener
    {
        virtual ~Listener() = default;
        virtual void boardChanged() = 0;
    };

    BoardModel();

    // --- Queries
    juce::String        typeOf (int slot) const;        // empty: no pedal in the slot
    int                 typeVersionOf (int slot) const;
    std::vector<int>    order() const;                  // occupied slots, processing order
    int                 positionOf (int slot) const;    // -1 if not in the chain
    int                 freeSlot() const;               // -1 if the board is full
    OversamplingQuality oversampling() const;
    bool                flowMirrored() const;          // true: signal runs right to left on screen

    // --- Edits (each notifies listeners once)
    int  addPedal (const juce::String& typeId, int typeVersion, int position = -1); // returns slot or -1
    void replacePedal (int slot, const juce::String& typeId, int typeVersion);
    void removePedal (int slot);
    void movePedal (int slot, int newPosition);
    void setOversampling (OversamplingQuality);
    void setFlowMirrored (bool);
    void clear();

    // --- Persistence
    std::unique_ptr<juce::XmlElement> toXml() const;
    bool fromXml (const juce::XmlElement&); // false: not a board, nothing changed

    void addListener (Listener* l)    { listeners.add (l); }
    void removeListener (Listener* l) { listeners.remove (l); }

private:
    juce::ValueTree slotNode (int slot) const;
    void setOrder (const std::vector<int>&);
    void normalise();
    void notify();

    juce::ValueTree tree;
    juce::ListenerList<Listener> listeners;
};

} // namespace cp
