---
name: frame-agent-work
description: Turn the user’s rough request, voice note, or project idea into an actionable, testable task brief for an agent. Use when framing, scoping, or handing off new work, not to turn every quick question into a spec.
---
# Frame agent work
Keep the user's verbs and intent. Express the observed symptom separately from its suspected cause. Then write the desired outcome, the execution boundary, and the proof that would show the outcome was achieved. If the user explicitly asks for a tool, preserve it as a requirement and flag conflicts rather than silently substituting it. If he floats a tool, treat it as a candidate. Otherwise the implementing agent owns the how. Do not add a tooling decision for the user to make just because several tools could work.

Use this ordering when the work is substantial:
1. **Outcome:** Change X for Y so Z becomes possible or better.
2. **Evidence now:** Reproduction, current behavior, or known baseline. Label guesses.
3. **Boundary:** Preserve what matters; name the stage and any excluded actions.
4. **Acceptance:** Observable cases, negative cases that matter, test or benchmark environment and measures.
5. **Delivery:** Artifact, evidence, unverified paths, and release state.

Before choosing tooling, inspect the relevant project docs, manifests, lockfiles, scripts, and CI. Reuse the project’s existing tool where it meets the requirements (Bun project: use Bun, not npm). Prefer tools you can operate and verify confidently, but confirm meaningful choices against current official docs, release notes, or a small check with the pinned version. If replacing a tool materially improves the outcome, verify the benefit, migrate in-scope users, and remove obsolete dependencies, config, and lockfile entries. Keep both only for an intentional, documented transition or distinct need. See the [tooling checklist](references/rewrites.md#tooling-checklist).

Scope “done” separately from authorization. A task can meet its acceptance criteria without permission to push, merge or deploy. Treat shared quality checks as the definition of done, not as a substitute for behavior-specific acceptance. Keep quotes, hashes, or exact paths only when they let the next agent verify.

If ambiguity affects neither risk nor outcome, pick an assumption and keep working. If it changes what will be delivered or who will be affected, investigate first, then ask only the unresolved question. Do not turn an uncertain dictated name into a blocker when project details identify it; state the assumption. Read [examples](references/rewrites.md) for a benchmark or an executable criterion.
