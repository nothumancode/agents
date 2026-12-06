# Performance measurement: harnesses and profilers per language

All code is original. Every harness implements the same method: repeat, keep the minimum, restart the wait when a new minimum appears, use the result, report throughput. Tool names and flags are general knowledge `[GE]`; check each tool's own help for your version.

Contents: C and C++ · Rust · Go · Python · TypeScript and JavaScript · Swift

## C and C++

```c
#define _POSIX_C_SOURCE 200809L      /* clock_gettime under strict -std=c11 */
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static uint64_t now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

typedef uint64_t work_fn(void *ctx);            /* returns a value derived from the work */

/* Runs fn until no new minimum has appeared for quiet_ns. bytes may be 0. */
static void repetition_test(const char *label, work_fn *fn, void *ctx, uint64_t bytes, uint64_t quiet_ns) {
    uint64_t min = UINT64_MAX, max = 0, total = 0, runs = 0, sink = 0;
    uint64_t last_improvement = now_ns();
    while (now_ns() - last_improvement < quiet_ns) {
        uint64_t t0 = now_ns();
        sink += fn(ctx);                         /* result is used: the work cannot be removed */
        uint64_t dt = now_ns() - t0;
        total += dt;
        runs += 1;
        if (dt > max) max = dt;
        if (dt < min) { min = dt; last_improvement = now_ns(); }
    }
    printf("%-20s min %9.3f ms  mean %9.3f ms  max %9.3f ms  runs %" PRIu64,
           label, (double)min / 1e6, (double)total / (double)runs / 1e6, (double)max / 1e6, runs);
    if (bytes) printf("  %.2f GB/s", (double)bytes / (double)min);     /* bytes per ns equals GB/s */
    printf("  (check %" PRIu64 ")\n", sink);
}

typedef struct { const uint32_t *data; size_t count; } sum_ctx;

static uint64_t sum_work(void *p) {
    sum_ctx *c = (sum_ctx *)p;
    uint64_t s = 0;
    for (size_t i = 0; i < c->count; ++i) s += c->data[i];
    return s;
}

int main(void) {
    size_t count = 1u << 24;
    uint32_t *data = malloc(count * sizeof *data);
    if (!data) return 1;
    for (size_t i = 0; i < count; ++i) data[i] = (uint32_t)rand();   /* run-time input, pages touched */
    sum_ctx ctx = { data, count };
    repetition_test("sum u32", sum_work, &ctx, count * sizeof *data, 2000000000ull);
    free(data);
    return 0;
}
```

Build with optimisation: `cc -O2 bench.c -o bench`. For cycle-level timing on x86-64 replace `now_ns` with the time-stamp counter.

Profilers: `perf record ./bench` then `perf report` (Linux); VTune (Intel); Instruments (macOS). View generated code with `objdump -d`, `-S` on the compiler, or Compiler Explorer.

## Rust

```rust
use std::hint::black_box;
use std::time::{Duration, Instant};

/// Runs `work` until no new minimum has appeared for `quiet`. `bytes` may be 0.
pub fn repetition_test<T>(label: &str, bytes: u64, quiet: Duration, mut work: impl FnMut() -> T) {
    let (mut min, mut max, mut total, mut runs) = (Duration::MAX, Duration::ZERO, Duration::ZERO, 0u32);
    let mut last_improvement = Instant::now();
    while last_improvement.elapsed() < quiet {
        let t0 = Instant::now();
        black_box(work());                       // the result is considered used
        let dt = t0.elapsed();
        total += dt;
        runs += 1;
        if dt > max { max = dt; }
        if dt < min { min = dt; last_improvement = Instant::now(); }
    }
    let ms = |d: Duration| d.as_secs_f64() * 1e3;
    print!("{label:<20} min {:9.3} ms  mean {:9.3} ms  max {:9.3} ms  runs {runs}", ms(min), ms(total / runs), ms(max));
    if bytes > 0 { print!("  {:.2} GB/s", bytes as f64 / min.as_nanos() as f64); }
    println!();
}

fn main() {
    let data: Vec<u32> = (0..1u32 << 24).map(|i| i.wrapping_mul(2654435761)).collect();
    repetition_test("sum u32", (data.len() * 4) as u64, Duration::from_secs(2), || {
        black_box(&data).iter().map(|&x| x as u64).sum::<u64>()
    });
}
```

Always run with `--release`. For small differences and regression tracking use a benchmark crate (`criterion` or `divan`), which handles statistics for you. Profile with `perf` on a release build with debug symbols (`debug = true` in the release profile). View assembly with `cargo-show-asm` or `rustc --emit asm`.

## Go

```go
package sum

import "testing"

func Sum(xs []uint32) uint64 {
	var s uint64
	for _, x := range xs {
		s += uint64(x)
	}
	return s
}

var sink uint64 // package-level: the compiler cannot prove the result unused

func BenchmarkSum(b *testing.B) {
	data := make([]uint32, 1<<24)
	for i := range data {
		data[i] = uint32(i) * 2654435761
	}
	b.SetBytes(int64(len(data) * 4)) // adds MB/s to the output
	for b.Loop() {                   // Go 1.24+; setup above is excluded from timing
		sink = Sum(data)
	}
}
```

