---
name: rdtsc-profiler-repetition-tester
description: Adds cycle-level timing to C and C++ programs with a time-stamp-counter instrumentation profiler (nested and recursive blocks, exclusive and inclusive time, throughput) and a repetition tester (minimum of many runs, page-fault counts, GB/s). Use whenever a native program needs to show where its time goes, when comparing implementations of a hot function, when measuring data throughput or page-fault behaviour, or when a sampling profiler is unavailable or too coarse. Includes tested single-header implementations modelled on Casey Muratori's Performance-Aware Programming course. Use it even if the user only asks "why is this C code slow".
metadata:
  tier: "B (C and C++, x86-64 first)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Time-stamp-counter profiler and repetition tester

Two small tools answer most native performance questions. The **instrumentation profiler** wraps named blocks of a real program run and reports how many ticks each consumed, with and without its children. It tells you where the time goes. The **repetition tester** runs one piece of work over and over, keeps the fastest run and reports throughput. It tells you how fast a thing can go and whether a change made it faster.

Both are a few hundred lines with no dependencies, so they can live in any project and be compiled out for release.

You are expected to add the instrumentation, run it, read the numbers and act on them.

**Priority order.** (1) Explicit instructions and existing profiling infrastructure in the repository. (2) Correctness. (3) The rules below.

**Evidence labels.** `[M]` Muratori (design verified by reading his public course listings). `[GE]` general engineering practice, not attributed.

## Files

| File | Contents |
|---|---|
| `assets/timing.h` | `cpu_timer_read` (RDTSC on x86, virtual counter on AArch64), `os_timer_read`, `cpu_timer_estimate_freq`, `os_page_fault_count` |
| `assets/profiler.h` | `profile_begin`, `PROFILE_SCOPE`, `PROFILE_BEGIN`/`PROFILE_END`, byte-counting variants, `profile_end_and_print`; `-DPROFILER=0` removes all blocks |
| `assets/reptest.h` | `reptest_start`, `reptest_is_testing`, `reptest_begin`, `reptest_end`, `reptest_count_bytes`, results struct |
| `assets/perf_example.c` | Both tools on one workload; builds as C or C++; returns non-zero if results disagree |

The code is original to this bundle. It was compiled with GCC and Clang as C99, C11 and C++17 and run on Linux x86-64. The Windows and AArch64 paths are written but were not run. Include `profiler.h` or `reptest.h` before other system headers (they set a POSIX feature macro), or build with `-D_POSIX_C_SOURCE=200809L`.

## When to use which

| Question | Tool |
|---|---|
| Where does this program spend its time? | Profiler around the major phases |
| Which of these implementations is fastest? | Repetition tester, one tester per implementation, interleaved |
| How many bytes per second does this stage process? | Either, with the byte-count variants |
| Is first-run cost (page faults, cold cache) the problem? | Repetition tester: compare min and max, read the page-fault column |
| What is the cost per call of a tiny function? | Neither directly. Time a loop of many calls |

## Profiler: procedure

1. Include `profiler.h` in the translation unit that contains the code. Anchor numbers come from `__COUNTER__`, which restarts per translation unit, so use the macros from one translation unit or from a unity build. `[M]`
2. Call `profile_begin()` at start and `profile_end_and_print()` at exit.
3. Wrap the top-level phases first: read input, parse, compute, write output. Use `PROFILE_SCOPE(name)` (C++, or C with GCC or Clang) or `PROFILE_BEGIN(name)` ... `PROFILE_END(name)`.
4. Where a block processes data, use `PROFILE_SCOPE_BYTES(name, bytes)` to get throughput.
5. Run. Read the exclusive percentage column: that is time in the block itself. The "with children" figure is the block's total.
6. Refine: add blocks inside the largest one. Stop when the largest block is one coherent piece of work.
7. Check coverage: the percentages should sum to nearly 100. A large gap means unprofiled time; add a block there.
8. Check overhead: build once with `-DPROFILER=0` and compare total time. If the totals differ by more than a few percent, a block sits on a path that is too hot. Move it outward.

