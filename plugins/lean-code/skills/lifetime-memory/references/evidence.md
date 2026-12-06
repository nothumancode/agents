# Memory by lifetime: evidence and limits

Research date: 5 December 2026.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| The platform allocates permanent and transient storage once, zero-filled; the game carves arenas from them (`PushStruct`, `PushArray`, temporary memory scopes, sub-arenas, a per-frame check that no temporary scope is left open) | Casey Muratori, Handmade Hero days 14, 34, 85 | Reported through community reproductions; the official source is not public | Handmade Hero notes and mirrors |
| A library reports the footprint it needs, the caller allocates, and the library places itself in that memory | Muratori | Primary (code read) | refterm `refterm_glyph_cache.h` |
| A mirrored ring buffer mapped twice back-to-back avoids wrap-around copies | Muratori | Primary (code excerpt read) | refterm `refterm_example_source_buffer.c` |
| Zero-initialised results (`Type Result = {}`), count-as-validity | Muratori's code | Primary (code read); not found stated as a named principle | computer_enhance listings |
| Jai: no destructors; `defer` for cleanup; an implicit context carries the allocator and a temporary allocator; temporary storage is a bump allocator reset at a natural tempo such as a frame | Jonathan Blow | Community documentation and write-ups of the closed beta, plus a demo video | Jai community wiki and blog posts |
| Memory management by lifetime is not a stated theme in tinygrad | George Hotz | Finding of absence | tinygrad source and README |

Agreement: Muratori and Blow. Label `[2W]`. The mapping to Rust, Go, TypeScript, Python and Swift is general engineering practice, not their statements.

## Attribution

- Detailed arena conventions (per-thread scratch arenas, growth by virtual memory reservation) are widely associated with Ryan Fleury's essays. They are not attributed here to Muratori.
- "Nil" or stub structs are also associated with Fleury and were not verified as Muratori's.

## Counter-arguments and limits

- Arenas trade safety for speed: a pointer kept past a reset is a silent bug. Ownership (Rust), garbage collection and RAII exist to prevent that class.
- Garbage-collected runtimes optimise short-lived small objects well. Manual pooling there often costs more than it saves and adds dirty-reuse bugs. The research recommendation is: no hand-rolled arenas or pools in GC languages without a profile.
- Long-lived, heterogeneous, individually evicted objects do not fit a lifetime group.
- The Go `arena` experiment is on hold after negative feedback (as reported December 2026; dated).

## Sources (raw URLs)

- Handmade Hero day 14 notes (community): https://yakvi.github.io/handmade-hero-notes/html/day14.html
- Handmade Hero forum, game memory and state: https://hero.handmade.network/forums/code-discussion/t/623-how_to_use_the_game_memory__game_state
- Community mirror of Handmade Hero code: https://github.com/cj1128/handmade-hero
- refterm glyph cache header: https://github.com/cmuratori/refterm/blob/main/refterm_glyph_cache.h
- refterm source buffer: https://github.com/cmuratori/refterm/blob/main/refterm_example_source_buffer.c
- computer_enhance: https://github.com/cmuratori/computer_enhance
- Jai community wiki: https://github.com/Jai-Community/Jai-Community-Library/wiki/Overview
- "Learning Jai via Advent of Code" (secondary): https://www.forrestthewoods.com/blog/learning-jai-via-advent-of-code/
- "Four years of Jai" (secondary): https://smarimccarthy.is/posts/2024-12-02-four-years-of-jai/
- Go experiments explained (secondary): https://www.alexedwards.net/blog/go-experiments-explained
