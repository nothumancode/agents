/* profiler.h - instrumentation profiler with nested and recursive block support.

   Original code written for this skill. The design (a fixed table of anchors indexed by a
   compile-time counter, exclusive and inclusive time, child time subtracted from the parent,
   a switch that compiles the blocks away) follows the profiler built in Casey Muratori's
   Performance-Aware Programming course, part 2.

   Usage (one translation unit, or a unity build):
       #define PROFILER 1                       // 0 removes all blocks; totals still print
       #include "profiler.h"

       profile_begin();
       { PROFILE_SCOPE(parse);  ... }           // C++: any scope. C with GCC or Clang: any scope.
       PROFILE_BEGIN(sum); ... PROFILE_END(sum);   // portable C form
       profile_end_and_print();

   Anchor indices come from __COUNTER__, which restarts in every translation unit. Use the
   macros from one translation unit, or include all sources into one (a unity build).
   Not thread-safe: profile one thread, or give each thread its own table.
*/
#ifndef PROFILER_H
#define PROFILER_H

#include "timing.h"      /* first: it sets the POSIX feature macro before any system header */
#include <stdint.h>
#include <stdio.h>

#ifndef PROFILER
#  define PROFILER 1
#endif

#define PROFILE_MAX_ANCHORS 4096

typedef struct profile_anchor {
    uint64_t    tsc_exclusive;      /* time in this block, children removed */
    uint64_t    tsc_inclusive;      /* time in this block, children included */
    uint64_t    hit_count;
    uint64_t    byte_count;
    const char *label;
} profile_anchor;

typedef struct profile_block {
    const char *label;
    uint64_t    old_tsc_inclusive;
    uint64_t    start_tsc;
    uint32_t    parent_index;
    uint32_t    anchor_index;
} profile_block;

static profile_anchor g_profile_anchors[PROFILE_MAX_ANCHORS];
static uint32_t       g_profile_parent;
static uint64_t       g_profile_start_tsc;

static inline void profile_begin(void) {
    g_profile_start_tsc = cpu_timer_read();
}

static inline profile_block profile__block_begin(const char *label, uint32_t anchor_index, uint64_t byte_count) {
    profile_block b;
    profile_anchor *anchor = &g_profile_anchors[anchor_index];
    b.label = label;
    b.parent_index = g_profile_parent;
    b.anchor_index = anchor_index;
    b.old_tsc_inclusive = anchor->tsc_inclusive;      /* restored on exit: makes recursion correct */
    anchor->byte_count += byte_count;
    g_profile_parent = anchor_index;
    b.start_tsc = cpu_timer_read();
    return b;
}

static inline void profile__block_end(profile_block *b) {
    uint64_t elapsed = cpu_timer_read() - b->start_tsc;
    profile_anchor *parent = &g_profile_anchors[b->parent_index];
    profile_anchor *anchor = &g_profile_anchors[b->anchor_index];
    g_profile_parent = b->parent_index;
    parent->tsc_exclusive -= elapsed;                  /* unsigned wrap is intended; it cancels on the parent's own exit */
    anchor->tsc_exclusive += elapsed;
    anchor->tsc_inclusive = b->old_tsc_inclusive + elapsed;
    anchor->hit_count += 1;
    anchor->label = b->label;
}

#if PROFILER
#  define PROFILE__CAT2(a, b) a##b
#  define PROFILE__CAT(a, b) PROFILE__CAT2(a, b)

#  define PROFILE_BEGIN(name)              profile_block profile__blk_##name = profile__block_begin(#name, __COUNTER__ + 1, 0)
#  define PROFILE_BEGIN_BYTES(name, bytes) profile_block profile__blk_##name = profile__block_begin(#name, __COUNTER__ + 1, (bytes))
#  define PROFILE_END(name)                profile__block_end(&profile__blk_##name)

#  ifdef __cplusplus
struct profile_scope {
    profile_block block;
    profile_scope(const char *label, uint32_t index, uint64_t bytes) { block = profile__block_begin(label, index, bytes); }
    ~profile_scope() { profile__block_end(&block); }
};
#    define PROFILE_SCOPE_BYTES(name, bytes) profile_scope PROFILE__CAT(profile__scope_, __LINE__)(#name, __COUNTER__ + 1, (bytes))
#  elif defined(__GNUC__) || defined(__clang__)
#    define PROFILE_SCOPE_BYTES(name, bytes) \
        profile_block PROFILE__CAT(profile__scope_, __LINE__) __attribute__((cleanup(profile__block_end))) = \
            profile__block_begin(#name, __COUNTER__ + 1, (bytes))
#  endif
#  ifdef PROFILE_SCOPE_BYTES
#    define PROFILE_SCOPE(name) PROFILE_SCOPE_BYTES(name, 0)
#  endif
#else
#  define PROFILE_BEGIN(name)
#  define PROFILE_BEGIN_BYTES(name, bytes)
#  define PROFILE_END(name)
#  define PROFILE_SCOPE(name)
#  define PROFILE_SCOPE_BYTES(name, bytes)
#endif

static inline void profile_end_and_print(void) {
    uint64_t total = cpu_timer_read() - g_profile_start_tsc;
    uint64_t freq = cpu_timer_estimate_freq(100);
    if (freq) {
        printf("\nTotal time: %.4f ms (timer frequency %llu Hz)\n",
               1000.0 * (double)total / (double)freq, (unsigned long long)freq);
    }
    for (uint32_t i = 1; i < PROFILE_MAX_ANCHORS; ++i) {
        profile_anchor *a = &g_profile_anchors[i];
        if (!a->tsc_inclusive) continue;
        double percent = total ? 100.0 * (double)a->tsc_exclusive / (double)total : 0.0;
        printf("  %-24s hits %-8llu %14llu ticks  %6.2f%%",
               a->label, (unsigned long long)a->hit_count, (unsigned long long)a->tsc_exclusive, percent);
        if (a->tsc_inclusive != a->tsc_exclusive) {
            printf("  (%.2f%% with children)", total ? 100.0 * (double)a->tsc_inclusive / (double)total : 0.0);
        }
        if (a->byte_count && freq) {
            double seconds = (double)a->tsc_inclusive / (double)freq;
            double megabytes = (double)a->byte_count / (1024.0 * 1024.0);
            printf("  %.3f MiB at %.2f GiB/s", megabytes, megabytes / 1024.0 / seconds);
        }
        printf("\n");
    }
}

#endif /* PROFILER_H */
