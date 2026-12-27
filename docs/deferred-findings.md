# Deferred findings

One line per finding, file first. The next change to that file fixes it.

- `src/Framerate.cpp`: accepted spellings live in a second table `aliases` next to `rows`; move them into `Row` so `ToEnum` scans one table (keep exact matching).
- `test/FramerateTests.cpp`: the framerate lists in the ToString, GetEnum, GetFrameCount, IsDrop, IsRatio1001 and IterateFramerates tests are hand-written per rate; one expectation row per framerate iterated over `Framerate::values()` would need one edit per new rate.
- `include/tcutils/Framerate.h`: `COUNT` moved from 14 to 15 with the 59.94df addition; code outside the library that sizes arrays by `COUNT` must be rebuilt.
- `test/TimecodeTests.cpp`: about 940 lines, close to the 1000-line rule; the next drop-frame rate should go to its own file.
- `src/Timecode.cpp`: a string overload `Timecode(Framerate, const std::string&)` calls `str.c_str()`, so an embedded NUL is ignored; reject `'\0'` and check the length as the Framerate parser does.
- `src/Timecode.cpp`: ToSeconds and ToSamples of an unset timecode return values built on the -1 frame sentinel, while ToDAMFSeconds returns -1; return the sentinel from both or throw.
- `src/Convert.cpp`: ToSeconds maps skipped DAMF labels backwards at 59.94DF (for example 60.0 gives 59.993 s), while Timecode maps them forwards; map them the same way or reject them.
- `test/TimecodeSamplesTests.cpp`: the last frame of the day is skipped for every rate and sample rate; assert its last sample directly and skip only that frame.
- `include/tcutils/Timecode.h`: the DAMF doc sends the reader to README for 59.94DF, which README does not cover; add an example or drop the reference.
- `src/Convert.cpp`: ToDAMFSeconds narrows `t * frameCount` through `wholeFrames` into int64 with no range check, so a huge Seconds value is undefined behaviour; check the range and decide what Convert returns.
- `src/Timecode.cpp`: samples to frames with TRUNCATE can return the frame that starts after the sample when the frame boundary falls on a half sample (the +0.5 sample offset); decide the contract (sample start or centre) and document it in Timecode.h.
- `src/Timecode.cpp`: samples to frames has no check that the samplerate is finite and positive, and a negative frame count is not rejected as ValueOutOfRange; reject both before dividing.
- `src/Convert.cpp`: ToDAMFSeconds truncates negative counts toward zero, which the Convert header does not cover; state the negative domain and test it.
- `src/Timecode.cpp`: the delegating Timecode(Framerate, Frames) constructor fails clang-format; format the block.
- `src/RoundingHelpers.h`: no BSD 3-Clause header like the other source files; add the project block.
- `src/Framerate.cpp`: the aliases table has two comments saying the same thing; keep one.
- `src/Framerate.cpp` and `src/DropFrameHelpers.h`: two tolerance helpers with unnamed constants (1e-4 in isNear, 1e-6 in wholeFrames); name both in one place.
- `test/DropFrameTimecodeTests.cpp`: no BSD license header, unlike the sibling test files.
- `include/tcutils/Timecode.h`: the ToFrames doc does not state the -1 result for an unset timecode.
- `src/Timecode.cpp`: `#include <limits>` sits in a separate group after the project header; move it to the system includes.
- `test/TimecodeTests.cpp`: the 59.94DF special case in the FromStringToSamples ternary; derive the expected label from GetDropFramesPerMinute().
