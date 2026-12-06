# Memory by lifetime: per-language mechanics

All code is original and illustrative. Runtime notes are general engineering knowledge `[GE]`; confirm with a profile when they decide a design.

Contents: C · C++ · Rust · Go · TypeScript and JavaScript · Python · Swift

## C

A minimal arena. One block, a used counter, release by assignment.

```c
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct { uint8_t *base; size_t size, used; } arena;

/* align must be a power of two; base is assumed aligned for the largest type used. */
static void *arena_push(arena *a, size_t size, size_t align) {
    size_t at = (a->used + (align - 1)) & ~(align - 1);
    assert(at + size <= a->size);
    a->used = at + size;
    return memset(a->base + at, 0, size);          /* zero is the valid initial state */
}
#define push_array(a, T, n) ((T *)arena_push((a), sizeof(T) * (n), _Alignof(T)))
#define push_struct(a, T)   push_array(a, T, 1)

/* Everything allocated while handling one request is released by one assignment. */
static size_t handle_request(arena *scratch, const char *body) {
    size_t mark = scratch->used;
    size_t len = strlen(body);
    char *copy = push_array(scratch, char, len + 1);
    memcpy(copy, body, len);
    size_t *offsets = push_array(scratch, size_t, len + 1);
    size_t count = 0;
    for (size_t i = 0; i < len; ++i) if (copy[i] == ' ') offsets[count++] = i;
    scratch->used = mark;                          /* copy and offsets are gone */
    return count;
}
```

Use one arena per lifetime: a permanent arena created at start-up, a session arena cleared when the session ends, a request or frame arena cleared each unit, and a scratch region restored with a mark as above.

## C++

- Arenas work for trivially destructible data. Objects placed in an arena do not have destructors run when it resets; do not place types that own other resources there.
- At boundaries, standard containers are fine: call `reserve`, reuse with `clear()` (capacity is kept), pass by reference.
- The standard library has a bump allocator (`std::pmr::monotonic_buffer_resource`) that containers in `std::pmr` can use. It gives per-request release with standard containers.
- `std::shared_ptr` is for lifetimes that really are shared and unpredictable. Using it by default hides the lifetime decision and adds atomic reference counting.

```cpp
#include <cstddef>
#include <vector>

struct tokenizer {
    std::vector<std::size_t> Offsets;              // lives as long as the tokenizer
    std::size_t Split(const char *Text, std::size_t Length) {
        Offsets.clear();                           // keeps capacity: no allocation after warm-up
        for (std::size_t I = 0; I < Length; ++I) if (Text[I] == ' ') Offsets.push_back(I);
        return Offsets.size();
    }
};
```

## Rust

Ownership is the lifetime model. Reuse storage by keeping it in the owner.

```rust
pub struct Parser {
    lengths: Vec<u32>,       // session lifetime: reused by every parse call
    scratch: String,
}

impl Parser {
    pub fn new() -> Self {
        Self { lengths: Vec::with_capacity(1024), scratch: String::with_capacity(256) }
    }

    pub fn parse(&mut self, input: &str) -> &[u32] {
        self.lengths.clear();                      // keeps capacity
        for word in input.split_whitespace() {
            self.scratch.clear();
            self.scratch.push_str(word);
            self.scratch.make_ascii_lowercase();
            self.lengths.push(self.scratch.len() as u32);
        }
        &self.lengths
    }
}
```

Graphs and trees: store nodes in one `Vec` and link by index. No reference cycles, no `Rc<RefCell<...>>`, trivially serialisable.

```rust
#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub struct NodeId(u32);

pub struct Node { pub parent: Option<NodeId>, pub value: i64 }

#[derive(Default)]
pub struct Tree { nodes: Vec<Node> }

impl Tree {
    pub fn add(&mut self, parent: Option<NodeId>, value: i64) -> NodeId {
        self.nodes.push(Node { parent, value });
        NodeId(self.nodes.len() as u32 - 1)
    }
    pub fn get(&self, id: NodeId) -> &Node { &self.nodes[id.0 as usize] }
    pub fn depth(&self, mut id: NodeId) -> u32 {
        let mut d = 0;
        while let Some(p) = self.get(id).parent { id = p; d += 1; }
        d
    }
}
```

