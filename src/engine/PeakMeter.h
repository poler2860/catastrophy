#pragma once

#include "core/Limits.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>

namespace cp
{

// Stereo peak level shared between the audio thread (push) and the UI (take).
// Lock-free: the audio thread raises the held peak, the UI reads and clears it.
class PeakMeter
{
public:
    // Audio thread.
    void push (const juce::AudioBuffer<float>& buffer) noexcept
    {
        const int n = buffer.getNumSamples();
        for (int ch = 0; ch < std::min (kNumChannels, buffer.getNumChannels()); ++ch)
        {
            const float m = buffer.getMagnitude (ch, 0, n);
            auto& peak    = peaks[idx (ch)];
            float held    = peak.load (std::memory_order_relaxed);
            while (m > held && ! peak.compare_exchange_weak (held, m, std::memory_order_relaxed))
            {
            }
        }
    }

    // UI thread: linear peak since the last call.
    float take (int channel) noexcept
    {
        return peaks[idx (channel)].exchange (0.0f, std::memory_order_relaxed);
    }

private:
    std::array<std::atomic<float>, kNumChannels> peaks {};
};

} // namespace cp
