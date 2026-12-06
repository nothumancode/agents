/* app.c - the application, built as a shared library and reloaded while the platform runs.

   Rules that keep reloading and replay working:
     - no global or static mutable variables: all state is in memory->permanent
     - no operating-system calls: use the services in app_memory
     - no clocks and no hidden randomness: time comes from input->dt, random numbers from state
     - no pointers to functions or to string literals stored in state: they move on reload
     - the state struct keeps its layout while a session is live; append fields at the end
*/
#include "app.h"

#ifndef APP_SPEED
#  define APP_SPEED 20.0f        /* change this, rebuild, and the running program picks it up */
#endif

typedef struct app_state {
    int32_t  initialized;        /* zero-filled memory means "not yet initialised" */
    uint32_t frame;
    uint32_t rng;
    uint32_t color;
    uint32_t action_count;
    float    x, y;
} app_state;

static uint32_t next_random(app_state *state) {
    state->rng = state->rng * 1664525u + 1013904223u;
    return state->rng;
}

APP_EXPORT APP_UPDATE(app_update) {
    app_state *state = (app_state *)memory->permanent;

    if (!state->initialized || (input->buttons & AppButton_Reset)) {
        state->initialized = 1;
        state->rng = 12345;
        state->color = 0xFF3366FFu;
        state->x = (float)buffer->width * 0.5f;
        state->y = (float)buffer->height * 0.5f;
        if (memory->log) memory->log("app: state initialised");
    }

    state->x += input->axis_x * APP_SPEED * input->dt;
    state->y += input->axis_y * APP_SPEED * input->dt;
    while (state->x < 0.0f) state->x += (float)buffer->width;
    while (state->x >= (float)buffer->width) state->x -= (float)buffer->width;
    while (state->y < 0.0f) state->y += (float)buffer->height;
    while (state->y >= (float)buffer->height) state->y -= (float)buffer->height;

    if (input->buttons & AppButton_Action) {
        state->action_count += 1;
        state->color = 0xFF000000u | (next_random(state) >> 8);
    }

    /* Draw: clear, then a 3x3 block at the position. */
    int32_t count = buffer->width * buffer->height;
    for (int32_t i = 0; i < count; ++i) buffer->pixels[i] = 0xFF101010u;
    int32_t cx = (int32_t)state->x, cy = (int32_t)state->y;
    for (int32_t dy = -1; dy <= 1; ++dy) {
        for (int32_t dx = -1; dx <= 1; ++dx) {
            int32_t px = (cx + dx + buffer->width) % buffer->width;
            int32_t py = (cy + dy + buffer->height) % buffer->height;
            buffer->pixels[py * buffer->width + px] = state->color;
        }
    }

    state->frame += 1;
}
