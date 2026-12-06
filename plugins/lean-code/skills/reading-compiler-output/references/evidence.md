# Reading compiler output: evidence and limits

Research date: 5 December 2026.

## What comes from Muratori

| Claim | Strength | Source |
|---|---|---|
| Reading assembly is taught first in his course, using 8086 decoding and simulation as the teaching device, before profiling and optimisation | Course structure (titles verified from the free table of contents) | Performance-Aware Programming, part 1 |
| Lessons on inspecting loop assembly, identifying non-inlined maths functions, preventing dead-code elimination in tests, and reading CPU diagrams | Lesson titles verified; content is mostly paid and not reproduced | Parts 3 to 5 |
| Experiments by linking small hand-written assembly routines directly into a test program | Lesson title verified; the repository contains assembly files | Part 3; computer_enhance |
| The main cost of dynamic dispatch is that code paths cannot be merged (inlined, vectorised, simplified) | Primary (X, 2025-05-23) | X post |
| Stale debug information and byte positions versus line numbers as tooling concerns | Post titles verified | Computer, Enhance! tech notes |

## What was verified when this bundle was built

All outputs quoted in `patterns.md` were produced by running the stated compilers on the stated source. They show:

- GCC 13 `-O2`: a library maths call left in a loop; an indirect call through a function pointer; a per-iteration reload removed by `restrict`; no vectorisation of a simple loop at `-O2`.
- Clang 18: an unrolled float reduction that keeps a single dependency chain, with the vectoriser's stated reason.
- rustc 1.97: `panic_bounds_check`, `__rust_alloc`, a vtable call, a scalar float sum and a vectorised integer sum.
- Go 1.24: `runtime.panicIndex`, `runtime.newobject`, `runtime.convT32`, an interface call through a register, escape-analysis and bounds-check reports.

## Other sources

The pattern list and commands are general engineering knowledge. No statement by Jonathan Blow or George Hotz specific to reading compiler output was found in the research; tinygrad exposes generated kernels and code through debug levels (`DEBUG=3`, `DEBUG=4`), which is the same habit applied to its own compiler.

## Limits

- Assembly shows what will execute, not how long it takes. Caches, branch prediction and memory bandwidth are invisible in a listing. Always measure.
- Output depends on compiler version, flags and target CPU. A pattern absent on one toolchain may appear on another.
- Symbol names for runtime functions change between language versions.
- Swift and MSVC commands were not run.

## Sources (raw URLs)

- Course table of contents: https://www.computerenhance.com/p/table-of-contents
- Course code repository: https://github.com/cmuratori/computer_enhance
- X post on merging code paths: https://x.com/cmuratori/status/1925981691140505694
- tinygrad README (debug levels): https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
