#include "core/PedalRegistry.h"

namespace cp
{

void PedalRegistry::add (PedalDescriptor descriptor, PedalFactory factory)
{
    jassert (descriptor.typeId.isNotEmpty() && factory != nullptr);
    jassert (static_cast<int> (descriptor.params.size()) <= kMaxParamsPerSlot);

    auto typeId = descriptor.typeId;
    entries.insert_or_assign (typeId, Entry { std::move (descriptor), std::move (factory) });
    broadcaster.sendChangeMessage();
}

void PedalRegistry::remove (const juce::String& typeId)
{
    if (entries.erase (typeId) > 0)
        broadcaster.sendChangeMessage();
}

std::unique_ptr<Pedal> PedalRegistry::create (const juce::String& typeId) const
{
    const auto it = entries.find (typeId);
    return it != entries.end() ? it->second.factory() : nullptr;
}

const PedalDescriptor* PedalRegistry::find (const juce::String& typeId) const
{
    const auto it = entries.find (typeId);
    return it != entries.end() ? &it->second.descriptor : nullptr;
}

std::vector<PedalDescriptor> PedalRegistry::list() const
{
    std::vector<PedalDescriptor> result;
    result.reserve (entries.size());

    for (const auto& [id, entry] : entries)
        result.push_back (entry.descriptor);

    std::sort (result.begin(), result.end(), [] (const auto& a, const auto& b)
    {
        return a.category != b.category ? a.category < b.category : a.name < b.name;
    });

    return result;
}

} // namespace cp
