# Patterns in generated code, with real output

Outputs below were produced when this bundle was built: GCC 13.3, Clang 18.1, rustc 1.97, Go 1.24.7, Linux x86-64. Your output will differ in register names and labels; the patterns are the same.

Contents: Minimal x86-64 guide · Non-inlined call · Indirect call · Aliasing reload · Unrolled but one chain · Bounds check · Heap allocation · Go escape analysis

## Minimal x86-64 guide

| Item | Meaning |
|---|---|
| `%rax %rbx %rcx %rdx %rsi %rdi %r8`..`%r15` | 64-bit general registers. `%eax` is the low 32 bits of `%rax` |
| `%xmm0`..`%xmm15` | 128-bit vector registers; `%ymm` 256-bit; `%zmm` 512-bit |
| `(%rdi,%rcx,4)` | Memory at `rdi + rcx*4` (AT&T). Intel: `[rdi+rcx*4]` |
| `mov`, `lea` | Copy; compute an address without loading |
| `add sub imul`, `cmp test`, `jne je jb jae jmp` | Arithmetic; compare; conditional and unconditional jumps |
| `call`, `ret` | Function call and return |
| Suffix `ss` / `sd` | Scalar single / double precision (one value) |
| Suffix `ps` / `pd` | Packed single / double (4, 8 or 16 values at once) |
| Prefix `v` (`vaddps`) | AVX encoding |
| `cmov..` | Conditional move: a branchless select |
| First integer arguments | Linux and macOS: `rdi rsi rdx rcx r8 r9`. Windows: `rcx rdx r8 r9`. Float arguments in `xmm0`.. |

A loop looks like this: a label, the body, an increment, a compare and a jump back to the label.

```
.L3:
    movss  (%rsi,%rax,4), %xmm0      # load a[i]
    mulss  %xmm1, %xmm0              # multiply by k (kept in a register)
    movss  %xmm0, (%rdi,%rax,4)      # store out[i]
    add    $0x1, %rax                # ++i
    cmp    %rax, %rdx                # i != n ?
    jne    .L3                       # loop
```

## Non-inlined call

```c
void roots(float *out, const float *in, size_t n) { for (size_t i = 0; i < n; ++i) out[i] = sinf(in[i]); }
```

GCC `-O2` output contains, inside the loop:

```
    call    sinf@PLT
```

One library call per element. The loop cannot be vectorised around it. Options: a vector maths library, or a local approximation over the known input range when the accuracy requirement allows it.

## Indirect call

```c
struct shape { float (*area)(const struct shape *); float w; };
float total(struct shape **s, size_t n) { float t = 0; for (size_t i = 0; i < n; ++i) t += s[i]->area(s[i]); return t; }
```

GCC `-O2`:

```
    call    *(%rax)
```

The target is loaded from memory each iteration. Nothing behind the pointer can be inlined or merged. The Rust equivalent over `&[Box<dyn Shape>]` produced `callq *24(%rax)` (a call through the vtable). The Go equivalent over `[]Shape` produced `CALL CX`.

## Aliasing reload

```c
void scale  (float *out, const float *a, size_t n, const float *k) { for (size_t i = 0; i < n; ++i) out[i] = a[i] * *k; }
void scale_r(float *restrict out, const float *restrict a, size_t n, const float *restrict k) { for (size_t i = 0; i < n; ++i) out[i] = a[i] * *k; }
```

GCC `-O2`, loop body of `scale`: the multiplier is read from memory every iteration, because a store to `out[i]` might change `*k`.

```
    mulss   (%rcx), %xmm0
```

Loop body of `scale_r`: the multiplier was loaded once before the loop and stays in a register.

```
    movss   (%rcx), %xmm1            # before the loop
    ...
    mulss   %xmm1, %xmm0             # inside the loop
```

Both loops stayed scalar (`mulss`) at `-O2` with this GCC version; `-O3` enables fuller vectorisation. Check the optimisation level in use.

## Unrolled but one chain

```c
float sum_1(const float *x, size_t n) { float s = 0.0f; for (size_t i = 0; i < n; ++i) s += x[i]; return s; }
```

Clang `-O2 -march=skylake`:

```
.LBB0_9:
    vaddss  (%rdi,%rcx,4), %xmm0, %xmm0
    vaddss  4(%rdi,%rcx,4), %xmm0, %xmm0
    vaddss  8(%rdi,%rcx,4), %xmm0, %xmm0
    ...
    vaddss  28(%rdi,%rcx,4), %xmm0, %xmm0
    addq    $8, %rcx
    cmpq    %rcx, %rsi
    jne     .LBB0_9
```

Eight adds per iteration, all into `%xmm0`: each waits for the one before. Clang's report gives the reason:

```
remark: loop not vectorized: cannot prove it is safe to reorder floating-point operations
```

rustc produced the same shape for `xs.iter().sum::<f32>()`: a run of `addss` into one register. The integer version (`u32` widened to `u64`) was vectorised with packed adds, because integer addition may be reordered.

## Bounds check

```rust
#[inline(never)]
pub fn pick(xs: &[u32], i: usize) -> u32 { xs[i] }
```

rustc `-O` output contains a compare, a conditional jump and, on the failing path:

```
    callq   *..core..panicking..panic_bounds_check..@GOTPCREL(%rip)
```

(the symbol is mangled; search for `panic_bounds_check`). In a loop that indexes with `xs[i]`, this check can remain per element. Iterating over the slice removes it.

Go, for `func Pick(xs []uint32, i int) uint32 { return xs[i] }`:

```
    CALL    runtime.panicIndex(SB)
```

and the bounds-check report:

```
$ go build -gcflags=-d=ssa/check_bce/debug=1
./g.go:11:49: Found IsInBounds
```

## Heap allocation

Rust `Box::new(x)`:

```
    callq   *..__rust_alloc..@GOTPCREL(%rip)
```

Go, returning the address of a local or storing a struct in an interface:

```
    CALL    runtime.newobject(SB)
    CALL    runtime.convT32(SB)
```

`runtime.convT...` is a value being converted to an interface, which may allocate. `runtime.morestack_noctxt` appears in most Go functions; it is the stack-growth check in the function prologue and is not a concern.

## Go escape analysis

```
$ go build -gcflags=-m
./g.go:8:6: can inline Sq.Area
./g.go:11:11: xs does not escape
./g.go:23:44: Sq{...} escapes to heap
./g.go:26:13: moved to heap: v
```

"escapes to heap" and "moved to heap" mark allocations. "can inline" and "inlining call to" show inlining decisions. Use `-m=2` for the reasons.
