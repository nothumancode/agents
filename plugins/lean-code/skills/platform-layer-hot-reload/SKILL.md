---
name: platform-layer-hot-reload
description: Structures a native program as a thin platform layer plus an application that is a function of memory and input, which enables hot code reloading, deterministic input recording and replay, looped live editing and easy porting. Use when starting a game, simulation, tool, emulator or other interactive native program; when asked for hot reload, live coding, replay, deterministic simulation or a platform abstraction layer in C or C++; when OS calls are scattered through application code; or when iteration is slow because every change needs a restart. Follows the architecture of Casey Muratori's Handmade Hero. Includes a tested POSIX implementation.
metadata:
  tier: "B (C and C++)"
  version: "1.0.0"
  evidence-date: "2026-12-05"
---

# Platform layer, hot reload and replay

Split the program in two. The **platform layer** is a small executable that owns everything specific to the operating system: the window, input devices, files, time, sound, and one large block of memory. The **application** is everything else, written as one function: given the memory block and this frame's input, update the memory and draw. The application never calls the operating system.

That one decision produces several capabilities almost for free:

- **Hot reload.** The application is a shared library. Rebuild it while the program runs; the platform loads the new code between frames. State is untouched because state is not in the library.
- **Replay.** Since the application's behaviour depends only on memory and input, saving the memory block and recording the inputs reproduces a session exactly.
- **Looped live editing.** Replay a recorded few seconds in a loop while editing and rebuilding the code, and watch the effect on the same situation each pass.
- **Porting.** A new operating system needs a new platform file, not a new program.

You are expected to build this structure, run it, and confirm reload and replay work.

**Priority order.** (1) Explicit instructions and the existing architecture of the repository. (2) Correctness. (3) The rules below.

**Evidence labels.** `[M-r]` Muratori, reported through community notes and reproductions of Handmade Hero (the official source is not public). `[M]` Muratori, verified in his public repositories. `[GE]` general engineering practice.

## Implementation

`assets/` holds a complete, headless example, original to this bundle and tested on Linux x86-64:

| File | Role |
|---|---|
| `app.h` | The whole contract: input struct, frame buffer, memory struct with service pointers, the one exported function |
| `app.c` | The application. Built as `libapp.so` |
| `platform_posix.c` | The platform: memory, loading and reloading, stub, input, recording, replay, looped replay |
| `build.sh` | Builds both; `./build.sh app` rebuilds only the library |

Verified behaviours: two runs give the same state hash; a recorded run replays to the same hash; rebuilding the library during a run is picked up at the next frame; a looped replay picks up new code mid-loop and later loops are identical to each other; a missing library falls back to a stub without crashing.

Try it:

```
./build.sh
./build/platform 300                              # prints a state hash
./build/platform 300 --record build/rec.bin       # same hash, and a recording
./build/platform --replay build/rec.bin           # same hash again
./build/platform 2000 --sleep-ms 10 &             # long run ...
APP_SPEED=60 ./build.sh app                       # ... reloaded while running
```

For Windows, the same structure uses `LoadLibrary`; the call sequence is in `references/windows.md`.

## Rules

### The boundary

1. **One exported entry point** (or very few): update-and-render, with separate entry points only for callbacks on other threads such as audio. `[M-r]`
2. **The contract is one header.** Input, output buffers, memory and service pointers are plain structs. `[M-r]`
3. **The application never calls the OS.** Files, logging, time, threads and allocation come from function pointers the platform places in the memory struct. `[M-r]`
4. **The platform passes services every frame.** Function pointers into the platform stay valid across application reloads because the platform re-supplies them. `[GE]`
5. **Isolate OS calls behind small functions** even inside the platform file, with one implementation per operating system. `[M]`

### Memory and state

6. **The platform allocates all memory once,** zero-filled, as one block split into permanent and transient parts. `[M-r]`
7. **All persistent state lives in the permanent block.** No global or static mutable variables in the application. A static variable would be reset on reload and missing from snapshots. `[M-r]`
8. **Zero means uninitialised.** The application checks a flag at the start of its state and initialises itself on first call. `[M-r]`
9. **In internal builds, map the block at a fixed address.** Snapshots written by one run then load in another with internal pointers still valid. `[M-r]`
10. **Never store in state a pointer to code or to data inside the library:** no function pointers, no vtables, no pointers to string literals or static tables. They move when the library reloads. Store an index or an enum and look the function up each time. `[GE]`
11. **Keep the state struct's layout stable during a live session.** Appending a field is safe if the memory was zero. Reordering or resizing fields invalidates live state and old snapshots: restart. `[GE]`

