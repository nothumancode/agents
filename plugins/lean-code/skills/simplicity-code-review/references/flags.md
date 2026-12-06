# Review flags: how to confirm each one and what to propose

All examples are original and illustrative. For each flag: the confirming question, a short before/after, and the usual counter-case where the construct is justified.

Contents: A. Structure nobody needs yet · B. Code that does nothing useful · C. Duplication · D. Wasted work in hot paths · E. Claims and safety · F. Diff hygiene · Language-specific smells

## A. Structure nobody needs yet

### Interface with one implementation

Confirm: search the codebase for other implementations and for callers that depend on the interface rather than the concrete type. None: flag.

```ts
// Before
interface Clock { now(): number }
class SystemClock implements Clock { now(): number { return Date.now(); } }
function stamp(clock: Clock, msg: string): string { return `${clock.now()} ${msg}`; }

// After
function stampAt(nowMs: number, msg: string): string { return `${nowMs} ${msg}`; }
```

The "after" is also easier to test: pass a number. Justified when: a second implementation exists, or the boundary is a real plugin point.

### Generic with one use

```rust
// Before
pub fn total<T: Into<f64> + Copy>(xs: &[T]) -> f64 { xs.iter().map(|&x| x.into()).sum() }
// After (every caller passes f64)
pub fn total_f64(xs: &[f64]) -> f64 { xs.iter().sum() }
```

### Factory, builder or registry for one product

```python
# Before
class ParserFactory:
    _registry = {}

    @classmethod
    def register(cls, name):
        def wrap(klass):
            cls._registry[name] = klass
            return klass
        return wrap

    @classmethod
    def create(cls, name, **options):
        return cls._registry[name](**options)

# After
def parse_csv(text, delimiter=","):
    return [line.split(delimiter) for line in text.splitlines() if line]
```

### Pass-through wrapper

Confirm: the wrapper adds no logic, no error translation that callers use, and no second implementation. Propose calling the target directly.

### Unused option

Confirm: search for call sites that pass the option. None: delete the parameter and the branch it controls.

### Domain-noun hierarchy

Confirm: the subclasses form a closed set owned by this codebase, and operations are spread across them. Propose a tag plus one function per operation with all cases, or a table when the cases differ only by constants.

### Organisational boundary

Confirm: the module split matches team ownership but data crosses it on every call and is reshaped on each crossing. Report the cost (layers, conversions). Do not restructure across teams inside a feature change; raise it.

## B. Code that does nothing useful

### Catch and continue

```python
# Before
def load_settings(path):
    try:
        with open(path) as handle:
            return json.load(handle)
    except Exception as exc:
        logger.error("failed to load settings: %s", exc)
        return {}

# After: the caller cannot run without settings, so let the error surface
def load_settings(path):
    with open(path) as handle:
        return json.load(handle)
```

Justified when: the caller has a real recovery (a default that is correct, a retry with a limit) and the handled error type is specific.

### Checks for impossible states

```go
// Before
func area(w, h float64) (float64, error) {
	if math.IsNaN(w) || math.IsNaN(h) {
		return 0, errors.New("nan input")
	}
	return w * h, nil
}

// After: validate once where data enters the program; inner code trusts it
func area(w, h float64) float64 { return w * h }
```

Justified at trust boundaries: user input, network data, file contents, foreign-function boundaries.

### Comments that restate code

Remove `// increment i`. Keep comments that say why, record a constraint, cite a source, or warn about a non-obvious consequence.

## C. Duplication

### Same logic twice

Confirm: both copies would change for the same reason. Propose one function shaped by both uses. If they would change for different reasons, leave them and say so.

### Hand-synchronised values

```c
/* Before */
static const char *Names[] = { "red", "green", "blue" };
#define NAME_COUNT 3                       /* must be edited when Names changes */

/* After */
static const char *Names[] = { "red", "green", "blue" };
#define NAME_COUNT (sizeof(Names) / sizeof(Names[0]))
```

## D. Wasted work in hot paths

First establish scale: how many items, how often. Then look inside the loop.

```go
// Before: one query per order (N+1)
for _, o := range orders {
	row := db.QueryRow("SELECT email FROM users WHERE id = ?", o.UserID)
	_ = row.Scan(&o.Email)
}
// After: one query for all ids, then a map lookup per order
```

```rust
// Before: allocation and dynamic dispatch per item
// fn total(shapes: &[Box<dyn Shape>]) -> f32 { shapes.iter().map(|s| s.area()).sum() }
// After: enum by value and a match, or a table
```

Speculative caches, pools and threads: ask for the measurement. No measurement: propose removing them.

## E. Claims and safety

### Weakened tests

Look in the diff for: deleted assertions; `skip`, `xfail`, `ignore`, `.only`; widened tolerances; expected values changed to match new output without explanation; conditions added to production code that detect the test. Any of these with a failing-then-passing history is a blocker until explained.

### Bug fix without a failing test

Check out the test alone against the old code. It must fail. If it passes, it does not test the fix.

### Unverified performance claim

Ask: where is the baseline, measured on the same machine in the same session, with an optimised build and realistic input? Absent: run it if you can; otherwise mark the claim unverified and remove it from the description.

### Unknown dependency

Check the manifest and the registry for the exact package name. An import that resolves to nothing, or to a different package than intended, is a blocker.

### Mock-only tests

A test that sets up mocks and then asserts that the mocks were called proves only that the code calls what it calls. Propose a test through the public entry point with real data.

## F. Diff hygiene

- Split refactor from behaviour change. Each should be reviewable alone.
- A reduction in lines achieved by longer lines, nested ternaries, chained calls or removed names is golf. Ask for the readable form.
- If the feature was squeezed around an unsuitable structure, propose the prerequisite refactor that would make the feature a small change.

## Language-specific smells

| Language | Smell |
|---|---|
| C / C++ | `new` per item; `shared_ptr` by default; virtual in inner loops; templates and macros hiding simple code; headers that include the world |
| Rust | `.clone()` to quiet the borrow checker; `Arc<Mutex<_>>` by default; trait objects for closed sets; `unwrap()` on input paths; async with no concurrent I/O |
| Python | Classes with no state; ABCs with one subclass; bare `except`; `**kwargs` forwarding; row-wise loops over data frames |
| TypeScript | `any` to silence errors; `IFoo` per class; spread in reducers; needless `async`; type gymnastics for one shape |
| Go | Interface beside its only implementation; errors wrapped at every level with no added context; goroutines with no owner; `interface{}` parameters |
| Swift | Protocols with one conformer; classes where structs fit; `any` existentials in hot code; force unwraps on input paths |
