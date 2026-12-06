/* reptest.h - repetition tester: run a block many times, keep the minimum, restart the
   waiting period whenever a new minimum appears.

   Original code written for this skill. The method and the shape of the API (a tester struct,
   a loop driven by an is-testing call, begin/end timing around the work, byte counting, an
   error state for unbalanced blocks or a wrong byte count) follow the repetition tester built
   in Casey Muratori's Performance-Aware Programming course, part 3.

   Usage:
       reptest t = {0};
       reptest_start(&t, "sum", byte_count, cpu_timer_estimate_freq(100), 5);
       while (reptest_is_testing(&t)) {
           reptest_begin(&t);
           result = work(data, byte_count);
           reptest_end(&t);
           reptest_count_bytes(&t, byte_count);
       }
       // results are printed when the wave completes; t.results holds the numbers
*/
#ifndef REPTEST_H
#define REPTEST_H

#include "timing.h"      /* first: it sets the POSIX feature macro before any system header */
#include <stdint.h>
#include <stdio.h>

typedef enum reptest_mode {
    RepTest_Uninitialized,
    RepTest_Testing,
    RepTest_Completed,
    RepTest_Error
} reptest_mode;

typedef struct reptest_results {
    uint64_t test_count;
    uint64_t total_time;
    uint64_t max_time;
    uint64_t min_time;
    uint64_t min_time_page_faults;      /* page faults during the fastest run */
    uint64_t max_time_page_faults;      /* page faults during the slowest run */
} reptest_results;

typedef struct reptest {
    const char     *label;
    uint64_t        target_bytes;       /* bytes each run is expected to process; 0 to skip the check */
    uint64_t        cpu_freq;
    uint64_t        try_for_time;       /* stop after this long with no new minimum */
    uint64_t        tests_started_at;
    reptest_mode    mode;
    int             print_new_minimums;
    uint32_t        open_block_count;
    uint32_t        close_block_count;
    uint64_t        time_accum;
    uint64_t        bytes_accum;
    uint64_t        faults_accum;
    reptest_results results;
} reptest;

static inline double reptest__seconds(uint64_t ticks, uint64_t freq) {
    return freq ? (double)ticks / (double)freq : 0.0;
}

static inline void reptest__print_time(const char *label, uint64_t ticks, uint64_t freq, uint64_t bytes, uint64_t faults) {
    double seconds = reptest__seconds(ticks, freq);
    printf("  %-4s %12llu ticks  %10.4f ms", label, (unsigned long long)ticks, 1000.0 * seconds);
    if (bytes && seconds > 0.0) {
        printf("  %8.3f GiB/s", (double)bytes / (1024.0 * 1024.0 * 1024.0) / seconds);
    }
    if (faults) {
        printf("  page faults %llu", (unsigned long long)faults);
        if (bytes) printf(" (%.1f KiB per fault)", (double)bytes / 1024.0 / (double)faults);
    }
    printf("\n");
}

static inline void reptest_print_results(const reptest *t) {
    const reptest_results *r = &t->results;
    printf("%s: %llu runs\n", t->label ? t->label : "test", (unsigned long long)r->test_count);
    reptest__print_time("min", r->min_time, t->cpu_freq, t->target_bytes, r->min_time_page_faults);
    reptest__print_time("max", r->max_time, t->cpu_freq, t->target_bytes, r->max_time_page_faults);
    if (r->test_count) {
        reptest__print_time("avg", r->total_time / r->test_count, t->cpu_freq, t->target_bytes, 0);
    }
}

static inline void reptest_error(reptest *t, const char *message) {
    t->mode = RepTest_Error;
    fprintf(stderr, "reptest error (%s): %s\n", t->label ? t->label : "test", message);
}

/* Start, or restart, a wave of tests. Calling it again on a completed tester keeps the best
   minimum found so far, so several waves can be run in rotation with other testers. */
static inline void reptest_start(reptest *t, const char *label, uint64_t target_bytes, uint64_t cpu_freq, uint32_t seconds_to_try) {
    if (t->mode == RepTest_Uninitialized) {
        t->label = label;
        t->target_bytes = target_bytes;
        t->cpu_freq = cpu_freq;
        t->print_new_minimums = 0;
        t->results.min_time = (uint64_t)-1;
    } else if (t->mode == RepTest_Completed) {
        if (t->target_bytes != target_bytes) reptest_error(t, "target byte count changed between waves");
        if (t->cpu_freq != cpu_freq) reptest_error(t, "timer frequency changed between waves");
    }
    if (t->mode != RepTest_Error) t->mode = RepTest_Testing;
    t->try_for_time = (uint64_t)seconds_to_try * cpu_freq;
    t->tests_started_at = cpu_timer_read();
}

static inline void reptest_begin(reptest *t) {
    t->open_block_count += 1;
    t->faults_accum -= os_page_fault_count();
    t->time_accum -= cpu_timer_read();
}

static inline void reptest_end(reptest *t) {
    t->time_accum += cpu_timer_read();
    t->faults_accum += os_page_fault_count();
    t->close_block_count += 1;
}

static inline void reptest_count_bytes(reptest *t, uint64_t byte_count) {
    t->bytes_accum += byte_count;
}

/* Call as the loop condition. Returns 1 while more runs are wanted. */
static inline int reptest_is_testing(reptest *t) {
    if (t->mode != RepTest_Testing) return 0;

    uint64_t now = cpu_timer_read();
    if (t->open_block_count) {                          /* a run has just finished */
        if (t->open_block_count != t->close_block_count) reptest_error(t, "unbalanced begin and end");
        if (t->target_bytes && t->bytes_accum != t->target_bytes) reptest_error(t, "processed byte count mismatch");

        if (t->mode == RepTest_Testing) {
            reptest_results *r = &t->results;
            uint64_t elapsed = t->time_accum;
            r->test_count += 1;
            r->total_time += elapsed;
            if (elapsed > r->max_time) {
                r->max_time = elapsed;
                r->max_time_page_faults = t->faults_accum;
            }
            if (elapsed < r->min_time) {
                r->min_time = elapsed;
                r->min_time_page_faults = t->faults_accum;
                t->tests_started_at = now;              /* a new minimum restarts the waiting period */
                if (t->print_new_minimums) reptest__print_time("min", elapsed, t->cpu_freq, t->bytes_accum, t->faults_accum);
            }
            t->open_block_count = 0;
            t->close_block_count = 0;
            t->time_accum = 0;
            t->bytes_accum = 0;
            t->faults_accum = 0;
        }
    }

    if (t->mode == RepTest_Testing && (now - t->tests_started_at) > t->try_for_time) {
        t->mode = RepTest_Completed;
        reptest_print_results(t);
    }
    return t->mode == RepTest_Testing;
}

#endif /* REPTEST_H */
