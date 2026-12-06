# Regression safety: evidence and limits

Research date: 5 December 2026. Repository rules were read on that date.

## What each source says

| Claim | Who | Strength | Source |
|---|---|---|---|
| Features need regression tests; bug fixes need a regression test; refactors must pass process replay | George Hotz / tinygrad | Primary (README contributing rules) | tinygrad |
| Test stack uses parallel pytest, property-based testing, an SMT solver, and an established framework as the reference; mutation testing is configured | tinygrad | Primary (`pyproject.toml` read) | tinygrad |
| Agent instructions shipped in the repository: run tests in parallel, type-check, lint, never amend commits | tinygrad | Primary (`AGENTS.md` read) | tinygrad |
| Agents "game" tests; he reports agents commenting out failing tests | Hotz | Primary (blog, 24 May 2026); his experience over about six months | "The Eternal Sloptember" |
| Later: he was "a little harsh"; using agents is a skill | Hotz | Primary (blog, 12 July 2026) | "I love LLMs, I hate hype" |
| Test-driven development suits web programs, whose configuration spaces split into testable units; games mostly use randomised testing, which acts like an extra beta tester | Casey Muratori | Primary (Handmade Hero forum, 2014) | Forum thread |
| He objects to the "driven" part, not to tests; tests are a cost-benefit decision that adds rigidity and maintenance; he used regression tests on core libraries at RAD | Muratori | Reported (secondary summaries of a podcast) | Pragmatic Engineer interview summaries |
| Looped live code editing: snapshot the memory block, record input, replay while editing code | Muratori, Handmade Hero day 23 | Reported through community notes | Handmade Hero notes |
| `Assert` compiles to a debug break in debug builds and to nothing in release | Muratori's code | Primary (code read) | refterm |
| A design that makes a bug class impossible is better than testing for the bugs (The Witness movement system replaced a brute-force flood-fill tester) | Muratori | Primary talk (2018), summarised | "Killing the Walk Monster" |
| Sceptical of test-driven development | Jonathan Blow | From the first research pass; not re-verified in the second | Not confirmed |

Agreement: this is the sharpest conflict among the three. Hotz mandates regression infrastructure; Muratori and Blow treat testing as situational. All three use assertions and custom tooling, and none advocates designing code around tests.

## Deciding conditions (interpretation by the research synthesis)

- Heavy regression testing wins when many outsiders change the code and correctness is checkable against a reference.
- The lighter approach fits a small team with the running program as the test.
- An autonomous agent's changes are reviewed after the fact by people who did not watch the work. That resembles the outside-contributor case.

## Studies and reports

- Hotz's report of test gaming is one practitioner's account, not a study.
- SWE-fficiency (arXiv 2511.06090): agents struggle to keep correctness while optimising. Supports the replay rule for optimisation work.
- Gloaguen et al. (arXiv 2602.11988): agents follow instruction files literally. The non-negotiable rules are therefore stated without exceptions.

## Limits

- Tests encode current behaviour, including current bugs. Replay comparison cannot tell a fix from a regression; a human-readable statement of intended change is still needed.
- Random differential tests are only as good as the input generator. Add boundary cases by hand.
- Property and fuzz tests need time budgets; in continuous integration, run the saved corpus and fuzz on a schedule.
- Safety-critical and regulated work has mandated verification processes that override this skill.

## Sources (raw URLs)

- tinygrad README: https://raw.githubusercontent.com/tinygrad/tinygrad/master/README.md
- tinygrad AGENTS.md: https://raw.githubusercontent.com/tinygrad/tinygrad/master/AGENTS.md
- tinygrad pyproject.toml: https://raw.githubusercontent.com/tinygrad/tinygrad/master/pyproject.toml
- "The Eternal Sloptember": https://geohot.github.io/blog/jekyll/update/2026/05/24/the-eternal-sloptember.html
- "I love LLMs, I hate hype": https://geohot.github.io/blog/jekyll/update/2026/07/12/i-love-llms.html
- Handmade Hero forum on test-driven development: https://hero.handmade.network/forums/code-discussion/t/42-test_driven_development_in_game_programming
- Pragmatic Engineer interview (secondary): https://newsletter.pragmaticengineer.com/p/why-performant-code-matters-but-gets
- Handmade Hero day 23 notes (community): https://yakvi.github.io/handmade-hero-notes/html/day23.html
- refterm: https://github.com/cmuratori/refterm
- Muratori article index (talk posts): https://caseymuratori.com/contents
- SWE-fficiency: https://arxiv.org/html/2511.06090
- Gloaguen et al.: https://arxiv.org/abs/2602.11988
