---
name: x64-cpu-optimization
description: Optimises a measured hot loop in C, C++ or other native code on x86-64 by estimating its hardware ceiling and then working through waste removal, data layout, dependency chains, SIMD, cache behaviour and threads. Use when a profile has identified a hot loop or kernel and it must run faster; when asked to vectorise, use AVX or intrinsics, improve instructions per cycle, break a dependency chain, fix cache misses or parallelise a computation; or to judge how far a loop is from what the CPU can do. Based on Casey Muratori's five-multiplier model and Performance-Aware Programming course structure. Includes runnable examples.
metadata:
  tier: "B (native code, x86-64)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# CPU-level optimisation on x86-64

A modern core can execute several instructions per cycle, process 8 or 16 values per instruction, and read tens of gigabytes per second from memory. Most loops use a small fraction of that. The work here is to find out which limit the loop is actually hitting and remove it, in a fixed order, measuring after every step.

Preconditions: the loop is known to be hot (measured), a repeatable benchmark exists, a baseline has been recorded on this machine, and a check exists that the output is unchanged. If any is missing, create it first.

You are expected to run every measurement yourself and to keep only changes that the numbers support.

**Priority order.** (1) Explicit instructions from the user or repository (target CPUs, allowed compiler flags, portability rules). (2) Correctness, including floating-point reproducibility requirements. (3) The rules below.

**Evidence labels.** `[M]` Muratori (model and course structure; lesson content is mostly paid and is not reproduced). `[GE]` general engineering knowledge about x86-64, not attributed. CPU-specific numbers vary by model: look them up for the target (uops.info) and confirm by measurement.

## The model: five multipliers `[M]`

| Multiplier | Question | Typical remedy |
|---|---|---|
| Waste | Is every instruction in the loop needed? | Remove calls, checks, conversions, allocation, indirection |
| Instructions per clock | Are instructions waiting on each other? | Break dependency chains; remove unpredictable branches |
| SIMD | How many values per instruction? | Vectorise: 4 (SSE), 8 (AVX/AVX2), 16 (AVX-512) floats |
| Caching | Is the loop waiting for memory? | Dense sequential data; smaller elements; blocking; streaming stores |
| Multithreading | How many cores are working? | Partition the data across threads |

They multiply. Work top to bottom: later steps are wasted on a loop that still contains waste.

## Step 1: estimate the ceiling `[M]`

Compute three floors. The loop cannot beat the largest of them.

