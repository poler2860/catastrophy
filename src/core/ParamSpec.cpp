#include "core/ParamSpec.h"

namespace cp
{

ParamSpec ParamSpec::continuous (juce::String id, juce::String name, float min, float max, float def,
                                 juce::String unit, float skewCentre)
{
    jassert (min < max && def >= min && def <= max);

    ParamSpec s;
    s.id         = std::move (id);
    s.name       = std::move (name);
    s.kind       = ParamKind::Continuous;
    s.min        = min;
    s.max        = max;
    s.def        = def;
    s.unit       = std::move (unit);
    s.skewCentre = skewCentre;
    return s;
}

ParamSpec ParamSpec::toggle (juce::String id, juce::String name, bool def)
{
    ParamSpec s;
    s.id   = std::move (id);
    s.name = std::move (name);
    s.kind = ParamKind::Toggle;
    s.min  = 0.0f;
    s.max  = 1.0f;
    s.def  = def ? 1.0f : 0.0f;
    return s;
}

ParamSpec ParamSpec::choice (juce::String id, juce::String name, juce::StringArray choices, int def)
{
    jassert (choices.size() >= 2 && def >= 0 && def < choices.size());

    ParamSpec s;
    s.id      = std::move (id);
    s.name    = std::move (name);
    s.kind    = ParamKind::Choice;
    s.min     = 0.0f;
    s.max     = static_cast<float> (choices.size() - 1);
    s.def     = static_cast<float> (def);
    s.choices = std::move (choices);
    return s;
}

ParamMapping ParamSpec::mapping() const noexcept
{
    ParamMapping m { kind, min, max, 1.0f, false };

    if (kind == ParamKind::Continuous && skewCentre > min && skewCentre < max)
    {
        const auto proportion = (skewCentre - min) / (max - min);
        const auto skew       = std::log (0.5f) / std::log (proportion);
        m.invSkew = 1.0f / skew;
        m.skewed  = true;
    }

    return m;
}

float ParamSpec::toNormalised (float plain) const noexcept
{
    switch (kind)
    {
        case ParamKind::Toggle: return plain >= 0.5f ? 1.0f : 0.0f;
        case ParamKind::Choice: return max > 0.0f ? std::clamp (std::round (plain), 0.0f, max) / max : 0.0f;
        case ParamKind::Continuous: break;
    }

    const auto proportion = std::clamp ((plain - min) / (max - min), 0.0f, 1.0f);
    const auto m          = mapping();
    return m.skewed ? std::pow (proportion, 1.0f / m.invSkew) : proportion;
}

juce::String ParamSpec::format (float plain) const
{
    switch (kind)
    {
        case ParamKind::Toggle: return plain >= 0.5f ? "On" : "Off";
        case ParamKind::Choice: return choices[static_cast<int> (std::round (plain))];
        case ParamKind::Continuous: break;
    }

    const auto span     = max - min;
    const int  decimals = span >= 100.0f ? 0 : (span >= 10.0f ? 1 : 2);
    auto text = juce::String (plain, decimals);

    return unit.isEmpty() ? text : text + " " + unit;
}

float ParamSpec::parse (const juce::String& text) const
{
    const auto t = text.trim();

    switch (kind)
    {
        case ParamKind::Toggle:
            return (t.equalsIgnoreCase ("on") || t.equalsIgnoreCase ("true") || t.getFloatValue() >= 0.5f) ? 1.0f : 0.0f;

        case ParamKind::Choice:
        {
            const int index = choices.indexOf (t, true);
            return static_cast<float> (index >= 0 ? index : std::clamp (t.getIntValue(), 0, choices.size() - 1));
        }

        case ParamKind::Continuous:
            break;
    }

    return std::clamp (t.getFloatValue(), min, max);
}

} // namespace cp
