#include "TestSupport.h"
#include "pedals/builtin/Boost.h"
#include "pedals/builtin/Delay.h"
#include "pedals/builtin/Overdrive.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace cp;
using namespace cp::test;
using Catch::Matchers::WithinAbs;

namespace
{
    // A broken pedal: outputs NaN.
    class NanPedal final : public Pedal
    {
    public:
        static const PedalDescriptor& staticDescriptor()
        {
            static const PedalDescriptor d = []
            {
                PedalDescriptor desc;
                desc.typeId = "test.nan";
                desc.name   = "NaN";
                return desc;
            }();
            return d;
        }

        const PedalDescriptor& descriptor() const noexcept override { return staticDescriptor(); }
        void prepare (const ProcessSpec&) override {}
        void reset() noexcept override { ++resets; }
        void process (juce::dsp::AudioBlock<float>& block, const ParamView&) noexcept override
        {
            block.fill (std::numeric_limits<float>::quiet_NaN());
        }

        int resets = 0;
    };
}

TEST_CASE ("An empty board passes audio through bit-exactly", "[engine]")
{
    Rig rig;
    const auto in  = sine (rig.sampleRate, 440.0, 4096);
    const auto out = rig.run (in);
    CHECK (maxDiff (out, in, 0, 4096) == 0.0f);
    CHECK (rig.proc->getLatencySamples() == 0);
}

TEST_CASE ("Boost applies its gain", "[engine]")
{
    Rig rig;
    const int slot = rig.proc->addPedal ("builtin.boost");
    rig.setParam (slot, pedals::Boost::Gain, 6.0206f); // x2

    const auto in  = sine (rig.sampleRate, 440.0, samples (rig.sampleRate, 0.2));
    const auto out = rig.run (in);

    // After the chain fade-in and gain smoothing settle, out == 2 * in.
    juce::AudioBuffer<float> expected (in);
    expected.applyGain (2.0f);
    CHECK (maxDiff (out, expected, samples (rig.sampleRate, 0.1), in.getNumSamples()) < 1.0e-4f);
}

TEST_CASE ("Bypass and mix 0 give the dry signal exactly", "[engine]")
{
    Rig rig;
    const int slot = rig.proc->addPedal ("builtin.boost");
    rig.setParam (slot, pedals::Boost::Gain, 12.0f);

    const auto in    = sine (rig.sampleRate, 440.0, samples (rig.sampleRate, 0.1));
    const int  after = samples (rig.sampleRate, 0.05);

    rig.setBypass (slot, true);
    CHECK (maxDiff (rig.run (in), in, after, in.getNumSamples()) == 0.0f);

    rig.setBypass (slot, false);
    rig.setMix (slot, 0.0f);
    CHECK (maxDiff (rig.run (in), in, after, in.getNumSamples()) == 0.0f);

    rig.setMix (slot, 1.0f);
    CHECK (maxDiff (rig.run (in), in, after, in.getNumSamples()) > 0.1f);
}

TEST_CASE ("Latency is reported and compensated in the dry path", "[engine]")
{
    Rig rig;
    const int slot = rig.proc->addPedal ("builtin.overdrive");
    const int latency = rig.proc->getEngine().instance (slot)->latencySamples();

    REQUIRE (latency > 0);
    CHECK (rig.proc->getLatencySamples() == latency);

    // Bypassed or fully dry, the pedal is a pure delay of `latency` samples.
    const auto in    = sine (rig.sampleRate, 220.0, samples (rig.sampleRate, 0.1));
    const int  after = samples (rig.sampleRate, 0.05);

    rig.setBypass (slot, true);
    rig.runSilence (samples (rig.sampleRate, 0.05));
    CHECK (maxDiffDelayed (rig.run (in), in, latency, after, in.getNumSamples()) == 0.0f);

    rig.setBypass (slot, false);
    rig.setMix (slot, 0.0f);
    rig.runSilence (samples (rig.sampleRate, 0.05));
    CHECK (maxDiffDelayed (rig.run (in), in, latency, after, in.getNumSamples()) < 1.0e-6f);

    // A quality change re-creates the pedal (it cannot be re-prepared while the audio
    // thread may use it) and the reported latency follows the new instance.
    auto* before = rig.proc->getEngine().instance (slot);
    rig.proc->getBoard().setOversampling (OversamplingQuality::High);
    CHECK (rig.proc->getEngine().instance (slot) != before);
    CHECK (rig.proc->getLatencySamples() == rig.proc->getEngine().instance (slot)->latencySamples());
}

