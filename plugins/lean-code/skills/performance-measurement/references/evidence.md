# Performance measurement: evidence and limits

Research date: 5 December 2026.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| A repetition tester loops while testing, wraps the work in begin/end timing, counts bytes, records minimum, maximum and total, and restarts the trial clock whenever a new minimum appears; it prints min, max and average with GB/s | Casey Muratori | Primary (code read: listing 0103) | computer_enhance |
| An instrumentation profiler keeps a fixed array of anchors (elapsed time-stamp counter, hit count, label); a scoped block reads the timer on entry and adds on exit; a later version separates exclusive from inclusive time and compiles away under a switch | Muratori | Primary (code read: listings 0076, 0096) | computer_enhance |
| OS timers are isolated behind small functions; the CPU timer wraps the time-stamp counter | Muratori | Primary (code read: listing 0074) | computer_enhance |
| Estimate what the hardware allows before optimising; measure throughput | Muratori | Course structure (lesson titles verified; lesson content is mostly paid and not reproduced) | Performance-Aware Programming |
| Fresh pages on Windows are mapped in batches of 16 only for sequential forward first touch; reused memory avoids the cost | Muratori | Primary (X, 2023-09-13). Dated; operating-system behaviour can change | X post |
| Any claimed speed-up must be benchmarked | George Hotz / tinygrad | Primary (README) | tinygrad |
| Measure when it matters; most code is not performance-sensitive | Jonathan Blow | Reported (2011 talk notes) | "How to program independent games" |

Agreement: all three require measurement before a speed claim `[3W]`. The keep-the-minimum repetition method is Muratori's `[M]`.

## Corroboration (not the views of the three)

- Python's `timeit` documentation advises using the minimum of repeated timings, because higher values usually reflect interference from other processes rather than the code.
- Go's `benchstat` and Rust's Criterion exist because single runs are not trustworthy.

## Studies on agents and benchmark reliability

- SWE-fficiency (arXiv 2511.06090): on 498 real optimisation tasks, the best agent reached about 0.23x of the expert speed-up. Agents struggle to localise the opportunity and to keep correctness.
- SWE-Perf (arXiv 2507.12415): expert patches gained 10.85%; models at most 1.76%.
- A 2026 audit (arXiv 2607.01211): only 11 of 140 SWE-Perf reference patches stayed valid across machines; the median change was about zero. Conclusion used here: baselines must be measured locally, in the same session.
- Lulla et al. (arXiv 2601.20404): repositories with an agent instruction file were associated with lower median run time and fewer output tokens at similar completion rates. Correlational.

## Limits

- The minimum describes best-case steady state. It hides tail latency, garbage-collection pauses and contention. Report percentiles for those.
- Micro-benchmarks can mislead about whole-program behaviour (cache and branch-predictor state differ). Confirm with an end-to-end measurement when the stakes are high.
- Time-stamp-counter timing is x86-specific; portable harnesses here use monotonic clocks.

## Sources (raw URLs)

- Repetition tester listing: https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/part3/listing_0103_repetition_tester.cpp
- Platform metrics listing: https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/part2/listing_0074_platform_metrics.cpp
- Repository: https://github.com/cmuratori/computer_enhance
- Course table of contents: https://www.computerenhance.com/p/table-of-contents
- X post on page faults: https://x.com/cmuratori/status/1701813045796933873
- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
- SWE-fficiency: https://arxiv.org/html/2511.06090
- SWE-Perf: https://arxiv.org/pdf/2507.12415
- Benchmark reliability audit: https://arxiv.org/pdf/2607.01211
- Lulla et al.: https://arxiv.org/abs/2601.20404
