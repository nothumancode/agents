# Dependency and size budget: evidence and limits

Research date: 5 December 2026. Repository rules were read on that date and may have changed.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| Very large driver and operating-system stacks block new platforms and erode reliability; each layer is a cost | Casey Muratori | Primary (talk 2015, posted 2018) | "The Thirty-Million-Line Problem" |
| refterm defines its own `memset`/`memcpy` and builds without the C runtime (`/GS- /Gs999999`, clang `-nostdlib`) | Muratori | Primary (code and build script read) | refterm |
| Compression is about semantics, not character count | Muratori | Primary (2014) | "Semantic Compression" |
| Module boundaries tend to mirror the organisation that built them | Muratori | Primary (talk, 2022) | "The Only Unbreakable Law" |
| Builds his games on a custom engine and his own language; argues accumulated complexity is the real cost | Jonathan Blow | Primary (blog comments 2011); product facts (2026 release) | the-witness.net; Order of the Sinking Star |
| `dependencies = []` in the package definition | George Hotz / tinygrad | Primary (pyproject.toml read) | tinygrad |
| No code golf; low line count is a guide, readability is the goal | tinygrad | Primary (README) | tinygrad |
| Big or complex diffs are not reviewed; prefer prerequisite refactors that make the feature a 3-line change; whitespace and docs-only changes from newcomers are closed | tinygrad | Primary (README) | tinygrad |
| Line counter tokenises each Python file and counts lines with operator, name, number or string tokens, excluding docstrings; excludes generated bindings; can assert a maximum | tinygrad | Primary (`sz.py` read) | tinygrad |
| Most software is workarounds for other software (his estimate: 98% of lines); "the best part is no part" | Hotz | Primary, opinion (2025 blog) | "Five years of tinygrad" |
| Line count is an imperfect proxy that matters at orders of magnitude | Hotz | Primary (blog) | Same |

### tinygrad line count over time

| Date | Figure | Source |
|---|---|---|
| 2022 | Core "always below 1000 lines" | Old README, via Hacker News |
| 6 July 2025 | 14,556 lines | "Can tinygrad win?" |
| 29 December 2025 | 18,935 lines excluding tests; six-person company | "Five years of tinygrad" |
| Stated goal | About 20,000 after removing LLVM; under 25,000 all in | Same posts |

Agreement: all three minimise dependencies `[3W]`. They differ on size as a metric: Hotz uses an explicit budget with an anti-golf rule; Muratori warns that compression concerns meaning, not characters. This skill takes both: count, and never golf.

## Corroboration (not the views of the three)

- Rob Pike, Go Proverbs: a little copying is better than a little dependency.
- John Ousterhout, "A Philosophy of Software Design": complexity is what makes systems hard to change; prefer deep modules.

## Counter-arguments and limits

- Readability critique of tinygrad: commenters describe the code as very dense, with one line doing the work of about ten ordinary lines. A line budget without an anti-golf rule produces exactly that. Defenders reply that the whole stack is debuggable end to end.
- Reuse is correct for cryptography and other domains where subtle errors are dangerous. The research lists security-critical libraries as the main limit on "near-zero dependencies".
- Large teams and regulated environments standardise on frameworks for reasons that are not technical (hiring, audit, support). Follow the organisation's policy.
- Hotz's comparison figures for other frameworks (hundreds of thousands to millions of lines) were obtained from a chatbot by his own account. Treat them as rough.

## Why this matters for machine-written code

- GitClear (2025 and a 2026 follow-up): duplicated blocks rose sharply and refactoring (moved lines) fell as AI assistance spread. Correlational.
- Agents are reported to weaken or remove tests and to add code rather than restructure. Net-line reporting and single-purpose diffs make this visible in review.
- Invented package names are a documented failure of code-generating models. The verification step in this skill addresses it directly. No specific study is cited in this bundle.

## Sources (raw URLs)

- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
- tinygrad `sz.py`: https://raw.githubusercontent.com/tinygrad/tinygrad/master/sz.py
- tinygrad `pyproject.toml`: https://raw.githubusercontent.com/tinygrad/tinygrad/master/pyproject.toml
- "Five years of tinygrad": https://geohot.github.io/blog/jekyll/update/2025/12/29/five-years-of-tinygrad.html
- "Can tinygrad win?": https://geohot.github.io//blog/jekyll/update/2025/07/06/can-tinygrad-win.html
- Hacker News (2022 README): https://news.ycombinator.com/item?id=30910706
- Hacker News (2025 discussion): https://news.ycombinator.com/item?id=46437534
- Density critique on X: https://x.com/ibuildthecloud/status/2005883474176065576
- refterm: https://github.com/cmuratori/refterm and https://github.com/cmuratori/refterm/blob/main/build.bat
- "Semantic Compression": https://caseymuratori.com/blog_0015
- Muratori article index (talk posts): https://caseymuratori.com/contents
- Blow 2011 post and comments: http://the-witness.net/news/2011/06/how-to-program-independent-games/
- GitClear 2025: https://www.gitclear.com/ai_assistant_code_quality_2025_research
