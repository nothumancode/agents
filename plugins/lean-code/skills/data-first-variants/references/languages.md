# Data-first variants: per-language examples

All code is original and illustrative. Runtime cost notes are general engineering knowledge `[GE]`; confirm with a measurement when they decide a design.

Contents: Rust · Swift · TypeScript · Python · Go · C · C++ · Struct of arrays

## Rust

```rust
#[derive(Clone, Copy, Debug)]
pub enum Shape {
    Square { side: f32 },
    Rectangle { w: f32, h: f32 },
    Triangle { base: f32, h: f32 },
    Circle { r: f32 },
}

pub fn area(s: Shape) -> f32 {
    match s {                                   // no `_ =>`: a new variant fails to compile here
        Shape::Square { side } => side * side,
        Shape::Rectangle { w, h } => w * h,
        Shape::Triangle { base, h } => 0.5 * base * h,
        Shape::Circle { r } => std::f32::consts::PI * r * r,
    }
}

pub fn total_area(shapes: &[Shape]) -> f32 {    // Vec<Shape> is contiguous, by value
    shapes.iter().map(|&s| area(s)).sum()
}
```

Table form, when the cases share a formula:

```rust
#[derive(Clone, Copy)]
#[repr(u8)]
pub enum Kind { Square = 0, Rectangle = 1, Triangle = 2, Circle = 3 }

#[derive(Clone, Copy)]
pub struct FlatShape { pub kind: Kind, pub w: f32, pub h: f32 }

const AREA_COEFF: [f32; 4] = [1.0, 1.0, 0.5, std::f32::consts::PI];

pub fn flat_area(s: FlatShape) -> f32 { AREA_COEFF[s.kind as usize] * s.w * s.h }
```

Notes:
- An enum is as large as its largest variant. Box a rare, large payload: `Big(Box<BigPayload>)`.
- `Vec<Box<dyn Trait>>` means one heap allocation and one indirect call per element. Use it when outside crates must add implementations.
- Generics (`fn f<T: Trait>`) dispatch statically but each call site still handles one type; they do not replace an enum for mixed collections.
- Mark public enums `#[non_exhaustive]` only when you intend to add variants without a breaking release; it forces a wildcard arm on users.

## Swift

```swift
enum Shape {
    case square(side: Float)
    case rectangle(w: Float, h: Float)
    case triangle(base: Float, h: Float)
    case circle(r: Float)
}

func area(_ s: Shape) -> Float {
    switch s {                                  // no `default`: a new case fails to compile here
    case .square(let side):       return side * side
    case .rectangle(let w, let h): return w * h
    case .triangle(let base, let h): return 0.5 * base * h
    case .circle(let r):          return .pi * r * r
    }
}

func totalArea(_ shapes: [Shape]) -> Float {
    var sum: Float = 0
    for s in shapes { sum += area(s) }
    return sum
}
```

Notes:
- `[Shape]` of an enum or struct stores values inline. An array of class instances stores references and pays reference counting on access.
- `any Protocol` values are existential boxes with dynamic dispatch; prefer enums or generics (`some Protocol`) in hot code.
- Use `indirect` only for recursive cases; it allocates.
- Swift examples in this bundle were not compiled.

## TypeScript

```ts
type Shape =
  | { kind: "square"; side: number }
  | { kind: "rectangle"; w: number; h: number }
  | { kind: "triangle"; base: number; h: number }
  | { kind: "circle"; r: number };

function area(s: Shape): number {
  switch (s.kind) {
    case "square":    return s.side * s.side;
    case "rectangle": return s.w * s.h;
    case "triangle":  return 0.5 * s.base * s.h;
    case "circle":    return Math.PI * s.r * s.r;
    default: {
      const unreachable: never = s;             // a new variant fails to type-check here
      return unreachable;
    }
  }
}
```

Bulk numeric form: same-shape records or typed arrays, with a coefficient table.

```ts
const enum Kind { Square = 0, Rectangle = 1, Triangle = 2, Circle = 3 }
const AREA_COEFF = new Float64Array([1, 1, 0.5, Math.PI]);

function totalArea(kinds: Uint8Array, w: Float64Array, h: Float64Array): number {
  let sum = 0;
  for (let i = 0; i < kinds.length; i++) sum += AREA_COEFF[kinds[i]!]! * w[i]! * h[i]!;
  return sum;
}
```

Notes:
- JavaScript engines specialise property access by object shape. A function that receives objects with many different shapes becomes slower than one that always sees the same shape. For hot code, give every variant the same fields in the same order, or use typed arrays.
- Class hierarchies with overridden methods give the same shape problem plus prototype lookups.
- Use string tags for readability and stability in JSON; use numeric tags in typed arrays.

## Python

```python
import math
from dataclasses import dataclass
from typing import assert_never


@dataclass(frozen=True, slots=True)
class Square:
    side: float


@dataclass(frozen=True, slots=True)
class Rectangle:
    w: float
    h: float


@dataclass(frozen=True, slots=True)
class Triangle:
    base: float
    h: float


@dataclass(frozen=True, slots=True)
class Circle:
    r: float


Shape = Square | Rectangle | Triangle | Circle


def area(s: Shape) -> float:
    match s:
        case Square(side):
            return side * side
        case Rectangle(w, h):
            return w * h
        case Triangle(base, h):
            return 0.5 * base * h
        case Circle(r):
            return math.pi * r * r
        case _:
            assert_never(s)          # a type checker reports a missing variant here
```

