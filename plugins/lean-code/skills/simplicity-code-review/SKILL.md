---
name: simplicity-code-review
description: Reviews a diff, pull request, file or generated code for needless complexity, speculative abstraction, wasted work, weakened tests and unverified claims, and produces ranked findings with concrete fixes. Use whenever asked to review, critique, audit, simplify or clean up code; before submitting your own change; when code "feels over-engineered" or bloated; and when checking machine-generated code before it is merged. Based on the converging practices of Casey Muratori, Jonathan Blow and George Hotz. Language-agnostic, with notes for C, C++, Rust, Python, TypeScript, Go and Swift.
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Simplicity-focused code review

The question for every construct in a diff is: **would the program be worse if this were deleted or written the direct way?** If not, it is cost without benefit. Code is paid for many times: when written, when agreed on, each time it is read, each time it is modified, each time it executes, each time it is debugged. A review that only checks style misses most of that cost.

Machine-written changes have a recognisable profile: extra layers and options, defensive branches for impossible states, copy-paste instead of extraction, new dependencies by habit, comments that restate code, tests adjusted until they pass, and confident performance statements with no measurement. This review looks for exactly those.

You are expected to verify what can be verified (run the tests, run the benchmark, trace the call path) and to reach conclusions yourself. When reviewing your own change, fix the findings instead of listing them.

**Priority order.** (1) Explicit instructions and conventions of the repository. A finding that contradicts repository convention is reported as a note, not as a required change. (2) Correctness and safety. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## Procedure

1. **Establish intent.** State in one sentence what the change is for. Everything in the diff should serve that sentence.
2. **Measure the diff.** Lines added and removed, files touched, dependencies added or removed. Compare the size with the intent. A large diff for a small intent is the first finding. `[H]`
3. **Read the whole diff once** before commenting.
4. **Trace one real call path** from entry point to effect. Count the layers it crosses and how often the data changes shape on the way. `[M]` `[H]`
5. **Walk the flag list** below.
6. **Verify claims.** Run the tests. If the change claims a speed-up, run the benchmark or mark the claim unverified. If it claims a bug fix, check that a test fails without the fix. `[3W]`
7. **Rank and write findings.** Use the format below. Lead with blockers. Keep the list short; group repeats.

## Flags

Severity: **B** blocker, **M** major, **m** minor. Details and before/after examples are in `references/flags.md`.

### A. Structure nobody needs yet `[3W]`

| Flag | Sev |
|---|---|
| Interface, base class, trait or protocol with one implementation | M |
| Generic or type parameter with one concrete use | M |
| Factory, builder, registry or dependency-injection container for one product | M |
| Wrapper that only forwards to another function | M |
| Configuration option, parameter or flag that no caller sets | M |
| Hierarchy that mirrors domain nouns instead of grouping by operation `[M]` | M |
| New module, package or file for a few lines used once | m |
| Module boundary that exists for organisational, not technical, reasons `[M]` | m |

### B. Code that does nothing useful `[GE]`

| Flag | Sev |
|---|---|
| Error handling that catches, logs and continues, or catches and re-raises unchanged | M |
| Checks for states the types or callers already exclude | m |
| Dead code, unused variables, unreachable branches, leftover debug output | m |
| Backwards-compatibility shims, feature flags or fallbacks nobody asked for | M |
| Comments that restate the code; boilerplate docstrings | m |

### C. Duplication `[M]` `[ST]`

| Flag | Sev |
|---|---|
| The same logic written twice in the diff, or a new copy of an existing helper | M |
| Values that must be kept in sync by hand (a count beside the list it counts) | M |
| Forced merge of two things that only look alike | m |

### D. Wasted work in hot paths `[M]`

Apply only to code that runs per item, request, frame or byte at meaningful scale. Elsewhere, report as clarity findings at most.

| Flag | Sev |
|---|---|
| Allocation, I/O, query, formatting or logging per item | M |
| Dynamic dispatch or reflection per item where the type is known | M |
| N+1 queries or per-item network calls | B if user-facing scale |
| Accidental quadratic work (search or copy inside a loop over large data) | M |
| Round trips between representations inside one process | m |
| Cache, pool, thread or async added with no measurement | M |

### E. Claims and safety

| Flag | Sev |
|---|---|
| A test deleted, skipped, weakened or special-cased to pass `[H]` | B |
| Bug fix without a test that fails before the fix `[H]` | M |
| Performance claim with no benchmark from this change `[3W]` | B if stated as fact |
| Import of a package that is not in the manifest or does not exist | B |
| New dependency without a stated reason `[3W]` | M |
| Tests that only assert that mocks were called | m |
| Stated result ("all tests pass") that was not actually run | B |

### F. Diff hygiene `[H]`

| Flag | Sev |
|---|---|
| Refactor, feature and formatting mixed in one change | M |
| Unrelated drive-by edits | m |
| Line count reduced by packing more onto lines (golf) | M |
| A feature that needed a prerequisite refactor but was forced in around the old structure | M |

## Finding format

```
[B|M|m] <file>:<line or symbol>  <flag name>
What:  <one sentence describing the construct>
Cost:  <what it costs: reading, change risk, run time, build, dependency>
Fix:   <the concrete simpler form; a code sketch if short>
```

End the review with a summary:

```
Intent:        <one sentence>
Diff:          +<added> -<removed> lines, <n> files, deps +<a> -<r>
Verified:      tests <run/not run: result>; benchmark <run/not run: result>
Blockers:      <count>   Major: <count>   Minor: <count>
Simplest path: <the smallest change that would satisfy the intent>
```

## Calibration

- Report what matters. Three well-explained major findings are better than thirty nits.
- Do not ask for rewrites of code the change did not touch.
- Do not flag style that the repository's formatter or linter accepts.
- A longer version that is clearer is not a finding. Density is not simplicity. `[H]`
- When a construct looks needless, search for its other users before flagging it.
- Long, straight-line functions that run once are not a finding by themselves. `[2W]` `[C]`
- Where sources disagree (small functions, polymorphism, test-first), follow the repository's convention and say so.

## When not to apply

- A security review, a correctness proof or an accessibility audit: those need their own criteria.
- Generated code, vendored code, lock files and snapshots: skip.
- A repository whose stated standards require the patterns flagged here: note the cost once, then review within those standards.

## Self-check before finishing

- Tests were run, or the review says they were not.
- Every blocker has a concrete fix.
- Each performance finding is tagged hot path or not.
- The summary states the smallest change that would meet the intent.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/flags.md`: each flag with before/after examples in several languages and the question that confirms it.
- `references/evidence.md`: sources and counter-arguments.
