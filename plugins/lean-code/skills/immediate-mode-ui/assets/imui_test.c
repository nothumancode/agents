/* imui_test.c - drives imui.h with scripted input and checks the interaction rules.

   Build and run:
       cc -std=c11 -Wall -Wextra imui_test.c -o imui_test && ./imui_test
*/
#include <stdio.h>
#include <string.h>

#include "imui.h"

typedef struct app_settings {
    int   snap;
    float volume;
    int   save_count;
    int   row_clicks[3];
} app_settings;

/* The whole UI. Called every frame. There is no setup code and no widget objects. */
static float build_ui(imui_context *ui, app_settings *settings) {
    imui_begin_panel(ui, 10.0f, 10.0f, 200.0f, 20.0f);
    if (imui_button(ui, "Save")) settings->save_count += 1;
    imui_checkbox(ui, "Snap", &settings->snap);
    imui_slider(ui, "Volume", &settings->volume, 0.0f, 1.0f);
    for (int i = 0; i < 3; ++i) {
        imui_push_id(ui, (uint64_t)i);                 /* same label, different ID */
        if (imui_button(ui, "Row")) settings->row_clicks[i] += 1;
        imui_pop_id(ui);
    }
    return imui_end_panel(ui);
}

static int failures;
#define CHECK(condition) do { if (!(condition)) { printf("FAILED line %d: %s\n", __LINE__, #condition); failures += 1; } } while (0)

static imui_draw_command commands[256];

static float frame(imui_context *ui, app_settings *settings, float x, float y, int down) {
    imui_input input = { x, y, down };
    imui_begin_frame(ui, input, commands, 256);
    float height = build_ui(ui, settings);
    imui_end_frame(ui);
    return height;
}

int main(void) {
    imui_context ui;
    app_settings settings;
    memset(&ui, 0, sizeof(ui));                        /* zero is the valid initial state */
    memset(&settings, 0, sizeof(settings));

    /* Rows: Save y 10..30, Snap 34..54, Volume 58..78, Row0 82..102, Row1 106..126, Row2 130..150. */

    /* Layout height is derived: 6 rows of 20 plus 4 spacing each. */
    float height = frame(&ui, &settings, 0.0f, 0.0f, 0);
    CHECK(height == 6.0f * 24.0f);
    CHECK(ui.command_count == 2 + 2 + 3 + 3 * 2);

    /* Press and release on Save: one click, on the release frame. */
    frame(&ui, &settings, 50.0f, 20.0f, 0);            /* hover: becomes hot at end of frame */
    CHECK(ui.hot != 0 && ui.active == 0);
    frame(&ui, &settings, 50.0f, 20.0f, 1);            /* press: becomes active */
    CHECK(ui.active == ui.hot && settings.save_count == 0);
    frame(&ui, &settings, 50.0f, 20.0f, 1);            /* hold: nothing happens */
    CHECK(settings.save_count == 0);
    frame(&ui, &settings, 50.0f, 20.0f, 0);            /* release: click */
    CHECK(settings.save_count == 1 && ui.active == 0);

    /* Press on Save, drag off, release elsewhere: no click. */
    frame(&ui, &settings, 50.0f, 20.0f, 0);
    frame(&ui, &settings, 50.0f, 20.0f, 1);
    frame(&ui, &settings, 50.0f, 44.0f, 1);            /* over Snap while Save is active: Snap must not become hot */
    CHECK(ui.hot == 0);
    frame(&ui, &settings, 50.0f, 44.0f, 0);
    CHECK(settings.save_count == 1 && settings.snap == 0);

    /* Press outside, drag onto Save, release: no click. */
    frame(&ui, &settings, 400.0f, 400.0f, 0);
    frame(&ui, &settings, 400.0f, 400.0f, 1);
    frame(&ui, &settings, 50.0f, 20.0f, 1);
    frame(&ui, &settings, 50.0f, 20.0f, 0);
    CHECK(settings.save_count == 1);

    /* Checkbox toggles application state directly. */
    frame(&ui, &settings, 50.0f, 44.0f, 0);
    frame(&ui, &settings, 50.0f, 44.0f, 1);
    frame(&ui, &settings, 50.0f, 44.0f, 0);
    CHECK(settings.snap == 1);

    /* Slider: drag to the middle, then beyond the right edge (clamped), still active outside its rect. */
    frame(&ui, &settings, 20.0f, 68.0f, 0);
    frame(&ui, &settings, 20.0f, 68.0f, 1);
    frame(&ui, &settings, 110.0f, 68.0f, 1);
    CHECK(settings.volume > 0.49f && settings.volume < 0.51f);
    frame(&ui, &settings, 500.0f, 300.0f, 1);
    CHECK(settings.volume == 1.0f);
    frame(&ui, &settings, 500.0f, 300.0f, 0);
    CHECK(ui.active == 0);

    /* Same label in a loop: IDs differ, only the pressed row reacts. */
    frame(&ui, &settings, 50.0f, 116.0f, 0);
    frame(&ui, &settings, 50.0f, 116.0f, 1);
    frame(&ui, &settings, 50.0f, 116.0f, 0);
    CHECK(settings.row_clicks[0] == 0 && settings.row_clicks[1] == 1 && settings.row_clicks[2] == 0);

    /* The application changed its own state between frames: the UI simply shows it. Nothing to synchronise. */
    settings.volume = 0.25f;
    frame(&ui, &settings, 0.0f, 0.0f, 0);
    CHECK(commands[5].rect.w == 50.0f);                /* slider fill: 0.25 of 200 */

    printf("%s\n", failures ? "imui tests FAILED" : "imui tests passed");
    return failures ? 1 : 0;
}
