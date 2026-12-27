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

#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <tcutils/Framerate.h>

#include "DropFrameHelpers.h"

using namespace Dolby::TcUtils;

namespace
{
    // One row per framerate, in enum order, starting with UNDEFINED.
    struct Row
    {
        const char* name;
        int frameCount;
        int dropPerMinute;
        bool ratio1001;
        bool highRate;
        double fps;
    };

    const Row rows[] = {
        {"", 0, 0, false, false, 0.0},                             // UNDEFINED
        {"23.976", 24, 0, true, false, 23.976},                    // FPS_23976
        {"24", 24, 0, false, false, 24.0},                         // FPS_24
        {"25", 25, 0, false, false, 25.0},                         // FPS_25
        {"29.97", 30, 0, true, false, 29.97},                      // FPS_2997
        {"29.97df", 30, 2, true, false, 29.97},                    // FPS_2997DF
        {"30", 30, 0, false, false, 30.0},                         // FPS_30
        {"30df", 30, 2, false, false, 30.0},                       // FPS_30DF
        {"48", 48, 0, false, true, 48.0},                          // FPS_48
        {"50", 50, 0, false, true, 50.0},                          // FPS_50
        {"60", 60, 0, false, true, 60.0},                          // FPS_60
        {"96", 96, 0, false, true, 96.0},                          // FPS_96
        {"100", 100, 0, false, true, 100.0},                       // FPS_100
        {"120", 120, 0, false, true, 120.0},                       // FPS_120
        {"59.94", 60, 0, true, true, 60000.0 / 1001.0},            // FPS_5994
        {"59.94df", 60, 4, true, true, 60000.0 / 1001.0},          // FPS_5994DF
    };

    static_assert(static_cast<int>(sizeof(rows) / sizeof(rows[0])) == Framerate::COUNT + 1,
                  "framerate table must have one row per enum value");

    const Row& RowOf(Framerate::Enum value)
    {
        // UNDEFINED is row 0; COUNT and anything beyond maps to the UNDEFINED row.
        const int index = static_cast<int>(value) + 1;
        if (index < 0 || index >= static_cast<int>(sizeof(rows) / sizeof(rows[0])))
            return rows[0];
        return rows[index];
    }

    Framerate::Enum ToEnum(const char* str)
    {
        if (std::strcmp("23.976", str) == 0)
            return Framerate::FPS_23976;
        if (std::strcmp("24", str) == 0)
            return Framerate::FPS_24;
        if (std::strcmp("25", str) == 0)
            return Framerate::FPS_25;
        if (std::strcmp("29.97", str) == 0)
            return Framerate::FPS_2997;
        if (std::strcmp("29.97df", str) == 0)
            return Framerate::FPS_2997DF;
        if (std::strcmp("29.97DF", str) == 0)
            return Framerate::FPS_2997DF;
        if (std::strcmp("29.97 df", str) == 0)
            return Framerate::FPS_2997DF;
        if (std::strcmp("29.97 DF", str) == 0)
            return Framerate::FPS_2997DF;
        if (std::strcmp("30", str) == 0)
            return Framerate::FPS_30;
        if (std::strcmp("30df", str) == 0)
            return Framerate::FPS_30DF;
        if (std::strcmp("30DF", str) == 0)
            return Framerate::FPS_30DF;
        if (std::strcmp("30 df", str) == 0)
            return Framerate::FPS_30DF;
        if (std::strcmp("30 DF", str) == 0)
            return Framerate::FPS_30DF;
        if (std::strcmp("48", str) == 0)
            return Framerate::FPS_48;
        if (std::strcmp("50", str) == 0)
            return Framerate::FPS_50;
        if (std::strcmp("60", str) == 0)
            return Framerate::FPS_60;
        if (std::strcmp("96", str) == 0)
            return Framerate::FPS_96;
        if (std::strcmp("100", str) == 0)
            return Framerate::FPS_100;
        if (std::strcmp("120", str) == 0)
            return Framerate::FPS_120;
        if (std::strcmp("59.94", str) == 0)
            return Framerate::FPS_5994;
        if (std::strcmp("59.94df", str) == 0)
            return Framerate::FPS_5994DF;
        if (std::strcmp("59.94DF", str) == 0)
            return Framerate::FPS_5994DF;
        if (std::strcmp("59.94 df", str) == 0)
            return Framerate::FPS_5994DF;
        if (std::strcmp("59.94 DF", str) == 0)
            return Framerate::FPS_5994DF;

        throw Framerate::StringParseError();
    }

    bool isNear(double value, double ref)
    {
        const double e = 0.0001;
        return std::abs(value - ref) < e;
    }

    Framerate::Enum ToEnum(double value, bool isDrop)
    {
        // Row 0 (UNDEFINED) has no frame count and is skipped.
        for (int i = 1; i < static_cast<int>(sizeof(rows) / sizeof(rows[0])); ++i)
        {
            const Row& row = rows[i];
            if ((row.dropPerMinute > 0) == isDrop && isNear(value, row.fps))
                return static_cast<Framerate::Enum>(i - 1);
        }
        throw std::runtime_error(isDrop ? "unsupported drop framerate" : "unsupported framerate");
    }

}

Framerate::Framerate(const char* str)
: mValue(ToEnum(str))
{
}

Framerate::Framerate(const std::string& str)
: Framerate(str.c_str())
{
}

Framerate::Framerate(double value)
: mValue(ToEnum(value, false))
{
}

Framerate::Framerate(double value, bool isDrop)
: mValue(ToEnum(value, isDrop))
{
}

int Framerate::GetFrameCount() const
{
    return RowOf(mValue).frameCount;
}

int Framerate::GetDropFramesPerMinute() const
{
    return RowOf(mValue).dropPerMinute;
}

const char* Framerate::ToString() const
{
    return RowOf(mValue).name;
}

bool Framerate::IsDefined() const
{
    return mValue != UNDEFINED;
}

bool Framerate::IsDrop() const
{
    return GetDropFramesPerMinute() > 0;
}

bool Framerate::IsHighFramerate() const
{
    return RowOf(mValue).highRate;
}

bool Framerate::IsRatio1001() const
{
    return RowOf(mValue).ratio1001;
}

double Framerate::ApplyRatio(double value) const
{
    return IsRatio1001() ? value * 1000.0 / 1001.0 : value;
}

double Framerate::ApplyInverseRatio(double value) const
{
    return IsRatio1001() ? value * 1001.0 / 1000.0 : value;
}

using Iterator = Framerate::Iterator;
using Range    = Framerate::Range;

/* static */ Range Framerate::values()
{
    return Range();
}

Iterator::Iterator(Framerate::Enum value)
: mValue(static_cast<int>(value))
{
}

Framerate Iterator::operator*() const
{
    return Framerate(static_cast<Enum>(mValue));
}

void Iterator::operator++()
{
    ++mValue;
}

bool Iterator::operator!=(const Iterator& other) const
{
    return mValue != other.mValue;
}

Range::Range()
: mBegin(UNDEFINED)
, mEnd(COUNT)
{
    ++mBegin;
}

namespace Dolby
{
    namespace TcUtils
    {
        std::ostream& operator<<(std::ostream& os, const Framerate& framerate)
        {
            os << framerate.ToString();
            return os;
        }
    }
}
