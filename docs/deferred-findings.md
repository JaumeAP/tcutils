# Deferred findings

One line per finding, file first. The next change to that file fixes it.

- `src/Framerate.cpp`: accepted spellings live in a second table `aliases` next to `rows`; move them into `Row` so `ToEnum` scans one table (keep exact matching).
- `test/FramerateTests.cpp`: the framerate lists in the ToString, GetEnum, GetFrameCount, IsDrop, IsRatio1001 and IterateFramerates tests are hand-written per rate; one expectation row per framerate iterated over `Framerate::values()` would need one edit per new rate.
- `include/tcutils/Framerate.h`: `COUNT` moved from 14 to 15 with the 59.94df addition; code outside the library that sizes arrays by `COUNT` must be rebuilt.
- `test/TimecodeTests.cpp`: about 940 lines, close to the 1000-line rule; the next drop-frame rate should go to its own file.
