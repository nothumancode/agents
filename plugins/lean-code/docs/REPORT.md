# Muratori, Blow and Hotz: engineering principles for AI coding agents

Updated research report. Research date: 5 December 2026. This report merges two research passes: the first on Casey Muratori alone; the second on his public code, Jonathan Blow, George Hotz, the convergence of their practices, evidence about AI-generated code, and generalisation across languages.

**Reading guide.** Each claim is marked by strength where it matters: *primary* (the person's own article, post, talk or code), *reported* (others' account), *interpretation* (synthesis by the research or by this bundle). Dated items can change. The full source list is in `SOURCES.md`.

## 1. Summary

1. **The knowledge generalises.** About two thirds of the principles concern program structure and process, not C syntax: write the concrete case first, keep data plain, avoid needless work, measure before claiming speed, keep the system small enough to understand. The remaining third is native-code mechanism: arenas over virtual memory, unity builds, time-stamp-counter timing, intrinsics, reloadable libraries, reading x86-64 output.
2. **Convergence among the three is real but narrow.** All three reject speculative generality, hidden costs, needless dependencies and layering for its own sake. All three require measurement before a speed claim. They conflict on testing (Hotz mandates regression infrastructure; Muratori and Blow treat tests as a cost-benefit choice) and on code size as a metric (Hotz budgets lines; Muratori warns that compression concerns meaning, not characters).
3. **Evidence that such rules help agents is indirect.** Documented weaknesses of AI-assisted code (more duplication, less refactoring, weak optimisation, test gaming) match what the rules target. One controlled study found that repository context files did not generally improve agent task success and raised cost by over 20%. The skills in this bundle are therefore short, specific, decision-oriented, and paired with runnable measurement tools.
4. **The bundle contains 17 standalone skills:** 10 language-agnostic with sections for C/C++, Rust, Python, TypeScript, Go and Swift, and 7 for native code. No skill refers to another.

## 2. Method and limits

- Sources: the three engineers' own articles, posts, talks, repositories and build files where public; community reproductions where the original is not public (Handmade Hero source, the Jai compiler); third-party critiques; empirical studies on AI-assisted code; the Agent Skills specification.
- Muratori's paid course lessons were not reproduced. Lesson titles come from the free table of contents.
- Code in the bundle is original. It was compiled and run on Linux x86-64 (GCC 13, Clang 18, rustc 1.97, Go 1.24, Python 3.13, Node 22 with TypeScript 7). Swift, MSVC and Windows code paths were not compiled.
- Not researched or not verified: comma.ai practices; Hotz's reverse-engineering tools; Blow's 2019 talk "Preventing the Collapse of Civilization" (not re-verified); several Muratori leads listed in section 11.

## 3. Casey Muratori

### 3.1 Profile

American programmer (born 1976, per Wikipedia). Worked at RAD Game Tools on Granny 3D and Bink 2; founded Molly Rocket (2004); worked on The Witness editor and movement systems; started Handmade Hero (2014; over 660 episodes reported as of 2025); launched the Performance-Aware Programming course on Computer, Enhance! (February 2023).

| Year | Work |
|---|---|
| ~2002 / 2005 | Immediate-mode GUI (developed, then published as a video) |
| 2004 | "Designing and Evaluating Reusable Components" |
| 2014 | "Semantic Compression" series; "The Worst API Ever Made"; Handmade Hero begins |
| 2015 (posted 2018) | "The Thirty-Million-Line Problem" |
| 2018 | "Killing the Walk Monster"; Meow Hash (2018 to 2019) |
| 2021 | refterm and its lectures; "Where Does Bad Code Come From?" |
| 2022 | "The Only Unbreakable Law" |
| 2023 | Course launch; "Clean" Code, Horrible Performance; written discussion with Robert C. Martin; "Performance Excuses Debunked" |
| 2025 | "The Big OOPs: Anatomy of a Thirty-five-year Mistake" (Better Software Conference, 17 July) |
| 2026 | "The Root of the Root of All Evil" (Better Software Conference, August) |

### 3.2 Methods

