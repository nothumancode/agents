# Examples for framing work

## Agent latency
Reduce time to a usable response without reducing task completion. Compare unchanged baseline and candidate on the same model and task set. Measure start of turn, time between tools, end-to-end time, tool success, task success and tokens. Report run counts and one mechanism that explains the improvement. Keep only changes with reproducible gains. Parallelize only independent calls. Treat WebSockets as a candidate, not a requirement.

## Onboarding
When a first-time player opens Arcade, show the existing moves card once. When they later open Story, keep Story-only guidance without showing that card again. Check the reverse order and keyboard, touch, and controller paths. Deliver a focused patch and a short evidence matrix. Do not merge or deploy.

## A small prompt
“Explain why the request returns a successful status then times out. I need to know whether the stream is healthy and one check I can do next. Don’t change the service.” A full template is unnecessary.

## Tooling checklist

- **Read the repo first.** Check the package manager in its manifest and lockfile, then confirm the commands in CI. For a Bun repo that declares a `test` script, use `bun run test` if that is its configured invocation; do not initialize npm or introduce a second lockfile.
- **Use current evidence.** Check official docs, release notes or upstream source against the pinned version. Use a small local check if online docs describe a newer version. Familiarity helps execution; it does not prove a capability.
- **Reuse before adding.** If the existing animation library meets the need, use it. If it misses a requirement, compare on that requirement and show the evidence. If migrating, update the callers, dependencies, lockfiles and config, then check that the old imports and configuration are gone where intended. If both libraries must coexist, explain the reason and, for a migration, when the old one can be removed.
