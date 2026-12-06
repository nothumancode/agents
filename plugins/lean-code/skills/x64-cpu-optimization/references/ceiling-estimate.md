# Estimating the ceiling of a loop

General engineering knowledge `[GE]` organised around Muratori's instruction to estimate what the hardware allows before optimising `[M]`. Instruction latencies, port assignments, cache sizes and bandwidths differ by CPU model. Look up the target on uops.info and measure the memory figures on the machine.

Contents: Vocabulary · The three floors · Worked example 1 · Worked example 2 · Using llvm-mca · Measuring the memory floor · Reading the result

## Vocabulary

| Term | Meaning |
|---|---|
| Micro-op | The unit the core actually schedules. One instruction is one or a few micro-ops |
| Pipeline width | Micro-ops the core can issue per cycle (about 4 to 8 on current x86-64 cores) |
| Port | An execution unit. Each micro-op can run on some ports only |
| Latency | Cycles from an operation's inputs being ready to its output being ready |
| Throughput | How many of an operation can start per cycle, when they do not depend on each other |
| Loop-carried dependency | A value computed in one iteration that the next iteration needs |
| Instructions per cycle (IPC) | Instructions retired divided by cycles. Low IPC in a simple loop means waiting |

## The three floors

1. **Latency floor** = sum of latencies along the longest loop-carried chain, per iteration.
2. **Throughput floor** = the larger of (micro-ops per iteration / pipeline width) and, for each port group, (micro-ops needing that group / ports in the group).
3. **Memory floor** = bytes moved per iteration / sustained bytes per cycle for the cache level that holds the working set.

Cycles per iteration cannot be lower than the largest floor. Divide by elements per iteration for cycles per element.

## Worked example 1: scalar float sum

```c
float s = 0; for (i = 0; i < n; ++i) s += x[i];
```

- Chain: `s` feeds the next add. One floating-point add per iteration. If the add's latency is 4 cycles on the target, the latency floor is 4 cycles per element.
- Throughput: one load, one add, an increment, a compare-and-branch: about 3 to 4 micro-ops. On a 4-wide core, about 1 cycle per iteration. If two ports can run the add and two can run loads, port limits allow 2 adds per cycle.
- Memory, data in L1: one 4-byte load per iteration, far below what L1 supplies.

Largest floor: latency, 4 cycles per element. The loop leaves most of the core idle.

With 8 accumulators: the chain floor per element becomes 4 / 8 = 0.5 cycles; the throughput floor is 0.5 cycles (two adds per cycle). The two meet, so 8 accumulators is the right count for that CPU. On a core whose add has latency 2 or 3, fewer are needed.

With AVX2 (8 floats per add) and 4 vector accumulators: 32 floats per iteration over a 4-cycle chain gives 0.125 cycles per element from latency; two adds per cycle of 8 floats gives 0.0625. Now the load ports (two 32-byte loads per cycle on many cores) and, for large arrays, memory become the limit.

## Worked example 2: is a transform memory-bound?

```c
for (i = 0; i < n; ++i) out[i] = a[i] * k + b[i];     /* floats, n = 100 million */
```

- No loop-carried dependency: the latency floor does not apply.
- Throughput with AVX2: 2 loads, 1 multiply-add (or a multiply and an add), 1 store per 8 elements. A few micro-ops per 8 elements: far below one cycle per element.
- Memory: 12 bytes per element pass through the cache hierarchy (8 read, 4 written), and an ordinary store also reads the destination line first, so 16 bytes of traffic. With 100 million elements, the data is in RAM.

Measure sustained bandwidth on the machine (below). Suppose one thread sustains B bytes per cycle. The memory floor is 16 / B cycles per element, or 12 / B with streaming stores. If the measured loop is already near that, no arithmetic change will help; only less data, streaming stores or more memory channels will.

## Using llvm-mca

Isolate the loop body in an assembly file between markers and simulate it for the target CPU.

```
# LLVM-MCA-BEGIN one_chain
vaddss (%rdi,%rcx,4), %xmm0, %xmm0
incq   %rcx
cmpq   %rcx, %rsi
jne    .-13
# LLVM-MCA-END
```

```
llvm-mca -mcpu=skylake -iterations=1000 loop.s
llvm-mca -mcpu=skylake -iterations=1000 -bottleneck-analysis loop.s
```

Output from llvm-mca 18 for this loop (run when this bundle was built):

```
Iterations:        1000
Instructions:      4000
Total Cycles:      4008
Dispatch Width:    6
IPC:               1.00
Block RThroughput: 0.8

Throughput Bottlenecks:
  Data Dependencies:      [ 24.63% ]
  - Register Dependencies [ 24.63% ]
```

Reading it: 4,008 cycles for 1,000 iterations is 4 cycles per iteration, the latency of the add on that model. "Block RThroughput 0.8" says the same instructions could run in 0.8 cycles per iteration if they did not wait on each other. The gap between 4 and 0.8 is the dependency chain.

llvm-mca is a model. It assumes cache hits and perfect branch prediction. Use it for the latency and throughput floors, then measure.

## Measuring the memory floor

Time the simplest pass over buffers of increasing size (for example 16 KiB to 1 GiB, doubling) with a repetition test that keeps the minimum:

- a sum of bytes or 64-bit words (read bandwidth);
- a `memcpy` (read plus write).

Convert to bytes per second and, with the counter frequency, bytes per tick. The curve steps down at each cache boundary. The value at your working-set size is the memory floor's denominator.

Also compare the minimum run with the first run. If the first run is much slower and takes many page faults, part of the cost in the real program may be first-touch page mapping, which is fixed by reusing memory, not by faster loops.

## Reading the result

| Measured versus floors | Conclusion | Action |
|---|---|---|
| Near the latency floor | Chain-bound | More accumulators; restructure the recurrence |
| Near the throughput floor | Core is busy | Fewer instructions per element: vectorise, remove waste |
| Near the memory floor | Waiting for data | Less data per element, one pass instead of several, blocking, streaming stores, threads if bandwidth allows |
| Far above all floors | Something else: misprediction, calls, faults, a miss per element | Read the assembly; use `perf stat` for branch-misses and cache-misses |
