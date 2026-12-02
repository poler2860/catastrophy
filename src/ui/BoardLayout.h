#pragma once

#include <algorithm>

namespace cp::ui
{

// Horizontal placement of pedals on the board. Position 0 is first in the signal
// chain; it sits on the left, or on the right when the flow is mirrored.
// Plain arithmetic so it can be unit-tested without a GUI.
struct BoardLayout
{
    int  count      = 0;
    int  pedalWidth = 150;
    int  gap        = 48;
    int  margin     = 72;  // room for the IN / OUT jacks
    int  available  = 0;   // visible width; the row is aligned to the input side
    bool mirrored   = false;

    int rowWidth() const noexcept
    {
        return count > 0 ? count * pedalWidth + (count - 1) * gap : 0;
    }

    int contentWidth() const noexcept
    {
        return std::max (available, rowWidth() + 2 * margin);
    }

    // Left edge of the pedal at chain position `position`.
    int xOf (int position) const noexcept
    {
        const int visual = mirrored ? count - 1 - position : position;
        const int start  = mirrored ? contentWidth() - margin - rowWidth() : margin;
        return start + visual * (pedalWidth + gap);
    }

    // Chain position a dragged pedal would take if dropped at x (0..count).
    int insertionIndex (int x) const noexcept
    {
        int index = 0;
        for (int p = 0; p < count; ++p)
        {
            const int centre = xOf (p) + pedalWidth / 2;
            if (mirrored ? x < centre : x > centre)
                index = p + 1;
        }
        return index;
    }

    // x of the drop marker shown before chain position `index` (0..count).
    int markerX (int index) const noexcept
    {
        if (count == 0)
            return contentWidth() / 2;

        const int half = gap / 2;
        if (index >= count)
            return mirrored ? xOf (count - 1) - half : xOf (count - 1) + pedalWidth + half;

        return mirrored ? xOf (index) + pedalWidth + half : xOf (index) - half;
    }

    // Converts "drop before chain index" into a BoardModel::movePedal position for a
    // pedal currently at `from`.
    static int movePosition (int from, int insertion) noexcept
    {
        return insertion > from ? insertion - 1 : insertion;
    }
};

} // namespace cp::ui
