---
name: immediate-mode-ui
description: Builds user interfaces in immediate mode, where the UI is declared by plain function calls every frame, widgets return their interaction result directly, and the library retains only "hot" and "active" IDs instead of a widget tree. Use when building tool, editor, debug, inspector, game or embedded UIs; when retained widget state keeps going out of sync with application state; when UI code is dominated by callbacks, listeners and data binding; when writing or extending an immediate-mode library (for example Dear ImGui, egui or a custom one); or when a simple custom UI is needed without a framework. Includes a tested minimal C core. The pattern applies in any language.
metadata:
  tier: "B (reference implementation in C; pattern is language-agnostic)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Immediate-mode UI

In a retained-mode UI, the program creates widget objects, registers callbacks on them, and then keeps the widgets' copy of the data in step with its own. Most UI bugs live in that synchronisation. In immediate mode there are no widget objects. Every frame the program runs code that says what the UI is:

```c
if (imui_button(&ui, "Save")) save_document();
imui_checkbox(&ui, "Snap to grid", &settings.snap);
imui_slider(&ui, "Volume", &settings.volume, 0.0f, 1.0f);
```

The call draws the widget and returns what the user did to it. The data stays in the application's own variables. A widget exists if its code ran this frame and does not exist if it did not, so showing, hiding and reordering UI is ordinary control flow.

You are expected to choose the structure, write the code and test interactions with scripted input.

**Priority order.** (1) Explicit instructions and the UI framework already used by the repository. (2) Accessibility and platform requirements. (3) The rules below.

**Evidence labels.** `[M]` Muratori (2005 video and later remarks). `[GE]` general engineering practice in immediate-mode libraries, not attributed to him.

## The interaction model `[M]`

The library keeps two IDs between frames:

| ID | Meaning |
|---|---|
| **hot** | The widget under the cursor: the one that would react if the user pressed now |
| **active** | The widget the user is interacting with: the mouse went down on it and has not come up |

Every widget runs the same small routine:

1. If the cursor is inside my rectangle, and no other widget is active, I am a candidate for hot.
2. If I am hot and the mouse just went down, I become active.
3. If I am active and the mouse just went up, I stop being active; if the cursor is still on me, that is a click.

Everything else (sliders, drag handles, text fields, menus) is a variation on this.

Required behaviours, all covered by `assets/imui_test.c`:

- Press and release on a button is one click, reported on release.
- Press on a button, drag away, release elsewhere: no click.
- Press outside, drag onto a button, release: no click.
- While one widget is active, no other widget becomes hot.
- A slider being dragged stays active when the cursor leaves its rectangle.

## Rules

1. **Application data is the only copy.** Widgets read and write the application's variables through pointers or return values. Do not mirror values inside the UI layer. `[M]`
2. **Widgets are function calls that return their result.** No callbacks, no listener registration. `[M]`
3. **Retain as little as possible:** hot, active, keyboard focus, and small per-widget state that has no home in the application (scroll offset, text cursor, animation time), stored in a table keyed by ID. `[M]` `[GE]`
4. **IDs must be stable across frames and unique within a frame.** Derive them from a label plus the enclosing scope. In loops, push the loop item's identity (index or key) as a scope. Never derive an ID from draw order alone. `[GE]`
5. **Resolve "hot" once per frame.** Widgets propose themselves; the last one drawn under the cursor wins at the end of the frame. This makes overlap follow draw order and costs one frame of latency on hover. `[GE]`
6. **Separate building from drawing.** Widgets append draw commands to a list; the caller renders the list. The library performs no rendering and reads no devices. `[GE]`
7. **Keep layout as a small cursor struct** (position, width, row height) advanced by each widget. Derive sizes at the end (a panel's height is where the cursor ended) instead of counting items up front. `[M]`
8. **Build the UI every frame, unconditionally.** Do not cache widget trees to "avoid work" until a profile shows UI building is a cost. `[GE]`
9. **Handle input for a widget in the same call that draws it.** State changes take effect in this frame's remaining code and are visible to later widgets. `[GE]`
10. **Zero-initialised context is valid.** No set-up call is required. `[GE]`

## Implementation

`assets/imui.h` is a complete minimal core, original to this bundle (about 200 lines of C, valid C++), tested with GCC and Clang. It provides IDs with a scope stack, frame begin and end, a column layout, the shared interaction routine, button, checkbox, slider, and a draw-command list. It reads no input and draws nothing itself.

`assets/imui_test.c` drives it with scripted mouse input and checks every behaviour above. Use the same technique to test your own widgets: feed a sequence of inputs, call the UI function each frame, assert on application state.

## Procedure for adding a widget

1. Choose its ID: hash of label plus scope.
2. Take a rectangle from the layout.
3. Call the shared interaction routine with the ID and rectangle.
4. While active, update the application value from the input (for a slider: cursor position mapped to the value range).
5. Append draw commands using hot and active to pick colours.
6. Return what the caller needs: clicked, changed, or the new value.
7. Add a scripted-input test.

## Common extensions `[GE]`

| Need | Approach |
|---|---|
| Keyboard focus and tab order | A third retained ID, `focused`; widgets register in call order; Tab moves to the next registered ID |
| Text input | Per-ID state for cursor and selection; the text buffer belongs to the application |
| Scrolling regions | Per-ID scroll offset; clip rectangle pushed on a stack; skip drawing rows outside the clip |
| Very long lists | Compute the visible index range from the scroll offset and row height; call widgets only for those rows |
| Automatic layout (sizes depending on content or siblings) | Two passes: build a lightweight per-frame tree while declaring, compute sizes, then emit draw commands; or use last frame's sizes |
| Animation | Per-ID animated value moved toward a target each frame |
| Overlapping windows, popups, tooltips | Draw-order layers; hot resolution by topmost layer; popups drawn last |
| Touch (no hover) | Set hot and active on the same frame as the press |
| Multiple pointers or controllers | One hot and active pair per pointer |

Caching and layout techniques in current libraries (Dear ImGui, egui, the work of Ryan Fleury and others) go well beyond the original idea. Those are their designs; attribute accordingly.

## Relation to declarative frameworks

Component frameworks that re-run a render function and reconcile the result against a retained tree offer a similar programming model on top of retained widgets. If the project already uses one, follow it. The rules that still carry over: keep one source of truth in application state, derive rather than store, and avoid hand-synchronised copies.

## When not to apply

- Applications that must expose a full accessibility tree, native text input with input-method support, or platform-native controls: use the platform's retained toolkit or a library that provides these.
- Document-like UIs with complex text layout and styling: use a layout engine built for that.
- Battery-sensitive applications that are mostly idle: redrawing every frame wastes power unless the loop sleeps when no input arrives. Redraw on input or on animation only.
- A repository standardised on another UI framework.

## Self-check before finishing

- No application value is stored twice.
- No callbacks or listener registration in widget code.
- IDs are stable across frames and unique in loops.
- Press-release, drag-off and drag-on cases are tested with scripted input.
- The library layer performs no drawing and no device input.
- The idle case does not spin the CPU unless the application needs continuous rendering.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `assets/imui.h`, `assets/imui_test.c`: the core and its tests.
- `references/languages.md`: the same core in TypeScript, and notes for Rust, Python, Go and Swift.
- `references/evidence.md`: history, attribution and limits.
