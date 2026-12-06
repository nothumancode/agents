---
name: api-design-review
description: Designs and evaluates library, module and component APIs using Casey Muratori's five criteria (granularity, redundancy, coupling, retention, flow control) and his checklist, starting from usage code. Use whenever designing a public function set, library, SDK, module boundary, plugin interface or reusable component; when wrapping a third-party API; when choosing between libraries; and when reviewing an API for being hard to integrate, callback-heavy, stateful, all-or-nothing or impossible to use partially. Applies to C, C++, Rust, Python, TypeScript, Go and Swift.
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# API design and evaluation

An API is judged at the call site. Good APIs let a user start with one call, then take over more control step by step without hitting a wall. Bad APIs force a choice between "do everything our way" and "rewrite it yourself". Muratori calls that wall an *integration discontinuity*: the point where integrating the next feature costs more than it returns.

You are expected to make the design decisions yourself and to state the tiers you chose.

**Priority order.** (1) Explicit instructions from the user or repository, including compatibility promises of an existing API. (2) The language's idioms and safety model. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## Kinds of reusable code `[M]`

| Kind | Who calls whom | Note |
|---|---|---|
| Layer | You call it; it hides a problem completely | Tends toward global state and singletons |
| Engine | It calls you | It owns the control flow; you fill in hooks |
| Component | You call it; it may call back | Most valuable and hardest to design |

Aim to build components. Avoid turning a component into an engine by taking over the main loop.

## The five characteristics `[M]`

| Characteristic | Shorthand | Meaning | Rule |
|---|---|---|---|
| Granularity | A or BC | Can one call be replaced by several smaller ones? | Offer tiers: coarse calls built from public finer calls |
| Redundancy | A or B | More than one way to do the same thing | Acceptable for convenience; each way must be consistent with the others |
| Coupling | A implies B | Using one part forces using another | Less is always better |
| Retention | A mirrors B | The library keeps a copy of state the caller also has | None at the most granular tier; retained convenience is built on top of an immediate form |
| Flow control | A invokes B | Who decides when code runs | More caller control is always better; avoid mandatory callbacks |

Target: gradually tiered, highly decoupled, no retention at the finest tier, and the caller dictates the flow of control.

Needs change over an integration. Early on, users want one coarse call and do not mind retention. Late in a project, they need fine granularity and no hidden state. An API must serve both without a rewrite.

## Design procedure

1. **Write usage code first.** `[M]` Write three call sites before any implementation:
   - the simplest possible use (one or two calls);
   - a typical use;
   - the hardest use you can think of: a caller with its own memory, its own file system, its own threading, its own data types.
2. **Design the finest tier from the hardest use.** Plain data in, plain data out. No allocation the caller cannot control. No I/O the caller cannot replace. No stored state.
3. **Build the coarse tier from the fine tier,** using only public calls. If the convenience function needs a private hook, the fine tier is incomplete.
4. **Walk the checklist** below.
5. **Count steps and concepts** in each call site. If the simplest use needs more than a few lines or more than two concepts, simplify the coarse tier.
6. **When wrapping another API,** design your wrapper as if the underlying API were ideal. Do not let its awkwardness leak into your interface. `[M]`

## Checklist `[M]`

Each item is a question to ask of an API you design or evaluate. Items on memory, I/O, threading, callbacks, partial use and global state are derived from the five characteristics and from his code; the rest come from notes on his 2004 talk.

- Does every retained-mode construct have an immediate-mode equivalent?
- Can users supply their own data types instead of converting to yours?
- Does every high-level call have a lower-level equivalent (`load_from_file` has `load_from_bytes`)?
- Are structures transparent: can the user allocate, initialise, read and modify them directly?
- Does every convenience function decompose into public smaller functions?
- Can the user control memory: who allocates, where, and when it is released?
- Can the user control I/O and threading, or does the library open files and start threads itself?
- Are callbacks optional? Is there a way to pull results instead of being called?
- Can any part be used without the rest (coupling)?
- Is source available, so behaviour can be read and debugged?
- Can a new user get a result without a large up-front investment?
- Is there global or hidden state? Is initialisation order implicit?

A verified example of caller-controlled memory from his own code: a cache API reports the footprint it needs for given parameters, the caller allocates that memory however it likes, and the library places itself in it. `[M]`

## Review flags

| Flag | Characteristic violated |
|---|---|
| Must subclass or implement an interface to use basic features | Flow control, coupling |
| Works only through registered callbacks or an event loop it owns | Flow control |
| Only file paths accepted; no bytes or stream form | Granularity |
| Opaque handles with getters and setters for plain data | Transparency |
| `init()` must be called first; global configuration | Coupling, retention |
| Object must be kept in sync with caller state by hand | Retention |
| Convenience call does something that cannot be reproduced with public calls | Granularity |
| Allocates internally with no way to supply memory or reuse buffers | Coupling |
| Requires its own string, vector or math types everywhere | Coupling |
| Two ways to do the same thing that behave differently | Redundancy |

## Evaluating a third-party library

1. Write the hardest use from your project as real code against its documentation.
2. Count the steps, the concepts, and the places where it takes control (callbacks, threads, allocation, I/O).
3. Find the integration discontinuity: which requirement would force you to leave the library or patch it?
4. Prefer the library whose finest tier you can use alone.

## Language summary

| Language | Idiomatic form of the fine tier |
|---|---|
| C / C++ | Functions over plain structs; caller-provided buffers; no globals |
| Rust | Functions taking slices and returning values or iterators; no forced `Arc`, `Box` or async runtime; types usable without the crate's builder |
| Python | Functions over plain data and bytes; generators for pull-style flow; classes only to hold real state |
| TypeScript | Pure functions over plain objects and typed arrays; synchronous core with thin async wrappers |
| Go | Functions over `[]byte`, `io.Reader` and concrete structs; no hidden goroutines; no package-level state |
| Swift | Functions and value types; closures optional; async wrappers over a synchronous core where possible |

Complete tiered examples are in `references/languages.md`.

## When not to apply

- A small internal helper with one caller: just write the function.
- An API whose shape is fixed by a standard, protocol or framework.
- An existing public API with compatibility promises: add tiers; do not break callers.
- Safety-critical interfaces where transparent structures would let callers break invariants that must hold: keep them opaque and say why.

## Self-check before finishing

- Three usage sketches exist (simplest, typical, hardest) and compile or run.
- The coarse tier is implemented only with public fine-tier calls.
- The finest tier has no hidden allocation, I/O, threads, global state or mandatory callbacks.
- Each checklist item was answered.
- The tiers are named in the documentation or change description.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/languages.md`: a three-tier API in C, Rust, Python, TypeScript, Go and Swift.
- `references/evidence.md`: sources, attribution, limits.
