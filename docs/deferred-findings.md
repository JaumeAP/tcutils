# Deferred findings

One line per finding, file first. The next change to that file fixes it.

- `src/Framerate.cpp`: UNDEFINED is a row of the searched table; move it out so no skip is needed in the loops and the static_assert becomes `== Framerate::COUNT`.
- `include/tcutils/Timecode.h`: the DAMF-time sentence names only 29.97DF as drop-frame; add 59.94DF.
- `include/tcutils/Framerate.h`: line 153 is 124 columns; wrap it to the 100-column limit.
- `src/DropFrameHelpers.h`: lines 48-52 are realigned with no behaviour change; move that churn to its own commit or revert it.
- `test/TimecodeTests.cpp`: the negative-frame test uses ASSERT_ANY_THROW; use ASSERT_THROW with Timecode::NegativeValues and give it its own test name.
- `src/Convert.cpp`: ToDAMFSeconds truncates `t * frameCount` with a cast, so some minute-start frames come out one frame short (pre-existing on main for 29.97DF).
- `src/Timecode.cpp`: CalculateFrames with TRUNCATE can return one frame short near exact frame boundaries (pre-existing on main).
