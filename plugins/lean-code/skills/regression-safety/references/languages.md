# Regression safety: per-language examples

All code is original and illustrative. The running example is a fast function checked against a simple reference (a differential test), which is the pattern that transfers best across languages. Tool names are general knowledge `[GE]`; check current status and flags in each tool's own documentation.

Contents: Python · Go · Rust · TypeScript · C and C++ · Swift · Golden files

## Python

Standard library only: a seeded differential test.

```python
import random


def run_length_encode(data: bytes) -> list[tuple[int, int]]:
    """Fast version under test."""
    out: list[tuple[int, int]] = []
    i, n = 0, len(data)
    while i < n:
        j = i
        while j < n and data[j] == data[i]:
            j += 1
        out.append((data[i], j - i))
        i = j
    return out


def run_length_decode(pairs: list[tuple[int, int]]) -> bytes:
    return b"".join(bytes([value]) * count for value, count in pairs)


def test_round_trip_random():
    rng = random.Random(12345)                      # seeded: failures replay
    cases = [b"", b"a", b"aaaa", bytes(range(256))]
    cases += [bytes(rng.choice(b"ab") for _ in range(rng.randrange(0, 64))) for _ in range(2000)]
    for data in cases:
        assert run_length_decode(run_length_encode(data)) == data, f"failed for {data!r}"


if __name__ == "__main__":
    test_round_trip_random()
    print("ok")
```

With the `hypothesis` package the same property is shorter and failing cases are minimised for you:

```python
from hypothesis import given, strategies as st

@given(st.binary(max_size=256))
def test_round_trip(data):
    assert run_length_decode(run_length_encode(data)) == data
```

Run with `pytest`. Do not use `unittest.mock` to replace the code under test.

## Go

Fuzzing and benchmarks are built into `go test`.

```go
package rle

import (
	"bytes"
	"testing"
)

type Run struct {
	Value byte
	Count int
}

func Encode(data []byte) []Run {
	var out []Run
	for i := 0; i < len(data); {
		j := i
		for j < len(data) && data[j] == data[i] {
			j++
		}
		out = append(out, Run{data[i], j - i})
		i = j
	}
	return out
}

func Decode(runs []Run) []byte {
	var out []byte
	for _, r := range runs {
		out = append(out, bytes.Repeat([]byte{r.Value}, r.Count)...)
	}
	return out
}

// Regression test: named for the behaviour, kept forever.
func TestEncodeEmptyInput(t *testing.T) {
	if got := Encode(nil); len(got) != 0 {
		t.Fatalf("Encode(nil) = %v, want empty", got)
	}
}

// Property under fuzzing: decode(encode(x)) == x.
func FuzzRoundTrip(f *testing.F) {
	f.Add([]byte(""))
	f.Add([]byte("aaabbb"))
	f.Fuzz(func(t *testing.T, data []byte) {
		if got := Decode(Encode(data)); !bytes.Equal(got, data) {
			t.Fatalf("round trip changed %q into %q", data, got)
		}
	})
}
```

`go test` runs the seed corpus. `go test -fuzz=FuzzRoundTrip -fuzztime=30s` searches for new inputs; failures are saved under `testdata/fuzz` and become permanent cases. Golden files: keep expected outputs under `testdata/` and compare; add a `-update` flag only for deliberate, reviewed updates.

## Rust

Standard library only: a seeded generator and a reference.

```rust
pub fn sum_fast(xs: &[u32]) -> u64 {
    let mut acc = [0u64; 4];
    let chunks = xs.chunks_exact(4);
    let rest = chunks.remainder();
    for c in chunks {
        for i in 0..4 { acc[i] += c[i] as u64; }
    }
    acc.iter().sum::<u64>() + rest.iter().map(|&x| x as u64).sum::<u64>()
}

pub fn sum_reference(xs: &[u32]) -> u64 { xs.iter().map(|&x| x as u64).sum() }

#[cfg(test)]
mod tests {
    use super::*;

    struct Lcg(u64);                                   // tiny seeded generator: failures replay
    impl Lcg {
        fn next(&mut self) -> u32 {
            self.0 = self.0.wrapping_mul(6364136223846793005).wrapping_add(1442695040888963407);
            (self.0 >> 33) as u32
        }
    }

    #[test]
    fn fast_matches_reference() {
        let mut rng = Lcg(12345);
        for len in (0..67).chain([1000, 4096, 4097]) {
            let xs: Vec<u32> = (0..len).map(|_| rng.next()).collect();
            assert_eq!(sum_fast(&xs), sum_reference(&xs), "len {len}");
        }
    }
}
```

