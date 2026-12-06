# Performance claim review: evidence and limits

Research date: 5 December 2026. Both sides of the main disagreement are reported.

## Muratori's position

| Claim | Strength | Source |
|---|---|---|
| Code costs include writing, agreeing, reading, modifying, executing and debugging; execution usually dominates because users outnumber programmers. Others summarise this as "WARMED" | Primary video (2021); the acronym comes from a secondary write-up | "Where Does Bad Code Come From?"; adamj.eu |
| The excuses "performance does not matter", "only hot spots matter" and "developer time always dominates" are contradicted by companies' own engineering posts: Facebook cut average cookie bytes per request by 42% and JavaScript bytes per page by 40% in a rewrite; Twitter's 2011 search rewrite was reported as 3x faster; Uber fully rewrote Uber Eats (2020) and its fulfilment platform (2021). If problems were only hot spots, full rewrites would not be needed | Primary (2023 post). In comments he concedes that ignoring performance for a first version is not inconsistent with the evidence | "Performance Excuses Debunked" |
| The two clean-code rules tested first erase about 12 years of single-thread hardware progress; the 15x case about 14 years (his framing against a public CPU benchmark) | Primary (2023) | "Clean" Code, Horrible Performance |
| Optimisation, non-pessimisation and fake optimisation are different activities | Primary (2021) | refterm lecture |
| The "premature optimisation" maxim originally targeted wasteful micro-tuning, not performance thinking; his talk traces it through Knuth, Hoare and Dijkstra | Talk at Better Software Conference 2026; details here come from secondary reports | "The Root of the Root of All Evil" |
| Windows Terminal rendered far slower than a simple reference implementation; a maintainer called the proposed fix a large research project; the reference terminal was written in days | Primary (issue thread, repository and FAQ, 2021) | microsoft/terminal issue 10362; refterm |

## Martin's position (2023 written discussion)

- The analysis is essentially correct at nanosecond scale.
- Most systems need under 1% of a modern processor, so programmer time is the scarcer resource.
- Response-time needs vary by module from nanoseconds to near seconds. Use a slower, more productive language for most modules and a faster one for the hot ones.
- Clever formulas can be self-indulgent where resources are plentiful.
- He accepted that his own Clean Code lectures barely mention performance and called that a fair criticism.

Outcome: both accept per-module performance budgets. They disagree on the default. This skill encodes that as the hot, warm and cold classification.

## Blow and Hotz

- Blow (2011 talk, reported): most code is not performance-sensitive; premature optimisation costs development time; choose the simplest structure until measurement says otherwise.
- tinygrad README (primary): any claimed speed-up must be benchmarked; simplicity outweighs marginal speed.

Agreement: all three require measurement for a speed claim and all three warn against tuning code that does not matter. Emphasis differs: Muratori stresses that waste is everywhere and architecture decides the ceiling; Blow stresses programmer productivity; Hotz stresses simplicity.

## Studies

- SWE-fficiency (arXiv 2511.06090): best agent about 0.23x of expert speed-up on real optimisation tasks.
- SWE-Perf (arXiv 2507.12415): experts 10.85% gain, models at most 1.76%.
- Benchmark reliability audit (arXiv 2607.01211): 11 of 140 reference patches stayed valid across machines; median change about zero.

Interpretation: machine-generated speed claims are especially likely to be unverified, and recorded numbers are fragile. Hence the same-machine, same-session rule.

## Limits

- The company examples are Muratori's selection from public posts. They show that rewrites for performance happen; they do not measure how often performance work pays off.
- The hardware-years framing depends on one public benchmark series and one test program.
- Details of the 2026 talk were not verified from a primary recording.

## Sources (raw URLs)

- Performance Excuses Debunked: https://www.computerenhance.com/p/performance-excuses-debunked
- Comments on that post: https://www.computerenhance.com/p/performance-excuses-debunked/comments
- Clean Code post: https://www.computerenhance.com/p/clean-code-horrible-performance
- "The Root of the Root of All Evil" post: https://www.computerenhance.com/p/theroot
- Secondary discussion of the maxim: https://milen.me/writings/premature-optimization-universally-misunderstood/
- WARMED write-up (secondary): https://adamj.eu/tech/2022/10/22/use-warmed-to-evaluate-software-engineering-practices/
- Martin and Muratori discussion: https://github.com/unclebob/cmuratori-discussion
- refterm and FAQ: https://github.com/cmuratori/refterm and https://github.com/cmuratori/refterm/blob/main/faq.md
- Interview on why performance is ignored (secondary summary): https://newsletter.pragmaticengineer.com/p/why-performant-code-matters-but-gets
- Blow 2011 talk: http://the-witness.net/news/2011/06/how-to-program-independent-games/
- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
- SWE-fficiency: https://arxiv.org/html/2511.06090
- SWE-Perf: https://arxiv.org/pdf/2507.12415
- Benchmark reliability audit: https://arxiv.org/pdf/2607.01211
