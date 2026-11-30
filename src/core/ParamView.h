#pragma once

#include "core/Limits.h"
#include "core/ParamSpec.h"

#include <array>
#include <atomic>

namespace cp
{

// Read-only view of one slot's parameter values. Built on the message thread when a
// pedal is placed in a slot; read on the audio thread with relaxed atomic loads.
class ParamView
{
public:
    float get (int index) const noexcept
    {
        const auto& e = entries[idx (index)];
        return e.source != nullptr ? e.map.toPlain (e.source->load (std::memory_order_relaxed)) : 0.0f;
    }

    bool getBool (int index) const noexcept   { return get (index) >= 0.5f; }
    int  getChoice (int index) const noexcept { return static_cast<int> (get (index)); }

    float getNormalised (int index) const noexcept
    {
        const auto& e = entries[idx (index)];
        return e.source != nullptr ? e.source->load (std::memory_order_relaxed) : 0.0f;
    }

    int size() const noexcept { return count; }

    // Message thread only, before the view is handed to the audio thread.
    void bind (int index, const std::atomic<float>* normalisedSource, ParamMapping mapping) noexcept
    {
        jassert (index >= 0 && index < kMaxParamsPerSlot);
        entries[idx (index)] = { normalisedSource, mapping };
        count = std::max (count, index + 1);
    }

private:
    struct Entry
    {
        const std::atomic<float>* source = nullptr;
        ParamMapping              map;
    };

    std::array<Entry, kMaxParamsPerSlot> entries {};
    int count = 0;
};

} // namespace cp
