#include "ui/BoardView.h"

#include "ui/Theme.h"

namespace cp::ui
{

namespace
{
    const juce::String kTypePrefix { "type:" };

    constexpr int kJackWidth = 34;

    void drawCable (juce::Graphics& g, juce::Point<float> from, juce::Point<float> to, bool showDirection)
    {
        const float sag = 10.0f + std::abs (to.x - from.x) * 0.12f;
        juce::Path cable;
        cable.startNewSubPath (from);
        cable.cubicTo (from.translated ((to.x - from.x) * 0.3f, sag), to.translated ((from.x - to.x) * 0.3f, sag), to);

        g.setColour (colours::cable);
        g.strokePath (cable, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.strokePath (cable, juce::PathStrokeType (1.5f), juce::AffineTransform::translation (0.0f, -1.2f));

        if (showDirection)
        {
            // Chevron at the cable's lowest point, pointing along the signal.
            const auto mid = cable.getPointAlongPath (cable.getLength() * 0.5f);
            const float dir = to.x > from.x ? 1.0f : -1.0f;
            juce::Path chevron;
            chevron.startNewSubPath (mid.translated (-4.0f * dir, -5.0f));
            chevron.lineTo (mid.translated (3.0f * dir, 0.0f));
            chevron.lineTo (mid.translated (-4.0f * dir, 5.0f));
            g.setColour (colours::dim);
            g.strokePath (chevron, juce::PathStrokeType (1.6f));
        }
    }
}

juce::String libraryDragDescription (const juce::String& typeId)
{
    return kTypePrefix + typeId;
}

juce::String typeIdFromDragDescription (const juce::var& description)
{
    const auto s = description.toString();
    return s.startsWith (kTypePrefix) ? s.substring (kTypePrefix.length()) : juce::String();
}

// --- Canvas -----------------------------------------------------------------------

class BoardView::Canvas final : public juce::Component,
                                public juce::DragAndDropTarget
{
public:
    explicit Canvas (BoardView& o) : owner (o) {}

    void rebuild()
    {
        views.clear();
        order    = owner.processor.getBoard().order();
        mirrored = owner.processor.getBoard().flowMirrored();

        for (int s : order)
        {
            auto view = std::make_unique<PedalView> (owner.processor, s);
            view->onSelect = [this] (int slot) { if (owner.onSelect) owner.onSelect (slot); };
            addAndMakeVisible (*view);
            views.push_back (std::move (view));
        }

        layOut();
    }

    void layOut()
    {
        const auto l = layout();
        setSize (l.contentWidth(), owner.viewport.getMaximumVisibleHeight());

        const int y = pedalTop();
        for (size_t p = 0; p < views.size(); ++p)
            views[p]->setBounds (l.xOf (static_cast<int> (p)), y, kPedalWidth, kPedalHeight);

        repaint();
    }

    PedalView* viewForSlot (int slot) const
    {
        for (auto& v : views)
            if (v->getSlot() == slot)
                return v.get();
        return nullptr;
    }

    const std::vector<std::unique_ptr<PedalView>>& getViews() const noexcept { return views; }

    void paint (juce::Graphics& g) override
    {
        const auto l      = layout();
        const float jackY = static_cast<float> (pedalTop() + 70);
        const int   n     = static_cast<int> (views.size());

        // IN / OUT jacks at the chain ends.
        const auto inJack  = jackArea (mirrored ? getWidth() - kJackWidth - 8 : 8, jackY);
        const auto outJack = jackArea (mirrored ? 8 : getWidth() - kJackWidth - 8, jackY);
        drawJack (g, inJack, "IN");
        drawJack (g, outJack, "OUT");

        // Cables: IN -> pedal 0 -> ... -> pedal n-1 -> OUT.
        const auto inPoint  = mirrored ? inJack.getCentre().withX (inJack.getX()) : inJack.getCentre().withX (inJack.getRight());
        const auto outPoint = mirrored ? outJack.getCentre().withX (outJack.getRight()) : outJack.getCentre().withX (outJack.getX());

        auto inputSide  = [&] (int p) { const float x = static_cast<float> (l.xOf (p)); return juce::Point<float> (mirrored ? x + kPedalWidth - 3.0f : x + 3.0f, jackY); };
        auto outputSide = [&] (int p) { const float x = static_cast<float> (l.xOf (p)); return juce::Point<float> (mirrored ? x + 3.0f : x + kPedalWidth - 3.0f, jackY); };

        if (n == 0)
        {
            drawCable (g, inPoint, outPoint, true);
            g.setColour (colours::dim);
            g.setFont (juce::FontOptions (15.0f));
            g.drawText ("Drag pedals here from the library, or double-click one",
                        getLocalBounds().withTrimmedTop (static_cast<int> (jackY) + 40).withHeight (24),
                        juce::Justification::centred);
        }
        else
        {
            drawCable (g, inPoint, inputSide (0), false);
            for (int p = 0; p + 1 < n; ++p)
                drawCable (g, outputSide (p), inputSide (p + 1), true);
            drawCable (g, outputSide (n - 1), outPoint, false);
        }

        if (dropIndex >= 0)
        {
            const auto x = static_cast<float> (l.markerX (dropIndex));
            g.setColour (colours::accent);
            g.fillRoundedRectangle (x - 2.0f, static_cast<float> (pedalTop() - 6), 4.0f,
                                    static_cast<float> (kPedalHeight + 12), 2.0f);
        }
    }

    // --- DragAndDropTarget
    bool isInterestedInDragSource (const SourceDetails& d) override
    {
        return PedalView::slotFromDragDescription (d.description) >= 0
            || typeIdFromDragDescription (d.description).isNotEmpty();
    }

    void itemDragMove (const SourceDetails& d) override
    {
        const int index = layout().insertionIndex (d.localPosition.x);
        if (index != dropIndex)
        {
            dropIndex = index;
            repaint();
        }
        owner.viewport.autoScroll (d.localPosition.x - owner.viewport.getViewPositionX(), 0, 40, 12);
    }

    void itemDragExit (const SourceDetails&) override
    {
        dropIndex = -1;
        repaint();
    }

    void itemDropped (const SourceDetails& d) override
    {
        const int index = layout().insertionIndex (d.localPosition.x);
        dropIndex = -1;
        repaint();

        auto& proc = owner.processor;
        if (const int slot = PedalView::slotFromDragDescription (d.description); slot >= 0)
        {
            const int from = proc.getBoard().positionOf (slot);
            if (from >= 0)
                proc.movePedal (slot, BoardLayout::movePosition (from, index));
        }
        else if (const auto typeId = typeIdFromDragDescription (d.description); typeId.isNotEmpty())
        {
            const int added = proc.addPedal (typeId, index);
            if (added >= 0 && owner.onPedalAdded)
                owner.onPedalAdded (added);
        }
    }

private:
    BoardLayout layout() const
    {
        BoardLayout l;
        l.count      = static_cast<int> (order.size());
        l.pedalWidth = kPedalWidth;
        l.available  = owner.viewport.getMaximumVisibleWidth();
        l.mirrored   = mirrored;
        return l;
    }

    int pedalTop() const { return std::max (16, (getHeight() - kPedalHeight) / 2 - 6); }

    static juce::Rectangle<float> jackArea (int x, float centreY)
    {
        return { static_cast<float> (x), centreY - 14.0f, static_cast<float> (kJackWidth), 28.0f };
    }

    static void drawJack (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& label)
    {
        g.setColour (colours::panel);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (colours::edge);
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
        g.setColour (colours::dim);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText (label, r, juce::Justification::centred);
    }

    BoardView& owner;
    std::vector<int> order;
    std::vector<std::unique_ptr<PedalView>> views;
    bool mirrored  = false;
    int  dropIndex = -1;
};

// --- BoardView --------------------------------------------------------------------

BoardView::BoardView (PluginProcessor& p)
    : processor (p), canvas (std::make_unique<Canvas> (*this))
{
    viewport.setViewedComponent (canvas.get(), false);
    viewport.setScrollBarsShown (false, true);
    viewport.setScrollBarThickness (8);
    addAndMakeVisible (viewport);
}

BoardView::~BoardView()
{
    viewport.setViewedComponent (nullptr, false);
}

void BoardView::rebuild()
{
    canvas->rebuild();
}

void BoardView::setSelectedSlot (int slot)
{
    for (auto& v : canvas->getViews())
        v->setSelected (v->getSlot() == slot);
}

void BoardView::setFaulted (int slot, bool faulted)
{
    if (auto* v = canvas->viewForSlot (slot))
        v->setFaulted (faulted);
}

PedalView* BoardView::viewForSlot (int slot) const
{
    return canvas->viewForSlot (slot);
}

void BoardView::paint (juce::Graphics& g)
{
    g.setColour (colours::board);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
}

void BoardView::resized()
{
    viewport.setBounds (getLocalBounds().reduced (4));
    canvas->layOut();
}

} // namespace cp::ui
