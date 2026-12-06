/* imui.h - a minimal immediate-mode UI core: hot/active interaction, IDs, a row layout,
   buttons, checkboxes and sliders, and a draw-command list.

   Original code written for this skill. The interaction model (the UI is re-declared by
   procedural calls every frame; the library retains only which widget is "hot" and which
   is "active") is the one Casey Muratori presented in his 2005 immediate-mode GUI video.

   The library does no drawing and no input reading. The caller passes input in and
   receives a list of draw commands: flow control stays with the caller.

   Per frame:
       imui_begin_frame(&ui, input, commands, capacity);
       imui_begin_panel(&ui, x, y, width, row_height);
       if (imui_button(&ui, "Save")) save();
       imui_checkbox(&ui, "Snap", &settings.snap);
       imui_slider(&ui, "Volume", &settings.volume, 0.0f, 1.0f);
       float height = imui_end_panel(&ui);
       imui_end_frame(&ui);
       draw(commands, ui.command_count);
*/
#ifndef IMUI_H
#define IMUI_H

#include <stddef.h>
#include <stdint.h>

typedef uint64_t imui_id;

typedef struct imui_rect { float x, y, w, h; } imui_rect;

typedef struct imui_input {
    float mouse_x, mouse_y;
    int   mouse_down;                 /* 1 while the primary button is held */
} imui_input;

typedef enum imui_draw_kind { ImuiDraw_Rect, ImuiDraw_Text } imui_draw_kind;

typedef struct imui_draw_command {
    imui_draw_kind kind;
    imui_rect      rect;
    uint32_t       color;             /* 0xAARRGGBB */
    const char    *text;              /* valid until the caller's string goes away */
} imui_draw_command;

#define IMUI_ID_STACK_DEPTH 16

typedef struct imui_context {
    /* Retained between frames. This is all the UI state the library keeps. */
    imui_id hot;                      /* under the cursor: about to be interacted with */
    imui_id active;                   /* being interacted with: the mouse went down on it */
    int     mouse_was_down;

    /* Valid during a frame. */
    imui_input input;
    int        mouse_went_down, mouse_went_up;
    imui_id    hot_candidate;

    imui_id id_stack[IMUI_ID_STACK_DEPTH];
    int     id_stack_count;

    float panel_x, panel_top, panel_w, row_h, at_y, spacing;

    imui_draw_command *commands;
    int                command_count, command_capacity;
} imui_context;

/* ---- IDs ------------------------------------------------------------------------------------ */

/* FNV-1a over the label, seeded by the enclosing ID scope. Stable across frames as long as
   the label and scope are stable. */
static inline imui_id imui_hash(const char *text, imui_id seed) {
    imui_id hash = seed ? seed : 1469598103934665603ull;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        hash ^= *p;
        hash *= 1099511628211ull;
    }
    return hash ? hash : 1;           /* 0 is reserved for "none" */
}

static inline imui_id imui__seed(const imui_context *ui) {
    return ui->id_stack_count ? ui->id_stack[ui->id_stack_count - 1] : 0;
}

/* Use inside loops so that widgets with the same label get different IDs. */
static inline void imui_push_id(imui_context *ui, uint64_t value) {
    if (ui->id_stack_count < IMUI_ID_STACK_DEPTH) {
        imui_id seed = imui__seed(ui);
        imui_id id = (seed ? seed : 1469598103934665603ull) ^ (value + 0x9E3779B97F4A7C15ull);
        id *= 1099511628211ull;
        ui->id_stack[ui->id_stack_count++] = id ? id : 1;
    }
}

static inline void imui_pop_id(imui_context *ui) {
    if (ui->id_stack_count > 0) ui->id_stack_count -= 1;
}

/* ---- frame ---------------------------------------------------------------------------------- */

static inline void imui_begin_frame(imui_context *ui, imui_input input, imui_draw_command *commands, int capacity) {
    ui->input = input;
    ui->mouse_went_down = input.mouse_down && !ui->mouse_was_down;
    ui->mouse_went_up = !input.mouse_down && ui->mouse_was_down;
    ui->hot_candidate = 0;
    ui->id_stack_count = 0;
    ui->commands = commands;
    ui->command_count = 0;
    ui->command_capacity = capacity;
}

