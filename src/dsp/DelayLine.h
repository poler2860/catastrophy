#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace cp::dsp
{

// Single-channel circular delay line with a power-of-two buffer.
// Delay 0 is the most recently pushed sample. To get y[n] = x[n - D] for a feedback
// loop (read before push), read (D - 1).
class DelayLine
{
public:
    // Allocates. Message/background thread.
    void prepare (int maxDelaySamples)
    {
        std::size_t size = 1;
        while (size < static_cast<std::size_t> (maxDelaySamples) + 4)
            size <<= 1;

        buffer.assign (size, 0.0f);
        mask  = size - 1;
        write = 0;
    }

    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        write = 0;
    }

    void push (float x) noexcept
    {
        buffer[write] = x;
        write = (write + 1) & mask;
    }

    float readInt (int delay) const noexcept
    {
        return buffer[(write - 1 - static_cast<std::size_t> (delay)) & mask];
    }

    // Linear interpolation; delay is clamped to the buffer.
    float read (float delay) const noexcept
    {
        delay = std::clamp (delay, 0.0f, static_cast<float> (mask - 2));
        const auto  whole = static_cast<int> (delay);
        const float frac  = delay - static_cast<float> (whole);
        const float a     = readInt (whole);
        const float b     = readInt (whole + 1);
        return a + frac * (b - a);
    }

    int capacity() const noexcept { return static_cast<int> (mask) - 2; }

private:
    std::vector<float> buffer;
    std::size_t        mask  = 0;
    std::size_t        write = 0;
};

} // namespace cp::dsp