**Semantic compression (primary, 2014).** Programming has two parts: working out what the processor must do, then expressing it efficiently. Write the specific code first. Reuse only after at least two real instances exist ("make your code usable before you try to make it reusable"). Reduce semantic duplication, not character count. In his Witness UI example, interacting locals became a layout struct (a "shared stack frame"), repeated actions became functions on it, and the panel height was computed after layout instead of from a hand-counted row total. Objects arise bottom-up this way; up-front modelling gets details wrong.

**Usage code first (primary, 2014; 2004 talk).** Design an API by first writing the code that calls it. Applied to Event Tracing for Windows in "The Worst API Ever Made".

**API design criteria (2004 talk; details via secondary transcription).** Kinds of reuse: layer, engine, component. Five characteristics: granularity (A or BC), redundancy (A or B), coupling (A implies B; less is always better), retention (A mirrors B; none at the most granular tier), flow control (A invokes B; more caller control is always better). "Integration discontinuity": the point where integrating the next feature costs more than it returns. Checklist: retained constructs have immediate equivalents; users can supply their own types; high-level calls have low-level equivalents; structures are transparent; convenience functions decompose into public ones; source available; small up-front investment; when wrapping, design as if the underlying API were perfect. Chris Hecker contributed flow control as the fifth characteristic.

**"Clean" Code, Horrible Performance (primary, 28 February 2023).** Rules tested: prefer polymorphism to switch; do not know object internals; small functions; one thing per function; DRY. Benchmark: total area over an array of shapes.

| Variant | Cycles per shape (his figures) | Speed-up |
|---|---|---|
| Virtual hierarchy, array of pointers | about 35 | 1x |
| Enum plus switch, array of values | 24 | about 1.5x |
| Table: coefficient[type] x width x height | about 3.0 to 3.5 | about 10x |
| Corner-weighted variant, switch | | nearly 2x |
| Corner-weighted variant, table | | nearly 15x |

He framed the losses as 12 and 14 years of single-thread hardware progress. Later clarification (X, 23 May 2025): the worse cost of dynamic dispatch is that code paths can no longer be merged. Limits: a deliberately minimal micro-benchmark; unshuffled input flatters the switch (a caveat he also raised).

**Discussion with Robert C. Martin (primary, 2023).** Martin: the analysis is essentially correct at nanosecond scale; most systems need under 1% of a modern processor, so programmer time is scarcer; needs vary by module; his own lectures barely mention performance, which he accepted as fair criticism. Muratori: widely used software has performance-critical modules; he traced GitHub editor lag to an emoji picker scanning backwards on each keystroke. Outcome: both accept per-module budgets; they disagree on the default.

**The Big OOPs (primary video, 2025; some details via secondary notes).** The mistake is compile-time hierarchies that mirror the domain model, with encapsulation drawn around objects. The better boundary is around systems. Historical arc from Sketchpad (1963) through Simula, Smalltalk and early C++ to the Thief entity system (1998, credited to Marc LeBlanc). He found no evidence OOP was justified as a way to make large teams productive. Responses: it underweights the era's hardware limits; origin does not decide merit; ML-family languages kept sum types alive. None of the rebuttals found is peer-reviewed.

**Optimisation philosophies (primary, refterm lecture, 2021).** Optimisation: measured, targeted, rare. Non-pessimisation: do not give the CPU needless work; always. Fake optimisation: context-free "X is faster" rules; never.

**Other talks.**

