#include "TestSupport.h"
#include "plugin/PluginEditor.h"

#include <catch2/catch_test_macros.hpp>

using namespace cp;
using namespace cp::test;

namespace
{
    struct EditorRig
    {
        Rig rig;
        std::unique_ptr<juce::AudioProcessorEditor> owned { rig.proc->createEditor() };
        PluginEditor& editor = dynamic_cast<PluginEditor&> (*owned);

        BoardModel& board() { return rig.proc->getBoard(); }
    };
}

TEST_CASE ("Editor builds pedal views from the board", "[ui][editor]")
{
    EditorRig e;
    CHECK (e.editor.getSelectedSlot() == -1);
    CHECK (e.editor.getDetailPanel().getSlot() == -1);

    e.editor.addFromLibrary ("builtin.overdrive");
    e.editor.addFromLibrary ("builtin.delay");
    e.editor.flushPendingUpdates();

    const auto order = e.board().order();
    REQUIRE (order.size() == 2);
    for (int slot : order)
        CHECK (e.editor.getBoardView().viewForSlot (slot) != nullptr);

    // The last added pedal is selected and fully shown: mix + every parameter.
    const int delay = order[1];
    CHECK (e.editor.getSelectedSlot() == delay);
    CHECK (e.editor.getDetailPanel().getSlot() == delay);
    const auto* desc = e.rig.proc->getRegistry().find ("builtin.delay");
    CHECK (e.editor.getDetailPanel().numParameterControls() == static_cast<int> (desc->params.size()) + 1);
}

TEST_CASE ("Library adds after the selected pedal", "[ui][editor]")
{
    EditorRig e;
    e.editor.addFromLibrary ("builtin.boost");
    e.editor.addFromLibrary ("builtin.delay");
    e.editor.flushPendingUpdates();

    const int boost = e.board().order()[0];
    e.editor.selectSlot (boost);
    e.editor.addFromLibrary ("builtin.overdrive");
    e.editor.flushPendingUpdates();

    const auto order = e.board().order();
    REQUIRE (order.size() == 3);
    CHECK (e.board().typeOf (order[1]) == "builtin.overdrive");
    CHECK (e.editor.getSelectedSlot() == order[1]);
}

TEST_CASE ("Removing the selected pedal clears the detail panel", "[ui][editor]")
{
    EditorRig e;
    e.editor.addFromLibrary ("builtin.overdrive");
    e.editor.flushPendingUpdates();
    const int slot = e.editor.getSelectedSlot();
    REQUIRE (slot >= 0);

    e.rig.proc->removePedal (slot);
    e.editor.flushPendingUpdates();

    CHECK (e.editor.getSelectedSlot() == -1);
    CHECK (e.editor.getDetailPanel().getSlot() == -1);
    CHECK (e.editor.getBoardView().viewForSlot (slot) == nullptr);
}

TEST_CASE ("Editor survives missing pedals, flow changes and resizing", "[ui][editor]")
{
    EditorRig e;
    const auto xml = juce::parseXML (
        "<Board schema=\"1\"><Order value=\"3,0\"/><Slots>"
        "<Slot id=\"3\" typeId=\"faust.not_installed\" typeVersion=\"1\"/>"
        "<Slot id=\"0\" typeId=\"builtin.boost\" typeVersion=\"1\"/>"
        "</Slots></Board>");
    REQUIRE (e.board().fromXml (*xml));
    e.editor.flushPendingUpdates();

    CHECK (e.editor.getBoardView().viewForSlot (3) != nullptr);
    e.editor.selectSlot (3);
    CHECK (e.editor.getDetailPanel().getSlot() == 3);
    CHECK (e.editor.getDetailPanel().numParameterControls() == 0);

    e.board().setFlowMirrored (true);
    e.editor.flushPendingUpdates();
    auto* first  = e.editor.getBoardView().viewForSlot (3);
    auto* second = e.editor.getBoardView().viewForSlot (0);
    REQUIRE (first != nullptr);
    REQUIRE (second != nullptr);
    CHECK (first->getX() > second->getX()); // chain starts on the right

    for (int w : { 800, 1280, 1920 })
    {
        e.editor.setSize (w, w * 9 / 16);
        CHECK (e.editor.getWidth() == w);
    }

    e.editor.setLibraryShown (false);
    e.editor.setLibraryShown (true);
}

TEST_CASE ("Library search filters by name and category", "[ui][editor]")
{
    EditorRig e;
    auto& lib = e.editor.getLibraryPanel();
    CHECK (lib.visibleTypeIds().size() == 3);

    lib.setSearchText ("drive");
    CHECK (lib.visibleTypeIds() == juce::StringArray { "builtin.overdrive" });

    lib.setSearchText ("time");
    CHECK (lib.visibleTypeIds() == juce::StringArray { "builtin.delay" });

    lib.setSearchText ("zzz");
    CHECK (lib.visibleTypeIds().isEmpty());
}

TEST_CASE ("Drag descriptions round-trip", "[ui]")
{
    CHECK (ui::PedalView::slotFromDragDescription (ui::PedalView::dragDescription (7)) == 7);
    CHECK (ui::PedalView::slotFromDragDescription (ui::libraryDragDescription ("builtin.delay")) == -1);
    CHECK (ui::typeIdFromDragDescription (ui::libraryDragDescription ("builtin.delay")) == "builtin.delay");
    CHECK (ui::typeIdFromDragDescription (ui::PedalView::dragDescription (2)).isEmpty());
}

// Hidden: renders the editor to PNG files for a visual check.
//   CP_SNAPSHOT_DIR=/some/dir cp_tests "[.snapshot]"
TEST_CASE ("Editor snapshot", "[.snapshot]")
{
    const auto dir = juce::File (juce::SystemStats::getEnvironmentVariable ("CP_SNAPSHOT_DIR", {}));
    REQUIRE (dir.isDirectory());

    auto save = [&dir] (juce::Component& c, const juce::String& name)
    {
        const auto image = c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f);
        juce::FileOutputStream out (dir.getChildFile (name));
        out.setPosition (0);
        out.truncate();
        REQUIRE (juce::PNGImageFormat().writeImageToStream (image, out));
    };

    EditorRig e;
    e.editor.setSize (1280, 720);
    save (e.editor, "empty.png");

    e.editor.addFromLibrary ("builtin.boost");
    e.editor.addFromLibrary ("builtin.overdrive");
    e.editor.addFromLibrary ("builtin.delay");
    e.editor.flushPendingUpdates();
    e.rig.setBypass (e.board().order()[0], true);
    e.editor.selectSlot (e.board().order()[1]);
    e.rig.run (sine (48000.0, 220.0, 4800));
    e.editor.getBoardView().setFaulted (e.board().order()[2], false);
    save (e.editor, "board.png");

    e.board().setFlowMirrored (true);
    e.editor.flushPendingUpdates();
    e.editor.setSize (960, 540);
    save (e.editor, "mirrored-small.png");
}
