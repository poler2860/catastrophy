#include "pedals/builtin/RegisterBuiltins.h"

#include "core/PedalRegistry.h"
#include "pedals/builtin/Boost.h"
#include "pedals/builtin/Delay.h"
#include "pedals/builtin/Overdrive.h"

namespace cp
{

namespace
{
    template <typename P>
    void add (PedalRegistry& registry)
    {
        registry.add (P::staticDescriptor(), [] { return std::make_unique<P>(); });
    }
}

void registerBuiltinPedals (PedalRegistry& registry)
{
    add<pedals::Boost> (registry);
    add<pedals::Overdrive> (registry);
    add<pedals::Delay> (registry);
}

} // namespace cp
