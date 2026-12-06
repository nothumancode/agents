/* platform_posix.c - a headless platform layer for Linux and other POSIX systems.

   Demonstrates, in one file:
     - memory allocated once, at a fixed address in internal builds
     - the application loaded from a shared library and reloaded when the file changes
     - a stub used when loading fails, so the loop never calls a null pointer
     - input recording with a memory snapshot, and deterministic replay
     - looped replay, which picks up reloaded code on each pass (looped live editing)

   Usage:
     platform [frames] [--lib path] [--sleep-ms n] [--record file]
     platform --replay file [--loops n] [--lib path] [--sleep-ms n]

   The final line prints a hash of the application state and the frame buffer.
   Equal hashes mean identical behaviour.

   Original code written for this skill. A real platform layer replaces the synthetic input
   with device input and presents the buffer in a window; the structure stays the same.
*/
#if !defined(_GNU_SOURCE)
#  define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "app.h"

#ifndef APP_INTERNAL
#  define APP_INTERNAL 1
#endif

#define PERMANENT_SIZE (1u * 1024u * 1024u)
#define TRANSIENT_SIZE (4u * 1024u * 1024u)
#define BUFFER_WIDTH   64
#define BUFFER_HEIGHT  32
#define RECORD_MAGIC   0x52504C59u          /* "RPLY" */

/* ---- platform services given to the application --------------------------------------------- */

static app_file platform_read_entire_file(const char *path, void *memory, size_t capacity) {
    app_file result = { 0, 0 };
    FILE *file = fopen(path, "rb");
    if (file) {
        size_t got = fread(memory, 1, capacity, file);
        if (!ferror(file)) { result.data = memory; result.size = got; }
        fclose(file);
    }
    return result;
}

static void platform_log(const char *message) {
    fprintf(stderr, "%s\n", message);
}

/* ---- application code loading ---------------------------------------------------------------- */

static APP_UPDATE(app_update_stub) {
    (void)memory; (void)input; (void)buffer;      /* used while no library is loaded */
}

typedef struct app_code {
    void          *handle;
    app_update_fn *update;
    struct timespec modified;
    int            is_valid;
} app_code;

static int file_modified_time(const char *path, struct timespec *out) {
    struct stat info;
    if (stat(path, &info) != 0) return 0;
    *out = info.st_mtim;
    return 1;
}

static int copy_file(const char *from, const char *to) {
    FILE *in = fopen(from, "rb");
    if (!in) return 0;
    FILE *out = fopen(to, "wb");
    if (!out) { fclose(in); return 0; }
    char block[65536];
    size_t got;
    int ok = 1;
    while ((got = fread(block, 1, sizeof(block), in)) > 0) {
        if (fwrite(block, 1, got, out) != got) { ok = 0; break; }
    }
    fclose(in);
    if (fclose(out) != 0) ok = 0;
    return ok;
}

static void unload_app_code(app_code *code) {
    if (code->handle) dlclose(code->handle);
    code->handle = 0;
    code->update = app_update_stub;
    code->is_valid = 0;
}

/* The library is copied to a unique temporary name before loading. The loader caches by path,
   so loading the same path twice would return the old code; and the build can overwrite the
   original while the copy is in use. */
static app_code load_app_code(const char *library_path, unsigned load_count) {
    app_code code;
    memset(&code, 0, sizeof(code));
    code.update = app_update_stub;

    char temp_path[512];
    snprintf(temp_path, sizeof(temp_path), "%s.loaded.%ld.%u", library_path, (long)getpid(), load_count);

    if (file_modified_time(library_path, &code.modified) && copy_file(library_path, temp_path)) {
        code.handle = dlopen(temp_path, RTLD_NOW | RTLD_LOCAL);
        unlink(temp_path);                         /* the mapping stays valid after the name is removed */
        if (code.handle) {
            app_update_fn *update = (app_update_fn *)dlsym(code.handle, "app_update");
            if (update) {
                code.update = update;
                code.is_valid = 1;
            }
        }
    }
    if (!code.is_valid && code.handle) { dlclose(code.handle); code.handle = 0; }
    return code;
}

static int library_changed(const char *library_path, const app_code *code) {
    struct timespec now;
    if (!file_modified_time(library_path, &now)) return 0;
    return now.tv_sec != code->modified.tv_sec || now.tv_nsec != code->modified.tv_nsec;
}

/* ---- input ------------------------------------------------------------------------------------ */

/* Stands in for a person at the controls: deterministic, so runs can be compared. */
static app_input synthetic_input(uint32_t frame) {
    app_input input;
    uint32_t h = frame * 2654435761u;
    input.dt = 1.0f / 60.0f;
    input.axis_x = (float)((int32_t)((h >> 8) & 0xFF) - 128) / 128.0f;
    input.axis_y = (float)((int32_t)((h >> 16) & 0xFF) - 128) / 128.0f;
    input.buttons = ((h >> 24) % 16 == 0) ? (uint32_t)AppButton_Action : 0u;
    return input;
}

/* ---- helpers ----------------------------------------------------------------------------------- */

static uint64_t hash_bytes(uint64_t hash, const void *data, size_t size) {
    const unsigned char *bytes = (const unsigned char *)data;
    for (size_t i = 0; i < size; ++i) { hash ^= bytes[i]; hash *= 1099511628211ull; }
    return hash;
}

