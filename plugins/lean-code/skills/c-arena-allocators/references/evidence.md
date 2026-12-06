# Arena allocators: evidence, attribution and limits

Research date: 5 December 2026.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| The platform layer allocates permanent and transient storage once, zero-filled, at a fixed base address in internal builds; the game carves arenas from them | Casey Muratori, Handmade Hero day 14 | Reported through community notes and mirrors; the official source is not public | Handmade Hero notes |
| Arena API shape: a struct with size, base, used and a temporary count; `PushStruct`, `PushArray`, `PushSize` with alignment; `BeginTemporaryMemory`/`EndTemporaryMemory`; a per-frame check that the temporary count is zero; sub-arenas for tasks; `ZeroStruct` | Muratori, Handmade Hero days 34 and 85 | Reported through community reproductions | Handmade Hero mirrors |
| A library API that reports its footprint and is placed in caller-provided memory | Muratori | Primary (code read) | refterm `refterm_glyph_cache.h` |
| Buffers and strings as pointer plus count (`struct buffer { size_t Count; u8 *Data; }`) | Muratori | Primary (code read) | computer_enhance listing 0068 |
| Results zero-initialised and filled only on success | Muratori | Primary (code read); not found stated as a named principle | computer_enhance listings |
| A mirrored ring buffer: reserve twice the size and map the same memory back-to-back | Muratori | Primary (code excerpt read) | refterm source buffer |
| Jai has no destructors, uses `defer`, and carries an allocator and a temporary allocator in an implicit context; temporary storage is a bump allocator reset at a natural tempo | Jonathan Blow | Community documentation of the closed beta, plus a demo | Jai community wiki and write-ups |

Agreement: Muratori and Blow both organise memory by lifetime with bump allocation and no destructors. Hotz: not a stated theme.

## Attribution

- The implementation in `assets/arena.h` is original to this bundle. Function names such as `push_struct` follow common usage in this style; the code is not copied from Handmade Hero.
- Reserve-then-commit growth, per-thread scratch arenas with a "conflict" list, and several refinements are widely associated with Ryan Fleury's essays. They are general practice here, not attributed to Muratori.
- The explicit result-arena plus scratch-arena convention in this skill is a simplification chosen for clarity.

## Limits and counter-arguments

- Arenas remove the per-object release point, so a dangling pointer is not caught by the allocator. Sanitiser poisoning (included) restores most of that checking in test builds.
- RAII, smart pointers and garbage collection prevent classes of error by construction. Teams that rely on them should not mix models casually.
- Arenas hold memory until reset. A long-lived arena that only grows is a leak by another name.
- Large reservations assume a 64-bit address space and an OS that overcommits or commits lazily.
- Windows code paths in the header (`VirtualAlloc`) were written but not compiled in this environment. The POSIX paths were compiled and run.

## Sources (raw URLs)

- Handmade Hero day 14 notes (community): https://yakvi.github.io/handmade-hero-notes/html/day14.html
- Handmade Hero forum on game memory and state: https://hero.handmade.network/forums/code-discussion/t/623-how_to_use_the_game_memory__game_state
- Community mirrors of Handmade Hero code: https://github.com/cj1128/handmade-hero and https://github.com/rsvargas/handmade_hero/blob/master/code/handmade.h
- refterm glyph cache header: https://github.com/cmuratori/refterm/blob/main/refterm_glyph_cache.h
- refterm source buffer: https://github.com/cmuratori/refterm/blob/main/refterm_example_source_buffer.c
- computer_enhance: https://github.com/cmuratori/computer_enhance
- Jai community wiki: https://github.com/Jai-Community/Jai-Community-Library/wiki/Overview
- "Learning Jai via Advent of Code" (secondary): https://www.forrestthewoods.com/blog/learning-jai-via-advent-of-code/
