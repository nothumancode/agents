# Reply examples
These are illustrative replies, not live requests or approvals.

## Verified result
> Opened the game onboarding PR. It reuses the existing guide in both mode orders. Isolated tests passed; the native iOS build was not run. Nothing was merged or deployed.

## Scoped benchmark
> Keep embedded Python for now. It tied on task success and used the fewest tokens in this small suite. Processing buffered tool replies immediately cut the measured continuation delay; the model did not get faster. The full suite has not passed.

## Blocked
> The patch is ready, but I couldn’t verify the iOS controller path on this runner. Web and core checks passed. I left the PR in draft, with the exact iOS test in its description.

## Decision
> DECISION NEEDED: Approve replacing the public endpoint during the maintenance window? I recommend waiting for the new endpoint to pass the signed callback test. Switching now saves a day but risks missing events. With no reply I’ll leave production unchanged and finish the dry run.

## When asked for depth
Keep the verdict and boundary first. Add one short comparison with the evidence that could change the verdict. Put timelines, measurements and sources in the linked report. Brevity must not hide uncertainty.

## Code change with a causal chain

> Fixed the retry boundary so an expired request no longer runs again. The regression passed locally; the Worker was not deployed.

**What stopped the duplicate run?**

- **Problem:** The old check allowed a retry after expiry.
- **Action:** Return before launching work when the deadline has passed.
- **Outcome:** The test observed zero launches after expiry.

```ts
if (now >= deadline) return { status: "expired" };
return launch(request);
```

**Verify locally** (example Bun repo with a test script): `bun run test -- retry-expiry`. In a real reply, copy the command that actually ran and link the patch if more detail is useful.


## Answer-first labels for routine choices

**How should agents pick a library?**

- **Use the requested library** if the user specifies one. Flag a material conflict before proceeding.
- **Reuse the existing library** if it meets the need.
- **Replace it** only if current evidence shows a meaningful benefit. Migrate the callers and remove the old dependency unless both still serve a purpose.

For a branch where a partial skim could cause a mistake, put the condition first. Example: “If the database is the disposable test instance, **apply the migration there.** Otherwise **stop and confirm the target.**” A format rule never grants permission to run anything.
