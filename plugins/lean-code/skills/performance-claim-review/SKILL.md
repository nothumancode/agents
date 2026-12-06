---
name: performance-claim-review
description: Judges performance claims and decides whether performance matters for a given piece of code. Use whenever a pull request, commit message, design document, comment, teammate or your own draft says something is "faster", "more efficient", "optimised", "premature optimisation", "not a bottleneck", "fast enough", "I/O bound" or "the compiler will handle it"; when deciding whether to spend effort on speed; when reviewing a benchmark result; and when choosing between a simpler and a faster design. Produces a verdict with the evidence required. Language-agnostic.
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Performance claim review

Two opposite errors are common. One is accepting "this is faster" with no measurement, which lets complexity in for no gain. The other is dismissing performance with a slogan, which lets an architecture harden that can never be made fast. This skill gives a way to classify the code, a standard of evidence for claims, and answers to the usual arguments on both sides.

You are expected to reach a verdict yourself. When a claim lacks evidence and you can run the code, measure it instead of asking.

**Priority order.** (1) Explicit performance requirements from the user or repository (budgets, service-level objectives, benchmark gates). (2) Correctness. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## Step 1: classify the code

Answer four questions.

| Question | Why it matters |
|---|---|
| **Multiplier.** How many times does this run, and how many people or machines wait for it? | A cost paid per keystroke, frame, request, row or byte is multiplied by every user, every time. Run-time cost usually outweighs the cost of writing the code for software that is actually used. `[M]` |
| **Budget.** Is there a response-time or throughput requirement? | Needs differ by module, from nanoseconds to seconds. `[C]` A 60 Hz frame is 16.7 ms; an interactive response should feel immediate. |
| **Lock-in.** Would this structure make later speed impossible without a rewrite? | Per-item remote calls, one object per row, chatty layer boundaries and synchronous designs where batching is needed cannot be fixed by tuning a hot spot. `[M]` |
| **Bill.** Does it drive compute cost, energy or battery? | Then speed is money. |

Classify:

- **Hot**: large multiplier, tight budget, or lock-in risk. Performance is a design input now. Claims need full evidence.
- **Warm**: runs often enough to notice if wasteful. Avoid needless work; do not tune.
- **Cold**: start-up, configuration, admin screens, one-off scripts. Clarity wins. Reject added complexity for speed. `[C]` `[H]`

State the class and the reason.

## Step 2: check the evidence behind a speed claim

A claim that code is faster (or slower) is **verified** only if all of these hold:

1. Baseline and candidate were measured on the same machine, in the same session.
2. Optimised build; realistic input; input size and distribution stated.
3. The result of the work is used, so the compiler or JIT could not remove it.
4. The runs were repeated and a spread is shown. The difference is larger than run-to-run variation.
5. The benchmark exercises the changed code path (a profile or instrumentation shows it).
6. The workload resembles production. A micro-benchmark supports a micro claim only.
7. Outputs of baseline and candidate are identical on the benchmark input, and tests pass.
8. Costs are stated: memory, added code, added state, portability, readability.

Missing items 1 to 4: **unverified**. Missing 5 to 8: **partial**.

If the claim is unverified and you can run the code, run the measurement yourself and replace the claim with the numbers. Numbers from another machine, an old run, a blog post or model memory are not evidence. Benchmark audits show such numbers often do not reproduce. `[ST]`

## Step 3: answer the argument, not the slogan

| Argument | Assessment |
|---|---|
| "Premature optimisation is the root of all evil." | The maxim targets micro-tuning of code not known to matter. It does not cover structural decisions that fix the performance ceiling. Ask which one is under discussion. `[M]` |
| "Only hot spots matter; profile later." | True when cost is concentrated. False when the architecture spreads cost evenly, so that no single hot spot exists. Check for lock-in (step 1). `[M]` |
| "Developer time costs more than machine time." | Valid for cold code. For hot code, multiply the cost by users and runs first. `[C]` |
| "Hardware is fast enough now." | Compare against what the hardware can do, not against patience. A large gap between achieved and achievable throughput is waste even if "fast enough". `[M]` |
| "X is always faster than Y." | A context-free rule. Require a measurement in this context. `[M]` |
| "It is O(n) instead of O(n squared)." | Check n and the constants. For small n the simpler code often wins. `[B]` `[GE]` |
| "The compiler will optimise it." | Verify in the generated code or with a measurement. |
| "It is I/O bound, so the code does not matter." | Verify with a profile. Count round trips; N+1 access patterns are code problems. |
| "We added a cache / pool / threads and it is faster." | Check the measurement without it, the invalidation or synchronisation correctness, and memory. Extra state is a cost. `[H]` |
| "The benchmark shows 10x." | Check input order (sorted input flatters branch prediction), dead-code elimination, and whether the benchmark matches production. |
| "This is cleaner, performance is secondary." | Fine for cold code. For hot code ask for the measured cost of the cleaner form; sometimes it is zero, sometimes large. `[C]` |

## Step 4: decide

| Class | Claim status | Decision |
|---|---|---|
| Hot | Verified, gain exceeds noise, costs acceptable | Accept |
| Hot | Unverified | Measure, then decide. Do not merge on assertion |
| Hot | Design ignores performance | Raise now; lock-in is expensive later |
| Warm | Change removes needless work at no complexity cost | Accept without a benchmark; make no numeric claim |
| Warm or cold | Change adds complexity for speed | Reject unless a measurement shows a user-visible gain |
| Any | Gain within noise | Reject the complexity; keep the simpler version |
| Any | Faster but output differs | Reject |

Simplicity outweighs a marginal speed gain. `[H]` A structural decision that caps performance outweighs short-term convenience in hot code. `[M]`

## Verdict format

```
Claim:     <the statement being judged>
Class:     hot | warm | cold  (<reason>)
Evidence:  verified | partial | unverified  (<what is missing>)
Measured:  baseline <x>, candidate <y>, <method>   (or "not measured: <why>")
Costs:     <memory, lines, state, portability>
Verdict:   accept | accept with changes | reject
Reason:    <one or two sentences>
```

## When not to apply

- No performance statement is being made and the code is cold: do not start a performance discussion.
- A formal performance gate already exists: its result is the evidence.
- Safety, security or correctness is in question: settle that first.

## Self-check before finishing

- The code was classified with a stated reason.
- Every claim is marked verified, partial or unverified against the eight points.
- Any number quoted was measured in this session or is labelled with its source and marked as not reproduced.
- The verdict follows the decision table.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/evidence.md`: the sources for each argument, including the Muratori and Martin exchange, the cited company rewrites and the benchmark-reliability studies.
