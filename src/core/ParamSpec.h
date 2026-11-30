#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace cp
{

enum class ParamKind { Continuous, Toggle, Choice };

// Plain-data mapping from a normalised host value (0..1) to the plain value a pedal
// uses. Real-time safe: no allocation, no strings.
struct ParamMapping
{
    ParamKind kind    = ParamKind::Continuous;
    float     min     = 0.0f;
    float     max     = 1.0f;
    float     invSkew = 1.0f; // plain = min + (max - min) * norm^invSkew
    bool      skewed  = false;

    float toPlain (float norm) const noexcept
    {
        norm = std::clamp (norm, 0.0f, 1.0f);

        switch (kind)
        {
            case ParamKind::Toggle: return norm >= 0.5f ? 1.0f : 0.0f;
            case ParamKind::Choice: return std::round (norm * max);
            case ParamKind::Continuous: break;
        }

        const float shaped = skewed ? std::pow (norm, invSkew) : norm;
        return min + (max - min) * shaped;
    }
};

// Static description of one pedal parameter.
struct ParamSpec
{
    juce::String      id;     // stable, e.g. "drive"
    juce::String      name;   // "Drive"
    ParamKind         kind       = ParamKind::Continuous;
    float             min        = 0.0f;
    float             max        = 1.0f;
    float             def        = 0.5f;
    float             skewCentre = std::numeric_limits<float>::quiet_NaN(); // NaN: linear
    juce::String      unit;               // "dB", "ms", "%"
    juce::StringArray choices;            // Choice only
    bool              onFace = true;      // shown as a knob on the pedal face

    static ParamSpec continuous (juce::String id, juce::String name, float min, float max, float def,
                                 juce::String unit = {},
                                 float skewCentre = std::numeric_limits<float>::quiet_NaN());
    static ParamSpec toggle (juce::String id, juce::String name, bool def);
    static ParamSpec choice (juce::String id, juce::String name, juce::StringArray choices, int def);

    ParamSpec& hidden() noexcept { onFace = false; return *this; }

    ParamMapping mapping() const noexcept;

    float toPlain (float norm) const noexcept       { return mapping().toPlain (norm); }
    float toNormalised (float plain) const noexcept;
    float defaultNormalised() const noexcept        { return toNormalised (def); }

    juce::String format (float plain) const;              // "400 ms", "On", "Warm"
    float        parse (const juce::String& text) const;  // returns a plain value
};

} // namespace cp