TEST_CASE ("Reordering keeps pedal instances and their state", "[engine]")
{
    Rig rig;
    const int delay = rig.proc->addPedal ("builtin.delay");
    const int boost = rig.proc->addPedal ("builtin.boost");
    rig.setParam (delay, pedals::Delay::Time, 100.0f);
    rig.setParam (delay, pedals::Delay::Feedback, 0.0f);
    rig.setParam (delay, pedals::Delay::Level, 100.0f);
    rig.setParam (delay, pedals::Delay::Tone, 100.0f);
    rig.setParam (boost, pedals::Boost::Gain, 0.0f);
    rig.runSilence (samples (rig.sampleRate, 0.05)); // let the add fades settle

    auto* delayInstance = rig.proc->getEngine().instance (delay);

    // Impulse into the delay, then move the boost in front of it while the echo is in flight.
    const auto first = rig.run (impulse (samples (rig.sampleRate, 0.05)));
    rig.proc->movePedal (boost, 0);
    CHECK (rig.proc->getBoard().order() == std::vector<int> { boost, delay });
    CHECK (rig.proc->getEngine().instance (delay) == delayInstance);

    const auto rest = rig.runSilence (samples (rig.sampleRate, 0.1));
    // The echo lands 100 ms after the impulse = 50 ms into `rest`.
    CHECK (peak (rest, samples (rig.sampleRate, 0.045), samples (rig.sampleRate, 0.06)) > 0.3f);
    CHECK (first.getNumSamples() > 0);

    // Retired chains are freed once the audio thread has moved on.
    rig.proc->getEngine().collectGarbage();
    CHECK (rig.proc->getEngine().pendingReleases() == 0);
}

TEST_CASE ("The NaN guard mutes a broken pedal and flags it", "[engine]")
{
    Rig rig;
    rig.proc->getRegistry().add (NanPedal::staticDescriptor(), [] { return std::make_unique<NanPedal>(); });
    const int slot = rig.proc->addPedal ("test.nan");
    REQUIRE (slot >= 0);

    const auto out = rig.run (sine (rig.sampleRate, 440.0, 2048));
    CHECK (allFinite (out));
    // The old (empty) chain plays dry while it fades out; after the swap, silence.
    CHECK (peak (out, samples (rig.sampleRate, 0.006), 2048) == 0.0f);
    CHECK (rig.proc->getEngine().takeFault (slot));
    CHECK_FALSE (rig.proc->getEngine().takeFault (slot)); // cleared after reading
}

TEST_CASE ("Host blocks larger than prepared are split", "[engine]")
{
    Rig rig (48000.0, 64);
    const int slot = rig.proc->addPedal ("builtin.boost");
    rig.setParam (slot, pedals::Boost::Gain, 6.0206f);
    rig.runSilence (4800);

    auto in = sine (rig.sampleRate, 440.0, 1000);
    juce::AudioBuffer<float> buf (in);
    juce::MidiBuffer midi;
    rig.proc->processBlock (buf, midi); // 1000 > 64

    in.applyGain (2.0f);
    CHECK (maxDiff (buf, in, 0, 1000) < 1.0e-4f);
}

TEST_CASE ("All built-in pedals survive extreme input", "[engine]")
{
    for (const auto* typeId : { "builtin.boost", "builtin.overdrive", "builtin.delay" })
    {
        for (const double sr : { 44100.0, 96000.0, 192000.0 })
        {
            Rig rig (sr, 512);
            const int slot = rig.proc->addPedal (typeId);
            REQUIRE (slot >= 0);

            juce::AudioBuffer<float> loud (2, samples (sr, 0.2));
            juce::Random random (42);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < loud.getNumSamples(); ++i)
                    loud.setSample (ch, i, random.nextFloat() * 2.0f - 1.0f);

            CHECK (allFinite (rig.run (loud)));
            CHECK (allFinite (rig.runSilence (samples (sr, 0.1))));
            CHECK_FALSE (rig.proc->getEngine().takeFault (slot));
        }
    }
}

TEST_CASE ("Overdrive oversampling follows the quality setting", "[engine]")
{
    // Latency of the oversampler at each quality, for information and sanity.
    std::array<int, 3> latencies {};
    int i = 0;
    for (auto q : { OversamplingQuality::Eco, OversamplingQuality::Normal, OversamplingQuality::High })
    {
        pedals::Overdrive od;
        od.prepare ({ 48000.0, 256, 2, q });
        latencies[idx (i++)] = od.latencySamples();
    }

    UNSCOPED_INFO ("latency eco/normal/high: " << latencies[0] << "/" << latencies[1] << "/" << latencies[2]);
    CHECK (latencies[0] > 0);
    CHECK (latencies[0] <= latencies[1]);
    CHECK (latencies[1] <= latencies[2]);
    CHECK (latencies[2] < 64);
}
