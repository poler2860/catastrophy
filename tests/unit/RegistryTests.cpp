#include "core/PedalRegistry.h"
#include "pedals/builtin/RegisterBuiltins.h"

#include <catch2/catch_test_macros.hpp>

using namespace cp;

TEST_CASE ("Built-in pedals register and create", "[registry]")
{
    PedalRegistry registry;
    registerBuiltinPedals (registry);

    const auto list = registry.list();
    REQUIRE (list.size() == 3);

    // Sorted by category, then name.
    CHECK (list[0].category == "Drive");
    CHECK (list[1].category == "Time");
    CHECK (list[2].category == "Utility");

    for (const auto& desc : list)
    {
        CHECK (static_cast<int> (desc.params.size()) <= kMaxParamsPerSlot);

        auto pedal = registry.create (desc.typeId);
        REQUIRE (pedal != nullptr);
        CHECK (pedal->descriptor().typeId == desc.typeId);
    }

    CHECK (registry.create ("builtin.nope") == nullptr);
    CHECK (registry.find ("builtin.nope") == nullptr);
}

TEST_CASE ("Registry add replaces, remove deletes", "[registry]")
{
    PedalRegistry registry;
    registerBuiltinPedals (registry);

    auto desc = *registry.find ("builtin.boost");
    desc.name = "Renamed";
    registry.add (desc, [] { return std::unique_ptr<Pedal>(); });
    CHECK (registry.find ("builtin.boost")->name == "Renamed");
    CHECK (registry.list().size() == 3);

    registry.remove ("builtin.boost");
    CHECK (registry.find ("builtin.boost") == nullptr);
    CHECK (registry.list().size() == 2);
}
