#include "TestSupport.h"
#include "pedals/builtin/Delay.h"
#include "pedals/builtin/Overdrive.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace cp;
using Catch::Matchers::WithinAbs;

TEST_CASE ("The parameter pool has a fixed layout", "[params]")
{
    PluginProcessor proc;
    const auto& params = proc.getParameters();

    REQUIRE (params.size() == 2 + kMaxSlots * (2 + kMaxParamsPerSlot));
    CHECK (params.size() == 226);

    auto id = [&] (int i) { return dynamic_cast<juce::AudioProcessorParameterWithID*> (params[i])->paramID; };
    CHECK (id (0) == "in_gain");
    CHECK (id (1) == "out_gain");
    CHECK (id (2) == "s0_bypass");
    CHECK (id (3) == "s0_mix");
    CHECK (id (4) == "s0_p0");
    CHECK (id (15) == "s0_p11");
    CHECK (id (16) == "s1_bypass");
    CHECK (id (225) == "s15_p11");
}

TEST_CASE ("Slot parameters follow the pedal in the slot", "[params]")
{
    PluginProcessor proc;
    auto& pool = proc.getPool();

    CHECK (pool.parameter (0, 0).getName (100) == "S1 -");

    const int slot = proc.addPedal ("builtin.overdrive");
    REQUIRE (slot == 0);

    auto& drive = pool.parameter (0, pedals::Overdrive::Drive);
    CHECK (drive.getName (100) == "S1 Overdrive: Drive");
    CHECK (pool.parameter (0, 5).getName (100) == "S1 -");
    CHECK (drive.getText (drive.getValue(), 0) == "50 %");
    CHECK_THAT (drive.getValueForText ("75"), WithinAbs (0.75, 1e-6));
    CHECK (pool.parameter (0, pedals::Overdrive::Mode).getText (1.0f, 0) == "Bright");

    // Replacing the pedal renames and resets to the new pedal's defaults.
    drive.setValueNotifyingHost (0.9f);
    proc.getPool().bypassParameter (0).setValueNotifyingHost (1.0f);
    proc.replacePedal (0, "builtin.delay");

    auto& time = pool.parameter (0, pedals::Delay::Time);
    CHECK (time.getName (100) == "S1 Delay: Time");
    CHECK (time.getText (time.getValue(), 0) == "400 ms");
    CHECK_THAT (time.getValue(), WithinAbs (pedals::Delay::staticDescriptor().params[0].defaultNormalised(), 1e-6));
    CHECK (proc.getPool().bypassParameter (0).getValue() < 0.5f);

    proc.removePedal (0);
    CHECK (time.getName (100) == "S1 -");
}
