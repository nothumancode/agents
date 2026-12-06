# Non-pessimised code: per-language forms of needless work

The lists are general engineering practice `[GE]`, organised by the items in the skill. They are not rules from Muratori, Blow or Hotz. Runtime behaviour changes between versions: when a point decides a design, confirm it with a measurement.

Contents: C and C++ · Rust · Python · TypeScript and JavaScript · Go · Swift

## C and C++

| Needless work | Do instead |
|---|---|
| `malloc`/`new` per item | Allocate a block once; reserve `std::vector` capacity; group by lifetime |
| `std::string` and large structs passed or returned by value in loops | Pass pointer plus length, `const&` or `std::string_view` |
| `std::function`, virtual calls or function pointers in inner loops | Switch on a tag, or lift the dispatch outside the loop |
| `std::map`/`std::unordered_map` for small fixed sets | Array or sorted array |
| `std::shared_ptr` copies in loops (atomic reference count) | Pass a raw pointer or reference for the duration of the call |
| `printf`/`iostream` per item; `std::endl` (flushes) | Format into a buffer; write once; use `'\n'` |
| `strlen` in a loop condition; repeated lookups of the same key | Compute once |
| Exceptions thrown in normal operation | Return a result value |

```c
/* Before: one allocation and one write call per record. */
for (size_t i = 0; i < count; ++i) {
    char *line = malloc(64);
    int n = snprintf(line, 64, "%u,%u\n", rec[i].id, rec[i].value);
    fwrite(line, 1, (size_t)n, out);
    free(line);
}

/* After: one buffer, one write per 64 KiB. */
static char buf[1 << 16];
size_t used = 0;
for (size_t i = 0; i < count; ++i) {
    if (sizeof(buf) - used < 32) { fwrite(buf, 1, used, out); used = 0; }
    used += (size_t)snprintf(buf + used, sizeof(buf) - used, "%u,%u\n", rec[i].id, rec[i].value);
}
fwrite(buf, 1, used, out);
```

## Rust

| Needless work | Do instead |
|---|---|
| `.clone()` to satisfy the borrow checker | Borrow; restructure ownership; pass slices |
| `collect()` into a `Vec` only to iterate again | Chain the iterator |
| `format!`/`to_string()` per item | `write!` into one reused `String` |
| `Box<dyn Trait>` per item | `enum` with `match`, or generics |
| Indexing with bounds checks in a hot loop | Iterators, `chunks_exact`, or slice once before the loop |
| `Vec::new()` then many pushes | `Vec::with_capacity(n)`; `clear()` and reuse |
| `println!` per line (locks stdout each call) | Lock once and wrap in `BufWriter` |
| `Arc<Mutex<T>>` touched per item | Partition data; lock once per batch |
| Measuring a debug build | Always measure with `--release` |

```rust
use std::io::{self, BufWriter, Write};

pub struct Rec { pub id: u32, pub value: u32 }

// Before: a new String per record and a stdout lock per line.
pub fn dump_slow(recs: &[Rec]) {
    for r in recs {
        let line = format!("{},{}", r.id, r.value);
        println!("{line}");
    }
}

// After: one lock, one buffer, no per-record allocation.
pub fn dump(recs: &[Rec]) -> io::Result<()> {
    let mut out = BufWriter::new(io::stdout().lock());
    for r in recs {
        writeln!(out, "{},{}", r.id, r.value)?;
    }
    out.flush()
}
```

## Python

In CPython the interpreter loop is the main cost. The non-pessimised form usually moves the loop into a built-in, a comprehension, or a vectorised library.

| Needless work | Do instead |
|---|---|
| Python-level loops over large numeric data | NumPy or another vectorised library; built-ins (`sum`, `min`, `sorted`) |
| One object per row (dataclass, dict) for bulk data | Columns: arrays or lists per field |
| `x in some_list` inside a loop | `set` or `dict` built once |
| `s += piece` or `lst = lst + [x]` in a loop | `''.join(parts)`; `list.append` |
| ORM access that triggers one query per row (N+1) | One query with a join or `IN`; eager loading |
| `df.iterrows()` / row-wise `apply` | Column operations |
| `copy.deepcopy`, `json.loads(json.dumps(x))` | Build the new value directly |
| `logger.debug(f"...")` in hot code (formats even when disabled) | `logger.debug("... %s", value)` |
| Re-reading files, config or environment per call | Read once |
| Threads for CPU-bound work on a GIL build | Processes, or native/vectorised code |

```python
# Before: per-row objects and a Python-level loop.
def total_distance_slow(pairs):
    total = 0.0
    for p in pairs:                       # p is a dict per row
        dx = p["x1"] - p["x0"]
        dy = p["y1"] - p["y0"]
        total += (dx * dx + dy * dy) ** 0.5
    return total

# After: columns and one vectorised expression.
import numpy as np

def total_distance(x0, y0, x1, y1):       # four float64 arrays
    return float(np.hypot(x1 - x0, y1 - y0).sum())
```

