#include "engine/AudioEngine.h"

#include "state/BoardModel.h"

namespace cp
{

AudioEngine::AudioEngine (PedalRegistry& r, ParameterPool& p)
    : registry (r), pool (p)
{
    const std::lock_guard lock (editLock);
    publishLocked();
    adoptPublishedLocked();
    startTimer (250);
}

AudioEngine::~AudioEngine()
{
    stopTimer();
}

void AudioEngine::prepare (const ProcessSpec& newSpec)
{
    const std::lock_guard lock (editLock);

    spec = newSpec;
    spec.oversampling = quality;
    prepared = true;

    // Audio is stopped, so instances can be re-prepared in place.
    for (auto& inst : table)
        if (inst != nullptr)
            inst->prepare (spec);

    fadeGain.prepare (spec.sampleRate, kChainFadeSeconds);
    audioMaxBlock = std::max (1, spec.maxBlockSize);
    publishLocked();
    adoptPublishedLocked();
}

void AudioEngine::release()
{
    collectGarbage();
}

void AudioEngine::sync (const BoardModel& board)
{
    const std::lock_guard lock (editLock);

    std::vector<std::unique_ptr<SlotInstance>> removed;

    // A quality change re-prepares every pedal; fresh instances keep this race-free.
    const bool qualityChanged = board.oversampling() != quality;
    quality = board.oversampling();
    spec.oversampling = quality;

    for (int s = 0; s < kMaxSlots; ++s)
    {
        auto& slot = table[idx (s)];
        const auto wanted = board.typeOf (s);
        const bool same = slot != nullptr && slot->typeId() == wanted && ! qualityChanged;

        if (same)
            continue;

        if (slot != nullptr)
            removed.push_back (std::move (slot));

        if (wanted.isEmpty())
            continue;

        // Unknown types (deleted runtime pedal, failed compile) stay in the board but
        // get no instance. A MissingPedal placeholder replaces this in M4.
        auto pedal = registry.create (wanted);
        if (pedal == nullptr)
            continue;

        auto view = pool.makeView (s, pedal->descriptor());
        slot = std::make_unique<SlotInstance> (s, std::move (pedal), view, pool.bypassValue (s), pool.mixValue (s));
        if (prepared)
            slot->prepare (spec);
    }

    order.clear();
    for (int s : board.order())
        if (table[idx (s)] != nullptr)
            order.push_back (s);

    publishLocked();

    // Chains older than the one just published may still point at removed instances.
    for (auto& inst : removed)
        releasePool.retire (std::move (inst), publishedChain->generation);
}

void AudioEngine::publishLocked()
{
    auto chain = std::make_unique<RtChain>();
    chain->generation = nextGeneration++;

    for (int s : order)
    {
        auto* inst = table[idx (s)].get();
        chain->slots[idx (chain->numSlots++)] = inst;
        chain->latency += inst->latencySamples();
    }

    published.store (chain.get(), std::memory_order_release);

    if (publishedChain != nullptr)
        releasePool.retire (std::move (publishedChain), chain->generation);

    publishedChain = std::move (chain);
}

void AudioEngine::adoptPublishedLocked()
{
    current = published.load (std::memory_order_acquire);
    liveGeneration.store (current->generation, std::memory_order_release);
    fade = Fade::None;
    fadeGain.snap (1.0f);
    releasePool.collect (current->generation);
}

int AudioEngine::latencySamples() const noexcept
{
    const std::lock_guard lock (editLock);
    return publishedChain->latency;
}

void AudioEngine::collectGarbage()
{
    const std::lock_guard lock (editLock);
    releasePool.collect (liveGeneration.load (std::memory_order_acquire));
}

std::size_t AudioEngine::pendingReleases() const
{
    const std::lock_guard lock (editLock);
    return releasePool.pending();
}

SlotInstance* AudioEngine::instance (int slot) const
{
    const std::lock_guard lock (editLock);
    return table[idx (slot)].get();
}

bool AudioEngine::takeFault (int slot)
{
    const std::lock_guard lock (editLock);
    auto* inst = table[idx (slot)].get();
    return inst != nullptr && inst->faulted.exchange (false);
}

// --- Audio thread ------------------------------------------------------------------

void AudioEngine::process (juce::AudioBuffer<float>& buffer) noexcept
{
    auto* latest = published.load (std::memory_order_acquire);

    // Topology changed: fade the old chain out, swap, fade the new one in. Old and new
    // chains share pedal objects, so they cannot run in parallel for a crossfade.
    if (latest != current && fade != Fade::Out)
    {
        fade = Fade::Out;
        fadeGain.setTarget (0.0f);
    }

    const int total    = buffer.getNumSamples();
    const int maxBlock = audioMaxBlock;

    for (int start = 0; start < total; start += maxBlock)
    {
        const int n = std::min (maxBlock, total - start);
        juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), static_cast<size_t> (kNumChannels),
                                            static_cast<size_t> (start), static_cast<size_t> (n));

        for (int i = 0; i < current->numSlots; ++i)
            current->slots[idx (i)]->process (block);

        if (fade != Fade::None)
        {
            auto* l = block.getChannelPointer (0);
            auto* r = block.getChannelPointer (1);
            for (size_t i = 0; i < static_cast<size_t> (n); ++i)
            {
                const float g = fadeGain.next();
                l[i] *= g;
                r[i] *= g;
            }

            if (fade == Fade::Out && fadeGain.isSettled())
            {
                current = published.load (std::memory_order_acquire);
                liveGeneration.store (current->generation, std::memory_order_release);
                fade = Fade::In;
                fadeGain.setTarget (1.0f);
            }
            else if (fade == Fade::In && fadeGain.isSettled())
            {
                fade = Fade::None;
            }
        }
    }
}

} // namespace cp
