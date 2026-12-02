#include "engine/PeakMeter.h"
#include "state/BoardModel.h"
#include "ui/BoardLayout.h"

#include <catch2/catch_test_macros.hpp>

using namespace cp;
using cp::ui::BoardLayout;

namespace
{
    BoardLayout makeLayout (int count, bool mirrored, int available = 400)
    {
        BoardLayout l;
        l.count      = count;
        l.pedalWidth = 100;
        l.gap        = 20;
        l.margin     = 50;
        l.available  = available;
        l.mirrored   = mirrored;
        return l;
    }
}

TEST_CASE ("Board layout places the chain left to right", "[ui]")
{
    const auto l = makeLayout (3, false);
    CHECK (l.rowWidth() == 340);
    CHECK (l.contentWidth() == 440); // wider than the 400 available: scrolls
    CHECK (l.xOf (0) == 50);
    CHECK (l.xOf (1) == 170);
    CHECK (l.xOf (2) == 290);

    CHECK (l.insertionIndex (0) == 0);
    CHECK (l.insertionIndex (99) == 0);    // left of pedal 0's centre
    CHECK (l.insertionIndex (101) == 1);
    CHECK (l.insertionIndex (230) == 2);   // past pedal 1's centre (220)
    CHECK (l.insertionIndex (10000) == 3);

    CHECK (l.markerX (0) == 40);
    CHECK (l.markerX (1) == 160);
    CHECK (l.markerX (3) == 400);
}

TEST_CASE ("Mirrored flow puts the first pedal on the right", "[ui]")
{
    const auto l = makeLayout (2, true, 600);
    CHECK (l.contentWidth() == 600);
    // Row is 220 wide and aligned to the input side (right): starts at 600-50-220.
    CHECK (l.xOf (1) == 330);
    CHECK (l.xOf (0) == 450);

    CHECK (l.insertionIndex (590) == 0);   // right of pedal 0's centre (500)
    CHECK (l.insertionIndex (450) == 1);
    CHECK (l.insertionIndex (0) == 2);

    CHECK (l.markerX (0) == 560);
    CHECK (l.markerX (2) == 320);
}

TEST_CASE ("Empty layout and drop positions", "[ui]")
{
    const auto l = makeLayout (0, false);
    CHECK (l.contentWidth() == 400);
    CHECK (l.insertionIndex (123) == 0);
    CHECK (l.markerX (0) == 200);

    // Moving the pedal at 1: dropping before 0 -> 0, before 3 (after the last of 3) -> 2.
    CHECK (BoardLayout::movePosition (1, 0) == 0);
    CHECK (BoardLayout::movePosition (1, 1) == 1);
    CHECK (BoardLayout::movePosition (1, 2) == 1);
    CHECK (BoardLayout::movePosition (1, 3) == 2);
}

TEST_CASE ("Flow direction is part of the board and defaults to left to right", "[ui][board]")
{
    BoardModel board;
    CHECK_FALSE (board.flowMirrored());

    board.setFlowMirrored (true);
    BoardModel copy;
    REQUIRE (copy.fromXml (*board.toXml()));
    CHECK (copy.flowMirrored());

    const auto old = juce::parseXML ("<Board schema=\"1\"><Slots/></Board>");
    REQUIRE (copy.fromXml (*old));
    CHECK_FALSE (copy.flowMirrored());
}

TEST_CASE ("Peak meter holds the maximum until taken", "[ui]")
{
    PeakMeter meter;
    juce::AudioBuffer<float> b (2, 64);
    b.clear();
    b.setSample (0, 10, 0.5f);
    b.setSample (1, 20, -0.25f);
    meter.push (b);

    b.setSample (0, 10, 0.1f);
    meter.push (b);

    CHECK (meter.take (0) == 0.5f);
    CHECK (meter.take (1) == 0.25f);
    CHECK (meter.take (0) == 0.0f);
}
