/* arena.h - bump allocator with lifetime grouping, temporary scopes and optional virtual-memory backing.

   Original code written for this skill, in the style described by Casey Muratori (Handmade Hero)
   and others. Single header, C99 or later, also valid C++. No dependencies beyond libc and the OS.

   Usage:
       arena Perm = arena_reserve(1ull << 30);            // reserve 1 GiB of address space, commit on demand
       thing *T   = push_struct(&Perm, thing);             // zeroed
       float *Xs  = push_array(&Perm, float, 1024);        // zeroed

       arena_temp Tmp = arena_temp_begin(&Scratch);        // scratch work
       ... push into &Scratch ...
       arena_temp_end(Tmp);                                // everything since begin is released

       arena_clear(&Frame);                                // release a whole lifetime at once
       arena_release(&Perm);                               // return memory to the OS

   Rules: one arena per lifetime; never keep a pointer into an arena past its clear or temp_end;
   do not place objects that need destructors in an arena.
*/
#ifndef ARENA_H
#define ARENA_H

/* mmap flags need non-ISO declarations. Under strict -std=c99/c11 include arena.h before other
   system headers, or pass -D_DEFAULT_SOURCE. */
#if !defined(_WIN32) && !defined(_DEFAULT_SOURCE)
#  define _DEFAULT_SOURCE
#endif

#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#else
#  include <sys/mman.h>
#  include <unistd.h>
#endif

#ifdef __cplusplus
#  define ARENA_ALIGNOF(T) alignof(T)
#else
#  define ARENA_ALIGNOF(T) _Alignof(T)
#endif

#ifndef ARENA_ASSERT
#  define ARENA_ASSERT(x) assert(x)
#endif

#ifndef ARENA_COMMIT_GRANULARITY
#  define ARENA_COMMIT_GRANULARITY (64u * 1024u)        /* commit in 64 KiB steps */
#endif

/* AddressSanitizer support: released regions are poisoned, so use-after-reset is reported. */
#if defined(__SANITIZE_ADDRESS__)
#  define ARENA_ASAN 1
#elif defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    define ARENA_ASAN 1
#  endif
#endif
#ifdef ARENA_ASAN
#  ifdef __cplusplus
extern "C" {
#  endif
void __asan_poison_memory_region(void const volatile *addr, size_t size);     /* from the ASan runtime */
void __asan_unpoison_memory_region(void const volatile *addr, size_t size);
#  ifdef __cplusplus
}
#  endif
#  define ARENA_POISON(p, n)   __asan_poison_memory_region((p), (n))
#  define ARENA_UNPOISON(p, n) __asan_unpoison_memory_region((p), (n))
#else
#  define ARENA_POISON(p, n)   ((void)(p), (void)(n))
#  define ARENA_UNPOISON(p, n) ((void)(p), (void)(n))
#endif

typedef struct arena {
    uint8_t *base;
    size_t   reserved;      /* size of the address range */
    size_t   committed;     /* bytes that may be touched now */
    size_t   used;
    int32_t  temp_count;    /* open temporary scopes */
    int32_t  os_backed;     /* 1: from arena_reserve; 0: caller-provided buffer */
} arena;

typedef struct arena_temp {
    arena *a;
    size_t used;
} arena_temp;

/* ---- creation ------------------------------------------------------------------------------ */

/* Wrap memory the caller already owns (a static buffer, a block from another arena, malloc). */
static inline arena arena_from_buffer(void *buffer, size_t size) {
    arena a;
    a.base = (uint8_t *)buffer;
    a.reserved = size;
    a.committed = size;
    a.used = 0;
    a.temp_count = 0;
    a.os_backed = 0;
    ARENA_POISON(a.base, a.reserved);
    return a;
}

/* Reserve address space from the OS. Physical memory is committed as the arena grows.
   On failure the returned arena has base == NULL and reserved == 0; every push then returns NULL. */
