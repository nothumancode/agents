/* app_colors.cpp - included by app_main.cpp. Tables generated from app_colors.inl. */

enum color_kind : u32
{
    Color_None,

#define COLOR(Name, Value) Color_##Name,
#include "app_colors.inl"
#undef COLOR

    Color_Count,
};

static u32 const GlobalColorValues[Color_Count] =
{
    0,
#define COLOR(Name, Value) Value,
#include "app_colors.inl"
#undef COLOR
};

static buffer const GlobalColorNames[Color_Count] =
{
    CONSTANT_STRING("none"),
#define COLOR(Name, Value) CONSTANT_STRING(#Name),
#include "app_colors.inl"
#undef COLOR
};

/* NOTE: Unknown names give Color_None, which is zero and maps to a harmless value.
   Callers do not need an error path. */
static color_kind
ColorFromName(buffer Name)
{
    color_kind Result = Color_None;

    for(u32 Index = 1; Index < Color_Count; ++Index)
    {
        if(AreEqual(Name, GlobalColorNames[Index]))
        {
            Result = (color_kind)Index;
            break;
        }
    }

    return Result;
}
