# Platform layer, hot reload and replay: evidence and limits

Research date: 5 December 2026.

## What each source says

| Claim | Strength | Source |
|---|---|---|
| The game exports one function, roughly update-and-render taking game memory, input and an offscreen buffer. The memory struct holds the storage blocks plus function pointers for platform services. The game never calls the OS directly | Reported (community notes and mirrors of Handmade Hero days 11 to 25) | Handmade Hero notes |
| The platform allocates permanent and transient storage once, zero-filled, at a fixed base address in internal builds | Reported (day 14 notes) | Same |
| Day 21 loads the game from a DLL; day 22 reloads it when the file changes; day 23 adds looped live code editing by snapshotting the memory block and recording input, which works because all state is in one block at a fixed address | Reported (days 21 and 23 notes) | Same |
| A stub function is used when the DLL fails to load | Reported | Same |
| The hot-reload build gives the debug database a randomised name so the debugger's lock does not block rebuilding | Reported | Community tutorials |
| OS timers are isolated behind small functions with a Windows path and a POSIX path | Verified (code read) | computer_enhance listing 0074 |
| A design that makes a class of bug impossible is preferable to testing for it | Primary talk, summarised | "Killing the Walk Monster" (2018) |

Blow: builds his games on a custom engine with very fast rebuilds as a goal (community documentation and reports). No description of his reload or replay tooling was verified. Hotz: tinygrad uses "process replay" to check that refactors preserve behaviour (README), which is replay applied to a compiler pipeline rather than an interactive program.

## Attribution

- The example in `assets/` is original code for POSIX systems. Handmade Hero's platform layer is Win32; its source is available only to purchasers and was not consulted.
- The determinism rules (fixed time step, seeded randomness in state, recording service results) are general practice for deterministic simulation. They are consistent with, but not quoted from, Handmade Hero.

## Limits

- Hot reload preserves only state you own. Windows, GPU objects, audio devices and threads belong to the platform layer and must not depend on application code addresses.
- Changing data layout still needs a restart or a migration step.
- Fixed-address mapping can fail if the address is taken; the example falls back to any address, which keeps reload working but makes snapshots non-portable between runs.
- Address-space layout randomisation and sanitisers can conflict with fixed addresses.
- Replay reproduces application logic. It does not reproduce timing-dependent bugs in the platform layer or in other threads unless those are also recorded.
- The Windows steps were not compiled for this bundle.

## Sources (raw URLs)

- Handmade Hero day 14 notes (community): https://yakvi.github.io/handmade-hero-notes/html/day14.html
- Handmade Hero day 21 notes (community): https://yakvi.github.io/handmade-hero-notes/html/day21.html
- Handmade Hero day 23 notes (community): https://yakvi.github.io/handmade-hero-notes/html/day23.html
- Handmade Hero forum, game memory and state: https://hero.handmade.network/forums/code-discussion/t/623-how_to_use_the_game_memory__game_state
- Community reproductions: https://github.com/cj1128/handmade-hero , https://github.com/johnsalstrane/Handmade-Hero/blob/main/win32_handmade.cpp , https://github.com/anthracitelabs/tutorial_win32_game_loop , https://github.com/dignod/sdl_handmade
- computer_enhance listing 0074: https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/part2/listing_0074_platform_metrics.cpp
- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
