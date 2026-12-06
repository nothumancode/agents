/* perf_example.c - shows the profiler and the repetition tester on one small workload.

   Build and run (C or C++ compiler):
       cc  -O2 -Wall -Wextra perf_example.c -o perf_example && ./perf_example
       c++ -O2 -Wall -Wextra -x c++ perf_example.c -o perf_example && ./perf_example
   Pass a number of seconds to change how long each repetition test waits for a new minimum.
*/
#ifndef PROFILER
#  define PROFILER 1              /* build with -DPROFILER=0 to compile the blocks away */
#endif
#include "profiler.h"
#include "reptest.h"

#include <stdlib.h>
#include <string.h>

typedef struct buffer {
    size_t   count;
    uint8_t *data;
} buffer;

static buffer allocate_buffer(size_t count) {
    buffer result = { 0, 0 };
    result.data = (uint8_t *)malloc(count);
    if (result.data) result.count = count;
    return result;
}

static void fill_buffer(buffer b) {
    PROFILE_SCOPE_BYTES(fill, b.count);
    uint32_t state = 12345;
    for (size_t i = 0; i < b.count; ++i) {
        state = state * 1664525u + 1013904223u;
        b.data[i] = (uint8_t)(state >> 24);
    }
}

/* One loop-carried dependency chain. */
static uint64_t sum_single(buffer b) {
    uint64_t sum = 0;
    for (size_t i = 0; i < b.count; ++i) sum += b.data[i];
    return sum;
}

/* Four independent chains: the adds no longer wait for each other. */
static uint64_t sum_four(buffer b) {
    uint64_t s0 = 0, s1 = 0, s2 = 0, s3 = 0;
    size_t i = 0;
    for (; i + 4 <= b.count; i += 4) {
        s0 += b.data[i + 0];
        s1 += b.data[i + 1];
        s2 += b.data[i + 2];
        s3 += b.data[i + 3];
    }
    for (; i < b.count; ++i) s0 += b.data[i];
    return s0 + s1 + s2 + s3;
}

typedef uint64_t sum_function(buffer b);

static uint64_t run_reptest(const char *label, sum_function *function, buffer b, uint64_t cpu_freq, uint32_t seconds) {
    uint64_t result = 0;
    reptest tester;
    memset(&tester, 0, sizeof(tester));
    reptest_start(&tester, label, b.count, cpu_freq, seconds);
    while (reptest_is_testing(&tester)) {
        reptest_begin(&tester);
        result = function(b);
        reptest_end(&tester);
        reptest_count_bytes(&tester, b.count);
    }
    return result;                                        /* returned and printed: the work cannot be removed */
}

int main(int argc, char **argv) {
    uint32_t seconds = (argc > 1) ? (uint32_t)atoi(argv[1]) : 2;
    uint64_t cpu_freq = cpu_timer_estimate_freq(100);
    uint64_t check_single = 0, check_four = 0;

    profile_begin();

    buffer b = allocate_buffer(64u * 1024u * 1024u);
    if (!b.count) return 1;
    fill_buffer(b);

    {
        PROFILE_SCOPE(repetition_tests);
        check_single = run_reptest("sum, one chain", sum_single, b, cpu_freq, seconds);
        check_four = run_reptest("sum, four chains", sum_four, b, cpu_freq, seconds);
    }

    PROFILE_BEGIN_BYTES(single_pass, b.count);
    uint64_t once = sum_single(b);
    PROFILE_END(single_pass);

    printf("\nchecks: %llu %llu %llu\n", (unsigned long long)check_single, (unsigned long long)check_four, (unsigned long long)once);
    profile_end_and_print();

    free(b.data);
    return (check_single == check_four && check_four == once) ? 0 : 1;
}
