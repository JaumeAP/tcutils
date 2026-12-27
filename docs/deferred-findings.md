# Deferred findings

One line per finding, file first. The next change to that file fixes it.

- `src/Framerate.cpp`: UNDEFINED is a row of the searched table; move it out so no skip is needed in the loops and the static_assert becomes `== Framerate::COUNT`.
- `src/DropFrameHelpers.h`: lines 48-52 are realigned with no behaviour change; move that churn to its own commit or revert it.
- `test/TimecodeTests.cpp`: the negative-frame test uses ASSERT_ANY_THROW; use ASSERT_THROW with Timecode::NegativeValues and give it its own test name.
- `src/Convert.cpp`: ToDAMFSeconds truncates `t * frameCount` with a cast, so some minute-start frames come out one frame short (pre-existing on main for 29.97DF).
- `src/Timecode.cpp`: CalculateFrames with TRUNCATE can return one frame short near exact frame boundaries (pre-existing on main).
- `src/Timecode.cpp`: TimeParameters divides by framesPerHour == 0 for UNDEFINED with frames >= 0 (pre-existing; throws by accident on arm64, traps elsewhere); throw ValueOutOfRange there.
- `src/Timecode.cpp`: drop-frame add overflows int32 above about 2.1e9 frames at 29.97DF and 30DF (pre-existing); compute in int64 and throw ValueOutOfRange.
- `src/Timecode.cpp`: an unset timecode no longer round-trips through ToFrames and the Frames constructor, because the Frames constructor now rejects values below -1; make ToFrames of an unset timecode return -1 or document it.
- `src/Framerate.cpp`: Debug assert in RowOf aborts on out-of-range enum values; decide between removing the assert and validating in the Framerate(Enum) constructor.
- `test/TimecodeTests.cpp`: the "2 frames per minute" fact is restated in several comments and `(18 + 18) * 6 * 2 * 2` is duplicated in two tests; keep the count in Framerate.h only.
- `include/tcutils/Framerate.h`: line 115 is 104 columns long; rewrap it to the 100-column limit used by the rest of the header.
- `src/Framerate.cpp`: accepted spellings live in a second table `aliases` next to `rows`; move them into `Row` so `ToEnum(const char*)` scans one table (keep exact matching).
- `include/tcutils/Framerate.h`: drop counts are restated in prose in the constructor and `GetDropFramesPerMinute` docs and in `src/DropFrameHelpers.h`; point to the table row or `GetDropFramesPerMinute()` instead.
- `test/TimecodeTests.cpp`: 1000-line rule is close (about 960 lines); move the drop-frame-only timecode tests to their own test file before the next drop-frame rate.
