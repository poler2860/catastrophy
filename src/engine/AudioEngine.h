#pragma once

#include "core/PedalRegistry.h"
#include "dsp/LinearRamp.h"
#include "engine/ParameterPool.h"
#include "engine/ReleasePool.h"
#include "engine/RtChain.h"
#include "engine/SlotInstance.h"

#include <mutex>

namespace cp
{

class BoardModel;

// Owns the pedal instances (the slot table), builds immutable RtChain snapshots from
// the BoardModel and hands them to the audio thread with an atomic pointer swap.
//
// Threading:
//   sync / prepare / release / collectGarbage   message thread (prepare: audio stopped)
//   process                                     audio thread only
class AudioEngine : private juce::Timer
{
public:
    AudioEngine (PedalRegistry&, ParameterPool&);
    ~AudioEngine() override;

    // Audio is stopped while these run (prepareToPlay / releaseResources).
    void prepare (const ProcessSpec&);
    void release();

    // Rebuilds the slot table from the board and publishes a new chain.
    // Unchanged pedals are kept, so their DSP state (delay tails) survives.
    void sync (const BoardModel&);

    // Latency of the most recently published chain.
    int latencySamples() const noexcept;

    // Audio thread. Buffer must have at least 2 channels; any length.
    void process (juce::AudioBuffer<float>&) noexcept;

    // Message thread: deletes retired chains/pedals the audio thread no longer uses.
    // Also runs on a timer.
    void collectGarbage();

    // UI / tests (message thread).
    SlotInstance* instance (int slot) const;
    bool          takeFault (int slot);       // reads and clears the NaN-guard flag
    std::size_t   pendingReleases() const;

    static constexpr double kChainFadeSeconds = 0.005;

private:
    void publishLocked();
    void adoptPublishedLocked(); // audio stopped: make the published chain current now
    void timerCallback() override { collectGarbage(); }

    PedalRegistry& registry;
    ParameterPool& pool;

    // --- Message-thread state (guarded by editLock; prepare() may run on another thread)
    mutable std::mutex editLock;
    ProcessSpec spec;
    bool        prepared = false;
    std::array<std::unique_ptr<SlotInstance>, kMaxSlots> table;
    std::vector<int> order;
    OversamplingQuality quality = OversamplingQuality::Normal;
    std::unique_ptr<RtChain> publishedChain;
    std::uint64_t nextGeneration = 1;
    ReleasePool releasePool;

    // --- Shared
    std::atomic<RtChain*>      published { nullptr };
    std::atomic<std::uint64_t> liveGeneration { 0 };

    // --- Audio-thread state
    enum class Fade { None, Out, In };
    RtChain*        current = nullptr;
    Fade            fade    = Fade::None;
    dsp::LinearRamp fadeGain;
    int             audioMaxBlock = 512; // copy of spec.maxBlockSize, written only in prepare()
};

} // namespace cp
