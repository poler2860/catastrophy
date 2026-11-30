#include "core/ParamSpec.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using namespace cp;
using Catch::Matchers::WithinAbs;

TEST_CASE ("Continuous linear param maps both ways", "[param]")
{
    const auto spec = ParamSpec::continuous ("level", "Level", -24.0f, 12.0f, 0.0f, "dB");

    CHECK_THAT (spec.toPlain (0.0f), WithinAbs (-24.0, 1e-6));
    CHECK_THAT (spec.toPlain (1.0f), WithinAbs (12.0, 1e-6));
    CHECK_THAT (spec.defaultNormalised(), WithinAbs (24.0 / 36.0, 1e-6));

    for (float n : { 0.0f, 0.1f, 0.37f, 0.5f, 0.99f, 1.0f })
        CHECK_THAT (spec.toNormalised (spec.toPlain (n)), WithinAbs (n, 1e-5));

    CHECK_THAT (spec.toPlain (-1.0f), WithinAbs (-24.0, 1e-6)); // clamped
    CHECK_THAT (spec.toPlain (2.0f), WithinAbs (12.0, 1e-6));
}

TEST_CASE ("Skewed param puts the centre at 0.5", "[param]")
{
    const auto spec = ParamSpec::continuous ("time", "Time", 20.0f, 2000.0f, 400.0f, "ms", 400.0f);

    CHECK_THAT (spec.toPlain (0.5f), WithinAbs (400.0, 0.05));
    CHECK_THAT (spec.toNormalised (400.0f), WithinAbs (0.5, 1e-5));

    for (float n : { 0.0f, 0.2f, 0.5f, 0.8f, 1.0f })
        CHECK_THAT (spec.toNormalised (spec.toPlain (n)), WithinAbs (n, 1e-5));

    // A ParamMapping (what the audio thread uses) agrees with the spec.
    const auto m = spec.mapping();
    CHECK (m.skewed);
    CHECK_THAT (m.toPlain (0.25f), WithinAbs (spec.toPlain (0.25f), 1e-6));
}

TEST_CASE ("Toggle and choice params", "[param]")
{
    const auto toggle = ParamSpec::toggle ("bright", "Bright", false);
    CHECK (toggle.toPlain (0.49f) == 0.0f);
    CHECK (toggle.toPlain (0.5f) == 1.0f);
    CHECK (toggle.format (1.0f) == "On");
    CHECK (toggle.parse ("off") == 0.0f);
    CHECK (toggle.parse ("On") == 1.0f);

    const auto choice = ParamSpec::choice ("mode", "Mode", { "Digital", "Ping-Pong", "Tape" }, 1);
    CHECK_THAT (choice.defaultNormalised(), WithinAbs (0.5, 1e-6));
    CHECK (choice.toPlain (0.0f) == 0.0f);
    CHECK (choice.toPlain (0.3f) == 1.0f);
    CHECK (choice.toPlain (1.0f) == 2.0f);
    CHECK (choice.format (2.0f) == "Tape");
    CHECK (choice.parse ("Ping-Pong") == 1.0f);
    CHECK (choice.parse ("2") == 2.0f);
}

TEST_CASE ("Formatting picks decimals from the range", "[param]")
{
    CHECK (ParamSpec::continuous ("t", "T", 20.0f, 2000.0f, 400.0f, "ms").format (400.0f) == "400 ms");
    CHECK (ParamSpec::continuous ("l", "L", -24.0f, 12.0f, 0.0f, "dB").format (-3.26f) == "-3.3 dB");
    CHECK (ParamSpec::continuous ("x", "X", 0.0f, 1.0f, 0.5f).format (0.5f) == "0.50");
    CHECK_THAT (ParamSpec::continuous ("t", "T", 20.0f, 2000.0f, 400.0f, "ms").parse ("250 ms"), WithinAbs (250.0, 1e-6));
}
