#include "ui/PedalView.h"

#include "ui/Theme.h"

namespace cp::ui
{

namespace
{
    const juce::String kDragPrefix { "slot:" };
}

// --- Footswitch -------------------------------------------------------------------

class PedalView::Footswitch final : public juce::Component
{
public:
    std::function<void()> onPress;

    void paint (juce::Graphics& g) override
    {
        const auto b  = getLocalBounds().toFloat().reduced (2.0f);
        const float d = std::min (b.getWidth(), b.getHeight());
        const auto r  = b.withSizeKeepingCentre (d, d);

        // Hex nut, then the chrome cap.
        g.setColour (juce::Colour (0xff3a3d42));
        g.fillEllipse (r);
        const auto cap = r.reduced (d * 0.16f).translated (0.0f, down ? 1.0f : 0.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe6e8ea), cap.getX(), cap.getY(),
                                                 juce::Colour (0xff7d8186), cap.getRight(), cap.getBottom(), false));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (cap, 1.0f);
    }

    void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); }

    void mouseUp (const juce::MouseEvent& e) override
    {
        down = false;
        repaint();
        if (contains (e.getPosition()) && onPress)
            onPress();
    }

private:
    bool down = false;
};

// --- PedalView --------------------------------------------------------------------

PedalView::PedalView (PluginProcessor& p, int s)
    : processor (p), slot (s)
{
    typeId    = p.getBoard().typeOf (slot);
    desc      = p.getRegistry().find (typeId);
    enclosure = desc != nullptr ? juce::Colour (desc->colour) : juce::Colour (0xff55585e);
    ink       = inkFor (enclosure);

    setTitle (desc != nullptr ? desc->name : "Missing pedal");
    setDescription ("Slot " + juce::String (slot + 1));

    footswitch = std::make_unique<Footswitch>();
    footswitch->onPress = [this] { toggleBypass(); };
    footswitch->setTitle ("Footswitch");
    addAndMakeVisible (*footswitch);

    auto& pool = p.getPool();
    bypassAttachment = std::make_unique<juce::ParameterAttachment> (
        pool.bypassParameter (slot), [this] (float v) { bypassed = v >= 0.5f; repaint(); });
    bypassAttachment->sendInitialUpdate();

    if (desc == nullptr)
        return;

    for (int i = 0; i < static_cast<int> (desc->params.size()); ++i)
    {
        const auto& spec  = desc->params[idx (i)];
        auto&       param = pool.parameter (slot, i);
        if (! spec.onFace)
            continue;

        if (spec.kind == ParamKind::Continuous && knobs.size() < kMaxFaceKnobs)
        {
            auto knob = std::make_unique<ParamKnob> (param, spec.defaultNormalised(), ParamKnob::Style::Face);
            knob->setColour (juce::Slider::rotarySliderFillColourId, ink.withAlpha (0.85f));
            knob->setColour (juce::Slider::rotarySliderOutlineColourId, ink.withAlpha (0.2f));
            knob->setTitle (spec.name);
            addAndMakeVisible (*knob);
            knobs.push_back ({ std::move (knob), spec.name, {} });
        }
        else if (spec.kind != ParamKind::Continuous && switches.size() < kMaxFaceSwitches)
        {
            std::unique_ptr<juce::Button> sw;
            if (spec.kind == ParamKind::Choice)
                sw = std::make_unique<ChoiceButton> (param, spec);
            else
                sw = std::make_unique<ToggleSwitch> (param, spec.name);

            sw->setColour (juce::TextButton::buttonColourId, enclosure.darker (0.35f));
            sw->setColour (juce::TextButton::buttonOnColourId, enclosure.darker (0.6f));
            sw->setColour (juce::TextButton::textColourOffId, ink);
            sw->setColour (juce::TextButton::textColourOnId, ink);
            addAndMakeVisible (*sw);
            switches.push_back (std::move (sw));
        }
    }
}

PedalView::~PedalView() = default;

juce::String PedalView::dragDescription (int slot)
{
    return kDragPrefix + juce::String (slot);
}

int PedalView::slotFromDragDescription (const juce::var& description)
{
    const auto s = description.toString();
    return s.startsWith (kDragPrefix) ? s.substring (kDragPrefix.length()).getIntValue() : -1;
}

void PedalView::setSelected (bool shouldBeSelected)
{
    if (selected != shouldBeSelected)
    {
        selected = shouldBeSelected;
        repaint();
    }
}

void PedalView::setFaulted (bool shouldBeFaulted)
{
    if (faulted != shouldBeFaulted)
    {
        faulted = shouldBeFaulted;
        repaint();
    }
}

void PedalView::toggleBypass()
{
    bypassAttachment->setValueAsCompleteGesture (bypassed ? 0.0f : 1.0f);
}

