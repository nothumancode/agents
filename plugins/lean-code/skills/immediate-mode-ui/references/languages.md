# Immediate-mode UI in other languages

The pattern needs only functions, a small context object and stable IDs. General engineering practice `[GE]`; code is original and illustrative.

Contents: TypeScript · Rust · Python · Go · Swift

## TypeScript

A complete core for a canvas or any renderer. The caller supplies input and receives draw commands.

```ts
export type Rect = { x: number; y: number; w: number; h: number };
export type Input = { mouseX: number; mouseY: number; mouseDown: boolean };
export type DrawCommand =
  | { kind: "rect"; rect: Rect; color: string }
  | { kind: "text"; rect: Rect; color: string; text: string };

export type Ui = {
  hot: string | null;          // retained
  active: string | null;       // retained
  mouseWasDown: boolean;       // retained
  input: Input;
  wentDown: boolean;
  wentUp: boolean;
  hotCandidate: string | null;
  scope: string[];
  x: number; top: number; w: number; rowH: number; atY: number;
  commands: DrawCommand[];
};

export function createUi(): Ui {
  return {
    hot: null, active: null, mouseWasDown: false,
    input: { mouseX: 0, mouseY: 0, mouseDown: false },
    wentDown: false, wentUp: false, hotCandidate: null, scope: [],
    x: 0, top: 0, w: 0, rowH: 0, atY: 0, commands: [],
  };
}

export function beginFrame(ui: Ui, input: Input): void {
  ui.input = input;
  ui.wentDown = input.mouseDown && !ui.mouseWasDown;
  ui.wentUp = !input.mouseDown && ui.mouseWasDown;
  ui.hotCandidate = null;
  ui.scope.length = 0;
  ui.commands.length = 0;
}

export function endFrame(ui: Ui): void {
  ui.hot = ui.hotCandidate;
  if (!ui.input.mouseDown) ui.active = null;
  ui.mouseWasDown = ui.input.mouseDown;
}

export function beginPanel(ui: Ui, x: number, y: number, w: number, rowH: number): void {
  ui.x = x; ui.top = y; ui.w = w; ui.rowH = rowH; ui.atY = y;
}

export function endPanel(ui: Ui): number {
  return ui.atY - ui.top;                      // derived height
}

function nextRow(ui: Ui): Rect {
  const r = { x: ui.x, y: ui.atY, w: ui.w, h: ui.rowH };
  ui.atY += ui.rowH + 4;
  return r;
}

function idFor(ui: Ui, label: string): string {
  return ui.scope.join("/") + "/" + label;
}

function behavior(ui: Ui, id: string, r: Rect): boolean {
  const { mouseX: mx, mouseY: my } = ui.input;
  const inside = mx >= r.x && mx < r.x + r.w && my >= r.y && my < r.y + r.h;
  if (inside && (ui.active === null || ui.active === id)) ui.hotCandidate = id;
  let clicked = false;
  if (ui.active === id) {
    if (ui.wentUp) { clicked = ui.hot === id && inside; ui.active = null; }
  } else if (ui.hot === id && ui.wentDown) {
    ui.active = id;
  }
  return clicked;
}

export function button(ui: Ui, label: string): boolean {
  const id = idFor(ui, label);
  const r = nextRow(ui);
  const clicked = behavior(ui, id, r);
  const color = ui.active === id ? "#2d6cdf" : ui.hot === id ? "#4a4a4a" : "#333333";
  ui.commands.push({ kind: "rect", rect: r, color }, { kind: "text", rect: r, color: "#ffffff", text: label });
  return clicked;
}

/** Returns the new value; the application stores it. */
export function slider(ui: Ui, label: string, value: number, min: number, max: number): number {
  const id = idFor(ui, label);
  const r = nextRow(ui);
  behavior(ui, id, r);
  if (ui.active === id && r.w > 0) {
    const t = Math.min(1, Math.max(0, (ui.input.mouseX - r.x) / r.w));
    value = min + t * (max - min);
  }
  const fill = max > min ? (value - min) / (max - min) : 0;
  const color = ui.active === id ? "#2d6cdf" : ui.hot === id ? "#4a4a4a" : "#333333";
  ui.commands.push(
    { kind: "rect", rect: r, color },
    { kind: "rect", rect: { ...r, w: r.w * fill }, color: "#2d6cdf" },
    { kind: "text", rect: r, color: "#ffffff", text: label },
  );
  return value;
}

/** Scope for loops: same label, different IDs. */
export function withId<T>(ui: Ui, key: string | number, body: () => T): T {
  ui.scope.push(String(key));
  try { return body(); } finally { ui.scope.pop(); }
}
```

Usage, once per animation frame or per input event:

```ts
beginFrame(ui, input);
beginPanel(ui, 10, 10, 200, 20);
if (button(ui, "Save")) save();
settings.volume = slider(ui, "Volume", settings.volume, 0, 1);
items.forEach((item, i) => withId(ui, i, () => { if (button(ui, "Delete")) remove(item); }));
endPanel(ui);
endFrame(ui);
render(ui.commands);
```

Test it the same way as the C version: call the frame function with scripted inputs and assert on application state.

## Rust

- Widgets take `&mut Ui` and `&mut` references to application values, and return a small response struct (`clicked`, `changed`).
- The borrow checker fits the model well: the UI borrows application state only for the duration of each call.
- IDs: hash the label with the standard hasher, seeded by a scope stack held in the context.
- Draw commands: a `Vec` owned by the context, cleared (capacity kept) each frame.
- A mature library exists in the ecosystem (egui). Prefer it for application work; write a core like this one for embedded, game-internal or teaching use. Check its current API before use.

## Python

- Widgets are functions over a context object: `if ui.button("Save"): save()`.
- Return new values instead of mutating through references: `settings.volume = ui.slider("Volume", settings.volume, 0, 1)`.
- Use a context manager for ID scopes: `with ui.scope(i): ...`.
- Bindings for Dear ImGui exist for Python; check current package names and maintenance before adding one.

## Go

- Widgets are methods on a `*UI` struct; values are passed by pointer (`ui.Slider("Volume", &settings.Volume, 0, 1)`), results returned as `bool`.
- Reuse the draw-command slice each frame: `ui.commands = ui.commands[:0]`.
- IDs: FNV hash from the standard library over scope and label.

## Swift

- Widgets are functions taking `inout` application values: `ui.slider("Volume", &settings.volume, in: 0...1)`.
- Keep the context a struct passed `inout`, or a final class if it must be shared.
- On Apple platforms, the system frameworks are retained and provide accessibility; use an immediate-mode layer for custom-rendered tools and games, not for standard application UI.