static inline void imui_end_frame(imui_context *ui) {
    ui->hot = ui->hot_candidate;                       /* resolved once per frame: the last widget drawn under the cursor wins */
    if (!ui->input.mouse_down) ui->active = 0;         /* a widget that vanished while active cannot stay active */
    ui->mouse_was_down = ui->input.mouse_down;
}

/* ---- drawing -------------------------------------------------------------------------------- */

static inline void imui__push(imui_context *ui, imui_draw_kind kind, imui_rect rect, uint32_t color, const char *text) {
    if (ui->command_count < ui->command_capacity) {
        imui_draw_command *c = &ui->commands[ui->command_count++];
        c->kind = kind;
        c->rect = rect;
        c->color = color;
        c->text = text;
    }
}

/* ---- layout: a column of rows --------------------------------------------------------------- */

static inline void imui_begin_panel(imui_context *ui, float x, float y, float width, float row_height) {
    ui->panel_x = x;
    ui->panel_top = y;
    ui->panel_w = width;
    ui->row_h = row_height;
    ui->at_y = y;
    ui->spacing = 4.0f;
}

static inline imui_rect imui_next_row(imui_context *ui) {
    imui_rect r = { ui->panel_x, ui->at_y, ui->panel_w, ui->row_h };
    ui->at_y += ui->row_h + ui->spacing;
    return r;
}

/* The height is derived from the rows actually placed; nobody counts rows by hand. */
static inline float imui_end_panel(imui_context *ui) {
    return ui->at_y - ui->panel_top;
}

/* ---- interaction ---------------------------------------------------------------------------- */

static inline int imui__inside(imui_rect r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

/* The core of every widget. Returns 1 on the frame the mouse is released over the widget
   after having been pressed on it. */
static inline int imui_behavior(imui_context *ui, imui_id id, imui_rect rect) {
    int clicked = 0;
    int inside = imui__inside(rect, ui->input.mouse_x, ui->input.mouse_y);

    /* While some widget is active, no other widget can become hot. */
    if (inside && (ui->active == 0 || ui->active == id)) ui->hot_candidate = id;

    if (ui->active == id) {
        if (ui->mouse_went_up) {
            clicked = (ui->hot == id) && inside;
            ui->active = 0;
        }
    } else if (ui->hot == id && ui->mouse_went_down) {
        ui->active = id;
    }
    return clicked;
}

static inline uint32_t imui__state_color(const imui_context *ui, imui_id id) {
    if (ui->active == id) return 0xFF2D6CDFu;
    if (ui->hot == id) return 0xFF4A4A4Au;
    return 0xFF333333u;
}

/* ---- widgets -------------------------------------------------------------------------------- */

static inline int imui_button_rect(imui_context *ui, imui_id id, imui_rect rect, const char *label) {
    int clicked = imui_behavior(ui, id, rect);
    imui__push(ui, ImuiDraw_Rect, rect, imui__state_color(ui, id), 0);
    imui__push(ui, ImuiDraw_Text, rect, 0xFFFFFFFFu, label);
    return clicked;
}

static inline int imui_button(imui_context *ui, const char *label) {
    return imui_button_rect(ui, imui_hash(label, imui__seed(ui)), imui_next_row(ui), label);
}

/* The value lives in the application. Returns 1 on the frame it changed. */
static inline int imui_checkbox(imui_context *ui, const char *label, int *value) {
    int changed = imui_button(ui, label);
    if (changed) *value = !*value;
    return changed;
}

/* Returns 1 on frames where the value changed. */
static inline int imui_slider(imui_context *ui, const char *label, float *value, float min, float max) {
    imui_id id = imui_hash(label, imui__seed(ui));
    imui_rect rect = imui_next_row(ui);
    float before = *value;
    imui_behavior(ui, id, rect);
    if (ui->active == id && rect.w > 0.0f) {
        float t = (ui->input.mouse_x - rect.x) / rect.w;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        *value = min + t * (max - min);
    }
    float fill = (max > min) ? (*value - min) / (max - min) : 0.0f;
    imui_rect filled = { rect.x, rect.y, rect.w * fill, rect.h };
    imui__push(ui, ImuiDraw_Rect, rect, imui__state_color(ui, id), 0);
    imui__push(ui, ImuiDraw_Rect, filled, 0xFF2D6CDFu, 0);
    imui__push(ui, ImuiDraw_Text, rect, 0xFFFFFFFFu, label);
    return *value != before;
}

#endif /* IMUI_H */