### Loading

12. **Copy the library to a temporary name, then load the copy.** The build can then overwrite the original, and the loader will not hand back a cached old version. `[M-r]`
13. **Have the build write to a temporary file and rename it,** so the platform never loads a half-written library. `[GE]`
14. **Reload between frames when the file's modification time changes.** If loading fails, keep running the old code and try again next frame. `[M-r]`
15. **Use a stub function when nothing is loaded,** so the loop never calls a null pointer. `[M-r]`

### Determinism (needed for replay)

16. **Fixed time step passed in as input.** The application never reads a clock. `[GE]`
17. **All input goes through the input struct.** Record that struct each frame. `[M-r]`
18. **Random numbers come from a generator whose state is in the permanent block.** `[GE]`
19. **No dependence on addresses, uninitialised memory, thread timing or hash-map iteration order** in anything that affects state. `[GE]`
20. **Results of platform services that return data (file contents, network data) must be recorded too,** or loaded before recording starts. `[GE]`

## Procedure

1. Write the contract header: input, buffers, memory, services, entry point.
2. Write the platform file: allocate memory, load the library, run the loop (gather input, call update, present, wait).
3. Write the application: state struct at the start of permanent memory, initialise on zero, update, draw.
4. Add reload: check the library's modification time each frame; copy and load on change; stub on failure.
5. Add recording: on start, write the permanent block, then append each frame's input. Replay: restore the block, feed the inputs.
6. Verify determinism: run twice and compare a hash of the state. Record, replay, compare again. A mismatch means a rule in the determinism section is broken; find it before going on.
7. Add looped replay for live editing.
8. Keep a release configuration that links the application statically into the platform executable; reloading is a development feature.

## What breaks reload or replay

| Symptom | Cause | Fix |
|---|---|---|
| State resets after reload | Static or global variable in the application | Move it into the permanent block |
| Crash after reload | Function pointer or string-literal pointer stored in state | Store an index; re-resolve each frame |
| Reload "does nothing" | Loader returned the cached library | Load a uniquely named copy |
| Crash or garbage right after a build | Loaded a half-written file | Write then rename; retry on failure |
| Replay diverges | Clock, unseeded randomness, uninitialised read, thread race, unrecorded file data | Route through input; seed from state; zero memory; record service results |
| Old recording crashes | State struct layout changed | Discard recordings on layout change; version the header |
| Debugger blocks the rebuild (Windows) | Debug database file locked | Unique debug-file name per build (see `references/windows.md`) |

## The idea in other environments

The principle is general: keep state outside the code that changes, and make behaviour a function of state and input. Systems that reload code while preserving state, and systems that replay recorded inputs to reproduce bugs, rest on the same separation. In managed languages, use the facilities the runtime already has rather than hand-built library loading.

## When not to apply

- Short-lived command-line tools and batch programs: a restart is already instant.
- Programs whose state is mostly inside third-party libraries or the operating system (complex GUI toolkits, GPU driver state): reload and replay cover only what you own. Recreate external resources after reload.
- Shipping builds: link statically and leave out reload and fixed addresses.
- Multi-process or distributed systems: determinism needs recorded message order as well.

## Self-check before finishing

- The application contains no OS calls and no static mutable variables.
- Two runs with the same input give the same state hash.
- A recorded session replays to the same hash.
- Rebuilding the library during a run is picked up without losing state.
- A missing or broken library leaves the program running on the stub or the old code.
- No pointer to code or library data is stored in state.

## References

File paths in this skill (`references/`, `assets/`, `scripts/`) are relative to this skill's own folder.

- `assets/`: the working example.
- `references/windows.md`: the Windows call sequence, build flags and debugger notes.
- `references/evidence.md`: what is verified, what is reported, and limits.
