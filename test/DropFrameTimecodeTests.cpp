// Author: Jaume Puig <67775269+JaumeAP@users.noreply.github.com>

#include <gtest/gtest.h>
#include <tcutils/Framerate.h>
#include <tcutils/Timecode.h>

using namespace testing;
using namespace Dolby::TcUtils;

class DropFrameTimecodeTests : public Test
{
};

// 59.94DF drops labels 00 to 03 of every minute except each tenth: 35964 frames per 10 minutes
TEST_F(DropFrameTimecodeTests, DropFrame5994)
{
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, "00:10:00;00").ToFrames().GetValue(), 35964);
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, Frames(35964)).ToString(), "00:10:00;00");
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, Frames(35963)).ToString(), "00:09:59;59");
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, "00:01:00;04").ToFrames().GetValue(), 3600);
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, Frames(3600)).ToString(), "00:01:00;04");
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, Frames(3599)).ToString(), "00:00:59;59");

    // labels 00 to 03 do not exist at minutes 1 to 9, but do at the tenth minute
    ASSERT_THROW(Timecode(Framerate::FPS_5994DF, "00:01:00;03"), Timecode::InvalidDropFrame);
    ASSERT_THROW(Timecode(Framerate::FPS_5994DF, "00:09:00;00"), Timecode::InvalidDropFrame);
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, "00:10:00;00").ToString(), "00:10:00;00");
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, "00:00:00;00").ToString(), "00:00:00;00");

    // one hour real time at 59.94DF: 216000 labels minus 4 labels per dropped minute
    ASSERT_EQ(Timecode(Framerate::FPS_5994DF, "01:00:00;00").ToFrames().GetValue(),
              216000 - 4 * (60 - 6));

    // frame counts that cannot be represented once the dropped labels are added are rejected
    ASSERT_THROW(Timecode(Framerate::FPS_5994DF, Frames(2147483647)), Timecode::ValueOutOfRange);

    // continuous stepping skips labels 00 to 03 of minutes 1 to 9 and does not skip at minute 10
    Timecode tc(Framerate::FPS_5994DF, "00:00:59;59");
    ++tc;
    ASSERT_EQ(tc.ToString(), "00:01:00;04");
    Timecode tc10(Framerate::FPS_5994DF, "00:09:59;59");
    ++tc10;
    ASSERT_EQ(tc10.ToString(), "00:10:00;00");
    --tc10;
    ASSERT_EQ(tc10.ToString(), "00:09:59;59");
}
