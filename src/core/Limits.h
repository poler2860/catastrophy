#pragma once

#include <cstddef>

namespace cp
{

// Fixed sizes of the host parameter pool. Frozen at v1.0: changing them changes
// parameter IDs/indices and breaks saved automation.
inline constexpr int kMaxSlots         = 16;
inline constexpr int kMaxParamsPerSlot = 12;

// Internal processing is always stereo.
inline constexpr int kNumChannels = 2;

inline constexpr auto idx (int i) noexcept { return static_cast<std::size_t> (i); }

} // namespace cp
