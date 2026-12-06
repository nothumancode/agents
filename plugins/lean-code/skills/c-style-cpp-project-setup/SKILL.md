---
name: c-style-cpp-project-setup
description: Sets up and structures a C or C-style C++ project the way Casey Muratori's public code is built, with a single translation unit (unity build), one short build script instead of a build system, a small base layer, debug and release switches, plain structs and static functions, and a restrained C++ feature subset. Use when starting a native C or C++ program, tool, game or library; when a build is slow or its build system is more complex than the program; when asked for a "handmade", minimal-dependency or unity-build setup; or when writing C++ in a C-like style. Includes a tested template.
metadata:
  tier: "B (C and C++)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# C-style C++ project setup with a unity build

The setup has four parts: every source file is included into one translation unit; the build is one compiler call per output, kept in a script a person can read in a minute; a small base header defines the handful of types and macros used everywhere; and the code uses a small subset of C++ that compiles fast and is easy to step through in a debugger. Fast full rebuilds make iteration quick, and the absence of a build system removes a whole class of problems.

You are expected to create the files, build them and run the result.

**Priority order.** (1) Explicit instructions and the existing build system and style of the repository. Do not convert an existing project to this layout unless asked. (2) Correctness. (3) The rules below.

**Evidence labels.** `[M]` Muratori, verified in his public repositories or statements. `[M-r]` Muratori, reported through community reproductions of Handmade Hero (official source not public). `[3W]` Muratori, Blow and Hotz agree. `[GE]` general engineering practice, not attributed.

## Template

`assets/template/` is a working project, original to this bundle. It builds with GCC and Clang through `build.sh` (tested). `build.bat` for MSVC is provided and was not run.

```
template/
  build.sh, build.bat        the whole build
  code/
    app_main.cpp             the only file the compiler is given
    app_base.h               types, macros, Assert, buffer
    app_strings.cpp          included by app_main.cpp
    app_colors.cpp           included by app_main.cpp
    app_colors.inl           one list that generates an enum and two tables
```

Copy it, rename the `app_` prefix, and grow it.

## Rules

### Build

1. **One translation unit per output.** The main file `#include`s the other `.cpp` files. The compiler is called on the main file only. `[M]`
2. **One build script.** A `build.sh` or `build.bat` with one compiler call per output. No generated build files, no dependency scanning: every build is a full rebuild. `[M]`
3. **Two configurations from the same script:** debug (no optimisation, slow checks on) and release (optimised, checks off). Keep both building at all times. `[M]`
4. **Compile-time switches are plain defines** set on the command line: an "internal" switch for developer-only features and a "slow" switch for expensive checks. `[M-r]`
5. **Warnings high and treated as errors,** with a short, explicit list of disabled warnings. `[M-r]`
6. **Exceptions and run-time type information off.** `[M-r]`
7. **Dependencies near zero.** Each library added is a build step, a failure mode and code you cannot step through as easily. `[3W]`

### Code layout

8. **Every function is `static`** (internal linkage). In a single translation unit nothing needs external linkage except the entry point and deliberate exports. `[M]`
9. **Include order is dependency order.** A file may use anything included before it. No header guards are needed for files included exactly once; no forward-declaration headers. `[M]`
10. **A small base header** defines fixed-width type names, `ArrayCount`, size helpers, min and max, `Assert`, and a pointer-plus-count buffer. `[M]`
11. **Globals are few, `static`, and carry a `Global` prefix** so they are visible at the point of use. `[M]`
12. **Generated tables come from one list** (an `.inl` file of macro rows included several times), so an enum, its names and its data cannot drift apart. `[M]`

### Style inside functions

13. **Zero-initialise a result at the top, fill it on success, return it at the bottom.** A zero result means "nothing"; callers need no separate error path for the common case. `[M]` (observed practice)
14. **Plain structs and free functions.** No access specifiers, no member functions by default. `[M]`
15. **Buffers and strings are pointer plus count,** not null-terminated. `[M]`
16. **Assert invariants.** In debug the assertion stops in the debugger at the failing line; in release it compiles away. `[M]`
17. **Comments explain decisions.** A tagged note (`NOTE(name):`, `TODO(name):`) above a function or block records why, the contract and the caveats. `[M]`
18. **Long functions are acceptable** when the steps run once, in order. Split when a piece is reused. `[M]`