static inline arena arena_reserve(size_t reserve_size) {
    arena a;
    memset(&a, 0, sizeof(a));
    reserve_size = (reserve_size + (ARENA_COMMIT_GRANULARITY - 1)) & ~(size_t)(ARENA_COMMIT_GRANULARITY - 1);
#if defined(_WIN32)
    a.base = (uint8_t *)VirtualAlloc(0, reserve_size, MEM_RESERVE, PAGE_NOACCESS);
#else
    void *p = mmap(0, reserve_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    a.base = (p == MAP_FAILED) ? 0 : (uint8_t *)p;
#endif
    if (a.base) {
        a.reserved = reserve_size;
        a.os_backed = 1;
    }
    return a;
}

static inline void arena_release(arena *a) {
    if (a->os_backed && a->base) {
        ARENA_UNPOISON(a->base, a->reserved);
#if defined(_WIN32)
        VirtualFree(a->base, 0, MEM_RELEASE);
#else
        munmap(a->base, a->reserved);
#endif
    }
    memset(a, 0, sizeof(*a));
}

/* ---- allocation ---------------------------------------------------------------------------- */

static inline int arena__commit(arena *a, size_t needed_end) {
    if (needed_end <= a->committed) return 1;
    if (!a->os_backed || needed_end > a->reserved) return 0;
    size_t new_committed = (needed_end + (ARENA_COMMIT_GRANULARITY - 1)) & ~(size_t)(ARENA_COMMIT_GRANULARITY - 1);
    if (new_committed > a->reserved) new_committed = a->reserved;
#if defined(_WIN32)
    if (!VirtualAlloc(a->base + a->committed, new_committed - a->committed, MEM_COMMIT, PAGE_READWRITE)) return 0;
#else
    if (mprotect(a->base + a->committed, new_committed - a->committed, PROT_READ | PROT_WRITE) != 0) return 0;
#endif
    ARENA_POISON(a->base + a->committed, new_committed - a->committed);
    a->committed = new_committed;
    return 1;
}

/* align must be a power of two. Returns NULL (after asserting) when the arena is exhausted. */
static inline void *arena_push_no_zero(arena *a, size_t size, size_t align) {
    ARENA_ASSERT(align && (align & (align - 1)) == 0);
    uintptr_t at = (uintptr_t)a->base + a->used;
    size_t pad = (size_t)(-(intptr_t)at) & (align - 1);
    if (size > SIZE_MAX - pad - a->used) { ARENA_ASSERT(!"arena size overflow"); return 0; }
    size_t end = a->used + pad + size;
    if (!arena__commit(a, end)) { ARENA_ASSERT(!"arena out of memory"); return 0; }
    void *result = a->base + a->used + pad;
    a->used = end;
    ARENA_UNPOISON(result, size);
    return result;
}

static inline void *arena_push(arena *a, size_t size, size_t align) {
    void *result = arena_push_no_zero(a, size, align);
    if (result) memset(result, 0, size);                 /* zero is the valid initial state */
    return result;
}

/* Overflow-checked count * size. */
static inline void *arena_push_n(arena *a, size_t size_each, size_t count, size_t align, int zero) {
    if (count && size_each > SIZE_MAX / count) { ARENA_ASSERT(!"arena count overflow"); return 0; }
    return zero ? arena_push(a, size_each * count, align) : arena_push_no_zero(a, size_each * count, align);
}

#define push_struct(a, T)            ((T *)arena_push((a), sizeof(T), ARENA_ALIGNOF(T)))
#define push_array(a, T, n)          ((T *)arena_push_n((a), sizeof(T), (size_t)(n), ARENA_ALIGNOF(T), 1))
#define push_array_no_zero(a, T, n)  ((T *)arena_push_n((a), sizeof(T), (size_t)(n), ARENA_ALIGNOF(T), 0))

static inline void *arena_push_copy(arena *a, const void *source, size_t size, size_t align) {
    void *result = arena_push_no_zero(a, size, align);
    if (result) memcpy(result, source, size);
    return result;
}

/* ---- release ------------------------------------------------------------------------------- */

static inline size_t arena_pos(const arena *a) { return a->used; }

/* Give back everything allocated after pos. */
static inline void arena_pop_to(arena *a, size_t pos) {
    ARENA_ASSERT(pos <= a->used);
    ARENA_POISON(a->base + pos, a->used - pos);
    a->used = pos;
}

static inline void arena_clear(arena *a) {
    ARENA_ASSERT(a->temp_count == 0);
    arena_pop_to(a, 0);
}

static inline arena_temp arena_temp_begin(arena *a) {
    arena_temp t;
    t.a = a;
    t.used = a->used;
    a->temp_count += 1;
    return t;
}

static inline void arena_temp_end(arena_temp t) {
    ARENA_ASSERT(t.a->temp_count > 0);
    ARENA_ASSERT(t.a->used >= t.used);
    arena_pop_to(t.a, t.used);
    t.a->temp_count -= 1;
}

/* Call once per frame, request or job: every temporary scope must have been closed. */
static inline void arena_check(const arena *a) {
    ARENA_ASSERT(a->temp_count == 0);
    (void)a;
}

/* Carve a fixed-size child arena out of a parent, for a task or subsystem with its own lifetime. */
static inline arena arena_sub(arena *parent, size_t size) {
    void *block = arena_push_no_zero(parent, size, 64);
    if (!block) { arena none; memset(&none, 0, sizeof(none)); return none; }
    return arena_from_buffer(block, size);
}

/* ---- strings: pointer + count ---------------------------------------------------------------- */

typedef struct str8 {
    const char *data;
    size_t      count;
} str8;

#ifdef __cplusplus
#  define str8_lit(s) str8{ (s), sizeof(s) - 1 }
#else
#  define str8_lit(s) (str8){ (s), sizeof(s) - 1 }
#endif

static inline str8 arena_str_copy(arena *a, str8 s) {
    str8 result = { 0, 0 };
    char *mem = (char *)arena_push_no_zero(a, s.count + 1, 1);
    if (mem) {
        if (s.count) memcpy(mem, s.data, s.count);
        mem[s.count] = 0;                                 /* terminator for interop; not part of count */
        result.data = mem;
        result.count = s.count;
    }
    return result;
}

static inline str8 arena_sprintf(arena *a, const char *format, ...) {
    str8 result = { 0, 0 };
    va_list args, args2;
    va_start(args, format);
    va_copy(args2, args);
    int needed = vsnprintf(0, 0, format, args);
    va_end(args);
    if (needed >= 0) {
        char *mem = (char *)arena_push_no_zero(a, (size_t)needed + 1, 1);
        if (mem) {
            vsnprintf(mem, (size_t)needed + 1, format, args2);
            result.data = mem;
            result.count = (size_t)needed;
        }
    }
    va_end(args2);
    return result;
}

#endif /* ARENA_H */