| Floor | How to estimate | If the loop is here |
|---|---|---|
| **Latency** | Longest loop-carried dependency chain (the instructions whose input is the previous iteration's output) times each instruction's latency | Add independent chains |
| **Throughput** | Micro-ops per iteration divided by pipeline width, and per-port counts divided by the number of ports that can run them | Fewer instructions per element; vectorise |
| **Memory** | Bytes read and written per iteration divided by the measured bandwidth of the cache level holding the working set | Shrink or reorganise data; more threads only if bandwidth remains |

Measure the memory floor directly: time a plain sum or copy over a buffer of the same size on the same machine. Worked examples are in `references/ceiling-estimate.md`.

Compare measured time with the floors. Report: "measured X per element; latency floor A, throughput floor B, memory floor C". The floor nearest the measurement names the limit.

## Step 2: remove waste

Read the hot loop's assembly (compile with `-S`, or use `objdump -d`, `perf annotate`, Compiler Explorer). Look for:

| In the assembly | Meaning | Fix |
|---|---|---|
| `call` inside the loop | Function not inlined (often maths functions, or a function in another translation unit) | Make it visible to the compiler; inline; hoist; replace with a local approximation only when accuracy needs allow |
| `call` through a register or memory (`call *%rax`) | Virtual or function-pointer dispatch per element | Hoist the dispatch out of the loop; switch on a tag; separate arrays per kind |
| Scalar `ss`/`sd` instructions where packed `ps`/`pd` were expected | Not vectorised | Step 5 |
| Loads of the same address repeated, stores followed by reloads | Possible aliasing; the compiler cannot keep values in registers | `restrict`; copy to locals; hoist |
| Bounds or null checks per element | Safety checks not hoisted | Validate once before the loop |
| `div`/`idiv`, `sqrt` | Slow instructions | Multiply by a reciprocal when exactness permits; hoist invariant divisions |
| Conversions (`cvt...`) each iteration | Mixed types | Keep one type through the loop |

Compiler reports confirm the reason. Verified in this bundle's environment: `clang -O2 -Rpass-missed=loop-vectorize -Rpass-analysis=loop-vectorize` and `gcc -O2 -fopt-info-vec-missed`.

## Step 3: fix data layout `[GE]`

- Store the fields the loop uses in contiguous arrays. Move cold fields elsewhere.
- Use the smallest element type that is correct (`float` not `double`, 32-bit indices not pointers) when the loop is memory-bound.
- Iterate in memory order.
- Prefer struct-of-arrays for loops that will be vectorised: each operand becomes one contiguous load.

## Step 4: break dependency chains

A reduction (`sum += x[i]`) forms one chain: each add waits for the previous add. Unrolling alone does not help. The compiler will not split a floating-point chain without permission, because that changes rounding.

- Use several independent accumulators and combine them after the loop.
- How many: about latency times the number of units that can run the operation. Find both on uops.info for the target; then try 2, 4, 8 and measure.
- Integer sums are exact under reordering. Floating-point results change in the last bits; compare against the original with a tolerance and state that in the report.
- `-ffast-math` or `-fassociative-math` lets the compiler do this, but applies to the whole translation unit and changes other semantics. Prefer explicit accumulators unless the project already uses those flags.

`assets/chains.c` demonstrates this. One run on a cloud Intel Xeon VM, GCC `-O2` (illustrative; numbers will differ on your machine):

```
4096 floats (16 KiB, in L1)            33554432 floats (128 MiB, in RAM)
  scalar, 1 chain    1.072 ticks/el      scalar, 1 chain    2.254 ticks/el
  scalar, 4 chains   0.245               scalar, 4 chains   0.764
  scalar, 8 chains   0.151               scalar, 8 chains   0.664
  AVX2,   1 chain    0.142               AVX2,   1 chain    0.667
  AVX2,   4 chains   0.045               AVX2,   4 chains   0.672
```

In cache, chains and SIMD multiply: about 24 times faster than the plain loop. In RAM, every variant beyond four chains stops at the same number: the memory floor. More arithmetic tuning is useless there.

## Step 5: SIMD

1. Make the scalar loop body branch-free: replace `if` with min, max or a select.
2. Put each operand in its own contiguous array (step 3).
3. Replace each scalar operation with the packed operation. Comparisons produce masks; use masks to select or zero lanes.
4. Handle the tail: a scalar loop for the last few elements, or masked loads and stores.
5. Reduce horizontally once, after the loop.
6. Add multiple accumulators (step 4) to the vector loop.
7. Choose the instruction set at run time, once, outside the loop, if the binary must run on CPUs without it.

Rules:

- Try the compiler first. A clean loop over `restrict` pointers often vectorises; check the report and the assembly. Use intrinsics when it does not.
- Avoid gathers and scalar insert/extract in the loop; they are slow relative to contiguous loads.
- Unaligned loads are fine on current CPUs; prefer them to alignment preconditions unless measurement says otherwise.
- AVX-512 availability varies across current processors. Never assume it; dispatch at run time.
- Keep the scalar version as the reference and test the vector version against it, including lengths that are not multiples of the vector width.

`assets/simd_patterns.c` contains each building block, checked against scalar code.

## Step 6: cache and memory

- Find the working-set size and which cache level holds it. Run the benchmark at several sizes; time per element steps up at each cache boundary.
- If memory-bound: process data once instead of several passes; fuse loops; shrink elements; block large problems so each block fits in cache.
- Large write-only outputs: non-temporal (streaming) stores avoid reading the destination first. Use only when the output is larger than the cache and not read again soon; follow with `_mm_sfence`.
- Software prefetch helps irregular but predictable access (the address is known several iterations ahead). Sequential access is already handled by the hardware; adding prefetch there usually does nothing.
- First touch of fresh memory takes page faults. Reuse buffers between iterations of an outer loop. On Windows, first touch is cheapest when sequential and forward. `[M]` (dated finding)

## Step 7: threads

- Partition the data into contiguous chunks, one per thread. Give each thread its own accumulators and combine at the end.
- Keep per-thread hot variables on separate cache lines (64 bytes) to avoid false sharing.
- Create threads once and reuse them.
- A memory-bound loop scales with memory bandwidth, not with core count. Measure scaling at 1, 2, 4 and all cores before claiming it.

## Tools

| Tool | Use |
|---|---|
| uops.info | Latency, throughput and ports per instruction and CPU model |
| `llvm-mca -mcpu=<model> file.s` | Static simulation of a loop: cycles per iteration, IPC, port pressure; `-bottleneck-analysis` names data dependencies |
| `perf stat -e cycles,instructions,branch-misses,cache-misses` | Measured IPC, mispredictions, misses (Linux) |
| `perf record` / `perf annotate` | Hot instructions |
| Compiler vectorisation reports | Why a loop was not vectorised |

Verified here with llvm-mca 18: a one-chain `vaddss` loop simulated for Skylake reports 4 cycles per iteration and IPC 1.00 on a 6-wide pipeline, with the bottleneck attributed to register dependencies. That is the latency floor made visible.

## When not to apply

- No measurement shows the loop is hot.
- Bit-exact floating-point results are required: no reordering, no fused multiply-add, no fast-math.
- The code must stay portable across architectures and a portable form is fast enough.
- Managed or interpreted languages: move the hot loop into a vectorised library or native code instead.
- The limit is I/O, locking or an algorithm with the wrong complexity: fix that first.

## Self-check before finishing

- Baseline and each step were measured on this machine with the same input.
- The three floors were estimated and the limiting one was named.
- The assembly of the final loop was read.
- The optimised result matches the reference (exactly for integers, within a stated tolerance for floats), including odd lengths.
- Run-time dispatch exists if the binary can run on CPUs without the instruction set used.
- The report lists what was tried and did not help.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/ceiling-estimate.md`: worked floor estimates and how to read uops.info and llvm-mca output.
- `references/techniques.md`: intrinsics patterns, tail handling, streaming stores, prefetch, threading layout, floating-point caveats.
- `references/evidence.md`: sources, course syllabus pointers, what is verified and what is general knowledge.
- `assets/chains.c`, `assets/simd_patterns.c`: runnable examples.
