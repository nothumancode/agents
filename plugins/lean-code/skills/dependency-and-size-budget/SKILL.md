---
name: dependency-and-size-budget
description: Keeps a codebase small and its dependency list short by applying an explicit decision procedure before adding any package, framework, layer or large block of code, and by tracking code size with a comment-aware counter. Use whenever about to add or import a third-party library, framework, SDK, plugin or tool; when scaffolding a project; when a change adds much more code than the feature seems to need; when asked to simplify, slim down, reduce bloat, audit dependencies or set a line budget; and when reviewing a diff for unnecessary code. Applies to Python, TypeScript/JavaScript, Rust, Go, Swift, C and C++.
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Dependency and size budget

Every dependency and every line is something that must be built, read, debugged, secured and upgraded for as long as the project lives. Small systems can be understood end to end, and a system that one mind can hold is easier to change correctly. Machine-written code tends to grow: it reaches for packages by habit (sometimes packages that do not exist), adds layers, and rarely deletes. This skill sets the default to "add nothing" and makes each addition a decision with a recorded reason.

You are expected to make these decisions yourself. Record dependencies added or removed and net lines changed in the change description.

**Priority order.** (1) Explicit instructions from the user or repository (approved dependency lists, mandated frameworks). (2) Security and correctness. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## Part 1: dependencies

### Rules

1. **Default to no new dependency.** `[3W]`
2. **Never invent a package name, version or API.** Before writing an import, confirm the package exists in the registry under that exact name, and read its real API from the installed source or official documentation. `[GE]`
3. **Take the smallest surface.** Import one function; do not adopt a framework to get it. `[GE]`
4. **Reuse vetted libraries for hard, hostile or security-critical domains.** Do not write your own cryptography. `[GE]`
5. **Count the transitive cost,** not just the direct one. `[M]` `[H]`
6. **Remove a dependency** when your change makes it unnecessary. `[H]`

### Decision procedure for a new dependency

Go through the steps in order. Stop at the first that applies.

| Step | Question | If yes |
|---|---|---|
| 1 | Does the standard library, the platform, or a dependency already in the project do this? | Use it |
| 2 | Is this a domain where subtle errors are dangerous or the specification is large? (cryptography, TLS, authentication protocols, parsing untrusted complex formats such as images, fonts, PDF or video, compression, time zones, Unicode segmentation and normalisation, database drivers, float parsing and printing) | Use a vetted, maintained library. Go to step 4 |
| 3 | Can you write the needed part in a small amount of code you fully understand (rule of thumb: under about 150 lines, no tricky edge cases)? | Write it |
| 4 | Verified: exists under this exact name; maintained (recent release, issues answered); licence compatible; transitive count acceptable; no known unpatched advisory | Add it, pinned, with one line in the change description saying why |
| 5 | Otherwise | Do not add it. Report the gap |

Commands for checking existence, versions and transitive trees in each ecosystem are in `references/ecosystems.md`.

### Wrapping and layering

- Do not wrap a dependency "in case we swap it". Add the wrapper when a second implementation exists. `[3W]`
- Count layers between the caller and the work. Each one that only forwards or reshapes is a candidate for removal. `[M]` `[H]`

## Part 2: code size

### Rules

7. **Size is a proxy for complexity. Track it; do not target it line by line.** It matters at orders of magnitude: ten thousand lines versus a million. `[H]`
8. **Count logical code lines** (no blanks, no comments, no docstrings). Then nobody gains by deleting comments. `[H]`
9. **No golf.** Reducing size means removing meaning that is not needed (dead code, unused options, duplicate logic, pass-through layers). It never means packing more onto a line, clever operators or shorter names. Keep the line-length limit and one statement per line. `[H]` `[M]`
10. **Deletion is progress** when behaviour is preserved. Remove dead code, unused parameters, unused flags and single-use abstractions in the path of your change. `[H]` `[GE]`
11. **Prefer the refactor that makes the feature small.** If a feature needs a large diff, first land a behaviour-preserving refactor, then the small feature. Keep them as separate changes. `[H]`
12. **Keep diffs small and single-purpose.** Do not mix reformatting, renames or drive-by changes into a functional change. `[H]`

### Procedure

1. Before the change, record the baseline:
   `python3 scripts/count_code_lines.py <source-dir>`
2. Make the change.
3. Count again. Report lines before, after, and net.
4. If net growth is much larger than the feature warrants, look for: duplicated blocks, options no caller uses, wrappers, defensive branches for states that cannot occur, generated boilerplate.
5. For a project that wants a hard budget, add the counter to CI:
   `python3 scripts/count_code_lines.py src --max 20000`
   The command exits with status 1 above the budget. Raise the budget deliberately, in its own change.

The script supports Python (token-aware, docstrings excluded) and comment-stripping for C, C++, Rust, Go, TypeScript, JavaScript, Swift, Java, Kotlin, C# and Zig. Run it with `--help` for options (`--by-dir`, `--exclude`, `--json`).

## What "needless code" looks like in a diff

| Pattern | Action |
|---|---|
| Config option, parameter or flag no caller sets | Delete |
| Interface or base class with one implementation | Inline |
| Wrapper function that only forwards arguments | Call the target |
| `try`/`catch` that logs and continues, or re-raises unchanged | Remove; let the error surface |
| Validation of states the type system or caller already rules out | Remove; assert at the boundary once |
| Comments that restate the code | Remove; keep comments that explain why |
| A second copy of an existing helper | Use the existing one |
| New utility module with one function used once | Put the code at the use site |
| Backwards-compatibility shim nobody asked for | Remove |

## When not to apply

- Security-critical or specification-heavy domains: reuse (step 2). A small hand-written replacement is the wrong saving.
- A repository with an approved-dependency policy or a mandated framework: follow it.
- Do not strip a dependency from code you were not asked to change.
- Do not treat the line count as a score. A clearer version that is slightly longer is better than a dense one.
- Generated code, vendored code and test fixtures are outside the budget; exclude them from the count.

## Self-check before finishing

- Every new import resolves to a package that was verified to exist, at a pinned version.
- Each added dependency has a one-line reason and passed the decision procedure.
- Net lines and dependency changes are reported.
- No line was made denser to save lines.
- The diff has one purpose.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/ecosystems.md`: verification commands, transitive-tree commands and standard-library coverage for Python, JavaScript/TypeScript, Rust, Go, Swift and C/C++.
- `references/evidence.md`: sources, tinygrad's rules and line-budget history, counter-arguments.
- `scripts/count_code_lines.py`: the counter.