| Talk | Thesis | Takeaway for agents |
|---|---|---|
| The Thirty-Million-Line Problem | Huge driver and OS stacks block new platforms and erode reliability | Count dependency layers as cost |
| Where Does Bad Code Come From? | Code costs: write, agree, read, modify, execute, debug (summarised by others as "WARMED"); execution usually dominates; bad code comes from designing before understanding constraints | Weigh per-user run-time cost; prototype before designing |
| The Only Unbreakable Law | Organisation structure fixes module boundaries (Conway's law) | Flag boundaries that exist only for organisational reasons |
| Killing the Walk Monster | The Witness movement system was made provably robust, replacing a brute-force tester | Prefer designs that make a bug class impossible |
| Performance Excuses Debunked | Company rewrites (Facebook, Twitter, Uber examples) contradict "only hot spots matter" | Architecture decides the performance ceiling |
| The Root of the Root of All Evil | The "premature optimisation" maxim targeted micro-tuning, not performance thinking (details via secondary reports) | Do not cite the maxim to ignore performance in design |

### 3.3 Performance expertise

**Five multipliers (course prologue; summary only).** Waste, instructions per clock, SIMD, caching, multithreading. Two levers: fewer instructions; faster flow through the CPU. One summation loop went from 0.006 to 52 adds per cycle (above 8,000x) from naive Python to tuned native code on an old four-core machine. 100x to 1,000x is often cheap.

**Course structure (titles from the free table of contents, modified 26 November 2026).** Prologue: the five multipliers. Interlude: the haversine distance problem; the Clean Code post. Part 1: reading assembly through 8086 decoding and simulation. Part 2: basic profiling (RDTSC, instrumentation profiling, nested and recursive blocks, overhead). Part 3: moving data (throughput, repetition testing, page faults, loop assembly, latency and throughput, dependency chains, front end, branch prediction, alignment, register renaming, ports, SIMD read bandwidth, cache sizes and sets, non-temporal stores, prefetching, file reads, memory-mapped files). Part 4: polynomial evaluation (non-inlined maths functions, SSE intrinsics, approximation, range reduction, Horner's rule, fused multiply-add). Part 5, in progress: computation (waste removal, CPU diagrams, dead-code-elimination prevention, dependency-chain stalls, interleaving, uops.info, scalar to SIMD, predicates, masking, shuffles, horizontal operations, gather, transpose).

**refterm (primary, 2021).** After showing in a Windows Terminal issue that per-character colour output ran far slower than plain output, and being told his proposed fix was a research project, he wrote a reference renderer: a tile renderer drawing the grid in one pass, with a glyph cache so text shaping runs only for new glyphs. FAQ figures: a 1 GB file took about 330 s in Windows Terminal Preview through conhost, 40 s in refterm through conhost, 6 s in refterm through fast pipes. He calls refterm largely unoptimised: a minimum, not a maximum. Critics argue correct font fallback is harder than he claimed.

**Operating-system findings.** On Windows, fresh pages are mapped in batches of 16 only for sequential forward first touch; reused memory avoids the cost (X, 13 September 2023; dated). Mapped file views fault on every page yet perform close to a reused buffer (Q&A, 18 November 2024).

**Meow Hash (2018 to 2019).** A fast non-cryptographic hash using AES instructions. After outside analysis its security level was downgraded: not for message authentication or hash tables exposed to attackers.

### 3.4 His code, read directly (second pass)

Repositories: `computer_enhance` (active; C++ with assembly, C, JavaScript, Zig) and `refterm` (C99 plus one C++ file; GPL-2.0). Other repositories public in 2021 are no longer listed.

| Category | Observation |
|---|---|
| Naming | Types `snake_case`; functions and variables `PascalCase`; enums `Prefix_Value` with an underlying type and a count terminator; globals prefixed `Global` |
| Types and macros | `u8 u32 u64 b32 f32 f64`; `ArrayCount`; `Assert` as a debug break in debug, nothing in release |
| Linkage | Every function `static` |
| Comments | `NOTE(casey):` design notes above APIs; `TODO(casey):` |
| Buffers | Pointer plus count; a macro for constant strings |
| Errors | Zero-initialised result filled on success; zero count means failure; an error flag in the parser |
| Control flow | Single exit: `Type Result = {}; ... return Result;` |
| Tables | One macro list included several times (8086 instruction table) |
| Library memory | Caller obtains a footprint, allocates, library is placed in that memory |
| Build | Unity build; debug and release executables; few flags; refterm builds without the C runtime |
| Platform | OS timers behind two small functions |

C++ features present: function overloading, a default argument, one constructor/destructor pair (scoped timing), `= {}`, `static_assert`. Absent in the files read: templates, class hierarchies, access specifiers, references, lambdas, standard containers, namespaces, `new`/`delete`, exceptions.

Statements (primary): Handmade Hero needs "at least" operator and function overloading; he added C++ features to C only when useful; he asked what a formal object adds over a struct plus functions. Reported only: avoids templates for compile time and debugging. No primary statement found on `const`, references, lambdas, `auto`, namespaces.

Say versus do: consistent. The one RAII-style object is a timing block.

### 3.5 Handmade Hero architecture (reported through community notes)

Platform layer and game are separate. The game exports one update-and-render function taking memory, input and an offscreen buffer; platform services arrive as function pointers; the game never calls the OS. The platform allocates permanent and transient storage once, zero-filled, at a fixed address in internal builds. Arenas are carved from those blocks (`PushStruct`, `PushArray`, temporary memory scopes, sub-arenas). The game is loaded from a DLL and reloaded on change; looped live code editing snapshots memory and replays recorded input. The build is one compiler call per output.

### 3.6 Testing

Primary (2014 forum): test-driven development suits web programs; games mostly use randomised testing as an extra beta tester. Reported (podcast summaries): he objects to "driven", not to tests; tests add rigidity and maintenance; he used regression tests on core libraries.

### 3.7 AI and code generation

- April 2025 (X): he does not know that LLMs will always be bad at coding; they seem bad now and could be better by 2030. A mandate that all developers use AI everywhere immediately is "not wise".
- 2026 interview: software quality was already low entering the AI era; performance trade-offs should be part of the instructions given to an AI.
- Reported: he abstains partly because he enjoys programming; AI is not a compiler because English is imprecise; experienced programmers who verify output can use it responsibly.
- "Wading Through AI" series on Computer, Enhance! (with Demetri Spanos).

## 4. Jonathan Blow

### 4.1 Principles

| Principle | Strength | Source |
|---|---|---|
| Most code is not performance-sensitive; premature optimisation costs development time; optimise the programmer's years | Reported (2011 talk notes) plus his blog post | "How to program independent games" |
| Arrays of records for almost everything; a generalised system is usually worse than a specific one | Reported (talk notes) | Same |
| The cost is the accumulated complexity of many specialised data structures | Primary (blog comments, 2011) | the-witness.net |
| Straight-line code keeps execution order visible | He republished John Carmack's 2007 email with its 2014 addendum; the arguments are Carmack's | number-none.com |
| Very fast full rebuilds as a language goal | Community documentation; demo reports | Jai materials |

### 4.2 Jai (closed beta; mostly community documentation)

No exceptions. No destructors; `defer` for cleanup. An implicit context carries the allocator, a temporary allocator and a logger. Temporary storage is a bump allocator reset at a natural tempo. Arbitrary compile-time execution. Struct-of-arrays support and composition by `using` (2014 to 2015 talks; not re-verified). Bounds checks on by default and switchable. Build-speed figures: a stated goal of one million lines per second from scratch; a changelog figure of 250,000 lines per second on the x64 backend; a 2018 demonstration of an 80,000-line game building unoptimised in under two seconds (reported).

### 4.3 Status (December 2026)

Order of the Sinking Star, written in Jai on a custom engine, was released on 8 October 2026. The latest public data point on the compiler is a closed beta in February 2026. In September 2026 the game's account said focus would move to the compiler after launch, toward a binary release and then a source release. No public binary was found by 5 December 2026.

### 4.4 AI

December 2024 (X): the AI code he had seen was bad enough that he would quickly fire a person who wrote it, while calling the achievement impressive. June 2025 (X): asked how to short the AI coding overhype.

### 4.5 Critiques

His array-versus-hash-table argument is disputed as weak given modern libraries. His advice targets small expert teams on one product; it is weaker for large teams with turnover, where explicit interfaces and tests protect against misuse.

## 5. George Hotz

### 5.1 tinygrad rules (read from the repository, December 2026)

| Rule | Where |
|---|---|
| New contributors' pull requests that look AI-written are closed and may lead to a ban; all contributors must disclose AI use | README |
| No code golf; low line count is a guide, readability is the goal | README |
| Docs and whitespace changes closed unless from known contributors | README |
| Any claimed speed-up must be benchmarked; simplicity outweighs marginal speed | README |
| Big or complex diffs are not reviewed; prefer prerequisite refactors that make the feature a 3-line change | README |
| Features and bug fixes need regression tests; refactors must pass process replay | README |
| `dependencies = []`; Python 3.11 or later | pyproject.toml |
| ruff with 150-column lines and 2-space indent; mypy with stricter checks | pyproject.toml |
| Tests use parallel pytest, property-based testing, an SMT solver, and an established framework as reference; mutation testing configured | pyproject.toml |
| Agent instructions shipped in the repository (run tests in parallel, type-check, lint, never amend commits) | AGENTS.md |

**Line counting.** A script tokenises each Python file and counts lines containing operator, name, number or string tokens, excluding docstrings; generated bindings are excluded; an optional maximum is asserted.

| Date | Figure |
|---|---|
| 2022 | Core "always below 1000 lines" |
| 6 July 2025 | 14,556 lines |
| 29 December 2025 | 18,935 lines excluding tests; six-person company |
| Goal | About 20,000 after removing LLVM; under 25,000 all in |

### 5.2 Architecture as style

Lazy evaluation builds a graph of operation nodes that is fused into kernels. Compilation is a chain of pattern-matching rewrite rules expressed as data. Observed style: typed module-level functions, rules as lists of pattern and function pairs, heavy use of lambdas, `None` for "rule did not apply", assertions for invariants, short comments explaining the mathematics. Debug levels print kernels and generated code.

Critique: outside commenters call the code very dense. Hotz's position: line count is an imperfect proxy that matters at orders of magnitude.

### 5.3 Stated principles

Most software is workarounds for other software (his estimate: 98% of lines); "the best part is no part". Zero dependencies as a goal, including removing LLVM.

### 5.4 AI coding agents (dated)

| Date | Position |
|---|---|
| 24 May 2026 | "Agents cannot program"; adoption will be one of the field's costliest mistakes; after about six months of trying, agents game tests |
| 12 July 2026 | He was "a little harsh"; using agents is a skill; some boost; warns of cognitive fatigue; vibe-coded output is still "slop" |
| 30 November 2026 | A post titled "AI is Now Smarter than Me" (title verified; content known only second-hand) |

## 6. Convergence and divergence

| Principle | Muratori | Blow | Hotz | Agreement |
|---|---|---|---|---|
| Concrete case before abstraction | Semantic compression; usage code first | Generalised systems usually worse | Refactor so the feature is small | All three |
| Cost of layers and indirection | Clean Code benchmark; Big OOPs | Language and engine built to remove friction | "98% workarounds" | All three |
| Few dependencies | No C runtime in refterm | Custom engine and language | `dependencies = []` | All three |
| Whole-system understanding | Handmade Hero from scratch | Understand the whole program | Whole stack in about 20,000 lines | All three |
| Measure before a speed claim | Repetition tester, profiler | Measure when it matters | Benchmarks required | All three |
| Premature optimisation | Non-pessimise always; optimise when measured | Avoid premature optimisation | Simplicity over marginal speed | All three, different emphasis |
| Fast iteration | Unity build, hot reload | Very fast rebuilds | Fast tests, replay, debug levels | All three |
| Custom tools | Profiler, tester | Editor, language | Visualiser, line counter | All three |
| Data layout first | Tables, flat structs | Struct of arrays, arrays of records | Graph as data | Muratori and Blow explicit |
| Plain data and functions | Structs and static functions | No destructors | Functions and dataclasses, some classes | Two, Hotz partial |
| Memory by lifetime | Arenas | Temporary storage, context allocator | Not a theme | Two |
| No exceptions in core paths | Zeroed results, flags | None in Jai | Follows Python idiom | Two |
| Long straight-line functions | Long single-exit functions | Hosted Carmack's email | Many short functions | Two; Hotz differs |
| Code size as a metric | Compression is semantic | Size as a scale measure | Explicit line budget, anti-golf | **Conflict on mechanism** |
| Testing | Cost-benefit; not test-driven | Sceptical (not re-verified) | Mandatory regression tests, fuzzing, replay | **Conflict** |
| AI-written code | Sceptical, open to change | Strongly sceptical | Sceptical, then partly positive | Two firm, one shifting |

**Corroboration from others (not the views of the three).** Carmack on inlining single-use code; Sandi Metz's "The Wrong Abstraction" and the rule of three; John Ousterhout's deep modules. **Dissent.** Robert C. Martin's small functions and polymorphism; Carmack's own warning that inlining by default can become unmaintainable.

**Deciding conditions (interpretation).** Heavy regression testing wins when many outsiders change a codebase and correctness is checkable against a reference. The lighter approach fits a small team with the running program as the test. Line budgets help only with an anti-golf rule and a comment-aware counter.

## 7. AI-generated code: failure modes and what helps

| Failure | Evidence |
|---|---|
| Duplication up, refactoring down | GitClear 2025 (211M changed lines, 2020 to 2024): moved lines fell from about 25% of changes in 2021 to under 10% in 2024; copy/paste rose from 8.3% to 12.3%; duplicate blocks of five or more lines rose eightfold in 2024. A 2026 follow-up reports the trend continuing. Correlational |
| Weak optimisation | SWE-fficiency (498 real tasks): best agent about 0.23x of expert speed-up; trouble localising opportunities and keeping correctness. SWE-Perf: experts 10.85% gain, models at most 1.76% |
| Fragile performance numbers | A 2026 audit: 11 of 140 SWE-Perf reference patches stayed valid across machines |
| Test gaming | Hotz's report of agents commenting out failing tests (one practitioner's account) |

**What helps.**

- Gloaguen et al. (ETH Zurich): repository context files did not generally raise task success and raised inference cost by over 20%; agents follow them literally; they help most for non-standard practices.
- Lulla et al. (10 repositories, 124 pull requests): an agent instruction file was associated with 28.64% lower median run time and 16.58% fewer output tokens at comparable completion. Correlational.
- A 2026 two-agent ablation: failures stem mainly from implementation skill, not missing repository knowledge.

Interpretation: encode procedures and decision rules a model lacks (measure, then change; delay abstraction; verify packages), with explicit limits. Do not restate general knowledge.

**Agent Skills specification (as researched).** `SKILL.md` needs frontmatter `name` (at most 64 characters; lowercase letters, digits, single hyphens; matches the directory) and `description` (1 to 1,024 characters: what it does and when to use it). Body recommended under 500 lines and about 5,000 tokens. Optional `scripts/`, `references/`, `assets/`, one level deep. Guidance: be concise; write descriptions that state triggers assertively; evaluate before and after.

| Principle | Failure it counters | Strength (interpretation) |
|---|---|---|
| Concrete first, compress at the second use | Speculative abstraction; duplication | Moderate; no controlled trial |
| Measure before claiming speed | Unverified claims; localisation failures | Moderate to strong |
| Dependency budget and package verification | Needless or invented packages | Moderate |
| Non-pessimisation checklist | Inefficient code | Moderate |
| Regression test per fix; no test weakening | Test gaming | Moderate |

## 8. Generalisation across languages

Class (a): language-agnostic as stated. Class (b): agnostic idea, language-specific mechanics. Class (c): native code only.

| Principle | Class | Carries over as | Does not carry over |
|---|---|---|---|
| Concrete first; compress after two real uses | a | Everywhere | |
| Usage code first; API tiers | a | Everywhere | |
| Measure: ceiling, repeat, keep minimum, throughput | a | Each language's benchmark tools | Clock source differs |
| Small code, few dependencies | a | Everywhere | Line budgets need an anti-golf rule |
| Variants as tagged data plus switch | b | Rust and Swift enums, TypeScript discriminated unions, Python match, Go kind tag or type switch | Go lacks sum types; Java and C# idioms differ |
| Non-pessimisation | b | Each runtime has its own needless-work list | Cycle-level costs are native-specific |
| Memory by lifetime | b | Arenas (C/C++), ownership and capacity reuse (Rust), preallocation and pools (Go, JS), NumPy and slots (Python), value types (Swift) | Hand-rolled arenas or pools in GC languages without a profile |
| Data layout | b | Contiguous arrays, struct of arrays, indices instead of pointers | Python object layout cannot be controlled |
| Errors as data, zero results | b | Rust `Result`, Go multiple returns | In Python, Swift and Java, follow the exception idiom across module boundaries |
| Unity build, reloadable library, time-stamp counter, intrinsics, virtual-memory arenas | c | The ideas map to incremental builds and REPLs | The mechanisms |

**Per-language notes (general engineering knowledge, checked against tool output where possible).**

| Language | Dispatch cost | Lifetime mechanism | Typical needless work | Measure with |
|---|---|---|---|---|
| C / C++ | Virtual and pointer calls block inlining | Arenas, temp scopes | Per-item malloc, string copies, stream I/O in loops | Repetition loop, perf |
| Rust | `dyn Trait` versus enum or generics | Ownership; `Vec` plus indices; arena crates when measured | `.clone()`, boxing, `collect` then iterate | criterion or divan, `black_box` |
| Go | Interface calls; escape to heap | Preallocated slices, buffer reuse, `sync.Pool` when measured | Escaping allocations, `fmt` in loops, reflection | `testing.B`, benchstat, pprof |
| Swift | Existentials versus generics; reference counting | Value types, reserved capacity | Class instances in arrays, bridging | package-benchmark, Instruments |
| TypeScript / JS | Call sites seeing many object shapes | Typed arrays, reuse | Spread in loops, JSON round trips, needless async | mitata or tinybench, CPU profile |
| Python | Attribute lookup, per-object overhead | Preallocation, NumPy, slots | Per-item objects, interpreter loops over numbers, N+1 queries | timeit or pyperf, cProfile, py-spy |

**Dated platform facts (December 2026; verify).** Go: an architecture-specific SIMD package arrived as an experiment in Go 1.26, extended in 1.27, still experimental; the arena experiment is on hold. Rust: portable SIMD in the standard library remains nightly as far as found.

**Where not to carry C habits over.** No hand-rolled arenas or pools in GC languages without a profile. Use the language's exception idiom across module boundaries in Python, Swift and Java. In Rust prefer ownership and indices to unsafe arenas. Never golf to meet a line budget.

## 9. Master list of principles for coding agents

| # | Principle | Evidence | Limits |
|---|---|---|---|
| 1 | Write the concrete case first; extract after two real uses | Three-way | Public APIs need deliberate design |
| 2 | Write the calling code before designing an API | Muratori, primary | |
| 3 | Compress meaning, not characters; derive values instead of pre-declaring them | Muratori, primary | |
| 4 | Model closed sets of variants as data plus switch or match; use tables for shared formulas | Muratori, primary; corroborated | Open plugin systems need interfaces |
| 5 | Draw boundaries around systems, not domain nouns | Muratori, primary; contested | Object-centred ecosystems |
| 6 | Remove needless work by default; refuse context-free "optimisations" | Muratori; Hotz partial | Needs a cost model per language |
| 7 | Never claim a speed-up without a benchmark from the same machine and session | Three-way; studies | |
| 8 | Estimate a ceiling; report minimum of repetitions and throughput | Muratori, code verified | Tail latency needs percentiles |
| 9 | Architecture decides the performance ceiling; hot-spot fixes cannot repair it | Muratori, primary | Cold code |
| 10 | Keep dependencies near zero; verify each package exists; justify each | Three-way | Reuse vetted libraries for cryptography and similar |
| 11 | Prefer arrays and linear search until scale says otherwise | Blow; Muratori | Large N |
| 12 | Group memory by lifetime | Muratori, Blow | GC languages: only with evidence |
| 13 | Zero-initialised results and validity flags in C-like code | Muratori, code | Follow idiom elsewhere |
| 14 | Pointer-plus-count buffers | Muratori, code | C and C++ |
| 15 | Keep single-use sequential logic inline | Muratori, Carmack via Blow | Contested; not when reused |
| 16 | Isolate the platform behind a thin layer; keep state out of reloadable code | Muratori, reported and code | |
| 17 | APIs: tiers, low coupling, no retention at the finest tier, caller controls flow | Muratori, 2004 talk | Opaque types where invariants protect safety |
| 18 | Track code size with a comment-aware counter; never golf | Hotz | Not a target by itself |
| 19 | Regression test every bug fix; never weaken a failing test | Hotz | Maintenance cost |
| 20 | Show that refactors preserve behaviour by replay or comparison | Hotz | Needs a corpus |
| 21 | Prefer the refactor that makes the feature small; keep diffs small and single-purpose | Hotz | |
| 22 | Build custom measurement and visualisation tools for core data | Three-way | Time cost |
| 23 | Treat iteration speed as a design goal | Three-way | |
| 24 | State which claims were measured and which were not | Interpretation, from the studies | |

## 10. Skill bundle

| Skill | Tier | Principles | Evidence profile |
|---|---|---|---|
| concrete-first-design | A | 1, 2, 3, 15, 21 | Three-way core |
| non-pessimized-code | A | 6, 9, 11 | Muratori, Hotz partial |
| data-first-variants | A | 4, 5 | Muratori; two-way on layout; contested |
| lifetime-memory | A | 12, 13 | Two-way |
| dependency-and-size-budget | A | 10, 18, 21 | Three-way on dependencies; Hotz on size |
| performance-measurement | A | 7, 8, 22 | Three-way; method from Muratori |
| performance-claim-review | A | 7, 9, 24 | Three-way; contested default |
| api-design-review | A | 2, 17 | Single source |
| simplicity-code-review | A | 1, 6, 10, 18, 19, 21 | Mixed |
| regression-safety | A | 19, 20 | Conflict reconciled |
| c-arena-allocators | B | 12, 13, 14 | Two-way; reported plus code |
| c-style-cpp-project-setup | B | 10, 14, 23 | Muratori, code verified |
| platform-layer-hot-reload | B | 16, 23 | Reported; example tested |
| x64-cpu-optimization | B | 6, 8 | Muratori model; general knowledge for details |
| rdtsc-profiler-repetition-tester | B | 8, 22 | Muratori, code verified |
| reading-compiler-output | B | 7, 8 | Muratori course structure; outputs verified |
| immediate-mode-ui | B | 17 | Single source; widely adopted |

The second research pass proposed dropping immediate-mode UI as single-source and narrow. It is kept here because the technique is widely used and directly actionable, with its evidence status stated in the skill.

## 11. Caveats and unverified items

- **Paywall.** Course lesson content and per-lesson numbers were not read.
- **Handmade Hero.** Its source is available only to purchasers. Arena API names, build flags and platform-layer details come from community reproductions.
- **Jai.** Most language facts come from community documentation of a closed beta.
- **Secondary only.** The "WARMED" label; details of the 2026 conference talk; his podcast remarks on testing; "no opinion on ECS"; Hotz's November 2026 post content.
- **Not verified in a primary source.** Muratori's stance on templates, `const`, references, lambdas, `auto`, namespaces; "errors as data" and "zero is initialisation" as named principles (verified only as practice in code); nil or stub structs (associated with Ryan Fleury); his GJK explanation, quaternion video, "1935", Visual Studio debugger critiques, Zen 4 and Zen 5 analyses.
- **Not researched.** comma.ai practices; Hotz's reverse-engineering tools and stream statements.
- **Dated.** Benchmark numbers come from specific machines. Windows page-fault behaviour may change. Hotz's views on agents moved during 2026. Language-feature status (Go SIMD and arenas, Rust portable SIMD) changes between releases.
- **Correlational.** GitClear data and the instruction-file study do not establish cause.
- **Attribution.** Data-oriented design as a term is Mike Acton's. The Thief entity system is credited to Marc LeBlanc. Arena refinements and nil structs are associated with Ryan Fleury. Inlining arguments are John Carmack's. Sean Barrett popularised immediate-mode GUIs in print.