static void *allocate_block(void *preferred_base, size_t size) {
    int flags = MAP_PRIVATE | MAP_ANONYMOUS;
    void *block = MAP_FAILED;
#if APP_INTERNAL && defined(MAP_FIXED_NOREPLACE)
    /* Fixed address in internal builds: a snapshot written by one run can be loaded by another,
       and any pointers stored inside the block remain valid. */
    block = mmap(preferred_base, size, PROT_READ | PROT_WRITE, flags | MAP_FIXED_NOREPLACE, -1, 0);
#else
    (void)preferred_base;
#endif
    if (block == MAP_FAILED) block = mmap(0, size, PROT_READ | PROT_WRITE, flags, -1, 0);
    return (block == MAP_FAILED) ? 0 : block;      /* fresh mappings are zero-filled */
}

static void sleep_ms(long ms) {
    if (ms > 0) {
        struct timespec t = { ms / 1000, (ms % 1000) * 1000000L };
        nanosleep(&t, 0);
    }
}

int main(int argc, char **argv) {
    uint32_t frames = 300;
    const char *library_path = "./build/libapp.so";
    const char *record_path = 0, *replay_path = 0;
    long sleep_per_frame_ms = 0;
    int loops = 1;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--lib") && i + 1 < argc) library_path = argv[++i];
        else if (!strcmp(argv[i], "--record") && i + 1 < argc) record_path = argv[++i];
        else if (!strcmp(argv[i], "--replay") && i + 1 < argc) replay_path = argv[++i];
        else if (!strcmp(argv[i], "--sleep-ms") && i + 1 < argc) sleep_per_frame_ms = atol(argv[++i]);
        else if (!strcmp(argv[i], "--loops") && i + 1 < argc) loops = atoi(argv[++i]);
        else frames = (uint32_t)strtoul(argv[i], 0, 10);
    }

    /* One allocation for everything the application will ever use. */
    size_t total_size = (size_t)PERMANENT_SIZE + TRANSIENT_SIZE;
    void *block = allocate_block((void *)0x200000000000ull, total_size);
    if (!block) { fprintf(stderr, "platform: cannot allocate memory\n"); return 1; }

    app_memory memory;
    memset(&memory, 0, sizeof(memory));
    memory.permanent_size = PERMANENT_SIZE;
    memory.permanent = block;
    memory.transient_size = TRANSIENT_SIZE;
    memory.transient = (char *)block + PERMANENT_SIZE;

    static uint32_t pixels[BUFFER_WIDTH * BUFFER_HEIGHT];
    app_offscreen_buffer buffer = { pixels, BUFFER_WIDTH, BUFFER_HEIGHT };

    unsigned load_count = 0;
    app_code code = load_app_code(library_path, load_count++);
    fprintf(stderr, "platform: application code %s\n", code.is_valid ? "loaded" : "NOT loaded, using stub");

    FILE *record_file = 0, *replay_file = 0;
    if (record_path) {
        record_file = fopen(record_path, "wb");
        if (!record_file) { fprintf(stderr, "platform: cannot write %s\n", record_path); return 1; }
        uint32_t header[2] = { RECORD_MAGIC, PERMANENT_SIZE };
        fwrite(header, sizeof(header), 1, record_file);
        fwrite(memory.permanent, PERMANENT_SIZE, 1, record_file);      /* snapshot at the start of recording */
    }
    if (replay_path) {
        replay_file = fopen(replay_path, "rb");
        uint32_t header[2] = { 0, 0 };
        if (!replay_file || fread(header, sizeof(header), 1, replay_file) != 1 ||
            header[0] != RECORD_MAGIC || header[1] != PERMANENT_SIZE) {
            fprintf(stderr, "platform: cannot replay %s\n", replay_path);
            return 1;
        }
    }

    uint64_t final_hash = 0;
    for (int loop = 0; loop < loops; ++loop) {
        if (replay_file) {
            /* Restore the snapshot: the application is back in the recorded starting state. */
            fseek(replay_file, (long)(2 * sizeof(uint32_t)), SEEK_SET);
            if (fread(memory.permanent, PERMANENT_SIZE, 1, replay_file) != 1) return 1;
        }

        for (uint32_t frame = 0; replay_file || frame < frames; ++frame) {
            /* Hot reload: a changed library is loaded between frames. State is untouched. */
            if (library_changed(library_path, &code)) {
                app_code fresh = load_app_code(library_path, load_count++);
                if (fresh.is_valid) {
                    unload_app_code(&code);
                    code = fresh;
                    fprintf(stderr, "platform: reloaded application code at frame %u\n", frame);
                }                                                   /* else: keep the old code, try again next frame */
            }

            app_input input;
            if (replay_file) {
                if (fread(&input, sizeof(input), 1, replay_file) != 1) break;   /* end of the recording */
            } else {
                input = synthetic_input(frame);
            }
            if (record_file) fwrite(&input, sizeof(input), 1, record_file);

            memory.read_entire_file = platform_read_entire_file;    /* set every frame: valid across reloads */
            memory.log = platform_log;

            code.update(&memory, &input, &buffer);

            /* A real platform layer presents the buffer here and waits for the frame boundary. */
            sleep_ms(sleep_per_frame_ms);
        }

        final_hash = hash_bytes(1469598103934665603ull, memory.permanent, PERMANENT_SIZE);
        final_hash = hash_bytes(final_hash, pixels, sizeof(pixels));
        if (loops > 1) fprintf(stderr, "platform: loop %d hash %016llx\n", loop, (unsigned long long)final_hash);
    }

    if (record_file) fclose(record_file);
    if (replay_file) fclose(replay_file);
    unload_app_code(&code);

    printf("state hash %016llx\n", (unsigned long long)final_hash);
    return 0;
}
