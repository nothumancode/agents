---
name: data-first-variants
description: Models "one of several kinds" as plain tagged data with a switch or match, and uses lookup tables and contiguous arrays instead of class hierarchies and virtual dispatch. Use whenever designing or reviewing types for variants, entities, events, messages, commands, AST nodes, shapes, states or anything where inheritance, subclasses, visitors, interfaces or polymorphism are being considered; and when deciding how to store many records. Covers sum types in Rust and Swift, discriminated unions in TypeScript, dataclasses with match in Python, tagged structs in Go, C and C++. Use even if the user only says "add a new type of X".
metadata:
  tier: "A (language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Data-first variant modelling

When code handles a closed set of kinds, there are two ways to organise it. Group by type: one class per kind, each implementing every operation. Or group by operation: one function per operation, containing every kind. Grouping by operation puts all the cases next to each other, so shared structure becomes visible and the compiler can merge, inline and vectorise the paths. Grouping by type hides the cases from each other and from the compiler.

You are expected to choose the representation yourself. State the choice and the reason in the change description.

**Priority order.** (1) Explicit instructions from the user or repository. (2) The language's safety model and idioms. (3) The rules below.

**Evidence labels.** `[3W]` Muratori, Blow and Hotz agree. `[2W]` two of them. `[M]` `[B]` `[H]` one of them. `[C]` contested. `[ST]` empirical study. `[GE]` general engineering practice, not attributed.

## Step 1: is the set closed or open?

| Question | Answer | Representation |
|---|---|---|
| Do you own every variant, and are they all known when the program is built? | Yes | Tagged data plus switch/match (this skill) |
| Must code you do not control add variants (plugins, third-party extensions, user scripts)? | Yes | Interface, trait or protocol at that boundary only `[C]` |
| Do you add operations more often than kinds? | Yes | Tagged data: a new operation is one new function |
| Do outsiders add kinds more often than you add operations? | Yes | Interface: a new kind is one new implementation |

Most application code is the first row. Choose the interface only when the second or fourth row is a present fact.

## Rules

1. **Closed set: use tagged data.** A tag (enum) plus a plain record. Use the language's sum type where it has one. `[M]`
2. **One function per operation, all cases inside it.** Use `switch`/`match` with exhaustiveness checking. Do not add a default branch that hides a missing case. `[M]` `[GE]`
3. **Look for the shared formula.** When the cases of a switch differ only by constants, replace the switch with a table indexed by the tag. `[M]`
4. **Store by value, contiguously.** One array of same-size records. Avoid an array of pointers to separately allocated objects of different sizes. `[M]`
5. **Tolerate a few unused fields.** A flat record where some kinds ignore a field is acceptable when it keeps one size and one loop. Split out a payload only when it is large or rare. `[M]`
6. **Make tag zero mean "none" or "invalid".** Zero-initialised memory is then a valid, harmless value. `[M]` (observed practice in his code; not found as a named principle)
7. **Refer by index or ID across systems.** Indices survive reallocation, serialise trivially and do not create ownership tangles. `[GE]`
8. **Draw boundaries around systems, not domain nouns.** Encapsulate the renderer, the storage layer, the physics step. Do not build a compile-time hierarchy that mirrors the problem domain (`Animal > Dog`, `Document > Invoice`). `[M]`
9. **For bulk numeric work, split hot fields into parallel arrays** (struct of arrays) so each loop touches only the data it needs. `[2W]`
10. **Keep the tag stable when serialised.** Give explicit numeric or string values to tags that are stored or sent. `[GE]`

## Procedure

1. List the kinds and the operations. Put them in a small grid. Note which cells share logic.
2. Answer step 1 (closed or open).
3. Closed: define the tag and the record. Write each operation as one function with all cases.
4. Read the cases side by side. If they share a formula, build the table (rule 3).
5. Choose storage: one contiguous array by value. If one operation dominates and touches few fields, split those fields out (rule 9).
6. Turn on the compiler or linter check for exhaustiveness (see `references/languages.md`).