Rules:

- Do not place a block inside an inner loop that runs millions of times. Each block costs two timer reads and some memory traffic. Time the loop as a whole. `[M]`
- A block name must be a valid identifier and unique within its scope.
- The profiler is single-threaded. For threaded code, profile one thread's work, or give each thread its own table.
- Recursive functions are handled: exclusive time accumulates per call; inclusive time is not double-counted. `[M]`

## Repetition tester: procedure

1. Prepare the input once, outside the timed region. Touch all of its pages if cold-memory cost is not the question.
2. Estimate the timer frequency once: `cpu_timer_estimate_freq(100)`.
3. For each variant:
   ```c
   reptest t = {0};
   reptest_start(&t, "variant name", byte_count, cpu_freq, 5);
   while (reptest_is_testing(&t)) {
       reptest_begin(&t);
       result = variant(input);
       reptest_end(&t);
       reptest_count_bytes(&t, byte_count);
   }
   ```
4. Use `result` afterwards (print it or compare it), so the compiler cannot remove the work.
5. Read the output: min, max and average with GiB/s, and page faults for the fastest and slowest runs.
6. To compare variants fairly on a noisy machine, run them in rotation: start A, start B, then start A again. A second `reptest_start` on a completed tester keeps its best minimum and looks for a better one.

How to read results:

| Observation | Meaning |
|---|---|
| Min and average close | Stable; trust the minimum |
| Max much larger, with page faults in the max row | First-run mapping cost. Decide whether the real program pays it; if so, reuse buffers |
| Min keeps improving for a long time | Interference, frequency scaling or warm-up; run longer |
| Throughput near that of a plain copy of the same data | Bound by memory bandwidth; more computation tuning will not help |
| "byte count mismatch" error | The variant did not process what you think it did. Fix before trusting any number |

The stopping rule matters: a wave ends only after a set time passes with **no new minimum**, and every new minimum restarts that wait. `[M]`

## Reading ticks

- On x86-64 the time-stamp counter advances at a fixed rate on current processors. It is a clock, not a count of executed core cycles. Ticks divided by the estimated frequency gives seconds. "Cycles per item" computed from it is approximate when the core's clock differs from the counter rate.
- Pin the process or accept that migration between cores adds noise. Counters are normally synchronised across cores on current hardware.
- For work shorter than a few thousand ticks, timer overhead dominates. Batch many iterations per timed region.

## Typical session

```
cc -O2 -g prog.c -o prog && ./prog input.bin
  parse      ...  61.20%   1024.000 MiB at 0.42 GiB/s
  sum        ...   2.10%
  read       ...  35.90%   1024.000 MiB at 0.71 GiB/s
```

1. Parse is the largest block and runs at 0.42 GiB/s. A plain pass over the same bytes in the repetition tester reaches several GiB/s on the same machine, so the ceiling is roughly ten times higher.
2. Put the parse inner function in the repetition tester. Try a change. Keep it only if the minimum improves and the output is identical.
3. Re-run the whole program under the profiler to confirm the end-to-end effect.

## When not to apply

- A good sampling profiler is already set up and answers the question: use it. Add instrumentation when you need exact attribution or throughput.
- Managed or interpreted languages: use their own tools.
- Many-threaded programs where contention is the question: use a tracing or sampling tool that understands threads.
- Shipping builds: compile the blocks out (`-DPROFILER=0`).

## Self-check before finishing

- Results were taken from an optimised build.
- Profiler percentages cover nearly all of the total time.
- No block sits inside a multi-million-iteration inner loop.
- Each repetition test checks the byte count and uses the computed result.
- Compared variants produced identical results.
- Numbers reported are minimums from this session, with the machine and compiler flags stated.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `assets/`: the three headers and the example.
- `references/evidence.md`: what was verified in Muratori's public listings, attribution and limits.
