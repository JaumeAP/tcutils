// BSD 3-Clause License
//
// Copyright (c) 2022-2023, Dolby International AB.
// All rights reserved.
//
// Redistribution and use in source and binary forms, with or without modification, are permitted
// provided that the following conditions are met:
//
// 1. Redistributions of source code must retain the above copyright notice, this list of conditions
// and the following disclaimer.
//
// 2. Redistributions in binary form must reproduce the above copyright notice, this list of
// conditions and the following disclaimer in the documentation and/or other materials provided with
// the distribution.
//
// 3. Neither the name of the copyright holder nor the names of its contributors may be used to
// endorse or promote products derived from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR
// IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND
// FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
// DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
// WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY
// WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include <cmath>
#include <cstdint>

#include <tcutils/Framerate.h>

namespace
{
    // Drop-frame helpers. The drop count per minute comes from the framerate
    // (2 for 29.97DF and 30DF, 4 for 59.94DF); every tenth minute is not dropped.
    // A 10 minute block holds 10 * 60 * frameCount - 9 * drop frames,
    // a minute holds 60 * frameCount - drop frames.

    inline int32_t dropFramesToRemoveForMinutes(const int32_t mins,
                                                const Dolby::TcUtils::Framerate& framerate)
    {
        return framerate.GetDropFramesPerMinute() * (mins - mins / 10);
    }

    // Whole frames of a fractional frame count. A count within 1e-6 frames of a whole number is
    // taken as that whole number, so a floating point error below a frame boundary does not drop
    // a frame; otherwise the count is rounded down.
    inline int64_t wholeFrames(double frames)
    {
        const double nearest = std::round(frames);
        if (std::abs(frames - nearest) < 1e-6)
        {
            return static_cast<int64_t>(nearest);
        }
        return static_cast<int64_t>(std::floor(frames));
    }

    // Computed in 64 bits: the result is the number of dropped frames for a frame count near the
    // int32 limit, and the caller checks it against that limit.
    inline int64_t dropFramesToAddForFrames(const int32_t frames,
                                            const Dolby::TcUtils::Framerate& framerate)
    {
        const int64_t drop              = framerate.GetDropFramesPerMinute();
        const int64_t framesPerMin      = 60 * static_cast<int64_t>(framerate.GetFrameCount());
        const int64_t framesPer10Mins   = 10 * framesPerMin - 9 * drop;
        const int64_t numBlocks10mins   = frames / framesPer10Mins;
        const int64_t framesInLastBlock = frames % framesPer10Mins;
        return
            // every block of 10 mins, 9 minute boundaries drop `drop` frames each
            9 * drop * numBlocks10mins +
            // and in the last block, every minute boundary drops `drop` frames, starting
            // from the first frame of the minute
            drop * ((framesInLastBlock - drop) / (framesPerMin - drop));
    }
}
