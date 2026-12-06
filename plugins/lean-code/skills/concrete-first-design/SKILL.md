---
name: concrete-first-design
description: Designs and refactors code by writing the concrete case first and extracting an abstraction only after two real uses exist (Casey Muratori's "semantic compression"). Use whenever writing a new feature, module, class, helper, interface, trait, generic, base class, config option or plugin point; whenever refactoring duplicated or over-abstracted code; and whenever tempted to add flexibility "for later". Applies to any language (C, C++, Rust, Python, TypeScript, Go, Swift), even if the request never mentions abstraction or refactoring.
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Concrete-first design (semantic compression)

Abstractions designed before real uses exist are guesses about future requirements. The guess is usually wrong, and the wrong shape then has to be worked around or undone. Machine-written code tends to fail in two opposite ways: it adds speculative layers (interfaces, factories, options) and it copy-pastes instead of extracting. One rule fixes both: **no abstraction at one use; compress at the second.**

You are expected to make these calls yourself. Do not stop to ask approval for routine structure decisions. Record what you decided and why in the change description.

**Priority order.** (1) Explicit instructions from the user or the repository (AGENTS.md, style guides, an existing architecture). (2) The language's safety model and idioms. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed to the three.

## Rules

1. **Write the usage code first.** Before defining a function, type or API, write the call site you wish existed, in the place it will be used. Shape the definition to fit that call. `[M]`
2. **Implement the first case literally.** Do not add an interface, base class, trait, protocol, generic parameter, callback hook, config flag, factory, registry or plugin point until a second real caller needs it. `[3W]`
3. **Compress at the second real use.** When the same *meaning* appears a second time, extract it then. Two real uses tell you which parts vary and which do not. One use tells you nothing. `[M]`
4. **Compress meaning, not characters.** The goal is that each call site states only what is unique to it. Shorter text is a side effect. Never golf: no dense one-liners, clever operators or packed expressions to reduce line count. `[M]` `[H]`
5. **Build types bottom-up.** When several local variables always travel together, put them in one struct (a "shared stack frame"). Then turn the repeated actions on those variables into functions that take the struct. Useful types appear this way without up-front modelling. `[M]`
6. **Derive values; do not pre-declare them.** If a value can be computed from what the code already did (a row count, a total height, a buffer size), compute it afterwards. A value declared up front must be kept in sync by hand and will drift. `[M]`
7. **Keep single-use, sequential logic inline.** A step that runs once, in order, stays in the function that needs it. Extract a function when the logic is reused, or when it isolates a real concept with its own inputs and outputs. `[2W]` `[C]`
8. **Prefer the prerequisite refactor.** If a feature needs a large diff, first make a behaviour-preserving refactor that turns the feature into a small change. Ship the refactor separately. `[H]`
9. **Leave incidental duplication alone.** Two blocks that look alike but would change for different reasons are not duplicates. Merging them creates a wrong abstraction that later grows flags and branches. `[GE]`
10. **Undo a wrong abstraction by inlining it.** If an abstraction in the path of your change has one implementation and one caller, or is controlled by flags that select unrelated behaviour, inline it back into its callers, delete what each caller does not use, then compress again from the real code. `[GE]`

## Procedure

**A. Writing new code**

1. Write the call site (rule 1).
2. Write the most direct implementation that makes that call site work. Use concrete types.
3. Stop. Do not generalise. Do not add parameters no caller passes.

**B. A second instance appears**

1. Put the two instances side by side. List what is identical, what differs, and whether they would change together.
2. If they would change together: extract. Variables that travel together become a struct. Repeated actions become functions on it. The differences become parameters.
3. Check each call site. It should read like instructions to a person and contain only what is unique.
4. If they would not change together: leave both (rule 9) and add a one-line comment only if a reader would otherwise merge them.

**C. Touching over-abstracted code**

1. Count implementations and callers of the abstraction.
2. One implementation and one caller, inside your change path: inline it (rule 10). Outside your change path: leave it and mention it in your report.
3. Never widen the scope of a task to remove abstractions elsewhere.

## Extract or not: decision table

| Situation | Action |
|---|---|
| First and only use | Write it inline and concrete |
| Second use, same meaning, would change together | Extract now, shaped by both uses |
| Second use, looks similar, different reason to change | Keep separate |
| Third use of something you kept separate | Re-check; meaning may now be clear |
| "We might need to swap this later" | Do nothing. Swapping a concrete function later is cheap |
| Interface needed only so a test can mock it | Prefer testing through the real code with real data; add a seam only if the real dependency is slow, non-deterministic or external |
| Public API consumed by code you do not control | Design the surface deliberately, still starting from usage code |
| Framework requires a shape (component, model, handler) | Follow the framework |

## Worked example

Structure paraphrased from Muratori's UI example; the code here is original and illustrative.

Before: every panel repeats the layout arithmetic and hand-counts its rows.

```c
int row_count = 3;                                   /* hand-counted; drifts when rows change */
draw_rect(x, top, w, row_count * row_h);
float y = top;
if (draw_button(x, y, w, row_h, "Auto Snap")) do_auto_snap();   y -= row_h;
if (draw_button(x, y, w, row_h, "Reset"))     do_reset();       y -= row_h;
if (draw_button(x, y, w, row_h, "Recompute")) do_recompute();   y -= row_h;
```

After the second panel appeared: the variables that travelled together (`x`, `y`, `w`, `row_h`) became one struct, and the repeated actions became functions on it. The row count is derived at the end.

```c
panel_layout L = begin_panel(x, top, w, row_h);
if (push_button(&L, "Auto Snap")) do_auto_snap();
if (push_button(&L, "Reset"))     do_reset();
if (push_button(&L, "Recompute")) do_recompute();
end_panel(&L);                                       /* height = top - L.at_y, computed here */
```

Each call site now holds only unique information: the label and the action.

## Language traps (summary)

| Language | The premature abstraction to avoid |
|---|---|
| C / C++ | Class hierarchy or template for one concrete type; macro DSLs |
| Rust | Trait with one impl; generic `<T: Trait>` with one `T`; `Box<dyn Trait>` only for mocking; builders for small structs |
| Python | ABC with one subclass; `Manager`/`Factory` classes around one function; decorators or metaclasses for one use; `**kwargs` pass-through |
| TypeScript | `IFoo` interface per class; generic parameters used once; conditional or mapped types for one shape; DI containers |
| Go | Interface declared next to its single implementation; functional options for one option; one package per noun |
| Swift | Protocol with one conformer; generic constraints for one type; property wrappers for one property |

Read `references/languages.md` for before/after code in each language.

## When not to apply

- A public or versioned API with external consumers: design the surface on purpose. Still write usage code first.
- A repository with a mandated architecture: follow it, and note where it forces single-use abstractions.
- Open extension is a real, present requirement (third parties add implementations): an interface is the concrete need.
- Rule 7 in a codebase with an enforced small-function style: follow the codebase.

## Self-check before finishing

- Every new interface, trait, protocol, base class or generic parameter has at least two real users in this change or already in the codebase.
- No parameter, option or flag exists that no caller sets.
- No block of five or more lines with the same meaning appears twice in the diff.
- No value is declared up front that could be derived.
- Line count did not fall by making lines denser.
- The change description states which abstractions were added or removed and why.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/languages.md`: before/after examples and traps for C/C++, Rust, Python, TypeScript, Go and Swift. Read when writing in that language.
- `references/evidence.md`: sources, evidence strength, counter-arguments. Read when you must justify a decision or the rule seems not to fit.
