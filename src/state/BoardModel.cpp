#include "state/BoardModel.h"

namespace cp
{

namespace ids
{
    static const juce::Identifier board        { "Board" };
    static const juce::Identifier order        { "Order" };
    static const juce::Identifier slots        { "Slots" };
    static const juce::Identifier slot         { "Slot" };
    static const juce::Identifier schema       { "schema" };
    static const juce::Identifier oversampling { "oversampling" };
    static const juce::Identifier flow         { "flow" };
    static const juce::Identifier value        { "value" };
    static const juce::Identifier id           { "id" };
    static const juce::Identifier typeId       { "typeId" };
    static const juce::Identifier typeVersion  { "typeVersion" };
}

namespace
{
    juce::String toString (OversamplingQuality q)
    {
        switch (q)
        {
            case OversamplingQuality::Eco:  return "eco";
            case OversamplingQuality::High: return "high";
            case OversamplingQuality::Normal: break;
        }
        return "normal";
    }

    OversamplingQuality qualityFromString (const juce::String& s)
    {
        if (s == "eco")  return OversamplingQuality::Eco;
        if (s == "high") return OversamplingQuality::High;
        return OversamplingQuality::Normal;
    }
}

BoardModel::BoardModel()
    : tree (ids::board)
{
    normalise();
}

// --- Queries ----------------------------------------------------------------------

juce::ValueTree BoardModel::slotNode (int slot) const
{
    return tree.getChildWithName (ids::slots).getChildWithProperty (ids::id, slot);
}

juce::String BoardModel::typeOf (int slot) const
{
    return slotNode (slot).getProperty (ids::typeId).toString();
}

int BoardModel::typeVersionOf (int slot) const
{
    return static_cast<int> (slotNode (slot).getProperty (ids::typeVersion, 1));
}

std::vector<int> BoardModel::order() const
{
    std::vector<int> result;
    const auto tokens = juce::StringArray::fromTokens (
        tree.getChildWithName (ids::order).getProperty (ids::value).toString(), ",", {});

    for (const auto& t : tokens)
    {
        const int s = t.trim().getIntValue();
        if (s >= 0 && s < kMaxSlots && slotNode (s).isValid()
            && std::find (result.begin(), result.end(), s) == result.end())
            result.push_back (s);
    }

    return result;
}

int BoardModel::positionOf (int slot) const
{
    const auto o  = order();
    const auto it = std::find (o.begin(), o.end(), slot);
    return it != o.end() ? static_cast<int> (it - o.begin()) : -1;
}

int BoardModel::freeSlot() const
{
    for (int s = 0; s < kMaxSlots; ++s)
        if (! slotNode (s).isValid())
            return s;
    return -1;
}

OversamplingQuality BoardModel::oversampling() const
{
    return qualityFromString (tree.getProperty (ids::oversampling).toString());
}

bool BoardModel::flowMirrored() const
{
    return tree.getProperty (ids::flow).toString() == "rtl";
}

// --- Edits ------------------------------------------------------------------------

int BoardModel::addPedal (const juce::String& typeId, int typeVersion, int position)
{
    const int s = freeSlot();
    if (s < 0)
        return -1;

    juce::ValueTree node (ids::slot);
    node.setProperty (ids::id, s, nullptr);
    node.setProperty (ids::typeId, typeId, nullptr);
    node.setProperty (ids::typeVersion, typeVersion, nullptr);
    tree.getChildWithName (ids::slots).appendChild (node, nullptr);

    auto o = order();
    position = (position < 0 || position > static_cast<int> (o.size())) ? static_cast<int> (o.size()) : position;
    o.insert (o.begin() + position, s);
    setOrder (o);

    notify();
    return s;
}

void BoardModel::replacePedal (int slot, const juce::String& typeId, int typeVersion)
{
    auto node = slotNode (slot);
    if (! node.isValid())
        return;

    node.removeAllChildren (nullptr); // extra state belongs to the old pedal
    node.setProperty (ids::typeId, typeId, nullptr);
    node.setProperty (ids::typeVersion, typeVersion, nullptr);
    notify();
}

void BoardModel::removePedal (int slot)
{
    auto node = slotNode (slot);
    if (! node.isValid())
        return;

    auto o = order();
    std::erase (o, slot);
    tree.getChildWithName (ids::slots).removeChild (node, nullptr);
    setOrder (o);
    notify();
}

void BoardModel::movePedal (int slot, int newPosition)
{
    auto o = order();
    const auto it = std::find (o.begin(), o.end(), slot);
    if (it == o.end())
        return;

    o.erase (it);
    newPosition = std::clamp (newPosition, 0, static_cast<int> (o.size()));
    o.insert (o.begin() + newPosition, slot);
    setOrder (o);
    notify();
}

void BoardModel::setOversampling (OversamplingQuality q)
{
    tree.setProperty (ids::oversampling, toString (q), nullptr);
    notify();
}

void BoardModel::setFlowMirrored (bool mirrored)
{
    if (mirrored == flowMirrored())
        return;

    tree.setProperty (ids::flow, mirrored ? "rtl" : "ltr", nullptr);
    notify();
}

void BoardModel::clear()
{
    tree.getChildWithName (ids::slots).removeAllChildren (nullptr);
    setOrder ({});
    notify();
}

void BoardModel::setOrder (const std::vector<int>& o)
{
    juce::StringArray tokens;
    for (int s : o)
        tokens.add (juce::String (s));

    tree.getOrCreateChildWithName (ids::order, nullptr).setProperty (ids::value, tokens.joinIntoString (","), nullptr);
}

// --- Persistence ------------------------------------------------------------------

std::unique_ptr<juce::XmlElement> BoardModel::toXml() const
{
    return tree.createXml();
}

bool BoardModel::fromXml (const juce::XmlElement& xml)
{
    if (! xml.hasTagName (ids::board.toString()))
        return false;

    // Schema migrations (BoardMigrations::upgrade) hook in here once schema 2 exists.
    tree = juce::ValueTree::fromXml (xml);
    normalise();
    notify();
    return true;
}

void BoardModel::normalise()
{
    tree.setProperty (ids::schema, kSchema, nullptr);
    if (! tree.hasProperty (ids::oversampling))
        tree.setProperty (ids::oversampling, toString (OversamplingQuality::Normal), nullptr);
    if (! tree.hasProperty (ids::flow))
        tree.setProperty (ids::flow, "ltr", nullptr);

    tree.getOrCreateChildWithName (ids::order, nullptr);
    auto slots = tree.getOrCreateChildWithName (ids::slots, nullptr);

    // Drop invalid slot ids and duplicates (the first occurrence wins).
    std::array<bool, kMaxSlots> seen {};
    for (int i = 0; i < slots.getNumChildren();)
    {
        const auto node = slots.getChild (i);
        const int  s    = static_cast<int> (node.getProperty (ids::id, -1));
        if (! node.hasType (ids::slot) || s < 0 || s >= kMaxSlots || seen[idx (s)])
        {
            slots.removeChild (i, nullptr);
            continue;
        }
        seen[idx (s)] = true;
        ++i;
    }

    // Every slot must appear in the order exactly once.
    auto o = order();
    for (int s = 0; s < kMaxSlots; ++s)
        if (seen[idx (s)] && std::find (o.begin(), o.end(), s) == o.end())
            o.push_back (s);
    setOrder (o);
}

void BoardModel::notify()
{
    listeners.call ([] (Listener& l) { l.boardChanged(); });
}

} // namespace cp
