---
name: non-pessimized-code
description: Writes code that does only the work the task requires, so it is fast by default without tuning (Casey Muratori's "non-pessimisation"). Use whenever generating or editing code that runs per item, per request, per frame, per row or per byte; any loop, parser, data pipeline, query path, serialisation, rendering or request handler; and whenever choosing data structures, libraries or layering. Also use before adding a cache, pool, thread, async call or other "optimisation" without a measurement. Applies to C, C++, Rust, Python, TypeScript, Go and Swift, even when the user does not mention performance.
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Non-pessimised code

Most slow software is not missing clever optimisations. It is doing work nobody needed: allocating per item, converting data between shapes, dispatching dynamically, formatting strings, making one query per row. Removing that work costs little and needs no cleverness. Agents measured on real optimisation tasks reach only a small fraction of expert speed-ups and have trouble locating where the time goes. This skill makes the waste-free version the default.

You are expected to make these calls yourself. Record the scale you assumed and what you avoided in the change description.

**Priority order.** (1) Explicit instructions from the user or repository. (2) Correctness, safety and the language's idioms. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## Three modes of performance work `[M]`

| Mode | What it is | When |
|---|---|---|
| Non-pessimisation | Do not give the machine work it does not need | Always, while writing |
| Optimisation | Measure, set a target, restructure or specialise for the hardware | Only on measured hot paths |
| Fake optimisation | Applying "X is faster than Y" rules without context or measurement | Never |

This skill covers the first mode and blocks the third. Real optimisation needs a benchmark before and after; do not claim a speed-up without one. `[3W]`

## Step 1: state the scale

Before writing a loop or a data path, write down (in a comment or the change description) what you expect:

- N: items per call (10? 10 thousand? 10 million?).
- Frequency: calls per second, per request, per frame, or once at start-up.
- Who pays: one developer once, or every user on every action.

Scale decides everything below. A linear search over 8 items is the right choice. The same search inside a loop over a million rows is a bug. `[B]` `[GE]`

Treat code as **hot** when it runs per item, per row, per request, per frame or per byte at a scale where the total is noticeable. Everything else is **cold**: write it plainly and move on.

## Step 2: keep needless work out of hot paths

Inside a hot loop or hot request path, avoid these unless they are the purpose of the code:

1. **Allocation per item.** Allocate once outside the loop; reuse buffers; reserve capacity.
2. **Repeated invariant work.** Hoist parsing, regex compilation, sorting, config and environment reads, lookups and conversions whose result does not change.
3. **I/O or system calls per item.** Buffer writes. Batch reads. Replace N+1 queries with one query.
4. **Dynamic dispatch, reflection or dynamic lookup** where the concrete type is known. The larger cost is that the compiler or JIT can no longer merge, inline or vectorise the paths. `[M]`
5. **Formatting, logging and string building** that is not the output.
6. **Copies of large data** where a view, slice or reference works.
7. **Round trips between representations** inside one process: serialise then parse, object to map to object, encode then decode.
8. **Accidental quadratic behaviour**: a linear search, a list concatenation or a copy inside a loop over large N.
9. **Synchronisation per item**: a lock, an atomic or a channel send per element; `await` or a thread hop for trivial work.
10. **Pointer chasing.** Store values contiguously in arrays. Avoid arrays of pointers to separately allocated objects.
11. **Exceptions as control flow** inside the loop.
12. **Layers that only translate.** Each wrapper or adapter that reshapes data on the way through is work per call. `[3W]`

Language-specific forms of each item are in `references/languages.md`.

## Step 3: choose the plain data structure

- Default to a contiguous array of records and a simple loop. `[B]` `[M]`
- Move to a hash map, set, tree or index when N and frequency (step 1) make linear work show up. Say why in a comment.
- Prefer one pass over the data to several passes that build intermediate collections, when the data is large.
- Keep the data in the shape the hot operation needs. Convert at the boundary, once.

## Step 4: refuse fake optimisation

Do not add any of these without a measurement that shows a gain on a realistic input:

- Caches and memoisation (they add invalidation bugs and memory).
- Object pools, custom allocators or arenas in garbage-collected languages.
- Threads, async or parallel maps around work that is small or I/O-light.
- Hand unrolling, bit tricks, `inline` hints, manual strength reduction.
- Swapping one library or construct for another because it "is faster".
- Lazy initialisation and deferred work that complicates control flow.

Each of these is extra code and extra state. Extra code is also a cost. Simplicity outweighs a marginal speed gain. `[H]`

## Mental model: five multipliers `[M]`

Speed differences come from five sources that multiply. Know which one you are affecting.

| Multiplier | Loss looks like | Non-pessimised default |
|---|---|---|
| Waste | Instructions that do nothing useful (interpretation, layers, dispatch, conversion) | Remove the work |
| Instructions per clock | Long dependency chains, unpredictable branches | Simple loops over plain data |
| SIMD | One value per instruction | Arrays of primitives the compiler or a vectorised library can process in bulk |
| Caching | Scattered memory | Dense, sequential data |
| Multithreading | One core | Work that can be partitioned without sharing |

Waste is nearly always the largest and the cheapest to remove. Muratori's demonstration went from naive Python to tuned native code with a gain above 8,000x on one summation loop; most of the early steps were waste removal.

## Does performance matter here?

- It runs per user action, request, frame or byte: yes. The cost is paid by every user, every time.
- The architecture would prevent later speed (chatty service boundaries, per-item virtual calls, one object per row): yes, now. Hot-spot fixes cannot repair architecture. `[M]`
- It is a settings screen, a one-off script or start-up code: write it clearly, avoid gross waste, do not tune. `[C]`

## When not to apply

- Never trade correctness, bounds safety or required validation for speed.
- Do not rewrite cold code to remove waste. Leave it.
- Do not fight the language: in Python or TypeScript, the non-pessimised form is often "call the vectorised or built-in routine", not a hand-written loop.
- A prototype that will be thrown away needs only step 1.

## Self-check before finishing

- The assumed N and frequency are written down.
- No allocation, I/O, formatting, dynamic dispatch or lock per item in a hot loop without a stated reason.
- No N+1 query or per-item network call.
- No cache, pool, thread or async added without a measurement.
- No performance claim in the description without a benchmark.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/languages.md`: what needless work looks like in C/C++, Rust, Python, TypeScript, Go and Swift, with before/after code. Read for the language you are writing.
- `references/evidence.md`: sources, numbers, counter-arguments.
