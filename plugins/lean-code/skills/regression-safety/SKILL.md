---
name: regression-safety
description: Chooses and builds the right safety net for a change (regression test, replay or golden comparison, differential test, property test, fuzzing, assertions) and forbids making tests pass by weakening them. Use whenever fixing a bug, refactoring, rewriting or optimising existing behaviour, adding a feature that needs verification, deciding how much to test, or when a test fails and the tempting fix is to edit the test. Reconciles the test-heavy practice of George Hotz's tinygrad with Casey Muratori's and Jonathan Blow's cost-benefit view of testing. Covers Rust, Go, Python, TypeScript, Swift, C and C++.
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Regression safety

The purpose of a test is to catch a real fault that would otherwise reach users. Tests cost something: they take time to write, they must be maintained, and they make code harder to change. So the question is never "how many tests" but "which safety net catches the faults this change could introduce, at the lowest cost".

The three engineers this bundle draws on disagree here, and the disagreement is useful. Hotz's tinygrad requires a regression test for every bug fix, tests for features, and replay checks for refactors. Its situation: many outside contributors, and results that can be checked against a reference. Muratori and Blow treat tests as a cost-benefit choice, object to test-*driven* design, and lean on assertions, replay tools and the running program, which fits a small team on one product. The rules below take what both sides agree on and state when each approach applies.

You are expected to choose the net, build it, run it and report the result truthfully.

**Priority order.** (1) Explicit instructions and test conventions of the repository. (2) Correctness. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## Non-negotiable rules

1. **Never make a failing test pass by changing the test.** No deleting, skipping, commenting out, loosening tolerances, rewriting expected values to match new output, or adding code that detects the test. If the test is wrong, say so explicitly, show why, and change it as a separate, explained step. `[H]` `[GE]`
2. **Never report a result you did not observe.** "Tests pass" means you ran them in this session and saw them pass. If you could not run them, say that. `[GE]`
3. **A bug fix comes with a test that fails without the fix.** Write the failing test first, watch it fail for the right reason, then fix. `[H]`
4. **A refactor or optimisation must be shown to preserve behaviour.** Compare old and new outputs on the same inputs. `[H]`

## Choose the net

| Change | Net | Why |
|---|---|---|
| Bug fix | Regression test that reproduces the bug | Proves the fix and prevents its return `[H]` |
| Refactor, rewrite, optimisation | Replay or golden comparison: record outputs of the old code on a corpus, compare the new code against them | Checks all behaviour at once without writing a test per case `[H]` |
| Pure function, numeric kernel, data transformation | Differential test against a simple, obviously correct reference; property tests | Random inputs find cases nobody thought of `[H]` |
| Parser, decoder, deserialiser of outside input | Fuzzing with sanitisers; round-trip property (decode after encode returns the input) | Hostile and malformed input is the fault class |
| New feature | At least one test through the public entry point with real data | Tests behaviour, not implementation `[H]` |
| Interactive program, game loop, UI | Deterministic input recording and replay; assertions on invariants | The running program is the test; replay makes it repeatable `[M]` |
| Performance-sensitive path | A benchmark kept as a guard, compared on the same machine | Speed regressions are regressions |
| Glue, configuration, one-off script | Run it; assert on the essentials | A unit-test suite would cost more than the faults it prevents `[2W]` |

## Rules for good tests

5. **Test through the real entry point with real data.** Avoid tests that set up mocks and then assert the mocks were called; they pass when the code is wrong. `[GE]`
6. **Prefer a reference over hand-written expectations** where one exists: an older implementation, a slow simple version, another library. tinygrad checks its results against an established framework. `[H]`
7. **Check that the test can fail.** Revert the fix, or break the code on purpose, and confirm the test goes red. A test that cannot fail is not a test. `[GE]`
8. **Put invariants in the code as assertions.** They check every run, not only test runs, and they document assumptions at the point of use. `[M]` `[H]`
9. **Make state replayable.** Keep program state in known places, feed all input through one path, and avoid hidden sources of non-determinism (wall-clock time, unseeded randomness, iteration order of hash maps). Then any failure can be recorded and replayed. `[M]`
10. **Do not design the code around the tests.** Do not add interfaces, injection points or indirection only to make something mockable. Shape the code for its job; test it from outside. `[2W]` `[C]`
11. **Do not chase a count.** Coverage numbers and test totals are not goals. One differential test over a million random inputs is worth more than a hundred hand-written cases. `[2W]`

## Procedures

### Bug fix

1. Reproduce the bug with the smallest input you can find.
2. Write the test. Run it. Confirm it fails with the bug's symptom, not for some other reason.
3. Fix the code.
4. Run the new test and the surrounding suite.
5. Keep the test. Name it after the behaviour, not the ticket.

### Refactor or optimisation (replay)

1. Collect a corpus: real inputs if available, plus edge cases, plus generated inputs.
2. Record the outputs of the current code.
   `python3 scripts/replay.py record --cmd "./prog {input}" --inputs corpus --golden golden`
3. Change the code.
4. Compare.
   `python3 scripts/replay.py check --cmd "./prog {input}" --inputs corpus --golden golden`
5. Any difference is either a bug in the change or a behaviour change that must be stated and justified. Never re-record to hide a difference.

For library code, do the same in-process: call old and new implementations side by side on generated inputs and compare (see `references/languages.md`).

### Differential and property tests

1. Write the simplest correct version (a slow loop is fine). That is the reference.
2. Generate many inputs with a seeded random generator. Include empty, single-element, maximum and boundary values on purpose.
3. Assert the fast version equals the reference. For floating point, compare within a stated tolerance and say why that tolerance.
4. On failure, print the seed and the input so the case can be replayed.

### Fuzzing outside input

1. Write a harness that feeds bytes to the parser and checks it neither crashes nor violates an invariant.
2. Build with address and undefined-behaviour sanitisers where the language has them.
3. Seed the corpus with valid samples. Keep every crashing input as a regression case.

## When a test fails after your change

1. Read the failure. Decide: is the code wrong, or is the test's expectation wrong?
2. Code wrong: fix the code.
3. Expectation wrong because behaviour was intentionally changed: update the test in a clearly labelled step, and state the behaviour change in the description.
4. Test is flaky or environment-dependent: say so, show evidence (it fails on the unchanged code too), and do not silence it.

## When each philosophy applies (interpretation)

- Many contributors, outside contributions, or machine-written changes, with behaviour checkable against a reference: use the heavy net (regression test per fix, replay per refactor, fuzzing). This is tinygrad's situation.
- A small expert team on one evolving product, where behaviour is still being discovered: use assertions, replay tools and targeted tests on stable, critical parts. Writing tests first for code whose shape is not yet known mostly produces rework.
- An autonomous agent is in the first situation by default: its changes are reviewed by others who cannot watch it work. Lean toward the heavy net.

## When not to apply

- Throwaway exploration and prototypes: run the code; do not build a suite.
- The repository has a mandated test strategy: follow it.
- Regulated or safety-critical code: the required verification process overrides this skill.

## Self-check before finishing

- No test was deleted, skipped or loosened; any changed expectation is explained.
- A bug fix has a test that was seen failing before the fix.
- A refactor or optimisation has a recorded comparison of old and new outputs.
- The tests that were run, and their results, are listed exactly.
- New tests exercise real behaviour and were seen to fail when the code is broken.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/languages.md`: differential, property, fuzz and golden-file examples for Rust, Go, Python, TypeScript, Swift, C and C++.
- `references/evidence.md`: sources for each position and the reported agent failure modes.
- `scripts/replay.py`: record and compare command outputs over a corpus. Run with `--help`.