Save as `sum_test.go`. On older Go versions use `b.ResetTimer()` then `for i := 0; i < b.N; i++`.

```
go test -bench=Sum -benchmem -count=10 > old.txt     # baseline
# make the change
go test -bench=Sum -benchmem -count=10 > new.txt
benchstat old.txt new.txt                            # golang.org/x/perf/cmd/benchstat
```

`benchstat` reports whether the difference is statistically meaningful. Profile with `go test -bench=Sum -cpuprofile cpu.out` then `go tool pprof -top cpu.out`. See allocations with `-benchmem` and escape decisions with `go build -gcflags=-m`.

## Python

```python
import time


def repetition_test(label, work, nbytes=0, quiet_seconds=2.0):
    """Run work() until no new minimum has appeared for quiet_seconds."""
    best = float("inf")
    worst = 0
    total = 0
    runs = 0
    check = None
    last_improvement = time.monotonic()
    while time.monotonic() - last_improvement < quiet_seconds:
        t0 = time.perf_counter_ns()
        check = work()
        dt = time.perf_counter_ns() - t0
        total += dt
        runs += 1
        worst = max(worst, dt)
        if dt < best:
            best = dt
            last_improvement = time.monotonic()
    line = f"{label:<20} min {best / 1e6:9.3f} ms  mean {total / runs / 1e6:9.3f} ms  max {worst / 1e6:9.3f} ms  runs {runs}"
    if nbytes:
        line += f"  {nbytes / best:.3f} GB/s"
    print(line, f" (check {check!r})")


if __name__ == "__main__":
    data = list(range(1_000_000))
    repetition_test("sum list", lambda: sum(data), nbytes=0, quiet_seconds=1.0)
```

The standard library's `timeit.repeat` gives the same answer for small snippets; its documentation also recommends taking the minimum of the repeats. `pyperf` adds process isolation and statistics for small differences.

Profilers: `python3 -m cProfile -s cumtime script.py` (deterministic, adds overhead per call); `py-spy record -o profile.svg -- python3 script.py` (sampling, low overhead); `scalene` (CPU and memory, line level). View bytecode with `python3 -m dis file.py`.

## TypeScript and JavaScript

```ts
function repetitionTest<T>(label: string, work: () => T, bytes = 0, quietMs = 2000): void {
  let min = Infinity, max = 0, total = 0, runs = 0;
  let check: unknown;
  let lastImprovement = performance.now();
  while (performance.now() - lastImprovement < quietMs) {
    const t0 = performance.now();
    check = work();                               // assigned outside the loop and printed below
    const dt = performance.now() - t0;
    total += dt;
    runs += 1;
    if (dt > max) max = dt;
    if (dt < min) { min = dt; lastImprovement = performance.now(); }
  }
  let line = `${label.padEnd(20)} min ${min.toFixed(3)} ms  mean ${(total / runs).toFixed(3)} ms  max ${max.toFixed(3)} ms  runs ${runs}`;
  if (bytes > 0) line += `  ${(bytes / (min * 1e6)).toFixed(3)} GB/s`;
  console.log(line, `(check ${String(check)})`);
}

const data = new Float64Array(1 << 22).map((_, i) => (i * 2654435761) % 1000);
repetitionTest("sum f64", () => { let s = 0; for (let i = 0; i < data.length; i++) s += data[i]!; return s; }, data.byteLength);
```

Notes:
- The first runs execute in the interpreter and baseline tiers. The keep-the-minimum loop passes through warm-up on its own, but also look at early runs if start-up latency matters.
- An engine can de-optimise a function when it later sees a new type. Benchmark with the same value types the real program passes.
- Benchmark libraries (`mitata`, `tinybench`) handle warm-up and statistics.

Profilers: `node --cpu-prof script.js` writes a profile that Chrome DevTools opens; the Performance panel in browsers. `node --trace-opt --trace-deopt script.js` prints optimisation and de-optimisation events.

## Swift

```swift
func repetitionTest<T>(_ label: String, bytes: Int = 0, quiet: Duration = .seconds(2), _ work: () -> T) {
    let clock = ContinuousClock()
    var best = Duration.seconds(86_400), worst = Duration.zero, total = Duration.zero
    var runs = 0
    var check: T? = nil
    var lastImprovement = clock.now
    while clock.now - lastImprovement < quiet {
        let start = clock.now
        check = work()
        let dt = clock.now - start
        total += dt
        runs += 1
        if dt > worst { worst = dt }
        if dt < best { best = dt; lastImprovement = clock.now }
    }
    print(label, "min", best, "mean", total / runs, "max", worst, "runs", runs, "check", String(describing: check))
}
```

Build with `-O` (`swift build -c release`). The `package-benchmark` package provides statistics and a `blackHole` function. Profile with Instruments (Time Profiler, Allocations). View assembly with `swiftc -O -emit-assembly`.

The Swift example was not compiled.
