# x86-64 optimisation techniques

General engineering knowledge `[GE]`. Code is original and illustrative; the complete, checked versions of the SIMD and accumulator patterns are in `assets/`. Confirm every technique with a measurement on the target machine.

Contents: Helping the compiler · Dependency chains · SIMD patterns · Tails · Run-time dispatch · Branches · Streaming stores · Prefetch · Threads · Floating-point caveats · Slow instructions

## Helping the compiler

```c
/* restrict: the compiler may keep values in registers and vectorise, because out cannot overlap a or b. */
void scale_add(float *restrict out, const float *restrict a, const float *restrict b, float k, size_t n) {
    for (size_t i = 0; i < n; ++i) out[i] = a[i] * k + b[i];
}
```

- Put small hot functions where the compiler can see them (same translation unit, `static`, or link-time optimisation).
- Copy struct fields and globals used in the loop into locals before it; write them back after.
- Use a signed or `size_t` induction variable consistently; avoid 32-bit unsigned indices that must wrap.
- Check the result with `-fopt-info-vec-missed` (GCC), `-Rpass-missed=loop-vectorize -Rpass-analysis=loop-vectorize` (Clang) or `/Qvec-report:2` (MSVC).

## Dependency chains

```c
/* Integer: exact under reordering. Four chains. */
uint64_t sum_u32(const uint32_t *x, size_t n) {
    uint64_t a = 0, b = 0, c = 0, d = 0;
    size_t i = 0;
    for (; i + 4 <= n; i += 4) { a += x[i]; b += x[i + 1]; c += x[i + 2]; d += x[i + 3]; }
    for (; i < n; ++i) a += x[i];
    return (a + b) + (c + d);
}
```

- A chain exists wherever iteration i+1 needs a result of iteration i: sums, products, running minimum or maximum, hash state, pointer chasing, a position that advances by a computed amount.
- Splittable chains: associative reductions. Use several accumulators.
- Chains that cannot be split (a linked list, a state machine): process several independent streams at once, interleaved, so the core has other work while each chain waits.
- Table lookups whose index depends on the previous lookup form a chain through memory, with load latency per step.

## SIMD patterns

```c
#include <immintrin.h>

/* Load, compute, store. */
__m256 v = _mm256_loadu_ps(x + i);
v = _mm256_add_ps(_mm256_mul_ps(v, k), b);
_mm256_storeu_ps(out + i, v);

/* Compare gives a mask: all ones in lanes where the condition holds. */
__m256 mask = _mm256_cmp_ps(v, limit, _CMP_GT_OQ);

/* Zero the lanes that fail (conditional accumulate). */
sum = _mm256_add_ps(sum, _mm256_and_ps(v, mask));

/* Choose per lane between two computed values. */
__m256 r = _mm256_blendv_ps(if_false, if_true, mask);

/* Count the lanes that pass: a set lane is -1 as an integer. */
count = _mm256_sub_epi32(count, _mm256_castps_si256(mask));

/* One bit per lane, for control decisions outside the hot path. */
int bits = _mm256_movemask_ps(mask);
```

- Nested conditions combine with `and`, `or`, `andnot` on masks.
- Compute both sides of a condition and select. This costs both computations but never mispredicts.
- Keep reductions vertical inside the loop; reduce horizontally once at the end.
- With AVX-512, comparisons produce mask registers (`__mmask16`) and most operations take a mask argument directly.

## Tails

Three ways to handle the last `n % width` elements:

1. **Scalar remainder loop.** Simplest and always correct. Use it by default.
2. **Overlapped final vector.** When the operation is idempotent per element (a pure map, not a reduction) and `n >= width`, process the final `width` elements again, ending exactly at `n`.
3. **Masked load and store** (`_mm256_maskload_ps`, AVX-512 mask registers). No overlap needed; safe for reads that would cross the end.

Test lengths 0, 1, width-1, width, width+1 and a large odd number.

## Run-time dispatch

```c
typedef float sum_function(const float *x, size_t n);
float sum_scalar(const float *x, size_t n);
__attribute__((target("avx2"))) float sum_avx2(const float *x, size_t n);

static sum_function *choose_sum(void) {
    return __builtin_cpu_supports("avx2") ? sum_avx2 : sum_scalar;    /* GCC and Clang */
}
```

- Decide once at start-up; call through the pointer for whole arrays, never per element.
- With MSVC, query `__cpuid` and compile the AVX2 function in a file built with `/arch:AVX2`.
- If the whole program may require an instruction set, compile with `-mavx2` or `-march=x86-64-v3` and skip dispatch.

## Branches

- A predictable branch is nearly free. An unpredictable one costs roughly 15 to 20 cycles per miss on current cores.
- Data-dependent branches on effectively random data mispredict about half the time. Replace with arithmetic, min/max, conditional moves (`x = c ? a : b` on simple values) or masks.
- Sorting or partitioning data by the branch condition also removes the misprediction, when order does not matter.
- Benchmark with realistic data order. Sorted test input makes branchy code look faster than it is in production.

## Streaming stores

```c
/* Large output that will not be read soon: write without first loading the destination lines. */
for (size_t i = 0; i + 8 <= n; i += 8) {
    __m256 v = _mm256_add_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i));
    _mm256_stream_ps(out + i, v);            /* out must be 32-byte aligned */
}
_mm_sfence();
```

Use only when the output is larger than the last-level cache and is not read again immediately. For small or soon-reused outputs, streaming stores are slower.

## Prefetch

```c
/* Irregular access where the address is known ahead: prefetch DISTANCE iterations early. */
enum { DISTANCE = 8 };
for (size_t i = 0; i < n; ++i) {
    if (i + DISTANCE < n) _mm_prefetch((const char *)&table[index[i + DISTANCE]], _MM_HINT_T0);
    sum += table[index[i]];
}
```

Tune the distance by measurement. Do not prefetch sequential streams; the hardware already does.

## Threads

```c
typedef struct {
    const float *x;
    size_t       begin, end;
    double       sum;
    char         pad[64];                    /* keep each thread's result on its own cache line */
} work_item;
```

- Split the index range into contiguous chunks, one per thread. Each thread reads its chunk and writes only its own `work_item`.
- Combine results after joining.
- Keep a pool; do not create threads per call.
- Measure at several thread counts. If two threads give nearly the same throughput as four, the loop is bandwidth-bound.
- On machines with several memory controllers, the thread that first touches a page determines where it lives. Initialise data in the threads that will use it.

## Floating-point caveats

- Reordering additions changes rounding. Multiple accumulators and SIMD reductions give slightly different sums than the serial loop. State the tolerance.
- Compilers may fuse `a * b + c` into one instruction with a single rounding when the target has it. `-ffp-contract=off` forbids that; use it when results must match across builds.
- `-ffast-math` permits reordering, assumes no NaN or infinity, and may change denormal handling for the whole program. Do not enable it to speed up one loop.
- Very small (denormal) values can make arithmetic much slower on some CPUs. If they arise and precision at that scale is irrelevant, flush them to zero deliberately.

## Slow instructions

- Division and square root take many cycles and have low throughput. Hoist invariant divisors and multiply by the reciprocal where exact division semantics are not required.
- Integer division by a constant is converted to a multiply by the compiler; division by a run-time value is not.
- Gathers (`_mm256_i32gather_*`) are much slower than contiguous loads. Reorganise data to avoid them where possible.
- Moving values between vector and general registers inside a loop costs latency each way.
