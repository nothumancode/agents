---
name: c-arena-allocators
description: Implements and applies arena (bump) allocators in C and C-style C++, with lifetime grouping, temporary scopes, virtual-memory backing and sanitiser support, replacing per-object malloc/free and new/delete. Use whenever writing or reviewing C or C++ code that allocates in loops, per frame, per request or per parse; that leaks, fragments, double-frees or uses memory after free; that passes ownership around through smart pointers; or when starting a native project that needs a memory strategy. Includes a tested single-header implementation. Use it even if the user only says "manage memory" or "fix this leak".
metadata:
  tier: "B (C and C++)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Arena allocators in C and C-style C++

An arena is a block of memory with a "used" counter. Allocating moves the counter forward. Releasing sets it back. Nothing is freed object by object. If every allocation is placed in the arena that matches its lifetime, memory management becomes a handful of resets in well-known places, and leaks, double frees and most use-after-free bugs have no place to occur.

You are expected to choose the arenas and their lifetimes yourself, and to state them in a short comment where they are created.

**Priority order.** (1) Explicit instructions and existing memory conventions of the repository. (2) Correctness and safety. (3) The rules below.

**Evidence labels.** `[2W]` Muratori and Blow agree. `[M]` Muratori. `[B]` Blow. `[GE]` general engineering practice, not attributed. Details and attribution are in `references/evidence.md`.

## The implementation

`assets/arena.h` is a single header (C99 or later, valid C++), original to this bundle. It was compiled with GCC and Clang (C99, C11, C++17) and run on Linux x86-64, including under AddressSanitizer with GCC. The Windows paths were not compiled. Copy it into the project. It provides:

| Function | Purpose |
|---|---|
| `arena_reserve(size)` | Reserve address space from the OS; commit pages as the arena grows |
| `arena_from_buffer(ptr, size)` | Wrap memory the caller already has |
| `arena_sub(parent, size)` | Carve a fixed child arena from a parent |
| `push_struct(a, T)`, `push_array(a, T, n)` | Allocate zeroed, correctly aligned memory |
| `push_array_no_zero(a, T, n)` | Allocate without clearing (bulk buffers about to be overwritten) |
| `arena_push_copy`, `arena_str_copy`, `arena_sprintf` | Copy data or build a string in the arena |
| `arena_temp_begin` / `arena_temp_end` | Scoped scratch: release everything pushed since begin |
| `arena_pos` / `arena_pop_to` | Manual mark and release |
| `arena_clear` | Release a whole lifetime |
| `arena_check` | Assert that no temporary scope was left open |
| `arena_release` | Return OS memory |

`assets/arena_example.c` shows each pattern and doubles as a test.

## Rules

1. **One arena per lifetime.** Typical set: permanent (whole run), session or level, frame or request, scratch. Create them at start-up. `[2W]`
2. **Reserve big, commit lazily.** On 64-bit systems reserve generously (gigabytes of address space cost nothing until touched). This removes "grow and move" logic and keeps pointers stable. `[GE]`
3. **Zero is the valid initial state.** `push_struct` returns zeroed memory. Design structs so all-zero means empty, none or default, and skip per-object initialisation code. `[M]`
4. **Pass the arena explicitly.** A function that allocates takes an `arena *` parameter. The caller decides the lifetime. No hidden global allocator. `[GE]`
5. **Result arena and scratch arena are different parameters.** A function that returns allocated data and also needs temporary memory takes both. If both were the same arena, ending the scratch scope would free the result. `[GE]`
6. **Bracket scratch work with `arena_temp_begin`/`arena_temp_end`.** Call `arena_check` once per frame or request to catch a missing end. `[M]`
7. **Never hold a pointer into an arena past its reset.** To keep data longer, copy it into a longer-lived arena, or store an index into a longer-lived array. `[GE]`
8. **No destructors.** Put only plain data in arenas. Resources that need explicit release (file handles, sockets, GPU objects) are tracked separately and released at the same point the arena is cleared. `[2W]`
9. **Strings are pointer plus count.** Use a `{data, count}` pair. Substrings are then free, and no scan for a terminator is needed. `[M]`
10. **Let libraries be placed.** A subsystem reports how much memory it needs and is initialised inside memory the caller provides. `[M]`
11. **Build and test with AddressSanitizer.** The header poisons released regions, so a read or write after reset is reported at the faulting line. `[GE]`

