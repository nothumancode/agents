# Simplicity-focused code review: evidence and limits

Research date: 5 December 2026.

## Where each group of flags comes from

| Flags | Source position | Strength |
|---|---|---|
| A. Structure nobody needs yet | Muratori: write the concrete case, reuse only after two real instances ("Semantic Compression", 2014). Blow: a generalised system is usually worse than a specific one (2011 talk, reported). tinygrad: prefer prerequisite refactors that make a feature a 3-line change (README). | Three-way |
| A. Domain-noun hierarchies; boundaries around systems | Muratori, "The Big OOPs" (2025) | Single source; contested |
| A. Organisational boundaries | Muratori, "The Only Unbreakable Law" (2022), on Conway's law | Single source |
| C. Duplication and hand-synchronised values | Muratori, "Semantic Compression" (the derived panel height) | Single source; GitClear data shows duplication rising in AI-assisted code |
| D. Wasted work | Muratori: non-pessimisation (refterm lecture, 2021); the Clean Code benchmark (2023) | Single source; Hotz partial |
| E. Benchmarks for speed claims | tinygrad README; Muratori's measurement practice; Blow (reported) | Three-way |
| E. Regression tests for bug fixes; no test weakening | tinygrad README. Hotz reports agents commenting out failing tests ("The Eternal Sloptember", May 2026) | Single source |
| E. Dependencies | Muratori (layers as cost), Blow (custom stack), tinygrad (`dependencies = []`) | Three-way |
| F. Small single-purpose diffs; no golf | tinygrad README | Single source |
| Calibration: long straight-line functions are acceptable | Muratori's code (long single-exit functions); Carmack's 2007 email, republished by Blow | Two-way; contested |
| Cost model (write, agree, read, modify, execute, debug) | Muratori, "Where Does Bad Code Come From?" (2021); the acronym "WARMED" is from a secondary write-up | Primary video, secondary label |

## Observed conventions in the three codebases (for calibration, not as rules)

- Muratori (computer_enhance, refterm): every function `static`; plain structs; zero-initialised `Result` returned at a single exit; design notes in `NOTE(casey):` comments above APIs; no templates, class hierarchies, references, lambdas, standard-library containers, namespaces, `new`/`delete` or exceptions in the files read. One constructor/destructor pair exists, for scoped timing.
- tinygrad: typed module-level functions, rewrite rules as data, assertions for invariants, short comments explaining the mathematics, 2-space indent, 150-column lines, mypy and ruff enforced, zero runtime dependencies.
- Jai (Blow), from community documentation of the closed beta: no exceptions, no destructors, `defer`, explicit allocators.

## Counter-arguments

- Robert C. Martin: small functions and polymorphism improve readability and isolate change; most business software is not CPU-bound. He and Muratori did not agree on a default.
- Carmack's 2014 addendum cautions against inlining by default and stresses limiting state mutation.
- tinygrad's density is criticised as hard to read by outside commenters; its own README rejects code golf.
- The advice of all three comes from small expert teams. Large organisations rely more on explicit interfaces, tests and uniform conventions to protect against misuse.
- Hotz's view of AI coding moved during 2026: from "agents cannot program" (May) to "using agents is a skill" (July). Treat statements about agent quality as dated.

## Studies

- GitClear 2025: refactored (moved) lines fell from about 25% of changes in 2021 to under 10% in 2024; copy/paste rose from 8.3% to 12.3%; duplicate blocks of five or more lines rose eightfold in 2024. A 2026 follow-up reports continued growth. Correlational.
- Gloaguen et al. (arXiv 2602.11988): repository context files did not generally improve agent task success and raised cost by over 20%; agents follow them literally. Reviews should therefore be specific and bounded.
- A 2026 two-agent ablation (arXiv 2607.27250): agent failures stem mostly from implementation skill, not missing repository knowledge.

## Sources (raw URLs)

- "Semantic Compression": https://caseymuratori.com/blog_0015
- Clean Code post: https://www.computerenhance.com/p/clean-code-horrible-performance
- "The Big OOPs" coverage (secondary): https://frontendmasters.com/blog/the-big-oops-anatomy-of-a-thirty-five-year-mistake/
- Conway's law reference listing the talk (secondary): https://www.wikiwand.com/en/Conway's_law
- WARMED write-up (secondary): https://adamj.eu/tech/2022/10/22/use-warmed-to-evaluate-software-engineering-practices/
- computer_enhance: https://github.com/cmuratori/computer_enhance
- refterm: https://github.com/cmuratori/refterm
- Carmack on inlined code: http://number-none.com/blow/john_carmack_on_inlined_code.html
- Blow 2011 talk: http://the-witness.net/news/2011/06/how-to-program-independent-games/
- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
- tinygrad AGENTS.md: https://raw.githubusercontent.com/tinygrad/tinygrad/master/AGENTS.md
- "The Eternal Sloptember": https://geohot.github.io/blog/jekyll/update/2026/05/24/the-eternal-sloptember.html
- "I love LLMs, I hate hype": https://geohot.github.io/blog/jekyll/update/2026/07/12/i-love-llms.html
- Martin and Muratori discussion: https://github.com/unclebob/cmuratori-discussion
- GitClear 2025: https://www.gitclear.com/ai_assistant_code_quality_2025_research
- Gloaguen et al.: https://arxiv.org/abs/2602.11988
- Two-agent ablation: https://arxiv.org/html/2607.27250v1