### C++ feature subset

| Use | Evidence |
|---|---|
| Function overloading; operator overloading for maths types | Stated by him (2014 forum post; interview) and seen in code |
| Default arguments, sparingly | Seen in code |
| `= {}` zero initialisation; `static_assert`; enums with an underlying type | Seen in code |
| One constructor/destructor pair, for a scoped timing block | Seen in code |
| Designated initialisers (C99; C++20) | Seen in his C code |

| Not seen in the files read; avoid by default in this style | Note |
|---|---|
| Templates | A community FAQ reports he avoids them for compile time and debugging; no primary statement found |
| Class hierarchies, virtual functions, access specifiers | He has asked what a formal object adds over a struct plus functions (2015 forum post) |
| Standard library containers and strings, `new`/`delete`, exceptions, RTTI | Not seen |
| References, lambdas, namespaces | Not seen; no primary statement found |

This is a description of one consistent style, not a ranking of language features. No primary statement was found on `const`, `auto` or references. Do not present the "avoid" column as his stated rule except where the evidence column says so.

## Compiler flags

| Purpose | MSVC | GCC / Clang |
|---|---|---|
| No optimisation / optimise | `-Od` / `-O2` | `-O0` / `-O2` |
| Debug information | `-Z7` | `-g` |
| Warnings as errors | `-W4 -WX` | `-Wall -Wextra -Werror` |
| Selected warnings off | `-wd4100 -wd4189 -wd4201 -wd4505` | `-Wno-unused-function -Wno-unused-parameter` |
| No exceptions | `-EHa-` | `-fno-exceptions` |
| No RTTI | `-GR-` | `-fno-rtti` |
| Intrinsics | `-Oi` | default |
| Full paths in diagnostics | `-FC` | default |
| Static runtime | `-MTd` / `-MT` | not needed |
| Linker | `-incremental:no -opt:ref` | default |

MSVC flags are as reported for Handmade Hero and as read in refterm's build script. refterm additionally builds without the C runtime (`/GS- /Gs999999`, its own `memset`/`memcpy`); treat that as an advanced option, not a default. Handmade Hero is reported to use `-fp:fast`; it changes floating-point semantics, so enable it only as a deliberate choice.

## Procedure

1. Copy `assets/template/`. Rename the prefix. Run `./build.sh` (or `build.bat`) and the two binaries to confirm the toolchain.
2. Add code as new `.cpp` files and `#include` them from the main file, in dependency order.
3. Keep OS-specific calls in one platform file per operating system. The rest of the code calls your own functions.
4. Add an output (a tool, a test program, a shared library) by adding one compiler line to the script.
5. Time the full rebuild as the project grows. If it passes a few seconds, find out why before adding build machinery: usually a heavy header.
6. Keep debug and release both building and both run.

## Naming convention observed in his code

| Thing | Form | Example |
|---|---|---|
| Types | `snake_case` | `repetition_tester`, `glyph_table` |
| Functions, variables, fields | `PascalCase` | `NewTestWave`, `TargetProcessedByteCount` |
| Enum values | `Prefix_Value`, with a count terminator | `TestMode_Uninitialized`, `Token_count` |
| Globals | `Global` prefix | `GlobalProfiler` |
| Fixed-width types | short aliases | `u8 u32 u64 b32 f32 f64` |

The naming is his habit, not what makes the approach work. In a project with its own naming rules, keep the structure and use the project's names. More detail is in `references/conventions.md`.

## When not to apply

- An existing project with a working build system: leave it.
- Large multi-team codebases that depend on isolated, incremental and distributed builds.
- Libraries distributed for others to build: provide what their ecosystems expect (for example a CMake target), possibly alongside the script.
- Projects that must use libraries built around exceptions, templates or the standard containers at their boundary: use those at the boundary and keep this style inside.
- Name collisions: `static` functions with the same name in two included files now collide. Use a per-file prefix.

## Self-check before finishing

- The build script builds debug and release, and both run.
- The compiler is invoked on one file per output.
- No function has external linkage without a reason.
- Warnings are errors and the disabled list is short.
- No dependency was added without a stated reason.
- The full rebuild time is stated.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `assets/template/`: the working project.
- `references/conventions.md`: file-level observations from his repositories, with what was verified and what was reported.
- `references/evidence.md`: sources, counter-arguments and limits.
