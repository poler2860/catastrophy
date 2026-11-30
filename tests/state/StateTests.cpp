#include "TestSupport.h"
#include "pedals/builtin/Delay.h"
#include "pedals/builtin/Overdrive.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace cp;
using namespace cp::test;
using Catch::Matchers::WithinAbs;

TEST_CASE ("Host state round-trips board and parameters", "[state]")
{
    Rig a;
    const int drive = a.proc->addPedal ("builtin.overdrive");
    const int delay = a.proc->addPedal ("builtin.delay");
    a.proc->movePedal (delay, 0);
    a.setParam (drive, pedals::Overdrive::Drive, 80.0f);
    a.setParam (delay, pedals::Delay::Time, 250.0f);
    a.setBypass (delay, true);
    a.proc->getBoard().setOversampling (OversamplingQuality::Eco);

    juce::MemoryBlock data;
    a.proc->getStateInformation (data);

    Rig b;
    b.proc->setStateInformation (data.getData(), static_cast<int> (data.getSize()));

    CHECK (b.proc->getBoard().order() == std::vector<int> { delay, drive });
    CHECK (b.proc->getBoard().typeOf (drive) == "builtin.overdrive");
    CHECK (b.proc->getBoard().oversampling() == OversamplingQuality::Eco);
    CHECK (b.proc->getEngine().instance (delay) != nullptr);
    CHECK (b.proc->getLatencySamples() == a.proc->getLatencySamples());

    for (int i = 0; i < b.proc->getParameters().size(); ++i)
        CHECK_THAT (b.proc->getParameters()[i]->getValue(), WithinAbs (a.proc->getParameters()[i]->getValue(), 1e-6));

    CHECK (b.proc->getPool().parameter (delay, pedals::Delay::Time).getText (
               b.proc->getPool().parameter (delay, pedals::Delay::Time).getValue(), 0) == "250 ms");
}

TEST_CASE ("Unknown pedal types survive load and save", "[state]")
{
    Rig a;
    a.proc->addPedal ("builtin.boost");
    a.proc->getBoard().addPedal ("faust.deleted_fuzz", 3); // e.g. the .dsp file is gone

    juce::MemoryBlock data;
    a.proc->getStateInformation (data);

    Rig b;
    b.proc->setStateInformation (data.getData(), static_cast<int> (data.getSize()));
    CHECK (b.proc->getBoard().typeOf (1) == "faust.deleted_fuzz");
    CHECK (b.proc->getEngine().instance (1) == nullptr);
    CHECK (b.proc->getEngine().instance (0) != nullptr);

    juce::MemoryBlock again;
    b.proc->getStateInformation (again);

    Rig c;
    c.proc->setStateInformation (again.getData(), static_cast<int> (again.getSize()));
    CHECK (c.proc->getBoard().typeOf (1) == "faust.deleted_fuzz");
}

TEST_CASE ("M0 sessions without a board load as an empty board", "[state]")
{
    juce::XmlElement root ("CatastrophyPedals");
    root.setAttribute ("schema", 1);
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary (root, data);

    Rig rig;
    rig.proc->addPedal ("builtin.boost");
    rig.proc->setStateInformation (data.getData(), static_cast<int> (data.getSize()));
    CHECK (rig.proc->getBoard().order().empty());

    // Garbage is ignored.
    const char junk[] = "not a state";
    rig.proc->setStateInformation (junk, sizeof (junk));
    CHECK (rig.proc->getBoard().order().empty());
}
