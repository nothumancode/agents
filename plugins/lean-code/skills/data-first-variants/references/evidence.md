# Data-first variants: evidence and limits

Research date: 5 December 2026.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| Replacing a virtual hierarchy with enum plus flat struct plus switch gave about 1.5x at once; a coefficient table gave about 10x; with a second property the table version was nearly 15x faster | Casey Muratori | Primary (free post and video, 2023); his machine | "Clean" Code, Horrible Performance |
| Reported cycles per shape: about 35 (virtual), 24 (switch), about 3.0 to 3.5 (table) | Muratori | Primary | Same |
| A class hierarchy forces an array of pointers because sizes differ; a flat struct iterates contiguously | Muratori | Primary | Same |
| The worse cost of dynamic dispatch is that code paths can no longer be merged | Muratori | Primary (X, 2025-05-23) | X post |
| The "35-year mistake" is compile-time hierarchies that mirror the domain model; encapsulation is better drawn around systems. Historical arc from Sketchpad (1963) to the Thief entity system (1998) | Muratori | Primary video (Better Software Conference, 2025); some details via secondary notes | "The Big OOPs" |
| What does a formal "object" add over a struct plus functions? | Muratori | Primary (forum post, 2015) | Handmade Hero forum, "Interfaces" |
| Observed: enums as `Prefix_Value` with a `_count` terminator; zero-initialised results; an instruction table built from one macro list included several times | Muratori's code | Primary (code read) | computer_enhance (sim86 table, listings) |
| Struct-of-arrays support and composition by `using` as language features; arrays of records by default | Jonathan Blow | Talks 2014 to 2015 (not re-verified in the 2026 pass); 2011 talk notes (reported) | Jai talks; "How to program independent games" |
| tinygrad represents computation as a graph of plain nodes rewritten by pattern-matching rules; it also uses classes (Tensor, UOp) | George Hotz / tinygrad | Primary (code read, December 2026) | tinygrad source |

Agreement: Muratori and Blow explicitly; Hotz partially. Label `[2W]` for data layout, `[M]` for the hierarchy argument.

## Counter-arguments and limits

- Robert C. Martin (2023 written discussion): polymorphism isolates change when types are added; switch statements spread a new type across many functions; table formulas can hurt readability; most business code needs little CPU. The two did not agree on the default. This is the classic "expression problem": tagged data makes new operations cheap, interfaces make new types cheap.
- The benchmark is a micro-benchmark. A Rust replication notes that unshuffled input flatters the switch through branch prediction. Muratori raised the same caveat. Shuffle inputs when you measure.
- Responses to "The Big OOPs": it underweights the memory and CPU limits of the era; origin does not decide merit; ML-family languages kept sum types alive throughout. None of the rebuttals found is peer-reviewed.
- Object-centred ecosystems (Java, C#) have tooling, frameworks and team habits built on classes. Follow the ecosystem unless code is measured hot.
- Attribution: "data-oriented design" as a term is Mike Acton's. The first commercially shipped entity component system is credited by Muratori to Marc LeBlanc (Thief). Nil or stub structs are associated with Ryan Fleury, not verified as Muratori's.

## Sources (raw URLs)

- Clean Code post: https://www.computerenhance.com/p/clean-code-horrible-performance
- X post on merging code paths: https://x.com/cmuratori/status/1925981691140505694
- "The Big OOPs" coverage (secondary): https://frontendmasters.com/blog/the-big-oops-anatomy-of-a-thirty-five-year-mistake/
- Notes on the talk (secondary): https://www.exodrifter.space/notes/better-software-conference-2025-the-big-oops
- Hacker News discussion: https://news.ycombinator.com/item?id=44599160
- Ziggit discussion: https://ziggit.dev/t/the-big-oops-anatomy-of-a-thirty-five-year-mistake-bsc-2025/11208
- "OOP wasn't a Mistake" (non-peer-reviewed rebuttal): https://zenodo.org/records/18096926
- Handmade Hero forum, "Interfaces": https://hero.handmade.network/forums/code-discussion/t/773-interfaces
- sim86 instruction table: https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/sim86/sim86_instruction_table.inl
- Martin and Muratori discussion: https://github.com/unclebob/cmuratori-discussion
- Rust replication (secondary): https://medium.com/@aminedirhoussi1/clean-code-horrible-performance-rust-edition-abf794a30e95
- Blow 2011 talk: http://the-witness.net/news/2011/06/how-to-program-independent-games/
- tinygrad: https://github.com/tinygrad/tinygrad
