---
name: reading-compiler-output
description: Inspects what the compiler or runtime actually generated for a hot function (x86-64 assembly for C, C++, Rust, Go and Swift; optimisation traces for JavaScript; bytecode for Python) and recognises the patterns that explain slowness, such as non-inlined calls, indirect dispatch, missed vectorisation, bounds checks, heap allocation, reference counting and reloads from aliasing. Use whenever a hot loop is slower than expected, when verifying that an optimisation took effect, when someone says "the compiler will optimise it", when checking that a benchmark was not optimised away, or before and after hand-tuning native code.
metadata:
  tier: "B (native code first; notes for JavaScript and Python)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Reading compiler output

Source code states what should be computed. The generated code states what the machine will do. For a hot loop the two can differ by an order of magnitude, and the difference is invisible in the source: a function that was not inlined, a check repeated every iteration, a value reloaded from memory because two pointers might overlap, a loop left scalar because reordering was not allowed. Looking takes a minute and replaces guessing.

You do not need to read assembly fluently. You need to find the loop and recognise about ten patterns.

You are expected to produce the output, read it, and act on what it shows.

**Priority order.** (1) Explicit instructions from the user or repository (compiler flags, supported targets). (2) Correctness. (3) The rules below.

**Evidence labels.** `[M]` Muratori (course structure and practice). `[GE]` general engineering knowledge. Commands marked "verified" were run when this bundle was built (GCC 13, Clang 18, rustc 1.97, Go 1.24, Python 3.13, Node 22, on Linux x86-64). Flags change between versions; check the tool's help.

## Procedure

1. **Build the way production builds.** Same optimisation level and flags. Debug builds tell you nothing.
2. **Isolate the function.** Keep it from being inlined into its caller so it appears under its own name (`__attribute__((noinline))`, `#[inline(never)]`, `//go:noinline`, `@inline(never)`). Remove the marker afterwards.
3. **Get the output** with the command for your toolchain (table below; details in `references/commands.md`).
4. **Find the hot loop.** Look for the backward jump: a label, a body, and a conditional jump back to the label. With `perf annotate` or a profiler, the hot instructions are marked for you.
5. **Scan the loop body for the patterns** in the next section.
6. **Ask the compiler why** when vectorisation or inlining did not happen (report flags in `references/commands.md`).
7. **Change one thing, regenerate, compare.** Then measure. The assembly shows what changed; only the benchmark shows whether it matters.

## Getting the output

| Toolchain | Command |
|---|---|
| GCC / Clang | `cc -O2 -S -o out.s file.c` (add `-masm=intel` for Intel syntax); or `objdump -d -S --no-show-raw-insn file.o` for source interleaved (build with `-g`) |
| MSVC | `cl /O2 /FAs file.c` |
| Rust | `rustc -O --emit asm file.rs`, `cargo rustc --release -- --emit asm`, or the `cargo-show-asm` tool |
| Go | `go build -gcflags=-S` (compiler listing), `go tool objdump -s 'pkg.Func' binary`; `go build -gcflags=-m` for inlining and escape decisions |
| Swift | `swiftc -O -emit-assembly file.swift` |
| Any, running binary | `perf record ./prog` then `perf annotate` (Linux) |
| JavaScript (V8) | `node --trace-opt --trace-deopt script.js` |
| Python | `python3 -m dis file.py` or `dis.dis(function)` |
| Quick experiments | Compiler Explorer (godbolt.org) |

## Patterns in a hot loop

AT&T syntax (GCC and Clang default): source operand first, `%` on registers. Intel syntax: destination first.

