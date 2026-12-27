// Author: Jaume Puig <67775269+JaumeAP@users.noreply.github.com>

#pragma once

#include <cmath>
#include <cstdint>

namespace
{
    // Whole frames of a fractional frame count. A count within 1e-6 frames of a whole number is
    // taken as that whole number, so a floating point error below a frame boundary does not drop
    // a frame; otherwise the count is truncated toward zero.
    inline int64_t wholeFrames(double frames)
    {
        const double nearest = std::round(frames);
        if (std::abs(frames - nearest) < 1e-6)
        {
            return static_cast<int64_t>(nearest);
        }
        return static_cast<int64_t>(frames);
    }
}
