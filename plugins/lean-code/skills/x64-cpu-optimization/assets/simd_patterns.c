/* simd_patterns.c - the SIMD building blocks most loops need, each checked against scalar code.

   Patterns: compare to a mask, select with a mask (branchless), conditional accumulation,
   tail handling, horizontal reduction, run-time dispatch.

   Build and run (x86-64, GCC or Clang):
       cc -O2 simd_patterns.c -o simd_patterns && ./simd_patterns

   Original code written for this skill.
*/
#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- Pattern 1: branch turned into a select ---------------------------------------------- */

/* Scalar reference: clamp each value to [lo, hi]. */
static void clamp_scalar(float *x, size_t n, float lo, float hi) {
    for (size_t i = 0; i < n; ++i) {
        float v = x[i];
        if (v < lo) v = lo;
        if (v > hi) v = hi;
        x[i] = v;
    }
}

/* SIMD: min and max are selects done by the hardware. Tail handled by the scalar loop. */
__attribute__((target("avx2")))
static void clamp_avx2(float *x, size_t n, float lo, float hi) {
    __m256 vlo = _mm256_set1_ps(lo), vhi = _mm256_set1_ps(hi);
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        __m256 v = _mm256_loadu_ps(x + i);
        v = _mm256_min_ps(_mm256_max_ps(v, vlo), vhi);
        _mm256_storeu_ps(x + i, v);
    }
    clamp_scalar(x + i, n - i, lo, hi);
}

/* ---- Pattern 2: compare to a mask, then use the mask to keep or zero lanes ------------------ */

/* Scalar reference: sum of the values above a threshold, and how many there are. */
static float sum_above_scalar(const float *x, size_t n, float threshold, uint32_t *count_out) {
    float sum = 0.0f;
    uint32_t count = 0;
    for (size_t i = 0; i < n; ++i) {
        if (x[i] > threshold) { sum += x[i]; count += 1; }
    }
    *count_out = count;
    return sum;
}

__attribute__((target("avx2")))
static float sum_above_avx2(const float *x, size_t n, float threshold, uint32_t *count_out) {
    __m256 vt = _mm256_set1_ps(threshold);
    __m256 sum0 = _mm256_setzero_ps(), sum1 = sum0;              /* two chains */
    __m256i count = _mm256_setzero_si256();
    size_t i = 0;
    for (; i + 16 <= n; i += 16) {
        __m256 a = _mm256_loadu_ps(x + i), b = _mm256_loadu_ps(x + i + 8);
        __m256 ma = _mm256_cmp_ps(a, vt, _CMP_GT_OQ);            /* all ones where a > threshold */
        __m256 mb = _mm256_cmp_ps(b, vt, _CMP_GT_OQ);
        sum0 = _mm256_add_ps(sum0, _mm256_and_ps(a, ma));        /* masked lanes contribute zero */
        sum1 = _mm256_add_ps(sum1, _mm256_and_ps(b, mb));
        count = _mm256_sub_epi32(count, _mm256_castps_si256(ma)); /* mask is -1: subtracting adds one */
        count = _mm256_sub_epi32(count, _mm256_castps_si256(mb));
    }
    /* Horizontal reduction, once, outside the loop. */
    __m256 s = _mm256_add_ps(sum0, sum1);
    __m128 s4 = _mm_add_ps(_mm256_castps256_ps128(s), _mm256_extractf128_ps(s, 1));
    s4 = _mm_add_ps(s4, _mm_movehl_ps(s4, s4));
    s4 = _mm_add_ss(s4, _mm_shuffle_ps(s4, s4, 1));
    float sum = _mm_cvtss_f32(s4);
    __m128i c4 = _mm_add_epi32(_mm256_castsi256_si128(count), _mm256_extracti128_si256(count, 1));
    c4 = _mm_add_epi32(c4, _mm_shuffle_epi32(c4, 0x4E));
    c4 = _mm_add_epi32(c4, _mm_shuffle_epi32(c4, 0xB1));
    uint32_t total = (uint32_t)_mm_cvtsi128_si32(c4);
    /* Tail. */
    uint32_t tail_count = 0;
    sum += sum_above_scalar(x + i, n - i, threshold, &tail_count);
    *count_out = total + tail_count;
    return sum;
}

/* ---- Pattern 3: select between two computed values (blend) -------------------------------- */

/* Scalar reference: y = x >= 0 ? x * gain_pos : x * gain_neg. */
static void gain_scalar(const float *x, float *y, size_t n, float gain_pos, float gain_neg) {
    for (size_t i = 0; i < n; ++i) y[i] = (x[i] >= 0.0f) ? x[i] * gain_pos : x[i] * gain_neg;
}

/* SIMD: compute both sides, then pick per lane. No branch, so no misprediction. */
__attribute__((target("avx2")))
static void gain_avx2(const float *x, float *y, size_t n, float gain_pos, float gain_neg) {
    __m256 gp = _mm256_set1_ps(gain_pos), gn = _mm256_set1_ps(gain_neg), zero = _mm256_setzero_ps();
    size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        __m256 v = _mm256_loadu_ps(x + i);
        __m256 mask = _mm256_cmp_ps(v, zero, _CMP_GE_OQ);
        __m256 r = _mm256_blendv_ps(_mm256_mul_ps(v, gn), _mm256_mul_ps(v, gp), mask);
        _mm256_storeu_ps(y + i, r);
    }
    gain_scalar(x + i, y + i, n - i, gain_pos, gain_neg);
}

/* ---- Pattern 4: run-time dispatch ---------------------------------------------------------- */

typedef void clamp_function(float *x, size_t n, float lo, float hi);

static clamp_function *choose_clamp(void) {
    return __builtin_cpu_supports("avx2") ? clamp_avx2 : clamp_scalar;   /* decide once, outside the loop */
}

/* ---- Checks -------------------------------------------------------------------------------- */

int main(void) {
    enum { N = 1003 };                                           /* not a multiple of 8 or 16: exercises tails */
    static float a[N], b[N], c[N], d[N];
    uint32_t state = 999;
    for (int i = 0; i < N; ++i) {
        state = state * 1664525u + 1013904223u;
        a[i] = b[i] = ((float)(state >> 8) * (1.0f / 16777216.0f)) * 4.0f - 2.0f;   /* [-2, 2) */
    }
    if (!__builtin_cpu_supports("avx2")) { printf("no AVX2 on this CPU; scalar paths only\n"); return 0; }

    int failures = 0;

    clamp_scalar(a, N, -1.0f, 1.0f);
    choose_clamp()(b, N, -1.0f, 1.0f);
    for (int i = 0; i < N; ++i) if (a[i] != b[i]) { failures += 1; break; }

    uint32_t count_s = 0, count_v = 0;
    float sum_s = sum_above_scalar(a, N, 0.25f, &count_s);
    float sum_v = sum_above_avx2(a, N, 0.25f, &count_v);
    float diff = sum_s - sum_v;
    if (count_s != count_v || diff > 1e-2f || diff < -1e-2f) failures += 1;

    gain_scalar(a, c, N, 2.0f, 0.5f);
    gain_avx2(a, d, N, 2.0f, 0.5f);
    for (int i = 0; i < N; ++i) if (c[i] != d[i]) { failures += 1; break; }

    printf("clamp, masked sum (count %u, sums %.4f vs %.4f), blend: %s\n",
           count_s, (double)sum_s, (double)sum_v, failures ? "MISMATCH" : "all match scalar");
    return failures ? 1 : 0;
}
