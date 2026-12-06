# C-style C++ project setup: evidence and limits

Research date: 5 December 2026. Detailed observations are in `conventions.md`.

## Agreement among the three

| Principle | Muratori | Blow | Hotz |
|---|---|---|---|
| Fast iteration as a design goal | Unity builds, hot reloading (Handmade Hero) | Jai targets very fast full rebuilds with no incremental builds | Fast test and replay infrastructure; debug levels |
| Few dependencies | refterm builds without the C runtime | Custom engine and language | `dependencies = []` |
| Plain data and functions | Structs plus static functions | No destructors, `defer` instead | Functions and dataclasses, with some classes |
| No exceptions in core code | Disabled in build flags | None in Jai | Follows Python idiom instead |

Jai build-speed figures (community documentation of the closed beta): a goal of one million lines per second from scratch, and a changelog figure of 250,000 lines per second on the x64 backend. A 2018 demonstration reportedly showed an 80,000-line game building unoptimised in under two seconds. Treat all as claims, not benchmarks.

## Handmade Hero build (reported)

- One compiler call per output. The game is a single translation unit whose main file includes the other source files. The platform executable is a separate unity file. A shell script sets up the compiler environment once.
- The hot-reload build compiles the game as a DLL with a randomised debug-database name so a debugger's lock does not block reloading.
- Developer-only features and slow checks are gated by two defines.

These come from community notes, tutorials and mirrors of the stream's code.

## Counter-arguments and limits

- Unity builds give up incremental and parallel compilation. Past a certain size, or with many contributors, isolated translation units and a real build system pay for themselves.
- Names that would be private to a file now share one scope. Collisions and accidental coupling become possible.
- Tooling (language servers, static analysers, package managers) often assumes one translation unit per source file and a compilation database.
- Disabling exceptions and avoiding the standard library limits which third-party C++ libraries can be used directly.
- Robert C. Martin and many C++ practitioners argue for classes, small functions and polymorphism for readability and change isolation. The research found no agreement on a default.
- The feature subset is one expert's working style, verified in two repositories. It is not a claim about what is best for all C++ code.

## Sources (raw URLs)

- refterm build script: https://github.com/cmuratori/refterm/blob/main/build.bat
- Handmade Hero notes, day 3 (community): https://yakvi.github.io/handmade-hero-notes/html/day3.html
- Handmade Hero forum, single translation unit: https://hero.handmade.network/forums/code-discussion/t/822-building_with_only_one_translation_unit
- Handmade Hero forum, building with Visual Studio: https://hero.handmade.network/forums/code-discussion/t/1104-tutorial__building_handmade_hero_w__vs_2015
- Community mirrors: https://github.com/cj1128/handmade-hero and https://github.com/Dennisbonke/HandmadeHero
- Community write-up of conventions: https://excalamus.com/2023-02-23-handmade-wisdom.html
- Jai community wiki: https://github.com/Jai-Community/Jai-Community-Library/wiki/Overview
- tinygrad pyproject: https://raw.githubusercontent.com/tinygrad/tinygrad/master/pyproject.toml
- Martin and Muratori discussion: https://github.com/unclebob/cmuratori-discussion
