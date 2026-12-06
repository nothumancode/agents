/* app_main.cpp - the single translation unit. The build compiles this file only.

   Order matters: each included file may use what was included before it.
   Every function is static, so the compiler sees the whole program at once
   and nothing leaks into the linker's namespace.
*/
#include <stdio.h>

#include "app_base.h"
#include "app_strings.cpp"
#include "app_colors.cpp"

static u64 GlobalTokenCount;

int
main(int ArgCount, char **Args)
{
    int Result = 0;

    buffer Input = CONSTANT_STRING("Red,Blue,Teal,White");
    if(ArgCount > 1)
    {
        Input.Data = (u8 *)Args[1];
        Input.Count = 0;
        while(Args[1][Input.Count])
        {
            ++Input.Count;
        }
    }

    while(Input.Count)
    {
        buffer Token = NextToken(&Input, ',');
        color_kind Kind = ColorFromName(Token);
        Assert(Kind < Color_Count);

        printf("%.*s -> %.*s 0x%08X\n",
               (int)Token.Count, (char *)Token.Data,
               (int)GlobalColorNames[Kind].Count, (char *)GlobalColorNames[Kind].Data,
               GlobalColorValues[Kind]);
        ++GlobalTokenCount;
    }

#if APP_INTERNAL
    printf("[internal build] tokens: %llu, slow checks: %d\n", (unsigned long long)GlobalTokenCount, (int)APP_SLOW);
#endif

    return Result;
}
