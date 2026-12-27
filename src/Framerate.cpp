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

using namespace Dolby::TcUtils;

namespace
{
    // One row per framerate. The row is found by its enum value, not by its position.
    struct Row
    {
        Framerate::Enum value;
        const char* name;
        int frameCount;
        int dropPerMinute;
        bool ratio1001;
        bool highRate;
        double fps;
    };

    const Row rows[] = {
        {Framerate::UNDEFINED, "", 0, 0, false, false, 0.0},
        {Framerate::FPS_23976, "23.976", 24, 0, true, false, 23.976},
        {Framerate::FPS_24, "24", 24, 0, false, false, 24.0},
        {Framerate::FPS_25, "25", 25, 0, false, false, 25.0},
        {Framerate::FPS_2997, "29.97", 30, 0, true, false, 29.97},
        {Framerate::FPS_2997DF, "29.97df", 30, 2, true, false, 29.97},
        {Framerate::FPS_30, "30", 30, 0, false, false, 30.0},
        {Framerate::FPS_30DF, "30df", 30, 2, false, false, 30.0},
        {Framerate::FPS_48, "48", 48, 0, false, true, 48.0},
        {Framerate::FPS_50, "50", 50, 0, false, true, 50.0},
        {Framerate::FPS_60, "60", 60, 0, false, true, 60.0},
        {Framerate::FPS_96, "96", 96, 0, false, true, 96.0},
        {Framerate::FPS_100, "100", 100, 0, false, true, 100.0},
        {Framerate::FPS_120, "120", 120, 0, false, true, 120.0},
        {Framerate::FPS_5994, "59.94", 60, 0, true, true, 60000.0 / 1001.0},
        {Framerate::FPS_5994DF, "59.94df", 60, 4, true, true, 60000.0 / 1001.0},
    };

    static_assert(static_cast<int>(sizeof(rows) / sizeof(rows[0])) == Framerate::COUNT + 1,
                  "framerate table must have one row per enum value");

    // Accepted spellings. Exactly these strings are accepted; nothing is normalised.
    struct Spelling
    {
        const char* text;
        Framerate::Enum value;
    };

    const Spelling spellings[] = {
        {"23.976", Framerate::FPS_23976},  {"24", Framerate::FPS_24},
        {"25", Framerate::FPS_25},         {"29.97", Framerate::FPS_2997},
        {"29.97df", Framerate::FPS_2997DF}, {"29.97DF", Framerate::FPS_2997DF},
        {"29.97 df", Framerate::FPS_2997DF}, {"29.97 DF", Framerate::FPS_2997DF},
        {"30", Framerate::FPS_30},         {"30df", Framerate::FPS_30DF},
        {"30DF", Framerate::FPS_30DF},     {"30 df", Framerate::FPS_30DF},
        {"30 DF", Framerate::FPS_30DF},    {"48", Framerate::FPS_48},
        {"50", Framerate::FPS_50},         {"60", Framerate::FPS_60},
        {"96", Framerate::FPS_96},         {"100", Framerate::FPS_100},
        {"120", Framerate::FPS_120},       {"59.94", Framerate::FPS_5994},
        {"59.94df", Framerate::FPS_5994DF}, {"59.94DF", Framerate::FPS_5994DF},
        {"59.94 df", Framerate::FPS_5994DF}, {"59.94 DF", Framerate::FPS_5994DF},
    };

    const Row& RowOf(Framerate::Enum value)
    {
        // UNDEFINED, COUNT and any other value map to the UNDEFINED row.
        for (const Row& row : rows)
        {
            if (row.value == value)
                return row;
        }
        return rows[0];
    }

    Framerate::Enum ToEnum(const char* str)
    {
        for (const Spelling& spelling : spellings)
        {
            if (std::strcmp(spelling.text, str) == 0)
                return spelling.value;
        }
        throw Framerate::StringParseError();
    }

    bool isNear(double value, double ref)
    {
        const double e = 0.0001;
        return std::abs(value - ref) < e;
    }

    Framerate::Enum ToEnum(double value, bool isDrop)
    {
        for (const Row& row : rows)
        {
            if (row.value == Framerate::UNDEFINED)
                continue;
            if ((row.dropPerMinute > 0) == isDrop && isNear(value, row.fps))
                return row.value;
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
