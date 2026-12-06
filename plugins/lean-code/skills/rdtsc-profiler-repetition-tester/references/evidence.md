# Profiler and repetition tester: evidence, attribution and limits

Research date: 5 December 2026.

## What was verified in Muratori's public course listings

The listings are in the public `computer_enhance` repository. The research read them and summarised structure only. The course lessons that explain them are mostly paid and are not reproduced.

| Item | Observation | Listing |
|---|---|---|
| Timer isolation | OS timer behind `GetOSTimerFreq`/`ReadOSTimer` with a Windows path and a POSIX fallback; `ReadCPUTimer` wraps the time-stamp counter, with a note about ARM | 0074 |
| Profiler, first form | A global array of 4,096 anchors (elapsed counter, hit count, label). A block object reads the timer when created and adds elapsed time when destroyed. `TimeBlock(Name)` uses `__COUNTER__` for the anchor index; `TimeFunction` is `TimeBlock(__func__)` | 0076 |
| Profiler, later form | Exclusive versus inclusive time: child time is subtracted from the parent, and the old inclusive value is kept so recursion is correct. A `PROFILER` switch compiles the macros away. A static assertion keeps the counter below the anchor count | 0096 |
| Repetition tester | A tester struct holds target byte count, timer frequency, try-for time and a mode. The caller loops while testing, wraps work in begin/end, and reports bytes. The tester checks balanced begin/end and the byte count, records min, max and total, and resets the trial clock whenever a new minimum appears. It prints min, max and average with GB/s | 0103 |
| Scoped timing object | The only constructor/destructor pair found in the listings read | 0076, 0096 |

Related course material (lesson titles verified from the free table of contents): Introduction to RDTSC; How does QueryPerformanceCounter measure time?; Instrumentation-Based Profiling; Profiling Nested Blocks; Profiling Recursive Blocks; A First Look at Profiling Overhead; Comparing the Overhead of RDTSC and QueryPerformanceCounter; Measuring Data Throughput; Repetition Testing; Monitoring OS Performance Counters; Page Faults.

Related finding (X, 13 September 2023; dated): on Windows, fresh pages are mapped in batches of 16 only when first touched sequentially forward; reused memory avoids the cost. A later Q&A (18 November 2024) reports that mapped file views fault on every page yet perform close to a reused buffer. Linux's fault-around for file mappings is a kernel feature documented elsewhere, not his finding.

## Attribution

- The headers in `assets/` are original code. They implement the same published design with different names and details. They are not copies of the listings.
- Page-fault counting per run follows the course's approach of sampling OS counters around the timed region.

## Limits

- The time-stamp counter is x86-specific. The AArch64 path reads the virtual counter and was not run. Other targets fall back to the OS clock.
- The counter measures elapsed time at a fixed rate, not executed core cycles.
- Instrumentation changes what it measures. Keep blocks coarse and check overhead with the off switch.
- The profiler table is global and not thread-safe.
- The minimum hides tail behaviour. For latency-sensitive services, also collect percentiles with a suitable tool.

## Sources (raw URLs)

- computer_enhance repository: https://github.com/cmuratori/computer_enhance
- Listing 0074: https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/part2/listing_0074_platform_metrics.cpp
- Listing 0103: https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/part3/listing_0103_repetition_tester.cpp
- Course table of contents: https://www.computerenhance.com/p/table-of-contents
- X post on page-fault batching: https://x.com/cmuratori/status/1701813045796933873
- "Analyzing Page Fault Anomalies": https://www.computerenhance.com/p/analyzing-page-fault-anomalies
- Q&A 67: https://www.computerenhance.com/p/q-and-a-67-2024-11-18
- Linux fault-around (not his finding): https://lwn.net/Articles/588802/