## Choosing arenas

| Data | Arena | Reset point |
|---|---|---|
| Configuration, lookup tables, asset metadata | Permanent | Never |
| A loaded document, level, connection, parse tree kept for editing | Session | When that thing closes |
| Work for one frame, request, job or command | Frame / request | End of the unit of work |
| Temporaries inside one function | Scratch, in a temp scope | End of the function |
| Per-thread temporaries | One scratch arena per thread | Temp scope |
| A background task | Sub-arena or its own arena | Task completion |

## Patterns for collections of unknown size

An arena cannot grow an allocation in place unless it is the last one. Use one of these:

| Situation | Pattern |
|---|---|
| Count known | `push_array` |
| Upper bound known | Push the bound; fill; `arena_pop_to` the end of the used part (the array must be the most recent allocation) |
| Unknown, read once | Two passes: count, then `push_array` and fill |
| Unknown, grows over time | Chunked list: push fixed-size blocks and link them; iterate block by block |
| Unknown, final result needed contiguous | Build in scratch (chunked), then copy once into the result arena |
| Single growing array that owns an arena | Give the array its own reserved arena; it then grows in place without moving |

## Procedure

1. List the lifetimes in the program (see the table). Create one arena for each at start-up, sized by reservation, with a comment stating its reset point.
2. Change allocating functions to take an `arena *`. Remove matching `free` calls.
3. Mark each unit of work (frame, request) with a clear at the end and `arena_check` on scratch arenas.
4. For each pointer stored in a long-lived structure, confirm the pointee lives at least as long. Fix by copying up or by storing an index.
5. Build with `-fsanitize=address,undefined` and run the tests.
6. In hot code, confirm with a profile that allocation no longer appears.

## C++ notes

- Arena memory holds trivially destructible types. Do not place `std::string`, `std::vector` or anything owning a resource in it; their destructors will not run.
- Placement-construct only when a type has no destructor work: `new (push_struct(&A, T)) T{...}`.
- Standard containers remain reasonable at module boundaries. Inside hot paths prefer arena-backed arrays.
- The standard library's `std::pmr::monotonic_buffer_resource` is a bump allocator usable with `std::pmr` containers where standard containers are required.

## Pitfalls

| Pitfall | Guard |
|---|---|
| Use after reset | AddressSanitizer build; rule 7 |
| Result freed by its own scratch scope | Separate result and scratch arenas (rule 5) |
| Frame arena never cleared in a long loop | One clear per iteration; watch `used` |
| Alignment faults with SIMD types | `push_array` uses the type's alignment; pass a larger alignment to `arena_push` when needed |
| Thread races | One arena per thread, or lock around a shared arena; never share scratch |
| Count overflow in `n * sizeof(T)` | `push_array` checks it |
| Exhaustion | Reserve generously; treat exhaustion as a sizing bug (asserts), and check for `NULL` at the few large, input-driven allocations |

## When not to apply

- Objects with independent, unpredictable lifetimes and individual release (cache entries with eviction, user-managed windows): use a free list, a pool with a generation index, or the general allocator.
- A codebase standardised on RAII and smart pointers: follow it; introduce arenas only inside a subsystem you own, behind its boundary.
- 32-bit or address-space-constrained targets: use fixed buffers (`arena_from_buffer`) instead of large reservations.
- Security-sensitive data that must be wiped: clear it explicitly before the arena is reset.

## Self-check before finishing

- Each arena has a comment naming its lifetime and reset point.
- No function both returns arena data and frees it through a temp scope on the same arena.
- No `free`/`delete` remains for arena-allocated data.
- The program was built and run with AddressSanitizer.
- Long-lived structures hold no pointers into shorter-lived arenas.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `assets/arena.h`: the implementation.
- `assets/arena_example.c`: usage patterns and a self-checking test (returns non-zero on mismatch).
- `references/evidence.md`: sources, attribution and limits.
