# Non-pessimised code: evidence and limits

Research date: 5 December 2026. Numbers come from the cited authors' own machines and examples. Treat them as direction and order of magnitude.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| Three philosophies: optimisation (rare, measured), non-pessimisation (always), fake optimisation (never) | Casey Muratori | Primary (refterm lecture part 1, 2021) | "Philosophies of Optimization" |
| Five multipliers: waste, instructions per clock, SIMD, caching, multithreading. One summation loop went from 0.006 to 52 adds per cycle, above 8,000x | Muratori | Primary (course prologue; summary only, lessons are mostly paid) | Performance-Aware Programming |
| Virtual hierarchy about 35 cycles per shape; enum plus switch 24; coefficient table about 3.0 to 3.5; nearly 15x on a second property | Muratori | Primary (free post and video, 2023) | "Clean" Code, Horrible Performance |
| The main cost of dynamic dispatch is losing the ability to merge code paths | Muratori | Primary (X, 23 May 2025) | X post |
| refterm, described by its author as largely unoptimised, dumped a 1 GB file in about 6 s through fast pipes versus about 330 s for Windows Terminal Preview through conhost | Muratori | Primary (refterm FAQ, 2021 figures) | refterm |
| GitHub editor lag traced to an emoji picker scanning backwards on each keystroke | Muratori | Primary (written discussion with Martin, 2023) | cleancodeqa |
| "Hotspots only" fails when the architecture precludes speed; company rewrites cited as evidence | Muratori | Primary (2023 post) | "Performance Excuses Debunked" |
| Most code is not performance-sensitive; use arrays of records and simple code until measurement says otherwise | Jonathan Blow | Reported (2011 talk notes) and primary blog comments | "How to program independent games" |
| Any claimed speed-up must be benchmarked; simplicity outweighs marginal speed | George Hotz / tinygrad | Primary (README) | tinygrad README |
| Most software is workarounds for other software (his estimate: 98% of lines) | Hotz | Primary, opinion (2025 blog) | "Five years of tinygrad" |

## Counter-arguments and limits

- Robert C. Martin: the analysis is correct at nanosecond scale, but most systems use under 1% of a modern processor, so programmer time is the scarcer resource. Response-time needs differ by module. He conceded his own courses under-taught performance.
- Hacker News critics: "unnecessary work" is subjective and depends on experience. This skill answers that with an explicit list and a stated scale.
- The Clean Code benchmark is a deliberately small micro-benchmark. A Rust replication notes that unshuffled input flatters the switch through branch prediction; Muratori raised the same caveat.
- I/O-bound and database-bound code is dominated by round trips, not instructions. There, items 3 and 7 of the list matter and the rest mostly do not.

## Why this matters for machine-written code

- SWE-fficiency (arXiv 2511.06090; 498 real optimisation tasks across repositories such as numpy, pandas and scipy): the best agent reached about 0.23x of the expert speed-up, with trouble locating the opportunity and keeping correctness.
- SWE-Perf (arXiv 2507.12415): expert patches gained 10.85% versus at most 1.76% for models.
- A 2026 audit (arXiv 2607.01211) found most SWE-Perf reference patches did not hold across machines. Always measure locally.
- Interpretation: a concrete waste checklist applied while writing addresses the "cannot find the opportunity" failure. No controlled trial of this checklist exists.

## Sources (raw URLs)

- Clean Code post: https://www.computerenhance.com/p/clean-code-horrible-performance
- Course table of contents: https://www.computerenhance.com/p/table-of-contents
- Python Revisited (prologue lesson; paid): https://www.computerenhance.com/p/python-revisited
- Performance Excuses Debunked: https://www.computerenhance.com/p/performance-excuses-debunked
- X post on merging code paths: https://x.com/cmuratori/status/1925981691140505694
- refterm and its FAQ: https://github.com/cmuratori/refterm and https://github.com/cmuratori/refterm/blob/main/faq.md
- Summary of the three philosophies (secondary): https://haskell.foundation/hs-opt-handbook.github.io/src/Preliminaries/philosophies_of_optimization.html
- "Fake optimization" write-up (secondary): https://mtreit.com/programming,/performance,/c%23/2021/12/10/FakeOptimization.html
- Martin and Muratori discussion: https://github.com/unclebob/cmuratori-discussion
- Rust replication (secondary): https://medium.com/@aminedirhoussi1/clean-code-horrible-performance-rust-edition-abf794a30e95
- Blow 2011 talk: http://the-witness.net/news/2011/06/how-to-program-independent-games/
- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
- "Five years of tinygrad": https://geohot.github.io/blog/jekyll/update/2025/12/29/five-years-of-tinygrad.html
- SWE-fficiency: https://arxiv.org/html/2511.06090
- SWE-Perf: https://arxiv.org/pdf/2507.12415
- Benchmark reliability audit: https://arxiv.org/pdf/2607.01211
