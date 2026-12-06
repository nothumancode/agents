# Commands for inspecting generated code

General engineering knowledge `[GE]`. Commands marked (verified) were run when this bundle was built on Linux x86-64 with GCC 13, Clang 18, rustc 1.97, Go 1.24, Python 3.13 and Node 22. Others are standard but were not run here. Flags change; check `--help`.

Contents: C and C++ · Rust · Go · Swift · JavaScript · Python · Whole-program tools · Static analysis of a loop

## C and C++ (GCC, Clang)

| Goal | Command |
|---|---|
| Assembly file | `cc -O2 -S -o out.s file.c` (verified) |
| Intel syntax | add `-masm=intel` (verified with GCC) |
| Annotated with source | `cc -O2 -g -c file.c && objdump -d -S --no-show-raw-insn file.o` (verified) |
| One function from a binary | `objdump -d --disassemble=function_name prog` |
| Target a CPU | `-march=skylake`, `-march=x86-64-v3`, `-march=native` |
| Why not vectorised (GCC) | `-fopt-info-vec-missed` (verified); `-fopt-info-vec` for successes |
| Why not vectorised (Clang) | `-Rpass-missed=loop-vectorize -Rpass-analysis=loop-vectorize` (verified); `-Rpass=loop-vectorize` for successes |
| What was inlined (GCC) | `-fopt-info-inline` |
| Keep a function separate | `__attribute__((noinline))` |

MSVC: `cl /O2 /FAs file.c` writes a listing with source; `/Qvec-report:2` reports vectorisation; `__declspec(noinline)`.

## Rust

| Goal | Command |
|---|---|
| Assembly for one file | `rustc -O --crate-type lib --emit asm file.rs` (verified) |
| In a Cargo project | `cargo rustc --release -- --emit asm` (output under `target/release/deps/*.s`) |
| One function, demangled | `cargo asm crate::path::function` with the `cargo-show-asm` tool |
| Target a CPU | `-C target-cpu=native` or `RUSTFLAGS="-C target-cpu=x86-64-v3"` |
| Keep a function separate | `#[inline(never)]` |
| Symbols to search for | `panic_bounds_check` (bounds check), `__rust_alloc` (allocation), `call *N(%reg)` (trait-object call) |

Always inspect release builds. Debug builds keep every check and inline nothing.

## Go

| Goal | Command |
|---|---|
| Compiler listing | `go build -gcflags=-S ./...` (verified; Go's own assembler syntax) |
| Disassemble a function | `go tool objdump -s 'main.Total' binary` (verified) |
| Inlining and escape decisions | `go build -gcflags=-m` (verified); `-gcflags=-m=2` for reasons |
| Remaining bounds checks | `go build -gcflags=-d=ssa/check_bce/debug=1` (verified) |
| Keep a function separate | `//go:noinline` directly above the function |
| Symbols to search for | `runtime.panicIndex` (bounds check), `runtime.newobject`, `runtime.mallocgc`, `runtime.growslice`, `runtime.convT...` (allocation), `CALL` through a register (interface call) |

## Swift

| Goal | Command |
|---|---|
| Assembly | `swiftc -O -emit-assembly file.swift` |
| Intermediate form (shows retain/release and dispatch) | `swiftc -O -emit-sil file.swift` |
| Keep a function separate | `@inline(never)` |
| Symbols to search for | `swift_allocObject` (allocation), `swift_retain`, `swift_release` (reference counting), witness-table calls (protocol dispatch) |

Not run when this bundle was built.

## JavaScript (V8: Node, Chrome)

| Goal | Command |
|---|---|
| Optimisation and de-optimisation events | `node --trace-opt --trace-deopt script.js` (flags verified present in Node 22) |
| Bytecode | `node --print-bytecode --print-bytecode-filter=name script.js` (flags verified present) |
| CPU profile | `node --cpu-prof script.js`, then open the file in Chrome DevTools |

Read the de-optimisation reasons. A function that keeps being de-optimised is receiving values of changing type or shape.

## Python

| Goal | Command |
|---|---|
| Bytecode of a file | `python3 -m dis file.py` |
| Bytecode of a function | `import dis; dis.dis(function)` (verified) |

Example (Python 3.13) for `for x in xs: t += x*x`: the loop body is `FOR_ITER`, a load, `BINARY_OP (*)`, `BINARY_OP (+=)`, a store and `JUMP_BACKWARD`. Each is interpreter work per element.

## Whole-program tools

| Tool | Use |
|---|---|
| `perf record -g ./prog`; `perf report`; `perf annotate` | Sampled hot functions and hot instructions (Linux) |
| `perf stat -e cycles,instructions,branches,branch-misses,cache-misses ./prog` | Instructions per cycle, misprediction and miss counts |
| Instruments (macOS), VTune (Intel), AMD uProf | Equivalent sampling profilers |
| Compiler Explorer (godbolt.org) | Compare compilers, versions and flags side by side |

## Static analysis of a loop

```
llvm-mca -mcpu=skylake -iterations=1000 loop.s
llvm-mca -mcpu=skylake -iterations=1000 -bottleneck-analysis loop.s
```

(verified with llvm-mca 18). Mark the region in the assembly with `# LLVM-MCA-BEGIN name` and `# LLVM-MCA-END`. The report gives total cycles, instructions per cycle, and whether data dependencies or port pressure limit the loop. It assumes cache hits and perfect branch prediction.
