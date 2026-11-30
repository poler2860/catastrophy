#include "state/BoardModel.h"

#include <catch2/catch_test_macros.hpp>

using namespace cp;

namespace
{
    struct Counter final : BoardModel::Listener
    {
        int calls = 0;
        void boardChanged() override { ++calls; }
    };
}

TEST_CASE ("Board assigns stable slots and keeps an order", "[board]")
{
    BoardModel board;
    Counter counter;
    board.addListener (&counter);

    CHECK (board.addPedal ("a", 1) == 0);
    CHECK (board.addPedal ("b", 1) == 1);
    CHECK (board.addPedal ("c", 1, 0) == 2); // inserted at the front
    CHECK (board.order() == std::vector<int> { 2, 0, 1 });
    CHECK (counter.calls == 3);

    board.movePedal (2, 99); // clamped to the end
    CHECK (board.order() == std::vector<int> { 0, 1, 2 });
    CHECK (board.positionOf (1) == 1);

    board.removePedal (0);
    CHECK (board.order() == std::vector<int> { 1, 2 });
    CHECK (board.typeOf (0).isEmpty());
    CHECK (board.addPedal ("d", 1) == 0); // freed slot is reused
    CHECK (board.order() == std::vector<int> { 1, 2, 0 });

    board.replacePedal (1, "e", 3);
    CHECK (board.typeOf (1) == "e");
    CHECK (board.typeVersionOf (1) == 3);

    board.removeListener (&counter);
}

TEST_CASE ("Board refuses a 17th pedal", "[board]")
{
    BoardModel board;
    for (int i = 0; i < kMaxSlots; ++i)
        REQUIRE (board.addPedal ("x", 1) == i);

    CHECK (board.addPedal ("x", 1) == -1);
    CHECK (board.freeSlot() == -1);
}

TEST_CASE ("Board XML round-trips and repairs bad input", "[board]")
{
    BoardModel a;
    a.addPedal ("builtin.delay", 1);
    a.addPedal ("faust.unknown", 7);
    a.movePedal (1, 0);
    a.setOversampling (OversamplingQuality::High);

    BoardModel b;
    REQUIRE (b.fromXml (*a.toXml()));
    CHECK (b.order() == std::vector<int> { 1, 0 });
    CHECK (b.typeOf (1) == "faust.unknown"); // unknown types are kept
    CHECK (b.typeVersionOf (1) == 7);
    CHECK (b.oversampling() == OversamplingQuality::High);

    // Duplicate ids, out-of-range ids and slots missing from the order are repaired.
    const auto xml = juce::parseXML (R"(<Board schema="1"><Order value="5,5,1,99"/><Slots>
        <Slot id="1" typeId="a"/><Slot id="1" typeId="dup"/><Slot id="40" typeId="bad"/>
        <Slot id="3" typeId="c"/></Slots></Board>)");
    REQUIRE (b.fromXml (*xml));
    CHECK (b.order() == std::vector<int> { 1, 3 });
    CHECK (b.typeOf (1) == "a");

    CHECK_FALSE (b.fromXml (juce::XmlElement ("NotABoard")));
}
