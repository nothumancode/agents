# x86-64 optimisation: evidence, attribution and limits

Research date: 5 December 2026.

## What comes from Muratori

| Claim | Strength | Source |
|---|---|---|
| Five multipliers: waste, instructions per clock, SIMD, caching, multithreading. There are two levers: fewer instructions, and instructions that flow through the CPU faster. A summation loop went from 0.006 to 52 adds per cycle (above 8,000x) from naive Python to tuned native code on an old four-core machine; 100x to 1,000x is often cheap | Primary (course prologue; summary only) | Performance-Aware Programming |
| Estimate what the hardware allows, then measure against it | Course structure | Same |
| Break loop-carried dependency chains with several accumulators; hand-unrolled four-accumulator loops appear in his benchmark listings | Primary (free post) | "Clean" Code, Horrible Performance |
| Reusing mapped memory avoids first-touch page-fault cost; on Windows fresh pages are mapped in batches of 16 only for sequential forward access | Primary (X, 2023-09-13). Dated | X post |
| The main cost of dynamic dispatch in a loop is that code paths cannot be merged, inlined or vectorised | Primary (X, 2025-05-23) | X post |

### Course lesson titles relevant to this skill

Verified from the free table of contents (last modified 26 November 2026). Lesson content is mostly paid and is not reproduced; the technical content in this skill is general knowledge unless marked.

- Part 3, Moving Data: Measuring Data Throughput; Repetition Testing; Page Faults; Inspecting Loop Assembly; Intuiting Latency and Throughput; Analyzing Dependency Chains; Linking Directly to ASM for Experimentation; CPU Front End Basics; Branch Prediction; Code Alignment; The RAT and the Register File; Execution Ports and the Scheduler; Increasing Read Bandwidth with SIMD Instructions; Cache Size and Bandwidth Testing; Non-Power-of-Two Cache Size Testing; Unaligned Load Penalties; Cache Sets and Indexing; Non-Temporal Stores; Prefetching; 2x Faster File Reads; Overlapping File Reads with Computation.
- Part 4, Polynomial Evaluation: Identifying Non-inlined Math Functions; Introduction to SSE Intrinsics; Function Approximation; Range Reduction; Horner's Rule; Fused Multiply-Add.
- Part 5, Computation (in progress): Removing Waste; Reading CPU Diagrams; Dead Code Elimination Prevention Macros; Dependency Chain Stalls; In-order Interleaving; Block Interleaving; How to Use uops.info; Three Steps from Scalar to SIMD; Branchless Absolute Value; SIMD Predicates; SIMD Masking; SIMD Mask Registers; Nested SIMD Predicates; SIMD Shuffles; SIMD Unpacks; Horizontal Operations; SIMD Gather; SIMD Transpose.

The step lists in this skill (for example the SIMD conversion steps) are this bundle's own wording. They are not a summary of the paid lessons with similar titles.

## What was verified in this bundle's environment

- `assets/chains.c` and `assets/simd_patterns.c` compile with GCC 13 and Clang 18 at `-O2` and pass their own checks on an AVX2-capable Intel Xeon virtual machine.
- The sample timings quoted in the skill come from one run on that machine. They illustrate the pattern; they are not general constants.
- Clang 18 reports for a float sum loop that it cannot prove reordering floating-point operations is safe, and emits an unrolled loop in which every add still uses one register (one chain).
- llvm-mca 18 simulating the one-chain loop for Skylake reports 4 cycles per iteration and IPC 1.00.
- Counter ticks are not core cycles. On that machine the one-chain loop measured about 1.07 ticks per element, although a floating-point add takes more than one core cycle. The likely explanation (an inference, not measured) is that the core's clock ran faster than the counter's fixed rate.

## Blow and Hotz

- Blow: struct-of-arrays support in Jai and data-oriented defaults (2014 to 2015 talks; not re-verified in the 2026 pass).
- tinygrad: speed claims must be benchmarked; simplicity outweighs marginal speed (README).

## Limits

- Micro-architecture details differ between vendors and generations. Every number must be checked for the target.
- Hand-written intrinsics are less portable and harder to review than scalar code. Keep a scalar reference and tests.
- Models (uops.info tables, llvm-mca) omit cache misses, mispredictions and frequency changes.
- The Clean Code and five-multiplier figures come from specific small programs on specific machines.

## Sources (raw URLs)

- Course table of contents: https://www.computerenhance.com/p/table-of-contents
- Python Revisited (prologue; paid): https://www.computerenhance.com/p/python-revisited
- Clean Code post: https://www.computerenhance.com/p/clean-code-horrible-performance
- X post on page faults: https://x.com/cmuratori/status/1701813045796933873
- X post on merging code paths: https://x.com/cmuratori/status/1925981691140505694
- Course code repository: https://github.com/cmuratori/computer_enhance
- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
