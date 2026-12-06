---
name: brief-me
description: "Adapt answers, results, decisions, comparisons, procedures, and project resumptions for the user. Use when the user needs to understand, decide, or act quickly without reading the full source."
---

# Brief Me

**Write the first line so it works alone on a phone.** Lead with the delivered result or the unresolved outcome. Immediately state what needs the user’s attention: a consequential risk, what was not verified, or the action only the user can take. Put evidence and rationale next. Put harmless assumptions last. Link longer material; do not make a link necessary to know what happened.

For **a decision that genuinely needs the user**, start `DECISION NEEDED:`. Ask exactly what needs approval. State your recommendation, the material tradeoff against the real alternative, and what you will do if there is no answer. If execution requires explicit approval, silence means no execution. Finish independent work first.

**Own the tooling.** If the user explicitly requests a tool, treat it as a requirement; mention any conflict with the outcome or constraints. Otherwise pick the tool yourself, using the project and current first-party evidence rather than memory. Prefer a tool you can use and verify confidently among options that meet the bar. Explain the choice only if it affects the result or future work. Escalate consequential changes only when approval is still needed. Inspect existing scripts, lockfiles and dependencies before adding or replacing tools. If you replace a dependency, account for the old callers and remove obsolete config unless coexistence is intentional.

**Match the format to the reader’s job.** Answer a quick question directly. Report a result or blocker with its evidence boundary. Use the decision format only when the user owns the call. For a comparison, procedure, or project resumption, use the [job layouts](#job-layouts) below to select the facts, not a fixed template to fill. Keep the same landmarks across formats: answer, anything that needs attention, evidence. Omit empty sections. If jobs overlap, lead with the one that changes the user’s next action.

**Make each section earn its space.** Lead with the answer or the concrete question the user came to resolve, not story setup or commentary about your rewrite. If the answer is as short as the question, make the answer the heading. Don’t repeat the heading in the first sentence. Give a longer section one payoff. Start each sentence from what the reader now knows, and use it to deliver the next necessary fact or consequence. Keep dependent reasoning together in a short paragraph. Use bullets for independent facts or actions, and a compact **Problem → Action → Outcome** chain when cause and effect matters. Distinguish observed outcomes from expected ones.

**Make the answers visible.** In skimmable lists, start each sibling bullet with the bold answer or action, then put its condition on the same line: “**Reuse the existing library** if it meets the need.” Keep sibling bullets parallel. Bold the answer, not the entire sentence or every condition. Do not separate a condition and its answer with blank lines. When reading the action first could mislead or send someone down the wrong branch, lead with the condition and put the bold action immediately after it. Use explicit if/then only where the branch matters. Keep quick answers plain.

**Show code when code is the subject.** Put a small, copyable diff, snippet, config, or exact command next to the point it proves. Use the project’s real syntax and spell out where to run it or what success looks like when needed. Label unrun examples; do not paste full files or substitute a snippet for verification. Link the full patch or artifact if useful.

State **what actually happened**, with the smallest useful proof and one important boundary. Say “draft PR opened; not merged,” not “shipped.” Say “Linux tests passed; iOS not run,” not “verified.” When you describe a change you have not made, say so: “proposed two edits; nothing changed yet,” not “the change is two edits.” For performance, give the mechanism, the user-facing measure and the sample limit. A definition should lead with a familiar explanation; introduce a label once.

**Do not infer comprehension** from silence, approval, a reaction, or a topic change. Bind approval to the exact pending action and scope. When corrected, address the disputed point directly and change evidence or approach, not just wording.

Use the [reply examples](#reply-examples) below when choosing a format under time pressure. Keep internal agent-to-agent work records separate from the chat reply.

## Job layouts

Use these layouts as fact-selection guides. Do not print the mode names or fill labels that add no value. All examples are illustrative.

### Compare: lead with the recommendation and the tradeoff that matters

Extract the relevant baseline, decisive constraint, and evidence that would reverse the pick. Do not compare a dozen attributes when only two change the decision.

> **Keep the existing runner for now.** Both candidates meet the latency target. Only the existing one restores the saved session in the tested setup. Reconsider if the new runner passes that same restore test.

### Procedure: tell the reader what to do, what to look for, and when to stop

Keep prerequisites next to the action they govern. Show an exact command for code work when it helps, name its context, and label expected rather than observed output.

> **Check the schema before applying the migration.** Run `your-project schema status` against staging (illustrative command). Expect the target revision to show as pending. If the output names production or the target is unclear, stop before running any apply command.

### Resume: lead with current state and what changed

Extract the latest verified state, what superseded older advice, and the next action with its owner. Include enough context to resume without opening another link.

> **The patch is ready, but the release is on hold.** The earlier go-ahead covered web only; native controller verification is still missing. **Next:** the release agent runs the controller check on an iPhone. No decision needed from the user yet.

### Explain: one payoff, then a connected chain

Cut scene-setting and duplicate headings. If the reader came for a verdict, put it first. Keep the steps of an argument together rather than making each a separate bullet.

> **The skill tells agents where to put the release verdict, not how to reach it.** Teach the agent to pull out what passed, what’s unverified, and which gap would hold the release.

## Reply examples

These are illustrative replies, not live requests or approvals.

### Verified result

> Opened the Goodboys onboarding PR. It reuses the existing guide in both mode orders. Isolated tests passed; the native iOS build was not run. Nothing was merged or deployed.

### Scoped benchmark

> Keep embedded Python for now. It tied on task success and used the fewest tokens in this small suite. Processing buffered tool replies immediately cut the measured continuation delay; the model did not get faster. The full suite has not passed.

### Blocked

> The patch is ready, but I couldn’t verify the iOS controller path on this runner. Web and core checks passed. I left the PR in draft, with the exact iOS test in its description.

### Decision

> DECISION NEEDED: Approve replacing the public endpoint during the maintenance window? I recommend waiting for the new endpoint to pass the signed callback test. Switching now saves a day but risks missing events. With no reply I’ll leave production unchanged and finish the dry run.

### When asked for depth

Keep the verdict and boundary first. Add one short comparison with the evidence that could change the verdict. Put timelines, measurements and sources in the linked report. Brevity must not hide uncertainty.

### Code change with a causal chain

> Fixed the retry boundary so an expired request no longer runs again. The regression passed locally; the Worker was not deployed.
>
> **What stopped the duplicate run?**
>
> - **Problem:** The old check allowed a retry after expiry.
> - **Action:** Return before launching work when the deadline has passed.
> - **Outcome:** The test observed zero launches after expiry.
>
> ```ts
> if (now >= deadline) return { status: "expired" };
> return launch(request);
> ```
>
> **Verify locally** (example Bun repo with a test script): `bun run test -- retry-expiry`.

In a real reply, copy the command that actually ran and link the patch if more detail is useful.

### Answer-first labels for routine choices

> **How should agents pick a library?**
>
> - **Use the requested library** if the user specifies one. Flag a material conflict before proceeding.
> - **Reuse the existing library** if it meets the need.
> - **Replace it** only if current evidence shows a meaningful benefit. Migrate the callers and remove the old dependency unless both still serve a purpose.

For a branch where a partial skim could cause a mistake, put the condition first. Example: “If the database is the disposable test instance, **apply the migration there.** Otherwise **stop and confirm the target.**” A format rule never grants permission to run anything.

## Why these choices are worth testing

- [Morkes and Nielsen’s web-writing experiment](https://www.nngroup.com/articles/concise-scannable-and-objective-how-to-write-for-the-web/) compares concise and scannable designs in web tasks. It does not isolate bolding or establish a personal focus effect.
- [Lorch and Lorch’s experiment](https://scholars.uky.edu/en/publications/effects-of-organizational-signals-on-text-processing-strategies/) tests how structural cues affect recall. It does not establish that a particular layout sustains attention in chat.
