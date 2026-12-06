/* app.h - the whole contract between the platform layer and the application.

   The platform owns the process: memory, files, time, input devices, the window.
   The application is a pure function of (memory, input) that updates memory and
   draws into a buffer. It never calls the operating system.

   Original code written for this skill, following the architecture of Casey Muratori's
   Handmade Hero as described in public notes on days 11 to 25.
*/
#ifndef APP_H
#define APP_H

#include <stddef.h>
#include <stdint.h>

/* ---- what the platform gives the application every frame --------------------------------- */

enum {
    AppButton_Action = 1 << 0,
    AppButton_Reset  = 1 << 1,
};

typedef struct app_input {
    float    dt;                 /* fixed time step in seconds: the application never reads a clock */
    uint32_t buttons;            /* bit set while the button is held */
    float    axis_x, axis_y;     /* -1 .. 1 */
} app_input;

typedef struct app_offscreen_buffer {
    uint32_t *pixels;            /* 0xAARRGGBB, row-major */
    int32_t   width, height;
} app_offscreen_buffer;

/* ---- services the platform provides, as function pointers --------------------------------- */

typedef struct app_file {
    void  *data;                 /* NULL when the read failed */
    size_t size;
} app_file;

typedef app_file platform_read_entire_file_fn(const char *path, void *memory, size_t capacity);
typedef void     platform_log_fn(const char *message);

/* ---- memory: allocated once by the platform, zero-filled ----------------------------------- */

typedef struct app_memory {
    uint64_t permanent_size;
    void    *permanent;          /* all state that must survive between frames lives here */
    uint64_t transient_size;
    void    *transient;          /* scratch and caches; may be discarded by the platform */

    platform_read_entire_file_fn *read_entire_file;    /* refreshed by the platform every frame */
    platform_log_fn              *log;
} app_memory;

/* ---- the one function the application exports ---------------------------------------------- */

#define APP_UPDATE(name) void name(app_memory *memory, const app_input *input, app_offscreen_buffer *buffer)
typedef APP_UPDATE(app_update_fn);

#if defined(_WIN32)
#  define APP_EXPORT __declspec(dllexport)
#else
#  define APP_EXPORT __attribute__((visibility("default")))
#endif

#endif /* APP_H */
