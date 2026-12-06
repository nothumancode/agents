# Concrete-first design: evidence and limits

Research date: 5 December 2026. Positions are reported, not endorsed. Check dated items before relying on them.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| Write the specific code first; reuse only after two or more real instances; make code usable before reusable | Casey Muratori | Primary (article, 2014) | "Semantic Compression" |
| Bundle co-travelling locals into a struct ("shared stack frame"), then move repeated actions into functions on it; compute panel height afterwards instead of pre-counting rows | Muratori | Primary (worked example on The Witness UI code) | "Semantic Compression" |
| Reduce semantic duplication, not character count | Muratori | Primary | "Semantic Compression" |
| Write the usage code first when designing an API | Muratori | Primary (2014 article; 2004 talk) | "The Worst API Ever Made"; "Designing and Evaluating Reusable Components" |
| Up-front design before understanding the constraints is a common source of bad code | Muratori | Primary video (2021) and 2026 interview | "Where Does Bad Code Come From?"; developing.dev interview |
| A generalised system is usually worse than a specific hard-coded one; arrays of records for almost everything | Jonathan Blow | Reported (attendee notes of a 2011 talk, plus his blog post) | "How to program independent games" |
| The cost is the accumulated complexity of many specialised structures in one program | Blow | Primary (blog comments, 2011) | the-witness.net |
| Prefer prerequisite refactors that make the feature a 3-line change; big or complex diffs are not reviewed | George Hotz / tinygrad | Primary (README contributing rules, read December 2026) | tinygrad README |
| No code golf; low line count is a guide, readability is the goal | Hotz / tinygrad | Primary | tinygrad README |
| Single-use functions can be inlined so execution order stays visible | John Carmack (republished by Blow) | Primary (2007 email, 2014 addendum) | number-none.com |
| Observed: long single-exit functions, all functions `static`, no class hierarchies | Muratori's public code | Primary (code read) | computer_enhance, refterm |

## Corroboration (not the views of the three)

- Sandi Metz, "The Wrong Abstraction": duplication is cheaper than the wrong abstraction; recover by inlining and re-extracting. Supports rules 9 and 10.
- The "rule of three" in refactoring literature: tolerate a second copy, extract on the third. Muratori's threshold is two; this skill uses two when the meaning is clearly shared and three when it is not (see the decision table).
- John Ousterhout, "A Philosophy of Software Design": prefer few, deep modules to many shallow ones. Supports rule 7.
- Go Code Review Comments (Go project wiki): do not define interfaces before they are used; interfaces belong in the package that consumes them.

## Counter-arguments and limits

- Robert C. Martin argues for small functions and polymorphism for readability and for most business software, where programmer time is the scarce resource. He and Muratori did not converge on a default (2023 written discussion).
- Carmack's own 2014 addendum warns about inlining by default and puts more weight on reducing state mutation (pure functions). Inlining is for single-use, sequential code.
- Blow's and Muratori's advice comes from small expert teams shipping one product. Large teams with high turnover gain more from explicit interfaces.
- Public APIs cannot be reshaped cheaply after release. Design them deliberately.

## Why this matters for machine-written code

- GitClear (2025; 211M changed lines, 2020 to 2024): moved (refactored) lines fell from about 25% of changes in 2021 to under 10% in 2024; copy/paste rose from 8.3% to 12.3%. A 2026 follow-up reports the trend continuing. Correlational.
- Gloaguen et al. (ETH Zurich, arXiv 2602.11988): repository context files did not generally raise task success and raised cost by over 20%; agents follow them literally. Rules here are therefore written as decisions with explicit limits.
- Interpretation: "no abstraction at one use, compress at two" targets both speculative layering and duplication. No controlled trial of this rule exists.

## Sources (raw URLs)

- Muratori, "Semantic Compression" (2014-05-28): https://caseymuratori.com/blog_0015
- Muratori, "The Worst API Ever Made" (2014-08-06): https://caseymuratori.com/blog_0025
- Notes on Muratori's 2004 talk (secondary transcription): https://github.com/jceipek/designing-reusable-components/blob/master/ReusableComponents/ReusableComponents.md
- Muratori interview, developing.dev (2026): https://www.developing.dev/p/casey-muratori-surprises-in-computer
- Muratori's code: https://github.com/cmuratori/computer_enhance and https://github.com/cmuratori/refterm
- Blow, "How to program independent games" (2011): http://the-witness.net/news/2011/06/how-to-program-independent-games/ and https://www.youtube.com/watch?v=JjDsP5n2kSM
- Attendee notes of that talk (secondary): http://coreysnyder.me/notes-how-program-independent-games/
- Carmack on inlined code, hosted by Blow: http://number-none.com/blow/john_carmack_on_inlined_code.html
- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
- Martin and Muratori discussion: https://github.com/unclebob/cmuratori-discussion
- GitClear 2025: https://www.gitclear.com/ai_assistant_code_quality_2025_research
- Gloaguen et al.: https://arxiv.org/abs/2602.11988