## Example: from hierarchy to table

Structure follows Muratori's 2023 benchmark; the code is original.

Hierarchy (group by type): each shape is a heap object behind a pointer; the loop makes an indirect call per element.

```cpp
struct shape_base { virtual ~shape_base() {} virtual float Area() const = 0; };
struct square : shape_base { float Side; float Area() const override { return Side * Side; } };
struct circle : shape_base { float Radius; float Area() const override { return 3.14159265f * Radius * Radius; } };
// std::vector<shape_base *> Shapes;  for (auto *S : Shapes) Sum += S->Area();
```

Tagged data (group by operation): all cases visible in one place.

```c
typedef enum { Shape_None, Shape_Square, Shape_Rectangle, Shape_Triangle, Shape_Circle, Shape_Count } shape_kind;
typedef struct { shape_kind Kind; float Width, Height; } shape;      /* square and circle store the same value twice */

static float ShapeArea(shape S) {
    switch (S.Kind) {
        case Shape_Square:    return S.Width * S.Height;
        case Shape_Rectangle: return S.Width * S.Height;
        case Shape_Triangle:  return 0.5f * S.Width * S.Height;
        case Shape_Circle:    return 3.14159265f * S.Width * S.Height;
        case Shape_None: case Shape_Count: break;
    }
    return 0.0f;
}
```

Table: every case is `coefficient * Width * Height`, so the switch becomes data.

```c
static const float AreaCoeff[Shape_Count] = { 0.0f, 1.0f, 1.0f, 0.5f, 3.14159265f };
static float ShapeAreaTable(shape S) { return AreaCoeff[S.Kind] * S.Width * S.Height; }
```

Muratori's reported figures for this progression on his 2023 machine: about 35 cycles per shape (hierarchy), 24 (switch), about 3.0 to 3.5 (table). They show direction, not constants. Measure your own case.

## Language summary

| Language | Closed-set form | Exhaustiveness |
|---|---|---|
| Rust | `enum` + `match` | Compiler; avoid `_ =>` on your own enums |
| Swift | `enum` with associated values + `switch` | Compiler; avoid `default` |
| TypeScript | Discriminated union + `switch` | `never` assignment in `default` |
| Python | Dataclasses or `Enum` + `match`, or a dispatch table | `typing.assert_never` with a type checker |
| Go | Struct with a `Kind` field + `switch`; or sealed interface + type switch | Linter only |
| C | `enum` + struct (+ `union`) + `switch` | `-Wswitch` with no `default` |
| C++ | Same as C; `std::variant` when value semantics for non-trivial payloads are required | `-Wswitch`; `std::visit` |

Read `references/languages.md` for complete examples, storage advice and dispatch costs per runtime.

## Review flags

- A base class or interface with a fixed, known set of implementations, all in the same codebase.
- A visitor pattern over a closed set.
- `instanceof`/`isinstance`/type-switch chains with a silent default.
- An array of pointers to polymorphic objects iterated in a hot loop.
- Subclasses that override one method to return a constant (that constant is table data).
- A hierarchy that mirrors domain nouns.

Outside hot paths, raise these as clarity or structure findings, not performance findings.

## When not to apply

- Open extension by third parties is a present requirement: use an interface at that boundary.
- The framework dictates the shape (UI component classes, ORM models): follow it.
- Variant payloads are very different in size and one is huge: box or separate the large one instead of inflating every record.
- In object-centred ecosystems (Java, C#), follow team convention unless the code is measured hot; sealed types and pattern matching there express the same idea.

## Self-check before finishing

- Closed or open was decided explicitly.
- Each operation has one function with all cases, and a missing case fails the build or the linter.
- No default branch swallows unknown kinds silently.
- Records are stored by value in one array unless there is a stated reason.
- Tag zero is harmless.
- Stored or transmitted tags have explicit values.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `references/languages.md`: full examples for Rust, Swift, TypeScript, Python, Go, C and C++, with dispatch and layout costs per runtime.
- `references/evidence.md`: benchmark figures, the historical argument, counter-arguments.
