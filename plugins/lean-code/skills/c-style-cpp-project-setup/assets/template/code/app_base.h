/* app_base.h - base layer: fixed-width types, small macros, assertion, buffer.

   Conventions follow those observed in Casey Muratori's public code (snake_case types,
   PascalCase functions and variables, Prefix_Value enums). The code is original.
   If the project already has naming rules, keep the structure and use the project's names.
*/
#if !defined(APP_BASE_H)
#define APP_BASE_H

#include <stddef.h>
#include <stdint.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;
typedef s32      b32;       /* boolean with a known size */
typedef float    f32;
typedef double   f64;

#define ArrayCount(Array) (sizeof(Array) / sizeof((Array)[0]))
#define Kilobytes(Value) ((Value) * 1024LL)
#define Megabytes(Value) (Kilobytes(Value) * 1024LL)
#define Gigabytes(Value) (Megabytes(Value) * 1024LL)
#define Minimum(A, B) ((A) < (B) ? (A) : (B))
#define Maximum(A, B) ((A) > (B) ? (A) : (B))

/* APP_SLOW=1 enables checks that are too slow or too strict for release builds. */
#if APP_SLOW
#  if defined(_MSC_VER)
#    define Assert(Expression) do { if (!(Expression)) { __debugbreak(); } } while (0)
#  else
#    define Assert(Expression) do { if (!(Expression)) { __builtin_trap(); } } while (0)
#  endif
#else
#  define Assert(Expression) do { (void)sizeof(Expression); } while (0)
#endif

/* Pointer plus count. Not null-terminated. Count == 0 also means "no result". */
struct buffer
{
    size_t Count;
    u8 *Data;
};

#define CONSTANT_STRING(String) buffer{sizeof(String) - 1, (u8 *)(String)}

#endif