| What you see | What it means | What to do |
|---|---|---|
| `call name` inside the loop | A function was not inlined. Maths functions (`call sinf@PLT`), functions from other translation units, and functions too large for the inliner are typical | Make the definition visible; mark small helpers `static`/`inline`; use link-time optimisation; hoist the call if its inputs do not change |
| `call *%rax`, `call *(%rax)`, `call *24(%rax)`; Go `CALL CX` | Indirect call: virtual method, function pointer, trait object, interface method | Move the dispatch outside the loop; switch on a tag; use static dispatch (generics, concrete types) |
| `addss`, `mulss`, `addsd` (scalar single/double) where the loop is simple arithmetic over arrays | Not vectorised | Check the compiler's reason; restructure (no early exit, no aliasing, independent iterations); for float reductions use explicit accumulators or intrinsics |
| `addps`, `mulps`, `vaddps ... %ymm` (packed) | Vectorised: `xmm` 128-bit, `ymm` 256-bit, `zmm` 512-bit | Check the width matches the target you intended |
| Unrolled loop where every operation uses the same register (`addss ..., %xmm0` eight times) | Unrolled but still one dependency chain | Use several accumulators |
| The same memory operand loaded every iteration (`mulss (%rcx), %xmm0`), or a store immediately reloaded | The compiler could not prove two pointers do not overlap, or the value lives in a global or behind a pointer | `restrict`; copy into a local before the loop |
| Compare-and-jump to a panic or trap per element. Rust: `panic_bounds_check`. Go: `runtime.panicIndex`. Swift: trap instructions | Bounds check not eliminated | Iterate with iterators or ranges over the slice; slice once to the needed length before the loop; in Go, add an early access to the last index used |
| Allocation calls. C/C++: `malloc`, `operator new`. Rust: `__rust_alloc`. Go: `runtime.newobject`, `runtime.mallocgc`, `runtime.growslice`, `runtime.convT...`. Swift: `swift_allocObject` | Heap allocation in the loop | Hoist; reuse a buffer; keep values on the stack; avoid boxing into interfaces |
| Swift `swift_retain`/`swift_release`; C++ `lock`-prefixed increments around `shared_ptr` | Reference counting per iteration | Use value types or borrow for the duration of the loop |
| `div`, `idiv`, `divss`, `sqrtss` in the loop | Slow instructions | Hoist invariant divisors; multiply by a reciprocal where allowed |
| `cvtsi2ss`, `cvtss2sd` and similar every iteration | Type conversions | Keep one numeric type through the loop |
| Many conditional jumps on loaded data | Possible mispredictions | Check `perf stat` branch-misses; make it branchless if data is unpredictable |
| The loop is missing, or the function returns a constant | The work was optimised away | The benchmark is invalid: use the result, feed run-time input |

Verified examples of several rows, with the exact output seen, are in `references/patterns.md`.

## Asking the compiler why

| Question | Flag |
|---|---|
| Why was this loop not vectorised? (GCC) | `-fopt-info-vec-missed` (verified) |
| Why was this loop not vectorised? (Clang) | `-Rpass-missed=loop-vectorize -Rpass-analysis=loop-vectorize` (verified) |
| Same (MSVC) | `/Qvec-report:2` |
| What was inlined, what escapes to the heap? (Go) | `-gcflags=-m`, more detail with `-m=2` (verified) |
| Where do bounds checks remain? (Go) | `-gcflags=-d=ssa/check_bce/debug=1` (verified) |
| What got optimised and de-optimised? (V8) | `--trace-opt --trace-deopt` (flags verified present) |

Note on GCC: at `-O2` recent versions vectorise only when it is very cheap; a simple loop can stay scalar at `-O2` and vectorise at `-O3`. Check the level the project actually uses.

## JavaScript and Python

- V8: a function that is optimised and then de-optimised repeatedly appears in `--trace-deopt` output with a reason (for example a value of an unexpected type, or an object with an unexpected shape). Fix the source of the type change. Reading generated machine code is rarely needed.
- CPython: `dis` shows bytecode. Each bytecode in a loop is interpreter work. Fewer bytecodes per element, or moving the loop into a built-in or a vectorised library, is the lever. Attribute and global lookups appear as separate instructions.

## Checking a benchmark is real

1. Find the function being measured in the output of the benchmark binary.
2. Confirm the loop exists and contains the expected arithmetic.
3. If it has been folded to a constant or removed, pass inputs that are unknown at compile time and consume the result (print it, or use the language's keep-alive function). `[M]` `[GE]`

## When not to apply

- Cold code: do not inspect it.
- The slowness is I/O, locking or algorithmic complexity: a profiler answers that faster.
- You cannot build with production flags: results would mislead.

## Self-check before finishing

- The output came from an optimised build with the project's real flags.
- The hot loop was located (backward jump or profiler annotation).
- Each pattern found is recorded with the instruction that shows it.
- After a change, the output was regenerated and the benchmark re-run.
- Any no-inline marker added for inspection was removed.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/commands.md`: commands per toolchain, with options and what the output looks like.
- `references/patterns.md`: before/after examples with real output from GCC, Clang, rustc and Go, plus a minimal guide to x86-64 assembly.
- `references/evidence.md`: sources and limits.
