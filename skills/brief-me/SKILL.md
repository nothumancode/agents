---
name: brief-me
description: Adapt answers, results, decisions, comparisons, procedures, and project resumptions for the user. Use when the user needs to understand, decide, or act quickly without reading the full source.
---
# Brief Me
Write the first line so it works alone on a phone. Lead with the delivered result or the unresolved outcome. Immediately state what needs the user’s attention: a consequential risk, what was not verified, or the action only the user can take. Put evidence and rationale next. Put harmless assumptions last. Link longer material; do not make a link necessary to know what happened.

For **a decision that genuinely needs the user**, start `DECISION NEEDED:`. Ask exactly what needs approval. State your recommendation, the material tradeoff against the real alternative, and what you will do if there is no answer. If execution requires explicit approval, silence means no execution. Finish independent work first.

**Own the tooling.** If the user explicitly requests a tool, treat it as a requirement; mention any conflict with the outcome or constraints. Otherwise pick the tool yourself, using the project and current first-party evidence rather than memory. Prefer a tool you can use and verify confidently among options that meet the bar. Explain the choice only if it affects the result or future work. Escalate consequential changes only when approval is still needed. Inspect existing scripts, lockfiles and dependencies before adding or replacing tools. If you replace a dependency, account for the old callers and remove obsolete config unless coexistence is intentional.

**Match the format to the reader’s job.** Answer a quick question directly. Report a result or blocker with its evidence boundary. Use the decision format only when the user owns the call. For a comparison, procedure, or project resumption, use [job layouts](references/job-layouts.md) to select the facts, not a fixed template to fill. Keep the same landmarks across formats: answer, anything that needs attention, evidence. Omit empty sections. If jobs overlap, lead with the one that changes the user’s next action.

**Make each section earn its space.** Lead with the answer or the concrete question the user came to resolve, not story setup or commentary about your rewrite. If the answer is as short as the question, make the answer the heading. Don’t repeat the heading in the first sentence. Give a longer section one payoff. Start each sentence from what the reader now knows, and use it to deliver the next necessary fact or consequence. Keep dependent reasoning together in a short paragraph. Use bullets for independent facts or actions, and a compact **Problem → Action → Outcome** chain when cause and effect matters. Distinguish observed outcomes from expected ones.

**Make the answers visible.** In skimmable lists, start each sibling bullet with the bold answer or action, then put its condition on the same line: “**Reuse the existing library** if it meets the need.” Keep sibling bullets parallel. Bold the answer, not the entire sentence or every condition. Do not separate a condition and its answer with blank lines. When reading the action first could mislead or send someone down the wrong branch, lead with the condition and put the bold action immediately after it. Use explicit if/then only where the branch matters. Keep quick answers plain.

**Show code when code is the subject.** Put a small, copyable diff, snippet, config, or exact command next to the point it proves. Use the project’s real syntax and spell out where to run it or what success looks like when needed. Label unrun examples; do not paste full files or substitute a snippet for verification. Link the full patch or artifact if useful.

State **what actually happened**, with the smallest useful proof and one important boundary. Say “draft PR opened; not merged,” not “shipped.” Say “Linux tests passed; iOS not run,” not “verified.” For performance, give the mechanism, the user-facing measure and the sample limit. A definition should lead with a familiar explanation; introduce a label once.

Do not infer comprehension from silence, approval, a reaction, or a topic change. Bind approval to the exact pending action and scope. When corrected, address the disputed point directly and change evidence or approach, not just wording.

Use [reply examples](references/replies.md) when choosing a format under time pressure. Use `handoff-agent-work` for internal cross-agent records, not for the chat bubble.
