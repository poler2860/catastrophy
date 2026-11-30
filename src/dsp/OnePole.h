#pragma once

#include <algorithm>
#include <cmath>

namespace cp::dsp
{

// Topology-preserving-transform one-pole filter (one channel).
// setCutoff() calls tan(), so update it per block, not per sample.
class OnePole
{
public:
    void setCutoff (double hz, double sampleRate) noexcept
    {
        const double fc = std::clamp (hz, 1.0, 0.49 * sampleRate);
        const double g  = std::tan (kPi * fc / sampleRate);
        G = static_cast<float> (g / (1.0 + g));
    }

    void reset() noexcept { s = 0.0f; }

    float lowpass (float x) noexcept
    {
        const float v  = (x - s) * G;
        const float lp = v + s;
        s = lp + v;
        return lp;
    }

    float highpass (float x) noexcept { return x - lowpass (x); }

private:
    static constexpr double kPi = 3.14159265358979323846;

    float G = 0.0f;
    float s = 0.0f;
};

} // namespace cp::dsp