void PedalView::paint (juce::Graphics& g)
{
    const auto body = getLocalBounds().toFloat().reduced (3.0f);

    // Shadow and enclosure.
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (body.translated (0.0f, 4.0f), 10.0f);
    g.setGradientFill (juce::ColourGradient (enclosure.brighter (0.18f), body.getX(), body.getY(),
                                             enclosure.darker (0.25f), body.getX(), body.getBottom(), false));
    g.fillRoundedRectangle (body, 10.0f);
    g.setColour (enclosure.darker (0.5f));
    g.drawRoundedRectangle (body, 10.0f, 1.2f);

    // Corner screws.
    g.setColour (enclosure.darker (0.45f));
    for (auto corner : { body.getTopLeft(), body.getTopRight(), body.getBottomLeft(), body.getBottomRight() })
    {
        const auto c = corner + juce::Point<float> (corner.x < body.getCentreX() ? 9.0f : -9.0f,
                                                    corner.y < body.getCentreY() ? 9.0f : -9.0f);
        g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (c));
    }

    // Knob labels.
    g.setColour (ink.withAlpha (0.85f));
    g.setFont (juce::FontOptions (10.5f));
    for (const auto& k : knobs)
        g.drawFittedText (k.name.toUpperCase(), k.labelArea, juce::Justification::centredTop, 1);

    // Name plate.
    g.setColour (ink);
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawFittedText (desc != nullptr ? desc->name.toUpperCase() : "MISSING",
                      nameArea.toNearestInt(), juce::Justification::centred, 1);
    if (desc == nullptr)
    {
        g.setFont (juce::FontOptions (10.0f));
        g.drawFittedText (typeId, nameArea.toNearestInt().translated (0, 20), juce::Justification::centred, 2);
    }

    // LED: red when the pedal is on, amber after a fault.
    const auto ledColour = faulted ? colours::fault : (bypassed ? colours::ledOn.withBrightness (0.25f) : colours::ledOn);
    if (! bypassed || faulted)
    {
        g.setColour (ledColour.withAlpha (0.35f));
        g.fillEllipse (ledArea.expanded (4.0f));
    }
    g.setColour (ledColour);
    g.fillEllipse (ledArea);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (ledArea, 1.0f);

    if (selected || faulted)
    {
        g.setColour (faulted ? colours::fault : colours::accent);
        g.drawRoundedRectangle (body.expanded (1.5f), 11.0f, 2.5f);
    }
}

void PedalView::resized()
{
    auto area = getLocalBounds().reduced (14, 16);

    footswitch->setBounds (area.removeFromBottom (46).withSizeKeepingCentre (46, 46));
    area.removeFromBottom (6);
    ledArea = area.removeFromBottom (10).toFloat().withSizeKeepingCentre (10.0f, 10.0f);
    area.removeFromBottom (4);
    nameArea = area.removeFromBottom (28).toFloat();

    if (! switches.empty())
    {
        auto row = area.removeFromBottom (20);
        const int w = row.getWidth() / static_cast<int> (switches.size());
        for (auto& sw : switches)
            sw->setBounds (row.removeFromLeft (w).reduced (3, 0));
        area.removeFromBottom (4);
    }

    // Knobs: one big, a row of two or three, or a 2x2 grid.
    const int n     = static_cast<int> (knobs.size());
    const int cols  = n == 4 ? 2 : std::max (1, n);
    const int rows  = n == 4 ? 2 : 1;
    const int cellW = area.getWidth() / cols;
    const int cellH = std::min (area.getHeight() / rows, n == 1 ? 96 : 66);
    const int knobD = std::min (cellW - 4, cellH - 14);

    auto grid = area.withSizeKeepingCentre (area.getWidth(), cellH * rows);
    for (int i = 0; i < n; ++i)
    {
        const auto cell = juce::Rectangle<int> (grid.getX() + (i % cols) * cellW, grid.getY() + (i / cols) * cellH,
                                                cellW, cellH);
        auto& k = knobs[idx (i)];
        k.knob->setBounds (cell.withHeight (cellH - 14).withSizeKeepingCentre (knobD, knobD));
        k.labelArea = cell.withTrimmedTop (cellH - 14);
    }
}

void PedalView::mouseDown (const juce::MouseEvent& e)
{
    dragging = false;

    if (onSelect)
        onSelect (slot);

    if (e.mods.isPopupMenu())
        showMenu();
}

void PedalView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.mods.isPopupMenu() || e.getDistanceFromDragStart() < 6)
        return;

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
    {
        dragging = true;
        container->startDragging (dragDescription (slot), this);
    }
}

void PedalView::showMenu()
{
    juce::PopupMenu replace;
    for (const auto& d : processor.getRegistry().list())
        replace.addItem (d.category + " / " + d.name, d.typeId != typeId, false,
                         [&proc = processor, s = slot, id = d.typeId] { proc.replacePedal (s, id); });

    juce::PopupMenu menu;
    menu.addSectionHeader (desc != nullptr ? desc->name : "Missing: " + typeId);
    menu.addItem (bypassed ? "Turn on" : "Bypass", [safe = SafePointer<PedalView> (this)]
                  { if (safe != nullptr) safe->toggleBypass(); });
    menu.addSubMenu ("Replace with", replace);
    menu.addSeparator();
    menu.addItem ("Remove", [&proc = processor, s = slot] { proc.removePedal (s); });

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
}

} // namespace cp::ui
