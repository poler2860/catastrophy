#pragma once

#include <algorithm>

namespace cp::dsp
{

// Moves linearly toward a target in [0, 1] at a fixed rate (full-scale in
// rampSeconds). Used for bypass, wet/dry and chain fades. Real-time safe.
class LinearRamp
{
public:
    void prepare (double sampleRate, double rampSeconds) noexcept
    {
        step = static_cast<float> (1.0 / std::max (1.0, rampSeconds * sampleRate));
    }

    void snap (float v) noexcept     { value = target = v; }
    void setTarget (float t) noexcept { target = t; }

    float next() noexcept
    {
        if (value < target)      value = std::min (target, value + step);
        else if (value > target) value = std::max (target, value - step);
        return value;
    }

    float current() const noexcept    { return value; }
    float getTarget() const noexcept  { return target; }
    bool  isSettled() const noexcept  { return ! (value < target) && ! (value > target); }

private:
    float value  = 0.0f;
    float target = 0.0f;
    float step   = 1.0f;
};

} // namespace cp::dsp
