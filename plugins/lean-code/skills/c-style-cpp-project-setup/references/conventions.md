# Conventions observed in Casey Muratori's public code

Research date: 5 December 2026. "Verified" means the research read the file in his public repository. "Reported" means the information comes from community reproductions of Handmade Hero, whose official source is available only to purchasers.

## Repositories

- `computer_enhance`: course listings; C++ with some assembly, C, JavaScript and Zig; actively updated (commits as late as 26 November 2026).
- `refterm`: reference terminal renderer; C99 plus one C++ file for DirectWrite; GPL-2.0; last updated January 2025.
- Other repositories that were public in 2021 are no longer listed on his profile. Do not assume they remain available.

## Observations (verified)

| Category | Observation | Where |
|---|---|---|
| File header | Copyright block, then a "LISTING NN" banner | computer_enhance listings |
| Type names | `snake_case`: `repetition_tester`, `profile_anchor`, `source_buffer`, `glyph_table` | listings 0103, 0076; refterm |
| Function and variable names | `PascalCase`: `NewTestWave`, `IsTesting`, `AllocateSourceBuffer`, `TargetProcessedByteCount` | listing 0103; refterm |
| Enums | `Prefix_Value` with an underlying type (`enum test_mode : u32`); token enums end in a count value | listings 0103, 0089 |
| Fixed-width types | `u8 u32 u64 b32 f32 f64` defined near the top of the main file; refterm uses `uint32_t` directly | listing 0097; refterm.h |
| Base macros | `ArrayCount`; `Assert` mapping to a debug break in debug and nothing in release; `IsPowerOfTwo`; a safe-ratio helper | refterm.h |
| Linkage | Every function `static`; globals prefixed `Global` | both repositories |
| Comments | `NOTE(casey):` most common; `TODO(casey):` in refterm; long design notes above each API | refterm glyph cache header; listing 0103 |
| Buffers and strings | Pointer plus count: a struct with `Count` and `Data`; a macro for constant strings | listing 0068 |
| Errors | Zero-initialised result filled only on success; a zero count signals failure; an error flag in the JSON parser; the tester's error function sets a mode and prints to standard error | listings 0068, 0089, 0103 |
| Single exit | `Type Result = {}; ... return Result;` almost everywhere | all files read |
| Tables | The 8086 instruction table is one macro list, built to be included several times to produce mnemonics or enums | sim86 instruction table |
| Library memory | The caller asks for a footprint, allocates, and the library is placed in that memory | refterm glyph cache header |
| No C runtime | refterm defines its own `memset` and `memcpy`; builds with `/GS- /Gs999999` and, for clang, `-nostdlib` | refterm.c; build.bat |
| Build | Unity build of two files; `/nologo /W3 /Z7`; link `/incremental:no /opt:icf /opt:ref`; separate debug (`-Od -D_DEBUG`) and release (`-O2`) executables; shaders compiled with warnings as errors | refterm build.bat |
| Platform isolation | OS timers behind two small functions with a Windows path and a POSIX fallback; the CPU timer wraps the time-stamp counter | listing 0074 |
| Designated initialisers | Used in C for window-class setup | refterm.c |

## C++ features in the files read (verified)

- Present: function overloading (two overloads of a print function); a default argument; one constructor/destructor pair used only for scoped timing; `= {}` initialisation; `static_assert`; one `inline` with a note that it only silences an unused-function warning.
- Absent: templates, classes with access specifiers, references, lambdas, standard-library containers, namespaces, `new`/`delete`, exceptions.

## Statements (primary)

- Handmade Hero needs "at least" operator and function overloading (forum post, December 2014).
- He restricted himself to C and added C++ features only when they proved useful; overloading survived (CoRecursive interview).
- He asked what a formal object adds over a struct plus functions, noting that overloading already lets a caller switch implementation by changing a type (forum thread, July 2015).
- In The Witness he followed the house C++ style; he would normally not write member functions ("Semantic Compression", 2014).

## Reported, not verified in a primary source

- Avoids templates because of compile times and debugging difficulty (community FAQ bot).
- Handmade Hero: `#define internal static`, `#define local_persist static`, `#define global_variable static`, so the three meanings of `static` can be searched separately.
- Handmade Hero typedefs (`int32`, `uint8`, `real32`, `bool32`, `memory_index`) and size macros.
- Handmade Hero build flags: `-GR-`, `-EHa-`, `-Oi`, `-W4 -WX` with selected warnings disabled, `-fp:fast`, `-Z7`, `-FC`; the game built as one translation unit and, for hot reloading, as a DLL with a randomised debug-database name.
- `HANDMADE_INTERNAL` and `HANDMADE_SLOW` switches.

## Not found

No primary statement on `const`, references, lambdas, `auto` or namespaces.

## Sources (raw URLs)

- https://github.com/cmuratori/computer_enhance
- https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/part2/listing_0074_platform_metrics.cpp
- https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/part3/listing_0103_repetition_tester.cpp
- https://github.com/cmuratori/computer_enhance/blob/main/perfaware/part2/listing_0089_allfuncs_lookup_json_parser.cpp
- https://raw.githubusercontent.com/cmuratori/computer_enhance/main/perfaware/sim86/sim86_instruction_table.inl
- https://github.com/cmuratori/refterm
- https://github.com/cmuratori/refterm/blob/main/refterm.c
- https://github.com/cmuratori/refterm/blob/main/build.bat
- https://github.com/cmuratori/refterm/blob/main/refterm_glyph_cache.h
- https://hero.handmade.network/forums/code-discussion/t/181-why_the_use_of_c++_features_in_the_handmade_source
- https://hero.handmade.network/forums/code-discussion/t/773-interfaces
- https://corecursive.com/062-game-programming/
- https://github.com/chr-1x/hmh_bot/blob/master/modules/handmade_faq.py
- https://caseymuratori.com/blog_0015
