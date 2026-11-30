#pragma once

#include "core/Pedal.h"

#include <juce_events/juce_events.h>

#include <functional>
#include <map>
#include <memory>

namespace cp
{

using PedalFactory = std::function<std::unique_ptr<Pedal>()>;

// All pedal types known to this instance: built-ins plus runtime pedals.
// Message thread only.
class PedalRegistry
{
public:
    // Adds a type, or replaces an existing type with the same typeId.
    void add (PedalDescriptor descriptor, PedalFactory factory);
    void remove (const juce::String& typeId);

    std::unique_ptr<Pedal> create (const juce::String& typeId) const;

    // Valid until the registry changes.
    const PedalDescriptor* find (const juce::String& typeId) const;

    // Sorted by category, then name.
    std::vector<PedalDescriptor> list() const;

    juce::ChangeBroadcaster& changes() noexcept { return broadcaster; }

private:
    struct Entry
    {
        PedalDescriptor descriptor;
        PedalFactory    factory;
    };

    std::map<juce::String, Entry> entries;
    juce::ChangeBroadcaster broadcaster;
};

} // namespace cp