Arena crates (for example a bump allocator crate) fit per-request data with many small, interlinked allocations. Add one only when a profile shows allocation cost, and prefer a maintained crate to hand-written `unsafe`.

## Go

```go
package split

import (
	"bytes"
	"io"
	"sync"
)

// Fields are reused across calls: no allocation after warm-up.
type Splitter struct{ fields [][]byte }

func (s *Splitter) Split(line []byte) [][]byte {
	s.fields = s.fields[:0]
	for len(line) > 0 {
		i := bytes.IndexByte(line, ',')
		if i < 0 {
			s.fields = append(s.fields, line)
			break
		}
		s.fields = append(s.fields, line[:i])
		line = line[i+1:]
	}
	return s.fields // valid until the next Split call
}

// sync.Pool: only when a profile shows these buffers dominate GC work.
var bufPool = sync.Pool{New: func() any { return new(bytes.Buffer) }}

func Greet(w io.Writer, name string) error {
	b := bufPool.Get().(*bytes.Buffer)
	b.Reset() // never trust the previous user
	defer bufPool.Put(b)
	b.WriteString("hello, ")
	b.WriteString(name)
	_, err := w.Write(b.Bytes())
	return err
}
```

Notes:
- `make([]T, 0, n)` and `make(map[K]V, n)` when the size is known.
- A value that escapes to the heap costs an allocation. `go build -gcflags=-m` prints escape decisions.
- A small sub-slice keeps its whole backing array alive. Copy it out if the large array should be collected.
- The `arena` package experiment is on hold as of December 2026 (dated; check current status). Do not depend on it.

## TypeScript and JavaScript

```ts
// Request-lifetime scratch reused across calls; numeric data in typed arrays.
const scratch: number[] = [];

function topIndices(scores: Float64Array, threshold: number, out: Uint32Array): number {
  scratch.length = 0;                               // reuse, keep capacity
  for (let i = 0; i < scores.length; i++) if (scores[i]! >= threshold) scratch.push(i);
  const n = Math.min(scratch.length, out.length);
  for (let i = 0; i < n; i++) out[i] = scratch[i]!;
  return n;
}
```

Notes:
- Typed arrays are contiguous and unboxed. Allocate them once at the lifetime that owns the data.
- Short-lived small objects are cheap for a generational collector; removing them from non-hot code gains nothing. Pool objects only when a profile shows collector time.
- Retention: long-lived `Map`s and caches, event listeners and closures that capture large objects keep them alive. Give every cache an eviction rule.

## Python

```python
import numpy as np
from dataclasses import dataclass


@dataclass(slots=True)
class Reading:               # slots: no per-instance dict
    sensor: int
    value: float


def smooth(signal: np.ndarray, out: np.ndarray) -> None:
    """Write a 3-point moving average of signal into out without temporaries per element."""
    np.copyto(out, signal)
    out[1:-1] += signal[:-2]
    out[1:-1] += signal[2:]
    out[1:-1] /= 3.0


def read_values(lines):
    """Stream: one line in memory at a time."""
    for line in lines:
        sensor, value = line.split(",")
        yield Reading(int(sensor), float(value))
```

Notes:
- Preallocate (`[0] * n`, `bytearray(n)`, `np.empty(n)`) when the size is known; use `out=` parameters to reuse arrays.
- For bulk data prefer columns (arrays per field) to one object per row.
- Use generators to keep request-lifetime data from accumulating.
- Do not write object pools or allocators in Python. The interpreter overhead exceeds any gain.

## Swift

```swift
struct Tokenizer {
    private var offsets: [Int] = []

    mutating func split(_ text: [UInt8]) -> [Int] {
        offsets.removeAll(keepingCapacity: true)     // reuse storage
        for (i, byte) in text.enumerated() where byte == 0x20 { offsets.append(i) }
        return offsets
    }
}

func squares(_ n: Int) -> [Int] {
    var out: [Int] = []
    out.reserveCapacity(n)
    for i in 0..<n { out.append(i * i) }
    return out
}
```

Notes:
- Structs and enums are stored inline and need no reference counting. Class instances are heap allocated and reference counted on every copy of the reference.
- Arrays are copy-on-write. Mutating an array that another variable still references copies it; keep one owner while mutating.
- `withUnsafeMutableBufferPointer` removes bounds checks and exclusivity checks in measured hot loops. Use it narrowly.
- Swift examples in this bundle were not compiled.
