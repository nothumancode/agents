# Lean Code

Engineering skills for coding agents: write the concrete case first, avoid needless work, measure before claiming speed, and keep code and dependencies small. 17 standalone skills for design, review, performance and native C/C++ work.

Version 1.0.0. Built from research dated 5 December 2026; see `docs/REPORT.md` and `docs/SOURCES.md`.

## Install

- **Claude Code:** `claude plugin install lean-code --marketplace nothumancode/agents`.
- **Codex:** `codex plugin marketplace add nothumancode/agents`, then `codex plugin add lean-code@nothumancode`.
- **A single skill, in any agent:** `gh skill install nothumancode/agents <skill>`.

The [repository README](../../README.md) also covers claude.ai, Claude desktop, Cowork and ChatGPT.

This folder holds a Claude manifest (`.claude-plugin/plugin.json`), a Codex manifest (`.codex-plugin/plugin.json`) and a portable manifest (`plugin.json`), all over one shared `skills/` folder.

## Skills

No skill refers to another. Each has its own evidence file and a "when not to apply" section.

### Any language

| Skill | What it does |
|---|---|
| `concrete-first-design` | Designs and refactors code by writing the concrete case first and extracting an abstraction only after two real uses exist (Casey Muratori's "semantic compression"). |
| `non-pessimized-code` | Writes code that does only the work the task requires, so it is fast by default without tuning (Casey Muratori's "non-pessimisation"). |
| `data-first-variants` | Models "one of several kinds" as plain tagged data with a switch or match, and uses lookup tables and contiguous arrays instead of class hierarchies and virtual dispatch. |
| `lifetime-memory` | Plans memory by lifetime (permanent, session, request or frame, scratch) so that data created together is released together, instead of allocating and freeing object by object. |
| `dependency-and-size-budget` | Keeps a codebase small and its dependency list short by applying an explicit decision procedure before adding any package, framework, layer or large block of code, and by tracking code size with a comment-aware counter. |
| `performance-measurement` | Measures code speed correctly before and after any change, using a ceiling estimate, a repetition test that keeps the minimum, throughput units and a same-machine baseline. |
| `performance-claim-review` | Judges performance claims and decides whether performance matters for a given piece of code. |
| `api-design-review` | Designs and evaluates library, module and component APIs using Casey Muratori's five criteria (granularity, redundancy, coupling, retention, flow control) and his checklist, starting from usage code. |
| `simplicity-code-review` | Reviews a diff, pull request, file or generated code for needless complexity, speculative abstraction, wasted work, weakened tests and unverified claims, and produces ranked findings with concrete fixes. |
| `regression-safety` | Chooses and builds the right safety net for a change (regression test, replay or golden comparison, differential test, property test, fuzzing, assertions) and forbids making tests pass by weakening them. |

### Native code

| Skill | What it does |
|---|---|
| `c-arena-allocators` | Implements and applies arena (bump) allocators in C and C-style C++, with lifetime grouping, temporary scopes, virtual-memory backing and sanitiser support, replacing per-object malloc/free and new/delete. |
| `c-style-cpp-project-setup` | Sets up and structures a C or C-style C++ project the way Casey Muratori's public code is built, with a single translation unit (unity build), one short build script instead of a build system, a small base layer, debug and release switches, plain structs and static functions, and a restrained C++ feature subset. |
| `platform-layer-hot-reload` | Structures a native program as a thin platform layer plus an application that is a function of memory and input, which enables hot code reloading, deterministic input recording and replay, looped live editing and easy porting. |
| `x64-cpu-optimization` | Optimises a measured hot loop in C, C++ or other native code on x86-64 by estimating its hardware ceiling and then working through waste removal, data layout, dependency chains, SIMD, cache behaviour and threads. |
| `rdtsc-profiler-repetition-tester` | Adds cycle-level timing to C and C++ programs with a time-stamp-counter instrumentation profiler (nested and recursive blocks, exclusive and inclusive time, throughput) and a repetition tester (minimum of many runs, page-fault counts, GB/s). |
| `reading-compiler-output` | Inspects what the compiler or runtime actually generated for a hot function (x86-64 assembly for C, C++, Rust, Go and Swift; optimisation traces for JavaScript; bytecode for Python) and recognises the patterns that explain slowness, such as non-inlined calls, indirect dispatch, missed vectorisation, bounds checks, heap allocation, reference counting and reloads from aliasing. |
| `immediate-mode-ui` | Builds user interfaces in immediate mode, where the UI is declared by plain function calls every frame, widgets return their interaction result directly, and the library retains only "hot" and "active" IDs instead of a widget tree. |

## Tested and not tested

- Code assets and examples were compiled and run on Linux x86-64 (GCC, Clang, rustc, Go, Python, Node with TypeScript).
- Swift examples and Windows or MSVC code paths were not compiled.
- Skill descriptions were not evaluated against trigger prompts.
