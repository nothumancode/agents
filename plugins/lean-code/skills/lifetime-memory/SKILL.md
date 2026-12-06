---
name: lifetime-memory
description: Plans memory by lifetime (permanent, session, request or frame, scratch) so that data created together is released together, instead of allocating and freeing object by object. Use whenever writing code that allocates in a loop, handles requests, frames, jobs or batches, builds trees or graphs, manages buffers, or shows GC pressure, leaks, fragmentation, use-after-free or allocation-heavy profiles. Maps the idea to arenas in C and C++, ownership and capacity reuse in Rust, preallocation and pooling in Go, typed arrays in TypeScript, NumPy and slots in Python, and value types in Swift. Use it even when the user only says "this is slow" or "memory keeps growing".
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Memory by lifetime

Most data in a program belongs to a small number of lifetimes: the whole run, one open document or session, one request or frame, one function call. If you decide the lifetime first, allocation becomes "take the next bytes from that group" and release becomes "drop the group". Per-object allocation and release is slower, fragments memory, and creates the bug classes (leaks, double frees, use-after-free, retention) that most memory tooling exists to catch.

The idea is the same in every language. The mechanism is not. In languages with a garbage collector or an ownership model, apply the idea through the language's own tools, and do not hand-roll allocators without a profile.

You are expected to decide lifetimes yourself. State them in the change description when they are not obvious.

**Priority order.** (1) Explicit instructions from the user or repository. (2) The language's safety model and idioms. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## Lifetime categories

| Lifetime | Ends when | Typical contents |
|---|---|---|
| Permanent | Process exits | Configuration, tables, long-lived caches, thread pools |
| Session | A document, level, connection or tenant closes | Loaded assets, parsed documents, connection state |
| Request / frame / job | One unit of work completes | Parsed input, intermediate collections, response under construction |
| Scratch | The current function or loop iteration returns | Temporary strings, sort buffers, small work arrays |

## Rules

1. **Name the lifetime of every allocation before you write it.** If you cannot say when it dies, the design is not finished. `[2W]`
2. **Allocate data of one lifetime together and release it together.** `[2W]`
3. **Hoist allocation out of loops.** Allocate at the longest lifetime that is still correct, then reuse. `[GE]`
4. **Reset, do not free.** For request, frame and scratch data, keep the storage and reset its length at the end of the unit of work. `[2W]`
5. **Size up front** when the size is known or can be bounded. Reserve capacity. `[GE]`
6. **Never let a longer lifetime hold a reference into a shorter one.** That is a dangling reference in manual languages and a leak in garbage-collected ones. Copy the data up to the longer lifetime, or store an index or ID. `[GE]`
7. **Prefer indices and IDs to pointers for long-lived links** between records. They survive reallocation and reset. `[GE]`
8. **Make the zero or empty state valid** so fresh storage needs no per-object initialisation. `[M]` (observed practice)
9. **Let the caller own memory where a library can allow it.** Ask how much is needed, let the caller provide it. `[M]` (verified in refterm's glyph cache API)
10. **Verify with an allocation profile** before adding any pooling or custom allocation in a managed language. `[GE]`

## Mechanism by language

| Language | Primary mechanism | Use with care |
|---|---|---|
| C | Arena (bump allocator) per lifetime; temporary scopes for scratch | Per-object `malloc`/`free` only for truly independent lifetimes |
| C++ | Arenas for trivially destructible data; `reserve`; standard containers at boundaries | RAII objects inside an arena do not get destructors run |
| Rust | Ownership; `Vec::with_capacity` and `clear()` for reuse; indices into a `Vec` for graphs | Arena crates for per-request graphs when profiling asks; avoid `unsafe` arenas |
| Go | Preallocated slices and maps; `buf = buf[:0]` reuse; values instead of pointers | `sync.Pool` only with measured GC pressure; the arena experiment is on hold as of December 2026 |
| TypeScript / JavaScript | Typed arrays; reuse arrays with `length = 0`; avoid per-iteration objects in hot loops | Object pools only with a profile |
| Python | Preallocated lists, `bytearray`, NumPy arrays with `out=`; `slots=True`; generators for streams | Do not write pools or allocators in Python |
| Swift | Structs and enums; `reserveCapacity`; `removeAll(keepingCapacity: true)` | Unsafe buffers only in measured hot code |

Read `references/languages.md` for code in each language.

## Procedure

1. List what the task creates. Give each item a lifetime from the table.
2. For each lifetime, choose the mechanism for your language.
3. Check rule 6: draw which lifetime references which. Any arrow from longer to shorter needs a copy or an index.
4. Move allocations out of loops. Reserve capacity where sizes are known.
5. In hot code, count allocations before and after (allocation profiler, allocation counter or benchmark output). Keep the change only if the count or time improves.

## Failure modes to check

| Failure | Where | Check |
|---|---|---|
| Use after reset | Arenas, reused buffers | No pointer or slice from the reset storage is still reachable |
| Arena that never resets | Long-running loops | Every per-unit arena has a reset at the end of the unit |
| Dirty reuse | Pools, reused buffers | Object is reset on take or on return; lengths cleared |
| Retention leak | GC languages | Caches without eviction; closures capturing large objects; a small slice keeping a large backing array alive |
| Growth during iteration | Vectors, slices | No pointer or reference held across an append that may reallocate |
| Hidden per-item allocation | Any | String formatting, boxing, closures and interface conversions inside loops |

## When not to apply

- Garbage-collected or reference-counted language, no profile showing allocation cost: use plain idiomatic allocation, apply only rules 3, 5 and 6.
- Objects with truly independent, unpredictable lifetimes (user-opened windows, cache entries with individual eviction): per-object management is correct.
- Rust: ownership already encodes lifetimes. Do not introduce arenas or `unsafe` to imitate C.
- Security-sensitive buffers that must be wiped or individually bounded: follow the security requirement.

## Self-check before finishing

- Each allocation has a stated lifetime.
- No allocation inside a hot loop that could be hoisted.
- Every reset or pooled buffer is cleared before reuse and has no outstanding references.
- No longer-lived structure holds a reference into shorter-lived storage.
- In a managed language, any pool or custom allocator is backed by a measurement in the change description.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/languages.md`: code for C, C++, Rust, Go, TypeScript, Python and Swift.
- `references/evidence.md`: sources and limits.