For generated inputs with automatic shrinking use a property-testing crate (`proptest` or `quickcheck`). For parsers use `cargo fuzz` (libFuzzer) and keep crashing inputs as tests. Snapshot crates suit large structured outputs; review every snapshot change.

## TypeScript

Using the runner built into Node (`node --test`), no dependencies.

```ts
import { test } from "node:test";
import assert from "node:assert/strict";

export function dedupeSorted(xs: number[]): number[] {
  const out: number[] = [];
  for (const x of xs) if (out.length === 0 || out[out.length - 1] !== x) out.push(x);
  return out;
}

function dedupeReference(xs: number[]): number[] {
  return [...new Set(xs)];                            // obviously correct for sorted input
}

function lcg(seed: number): () => number {            // seeded: failures replay
  let s = seed >>> 0;
  return () => (s = (Math.imul(s, 1664525) + 1013904223) >>> 0);
}

test("dedupeSorted matches the reference on random sorted input", () => {
  const next = lcg(12345);
  for (let round = 0; round < 2000; round++) {
    const xs = Array.from({ length: next() % 40 }, () => next() % 10).sort((a, b) => a - b);
    assert.deepEqual(dedupeSorted(xs), dedupeReference(xs), `input ${JSON.stringify(xs)}`);
  }
});
```

A property-testing library (`fast-check`) adds shrinking. Avoid module mocking for the code under test; pass data in instead.

## C and C++

Assertions in the code, a differential test, and a fuzz harness.

```c
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint64_t sum_reference(const uint32_t *xs, size_t n) {
    uint64_t s = 0;
    for (size_t i = 0; i < n; ++i) s += xs[i];
    return s;
}

static uint64_t sum_fast(const uint32_t *xs, size_t n) {
    uint64_t a = 0, b = 0, c = 0, d = 0;
    size_t i = 0;
    for (; i + 4 <= n; i += 4) { a += xs[i]; b += xs[i + 1]; c += xs[i + 2]; d += xs[i + 3]; }
    for (; i < n; ++i) a += xs[i];
    return a + b + c + d;
}

int main(void) {
    srand(12345);                                       /* seeded: failures replay */
    enum { MaxLen = 4099 };
    static uint32_t xs[MaxLen];
    for (int round = 0; round < 2000; ++round) {
        size_t n = (size_t)rand() % (MaxLen + 1);
        for (size_t i = 0; i < n; ++i) xs[i] = (uint32_t)rand();
        if (sum_fast(xs, n) != sum_reference(xs, n)) {
            printf("mismatch at round %d, n = %zu\n", round, n);
            return 1;
        }
    }
    printf("ok\n");
    return 0;
}
```

Fuzz harness for a parser (libFuzzer interface, supported by Clang):

```c
#include <stddef.h>
#include <stdint.h>

int parse_message(const uint8_t *data, size_t size);   /* the code under test */

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    parse_message(data, size);                          /* must not crash or trip a sanitiser */
    return 0;
}
```

Build with `clang -g -O1 -fsanitize=fuzzer,address,undefined parser.c harness.c`. Run tests and replay comparisons with `-fsanitize=address,undefined` as well; many memory faults produce correct-looking output until a sanitiser reports them.

## Swift

```swift
import Testing

func sumFast(_ xs: [UInt32]) -> UInt64 {
    var a: UInt64 = 0, b: UInt64 = 0
    var i = 0
    while i + 2 <= xs.count { a += UInt64(xs[i]); b += UInt64(xs[i + 1]); i += 2 }
    if i < xs.count { a += UInt64(xs[i]) }
    return a + b
}

@Test func fastMatchesReference() {
    var rng = SystemRandomNumberGenerator()
    for len in 0..<200 {
        let xs = (0..<len).map { _ in UInt32.random(in: .min ... .max, using: &rng) }
        #expect(sumFast(xs) == xs.reduce(UInt64(0)) { $0 + UInt64($1) }, "len \(len), input \(xs)")
    }
}
```

Use a seeded generator of your own when failures must replay exactly. With XCTest the same body goes in a `func test...()` using `XCTAssertEqual`. The Swift example was not compiled.

## Golden files

For programs with a command line, `scripts/replay.py` records and compares outputs over a directory of inputs. For libraries, write the same idea in-process: load each input, run the function, compare with a stored expected file. Rules:

- Store goldens in the repository next to the inputs.
- Regenerate only on purpose, in a change that says what behaviour changed and why.
- Normalise non-deterministic parts (timestamps, addresses, map order) in the program, not in the comparison.
