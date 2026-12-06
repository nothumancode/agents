/* timing.h - CPU time-stamp counter, OS timer and page-fault counter behind small functions.

   Original code written for this skill. The separation (OS timer and CPU timer isolated behind
   tiny functions, frequency estimated by comparing the two) follows the approach taught in
   Casey Muratori's Performance-Aware Programming course.

   C99 or later, also valid C++. x86-64 uses RDTSC. AArch64 reads the virtual counter.
   Other targets fall back to the OS timer. Only the Linux x86-64 path was run when this was written.
*/
#ifndef TIMING_H
#define TIMING_H

/* clock_gettime needs POSIX declarations. Under strict -std=c99/c11 they are hidden unless this
   is defined before the first system header, so include timing.h first or pass -D_POSIX_C_SOURCE=200809L. */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#  define _POSIX_C_SOURCE 200809L
#endif

#include <stdint.h>

#if defined(_WIN32)
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#  include <psapi.h>
#  include <intrin.h>
#else
#  include <sys/resource.h>
#  include <time.h>
#  if defined(__x86_64__) || defined(__i386__)
#    include <x86intrin.h>
#  endif
#endif

/* Ticks per second of os_timer_read(). */
static inline uint64_t os_timer_freq(void) {
#if defined(_WIN32)
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return (uint64_t)f.QuadPart;
#else
    return 1000000000ull;
#endif
}

static inline uint64_t os_timer_read(void) {
#if defined(_WIN32)
    LARGE_INTEGER v;
    QueryPerformanceCounter(&v);
    return (uint64_t)v.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
#endif
}

/* A cheap, high-resolution counter. On x86 this counts at a fixed rate that is usually
   close to, but not the same as, the core's current clock rate. */
static inline uint64_t cpu_timer_read(void) {
#if defined(__x86_64__) || defined(__i386__) || defined(_M_X64) || defined(_M_IX86)
    return __rdtsc();
#elif defined(__aarch64__)
    uint64_t v;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(v));
    return v;
#else
    return os_timer_read();
#endif
}

/* Estimate cpu_timer ticks per second by watching both timers for wait_ms milliseconds. */
static inline uint64_t cpu_timer_estimate_freq(uint64_t wait_ms) {
    uint64_t os_freq = os_timer_freq();
    uint64_t os_wait = os_freq * wait_ms / 1000;
    uint64_t cpu_start = cpu_timer_read();
    uint64_t os_start = os_timer_read();
    uint64_t os_elapsed = 0;
    while (os_elapsed < os_wait) os_elapsed = os_timer_read() - os_start;
    uint64_t cpu_elapsed = cpu_timer_read() - cpu_start;
    return os_elapsed ? os_freq * cpu_elapsed / os_elapsed : 0;
}

/* Page faults taken by this process so far (minor plus major). */
static inline uint64_t os_page_fault_count(void) {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS counters;
    counters.cb = sizeof(counters);
    GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters));
    return (uint64_t)counters.PageFaultCount;
#else
    struct rusage usage;
    getrusage(RUSAGE_SELF, &usage);
    return (uint64_t)usage.ru_minflt + (uint64_t)usage.ru_majflt;
#endif
}

#endif /* TIMING_H */