Bulk form: columns and a coefficient table. This moves the loop out of the interpreter.

```python
import numpy as np

SQUARE, RECTANGLE, TRIANGLE, CIRCLE = range(4)
AREA_COEFF = np.array([1.0, 1.0, 0.5, np.pi])


def total_area(kinds: np.ndarray, w: np.ndarray, h: np.ndarray) -> float:
    return float((AREA_COEFF[kinds] * w * h).sum())
```

Notes:
- Per-object overhead dominates in CPython. For more than a few thousand records processed together, prefer columns.
- A dict from tag to function is a fine dispatch table for behaviour that is not a shared formula.
- Avoid deep inheritance for variants; `isinstance` chains without `assert_never` lose exhaustiveness.

## Go

Go has no sum type. Two forms are common.

Flat struct with a kind tag (best for bulk data and shared formulas):

```go
package shapes

import "math"

type Kind uint8

const (
	KindNone Kind = iota // zero value is harmless
	KindSquare
	KindRectangle
	KindTriangle
	KindCircle
	kindCount
)

type Shape struct {
	Kind Kind
	W, H float32
}

var areaCoeff = [kindCount]float32{0, 1, 1, 0.5, math.Pi}

func Area(s Shape) float32 { return areaCoeff[s.Kind] * s.W * s.H }

func TotalArea(shapes []Shape) float32 {
	var sum float32
	for _, s := range shapes {
		sum += Area(s)
	}
	return sum
}
```

Sealed interface with a type switch (best when payloads differ a lot):

```go
package events

import "fmt"

type Event interface{ isEvent() }

type Key struct {
	Code int
	Down bool
}
type Resize struct{ W, H int }

func (Key) isEvent()    {}
func (Resize) isEvent() {}

func Describe(e Event) string {
	switch e := e.(type) {
	case Key:
		return fmt.Sprintf("key %d down=%v", e.Code, e.Down)
	case Resize:
		return fmt.Sprintf("resize %dx%d", e.W, e.H)
	default:
		panic(fmt.Sprintf("unhandled event %T", e))
	}
}
```

Notes:
- Putting a struct in an interface value can allocate, and a `[]Event` is a slice of two-word interface values pointing elsewhere. The flat struct avoids both.
- The compiler does not check exhaustiveness. Community linters exist for both forms (enum-style constants and sealed interfaces); check current names and status before adding one. Otherwise keep a panicking `default`.
- Do not define an interface next to its only implementation.

## C

```c
typedef enum { Event_None, Event_Key, Event_Mouse, Event_Resize } event_kind;

typedef struct {
    event_kind Kind;
    union {                                   /* C11 anonymous union */
        struct { int Code; int IsDown; } Key;
        struct { float X, Y; int Button; } Mouse;
        struct { int Width, Height; } Resize;
    };
} event;

static int EventIsInput(event E) {
    switch (E.Kind) {                         /* no default: -Wswitch reports a missing case */
        case Event_Key:
        case Event_Mouse:  return 1;
        case Event_Resize:
        case Event_None:   return 0;
    }
    return 0;
}
```

Notes:
- Compile with `-Wall` (GCC/Clang include `-Wswitch`) and omit `default` on switches over your own enums.
- `event E = {0};` yields `Event_None`. Make that case do nothing.
- For tables generated from one list, an X-macro file included several times keeps the enum, the names and the data in step. Muratori's 8086 instruction table uses this technique.

```c
#define SHAPE_LIST(X) X(Square, 1.0f) X(Rectangle, 1.0f) X(Triangle, 0.5f) X(Circle, 3.14159265f)

typedef enum {
#define X(Name, Coeff) Kind_##Name,
    SHAPE_LIST(X)
#undef X
    Kind_Count
} kind;

static const float KindCoeff[Kind_Count] = {
#define X(Name, Coeff) Coeff,
    SHAPE_LIST(X)
#undef X
};

static const char *const KindName[Kind_Count] = {
#define X(Name, Coeff) #Name,
    SHAPE_LIST(X)
#undef X
};
```

## C++

- The C form works unchanged and is usually the simplest choice for trivially copyable payloads.
- `std::variant` with `std::visit` gives value semantics for payloads with constructors and destructors. Costs: longer compile times, harder error messages, and generated dispatch that varies by standard library. Measure before using it in a hot loop.
- A virtual hierarchy stored as `std::vector<std::unique_ptr<Base>>` means one allocation per element, an indirect call per operation, and no inlining across cases.
- Add `-Wswitch-enum` if the codebase tends to add `default` branches.

## Struct of arrays

When one hot loop reads a few fields of many records, give those fields their own arrays.

```c
/* Array of structs: the position update drags name, flags and colour through the cache. */
typedef struct { float X, Y, VX, VY; char Name[32]; unsigned Flags, Colour; } particle;

/* Struct of arrays: the update touches only what it needs. */
typedef struct {
    float *X, *Y, *VX, *VY;
    unsigned *Flags, *Colour;
    unsigned Count;
} particles;

static void Advance(particles *P, float Dt) {
    for (unsigned I = 0; I < P->Count; ++I) {
        P->X[I] += P->VX[I] * Dt;
        P->Y[I] += P->VY[I] * Dt;
    }
}
```

The same idea in other languages: several `Vec<f32>` in Rust, typed arrays in JavaScript, NumPy arrays in Python, slices in Go, `[Float]` arrays in Swift. Use it when measurement or scale justifies it; a plain array of records is the default.
