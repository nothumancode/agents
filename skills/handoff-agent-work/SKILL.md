---
name: handoff-agent-work
description: Preserve the minimum actionable state between agents or projects. Use when changing owners, resuming in a fresh session, or assembling an attention queue for the user.
---
# Hand off agent work
Keep one durable record per workstream in the existing tracker. Do not make a new tracker if a project already has one. Store: stable workstream ID, intended outcome, current verified state, evidence pointer, next action and owner, and permission boundary. Include a test and a known gap when verification matters. Use the exact target or revision where it changes the next action.

Have one owner write each record. Use a monotonically increasing revision for updates; do not choose what is current by file modification time. When using a shared store, enforce a compare-and-swap or serialize writes there; a revision in a text file alone does not protect concurrent writers.

Classify states as in progress, blocked on an ordinary dependency, needs the user, or done. Only the third is part of the attention queue. Record the exact pending question, recommendation and default; include a real deadline if it changes action. An unanswered question must not grant permission. If verification and release are separate, keep them separate in the record.

When resuming, read goal, current state and evidence first. Open the linked details only when needed. Prefer a new owner taking the correct next action over a longer narrative. Acknowledge missing evidence rather than replaying side effects or guessing what “approved” meant.
