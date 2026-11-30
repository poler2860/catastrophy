#pragma once

#include "core/ParamSpec.h"

#include <vector>

namespace cp
{

// Static metadata of a pedal type. The UI and the host parameter mapping are
// generated from it. Kept free of GUI types so the core stays headless.
struct PedalDescriptor
{
    juce::String           typeId;          // "builtin.overdrive", "faust.my_fuzz"
    int                    version = 1;     // bump when params change; migrations use it
    juce::String           name;            // "Overdrive"
    juce::String           category;        // Drive, Dynamics, Modulation, Time, Filter, Amp/Cab, Utility
    juce::uint32           colour = 0xff808080; // enclosure colour, ARGB
    std::vector<ParamSpec> params;          // at most kMaxParamsPerSlot
    bool                   supportsTrails = false;

    int indexOf (const juce::String& paramId) const noexcept
    {
        for (size_t i = 0; i < params.size(); ++i)
            if (params[i].id == paramId)
                return static_cast<int> (i);
        return -1;
    }
};

} // namespace cp
