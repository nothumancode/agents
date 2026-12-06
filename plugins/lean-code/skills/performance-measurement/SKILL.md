---
name: performance-measurement
description: Measures code speed correctly before and after any change, using a ceiling estimate, a repetition test that keeps the minimum, throughput units and a same-machine baseline. Use whenever asked to speed up, optimise, benchmark, profile or compare implementations; whenever a change claims to be faster or slower; before choosing between two approaches on performance grounds; and when investigating "why is this slow". Covers C, C++, Rust, Go, Python, TypeScript/JavaScript and Swift tooling, dead-code-elimination traps and noise control. Use it even if the user does not say "benchmark".
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Performance measurement

A performance change without a measurement is a guess. Measured studies of coding agents show they often fail to find where the time goes, and that recorded benchmark numbers frequently do not hold on another machine. The method below is short: decide what to measure, estimate what is possible, establish a baseline here and now, repeat until the number is stable, change one thing, and report only what was measured.

You are expected to run the measurements yourself and act on them. Put the before and after numbers in the change description.

**Priority order.** (1) Explicit instructions from the user or repository (existing benchmark suites, CI performance gates). (2) Correctness. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## The method

### 1. Define the metric and the unit of work

- Pick one number that the user or system cares about: time per call, items per second, bytes per second, requests per second, p99 latency, peak memory.
- Prefer throughput units (bytes/s, items/s, cycles per item). They stay comparable when input size changes. `[M]`
- Write down the input: size, distribution, where it comes from.

### 2. Estimate a ceiling `[M]`

Before measuring, work out roughly what the machine could do. Without an expectation you cannot tell whether a result is good or terrible.

- Data-bound work: bytes touched divided by a plausible memory or device rate.
- Compute-bound work: operations per item divided by operations the CPU can do per cycle.
- A cheap local reference: time the simplest loop that touches the same data once (a sum or a copy). The real work cannot beat that by much; if it is 100 times slower, there is waste to find.

State the estimate. After measuring, compare. A large gap is the finding.

### 3. Establish the baseline here `[ST]` `[GE]`

- Measure the current code on this machine, in this session, with the same build mode and input as the candidate.
- Never compare against numbers from another machine, an old run, documentation or memory.
- Use optimised builds (`-O2`, `--release`, production mode). Never benchmark a debug build.

### 4. Build an honest harness

| Trap | Guard |
|---|---|
| Compiler or JIT removes work whose result is unused | Use the result: accumulate and print it, or use the language's keep-alive (`black_box`, a sink variable) |
| Input known at compile time gets folded | Read input at run time or pass it through a keep-alive |
| Sorted or constant input flatters branch prediction and caches | Use realistic, shuffled data |
| Too little work per run for the clock | Make each run take at least about a millisecond, or batch iterations |
| First run pays one-time costs (page faults, cache load, JIT, lazy init) | Repeat; look at minimum and at first-run separately |
| Lazy pipelines never execute | Force the result (collect, await, compute) |
| OS file cache hides or adds I/O | Decide whether cold or warm I/O is the question; measure that one |
| Harness overhead dominates | Time an empty run and subtract or enlarge the work |

### 5. Repeat and keep the minimum `[M]`

- Run the work many times. Record minimum, mean and maximum.
- Restart the waiting period whenever a new minimum appears. Stop when no new minimum has appeared for a few seconds.
- For deterministic, CPU-bound work the minimum is the best estimate of the code's own cost; larger values are interference from the rest of the system. `[M]` `[GE]`
- Look at the gap between minimum and mean. A large gap means something else is happening (first-touch page faults, allocation, contention). Find out what; it is often the real problem.
- For anything with garbage collection pauses, I/O, locks or user-facing latency, report the distribution (p50, p95, p99) as well. The minimum hides tail behaviour. `[GE]`

`scripts/reptest.py` applies this method to whole commands and can interleave two commands for an A/B comparison. Use an in-process harness (see `references/languages.md`) when one run takes less than about 10 ms.

### 6. Find where the time goes before changing code

- Instrument: wrap the major phases in timed blocks and print time and share per block. This gives attributable numbers. `[M]`
- Or sample: run the platform's sampling profiler and read the hottest functions.
- Do both when they disagree.
- Start with the largest block. Do not tune a part that is 2% of the total.

### 7. Change one thing, re-measure, keep or revert

- One change per measurement. Keep a small table: change, minimum, throughput, ratio to baseline.
- Revert changes that do not move the number beyond noise. Complexity without a measured gain is a loss. `[H]`
- Check correctness after every step: the optimised version must produce the same output as the baseline on the benchmark input and pass the tests.

### 8. Report

Report in this form:

```
Workload:  <what, input size and distribution>
Machine:   <CPU model, cores, OS>, <compiler or runtime version and flags>
Method:    <harness>, minimum of N runs, no new minimum for S seconds
Ceiling:   <estimate and how it was derived>
Before:    <min time>  <throughput>
After:     <min time>  <throughput>   <ratio>x
Checked:   outputs identical on benchmark input; tests pass
Notes:     <what was changed; anything that did not help>
```

Claim only what the table shows. If the difference is within run-to-run variation, say there is no measurable difference.

## Noise control

- Close or avoid other load. On shared CI machines absolute numbers are unreliable: compare A and B in the same job, interleaved.
- Run A, B, A, B rather than all A then all B, so drift affects both.
- Use the statistics tool of the ecosystem when one exists (for example `benchstat` in Go, Criterion's report in Rust) for small differences.
- Fix input seeds. Fix thread counts.
- Laptops throttle. Prefer mains power and a cool machine, or accept wider variation.

## Tooling summary

| Language | Benchmark | Profile | Keep result alive |
|---|---|---|---|
| C / C++ | In-process repetition loop | `perf`, VTune, Instruments | Accumulate and print; `volatile` sink |
| Rust | `criterion`, `divan`, or a std-only loop | `perf`, `cargo flamegraph` | `std::hint::black_box` |
| Go | `testing.B` with `b.Loop()`; `benchstat` | `pprof` | Package-level sink |
| Python | `timeit.repeat`, `pyperf` | `cProfile`, `py-spy`, `scalene` | Use the return value |
| JS / TS | `mitata`, `tinybench`, or a `performance.now()` loop | `node --cpu-prof`, browser DevTools | Assign to an outer variable and use it |
| Swift | `package-benchmark`, or a `ContinuousClock` loop | Instruments | `blackHole` or use the result |

Complete harness code for each language is in `references/languages.md`. Tool availability and flags change; check the tool's own help.

## When not to apply

- Cold code with no user-visible cost: do not benchmark; write it plainly.
- The question is correctness or readability, not speed.
- A repository already has a benchmark suite and performance gate: use it instead of a new harness, and add a case to it if needed.

## Self-check before finishing

- A baseline was measured in this session on this machine.
- The result of the work is used; the build is optimised.
- Input is realistic and its size is stated.
- Minimum and at least one spread figure are reported; tail percentiles where latency matters.
- Output equality with the baseline was checked.
- Every performance statement in the change description has a number from this session behind it.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/languages.md`: in-process harnesses and profiler commands for C, Rust, Go, Python, TypeScript and Swift.
- `references/evidence.md`: sources and the studies on benchmark reliability.
- `scripts/reptest.py`: command-level repetition tester with A/B interleaving. Run with `--help`.
