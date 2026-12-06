/* chains.c - dependency chains, multiple accumulators and SIMD on a float sum.

   Shows the three floors that bound a loop:
     latency floor    - one accumulator: each add waits for the previous one
     throughput floor - several accumulators: adds overlap until the add units are full
     memory floor     - large arrays: the loop waits for data, not for arithmetic

   Build and run (x86-64, GCC or Clang):
       cc -O2 chains.c -o chains && ./chains
   Do not add -ffast-math: it lets the compiler reorder the adds and hides the effect.

   Original code written for this skill. Results differ slightly between variants because
   floating-point addition is not associative; the program checks they agree within a tolerance.
*/
#if !defined(_POSIX_C_SOURCE)
#  define _POSIX_C_SOURCE 200809L
#endif
#include <immintrin.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <x86intrin.h>

static uint64_t now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

/* One chain: iteration i cannot start its add until iteration i-1 has finished. */
static float sum_1(const float *x, size_t n) {
    float s = 0.0f;
    for (size_t i = 0; i < n; ++i) s += x[i];
    return s;
}

/* Two chains. */
static float sum_2(const float *x, size_t n) {
    float s0 = 0.0f, s1 = 0.0f;
    size_t i = 0;
    for (; i + 2 <= n; i += 2) { s0 += x[i]; s1 += x[i + 1]; }
    for (; i < n; ++i) s0 += x[i];
    return s0 + s1;
}

/* Four chains. */
static float sum_4(const float *x, size_t n) {
    float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
    size_t i = 0;
    for (; i + 4 <= n; i += 4) { s0 += x[i]; s1 += x[i + 1]; s2 += x[i + 2]; s3 += x[i + 3]; }
    for (; i < n; ++i) s0 += x[i];
    return (s0 + s1) + (s2 + s3);
}

/* Eight chains. */
static float sum_8(const float *x, size_t n) {
    float s[8] = { 0 };
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        s[0] += x[i];     s[1] += x[i + 1]; s[2] += x[i + 2]; s[3] += x[i + 3];
        s[4] += x[i + 4]; s[5] += x[i + 5]; s[6] += x[i + 6]; s[7] += x[i + 7];
    }
    for (; i < n; ++i) s[0] += x[i];
    return ((s[0] + s[1]) + (s[2] + s[3])) + ((s[4] + s[5]) + (s[6] + s[7]));
}

__attribute__((target("avx2")))
static float hsum256(__m256 v) {
    __m128 lo = _mm256_castps256_ps128(v);
    __m128 hi = _mm256_extractf128_ps(v, 1);
    __m128 s = _mm_add_ps(lo, hi);
    s = _mm_add_ps(s, _mm_movehl_ps(s, s));
    s = _mm_add_ss(s, _mm_shuffle_ps(s, s, 1));
    return _mm_cvtss_f32(s);
}

/* SIMD, one chain: 8 floats per add, but still one add per latency period. */
__attribute__((target("avx2")))
static float sum_avx2_1(const float *x, size_t n) {
    __m256 a = _mm256_setzero_ps();
    size_t i = 0;
    for (; i + 8 <= n; i += 8) a = _mm256_add_ps(a, _mm256_loadu_ps(x + i));
    float s = hsum256(a);
    for (; i < n; ++i) s += x[i];
    return s;
}

/* SIMD, four chains: 32 floats per iteration, adds overlap. */
__attribute__((target("avx2")))
static float sum_avx2_4(const float *x, size_t n) {
    __m256 a0 = _mm256_setzero_ps(), a1 = a0, a2 = a0, a3 = a0;
    size_t i = 0;
    for (; i + 32 <= n; i += 32) {
        a0 = _mm256_add_ps(a0, _mm256_loadu_ps(x + i));
        a1 = _mm256_add_ps(a1, _mm256_loadu_ps(x + i + 8));
        a2 = _mm256_add_ps(a2, _mm256_loadu_ps(x + i + 16));
        a3 = _mm256_add_ps(a3, _mm256_loadu_ps(x + i + 24));
    }
    float s = hsum256(_mm256_add_ps(_mm256_add_ps(a0, a1), _mm256_add_ps(a2, a3)));
    for (; i < n; ++i) s += x[i];
    return s;
}

typedef float sum_function(const float *x, size_t n);

typedef struct {
    const char   *name;
    sum_function *function;
    int           needs_avx2;
} variant;

/* Minimum over repeated runs; the wait restarts whenever a new minimum appears. */
static double measure(sum_function *function, const float *x, size_t n, size_t passes, float *result_out) {
    uint64_t best_ns = UINT64_MAX, best_ticks = 0;
    uint64_t quiet_ns = 200000000ull, last_improvement = now_ns();
    float result = 0.0f;
    while (now_ns() - last_improvement < quiet_ns) {
        uint64_t t0 = now_ns(), c0 = __rdtsc();
        for (size_t p = 0; p < passes; ++p) result += function(x, n);
        uint64_t c1 = __rdtsc(), t1 = now_ns();
        if (t1 - t0 < best_ns) { best_ns = t1 - t0; best_ticks = c1 - c0; last_improvement = now_ns(); }
    }
    *result_out = result;
    return (double)best_ticks / ((double)n * (double)passes);     /* counter ticks per element */
}

int main(void) {
    static const variant variants[] = {
        { "scalar, 1 chain",  sum_1,      0 },
        { "scalar, 2 chains", sum_2,      0 },
        { "scalar, 4 chains", sum_4,      0 },
        { "scalar, 8 chains", sum_8,      0 },
        { "AVX2,   1 chain",  sum_avx2_1, 1 },
        { "AVX2,   4 chains", sum_avx2_4, 1 },
    };
    static const size_t sizes[] = { 4096, 32u * 1024u * 1024u };     /* 16 KiB (in L1) and 128 MiB (in RAM) */
    int has_avx2 = __builtin_cpu_supports("avx2");
    int status = 0;

    size_t max_n = sizes[1];
    float *x = (float *)aligned_alloc(64, max_n * sizeof(float));
    if (!x) return 1;
    uint32_t state = 12345;
    for (size_t i = 0; i < max_n; ++i) {                          /* run-time data; also touches every page */
        state = state * 1664525u + 1013904223u;
        x[i] = (float)(state >> 8) * (1.0f / 16777216.0f);        /* [0, 1) */
    }

    for (size_t si = 0; si < sizeof(sizes) / sizeof(sizes[0]); ++si) {
        size_t n = sizes[si];
        size_t passes = (n < 4u * 1024u * 1024u) ? (4u * 1024u * 1024u) / n : 1;
        float reference = sum_8(x, n);
        printf("\n%zu floats (%.0f KiB)\n", n, (double)n * sizeof(float) / 1024.0);
        for (size_t vi = 0; vi < sizeof(variants) / sizeof(variants[0]); ++vi) {
            if (variants[vi].needs_avx2 && !has_avx2) continue;
            float result = 0.0f;
            double ticks = measure(variants[vi].function, x, n, passes, &result);
            float single = variants[vi].function(x, n);
            float relative = fabsf(single - reference) / fabsf(reference);
            printf("  %-18s %7.3f ticks/element   sum %.1f%s\n", variants[vi].name, ticks, (double)single,
                   relative < 1e-2f ? "" : "   MISMATCH");
            if (!(relative < 1e-2f)) status = 1;
            if (result == 0.0f) status = 1;
        }
    }
    free(x);
    return status;
}
