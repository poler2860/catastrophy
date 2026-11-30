#include "AllocationGuard.h"
#include "TestSupport.h"
#include "pedals/builtin/Delay.h"
#include "pedals/builtin/Overdrive.h"

#include <catch2/catch_test_macros.hpp>

using namespace cp;
using namespace cp::test;

namespace
{
    void processGuarded (Rig& rig, int blocks, const std::function<void (int)>& perBlock = {})
    {
        juce::AudioBuffer<float> buffer (2, rig.blockSize);
        juce::MidiBuffer midi;
        juce::Random random (7);

        const ScopedAllocationGuard guard;
        for (int b = 0; b < blocks; ++b)
        {
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < rig.blockSize; ++i)
                    buffer.setSample (ch, i, random.nextFloat() - 0.5f);

            if (perBlock)
                perBlock (b);

            rig.proc->processBlock (buffer, midi);
        }
    }
}

TEST_CASE ("processBlock does not allocate", "[rt]")
{
    Rig rig;
    const int boost = rig.proc->addPedal ("builtin.boost");
    const int drive = rig.proc->addPedal ("builtin.overdrive");
    const int delay = rig.proc->addPedal ("builtin.delay");
    rig.runSilence (rig.blockSize * 20); // warm-up

    auto& pool = rig.proc->getPool();
    auto& driveParam = pool.parameter (drive, pedals::Overdrive::Drive);
    auto& timeParam  = pool.parameter (delay, pedals::Delay::Time);
    auto& modeParam  = pool.parameter (delay, pedals::Delay::Mode);
    auto& bypass     = pool.bypassParameter (boost);

    // Host automation arrives on the audio thread.
    resetAllocationViolations();
    processGuarded (rig, 400, [&] (int b)
    {
        driveParam.setValueNotifyingHost (static_cast<float> (b % 50) / 50.0f);
        timeParam.setValueNotifyingHost (static_cast<float> (b % 30) / 30.0f);
        modeParam.setValueNotifyingHost (b % 100 < 50 ? 0.0f : 1.0f);
        bypass.setValueNotifyingHost (b % 40 < 20 ? 0.0f : 1.0f);
    });
    CHECK (allocationViolations() == 0);
}

TEST_CASE ("Chain swaps do not allocate on the audio thread", "[rt]")
{
    Rig rig;
    const int boost = rig.proc->addPedal ("builtin.boost");
    rig.proc->addPedal ("builtin.overdrive");
    const int delay = rig.proc->addPedal ("builtin.delay");
    rig.runSilence (rig.blockSize * 20);

    resetAllocationViolations();

    // Message thread edits (allowed to allocate), then audio blocks under the guard.
    rig.proc->movePedal (delay, 0);
    processGuarded (rig, 20);

    rig.proc->removePedal (boost);
    processGuarded (rig, 20);

    rig.proc->addPedal ("builtin.boost", 1);
    processGuarded (rig, 20);

    rig.proc->getBoard().setOversampling (OversamplingQuality::High);
    processGuarded (rig, 20);

    CHECK (allocationViolations() == 0);

    // Everything retired along the way can now be freed.
    rig.proc->getEngine().collectGarbage();
    CHECK (rig.proc->getEngine().pendingReleases() == 0);
}
