#pragma once

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace cp
{

// Defers destruction of objects the audio thread may still be using, so the audio
// thread never runs a destructor. Message thread only.
class ReleasePool
{
public:
    // obj may be deleted once the audio thread runs chain generation >= safeGeneration.
    template <typename T>
    void retire (std::unique_ptr<T> obj, std::uint64_t safeGeneration)
    {
        if (obj != nullptr)
            items.emplace_back (safeGeneration, std::shared_ptr<void> (std::move (obj)));
    }

    void collect (std::uint64_t liveGeneration)
    {
        std::erase_if (items, [liveGeneration] (const auto& item) { return item.first <= liveGeneration; });
    }

    void clear() { items.clear(); }
    std::size_t pending() const noexcept { return items.size(); }

private:
    std::vector<std::pair<std::uint64_t, std::shared_ptr<void>>> items;
};

} // namespace cp