```python
# Before: N+1 queries.
def emails_slow(db, order_ids):
    return [db.execute("SELECT email FROM users WHERE id = "
                       "(SELECT user_id FROM orders WHERE id = ?)", (oid,)).fetchone()[0]
            for oid in order_ids]

# After: one query.
def emails(db, order_ids):
    marks = ",".join("?" * len(order_ids))
    rows = db.execute(f"SELECT o.id, u.email FROM orders o JOIN users u ON u.id = o.user_id "
                      f"WHERE o.id IN ({marks})", list(order_ids)).fetchall()
    return dict(rows)
```

## TypeScript and JavaScript

| Needless work | Do instead |
|---|---|
| Spread in an accumulator: `{...acc, [k]: v}` or `[...acc, x]` (copies every iteration, quadratic) | Mutate a local `Map`, object or array, return it |
| `JSON.parse(JSON.stringify(x))` | Build the value directly; `structuredClone` only when a deep copy is required |
| `arr.includes`/`find` inside a loop over large data | `Set`/`Map` built once |
| Long `.map().filter().map()` chains on large arrays in hot paths | One loop |
| `await` inside a loop for independent calls | One batched request, or `Promise.all` with a concurrency limit |
| `async` on functions that do no I/O | Plain function |
| Objects with different shapes through one hot function | Same fields, same order, always initialised |
| Arrays of objects for large numeric data | Typed arrays, one per field |
| New closures, regexes or arrays per iteration | Create once outside the loop |
| DOM reads and writes interleaved | Batch reads, then writes |

```ts
type Row = { id: string; group: string; amount: number };

// Before: quadratic. Each step copies the whole accumulator.
function totalsSlow(rows: Row[]): Record<string, number> {
  return rows.reduce((acc, r) => ({ ...acc, [r.group]: (acc[r.group] ?? 0) + r.amount }),
                     {} as Record<string, number>);
}

// After: linear.
function totals(rows: Row[]): Map<string, number> {
  const out = new Map<string, number>();
  for (const r of rows) out.set(r.group, (out.get(r.group) ?? 0) + r.amount);
  return out;
}
```

## Go

| Needless work | Do instead |
|---|---|
| Heap allocation from escape (returned pointers, values stored in interfaces, captured variables) | Return values; pass a buffer in; check with `go build -gcflags=-m` |
| `fmt.Sprintf`/`fmt.Fprintf` per item | `strconv.Append*` into a reused `[]byte`; `bufio.Writer` |
| `string` to `[]byte` conversions in loops | Keep one representation |
| `append` growth | `make([]T, 0, n)` |
| `encoding/json` reflection on a hot path | Decode once at the boundary; consider generated or streaming decoding if measured |
| Interface method calls in inner loops | Concrete types; move dispatch outside the loop |
| A goroutine or channel send per small item | Batch; worker per chunk |
| `regexp.MustCompile` inside a function | Package-level variable |
| Unbuffered file or network writes | `bufio` |

```go
package dump

import (
	"bufio"
	"io"
	"strconv"
)

type Rec struct{ ID, Value uint32 }

// One buffer, no per-record allocation, no fmt.
func Dump(w io.Writer, recs []Rec) error {
	bw := bufio.NewWriter(w)
	line := make([]byte, 0, 32)
	for _, r := range recs {
		line = line[:0]
		line = strconv.AppendUint(line, uint64(r.ID), 10)
		line = append(line, ',')
		line = strconv.AppendUint(line, uint64(r.Value), 10)
		line = append(line, '\n')
		if _, err := bw.Write(line); err != nil {
			return err
		}
	}
	return bw.Flush()
}
```

## Swift

| Needless work | Do instead |
|---|---|
| Class instances in large arrays (reference counting, pointer chasing) | Structs stored inline |
| `any Protocol` existentials in hot loops | Generics (`some Protocol`) or concrete types |
| `String` indexing by offset in a loop (linear each time) | Iterate once; use `utf8` view or `Array(string.utf8)` |
| Appending without capacity | `reserveCapacity` |
| Bridging to `NSString`/`NSArray` per item | Stay in Swift types |
| Mutating a shared array copy (triggers copy-on-write) | Mutate the unique owner in place |
| `[Any]` and casts | Typed arrays or enums |
| Measuring a debug build | Measure with `-O` |

```swift
struct Rec { var id: UInt32; var value: UInt32 }

// Structs stored inline, capacity reserved, one pass.
func checksum(_ recs: [Rec]) -> UInt64 {
    var sum: UInt64 = 0
    for r in recs { sum &+= UInt64(r.id) &* 31 &+ UInt64(r.value) }
    return sum
}

func ids(_ recs: [Rec]) -> [UInt32] {
    var out: [UInt32] = []
    out.reserveCapacity(recs.count)
    for r in recs { out.append(r.id) }
    return out
}
```

Swift examples in this bundle were not compiled.
