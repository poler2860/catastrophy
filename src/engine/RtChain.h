#pragma once

#include "core/Limits.h"

#include <array>
#include <cstdint>

namespace cp
{

class SlotInstance;

// Immutable snapshot of the processing order, executed by the audio thread.
// Holds non-owning pointers: SlotInstances are owned by the AudioEngine's slot table
// (and, after removal, by the ReleasePool until the audio thread has moved on).
struct RtChain
{
    std::array<SlotInstance*, kMaxSlots> slots {};
    int           numSlots   = 0;
    int           latency    = 0;
    std::uint64_t generation = 0;
};

} // namespace cp
